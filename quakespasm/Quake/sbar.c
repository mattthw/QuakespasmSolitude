/*
Copyright (C) 1996-2001 Id Software, Inc.
Copyright (C) 2002-2009 John Fitzgibbons and others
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
// sbar.c -- status bar code

#include "quakedef.h"

extern	qboolean premul_hud;
int		sb_updates;		// if >= vid.numpages, no update needed

#define STAT_MINUS		10	// num frame for '-' stats digit

qpic_t		*sb_nums[2][11];
qpic_t		*sb_colon, *sb_slash;
qpic_t		*sb_ibar;
qpic_t		*sb_sbar;
qpic_t		*sb_scorebar;

qpic_t		*sb_weapons[7][8];   // 0 is active, 1 is owned, 2-5 are flashes
qpic_t		*sb_ammo[4];
qpic_t		*sb_sigil[4];
qpic_t		*sb_armor[3];
qpic_t		*sb_items[32];

qpic_t		*sb_faces[7][2];		// 0 is gibbed, 1 is dead, 2-6 are alive
							// 0 is static, 1 is temporary animation
qpic_t		*sb_face_invis;
qpic_t		*sb_face_quad;
qpic_t		*sb_face_invuln;
qpic_t		*sb_face_invis_invuln;

qboolean	sb_showscores;

int		sb_lines;			// scan lines to draw

qpic_t		*rsb_invbar[2];
qpic_t		*rsb_weapons[5];
qpic_t		*rsb_items[2];
qpic_t		*rsb_ammo[3];
qpic_t		*rsb_teambord;		// PGM 01/19/97 - team color border

//MED 01/04/97 added two more weapons + 3 alternates for grenade launcher
qpic_t		*hsb_weapons[7][5];   // 0 is active, 1 is owned, 2-5 are flashes
//MED 01/04/97 added array to simplify weapon parsing
int		hipweapons[4] = {HIT_LASER_CANNON_BIT,HIT_MJOLNIR_BIT,4,HIT_PROXIMITY_GUN_BIT};
//MED 01/04/97 added hipnotic items array
qpic_t		*hsb_items[2];

//spike -- fix -game hipnotic by autodetecting hud types. the fte protocols will deal with the networking issue, other than demos, anyway
static int hudtype;
#define hipnotic (hudtype==1)
#define rogue (hudtype==2)

void Sbar_MiniDeathmatchOverlay (void);
void Sbar_DeathmatchOverlay (void);
void M_DrawPic (int x, int y, qpic_t *pic);

qboolean Sbar_CSQCCommand(void)
{
	qboolean ret = false;
	if (cl.qcvm.extfuncs.CSQC_ConsoleCommand)
	{
		PR_SwitchQCVM(&cl.qcvm);
		G_INT(OFS_PARM0) = PR_MakeTempString(Cmd_Argv(0));
		PR_ExecuteProgram(cl.qcvm.extfuncs.CSQC_ConsoleCommand);
		ret = G_FLOAT(OFS_RETURN);
		PR_SwitchQCVM(NULL);
	}
	return ret;
}

/*
===============
Sbar_ShowScores

Tab key down
===============
*/
void Sbar_ShowScores (void)
{
	Sbar_CSQCCommand();
	if (sb_showscores)
		return;
	sb_showscores = true;
	sb_updates = 0;
}

/*
===============
Sbar_DontShowScores

Tab key up
===============
*/
void Sbar_DontShowScores (void)
{
	Sbar_CSQCCommand();
	sb_showscores = false;
	sb_updates = 0;
}

/*
===============
Sbar_Changed
===============
*/
void Sbar_Changed (void)
{
	sb_updates = 0;	// update next frame
}


qpic_t *Sbar_CheckPicFromWad (const char *name)
{
	extern qpic_t *pic_nul;
	qpic_t *r;
	lumpinfo_t *info;
	if (!hudtype)
		return pic_nul;	//one already failed, don't waste cpu
	if (!W_GetLumpName(name, &info))
		r = pic_nul;
	else
		r = Draw_PicFromWad(name);
	if (r == pic_nul)
		hudtype = 0;
	return r;
}
/*
===============
Sbar_LoadPics -- johnfitz -- load all the sbar pics
===============
*/
void Sbar_LoadPics (void)
{
	int		i;

	for (i = 0; i < 10; i++)
	{
		sb_nums[0][i] = Draw_PicFromWad (va("num_%i",i));
		sb_nums[1][i] = Draw_PicFromWad (va("anum_%i",i));
	}

	sb_nums[0][10] = Draw_PicFromWad ("num_minus");
	sb_nums[1][10] = Draw_PicFromWad ("anum_minus");

	sb_colon = Draw_PicFromWad ("num_colon");
	sb_slash = Draw_PicFromWad ("num_slash");

	sb_weapons[0][0] = Draw_PicFromWad ("inv_shotgun");
	sb_weapons[0][1] = Draw_PicFromWad ("inv_sshotgun");
	sb_weapons[0][2] = Draw_PicFromWad ("inv_nailgun");
	sb_weapons[0][3] = Draw_PicFromWad ("inv_snailgun");
	sb_weapons[0][4] = Draw_PicFromWad ("inv_rlaunch");
	sb_weapons[0][5] = Draw_PicFromWad ("inv_srlaunch");
	sb_weapons[0][6] = Draw_PicFromWad ("inv_lightng");

	sb_weapons[1][0] = Draw_PicFromWad ("inv2_shotgun");
	sb_weapons[1][1] = Draw_PicFromWad ("inv2_sshotgun");
	sb_weapons[1][2] = Draw_PicFromWad ("inv2_nailgun");
	sb_weapons[1][3] = Draw_PicFromWad ("inv2_snailgun");
	sb_weapons[1][4] = Draw_PicFromWad ("inv2_rlaunch");
	sb_weapons[1][5] = Draw_PicFromWad ("inv2_srlaunch");
	sb_weapons[1][6] = Draw_PicFromWad ("inv2_lightng");

	for (i = 0; i < 5; i++)
	{
		sb_weapons[2+i][0] = Draw_PicFromWad (va("inva%i_shotgun",i+1));
		sb_weapons[2+i][1] = Draw_PicFromWad (va("inva%i_sshotgun",i+1));
		sb_weapons[2+i][2] = Draw_PicFromWad (va("inva%i_nailgun",i+1));
		sb_weapons[2+i][3] = Draw_PicFromWad (va("inva%i_snailgun",i+1));
		sb_weapons[2+i][4] = Draw_PicFromWad (va("inva%i_rlaunch",i+1));
		sb_weapons[2+i][5] = Draw_PicFromWad (va("inva%i_srlaunch",i+1));
		sb_weapons[2+i][6] = Draw_PicFromWad (va("inva%i_lightng",i+1));
	}

	sb_ammo[0] = Draw_PicFromWad ("sb_shells");
	sb_ammo[1] = Draw_PicFromWad ("sb_nails");
	sb_ammo[2] = Draw_PicFromWad ("sb_rocket");
	sb_ammo[3] = Draw_PicFromWad ("sb_cells");

	sb_armor[0] = Draw_PicFromWad ("sb_armor1");
	sb_armor[1] = Draw_PicFromWad ("sb_armor2");
	sb_armor[2] = Draw_PicFromWad ("sb_armor3");

	sb_items[0] = Draw_PicFromWad ("sb_key1");
	sb_items[1] = Draw_PicFromWad ("sb_key2");
	sb_items[2] = Draw_PicFromWad ("sb_invis");
	sb_items[3] = Draw_PicFromWad ("sb_invuln");
	sb_items[4] = Draw_PicFromWad ("sb_suit");
	sb_items[5] = Draw_PicFromWad ("sb_quad");

	sb_sigil[0] = Draw_PicFromWad ("sb_sigil1");
	sb_sigil[1] = Draw_PicFromWad ("sb_sigil2");
	sb_sigil[2] = Draw_PicFromWad ("sb_sigil3");
	sb_sigil[3] = Draw_PicFromWad ("sb_sigil4");

	sb_faces[4][0] = Draw_PicFromWad ("face1");
	sb_faces[4][1] = Draw_PicFromWad ("face_p1");
	sb_faces[3][0] = Draw_PicFromWad ("face2");
	sb_faces[3][1] = Draw_PicFromWad ("face_p2");
	sb_faces[2][0] = Draw_PicFromWad ("face3");
	sb_faces[2][1] = Draw_PicFromWad ("face_p3");
	sb_faces[1][0] = Draw_PicFromWad ("face4");
	sb_faces[1][1] = Draw_PicFromWad ("face_p4");
	sb_faces[0][0] = Draw_PicFromWad ("face5");
	sb_faces[0][1] = Draw_PicFromWad ("face_p5");

	sb_face_invis = Draw_PicFromWad ("face_invis");
	sb_face_invuln = Draw_PicFromWad ("face_invul2");
	sb_face_invis_invuln = Draw_PicFromWad ("face_inv2");
	sb_face_quad = Draw_PicFromWad ("face_quad");

	sb_sbar = Draw_PicFromWad2 ("sbar", TEXPREF_PAD|TEXPREF_NOPICMIP);
	sb_ibar = Draw_PicFromWad2 ("ibar", TEXPREF_PAD|TEXPREF_NOPICMIP);
	sb_scorebar = Draw_PicFromWad ("scorebar");

	hudtype = 0;

//MED 01/04/97 added new hipnotic weapons
	if (!hudtype)
	{
		hudtype = 1;
		hsb_weapons[0][0] = Sbar_CheckPicFromWad ("inv_laser");
		hsb_weapons[0][1] = Sbar_CheckPicFromWad ("inv_mjolnir");
		hsb_weapons[0][2] = Sbar_CheckPicFromWad ("inv_gren_prox");
		hsb_weapons[0][3] = Sbar_CheckPicFromWad ("inv_prox_gren");
		hsb_weapons[0][4] = Sbar_CheckPicFromWad ("inv_prox");

		hsb_weapons[1][0] = Sbar_CheckPicFromWad ("inv2_laser");
		hsb_weapons[1][1] = Sbar_CheckPicFromWad ("inv2_mjolnir");
		hsb_weapons[1][2] = Sbar_CheckPicFromWad ("inv2_gren_prox");
		hsb_weapons[1][3] = Sbar_CheckPicFromWad ("inv2_prox_gren");
		hsb_weapons[1][4] = Sbar_CheckPicFromWad ("inv2_prox");

		for (i = 0; i < 5; i++)
		{
			hsb_weapons[2+i][0] = Sbar_CheckPicFromWad (va("inva%i_laser",i+1));
			hsb_weapons[2+i][1] = Sbar_CheckPicFromWad (va("inva%i_mjolnir",i+1));
			hsb_weapons[2+i][2] = Sbar_CheckPicFromWad (va("inva%i_gren_prox",i+1));
			hsb_weapons[2+i][3] = Sbar_CheckPicFromWad (va("inva%i_prox_gren",i+1));
			hsb_weapons[2+i][4] = Sbar_CheckPicFromWad (va("inva%i_prox",i+1));
		}

		hsb_items[0] = Sbar_CheckPicFromWad ("sb_wsuit");
		hsb_items[1] = Sbar_CheckPicFromWad ("sb_eshld");
	}

	if (!hudtype)
	{
		hudtype = 2;
		rsb_invbar[0] = Sbar_CheckPicFromWad ("r_invbar1");
		rsb_invbar[1] = Sbar_CheckPicFromWad ("r_invbar2");

		rsb_weapons[0] = Sbar_CheckPicFromWad ("r_lava");
		rsb_weapons[1] = Sbar_CheckPicFromWad ("r_superlava");
		rsb_weapons[2] = Sbar_CheckPicFromWad ("r_gren");
		rsb_weapons[3] = Sbar_CheckPicFromWad ("r_multirock");
		rsb_weapons[4] = Sbar_CheckPicFromWad ("r_plasma");

		rsb_items[0] = Sbar_CheckPicFromWad ("r_shield1");
		rsb_items[1] = Sbar_CheckPicFromWad ("r_agrav1");

// PGM 01/19/97 - team color border
		rsb_teambord = Sbar_CheckPicFromWad ("r_teambord");
// PGM 01/19/97 - team color border

		rsb_ammo[0] = Sbar_CheckPicFromWad ("r_ammolava");
		rsb_ammo[1] = Sbar_CheckPicFromWad ("r_ammomulti");
		rsb_ammo[2] = Sbar_CheckPicFromWad ("r_ammoplasma");
	}
}

/*
===============
Sbar_Init -- johnfitz -- rewritten
===============
*/
void Sbar_Init (void)
{
	Cmd_AddCommand ("+showscores", Sbar_ShowScores);
	Cmd_AddCommand ("-showscores", Sbar_DontShowScores);

	Sbar_LoadPics ();
}


//=============================================================================

// drawing routines are relative to the status bar location

/*
=============
Sbar_DrawPic -- johnfitz -- rewritten now that GL_SetCanvas is doing the work
=============
*/
void Sbar_DrawPic (int x, int y, qpic_t *pic)
{
	Draw_Pic (x, y + 24, pic);
}

/*
=============
Sbar_DrawPicAlpha -- johnfitz
=============
*/
void Sbar_DrawPicAlpha (int x, int y, qpic_t *pic, float alpha)
{
	if (premul_hud)
	{
		glColor4f(alpha,alpha,alpha,alpha);
		Draw_Pic (x, y + 24, pic);
		glColor4f(1,1,1,1);
	}
	else
	{
		glDisable (GL_ALPHA_TEST);
		glEnable (GL_BLEND);
		glColor4f(1,1,1,alpha);
		Draw_Pic (x, y + 24, pic);
		glColor4f(1,1,1,1); // ericw -- changed from glColor3f to work around intel 855 bug with "r_oldwater 0" and "scr_sbaralpha 0"
		glDisable (GL_BLEND);
		glEnable (GL_ALPHA_TEST);
	}
}

/*
================
Sbar_DrawCharacter -- johnfitz -- rewritten now that GL_SetCanvas is doing the work
================
*/
void Sbar_DrawCharacter (int x, int y, int num)
{
	Draw_Character (x, y + 24, num);
}

/*
================
Sbar_DrawString -- johnfitz -- rewritten now that GL_SetCanvas is doing the work
================
*/
void Sbar_DrawString (int x, int y, const char *str)
{
	Draw_String (x, y + 24, str);
}

/*
===============
Sbar_DrawScrollString -- johnfitz

scroll the string inside a glscissor region
===============
*/
void Sbar_DrawScrollString (int x, int y, int width, const char *str)
{
	float scale;
	int len, ofs, left;

	scale = CLAMP (1.0, scr_sbarscale.value, (float)glwidth / 320.0);
	left = x * scale;
	if (cl.gametype != GAME_DEATHMATCH)
		left += (((float)glwidth - 320.0 * scale) / 2);

	glEnable (GL_SCISSOR_TEST);
	glScissor (left, 0, width * scale, glheight);

	len = strlen(str)*8 + 40;
	ofs = ((int)(realtime*30))%len;
	Sbar_DrawString (x - ofs, y, str);
	Sbar_DrawCharacter (x - ofs + len - 32, y, '/');
	Sbar_DrawCharacter (x - ofs + len - 24, y, '/');
	Sbar_DrawCharacter (x - ofs + len - 16, y, '/');
	Sbar_DrawString (x - ofs + len, y, str);

	glDisable (GL_SCISSOR_TEST);
}

/*
=============
Sbar_itoa
=============
*/
int Sbar_itoa (int num, char *buf)
{
	char	*str;
	int	pow10;
	int	dig;

	str = buf;

	if (num < 0)
	{
		*str++ = '-';
		num = -num;
	}

	for (pow10 = 10 ; num >= pow10 ; pow10 *= 10)
		;

	do
	{
		pow10 /= 10;
		dig = num/pow10;
		*str++ = '0'+dig;
		num -= dig*pow10;
	} while (pow10 != 1);

	*str = 0;

	return str-buf;
}


/*
=============
Sbar_DrawNum
=============
*/
void Sbar_DrawNum (int x, int y, int num, int digits, int color)
{
	char	str[12];
	char	*ptr;
	int	l, frame;

	num = q_min(999,num); //johnfitz -- cap high values rather than truncating number

	l = Sbar_itoa (num, str);
	ptr = str;
	if (l > digits)
		ptr += (l-digits);
	if (l < digits)
		x += (digits-l)*24;

	while (*ptr)
	{
		if (*ptr == '-')
			frame = STAT_MINUS;
		else
			frame = *ptr -'0';

		Sbar_DrawPic (x,y,sb_nums[color][frame]); //johnfitz -- DrawTransPic is obsolete
		x += 24;
		ptr++;
	}
}

//=============================================================================

int		fragsort[MAX_SCOREBOARD];

char		scoreboardtext[MAX_SCOREBOARD][20];
int		scoreboardtop[MAX_SCOREBOARD];
int		scoreboardbottom[MAX_SCOREBOARD];
int		scoreboardcount[MAX_SCOREBOARD];
int		scoreboardlines;

/*
===============
Sbar_SortFrags
===============
*/
void Sbar_SortFrags (void)
{
	int		i, j, k;

// sort by frags
	scoreboardlines = 0;
	for (i = 0; i < cl.maxclients; i++)
	{
		if (cl.scores[i].name[0])
		{
			fragsort[scoreboardlines] = i;
			scoreboardlines++;
		}
	}

	for (i = 0; i < scoreboardlines; i++)
	{
		for (j = 0; j < scoreboardlines - 1 - i; j++)
		{
			if (cl.scores[fragsort[j]].frags < cl.scores[fragsort[j+1]].frags)
			{
				k = fragsort[j];
				fragsort[j] = fragsort[j+1];
				fragsort[j+1] = k;
			}
		}
	}
}

int	Sbar_ColorForMap (int m)
{
	return m < 128 ? m + 8 : m + 8;
}

/*
===============
Sbar_UpdateScoreboard
===============
*/
void Sbar_UpdateScoreboard (void)
{
	int		i, k;
	int		top, bottom;
	scoreboard_t	*s;

	Sbar_SortFrags ();

// draw the text
	memset (scoreboardtext, 0, sizeof(scoreboardtext));

	for (i = 0; i < scoreboardlines; i++)
	{
		k = fragsort[i];
		s = &cl.scores[k];
		sprintf (&scoreboardtext[i][1], "%3i %s", s->frags, s->name);

		top = s->colors & 0xf0;
		bottom = (s->colors & 15) <<4;
		scoreboardtop[i] = Sbar_ColorForMap (top);
		scoreboardbottom[i] = Sbar_ColorForMap (bottom);
	}
}

/*
===============
Sbar_SoloScoreboard -- johnfitz -- new layout
===============
*/
void Sbar_SoloScoreboard (void)
{
	char	str[256];
	int	minutes, seconds, tens, units;
	int	len;

	sprintf (str,"Kills: %i/%i", cl.stats[STAT_MONSTERS], cl.stats[STAT_TOTALMONSTERS]);
	Sbar_DrawString (8, 12, str);

	sprintf (str,"Secrets: %i/%i", cl.stats[STAT_SECRETS], cl.stats[STAT_TOTALSECRETS]);
	Sbar_DrawString (312 - strlen(str)*8, 12, str);

	if (!fitzmode)
	{ /* QuakeSpasm customization: */
		q_snprintf (str, sizeof(str), "skill %i", (int)(skill.value + 0.5));
		Sbar_DrawString (160 - strlen(str)*4, 12, str);

		q_snprintf (str, sizeof(str), "%s (%s)", cl.levelname, cl.mapname);
		len = strlen (str);
		if (len > 40)
			Sbar_DrawScrollString (0, 4, 320, str);
		else
			Sbar_DrawString (160 - len*4, 4, str);
		return;
	}
	minutes = cl.time / 60;
	seconds = cl.time - 60*minutes;
	tens = seconds / 10;
	units = seconds - 10*tens;
	sprintf (str,"%i:%i%i", minutes, tens, units);
	Sbar_DrawString (160 - strlen(str)*4, 12, str);

	len = strlen (cl.levelname);
	if (len > 40)
		Sbar_DrawScrollString (0, 4, 320, cl.levelname);
	else
		Sbar_DrawString (160 - len*4, 4, cl.levelname);
}

/*
===============
Sbar_DrawScoreboard
===============
*/
void Sbar_DrawScoreboard (void)
{
//	Sbar_SoloScoreboard ();
	if (cl.gametype == GAME_DEATHMATCH) {
		HUD_DrawShield ();	/* P2a: keep the bubble behind the leaderboard */
		Sbar_DeathmatchOverlay ();
	}
}

//=============================================================================

/*
===============
Sbar_DrawInventory
===============
*/
void Sbar_DrawInventory (void)
{
	int	i, val;
	char	num[6];
	float	time;
	int	flashon;

    /* r95b: HUD_Draw() used to be called from here (via the fork's
     * health-gated hack). That put the whole HUD behind this
     * function's "viewsize < 110" gate in Sbar_Draw -- viewsize is
     * CVAR_ARCHIVE, and a stale 120 (screenshot-mode bind) silently
     * blanked health/weapon/radar while ALIVE. HUD_Draw now has its
     * own call site in Sbar_Draw with no viewsize/health wrapper. */
}

//=============================================================================

/*
===============
Sbar_DrawFrags -- johnfitz -- heavy revision
===============
*/
void Sbar_DrawFrags (void)
{
	int	numscores, i, x, color;
	char	num[12];
	scoreboard_t	*s;

	Sbar_SortFrags ();

// draw the text
	numscores = q_min(scoreboardlines, 4);

	for (i = 0, x = 184; i<numscores; i++, x += 32)
	{
		s = &cl.scores[fragsort[i]];
		if (!s->name[0])
			continue;

	// top color
		color = s->colors & 0xf0;
		color = Sbar_ColorForMap (color);
		Draw_Fill (x + 10, 1, 28, 4, color, 1);

	// bottom color
		color = (s->colors & 15)<<4;
		color = Sbar_ColorForMap (color);
		Draw_Fill (x + 10, 5, 28, 3, color, 1);

	// number
		sprintf (num, "%3i", s->frags);
		Sbar_DrawCharacter (x + 12, -24, num[0]);
		Sbar_DrawCharacter (x + 20, -24, num[1]);
		Sbar_DrawCharacter (x + 28, -24, num[2]);

	// brackets
		if (fragsort[i] == cl.viewentity - 1)
		{
			Sbar_DrawCharacter (x + 6, -24, 16);
			Sbar_DrawCharacter (x + 32, -24, 17);
		}
	}
}

//=============================================================================


/*
===============
Sbar_DrawFace
===============
*/
void Sbar_DrawFace (void)
{
	int	f, anim;

// PGM 01/19/97 - team color drawing
// PGM 03/02/97 - fixed so color swatch only appears in CTF modes
	if (rogue && (cl.maxclients != 1) && (teamplay.value>3) && (teamplay.value<7))
	{
		int	top, bottom;
		int	xofs;
		char	num[12];
		scoreboard_t	*s;

		s = &cl.scores[cl.viewentity - 1];
		// draw background
		top = s->colors & 0xf0;
		bottom = (s->colors & 15)<<4;
		top = Sbar_ColorForMap (top);
		bottom = Sbar_ColorForMap (bottom);

		if (cl.gametype == GAME_DEATHMATCH)
			xofs = 113;
		else
			xofs = ((vid.width - 320)>>1) + 113;

		Sbar_DrawPic (112, 0, rsb_teambord);
		Draw_Fill (xofs, /*vid.height-*/24+3, 22, 9, top, 1); //johnfitz -- sbar coords are now relative
		Draw_Fill (xofs, /*vid.height-*/24+12, 22, 9, bottom, 1); //johnfitz -- sbar coords are now relative

		// draw number
		f = s->frags;
		sprintf (num, "%3i",f);

		if (top == 8)
		{
			if (num[0] != ' ')
				Sbar_DrawCharacter(113, 3, 18 + num[0] - '0');
			if (num[1] != ' ')
				Sbar_DrawCharacter(120, 3, 18 + num[1] - '0');
			if (num[2] != ' ')
				Sbar_DrawCharacter(127, 3, 18 + num[2] - '0');
		}
		else
		{
			Sbar_DrawCharacter (113, 3, num[0]);
			Sbar_DrawCharacter (120, 3, num[1]);
			Sbar_DrawCharacter (127, 3, num[2]);
		}

		return;
	}
// PGM 01/19/97 - team color drawing

	if ((cl.items & (IT_INVISIBILITY | IT_INVULNERABILITY))
			== (IT_INVISIBILITY | IT_INVULNERABILITY))
	{
		Sbar_DrawPic (112, 0, sb_face_invis_invuln);
		return;
	}
	if (cl.items & IT_QUAD)
	{
		Sbar_DrawPic (112, 0, sb_face_quad );
		return;
	}
	if (cl.items & IT_INVISIBILITY)
	{
		Sbar_DrawPic (112, 0, sb_face_invis );
		return;
	}
	if (cl.items & IT_INVULNERABILITY)
	{
		Sbar_DrawPic (112, 0, sb_face_invuln);
		return;
	}

	if (cl.stats[STAT_HEALTH] >= 100)
		f = 4;
	else
		f = cl.stats[STAT_HEALTH] / 20;
	if (f < 0)	// in case we ever decide to draw when health <= 0
		f = 0;

	if (cl.time <= cl.faceanimtime)
	{
		anim = 1;
		sb_updates = 0;		// make sure the anim gets drawn over
	}
	else
		anim = 0;
	Sbar_DrawPic (112, 0, sb_faces[f][anim]);
}

static void Sbar_Voice(int y)
{
	cvar_t snd_voip_showmeter;
	int loudness;
	snd_voip_showmeter.value = 1;
	if (!snd_voip_showmeter.value)
		return;
	loudness = S_Voip_Loudness(snd_voip_showmeter.value>=2);
	if (loudness >= 0)
	{
		int cw = 8;
		int w;
		int x=160;
		int s, i;
		float range = loudness/100.0f;
		w = (5+16+1)*cw;
		x -= w/2;
		Draw_Character (x, y, 'M');		x+=cw;
		Draw_Character (x, y, 'i');		x+=cw;
		Draw_Character (x, y, 'c');		x+=cw;
										x+=cw;
		Draw_Character (x, y, 0xe080);	x+=cw;
		for (s=x,i=0 ; i<16 ; i++, x+=cw)
			Draw_Character(x, y, 0xe081);
		Draw_Character (x, y, 0xe082);
		Draw_Character (s + (x-s) * range - cw/2, y, 0xe083);
	}
}

/*
==================
Sbar_RosterList -- P2a naive lobby

Persistent colored name list (team chip + name): the naive stand-in for
the full roster screen (#41). Shows while a deathmatch game is live and
the big overlay is not up. Bots are managed with the "addbot" command
(team-aware, menu.c) and "impulse 102" (kick) -- bind them to R1/L1 or
any keys; the QC side caps the session at 7 bots (8 total incl. player).
==================
*/
void Sbar_RosterList (void)
{
	int				i, y, oldcanvas;
	byte			*pc;
	scoreboard_t	*s;

	if (cls.demoplayback || cl.gametype != GAME_DEATHMATCH || sb_showscores)
		return;

	Sbar_SortFrags ();	//same stable order as the DM overlay
	oldcanvas = currentcanvas;
	GL_SetCanvas (CANVAS_MENU);
	for (i = 0, y = 20; i < scoreboardlines && y < 130; i++, y += 12)
	{
		s = &cl.scores[fragsort[i]];
		if (!s->name[0])
			continue;
		pc = (byte *)d_8to24table + Sbar_ColorForMap ((s->colors & 15) << 4) * 4;
		Draw_FillRGBA (6, y, 4, 9, pc[0]/255.0f, pc[1]/255.0f, pc[2]/255.0f, 0.85f);
		Draw_TTFString (14, y + 9, s->name, 1, 1, 1, 0.9f, 12.0f);
	}
	glColor3f (1, 1, 1);
	GL_SetCanvas (oldcanvas);
}

/*
===============
Sbar_Draw
===============
*/
void Sbar_Draw (void)
{
	float w; //johnfitz

	if (scr_con_current == vid.height)
		return;		// console is full screen

	/* r124: ping is needed for the HUD readouts now (the FPS chip and the
	 * leaderboard), not only while the scoreboard is open - the old request
	 * lived at the bottom of Sbar_DeathmatchOverlay, so the value froze the
	 * moment you closed it. The server answers with "Client ping times:". */
	/* r128 (user 2026-11-18): the old condition also required
	 * !cls.message.cursize, i.e. it only fired on a frame where the outgoing
	 * command buffer happened to be empty exactly here. On the Vita that never
	 * landed, so no ping was ever requested and the HUD chip stayed at 0 ms.
	 * Appending a clc_stringcmd to cls.message is legal at any point --
	 * CL_SendCmd concatenates the move and the stuff into one packet. */
	if (cls.state == ca_connected && !cls.demoplayback
	    && cl.expectingpingtimes < realtime)
	{
		cl.expectingpingtimes = realtime + 2;
		MSG_WriteByte (&cls.message, clc_stringcmd);
		MSG_WriteString(&cls.message, "ping");
	}

	if (cl.qcvm.extfuncs.CSQC_DrawHud && !qcvm)
	{
		qboolean deathmatchoverlay = false;
		float s = CLAMP (1.0, scr_sbarscale.value, (float)glwidth / 320.0);
		sb_updates++;
		GL_SetCanvas (CANVAS_CSQC); //johnfitz
		glEnable (GL_BLEND);	//in the finest tradition of glquake, we litter gl state calls all over the place. yay state trackers.
		glDisable (GL_ALPHA_TEST);	//in the finest tradition of glquake, we litter gl state calls all over the place. yay state trackers.
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		PR_SwitchQCVM(&cl.qcvm);
		pr_global_struct->frametime = host_frametime;
		if (qcvm->extglobals.cltime)
			*qcvm->extglobals.cltime = realtime;
		if (qcvm->extglobals.clframetime)
			*qcvm->extglobals.clframetime = host_frametime;
		if (qcvm->extglobals.player_localentnum)
			*qcvm->extglobals.player_localentnum = cl.viewentity;
		pr_global_struct->time = cl.time;
		Sbar_SortFrags ();
		G_VECTORSET(OFS_PARM0, vid.width/s, vid.height/s, 0);
		G_FLOAT(OFS_PARM1) = sb_showscores;
		PR_ExecuteProgram(cl.qcvm.extfuncs.CSQC_DrawHud);
		if (cl.qcvm.extfuncs.CSQC_DrawScores)
		{
			G_VECTORSET(OFS_PARM0, vid.width/s, vid.height/s, 0);
			G_FLOAT(OFS_PARM1) = sb_showscores;
			if (key_dest != key_menu)
				PR_ExecuteProgram(cl.qcvm.extfuncs.CSQC_DrawScores);
		}
		else
			deathmatchoverlay = (sb_showscores || cl.stats[STAT_HEALTH] <= 0);
		PR_SwitchQCVM(NULL);
		glDisable (GL_BLEND);
		glEnable (GL_ALPHA_TEST);
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);	//back to ignoring vertex colours.
		glDisable(GL_SCISSOR_TEST);
		glColor3f (1,1,1);

		if (deathmatchoverlay && cl.gametype == GAME_DEATHMATCH)
		{
			GL_SetCanvas (CANVAS_SBAR);
			Sbar_DeathmatchOverlay ();
		}
		return;
	}

	if (cl.intermission)
		return; //johnfitz -- never draw sbar during intermission

	if (sb_updates >= vid.numpages && !gl_clear.value && scr_sbaralpha.value >= 1 //johnfitz -- gl_clear, scr_sbaralpha
        && !(gl_glsl_gamma_able && vid_gamma.value != 1))                         //ericw -- must draw sbar every frame if doing glsl gamma
		return;

	sb_updates++;

	GL_SetCanvas (CANVAS_DEFAULT); //johnfitz

	if (sb_lines > 24)
		Sbar_Voice(-32);
	else if (sb_lines > 0)
		Sbar_Voice(-8);
	else
		Sbar_Voice(16);

	//johnfitz -- don't waste fillrate by clearing the area behind the sbar
	w = CLAMP (320.0f, scr_sbarscale.value * 320.0f, (float)glwidth);
	if (sb_lines && glwidth > w)
	{
		if (scr_sbaralpha.value < 1)
			Draw_TileClear (0, glheight - sb_lines, glwidth, sb_lines);
		if (cl.gametype == GAME_DEATHMATCH)
			Draw_TileClear (w, glheight - sb_lines, glwidth - w, sb_lines);
		else
		{
			Draw_TileClear (0, glheight - sb_lines, (glwidth - w) / 2.0f, sb_lines);
			Draw_TileClear ((glwidth - w) / 2.0f + w, glheight - sb_lines, (glwidth - w) / 2.0f, sb_lines);
		}
	}
	//johnfitz

	GL_SetCanvas (CANVAS_SBAR); //johnfitz

	HUD_Draw ();	/* r95b: Vita-fork HUD suite -- called directly,
			 * gated inside HUD_Draw (dead / photo mode / scores) */

	if (scr_viewsize.value < 110) //johnfitz -- check viewsize instead of sb_lines
	{
		Sbar_DrawInventory ();
//		if (cl.maxclients != 1)
//			Sbar_DrawFrags ();
	}

	if (sb_showscores || cl.stats[STAT_HEALTH] <= 0)
	{
//		Sbar_DrawPicAlpha (0, 0, sb_scorebar, scr_sbaralpha.value); //johnfitz -- scr_sbaralpha
		Sbar_DrawScoreboard ();
		sb_updates = 0;
	}
	else if (scr_viewsize.value < 120) //johnfitz -- check viewsize instead of sb_lines
	{
//    // armor
//        Sbar_DrawNum (24, 0, cl.stats[STAT_ARMOR], 3, cl.stats[STAT_ARMOR] <= 25);
//	// face
//		Sbar_DrawFace ();
//	// health
//		Sbar_DrawNum (136, 0, cl.stats[STAT_HEALTH], 3, cl.stats[STAT_HEALTH] <= 25);
//    // ammo
//		Sbar_DrawNum (248, 0, cl.stats[STAT_AMMO], 3,cl.stats[STAT_AMMO] <= 10);
	}

	//johnfitz -- removed the vid.width > 320 check here
//	if (cl.gametype == GAME_DEATHMATCH)
//			Sbar_MiniDeathmatchOverlay ();
    int oldcanvas = currentcanvas;
    GL_SetCanvas(CANVAS_DEFAULT);
    {
        /* r170 (user: "your mini scorebar is gone" after joining from a
         * network game): gate on the SERVER's mode. The local deathmatch
         * cvar is 0 on any client that never hosted a match itself. */
        int dm = (int)CL_ServerDeathmatch ();
        if (dm == DM_SLAYER || dm == DM_SWAT)
            MiniDeathmatchOverlay ();
    }
    GL_SetCanvas(oldcanvas);

	// P2a lobby roster: the colored name list moved to the matchmaking
	// menu (M_Matchmaking_Draw); Sbar_RosterList() stays parked unused.
}

//=============================================================================

/*
==================
Sbar_IntermissionNumber

==================
*/
void Sbar_IntermissionNumber (int x, int y, int num, int digits, int color)
{
	char	str[12];
	char	*ptr;
	int	l, frame;

	l = Sbar_itoa (num, str);
	ptr = str;
	if (l > digits)
		ptr += (l-digits);
	if (l < digits)
		x += (digits-l)*24;

	while (*ptr)
	{
		if (*ptr == '-')
			frame = STAT_MINUS;
		else
			frame = *ptr -'0';

		Draw_Pic (x,y,sb_nums[color][frame]); //johnfitz -- stretched menus
		x += 24;
		ptr++;
	}
}

/*
==================
Sbar_DrawBotIcon
r178: little robot mark for the leaderboard's status cell. There is no
robot art in the pak, so it is built from alpha fills (head shell, two
eyes, a mouth grill and an antenna) and scales to any cell height.
==================
*/
static void Sbar_DrawBotIcon (int x, int y, int h, float a)
{
	int u = h / 10;		/* one grid unit of the 10x10 glyph */

	if (u < 1)
		u = 1;

	/* antenna: bulb above a short stem */
	Draw_FillRGBA (x + 5*u - (u>1?u/2:1), y, (u>1?u:1), 2*u, 1, 1, 1, a * 0.55f);
	Draw_FillRGBA (x + 4*u, y + 2*u, 2*u, u, 1, 1, 1, a * 0.55f);

	/* head shell, then the face carved out of it */
	Draw_FillRGBA (x + u, y + 3*u, 8*u, 6*u, 1, 1, 1, a * 0.28f);
	Draw_FillRGBA (x + 1*u, y + 3*u, u, 6*u, 1, 1, 1, a * 0.55f);	/* left ear */
	Draw_FillRGBA (x + 8*u, y + 3*u, u, 6*u, 1, 1, 1, a * 0.55f);	/* right ear */

	/* eyes */
	Draw_FillRGBA (x + 2*u, y + 5*u, 2*u, 2*u, 1, 1, 1, a * 0.95f);
	Draw_FillRGBA (x + 6*u, y + 5*u, 2*u, 2*u, 1, 1, 1, a * 0.95f);

	/* mouth grill */
	Draw_FillRGBA (x + 3*u, y + 8*u, u, u, 1, 1, 1, a * 0.55f);
	Draw_FillRGBA (x + 5*u, y + 8*u, u, u, 1, 1, 1, a * 0.55f);
	Draw_FillRGBA (x + 7*u, y + 8*u, u, u, 1, 1, 1, a * 0.55f);
}

/*
==================
Sbar_LBTeams
r68: team-grouped leaderboard (Halo 3 style: one column per team).
Buckets the frag-sorted roster by team nibble (client-side team
identity is colors&15 -- the same heuristic MiniDeathmatchOverlay
uses) and draws a header band with each team's total above its rows.
Column sums mirror the server-side TeamScore_Add arithmetic exactly.
Returns false when the session has only one color (not a real team
game yet) so the caller falls back to the flat list.
==================
*/
static qboolean Sbar_LBTeams (int l)
{
	int				i, k, n, f, me_nib, en_nib = -1;
	int				listA[8], listB[8], nA = 0, nB = 0, sumA = 0, sumB = 0;
	int				*list, cnt, sum, nib, x, y, bottom;
	scoreboard_t	*s;
	byte			*pc;
	char			num[12];
	float			U;

	if (cl.viewentity < 1 || cl.viewentity > cl.maxclients)
		return false;

	GL_SetCanvas (CANVAS_DEFAULT);	// r74: native-pixel leaderboard
	me_nib = cl.scores[cl.viewentity-1].colors & 15;

	for (i = 0; i < l; i++)
	{
		k = fragsort[i];
		s = &cl.scores[k];
		if (!s->name[0])
			continue;
		nib = s->colors & 15;
		if (nib == me_nib)
			continue;
		if (en_nib < 0)
			en_nib = nib;
		else if (nib != en_nib)
			return false;	// r192: a THIRD colour group -- this board only has
							// two sections, so grouping would drop one team into
							// the other. Flat list is the honest fallback.
	}
	if (en_nib < 0)
		return false;

	for (i = 0; i < l; i++)
	{
		k = fragsort[i];
		s = &cl.scores[k];
		if (!s->name[0])
			continue;
		if ((s->colors & 15) == me_nib)
		{
			if (nA < 8) listA[nA++] = k;
			sumA += s->frags;
		}
		else
		{
			if (nB < 8) listB[nB++] = k;   // non-matching colors fall to the enemy section
			sumB += s->frags;
		}
	}

	/* r74: rebased onto CANVAS_DEFAULT (native pixels). The old layout lived
	 * in the PS1-era 320x200 virtual space (13-unit pitch vs 14-unit fonts:
	 * descenders physically bled into the next strip; lb_scale only magnified
	 * the same cramped world, so taller rosters clipped). Now U = glheight/544:
	 * pitch 40U vs name font 32U = 1.25 headroom, and the 1+7 worst case ends
	 * at 538U < 544 with the bottom margin intact. Look-forgeing: same strips,
	 * gains, palette colours, centring (content still centred on screen x).
	 * Note Draw_TTFWidth returns width for the size passed, so sizes go in as
	 * 30.0f*U and results are already pixels -- no second U multiply. */
	U = (float)glheight / 544.0;
	x = (int)(glwidth * 0.5f - 225.0f * U);	// band (450U wide) centred on screen x
	y = (int)(62.0f * U);

	for (n = 0; n < 2; n++)
	{
		list = n ? listB : listA;
		cnt = n ? nB : nA;
		sum = n ? sumB : sumA;
		nib = n ? en_nib : me_nib;
		if (!cnt)
			continue;

		bottom = Sbar_ColorForMap (nib<<4);
		pc = (byte *)d_8to24table + bottom*4;
		Draw_FillRGBA (x, y, (int)(450.0f*U), (int)(42.0f*U), pc[0]/255.0*0.45, pc[1]/255.0*0.45, pc[2]/255.0*0.45, 0.45);
		Draw_TTFString (x + (int)(13.0f*U), y + (int)(30.0f*U), n ? "ENEMY TEAM" : "YOUR TEAM", 1, 1, 1, 0.95f, 26.0f*U);
		sprintf (num, "%i", sum);
		Draw_TTFString (x + (int)(443.0f*U) - (int)Draw_TTFWidth (num, 30.0f*U), y + (int)(31.0f*U), num, 0, 0, 0, 0.8f, 30.0f*U);
		Draw_TTFString (x + (int)(441.0f*U) - (int)Draw_TTFWidth (num, 30.0f*U), y + (int)(30.0f*U), num, 1, 1, 1, 1.0f, 30.0f*U);

		y += (int)(47.0f * U);
		for (i = 0; i < cnt; i++)
		{
			k = list[i];
			s = &cl.scores[k];
			bottom = Sbar_ColorForMap ((s->colors & 15)<<4);
			pc = (byte *)d_8to24table + bottom*4;
			if (S_Voip_Speaking(k))
				Draw_Fill (x - (int)(36.0f*U), y + (int)(8.0f*U), (int)(522.0f*U), (int)(22.0f*U), ((k+1)==cl.viewentity)?75:73, 1);
			Draw_FillRGBA (x + (int)(2.0f*U), y, (int)(111.0f*U), (int)(38.0f*U), pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.18);
			Draw_FillRGBA (x + (int)(3.0f*U), y + (int)(2.0f*U), (int)(109.0f*U), (int)(34.0f*U), pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.55);
			Draw_FillRGBA (x + (int)(124.0f*U), y, (int)(286.0f*U), (int)(38.0f*U), pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.18);
			Draw_FillRGBA (x + (int)(126.0f*U), y + (int)(2.0f*U), (int)(282.0f*U), (int)(34.0f*U), pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.45);
			/* r178: status cell -- robot for bots, round-trip for humans */
			Draw_FillRGBA (x + (int)(412.0f*U), y, (int)(38.0f*U), (int)(38.0f*U), pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.18);
			Draw_FillRGBA (x + (int)(414.0f*U), y + (int)(2.0f*U), (int)(34.0f*U), (int)(34.0f*U), pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.45);

			f = s->frags;
			sprintf (num, "%i", f);
			Draw_TTFString (x + (int)(58.0f*U) - (int)(Draw_TTFWidth (num, 30.0f*U)*0.5f), y + (int)(29.0f*U), num, 0, 0, 0, 0.8f, 30.0f*U);
			Draw_TTFString (x + (int)(57.0f*U) - (int)(Draw_TTFWidth (num, 30.0f*U)*0.5f), y + (int)(28.0f*U), num, 1, 1, 1, 1.0f, 30.0f*U);

			if (k == cl.viewentity - 1)
				Draw_CharacterScale (x - (int)(28.0f*U), y + (int)(2.0f*U), 12, 3.1f);

			Draw_TTFString (x + (int)(144.0f*U), y + (int)(29.0f*U), s->name, 0, 0, 0, 0.8f, 32.0f*U);   /* drop shadow */
			Draw_TTFString (x + (int)(143.0f*U), y + (int)(28.0f*U), s->name, 1, 1, 1, 1.0f, 32.0f*U);

			/* r178: status cell. s->ping is -1 for botclients (the server
			 * reports them as -1 in "Client ping times" -- see Host_Ping_f),
			 * >0 for humans, and 0 until the first reply lands. */
			if (s->ping < 0)
				Sbar_DrawBotIcon (x + (int)(421.0f*U), y + (int)(9.0f*U), (int)(20.0f*U), 0.9f);
			else if (s->ping > 0)
			{
				char	pb[16];
				float	pw;
				sprintf (pb, "%i ms", s->ping);
				pw = Draw_TTFWidth (pb, 20.0f*U);
				Draw_TTFString (x + (int)(431.0f*U) - (int)(pw*0.5f) + 1, y + (int)(27.0f*U) + 1, pb, 0, 0, 0, 0.8f, 20.0f*U);
				Draw_TTFString (x + (int)(431.0f*U) - (int)(pw*0.5f), y + (int)(27.0f*U), pb, 1, 1, 1, 1.0f, 20.0f*U);
			}

			y += (int)(40.0f * U);
		}
		y += (int)(4.0f * U);	// section gap before next header band
	}
	return true;
}

/*
==================
Sbar_DeathmatchOverlay

==================
*/
void Sbar_DeathmatchOverlay (void)
{
	qpic_t	*pic;
	int	i, k, l;
	int	top, bottom;
	int	x, y, f;
	char	num[12];
	scoreboard_t	*s;

	/* r240 (user: "it sits in the topl left corner, tiny"): the board was
	 * rendering 1 px per virtual unit from the top-left -- i.e. with the
	 * CANVAS_DEFAULT projection -- even though GL_SetCanvas(CANVAS_LB) is
	 * called here, and forcing currentcanvas = CANVAS_INVALID did not help.
	 * Stop asking the canvas dispatcher and set the leaderboard projection
	 * and viewport ourselves; this is the CANVAS_LB math verbatim. */

//    if (cl.stats[STAT_HEALTH] > 0) {
//        pic = Draw_CachePic ("gfx/ranking.lmp");
//        M_DrawPic ((320-pic->width)/2, 8, pic);
//    }

// scores
	Sbar_SortFrags ();

// draw the text
	l = scoreboardlines;

	x = 62; /* r184 (user: "leaderboard no longer centerd"): x=80 was tuned
	         * for the 136-wide board, whose span 91..228 centred on virtual
	         * 160 (dead screen centre in CANVAS_LB). r178 added the 34px status
	         * column and pushed the right edge out 23px, dragging the whole
	         * board off centre. Base shifted left by half the added width. */
	y = 40;   /* r61b: REVERTED the hand-scaled x1.2 constants (moved every
	           * element by a slightly different amount and broke alignment
	           * + header, user 2026-11-12). Original geometry restored;
	           * uniform scaling must come from the canvas, not constants. */
	if (CL_ServerTeamplay () && Sbar_LBTeams (l))   /* r68/r134: grouped columns */
		goto teamcols;

	/* r240: Sbar_LBTeams() calls GL_SetCanvas(CANVAS_DEFAULT) on entry and
	 * then bails out (returns false) when the session has only one colour, so
	 * the flat board below was drawn with the 1-px DEFAULT projection and
	 * pinned itself to the top-left corner. The canvas must therefore be set
	 * AFTER that call, not before it. */
	{
		float z = CLAMP (1.0, lb_scale.value, 3.0);
		float u = 1.6f * (float)glheight / 544.0f;

		currentcanvas = CANVAS_INVALID;
		glMatrixMode (GL_PROJECTION);
		glLoadIdentity ();
		glOrtho ((double)(160.0f - 160.0f/z),
		         (double)(160.0f - 160.0f/z + 640.0f/z),
		         (double)(16.6667f + 200.0f/z), 16.6667f, -99999, 99999);
		glViewport (glx + (int)((glwidth - 320*u) / 2),
		            gly + (int)((glheight - 200*u) / 2),
		            (int)(640.0f*u), (int)(200.0f*u));
		glMatrixMode (GL_MODELVIEW);
		glLoadIdentity ();
	}

    /* r123: there was no way to see your own ping. The server answers the
     * client's periodic "ping" stringcmd (see the tail of this function),
     * cl_parse.c fills cl.scores[].ping from "Client ping times:". Drawn above
     * the header strip so it appears in both the flat and team layouts. */
    if (cl.viewentity > 0)
    {
        int ping = cl.scores[cl.viewentity-1].ping;
        if (ping > 0)
        {
            char pingbuf[24];
            sprintf (pingbuf, "%i ms", ping);
            Draw_TTFString (x+12, 16, pingbuf, 1, 1, 1, 0.7f, 11.0f);
        }
    }

    /* P2a round 4: navy header strip (was a palette-0 slab at 0.9 — user:
     * "leaderboard should also use our blue, not black"), grid-header style,
     * with the title in the ExtraBold header font (baseline = old 27+8). */
    Draw_FillRGBA (x+12, 23, 174, 16, 20/255.0f, 25/255.0f, 44/255.0f, 0.85f);
    Draw_TTFStringHeader (x+20, 35, "LEADERBOARD", 1,1,1,0.9f, 14.0f);

	for (i = 0; i < l; i++)
	{
		k = fragsort[i];
		s = &cl.scores[k];
		if (!s->name[0])
			continue;

	// draw background
        bottom = (s->colors & 15)<<4;
		bottom = Sbar_ColorForMap (bottom);

		if (S_Voip_Speaking(k))	//spike -- display an underlay for people who are speaking
			Draw_Fill ( x, y, 320-x*2, 8, ((k+1)==cl.viewentity)?75:73, 1);

        /* P2a lobby-look: translucent team-color strips via float RGB
         * (d_8to24table is packed unsigned int[256], byte-cast like
         * Draw_Fill does) instead of alpha-0.9 palette slabs. */
        {
            byte *pc = (byte *)d_8to24table + bottom*4;
            Draw_FillRGBA (x+11, y-1, 34, 14, pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.18);
            Draw_FillRGBA (x+12, y, 32, 12, pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.55);
            Draw_FillRGBA (x+49, y-1, 100, 14, pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.18);
            Draw_FillRGBA (x+50, y, 98, 12, pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.45);
            /* r178: status cell -- robot for bots, round-trip for humans.
             * r184 (user: "the leaderboard ping section too big"): 42px was
             * wider than the 34px frags cell for four characters of text.
             * 34px still fits "999 ms" at 11px. */
            Draw_FillRGBA (x+152, y-1, 34, 14, pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.18);
            Draw_FillRGBA (x+153, y, 32, 12, pc[0]/255.0, pc[1]/255.0, pc[2]/255.0, 0.45);
        }

        // draw number (P2a: TTF, right-aligned in the strip, no padding spaces)
		f = s->frags;
		sprintf (num, "%i", f);
		Draw_TTFString (x+29 - (int)(Draw_TTFWidth (num, 13.0f)*0.5f), y + 11, num, 0, 0, 0, 0.8f, 13.0f);
		Draw_TTFString (x+28 - (int)(Draw_TTFWidth (num, 13.0f)*0.5f), y + 10, num, 1, 1, 1, 1, 13.0f);

		if (k == cl.viewentity - 1)
			Draw_Character ( x-8, y, 12); //johnfitz -- stretched overlays

#if 0
{
	int				total;
	int				n, minutes, tens, units;

	// draw time
		total = cl.completed_time - s->entertime;
		minutes = (int)total/60;
		n = total - minutes*60;
		tens = n/10;
		units = n%10;

		sprintf (num, "%3i:%i%i", minutes, tens, units);

		M_Print ( x+48 , y, num); //johnfitz -- was Draw_String, changed for stretched overlays
}
#endif

//		sprintf (num, "%4i", s->ping); //ping
//		M_PrintWhite (x-8*5, y, num); //johnfitz -- was Draw_String, changed for stretched overlays

        // draw name
        Draw_TTFString (x+55, y + 10, s->name, 0, 0, 0, 0.8f, 14.0f);   /* r60b drop shadow */
        M_PrintWhite (x+54, y + 1, s->name);

        /* r178: status cell. s->ping is -1 for botclients (server-side
         * Host_Ping_f reports them that way), >0 for humans, 0 while the
         * first "Client ping times" reply is still in flight.
         * r180: the content sat at x+249, 97 px right of its own cell
         * (x+152..x+194) and past the end of the strip, so the column looked
         * empty. Centre both marks on the cell's middle, x+173. */
        if (s->ping < 0)
            Sbar_DrawBotIcon (x+165, y+1, 9, 0.9f);
        else if (s->ping > 0)
        {
            char pb[16];
            float pw;
            sprintf (pb, "%i ms", s->ping);
            pw = Draw_TTFWidth (pb, 11.0f);
            Draw_TTFString (x+170 - (int)(pw*0.5f), y + 10, pb, 0, 0, 0, 0.75f, 11.0f);
            Draw_TTFString (x+169 - (int)(pw*0.5f), y + 9, pb, 1, 1, 1, 0.95f, 11.0f);
        }

		y += 16;
	}

teamcols:
	GL_SetCanvas (CANVAS_SBAR); //johnfitz
}

/*
==================
Sbar_DeathmatchOverlay

==================
*/
//void Sbar_DeathmatchOverlay (void)
//{
//    qpic_t			*pic;
//    int				i, k, l;
//    int				top, bottom;
//    int				x, y, f;
//    char			num[12];
//    scoreboard_t	*s;
//
//    GL_SetCanvas (CANVAS_MENU); //johnfitz
//
//    scr_copyeverything = 1;
//    scr_fullupdate = 0;
//
//// scores
//    Sbar_SortFrags ();
//
//// draw the text
//    l = scoreboardlines;
//
//    x = 80;
//    y = 40;
//    Draw_Fill ( x+12, 26, 136, 10, 0);
//    M_PrintWhite (x+20, 27,"  LEADERBOARD");
//
//    for (i=0 ; i<l ; i++)
//    {
//        k = fragsort[i];
//        s = &cl.scores[k];
//        if (!s->name[0])
//            continue;
//
//        // draw background
//        bottom = (s->colors & 15)<<4;
//        bottom = Sbar_ColorForMap (bottom);
//
//        Draw_Fill ( x+12, y, 32, 12, 1); //score num bg
//        Draw_Fill ( x+50, y, 98, 12, bottom); //player name bg
//
//        // draw number
//        f = s->frags;
//        sprintf (num, "%3i",f);
//
//        Draw_Character ( x+8 , y, num[0]);
//        Draw_Character ( x+16 , y, num[1]);
//        Draw_Character ( x+24 , y, num[2]);
//
//        if (k == cl.viewentity - 1)
//            Draw_Character ( x - 8, y, 12); //triangle by name if it is me
//
//#if 0
//        {
//	int				total;
//	int				n, minutes, tens, units;
//
//	// draw time
//		total = cl.completed_time - s->entertime;
//		minutes = (int)total/60;
//		n = total - minutes*60;
//		tens = n/10;
//		units = n%10;
//
//		sprintf (num, "%3i:%i%i", minutes, tens, units);
//
//		Draw_String ( x+48 , y, num);
//}
//#endif
//
//        // draw name
//        M_PrintWhite (x+52, y+2, s->name);
//
//        y += 16;
//    }
//
//    GL_SetCanvas (CANVAS_SBAR); //johnfitz
//}

/*
==================
Sbar_MiniDeathmatchOverlay
==================
*/
void Sbar_MiniDeathmatchOverlay (void)
{
	int	i, k, top, bottom, x, y, f, numlines;
	char	num[12];
	float	scale; //johnfitz
	scoreboard_t	*s;

	scale = CLAMP (1.0, scr_sbarscale.value, (float)glwidth / 320.0); //johnfitz

	//MAX_SCOREBOARDNAME = 32, so total width for this overlay plus sbar is 632, but we can cut off some i guess
	if (glwidth/scale < 512 || scr_viewsize.value >= 120) //johnfitz -- test should consider scr_sbarscale
		return;

// scores
	Sbar_SortFrags ();

// draw the text
	numlines = (scr_viewsize.value >= 110) ? 3 : 6; //johnfitz

	//find us
	for (i = 0; i < scoreboardlines; i++)
		if (fragsort[i] == cl.viewentity - 1)
			break;
	if (i == scoreboardlines) // we're not there
		i = 0;
	else // figure out start
		i = i - numlines/2;
	if (i > scoreboardlines - numlines)
		i = scoreboardlines - numlines;
	if (i < 0)
		i = 0;

	x = 324;
	y = (scr_viewsize.value >= 110) ? 24 : 0; //johnfitz -- start at the right place
	for ( ; i < scoreboardlines && y <= 48; i++, y+=8) //johnfitz -- change y init, test, inc
	{
		k = fragsort[i];
		s = &cl.scores[k];
		if (!s->name[0])
			continue;

	// colors
		top = s->colors & 0xf0;
		bottom = (s->colors & 15)<<4;
		top = Sbar_ColorForMap (top);
		bottom = Sbar_ColorForMap (bottom);

		Draw_Fill (x, y+1, 40, 4, top, 1);
		Draw_Fill (x, y+5, 40, 3, bottom, 1);

	// number
		f = s->frags;
		sprintf (num, "%3i",f);
		Draw_Character (x+ 8, y, num[0]);
		Draw_Character (x+16, y, num[1]);
		Draw_Character (x+24, y, num[2]);

	// brackets
		if (k == cl.viewentity - 1)
		{
			Draw_Character (x, y, 16);
			Draw_Character (x+32, y, 17);
		}

	// name
		Draw_String (x+48, y, s->name);
	}
}

/*
==================
Sbar_IntermissionOverlay
==================
*/
void Sbar_IntermissionOverlay (void)
{
	qpic_t	*pic;
	int	dig;
	int	num;

	if (cl.qcvm.extfuncs.CSQC_DrawScores && !qcvm)
	{
		float s = CLAMP (1.0, scr_sbarscale.value, (float)glwidth / 320.0);
		GL_SetCanvas (CANVAS_CSQC);
		glEnable (GL_BLEND);
		glDisable (GL_ALPHA_TEST);
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		PR_SwitchQCVM(&cl.qcvm);
		if (qcvm->extglobals.cltime)
			*qcvm->extglobals.cltime = realtime;
		if (qcvm->extglobals.clframetime)
			*qcvm->extglobals.clframetime = host_frametime;
		if (qcvm->extglobals.player_localentnum)
			*qcvm->extglobals.player_localentnum = cl.viewentity;
		if (qcvm->extglobals.intermission)
			*qcvm->extglobals.intermission = cl.intermission;
		if (qcvm->extglobals.intermission_time)
			*qcvm->extglobals.intermission_time = cl.completed_time;
		pr_global_struct->time = cl.time;
		pr_global_struct->frametime = host_frametime;
		Sbar_SortFrags ();
		G_VECTORSET(OFS_PARM0, vid.width/s, vid.height/s, 0);
		G_FLOAT(OFS_PARM1) = sb_showscores;
		PR_ExecuteProgram(cl.qcvm.extfuncs.CSQC_DrawScores);
		PR_SwitchQCVM(NULL);
		glDisable (GL_BLEND);
		glEnable (GL_ALPHA_TEST);
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
		glDisable(GL_SCISSOR_TEST);
		glColor3f (1,1,1);
		return;
	}

	if (cl.gametype == GAME_DEATHMATCH)
	{
		Sbar_DeathmatchOverlay ();
		return;
	}

	GL_SetCanvas (CANVAS_MENU); //johnfitz

	pic = Draw_CachePic ("gfx/complete.lmp");
	Draw_Pic (64, 24, pic);

	pic = Draw_CachePic ("gfx/inter.lmp");
	Draw_Pic (0, 56, pic);

	dig = cl.completed_time/60;
	Sbar_IntermissionNumber (152, 64, dig, 3, 0); //johnfitz -- was 160
	num = cl.completed_time - dig*60;
	Draw_Pic (224,64,sb_colon); //johnfitz -- was 234
	Draw_Pic (240,64,sb_nums[0][num/10]); //johnfitz -- was 246
	Draw_Pic (264,64,sb_nums[0][num%10]); //johnfitz -- was 266

	Sbar_IntermissionNumber (152, 104, cl.stats[STAT_SECRETS], 3, 0); //johnfitz -- was 160
	Draw_Pic (224,104,sb_slash); //johnfitz -- was 232
	Sbar_IntermissionNumber (240, 104, cl.stats[STAT_TOTALSECRETS], 3, 0); //johnfitz -- was 248

	Sbar_IntermissionNumber (152, 144, cl.stats[STAT_MONSTERS], 3, 0); //johnfitz -- was 160
	Draw_Pic (224,144,sb_slash); //johnfitz -- was 232
	Sbar_IntermissionNumber (240, 144, cl.stats[STAT_TOTALMONSTERS], 3, 0); //johnfitz -- was 248
}


/*
==================
Sbar_FinaleOverlay
==================
*/
void Sbar_FinaleOverlay (void)
{
	qpic_t	*pic;

	GL_SetCanvas (CANVAS_MENU); //johnfitz

	pic = Draw_CachePic ("gfx/finale.lmp");
	Draw_Pic ( (320 - pic->width)/2, 16, pic); //johnfitz -- stretched menus
}
