/*
Copyright (C) 1996-2001 Id Software, Inc.
Copyright (C) 2002-2009 John Fitzgibbons and others
Copyright (C) 2007-2008 Kristian Duske
Copyright (C) 2010-2014 QuakeSpasm developers

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.

See the GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.

*/

// draw.c -- 2d drawing

#include "quakedef.h"

//extern unsigned char d_15to8table[65536]; //johnfitz -- never used

qboolean	draw_load24bit;
qboolean	premul_hud = true;
cvar_t		scr_conalpha = {"scr_conalpha", "0.5", CVAR_ARCHIVE}; //johnfitz

qpic_t		*draw_disc;
qpic_t		*draw_backtile;

gltexture_t *char_texture; //johnfitz
qpic_t		*pic_ovr, *pic_ins; //johnfitz -- new cursor handling
qpic_t		*pic_nul; //johnfitz -- for missing gfx, don't crash

//johnfitz -- new pics
byte pic_ovr_data[8][8] =
{
	{255,255,255,255,255,255,255,255},
	{255, 15, 15, 15, 15, 15, 15,255},
	{255, 15, 15, 15, 15, 15, 15,  2},
	{255, 15, 15, 15, 15, 15, 15,  2},
	{255, 15, 15, 15, 15, 15, 15,  2},
	{255, 15, 15, 15, 15, 15, 15,  2},
	{255, 15, 15, 15, 15, 15, 15,  2},
	{255,255,  2,  2,  2,  2,  2,  2},
};

byte pic_ins_data[9][8] =
{
	{ 15, 15,255,255,255,255,255,255},
	{ 15, 15,  2,255,255,255,255,255},
	{ 15, 15,  2,255,255,255,255,255},
	{ 15, 15,  2,255,255,255,255,255},
	{ 15, 15,  2,255,255,255,255,255},
	{ 15, 15,  2,255,255,255,255,255},
	{ 15, 15,  2,255,255,255,255,255},
	{ 15, 15,  2,255,255,255,255,255},
	{255,  2,  2,255,255,255,255,255},
};

byte pic_nul_data[8][8] =
{
	{252,252,252,252,  0,  0,  0,  0},
	{252,252,252,252,  0,  0,  0,  0},
	{252,252,252,252,  0,  0,  0,  0},
	{252,252,252,252,  0,  0,  0,  0},
	{  0,  0,  0,  0,252,252,252,252},
	{  0,  0,  0,  0,252,252,252,252},
	{  0,  0,  0,  0,252,252,252,252},
	{  0,  0,  0,  0,252,252,252,252},
};

byte pic_stipple_data[8][8] =
{
	{255,  0,  0,  0,255,  0,  0,  0},
	{  0,  0,255,  0,  0,  0,255,  0},
	{255,  0,  0,  0,255,  0,  0,  0},
	{  0,  0,255,  0,  0,  0,255,  0},
	{255,  0,  0,  0,255,  0,  0,  0},
	{  0,  0,255,  0,  0,  0,255,  0},
	{255,  0,  0,  0,255,  0,  0,  0},
	{  0,  0,255,  0,  0,  0,255,  0},
};

byte pic_crosshair_data[8][8] =
{
	{255,255,255,255,255,255,255,255},
	{255,255,255,  8,  9,255,255,255},
	{255,255,255,  6,  8,  2,255,255},
	{255,  6,  8,  8,  6,  8,  8,255},
	{255,255,  2,  8,  8,  2,  2,  2},
	{255,255,255,  7,  8,  2,255,255},
	{255,255,255,255,  2,  2,255,255},
	{255,255,255,255,255,255,255,255},
};
//johnfitz

typedef struct
{
	gltexture_t *gltexture;
	float		sl, tl, sh, th;
} glpic_t;

canvastype currentcanvas = CANVAS_NONE; //johnfitz -- for GL_SetCanvas

//==============================================================================
//
//  PIC CACHING
//
//==============================================================================

typedef struct cachepic_s
{
	char		name[MAX_QPATH];
	qpic_t		pic;
	byte		padding[32];	// for appended glpic
} cachepic_t;

#define	MAX_CACHED_PICS		512	//Spike -- increased to avoid csqc issues.
cachepic_t	menu_cachepics[MAX_CACHED_PICS];
int			menu_numcachepics;

byte		menuplyr_pixels[4096];

//  scrap allocation
//  Allocate all the little status bar obejcts into a single texture
//  to crutch up stupid hardware / drivers

#define	MAX_SCRAPS		2
#define	BLOCK_WIDTH		256
#define	BLOCK_HEIGHT	256

int			scrap_allocated[MAX_SCRAPS][BLOCK_WIDTH];
byte		scrap_texels[MAX_SCRAPS][BLOCK_WIDTH*BLOCK_HEIGHT]; //johnfitz -- removed *4 after BLOCK_HEIGHT
qboolean	scrap_dirty = false;
gltexture_t	*scrap_textures[MAX_SCRAPS]; //johnfitz


/*
================
Scrap_AllocBlock

returns an index into scrap_texnums[] and the position inside it
================
*/
int Scrap_AllocBlock (int w, int h, int *x, int *y)
{
	int		i, j;
	int		best, best2;
	int		texnum;

	for (texnum=0 ; texnum<MAX_SCRAPS ; texnum++)
	{
		best = BLOCK_HEIGHT;

		for (i=0 ; i<BLOCK_WIDTH-w ; i++)
		{
			best2 = 0;

			for (j=0 ; j<w ; j++)
			{
				if (scrap_allocated[texnum][i+j] >= best)
					break;
				if (scrap_allocated[texnum][i+j] > best2)
					best2 = scrap_allocated[texnum][i+j];
			}
			if (j == w)
			{	// this is a valid spot
				*x = i;
				*y = best = best2;
			}
		}

		if (best + h > BLOCK_HEIGHT)
			continue;

		for (i=0 ; i<w ; i++)
			scrap_allocated[texnum][*x + i] = best + h;

		return texnum;
	}

	Sys_Error ("Scrap_AllocBlock: full"); //johnfitz -- correct function name
	return 0; //johnfitz -- shut up compiler
}

/*
================
Scrap_Upload -- johnfitz -- now uses TexMgr
================
*/
void Scrap_Upload (void)
{
	char name[8];
	int	i;

	for (i=0; i<MAX_SCRAPS; i++)
	{
		sprintf (name, "scrap%i", i);
		scrap_textures[i] = TexMgr_LoadImage (NULL, name, BLOCK_WIDTH, BLOCK_HEIGHT, SRC_INDEXED, scrap_texels[i],
			"", (src_offset_t)scrap_texels[i], (premul_hud?TEXPREF_PREMULTIPLY:0)|TEXPREF_ALPHA | TEXPREF_OVERWRITE | TEXPREF_NOPICMIP);
	}

	scrap_dirty = false;
}

/*
================
Draw_PicFromWad
================
*/
qpic_t *Draw_PicFromWad2 (const char *name, unsigned int texflags)
{
	int i;
	cachepic_t *pic;
	qpic_t	*p;
	glpic_t	gl;
	src_offset_t offset; //johnfitz
	lumpinfo_t *info;

	texflags |= (premul_hud?TEXPREF_PREMULTIPLY:0);

	//Spike -- added cachepic stuff here, to avoid glitches if the function is called multiple times with the same image.
	for (pic=menu_cachepics, i=0 ; i<menu_numcachepics ; pic++, i++)
	{
		if (!strcmp (name, pic->name))
			return &pic->pic;
	}
	if (menu_numcachepics == MAX_CACHED_PICS)
		Sys_Error ("menu_numcachepics == MAX_CACHED_PICS");

	p = (qpic_t *) W_GetLumpName (name, &info);
	if (!p)
	{
		Con_SafePrintf ("W_GetLumpName: %s not found\n", name);
		return pic_nul; //johnfitz
	}
	if (info->type != TYP_QPIC) {Con_SafePrintf ("Draw_PicFromWad: lump \"%s\" is not a qpic\n", name); return pic_nul;}
	if (info->size < sizeof(int)*2) {Con_SafePrintf ("Draw_PicFromWad: pic \"%s\" is too small for its qpic header (%u bytes)\n", name, info->size); return pic_nul;}
	if (8+p->width*p->height < info->size) Sys_Error ("Draw_PicFromWad: pic \"%s\" truncated (%u*%u requires %u bytes)\n", name, p->width,p->height, 8+p->width*p->height);

	//Spike -- if we're loading external images, and one exists, then use that instead.
	if (draw_load24bit && (gl.gltexture=TexMgr_LoadImage (NULL, name, 0, 0, SRC_EXTERNAL, NULL, va("gfx/%s", name), 0, texflags|TEXPREF_MIPMAP|TEXPREF_ALLOWMISSING)))
	{
		gl.sl = 0;
		gl.sh = (texflags&TEXPREF_PAD)?(float)gl.gltexture->source_width/(float)TexMgr_PadConditional(gl.gltexture->source_width):1;
		gl.tl = 0;
		gl.th = (texflags&TEXPREF_PAD)?(float)gl.gltexture->source_height/(float)TexMgr_PadConditional(gl.gltexture->source_height):1;
	}
	// load little ones into the scrap
	else if (p->width < 64 && p->height < 64 && texflags==((premul_hud?TEXPREF_PREMULTIPLY:0)|TEXPREF_ALPHA | TEXPREF_PAD | TEXPREF_NOPICMIP))
	{
		int		x, y;
		int		i, j, k;
		int		texnum;

		texnum = Scrap_AllocBlock (p->width, p->height, &x, &y);
		scrap_dirty = true;
		k = 0;
		for (i=0 ; i<p->height ; i++)
		{
			for (j=0 ; j<p->width ; j++, k++)
				scrap_texels[texnum][(y+i)*BLOCK_WIDTH + x + j] = p->data[k];
		}
		gl.gltexture = scrap_textures[texnum]; //johnfitz -- changed to an array
		//johnfitz -- no longer go from 0.01 to 0.99
		gl.sl = (float)x/(float)BLOCK_WIDTH;
		gl.sh = (float)(x+p->width)/(float)BLOCK_WIDTH;
		gl.tl = (float)y/(float)BLOCK_WIDTH;
		gl.th = (float)(y+p->height)/(float)BLOCK_WIDTH;
	}
	else
	{
		char texturename[64]; //johnfitz
		q_snprintf (texturename, sizeof(texturename), "%s:%s", WADFILENAME, name); //johnfitz

		offset = (src_offset_t)p - (src_offset_t)wad_base + sizeof(int)*2; //johnfitz

		gl.gltexture = TexMgr_LoadImage (NULL, texturename, p->width, p->height, SRC_INDEXED, p->data, WADFILENAME,
										  offset, texflags); //johnfitz -- TexMgr
		gl.sl = 0;
		gl.sh = (texflags&TEXPREF_PAD)?(float)p->width/(float)TexMgr_PadConditional(p->width):1; //johnfitz
		gl.tl = 0;
		gl.th = (texflags&TEXPREF_PAD)?(float)p->height/(float)TexMgr_PadConditional(p->height):1; //johnfitz
	}

	menu_numcachepics++;
	strcpy (pic->name, name);
	pic->pic = *p;
	memcpy (pic->pic.data, &gl, sizeof(glpic_t));

	return &pic->pic;
}

qpic_t *Draw_PicFromWad (const char *name)
{
	return Draw_PicFromWad2(name, TEXPREF_ALPHA | TEXPREF_PAD | TEXPREF_NOPICMIP);
}

qpic_t	*Draw_GetCachedPic (const char *path)
{
	cachepic_t	*pic;
	int			i;

	for (pic=menu_cachepics, i=0 ; i<menu_numcachepics ; pic++, i++)
	{
		if (!strcmp (path, pic->name))
			return &pic->pic;
	}
	return NULL;
}

/*
================
Draw_CachePic
================
*/
qpic_t	*Draw_TryCachePic (const char *path, unsigned int texflags)
{
	cachepic_t	*pic;
	int			i;
	qpic_t		*dat;
	glpic_t		gl;
	char newname[MAX_QPATH];

	texflags |= (premul_hud?TEXPREF_PREMULTIPLY:0);

	for (pic=menu_cachepics, i=0 ; i<menu_numcachepics ; pic++, i++)
	{
		if (!strcmp (path, pic->name))
			return &pic->pic;
	}
	if (menu_numcachepics == MAX_CACHED_PICS)
		Sys_Error ("menu_numcachepics == MAX_CACHED_PICS");
	menu_numcachepics++;
	strcpy (pic->name, path);

	if (strcmp("lmp", COM_FileGetExtension(path)))
	{
		char npath[MAX_QPATH];
		COM_StripExtension(path, npath, sizeof(npath));
		gl.gltexture = TexMgr_LoadImage (NULL, npath, 0, 0, SRC_EXTERNAL, NULL, npath, 0, texflags);

		pic->pic.width = gl.gltexture->width;
		pic->pic.height = gl.gltexture->height;

		gl.sl = 0;
		gl.sh = (texflags&TEXPREF_PAD)?(float)pic->pic.width/(float)TexMgr_PadConditional(pic->pic.width):1; //johnfitz
		gl.tl = 0;
		gl.th = (texflags&TEXPREF_PAD)?(float)pic->pic.height/(float)TexMgr_PadConditional(pic->pic.height):1; //johnfitz
		memcpy (pic->pic.data, &gl, sizeof(glpic_t));

		return &pic->pic;
	}

//
// load the pic from disk
//
	dat = (qpic_t *)COM_LoadTempFile (path, NULL);
	if (!dat)
		return NULL;
	SwapPic (dat);

	// HACK HACK HACK --- we need to keep the bytes for
	// the translatable player picture just for the menu
	// configuration dialog
	if (!strcmp (path, "gfx/menuplyr.lmp"))
		memcpy (menuplyr_pixels, dat->data, dat->width*dat->height);

	pic->pic.width = dat->width;
	pic->pic.height = dat->height;

	//Spike -- if we're loading external images, and one exists, then use that instead (but with the sizes of the lmp).
	COM_StripExtension(path, newname, sizeof(newname));
	if (draw_load24bit && (gl.gltexture=TexMgr_LoadImage (NULL, path, 0, 0, SRC_EXTERNAL, NULL, newname, 0, texflags|TEXPREF_MIPMAP|TEXPREF_ALLOWMISSING)))
	{
		gl.sl = 0;
		gl.sh = (texflags&TEXPREF_PAD)?(float)gl.gltexture->source_width/(float)TexMgr_PadConditional(gl.gltexture->source_width):1;
		gl.tl = 0;
		gl.th = (texflags&TEXPREF_PAD)?(float)gl.gltexture->source_height/(float)TexMgr_PadConditional(gl.gltexture->source_height):1;
	}
	else
	{
		gl.gltexture = TexMgr_LoadImage (NULL, path, dat->width, dat->height, SRC_INDEXED, dat->data, path,
										  sizeof(int)*2, texflags | TEXPREF_NOPICMIP); //johnfitz -- TexMgr
		gl.sl = 0;
		gl.sh = (texflags&TEXPREF_PAD)?(float)dat->width/(float)TexMgr_PadConditional(dat->width):1; //johnfitz
		gl.tl = 0;
		gl.th = (texflags&TEXPREF_PAD)?(float)dat->height/(float)TexMgr_PadConditional(dat->height):1; //johnfitz
	}
	memcpy (pic->pic.data, &gl, sizeof(glpic_t));

	return &pic->pic;
}

qpic_t	*Draw_CachePic (const char *path)
{
	qpic_t *pic = Draw_TryCachePic(path, TEXPREF_ALPHA | TEXPREF_PAD | TEXPREF_NOPICMIP);
	if (!pic)
		Sys_Error ("Draw_CachePic: failed to load %s", path);
	return pic;
}

/*
================
Draw_MakePic -- johnfitz -- generate pics from internal data
================
*/
qpic_t *Draw_MakePic (const char *name, int width, int height, byte *data)
{
	int flags = TEXPREF_NEAREST | TEXPREF_ALPHA | TEXPREF_PERSIST | TEXPREF_NOPICMIP | TEXPREF_PAD;
	qpic_t		*pic;
	glpic_t		gl;

	pic = (qpic_t *) Hunk_Alloc (sizeof(qpic_t) - 4 + sizeof (glpic_t));
	pic->width = width;
	pic->height = height;

	gl.gltexture = TexMgr_LoadImage (NULL, name, width, height, SRC_INDEXED, data, "", (src_offset_t)data, flags);
	gl.sl = 0;
	gl.sh = (float)width/(float)TexMgr_PadConditional(width);
	gl.tl = 0;
	gl.th = (float)height/(float)TexMgr_PadConditional(height);
	memcpy (pic->data, &gl, sizeof(glpic_t));

	return pic;
}

//==============================================================================
//
//  INIT
//
//==============================================================================

/*
===============
Draw_LoadPics -- johnfitz
===============
*/
void Draw_LoadPics (void)
{
	byte		*data;
	src_offset_t	offset;
	lumpinfo_t *info;
	extern cvar_t gl_load24bit;

	const unsigned int conchar_texflags = (premul_hud?TEXPREF_PREMULTIPLY:0)|TEXPREF_ALPHA | TEXPREF_NOPICMIP | TEXPREF_CONCHARS;	//Spike - we use nearest with 8bit, but not replacements. replacements also use mipmaps because they're just noise otherwise.

	draw_load24bit = !!gl_load24bit.value;

	char_texture = NULL;
	//logical path
	if (!char_texture)
		char_texture = draw_load24bit?TexMgr_LoadImage (NULL, WADFILENAME":conchars", 0, 0, SRC_EXTERNAL, NULL, "gfx/conchars", 0, conchar_texflags | /*TEXPREF_MIPMAP |*/ TEXPREF_ALLOWMISSING):NULL;
	//stupid quakeworldism
	if (!char_texture)
		char_texture = draw_load24bit?TexMgr_LoadImage (NULL, WADFILENAME":conchars", 0, 0, SRC_EXTERNAL, NULL, "charsets/conchars", 0, conchar_texflags | /*TEXPREF_MIPMAP |*/ TEXPREF_ALLOWMISSING):NULL;
	//vanilla.
	if (!char_texture)
	{
		data = (byte *) W_GetLumpName ("conchars", &info);
		if (!data || info->size < 128*128)	Sys_Error ("Draw_LoadPics: couldn't load conchars");
		if (info->size != 128*128)			Con_Warning("Invalid size for gfx.wad conchars lump (%u, expected %u) - attempting to ignore for compat.\n", info->size, 128*128);
		else if (info->type != TYP_MIPTEX)	Con_DWarning("Invalid type for gfx.wad conchars lump - attempting to ignore for compat.\n"); //not really a miptex, but certainly NOT a qpic.
		offset = (src_offset_t)data - (src_offset_t)wad_base;
		char_texture = TexMgr_LoadImage (NULL, WADFILENAME":conchars", 128, 128, SRC_INDEXED, data,
			WADFILENAME, offset, conchar_texflags | TEXPREF_NEAREST);
	}

	draw_disc = Draw_PicFromWad ("disc");
	draw_backtile = Draw_PicFromWad2 ("backtile", TEXPREF_NOPICMIP);	//do NOT use PAD because that breaks wrapping. do NOT use alpha, because that could result in glitches.
}

/*
===============
Draw_NewGame -- johnfitz
===============
*/
void Draw_NewGame (void)
{
	cachepic_t	*pic;
	int			i;

	// empty scrap and reallocate gltextures
	memset(scrap_allocated, 0, sizeof(scrap_allocated));
	memset(scrap_texels, 255, sizeof(scrap_texels));

	Scrap_Upload (); //creates 2 empty gltextures

	// empty lmp cache
	for (pic = menu_cachepics, i = 0; i < menu_numcachepics; pic++, i++)
		pic->name[0] = 0;
	menu_numcachepics = 0;

	// reload wad pics
	W_LoadWadFile (); //johnfitz -- filename is now hard-coded for honesty
	Draw_LoadPics ();
	SCR_LoadPics ();
	Sbar_LoadPics ();
	PR_ReloadPics(false);
}

qboolean Draw_ReloadTextures(qboolean force)
{
	extern cvar_t gl_load24bit;
	if (draw_load24bit != !!gl_load24bit.value)
		force = true;

	if (force)
	{
		TexMgr_NewGame ();
		Draw_NewGame ();
		R_NewGame ();


		Cache_Flush ();
		Mod_ResetAll();
		return true;
	}
	return false;
}

/*
===============
Draw_Init -- johnfitz -- rewritten
===============
*/
void Draw_Init (void)
{
	Cvar_RegisterVariable (&scr_conalpha);

	// clear scrap and allocate gltextures
	memset(scrap_allocated, 0, sizeof(scrap_allocated));
	memset(scrap_texels, 255, sizeof(scrap_texels));

	Scrap_Upload (); //creates 2 empty textures

	// create internal pics
	pic_ins = Draw_MakePic ("ins", 8, 9, &pic_ins_data[0][0]);
	pic_ovr = Draw_MakePic ("ovr", 8, 8, &pic_ovr_data[0][0]);
	pic_nul = Draw_MakePic ("nul", 8, 8, &pic_nul_data[0][0]);

	// load game pics
	Draw_LoadPics ();
}

//==============================================================================
//
//  2D DRAWING
//
//==============================================================================

/*
================
Draw_CharacterQuadScale
        Draw_CharacterQuad with scale parm
================
*/
float Draw_CharacterQuadScale (int x, int y, char num, float s)
{
    int				row, col;
    float			frow, fcol, size;

    row = num>>4;
    col = num&15;

    frow = row*0.0625;
    fcol = col*0.0625;
    size = 0.0625*s;

    glTexCoord2f (fcol, frow);
    glVertex2f (x, y);
    glTexCoord2f (fcol + (float)(size/s), frow);
    glVertex2f (x+(8*(s)), y);
    glTexCoord2f (fcol + (float)(size/s), frow + (float)(size/s));
    glVertex2f (x+(8*(s)), y+(8*(s)));
    glTexCoord2f (fcol, frow + (float)(size/s));
    glVertex2f (x, y+(8*(s)));
    return size*8;
}

/*
================
Draw_CharacterQuad -- johnfitz -- seperate function to spit out verts
================
*/
void Draw_CharacterQuad (int x, int y, char num)
{
	int				row, col;
	float			frow, fcol, size;

	row = num>>4;
	col = num&15;

	frow = ((float)row)*0.0625f;
	fcol = ((float)col)*0.0625f;
	size = 0.0625f;

	glTexCoord2f (fcol, frow);
	glVertex2f (x, y);
	glTexCoord2f (fcol + size, frow);
	glVertex2f (x+8, y);
	glTexCoord2f (fcol + size, frow + size);
	glVertex2f (x+8, y+8);
	glTexCoord2f (fcol, frow + size);
	glVertex2f (x, y+8);
}

/*
================
Draw_Character -- johnfitz -- modified to call Draw_CharacterQuad
================
*/
void Draw_Character (int x, int y, int num)
{
	if (y <= -8)
		return;			// totally off screen

	num &= 255;

	if (num == 32)
		return; //don't waste verts on spaces

	GL_Bind (char_texture);
	glBegin (GL_QUADS);

	Draw_CharacterQuad (x, y, (char) num);

	glEnd ();
}

void Draw_CharacterScale (int x, int y, int num, float s)
{
    if (y <= -8)
        return;			// totally off screen

    num &= 255;

    if (num == 32)
        return; //don't waste verts on spaces

    GL_Bind (char_texture);
    glBegin (GL_QUADS);

    Draw_CharacterQuadScale(x, y, (char) num, s);

    glEnd ();
}

void Draw_ColorCharacterScale (int x, int y, int num, float r, float g, float b, float a, float s)
{
    if (y <= -8)
        return;			// totally off screen

    num &= 255;

    if (num == 32)
        return; //don't waste verts on spaces

    glEnable (GL_BLEND);
    glColor4f(r, g, b, a);
    glDisable (GL_ALPHA_TEST);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    GL_Bind (char_texture);
    glBegin (GL_QUADS);

    Draw_CharacterQuadScale(x, y, (char) num, s);

    glEnd ();

    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable (GL_ALPHA_TEST);
    glDisable (GL_BLEND);
    glColor4f (1,1,1,1);
}

/**
 * Print colored text
 * @param cx
 * @param cy
 * @param str
 */
void D_Print (int cx, int cy, const char *str)
{
    while (*str)
    {
        M_DrawCharacter (cx, cy, (*str)+128);
        str++;
        cx += 8;
    }
}
void D_PrintWhite (int cx, int cy, char *str)
{
    while (*str)
    {
        Draw_Character (cx, cy, *str);
        str++;
        cx += 8;
    }
}

int PixWidth(float percent)
{
    return percent * (MENU_SCALE * 320);
}

int PixHeight(float percent)
{
    return percent * (MENU_SCALE * 200);
}

void Draw_WindowIns(int x, int y, float width, float height, float alpha)
{
    Draw_WindowInsCol(x, y, width, height, BG_COLOR, alpha);
}

void Draw_WindowInsCol(int x, int y, float width, float height, int color, float alpha)
{
    int bgwidth = (320*MENU_SCALE)*width;
    int bgheight = (200*MENU_SCALE)*height;

    Draw_Fill (x, y, bgwidth, bgheight, color, alpha);
}

void Draw_CenterWindow(float width, float height, char *str, float alpha)
{
    Draw_OffCenterWindow(0, 0, width, height, str, alpha);
}

void Draw_OffCenterWindow(int x, int y, float width, float height, char *str, float alpha)
{
    int bgwidth = (320*MENU_SCALE)*width;
    int bgheight = (200*MENU_SCALE)*height;
    int inside_yoff = y+(200*MENU_SCALE-bgheight)/2;
    int inside_xoff = x+(320*MENU_SCALE-bgwidth)/2;
    int top_margin = 20;
    int textmargin = (top_margin-CHARZ)/2;
    int side_margin = 1;
    int bottom_margin = 1;

    Draw_FillRGBA (inside_xoff-side_margin, inside_yoff-top_margin, bgwidth+(2*side_margin), bgheight+top_margin+bottom_margin, 20/255.0f, 25/255.0f, 44/255.0f, 0.85f);
    Draw_FillGradient (inside_xoff, inside_yoff, bgwidth, bgheight, 23/255.0f, 29/255.0f, 60/255.0f, 0.75f);

    D_PrintWhite(inside_xoff+CHARZ, inside_yoff-top_margin+textmargin, str);
}

/**
 * Draw a centered menu box.
 * @param title is title of the window
 * @param rows num rows
 * @param rowheight % of screen height for row height. (ex. 0.10)
 * @param cols num columns
 * @param colwidth % of screen width for col width. (ex. 0.10)
 * @param alpha window bg alpha
 * @param detail_alpha footer/header alpha
 * @param cursor -1 for none
 * @param int cursor_cols how many columns the cursor should stretch
 * @param incl_footer true if we should include a footer. It will be included in the grid.
 * @param off offset from center left or right
 * @returns position of top left
 */
/* r75b: 1 = pin the next grid window to the screen's bottom-left corner
 * (pause menu per user). Consumed by Draw_WindowGridBase; callers set and
 * clear it around their draw. */
int draw_grid_anchor = 0;
int draw_grid_anchor_x = -1;	/* >=0 pins x in virtual units when anchored */
int draw_grid_inset = 0;
/* r92: grid window opacity switch -- map-select popup asked for
 * opaque (user); r101: default flipped to opaque panels house-wide, menus
 * that want separation from the page behind them draw their own shade. */
int draw_grid_translucent = 0;	/* r77: when 1, a Left-pinned (x==0) grid gets x = menu_width/5 */

struct MenuCoords Draw_WindowGridBase(char* title, int rows, float rowheight, int cols, float colwidth, float alpha, float detail_alpha, int colr_bg, int colr_h, int cursor, int cursor_cols, float incl_footer, float incl_header, float off) {
    // fundamentals
    int screen_width = (320 /* quake uses 320 as screen width */ * MENU_SCALE);
    int screen_height = (200 /* quake uses 200 as screen height */ * MENU_SCALE);
    double header = incl_header; //header scale
    double footer = incl_footer; // footer scale
    double title_scale = 1.0 + (0.3 * incl_header);
    double title_height = title_scale * CHARZ;
    int border = 1; // border? (single line drawn around sides and bottom)
    int x_offset;
    if (off <= 1) {
        x_offset = off * screen_width;
    } else {
        x_offset = off;
    }
    int colpix;
    if (colwidth <= 1) {
        // decimal percent
        colpix = (colwidth * screen_width);
    } else {
        // exact pixels
        colpix = colwidth;
    }
    int rowpix;
    if (rowheight <= 1) {
        // decimal percent
        rowpix = (rowheight * screen_height);
    } else {
        // exact pixels
        rowpix = rowheight;
    }
    // establish total width & height of menu
    int menu_width = new_min(cols * colpix + 2*border, screen_width);//do not draw out of bounds
    int header_height = header * new_max(rowpix, MVS);
    int footer_height = footer * new_max(rowpix, MVS);;
    int menu_height = new_min(header_height + (footer_height*footer) + (rows * rowpix) + border, screen_height); //do not draw out of bounds
    int x = (draw_grid_anchor == 1) ? (draw_grid_anchor_x >= 0 ? draw_grid_anchor_x : 0) : new_max((screen_width - menu_width)/2 + x_offset, 0);
    if (draw_grid_inset && x <= 0)
        x = menu_width / 5;   /* r77: matchmaking/firefight side margin per user */
    /* r76b: anchored grids (pause) get half a row of breathing room off the
     * screen bottom instead of sitting flush. */
    int y = (draw_grid_anchor == 1) ? screen_height - menu_height - (int)(rowpix / 2) : (screen_height - menu_height)/2;
    if (draw_grid_anchor == 1)
        menu_height += (int)(rowpix / 2);   /* r77: panel bg reaches the screen edge; rows keep their padding */
    // padding
    int y_padding_header = header_height - title_height - 4*incl_header;//((header_height - CHARZ /* 8 is charset char width */)/2);
    int y_padding_footer = (footer_height - CHARZ /* 8 is charset char width */)/2;
    int y_padding = ((rowpix - CHARZ /* 8 is charset char width */)/2);
    int x_padding = 15;
    // build struct
    struct MenuCoords mc;
    for (int i = 0; i < cols; i++) {
        for (int j = 0; j < rows + footer; j++) {
            mc.grid[i][j].x = x + i * colpix;
            mc.grid[i][j].xp = x + i * colpix + x_padding;
            mc.grid[i][j].y = y + header_height + (j*rowpix);
            mc.grid[i][j].yp = y + header_height + (j*rowpix) + y_padding;
            if (j == rows) {
                // give the y padded coordinate for the footer to be nice
                mc.grid[i][j].yp = y + header_height + (j*rowpix) + y_padding_footer;
            }
        }
    }
    mc.cols = cols;
    mc.rows = rows;
    mc.colw = colpix;
    mc.rowh = rowpix;
    mc.x0 = x;			// perf B7: panel rect for full-width bands
    mc.panelw = menu_width;
    mc.headerh = header_height;
    // draw background
    Draw_FillGradientEx (x, y+header_height, menu_width, menu_height-header_height-footer_height, 23/255.0f, 29/255.0f, 60/255.0f, draw_grid_translucent ? 0.75f : 1.0f, 0.28f);   /* P2a round 4b: every grid menu same #171d3c, edge gradient deepened 0.15 -> 0.28 (matchmaking wanted more, user 2026-11-12; kept uniform because rule/map overlays stack on this panel) */
    // draw cursor
    if (cursor >= 0) {
        Draw_Cursor(mc.grid[0][0].x, mc.grid[0][cursor].y, colpix*cursor_cols, rowpix, true);
    }
    // draw header
    Draw_FillRGBA (x, y, menu_width, header_height, 20/255.0f, 25/255.0f, 44/255.0f, draw_grid_translucent ? 0.85f : 1.0f);   /* P2a: header darker than body, consistent */
    // print title — P2a round 4: header font (Archivo ExtraBold). Body menu
    // text is 14px TTF where old conchars drew at scale 1.0; same ratio here
    // (size and baseline drop both scale with title_scale, and the funnel
    // convention is y-param = old cell-top + 8, i.e. a baseline).
    Draw_TTFStringHeader (x + x_padding, y + y_padding_header + (int)(8*title_scale), title, 1,1,1,0.8, 14.0f * (float)title_scale);
    // draw footer
    if (footer)
        Draw_FillRGBA (x, mc.grid[0][mc.rows].y, menu_width, footer_height+1, 20/255.0f, 25/255.0f, 44/255.0f, draw_grid_translucent ? 0.85f : 1.0f);
    // draw borders
    Draw_FillRGBA (x, y, 1, menu_height, 20/255.0f, 25/255.0f, 44/255.0f, draw_grid_translucent ? 0.85f : 1.0f);
    Draw_FillRGBA (x+menu_width, y, 1, menu_height, 20/255.0f, 25/255.0f, 44/255.0f, draw_grid_translucent ? 0.85f : 1.0f);
    Draw_FillRGBA (x, y+menu_height, menu_width, 1, 20/255.0f, 25/255.0f, 44/255.0f, draw_grid_translucent ? 0.85f : 1.0f);
    return mc;
}

struct MenuCoords Draw_WindowGrid(char* title, int rows, float rowheight, int cols, float colwidth, float alpha, int cursor, float incl_footer) {
    return Draw_WindowGridBase(title, rows, rowheight, cols, colwidth, alpha, 1.0, BG_COLOR, 2, cursor, 1, incl_footer, 1.1, 0.0);
}

struct MenuCoords Draw_WindowGridOffset(char* title, int rows, float rowheight, int cols, float colwidth, float alpha, int cursor, float incl_footer, float off) {
    return Draw_WindowGridBase(title, rows, rowheight, cols, colwidth, alpha, 1.0, BG_COLOR, 2, cursor, 1, incl_footer, 1.1, off);
}

struct MenuCoords Draw_WindowGridLeft(char* title, int rows, float rowheight, int cols, float colwidth, float alpha, int cursor, float incl_footer, float incl_header) {
    return Draw_WindowGridBase(title, rows, rowheight, cols, colwidth, alpha, 0.8, BG_COLOR, 222, cursor, cols, incl_footer, incl_header, -1000);
}

void Draw_WindowPix(int x, int y, int bgwidth, int bgheight, char *str, float alpha)
{
    int top_margin = 20;
    int textmargin = (top_margin-CHARZ)/2;
    int side_margin = 1;
    int bottom_margin = 1;

    Draw_FillRGBA (x-side_margin, y-top_margin, bgwidth+(2*side_margin), bgheight+top_margin+bottom_margin, 20/255.0f, 25/255.0f, 44/255.0f, 0.85f);
    Draw_FillGradient (x, y, bgwidth, bgheight, 23/255.0f, 29/255.0f, 60/255.0f, 0.75f);

    D_PrintWhite(x+CHARZ, y-top_margin+textmargin, str);
}

/*
================
Draw_String -- johnfitz -- modified to call Draw_CharacterQuad
================
*/
void Draw_String (int x, int y, const char *str)
{
	if (y <= -8)
		return;			// totally off screen

	GL_Bind (char_texture);
	glBegin (GL_QUADS);

	while (*str)
	{
		if (*str != 32) //don't waste verts on spaces
			Draw_CharacterQuad (x, y, *str);
		str++;
		x += 8;
	}

	glEnd ();
}

/*
================
Draw_ColoredStringScale
Draw_ColoredString with scale parm
================
*/
float Draw_ColoredStringScale (int x, int y, const char *str, float r, float g, float b, float a, float s)
{
    float ydiff = 0;
    if (y <= -8)
        return;			// totally off screen

    glEnable (GL_BLEND);
    glColor4f(r, g, b, a);
    glDisable (GL_ALPHA_TEST);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    GL_Bind (char_texture);
    glBegin (GL_QUADS);

    while (*str)
    {
        if (*str != 32) //don't waste verts on spaces
            ydiff = Draw_CharacterQuadScale (x, y, *str, s);
        str++;
        x += 8*s;
    }

    glEnd ();

    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable (GL_ALPHA_TEST);
    glDisable (GL_BLEND);
    glColor4f (1,1,1,1);
    return ydiff;
}


/*
================
Draw_ColoredString
Assume that all rgba values are divided by 255 already
================
*/
void Draw_ColoredString (int x, int y, const char *str, float r, float g, float b, float a)
{
    if (y <= -8)
        return;			// totally off screen
    glEnable (GL_BLEND);
    glColor4f(r, g, b, a);
    glDisable (GL_ALPHA_TEST);
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    GL_Bind (char_texture);
    glBegin (GL_QUADS);
    while (*str)
    {
        if (*str != 32) //don't waste verts on spaces
            Draw_CharacterQuad (x, y, *str);
        str++;
        x += 8;
    }
    glEnd ();
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
    glEnable (GL_ALPHA_TEST);
    glDisable (GL_BLEND);
    glColor4f (1,1,1,1);
}

void Draw_Button(int x, int y, qpic_t *pic) {
    // - 4 on y to center it with text of character set vertical pixel size 8
    Draw_StretchPic(x, y - 4, pic, 16, 16);
}

void Draw_ButtonScaled(int x, int y, qpic_t *pic, float scale) {
    // - 4 on y to center it with text of character set vertical pixel size 8
    Draw_StretchPic(x, y - 4, pic, 16*scale, 16*scale);
}

/* ===================== r263: input glyphs =====================
 * BACKLOG.md section 5, phase 1. A hint asks "which key is bound to this
 * action?" and this draws that key: a runtime-drawn keycap, a little mouse
 * for mouse buttons, or the pad art the HUD already loads. No 104-key atlas,
 * no new assets, and nothing to keep in sync -- the binding lives in the
 * player's config, so rebinding changes the glyph on the next menu draw.
 */
static qboolean Glyph_IsPadKeynum (int keynum)
{
	if (keynum >= K_LTHUMB && keynum <= K_RTRIGGER)
		return true;
#ifdef VITA
	/* the d-pad reports as the arrow keynums, which is what the arm art is */
	if (keynum >= K_UPARROW && keynum <= K_RIGHTARROW)
		return true;
#endif
	return false;
}

static qboolean Glyph_IsMouseKeynum (int keynum)
{
	return (keynum >= K_MOUSE1 && keynum <= K_MOUSE3)
		|| (keynum >= K_MOUSE4 && keynum <= K_MOUSE5)
		|| keynum == K_MWHEELUP || keynum == K_MWHEELDOWN;
}

static qpic_t *Glyph_PadPic (int keynum)
{
	switch (keynum)
	{
	case K_ABUTTON:		return b_abutton;
	case K_BBUTTON:		return b_bbutton;
	case K_XBUTTON:		return b_xbutton;
	case K_YBUTTON:		return b_ybutton;
	case K_LSHOULDER:	return b_lshoulder;
	case K_RSHOULDER:	return b_rshoulder;
	case K_LTRIGGER:	return b_lt;
	case K_RTRIGGER:	return b_rt;
	case K_LTHUMB:		return b_lthumb;
	case K_RTHUMB:		return b_rthumb;
	case K_LEFTARROW:	return b_left;
	case K_RIGHTARROW:	return b_right;
	case K_UPARROW:		return b_up;
	case K_DOWNARROW:	return b_down;
	}
	return NULL;
}

/* r263b: real key names, not abbreviations -- the hint should read like the
 * key does ("Enter", "Esc", "Left"). Menu-only names stay short enough for a
 * 480px Vita menu and an "or" chain of three. */
static void Glyph_Label (int keynum, char *buf, int bufsz)
{
	const char	*s = NULL;
	int		i;

	if (keynum > 32 && keynum < 127)
	{
		buf[0] = (char)toupper (keynum);
		buf[1] = 0;
		return;
	}

	switch (keynum)
	{
	case K_SPACE:		s = "Space";	break;
	case K_ENTER:		s = "Enter";	break;
	case K_KP_ENTER:	s = "Enter";	break;
	case K_ESCAPE:		s = "Esc";	break;
	case K_TAB:		s = "Tab";	break;
	case K_BACKSPACE:	s = "Delete";	break;
	case K_UPARROW:		s = "Up";	break;
	case K_DOWNARROW:	s = "Down";	break;
	case K_LEFTARROW:	s = "Left";	break;
	case K_RIGHTARROW:	s = "Right";	break;
	case K_SHIFT:		s = "Shift";	break;
	case K_CTRL:		s = "Ctrl";	break;
	case K_ALT:		s = "Alt";	break;
	case K_INS:		s = "Ins";	break;
	case K_DEL:		s = "Del";	break;
	case K_PGUP:		s = "PgUp";	break;
	case K_PGDN:		s = "PgDn";	break;
	case K_HOME:		s = "Home";	break;
	case K_END:		s = "End";	break;
	}

	if (!s)
		s = Key_KeynumToString (keynum);	/* "F1".."F12", "Mouse4"... */

	for (i = 0; i < bufsz - 1 && s[i] && i < 12; i++)
		buf[i] = s[i];
	buf[i] = 0;
}

/* label + face size + cap width, shared by the width query and the drawing so
 * the two can never disagree */
/* r263b: measured (live capture, 3360x2100 device px) -- the body face draws
 * cap height at 0.479 * size. Both the label size and its baseline derive from
 * it, so a bigger font does not drift off centre again. */
#define GLYPH_CAP_RATIO	0.479f

static void Glyph_CapMetrics (int keynum, int h, char *label, int labelsz, float *fs, int *w)
{
	int	pad;

	Glyph_Label (keynum, label, labelsz);
	/* r263b: measured off a live capture, not guessed -- the body face draws
	 * cap height at 0.479 * size (a "size 16" menu line is 7.7px of cap), so
	 * a label that should read as 56% of the key height needs size 1.17*h.
	 * The old 0.72*h factor was computed from the wrong assumption and left
	 * the text tiny (user: "still too small font"). */
	*fs = (label[1] ? (float)h * 0.56f : (float)h * 0.64f) / GLYPH_CAP_RATIO;
	pad = (h * 32) / 100;
	if (pad < 3)
		pad = 3;
	*w = (int)(Draw_TTFWidth (label, *fs) + 0.5f) + 2 * pad;
	if (*w < h)
		*w = h;
}

/* r263c (user): the four arrow keys are hints in their own right (tab strips,
 * the lobby filter), and a cap reading "Left" is both wide and silly. Draw a
 * key with a triangle in it instead. */
static qboolean Glyph_IsArrowKeynum (int keynum)
{
	return (keynum == K_LEFTARROW || keynum == K_RIGHTARROW ||
		keynum == K_UPARROW || keynum == K_DOWNARROW);
}

int Draw_KeynumGlyphWidth (int keynum, int h)
{
	char	label[16];
	qpic_t	*pic;
	float	fs;
	int	w;

	if (keynum <= 0 || h <= 0)
		return 0;

	if (Glyph_IsPadKeynum (keynum))
	{
		pic = Glyph_PadPic (keynum);
		if (pic && pic->height > 0)
			return (int)((float)h * pic->width / pic->height + 0.5f);
		return 0;
	}

	if (Glyph_IsMouseKeynum (keynum))
		return h;

	if (Glyph_IsArrowKeynum (keynum))
		return h;			/* square: a triangle needs no label */

	Glyph_CapMetrics (keynum, h, label, sizeof (label), &fs, &w);
	return w;
}

/* the key body itself: chamfered rim, lit upper face, shaded lower face, seat
 * line -- shared by every cap so arrows and words look like one family */
static void Glyph_CapBody (int x, int y, int w, int h)
{
	int	water = (h * 42) / 100;	/* where the face stops being lit */

	/* r263b: an actual button -- the earlier flat frame read as an empty box
	 * and then as a grey web-form field; a two-tone face gives it depth. */
	Draw_FillRGBA (x + 1, y, w - 2, h, 0.50f, 0.55f, 0.70f, 1.0f);
	Draw_FillRGBA (x, y + 1, w, h - 2, 0.50f, 0.55f, 0.70f, 1.0f);
	Draw_FillRGBA (x + 1, y + 1, w - 2, water, 0.30f, 0.34f, 0.48f, 1.0f);
	Draw_FillRGBA (x + 1, y + 1 + water, w - 2, h - 2 - water, 0.22f, 0.25f, 0.37f, 1.0f);
	if (h >= 8)
		Draw_FillRGBA (x + 2, y + h - 2, w - 4, 1, 0.12f, 0.14f, 0.22f, 1.0f);
}

/* mouse buttons get a little silhouette with the pressed half lit, which reads
 * as "click" at 16px far better than the word "MOUSE1" */
static void Draw_MouseGlyph (int x, int y, int keynum, int h)
{
	int	bx = x + h * 3 / 16, by = y + h / 16;
	int	bw = h * 10 / 16, bh = h * 14 / 16;
	int	top = bh / 2;

	Draw_FillRGBA (bx - 1, by - 1, bw + 2, bh + 2, 0.50f, 0.55f, 0.70f, 1.0f);
	Draw_FillRGBA (bx, by, bw, bh, 0.07f, 0.09f, 0.13f, 1.0f);

	switch (keynum)
	{
	case K_MOUSE1:	/* left button */
		Draw_FillRGBA (bx + 1, by + 1, bw / 2 - 1, top - 1, 0.93f, 0.95f, 1.0f, 1.0f);
		break;
	case K_MOUSE2:	/* right button */
		Draw_FillRGBA (bx + bw / 2, by + 1, bw / 2 - 1, top - 1, 0.93f, 0.95f, 1.0f, 1.0f);
		break;
	case K_MOUSE3:	/* middle button */
		Draw_FillRGBA (bx + bw / 3, by + 1, bw / 3, top - 1, 0.93f, 0.95f, 1.0f, 1.0f);
		break;
	case K_MWHEELUP:
	case K_MWHEELDOWN:
		Draw_FillRGBA (bx + bw / 3, by + 1, bw / 3, top - 1, 0.85f, 0.72f, 0.32f, 1.0f);
		break;
	}

	Draw_FillRGBA (bx + bw / 2 - 1, by + 1, 1, top - 1, 0.62f, 0.66f, 0.72f, 1.0f);
}

/* a filled triangle inside the cap, one rect per row -- the TTF atlas is
 * ASCII-only, so "\x1b" arrows are not an option and the words "Left"/"Right"
 * are far too wide for a 34px tab slot */
static void Draw_ArrowTriangle (int x, int y, int w, int h, int keynum)
{
	int	cx = x + w / 2, cy = y + h / 2;
	int	s = (h * 27) / 100;		/* half extent inside the cap */
	int	dy, a, b;

	if (s < 2)
		s = 2;

	for (dy = -s; dy <= s; dy++)
	{
		if (keynum == K_LEFTARROW)
		{
			a = cx - s + (dy < 0 ? -dy : dy);
			b = cx + s;
		}
		else if (keynum == K_RIGHTARROW)
		{
			a = cx - s;
			b = cx + s - (dy < 0 ? -dy : dy);
		}
		else	/* up / down: half width grows away from the tip */
		{
			int	half = (dy + s) / 2;

			a = cx - half;
			b = cx + half;
		}
		if (keynum == K_UPARROW)
			Draw_FillRGBA (a, cy + dy, b - a + 1, 1, 0.97f, 0.98f, 1.0f, 1.0f);
		else
			Draw_FillRGBA (a, cy - dy, b - a + 1, 1, 0.97f, 0.98f, 1.0f, 1.0f);
	}
}

int Draw_KeynumGlyph (int x, int y, int keynum, int h)
{
	char	label[16];
	qpic_t	*pic;
	float	fs;
	int	w;

	w = Draw_KeynumGlyphWidth (keynum, h);
	if (w <= 0)
		return 0;

	if (Glyph_IsPadKeynum (keynum))
	{
		pic = Glyph_PadPic (keynum);
		if (pic)
		{
			glColor4f (0.6f, 0.6f, 0.6f, 1.0f);	/* r79b/r108 hint fade: rgb only, alpha stays 1 */
			Draw_StretchPic (x, y, pic, w, h);
			glColor4f (1, 1, 1, 1);
		}
		return w;
	}

	if (Glyph_IsMouseKeynum (keynum))
	{
		Draw_MouseGlyph (x, y, keynum, h);
		return w;
	}

	if (Glyph_IsArrowKeynum (keynum))
	{
		Glyph_CapBody (x, y, w, h);
		Draw_ArrowTriangle (x, y, w, h, keynum);
		return w;
	}

	Glyph_CapMetrics (keynum, h, label, sizeof (label), &fs, &w);
	Glyph_CapBody (x, y, w, h);

	/* r263b: Draw_TTFString's y is the BASELINE and its size is the cap
	 * height, so the label is centred by putting its cap centre on h/2:
	 * baseline = h/2 + cap/2, with cap = GLYPH_CAP_RATIO*size (measured --
	 * the imported font draws 0.479 of its requested size).
	 * Measured on screen at h=77 device px: label 52 tall, gap 12.7 above /
	 * 12.3 below, i.e. centred. No extra nudge term: any fudge added here
	 * pushes the cap down and was what kept it looking low. */
	Draw_TTFString (x + (int)((w - Draw_TTFWidth (label, fs)) * 0.5f + 0.5f),
		y + (int)((float)h * 0.5f + fs * (GLYPH_CAP_RATIO * 0.5f) + 0.5f),
		label, 0.97f, 0.98f, 1.0f, 1.0f, fs);

	return w;
}

/* an action: resolve the player's bind, draw whatever key it landed on */
int Draw_InputGlyphWidth (const char *cmd, int h)
{
	return Draw_KeynumGlyphWidth (Key_FindBindingForCommand (cmd), h);
}

int Draw_InputGlyph (int x, int y, const char *cmd, int h)
{
	return Draw_KeynumGlyph (x, y, Key_FindBindingForCommand (cmd), h);
}

/* a menu verb ("Back", "Select") is not a bind -- the menu handler owns it --
 * so the caller names the pad art and the key a desktop keyboard uses. */
int Draw_NavGlyphWidth (qpic_t *vita, int mackey, int h)
{
#ifdef VITA
	if (vita && vita->height > 0)
		return (int)((float)h * vita->width / vita->height + 0.5f);
#endif
	if (mackey)
		return Draw_KeynumGlyphWidth (mackey, h);
	if (vita && vita->height > 0)
		return (int)((float)h * vita->width / vita->height + 0.5f);
	return 0;
}

int Draw_NavGlyph (int x, int y, qpic_t *vita, int mackey, int h)
{
	int	w = Draw_NavGlyphWidth (vita, mackey, h);

	if (w <= 0)
		return 0;

#ifdef VITA
	if (vita)
	{
		glColor4f (0.6f, 0.6f, 0.6f, 1.0f);
		Draw_StretchPic (x, y, vita, w, h);
		glColor4f (1, 1, 1, 1);
		return w;
	}
#endif
	if (mackey)
	{
		Draw_KeynumGlyph (x, y, mackey, h);
		return w;
	}
	glColor4f (0.6f, 0.6f, 0.6f, 1.0f);
	Draw_StretchPic (x, y, vita, w, h);
	glColor4f (1, 1, 1, 1);
	return w;
}


/*
=============
Draw_StretchPic
=============
*/
void Draw_StretchPic (int x, int y, qpic_t *pic, int x_value, int y_value)
{
	glpic_t			*gl;
	int i;
	if (scrap_dirty)
		Scrap_Upload ();
	gl = (glpic_t *)pic->data;
	GL_Bind (gl->gltexture);
	glBegin (GL_QUADS);
//#ifdef VITA
//	glTexCoord2f (0, 0);
//	glVertex2f (x, y);
//	glTexCoord2f (1, 0);
//	glVertex2f (x+x_value, y);
//	glTexCoord2f (1, 1);
//	glVertex2f (x+x_value, y+y_value);
//	glTexCoord2f (0, 1);
//	glVertex2f (x, y+y_value);
//#else
	glTexCoord2f (gl->sl, gl->tl);
	glVertex2f (x, y);
	glTexCoord2f (gl->sh, gl->tl);
	glVertex2f (x+x_value, y);
	glTexCoord2f (gl->sh, gl->th);
	glVertex2f (x+x_value, y+y_value);
	glTexCoord2f (gl->sl, gl->th);
	glVertex2f (x, y+y_value);
//#endif
	glEnd ();
}

/*
=================
HUD_SCALE
One scaling model for the whole Solitude HUD. Design space is the Vita
native 960x544; every other viewport gets the uniform fit factor, and
scr_sbarscale remains the user's multiplier on top. On the Vita with
the default cvar this returns exactly 1.0 — zero behavior change there.
=================
*/
float HUD_SCALE (void)
{
	float fit = (float)glwidth / 960.0f;
	float fh  = (float)glheight / 544.0f;
	if (fh < fit)
		fit = fh;
	return fit * CLAMP (0.5f, scr_sbarscale.value, 4.0f);
}

struct PicAttr getHudPicAttr(float xpercent, float ypercent, qpic_t *pic) {
    int x_value = pic->width*HUD_SCALE();
    int y_value = pic->height*HUD_SCALE();
    int x = (xpercent*glwidth) - (xpercent*x_value);
    int y = (ypercent*glheight) - (ypercent*y_value);
    struct PicAttr attr = {.x = x, .y = y, .height = y_value, .width = x_value, .xpercent = xpercent, .ypercent = ypercent};
    return attr;
}

/*
=============
Draw_HudPic
 basically Draw_StretchPic and Draw_PicAlpha which also scaled with sbar scaling
=============
*/
void Draw_HudPic (struct PicAttr attr, qpic_t *pic)
{
    int x_value = attr.width;
    int y_value = attr.height;
    int x = attr.x;
    int y = attr.y;
    float xpercent = attr.xpercent;
    float ypercent = attr.ypercent;
    float alpha = 1;//scr_sbaralpha.value;
    glpic_t			*gl;

    if (alpha <= 1.0) {
        glEnable (GL_BLEND);
        glColor4f (1,1,1,alpha);
        glDisable (GL_ALPHA_TEST);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }

    if (scrap_dirty)
        Scrap_Upload ();
    gl = (glpic_t *)pic->data;
    GL_Bind (gl->gltexture);
    glBegin (GL_QUADS);
    glTexCoord2f (gl->sl, gl->tl);
    glVertex2f (x, y);
    glTexCoord2f (gl->sh, gl->tl);
    glVertex2f (x+x_value, y);
    glTexCoord2f (gl->sh, gl->th);
    glVertex2f (x+x_value, y+y_value);
    glTexCoord2f (gl->sl, gl->th);
    glVertex2f (x, y+y_value);
    glEnd ();

    if (alpha <= 1.0)
    {
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        glEnable(GL_ALPHA_TEST);
        glDisable (GL_BLEND);
        glColor4f (1,1,1,1);
    }
}

void Draw_HudSubPic (struct PicAttr attr, qpic_t *pic, float s1, float t1, float s2, float t2)
{
    glpic_t			*gl;
    int w = attr.width;
    int h = attr.height;
    int x = attr.x;
    int y = attr.y;
    s2 += s1;
    t2 += t1;
    float alpha = 1;

    if (alpha <= 1.0) {
        glEnable (GL_BLEND);
        glColor4f (1,1,1,alpha);
        glDisable (GL_ALPHA_TEST);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }


    if (scrap_dirty)
        Scrap_Upload ();
    gl = (glpic_t *)pic->data;
    GL_Bind (gl->gltexture);
    glBegin (GL_QUADS);
    glTexCoord2f (gl->sl*(1.0f-s1) + s1*gl->sh, gl->tl*(1.0f-t1) + t1*gl->th);
    glVertex2f (x, y);
    glTexCoord2f (gl->sl*(1.0f-s2) + s2*gl->sh, gl->tl*(1.0f-t1) + t1*gl->th);
    glVertex2f (x+w, y);
    glTexCoord2f (gl->sl*(1.0f-s2) + s2*gl->sh, gl->tl*(1.0f-t2) + t2*gl->th);
    glVertex2f (x+w, y+h);
    glTexCoord2f (gl->sl*(1.0f-s1) + s1*gl->sh, gl->tl*(1.0f-t2) + t2*gl->th);
    glVertex2f (x, y+h);
    glEnd ();

//    glTexCoord2f (gl->sl, gl->tl);
//    glVertex2f (x, y);
//    glTexCoord2f (gl->sh, gl->tl);
//    glVertex2f (x+x_value, y);
//    glTexCoord2f (gl->sh, gl->th);
//    glVertex2f (x+x_value, y+y_value);
//    glTexCoord2f (gl->sl, gl->th);
//    glVertex2f (x, y+y_value);
    if (alpha <= 1.0)
    {
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        glEnable(GL_ALPHA_TEST);
        glDisable (GL_BLEND);
        glColor4f (1,1,1,1);
    }
}

void Draw_MenuBg() {
    qpic_t *menu_bg;
    menu_bg = Draw_CachePic("gfx/MENU/menu_bg.tga");
    // Fill the whole MENU_STRETCH canvas (320*1.75 x 200*1.75). Was an
    // #ifdef'd Mac branch drawing a quarter at the bottom-left — the menu
    // background looked "offset" on desktop (2026-11-12).
    Draw_StretchPic(0, 0, menu_bg, 320 * MENU_SCALE, 200 * MENU_SCALE);
}

/*
=============
Draw_Pic -- johnfitz -- modified
=============
*/
void Draw_Pic (int x, int y, qpic_t *pic)
{
	glpic_t			*gl;

	if (scrap_dirty)
		Scrap_Upload ();
	gl = (glpic_t *)pic->data;
	GL_Bind (gl->gltexture);
	glBegin (GL_QUADS);
	glTexCoord2f (gl->sl, gl->tl);
	glVertex2f (x, y);
	glTexCoord2f (gl->sh, gl->tl);
	glVertex2f (x+pic->width, y);
	glTexCoord2f (gl->sh, gl->th);
	glVertex2f (x+pic->width, y+pic->height);
	glTexCoord2f (gl->sl, gl->th);
	glVertex2f (x, y+pic->height);
	glEnd ();
}

void Draw_SubPic (float x, float y, float w, float h, qpic_t *pic, float s1, float t1, float s2, float t2)
{
	glpic_t			*gl;

	s2 += s1;
	t2 += t1;

	if (scrap_dirty)
		Scrap_Upload ();
	gl = (glpic_t *)pic->data;
	GL_Bind (gl->gltexture);
	glBegin (GL_QUADS);
	glTexCoord2f (gl->sl*(1.0f-s1) + s1*gl->sh, gl->tl*(1.0f-t1) + t1*gl->th);
	glVertex2f (x, y);
	glTexCoord2f (gl->sl*(1.0f-s2) + s2*gl->sh, gl->tl*(1.0f-t1) + t1*gl->th);
	glVertex2f (x+w, y);
	glTexCoord2f (gl->sl*(1.0f-s2) + s2*gl->sh, gl->tl*(1.0f-t2) + t2*gl->th);
	glVertex2f (x+w, y+h);
	glTexCoord2f (gl->sl*(1.0f-s1) + s1*gl->sh, gl->tl*(1.0f-t2) + t2*gl->th);
	glVertex2f (x, y+h);
	glEnd ();
}

//Spike -- this is for CSQC to do fancy drawing.
void Draw_PicPolygon(qpic_t *pic, unsigned int numverts, polygonvert_t *verts)
{
	glpic_t			*gl;

	if (scrap_dirty)
		Scrap_Upload ();
	gl = (glpic_t *)pic->data;
	GL_Bind (gl->gltexture);
	glBegin (GL_TRIANGLE_FAN);
	while (numverts --> 0)
	{
		glColor4fv(verts->rgba);
		glTexCoord2f (gl->sl*(1.0f-verts->st[0]) + verts->st[0]*gl->sh, gl->tl*(1.0f-verts->st[1]) + verts->st[1]*gl->th);
		glVertex2f(verts->xy[0], verts->xy[1]);
		verts++;
	}
	glEnd ();
}

/*
=============
Draw_TransPicTranslate -- johnfitz -- rewritten to use texmgr to do translation

Only used for the player color selection menu
=============
*/
void Draw_TransPicTranslate (int x, int y, qpic_t *pic, int top, int bottom)
{
	static int oldtop = -2;
	static int oldbottom = -2;

	if (top != oldtop || bottom != oldbottom)
	{
		glpic_t *p = (glpic_t *)pic->data;
		gltexture_t *glt = p->gltexture;
		oldtop = top;
		oldbottom = bottom;
		TexMgr_ReloadImage (glt, top, bottom);
	}
	Draw_Pic (x, y, pic);
}

/*
================
Draw_ConsoleBackground -- johnfitz -- rewritten
================
*/
void Draw_ConsoleBackground (void)
{
	float alpha;

	alpha = (con_forcedup) ? 1.0f : scr_conalpha.value;

	GL_SetCanvas (CANVAS_CONSOLE); //in case this is called from weird places

	if (alpha <= 0.0f)
		return;

	/* r218 (user: "background just darkgrey (no console bg)") -- the conback
	 * mural is gone. Flat charcoal, faded by scr_conalpha exactly like the old
	 * picture was. */
	Draw_FillRGBA (0, 0, vid.conwidth, vid.conheight, 0.105f, 0.110f, 0.118f, alpha);
}


/*
=============
Draw_TileClear

This repeats a 64*64 tile graphic to fill the screen around a sized down
refresh window.
=============
*/
void Draw_TileClear (int x, int y, int w, int h)
{
	glpic_t	*gl;

	gl = (glpic_t *)draw_backtile->data;

	glColor3f (1,1,1);
	GL_Bind (gl->gltexture);
	glBegin (GL_QUADS);
	glTexCoord2f (((float)x)/64.0f, ((float)y)/64.0f);
	glVertex2f (x, y);
	glTexCoord2f ( ((float)(x+w))/64.0f, ((float)y)/64.0f);
	glVertex2f (x+w, y);
	glTexCoord2f ( ((float)(x+w))/64.0f, ((float)(y+h))/64.0f);
	glVertex2f (x+w, y+h);
	glTexCoord2f ( ((float)x)/64.0f, ((float)(y+h))/64.0f );
	glVertex2f (x, y+h);
	glEnd ();
}

#define new_min(x,y) (((x) >= (y)) ? (y) : (x))
void Draw_FillGradientEx (int x, int y, int w, int h, float r, float g, float b, float alpha, float edge)
{
    /* P2a round 4b: Draw_FillGradient with the edge-darkening strength as a
     * parameter — 'edge' is the fractional drop at t=+-.5 (the shared 0.15
     * profile lives in the wrapper below). Matchmaking/Firefight window
     * asked for more gradient (user 2026-11-12). r7: "needs more lines" —
     * bands 12px -> 5px wide so the ramp no longer reads as steps. */
    int bands = w / 5;
    int i, bw;
    if (bands < 16) bands = 16;
    if (bands > 128) bands = 128;
    bw = w / bands;
    for (i = 0; i < bands; i++)
    {
        float t = (float)(i*2 + 1) / (float)(bands*2) - 0.5f;   /* -.5..+.5 */
        float f = 1.0f - edge * (t*t) * 4.0f;                   /* (1-edge) edge -> 1.0 center */
        int xe = (i == bands-1) ? w : bw*(i+1);                 /* last band absorbs rounding */
        Draw_FillRGBA (x + bw*i, y, xe - bw*i, h, r*f, g*f, b*f, alpha);
    }
}

void Draw_FillGradient (int x, int y, int w, int h, float r, float g, float b, float alpha)
{
    /* P2a: smooth horizontal ramp — edges 15% darker than the middle,
     * parabolic profile in enough bands that adjacent steps are under
     * 1% brightness (the old 3-band version read as visible color blocks). */
    Draw_FillGradientEx (x, y, w, h, r, g, b, alpha, 0.15f);
}

void Draw_Cursor (int x, int y, int w, int h, bool focused)
{
    /* P2a: Halo-lobby look — selected row = translucent GOLD strip (user
     * hex direction; was the broken pulse: new_min(0.1,...) kept alpha <=
     * 0.1), unfocused = slate. r5: more translucent (0.40 -> 0.25) and the
     * gold now ramps instead of a flat slab. r6: 2x denser ramp (edge 0.45
     * -> 0.90, ends fall to ~10% brightness) and 2x stronger translucency
     * (0.25 -> 0.125). r7: middle still washed out the white font (user)
      * — gold base darkened 230/172/60 -> 165/122/42. */
    /* r58: slow pulse reinstated (the old one was removed in r4 because
     * new_min() clamped it to <=0.1). Sine period ~3.7s, alpha sweeps
     * 0.125 (the r6/r7 translucent base) up to 0.275 and back.
     * r58b: too subtle to see (user) -> 0.10..0.45 at ~2.9s. */
    if (focused)
    {
        /* r58c: the fork's 2D canvas blends GL_ONE, GL_ONE_MINUS_SRC_ALPHA
         * (premultiplied, premul_hud) -- glColor4f's alpha is IGNORED, so
         * opacity must be baked into rgb. That is why every alpha tweak,
         * including the r58b pulse, was invisible. */
        float pulse = 0.35f + 0.40f * (0.5f + 0.5f * sinf ((float)realtime * 2.2f));
        Draw_FillGradientEx (x, y, w, h,
            165/255.0f * pulse, 122/255.0f * pulse, 42/255.0f * pulse, pulse, 0.90f);
    }
    else
        Draw_FillRGBA (x, y, w, h, 0.235f, 0.251f, 0.275f, 0.5f);
}

/*
=============
Draw_Fill

Fills a box of pixels with a single color
=============
*/
void Draw_Fill (int x, int y, int w, int h, int c, float alpha) //johnfitz -- added alpha
{
	byte *pal = (byte *)d_8to24table; //johnfitz -- use d_8to24table instead of host_basepal

	glDisable (GL_TEXTURE_2D);
	glEnable (GL_BLEND); //johnfitz -- for alpha
	glDisable (GL_ALPHA_TEST); //johnfitz -- for alpha
	glColor4f (pal[c*4]/255.0, pal[c*4+1]/255.0, pal[c*4+2]/255.0, alpha); //johnfitz -- added alpha

	glBegin (GL_QUADS);
	glVertex2f (x,y);
	glVertex2f (x+w, y);
	glVertex2f (x+w, y+h);
	glVertex2f (x, y+h);
	glEnd ();

	glColor3f (1,1,1);
	glDisable (GL_BLEND); //johnfitz -- for alpha
	glEnable (GL_ALPHA_TEST); //johnfitz -- for alpha
	glEnable (GL_TEXTURE_2D);
}

/*
=============
Draw_FillRGBA

Float-color variant of Draw_Fill for menu/HUD panels whose curated
colors are not VGA palette indices (P2a). Same GL state recipe.
=============
*/
void Draw_FillRGBA (int x, int y, int w, int h, float r, float g, float b, float alpha)
{
	glDisable (GL_TEXTURE_2D);
	glEnable (GL_BLEND);
	glDisable (GL_ALPHA_TEST);
	glColor4f (r, g, b, alpha);

	glBegin (GL_QUADS);
	glVertex2f (x,y);
	glVertex2f (x+w, y);
	glVertex2f (x+w, y+h);
	glVertex2f (x, y+h);
	glEnd ();

	glColor3f (1,1,1);
	glDisable (GL_BLEND);
	glEnable (GL_ALPHA_TEST);
	glEnable (GL_TEXTURE_2D);
}

/*
================
Draw_FadeScreen -- johnfitz -- revised
================
*/
void Draw_FadeScreen (void)
{
	GL_SetCanvas (CANVAS_DEFAULT);

	glEnable (GL_BLEND);
	glDisable (GL_ALPHA_TEST);
	glDisable (GL_TEXTURE_2D);
	glColor4f (0, 0, 0, 0.5);
	glBegin (GL_QUADS);

	glVertex2f (0,0);
	glVertex2f (glwidth, 0);
	glVertex2f (glwidth, glheight);
	glVertex2f (0, glheight);

	glEnd ();
	glColor4f (1,1,1,1);
	glEnable (GL_TEXTURE_2D);
	glEnable (GL_ALPHA_TEST);
	glDisable (GL_BLEND);

	Sbar_Changed();
}

/*
================
GL_SetCanvas -- johnfitz -- support various canvas types
================
*/
void GL_SetCanvas (canvastype newcanvas)
{
	extern vrect_t scr_vrect;
	float s;
	int lines;

	if (newcanvas == currentcanvas)
		return;

	currentcanvas = newcanvas;

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity ();

	switch(newcanvas)
	{
	case CANVAS_DEFAULT:
		glOrtho (0, glwidth, glheight, 0, -99999, 99999);
		glViewport (glx, gly, glwidth, glheight);
		break;
	case CANVAS_CONSOLE:
		lines = vid.conheight - (scr_con_current * vid.conheight / glheight);
		glOrtho (0, vid.conwidth, vid.conheight + lines, lines, -99999, 99999);
		glViewport (glx, gly, glwidth, glheight);
		break;
	case CANVAS_MENU:
		s = q_min((float)glwidth / 320.0, (float)glheight / 200.0);
		s = CLAMP (1.0, scr_menuscale.value, s);
		// ericw -- doubled width to 640 to accommodate long keybindings
		glOrtho (0, 640, 200, 0, -99999, 99999);
		glViewport (glx + (glwidth - 320*s) / 2, gly + (glheight - 200*s) / 2, 640*s, 200*s);
		break;
		/* r61c: CANVAS_LB - same viewport as CANVAS_MENU but the ortho window is
		 * shrunk 1/1.2 about the visible centre (virtual 160,100), so everything drawn
		 * in menu coordinates magnifies uniformly 1.2x with no per-constant scaling. */
	case CANVAS_LB:
	{ // r61c-2: zoom is a live cvar so it can be tuned from the console with Tab held
		float z = CLAMP (1.0, lb_scale.value, 3.0);
		/* r75b: proportional like the rebased team board -- the old
		 * scr_menuscale clamp froze s at 2 px/unit, which read right at
		 * 960x544 but tiny at large resolutions. 2.0 * glheight/544
		 * reproduces the approved Vita-size look and scales with it. */
		s = 1.6f * (float)glheight / 544.0f;	/* r75c: 0.8x per user verdict */
		/* r61c-3 (the look the user approved in 26ae44d0): anchor on the LB
		 * content horizontally (rows+header span x 91..228, center 160) with
		 * the TOP edge fixed at 16.7,
		 * so header + score column always survive whatever lb_scale is. */
		glOrtho ((double)(160.0f - 160.0f/z), (double)(160.0f - 160.0f/z + 640.0f/z),
		        (double)(16.6667f + 200.0f/z), (double)(16.6667f), -99999, 99999);
		glViewport (glx + (glwidth - 320*s) / 2, gly + (glheight - 200*s) / 2, 640*s, 200*s);
		break;
	}
	case CANVAS_MENUQC:
		s = q_min((float)glwidth / 320.0, (float)glheight / 200.0);
		s = CLAMP (1.0, scr_menuscale.value, s);
		glOrtho (0, glwidth/s, glheight/s, 0, -99999, 99999);
		glViewport (glx, gly, glwidth, glheight);
		break;
    case CANVAS_MENU_STRETCH:
        glOrtho (0, 320*MENU_SCALE, 200*MENU_SCALE, 0, -99999, 99999);
        glViewport (glx, gly, glwidth, glheight);
        break;
	case CANVAS_CSQC:
		s = CLAMP (1.0, scr_sbarscale.value, (float)glwidth / 320.0);
		glOrtho (0, glwidth/s, glheight/s, 0, -99999, 99999);
		glViewport (glx, gly, glwidth, glheight);
		break;
	case CANVAS_SBAR:
        s = CLAMP (1.0, scr_sbarscale.value, (float)glwidth / 320.0);
        glOrtho (0, 320, 48, 0, -99999, 99999);
        glViewport (glx + (glwidth - 320*s) / 2, gly, 320*s, 48*s);
		break;
	case CANVAS_WARPIMAGE:
		glOrtho (0, 128, 0, 128, -99999, 99999);
		glViewport (glx, gly+glheight-gl_warpimagesize, gl_warpimagesize, gl_warpimagesize);
		break;
	case CANVAS_CROSSHAIR: //0,0 is center of viewport
		s = CLAMP (1.0, scr_crosshairscale.value, 10.0);
		glOrtho (scr_vrect.width/-2/s, scr_vrect.width/2/s, scr_vrect.height/2/s, scr_vrect.height/-2/s, -99999, 99999);
		glViewport (scr_vrect.x, glheight - scr_vrect.y - scr_vrect.height, scr_vrect.width & ~1, scr_vrect.height & ~1);
		break;
	case CANVAS_BOTTOMLEFT: //used by devstats
		s = (float)glwidth/vid.conwidth; //use console scale
		glOrtho (0, 320, 200, 0, -99999, 99999);
		glViewport (glx, gly, 320*s, 200*s);
		break;
	case CANVAS_BOTTOMRIGHT: //used by fps/clock
		s = (float)glwidth/vid.conwidth; //use console scale
		glOrtho (0, 320, 200, 0, -99999, 99999);
		glViewport (glx+glwidth-320*s, gly, 320*s, 200*s);
		break;
	case CANVAS_TOPRIGHT: //used by disc
		s = 1;
		glOrtho (0, 320, 200, 0, -99999, 99999);
		glViewport (glx+glwidth-320*s, gly+glheight-200*s, 320*s, 200*s);
		break;
	default:
		Sys_Error ("GL_SetCanvas: bad canvas type");
	}

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity ();
}

/*
================
GL_Set2D -- johnfitz -- rewritten
================
*/
void GL_Set2D (void)
{
	currentcanvas = CANVAS_INVALID;
	GL_SetCanvas (CANVAS_DEFAULT);

	glDisable (GL_DEPTH_TEST);
	glDisable (GL_CULL_FACE);

	if (premul_hud)
	{
		glEnable (GL_BLEND);
		glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	}
	else
	{
		glDisable (GL_BLEND);
		glEnable (GL_ALPHA_TEST);
	}
	glColor4f (1,1,1,1);
}
