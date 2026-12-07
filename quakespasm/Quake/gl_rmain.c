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
// r_main.c

#include "quakedef.h"
#include "glquake.h"

qboolean	r_cache_thrash;		// compatability

vec3_t		modelorg, r_entorigin;
entity_t	*currententity;

int			r_visframecount;	// bumped when going to a new PVS
int			r_framecount;		// used for dlight push checking

mplane_t	frustum[4];

//johnfitz -- rendering statistics
int rs_brushpolys, rs_aliaspolys, rs_skypolys, rs_particles, rs_fogpolys;
int rs_dynamiclightmaps, rs_brushpasses, rs_aliaspasses, rs_skypasses;
int rs_dlights;	//perf B7 -- live dlights processed this frame (r_perfhud 2)
float rs_megatexels;

//
// view origin
//
vec3_t	vup;
vec3_t	vpn;
vec3_t	vright;
vec3_t	r_origin;

float r_fovx, r_fovy; //johnfitz -- rendering fov may be different becuase of r_waterwarp and r_stereo

//
// screen size info
//
refdef_t	r_refdef;

mleaf_t		*r_viewleaf, *r_oldviewleaf;

int		d_lightstylevalue[MAX_LIGHTSTYLES];	// 8.8 fraction of base light value


cvar_t	r_norefresh = {"r_norefresh","0",CVAR_NONE};
cvar_t	r_drawentities = {"r_drawentities","1",CVAR_NONE};
cvar_t	r_drawviewmodel = {"r_drawviewmodel","1",CVAR_ARCHIVE};
/* r273 (user: "preview the location first?"): muzzle preview. r_muzzle_pos is
 * a point in MODEL space -- exactly what tools/muzzle.py prints for a vertex
 * (needler vertex 908, frame 0) -- so the dot can be checked against the real
 * barrel mouth before the per-frame vertex lookup is written. */
cvar_t	r_muzzle_debug = {"r_muzzle_debug","0",CVAR_NONE};
cvar_t	r_muzzle_pos = {"r_muzzle_pos","36.26 -7.44 -10.90",CVAR_NONE};
/* r273b: with this set to a vertex index (tools/muzzle.py prints them) the
 * point comes from the CURRENT animation pose instead of the frozen
 * r_muzzle_pos above -- so the dot rides the barrel through recoil. -1 keeps
 * the old fixed point. */
cvar_t	r_muzzle_vert = {"r_muzzle_vert","-1",CVAR_NONE};
cvar_t	r_muzzle_off = {"r_muzzle_off","",CVAR_NONE};	// r273i: "x y z" overrides the table nudge
cvar_t	r_speeds = {"r_speeds","0",CVAR_NONE};
cvar_t	r_pos = {"r_pos","0",CVAR_NONE};
cvar_t	r_fullbright = {"r_fullbright","0",CVAR_NONE};
cvar_t	r_lightmap = {"r_lightmap","0",CVAR_NONE};
cvar_t	r_shadows = {"r_shadows","0",CVAR_ARCHIVE};
cvar_t	r_wateralpha = {"r_wateralpha","1",CVAR_ARCHIVE};
cvar_t	r_dynamic = {"r_dynamic","1",CVAR_ARCHIVE};
cvar_t	r_novis = {"r_novis","0",CVAR_ARCHIVE};

cvar_t	gl_finish = {"gl_finish","0",CVAR_NONE};
cvar_t	gl_clear = {"gl_clear","1",CVAR_NONE};
cvar_t	gl_cull = {"gl_cull","1",CVAR_NONE};
cvar_t	gl_smoothmodels = {"gl_smoothmodels","1",CVAR_NONE};
cvar_t	gl_affinemodels = {"gl_affinemodels","0",CVAR_NONE};
cvar_t	gl_polyblend = {"gl_polyblend","1",CVAR_NONE};
cvar_t	gl_flashblend = {"gl_flashblend","0",CVAR_ARCHIVE};
cvar_t	gl_playermip = {"gl_playermip","0",CVAR_NONE};
cvar_t	gl_nocolors = {"gl_nocolors","0",CVAR_NONE};

//johnfitz -- new cvars
cvar_t	r_stereo = {"r_stereo","0",CVAR_NONE};
cvar_t	r_stereodepth = {"r_stereodepth","128",CVAR_NONE};
cvar_t	r_clearcolor = {"r_clearcolor","2",CVAR_ARCHIVE};
cvar_t	r_drawflat = {"r_drawflat","0",CVAR_NONE};
cvar_t	r_flatlightstyles = {"r_flatlightstyles", "0", CVAR_NONE};
cvar_t	r_dlight_cull = {"r_dlight_cull", "1", CVAR_ARCHIVE};
cvar_t	r_max_dlights = {"r_max_dlights", "16", CVAR_ARCHIVE};	// perf B7: Balanced default
cvar_t	r_part_maxrad = {"r_part_maxrad", "64", CVAR_ARCHIVE};	//perf B4 // perf B7: Balanced default
cvar_t	r_subpixel_cull = {"r_subpixel_cull", "2", CVAR_ARCHIVE};	//perf B4 // perf B7: Balanced default
cvar_t	r_light_cache = {"r_light_cache", "2", CVAR_ARCHIVE};	//perf B5 // perf B7: Balanced default
cvar_t	r_lerpskip_dist = {"r_lerpskip_dist", "1600", CVAR_ARCHIVE};	//perf B5 // perf B7: Balanced default
cvar_t	gl_fullbrights = {"gl_fullbrights", "1", CVAR_ARCHIVE};
cvar_t	gl_farclip = {"gl_farclip", "16384", CVAR_ARCHIVE};
cvar_t	gl_overbright = {"gl_overbright", "1", CVAR_ARCHIVE};
cvar_t	gl_overbright_models = {"gl_overbright_models", "1", CVAR_ARCHIVE};
cvar_t	r_oldskyleaf = {"r_oldskyleaf", "0", CVAR_NONE};
cvar_t	r_drawworld = {"r_drawworld", "1", CVAR_NONE};
cvar_t	r_showtris = {"r_showtris", "0", CVAR_NONE};
cvar_t	r_showbboxes = {"r_showbboxes", "0", CVAR_NONE};
cvar_t	r_lerpmodels = {"r_lerpmodels", "1", CVAR_ARCHIVE};
cvar_t	r_lerpmove = {"r_lerpmove", "1", CVAR_ARCHIVE};
cvar_t	r_nolerp_list = {"r_nolerp_list", "progs/flame.mdl,progs/flame2.mdl,progs/braztall.mdl,progs/brazshrt.mdl,progs/longtrch.mdl,progs/flame_pyre.mdl,progs/v_saw.mdl,progs/v_xfist.mdl,progs/h2stuff/newfire.mdl", CVAR_NONE};
cvar_t	r_noshadow_list = {"r_noshadow_list", "progs/flame2.mdl,progs/flame.mdl,progs/bolt1.mdl,progs/bolt2.mdl,progs/bolt3.mdl,progs/laser.mdl", CVAR_NONE};

extern cvar_t	r_vfog;
extern cvar_t	hud_mapshot;	/* r84: photo mode (gl_hud.c) hides view model too */
//johnfitz

cvar_t	gl_zfix = {"gl_zfix", "0", CVAR_NONE}; // QuakeSpasm z-fighting fix

cvar_t	r_lavaalpha = {"r_lavaalpha","0",CVAR_NONE};
cvar_t	r_telealpha = {"r_telealpha","0",CVAR_NONE};
cvar_t	r_slimealpha = {"r_slimealpha","0",CVAR_NONE};

float	map_wateralpha, map_lavaalpha, map_telealpha, map_slimealpha;
float	map_fallbackalpha;

qboolean r_drawflat_cheatsafe, r_fullbright_cheatsafe, r_lightmap_cheatsafe, r_drawworld_cheatsafe; //johnfitz

cvar_t	r_scale = {"r_scale", "1", CVAR_ARCHIVE};
cvar_t	r_renderscale = {"r_renderscale", "1", CVAR_ARCHIVE};	// perf B9
cvar_t	r_renderscale_flip = {"r_renderscale_flip", "0", CVAR_ARCHIVE};	// VITA only: 1 flips the blit if the FBO comes back upside down

//==============================================================================
//
// GLSL GAMMA CORRECTION
//
//==============================================================================

static GLuint r_gamma_texture;
static GLuint r_gamma_program;
static int r_gamma_texture_width, r_gamma_texture_height;

// uniforms used in gamma shader
static GLuint gammaLoc;
static GLuint contrastLoc;
static GLuint textureLoc;

/*
=============
GLSLGamma_DeleteTexture
=============
*/
void GLSLGamma_DeleteTexture (void)
{
#ifndef VITA
	glDeleteTextures (1, &r_gamma_texture);
	r_gamma_texture = 0;
	r_gamma_program = 0; // deleted in R_DeleteShaders
#endif
}

/*
=============
GLSLGamma_CreateShaders
=============
*/
static void GLSLGamma_CreateShaders (void)
{
#ifndef VITA
	const GLchar *vertSource = \
		"#version 110\n"
		"\n"
		"void main(void) {\n"
		"	gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0);\n"
		"	gl_TexCoord[0] = gl_MultiTexCoord0;\n"
		"}\n";

	const GLchar *fragSource = \
		"#version 110\n"
		"\n"
		"uniform sampler2D GammaTexture;\n"
		"uniform float GammaValue;\n"
		"uniform float ContrastValue;\n"
		"\n"
		"void main(void) {\n"
		"	  vec4 frag = texture2D(GammaTexture, gl_TexCoord[0].xy);\n"
		"	  frag.rgb = frag.rgb * ContrastValue;\n"
		"	  gl_FragColor = vec4(pow(frag.rgb, vec3(GammaValue)), 1.0);\n"
		"}\n";

	if (!gl_glsl_gamma_able)
		return;

	r_gamma_program = GL_CreateProgram (vertSource, fragSource, 0, NULL);

// get uniform locations
	gammaLoc = GL_GetUniformLocation (&r_gamma_program, "GammaValue");
	contrastLoc = GL_GetUniformLocation (&r_gamma_program, "ContrastValue");
	textureLoc = GL_GetUniformLocation (&r_gamma_program, "GammaTexture");
#endif
}

/*
=============
GLSLGamma_GammaCorrect
=============
*/
void GLSLGamma_GammaCorrect (void)
{
#ifndef VITA
	int tw=glwidth,th=glheight;
	float smax, tmax;

	if (!gl_glsl_gamma_able)
		return;

	if (vid_gamma.value == 1 && vid_contrast.value == 1)
		return;

// create render-to-texture texture if needed
	if (!r_gamma_texture)
	{
		glGenTextures (1, &r_gamma_texture);
		r_gamma_texture_width = 0;
		r_gamma_texture_height = 0;
	}
	GL_DisableMultitexture();
	glBindTexture (GL_TEXTURE_2D, r_gamma_texture);

	if (!gl_texture_NPOT)
	{
		tw = TexMgr_Pad(tw);
		th = TexMgr_Pad(th);
	}
	if (r_gamma_texture_width != tw || r_gamma_texture_height != th)
	{
		r_gamma_texture_width = tw;
		r_gamma_texture_height = th;
		glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA8, r_gamma_texture_width, r_gamma_texture_height, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, NULL);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	}

// create shader if needed
	if (!r_gamma_program)
	{
		GLSLGamma_CreateShaders ();
		if (!r_gamma_program)
		{
			Sys_Error("GLSLGamma_CreateShaders failed");
		}
	}
	
// copy the framebuffer to the texture
	glCopyTexSubImage2D (GL_TEXTURE_2D, 0, 0, 0, glx, gly, glwidth, glheight);

// draw the texture back to the framebuffer with a fragment shader
	GL_UseProgramFunc (r_gamma_program);
	GL_Uniform1fFunc (gammaLoc, vid_gamma.value);
	GL_Uniform1fFunc (contrastLoc, q_min(2.0, q_max(1.0, vid_contrast.value)));
	GL_Uniform1iFunc (textureLoc, 0); // use texture unit 0

	glDisable (GL_ALPHA_TEST);
	glDisable (GL_DEPTH_TEST);

	glViewport (glx, gly, glwidth, glheight);

	smax = glwidth/(float)r_gamma_texture_width;
	tmax = glheight/(float)r_gamma_texture_height;

	glBegin (GL_QUADS);
	glTexCoord2f (0, 0);
	glVertex2f (-1, -1);
	glTexCoord2f (smax, 0);
	glVertex2f (1, -1);
	glTexCoord2f (smax, tmax);
	glVertex2f (1, 1);
	glTexCoord2f (0, tmax);
	glVertex2f (-1, 1);
	glEnd ();
	
	GL_UseProgramFunc (0);
	
// clear cached binding
	GL_ClearBindings ();
#endif
}

/*
=================
R_CullBox -- johnfitz -- replaced with new function from lordhavoc

Returns true if the box is completely outside the frustum
=================
*/
qboolean R_CullBox (vec3_t emins, vec3_t emaxs)
{
	int i;
	mplane_t *p;
	for (i = 0;i < 4;i++)
	{
		p = frustum + i;
		switch(p->signbits)
		{
		default:
		case 0:
			if (p->normal[0]*emaxs[0] + p->normal[1]*emaxs[1] + p->normal[2]*emaxs[2] < p->dist)
				return true;
			break;
		case 1:
			if (p->normal[0]*emins[0] + p->normal[1]*emaxs[1] + p->normal[2]*emaxs[2] < p->dist)
				return true;
			break;
		case 2:
			if (p->normal[0]*emaxs[0] + p->normal[1]*emins[1] + p->normal[2]*emaxs[2] < p->dist)
				return true;
			break;
		case 3:
			if (p->normal[0]*emins[0] + p->normal[1]*emins[1] + p->normal[2]*emaxs[2] < p->dist)
				return true;
			break;
		case 4:
			if (p->normal[0]*emaxs[0] + p->normal[1]*emaxs[1] + p->normal[2]*emins[2] < p->dist)
				return true;
			break;
		case 5:
			if (p->normal[0]*emins[0] + p->normal[1]*emaxs[1] + p->normal[2]*emins[2] < p->dist)
				return true;
			break;
		case 6:
			if (p->normal[0]*emaxs[0] + p->normal[1]*emins[1] + p->normal[2]*emins[2] < p->dist)
				return true;
			break;
		case 7:
			if (p->normal[0]*emins[0] + p->normal[1]*emins[1] + p->normal[2]*emins[2] < p->dist)
				return true;
			break;
		}
	}
	return false;
}
/*
===============
R_CullModelForEntity -- johnfitz -- uses correct bounds based on rotation
===============
*/
qboolean R_CullModelForEntity (entity_t *e)
{
	vec3_t mins, maxs;

	if (e->angles[0] || e->angles[2]) //pitch or roll
	{
		VectorAdd (e->origin, e->model->rmins, mins);
		VectorAdd (e->origin, e->model->rmaxs, maxs);
	}
	else if (e->angles[1]) //yaw
	{
		VectorAdd (e->origin, e->model->ymins, mins);
		VectorAdd (e->origin, e->model->ymaxs, maxs);
	}
	else //no rotation
	{
		VectorAdd (e->origin, e->model->mins, mins);
		VectorAdd (e->origin, e->model->maxs, maxs);
	}

	return R_CullBox (mins, maxs);
}

/*
===============
R_RotateForEntity -- johnfitz -- modified to take origin and angles instead of pointer to entity
===============
*/
void R_RotateForEntity (vec3_t origin, vec3_t angles, unsigned char scale)
{
	glTranslatef (origin[0],  origin[1],  origin[2]);
	glRotatef (angles[1],  0, 0, 1);
	glRotatef (-angles[0],  0, 1, 0);
	glRotatef (angles[2],  1, 0, 0);

	if (scale != 16)
		glScalef (scale/16.0, scale/16.0, scale/16.0);
}

/*
=============
GL_PolygonOffset -- johnfitz

negative offset moves polygon closer to camera
=============
*/
void GL_PolygonOffset (int offset)
{
	if (offset > 0)
	{
		glEnable (GL_POLYGON_OFFSET_FILL);
		glEnable (GL_POLYGON_OFFSET_LINE);
		glPolygonOffset(1, offset);
	}
	else if (offset < 0)
	{
		glEnable (GL_POLYGON_OFFSET_FILL);
		glEnable (GL_POLYGON_OFFSET_LINE);
		glPolygonOffset(-1, offset);
	}
	else
	{
		glDisable (GL_POLYGON_OFFSET_FILL);
		glDisable (GL_POLYGON_OFFSET_LINE);
	}
}

//==============================================================================
//
// SETUP FRAME
//
//==============================================================================

int SignbitsForPlane (mplane_t *out)
{
	int	bits, j;

	// for fast box on planeside test

	bits = 0;
	for (j=0 ; j<3 ; j++)
	{
		if (out->normal[j] < 0)
			bits |= 1<<j;
	}
	return bits;
}

/*
===============
TurnVector -- johnfitz

turn forward towards side on the plane defined by forward and side
if angle = 90, the result will be equal to side
assumes side and forward are perpendicular, and normalized
to turn away from side, use a negative angle
===============
*/
#define DEG2RAD( a ) ( (a) * M_PI_DIV_180 )
void TurnVector (vec3_t out, const vec3_t forward, const vec3_t side, float angle)
{
	float scale_forward, scale_side;

	scale_forward = cos( DEG2RAD( angle ) );
	scale_side = sin( DEG2RAD( angle ) );

	out[0] = scale_forward*forward[0] + scale_side*side[0];
	out[1] = scale_forward*forward[1] + scale_side*side[1];
	out[2] = scale_forward*forward[2] + scale_side*side[2];
}

/*
===============
R_SetFrustum -- johnfitz -- rewritten
===============
*/
void R_SetFrustum (float fovx, float fovy)
{
	int		i;

	if (r_stereo.value)
		fovx += 10; //silly hack so that polygons don't drop out becuase of stereo skew

	TurnVector(frustum[0].normal, vpn, vright, fovx/2 - 90); //left plane
	TurnVector(frustum[1].normal, vpn, vright, 90 - fovx/2); //right plane
	TurnVector(frustum[2].normal, vpn, vup, 90 - fovy/2); //bottom plane
	TurnVector(frustum[3].normal, vpn, vup, fovy/2 - 90); //top plane

	for (i=0 ; i<4 ; i++)
	{
		frustum[i].type = PLANE_ANYZ;
		frustum[i].dist = DotProduct (r_origin, frustum[i].normal); //FIXME: shouldn't this always be zero?
		frustum[i].signbits = SignbitsForPlane (&frustum[i]);
	}
}

/*
=============
GL_SetFrustum -- johnfitz -- written to replace MYgluPerspective
=============
*/
#define NEARCLIP 4
float frustum_skew = 0.0; //used by r_stereo
/*void GL_SetFrustum(float fovx, float fovy)
{
	float xmax, ymax;
	xmax = NEARCLIP * tan( fovx * M_PI / 360.0 );
	ymax = NEARCLIP * tan( fovy * M_PI / 360.0 );
	glFrustum(-xmax + frustum_skew, xmax + frustum_skew, -ymax, ymax, NEARCLIP, gl_farclip.value);
}*/

//=============================================================================
// perf B9 -- r_renderscale: render the whole 3D view into a smaller framebuffer
// object, then stretch it back over the view rect.  GPU fill cost drops with the
// area (a 50% render scale is a quarter of the fragments) while the 2D HUD and
// menus keep drawing at native resolution on the front buffer afterwards.
// vitaGL has real FBOs; desktop gets them via GL_EXT_framebuffer_object.
// Unlike legacy r_scale this needs no glCopyTexSubImage2D readback (vitaGL has
// none), which is why r_scale stayed #ifndef VITA.
//=============================================================================
qboolean	gl_fbo_able;
QS_PFNGLGENFRAMEBUFFERSPROC GL_GenFramebuffersFunc;
QS_PFNGLDELETEFRAMEBUFFERSPROC GL_DeleteFramebuffersFunc;
QS_PFNGLBINDFRAMEBUFFERPROC GL_BindFramebufferFunc;
QS_PFNGLCHECKFRAMEBUFFERSTATUSPROC GL_CheckFramebufferStatusFunc;
QS_PFNGLFRAMEBUFFERTEXTURE2DPROC GL_FramebufferTexture2DFunc;
QS_PFNGLGENRENDERBUFFERSPROC GL_GenRenderbuffersFunc;
QS_PFNGLDELETERENDERBUFFERSPROC GL_DeleteRenderbuffersFunc;
QS_PFNGLBINDRENDERBUFFERPROC GL_BindRenderbufferFunc;
QS_PFNGLRENDERBUFFERSTORAGEPROC GL_RenderbufferStorageFunc;
QS_PFNGLFRAMEBUFFERRENDERBUFFERPROC GL_FramebufferRenderbufferFunc;

static GLuint	rs_fbo, rs_fbo_color, rs_fbo_depth;
static int		rs_fbo_w, rs_fbo_h, rs_fbo_tw, rs_fbo_th;
static int		rs_blit_x, rs_blit_y, rs_blit_w, rs_blit_h;
qboolean		rs_fbo_active;	// set by R_SetupGL, consumed by R_RenderView
static qboolean	rs_fbo_failed;	// creation failed once -- stay native this session

/*
=============
R_ScaleFBO_Delete
=============
*/
void R_ScaleFBO_Delete (void)
{
	if (GL_DeleteFramebuffersFunc && rs_fbo)
		GL_DeleteFramebuffersFunc (1, &rs_fbo);
	if (GL_DeleteRenderbuffersFunc && rs_fbo_depth)
		GL_DeleteRenderbuffersFunc (1, &rs_fbo_depth);
	if (rs_fbo_color)
		glDeleteTextures (1, &rs_fbo_color);
	rs_fbo = rs_fbo_color = rs_fbo_depth = 0;
	rs_fbo_w = rs_fbo_h = rs_fbo_tw = rs_fbo_th = 0;
}

/*
=============
R_ScaleFBO_Resize -- bind the low-res target, or say "stay native"
=============
*/
static qboolean R_ScaleFBO_Resize (void)
{
	float	eff;
	int		iscale, w, h, tw, th;

	// hud_mapshot forces a clean native render for map thumbnails
	if (!gl_fbo_able || rs_fbo_failed || hud_mapshot.value)
		return false;
	eff = CLAMP (0.25f, r_renderscale.value, 1.0f);
	if (eff >= 1.0f)
		return false;

	iscale = CLAMP (1, (int)r_scale.value, 4);	// legacy r_scale still applies on top
	w = (int)(r_refdef.vrect.width / iscale * eff);
	h = (int)(r_refdef.vrect.height / iscale * eff);
	if (w < 16) w = 16;
	if (h < 16) h = 16;

	if (w != rs_fbo_w || h != rs_fbo_h)
	{
		tw = w;
		th = h;
#ifdef VITA
		/* NO padding on Vita: vitaGL derives the framebuffer size from the
		 * attached texture (framebuffers.c: fb->width = sceGxmTextureGetWidth).
		 * A padded texture therefore made a 512x512 target that we only drew
		 * a 480x272 corner of, and the blit sampled the wrong sub-rect (the
		 * device showed the scene in a band, 2026-11-18). vitaGL has no NPOT
		 * limitation, so exact size keeps target == render area (uv 0..1). */
#else
		if (!gl_texture_NPOT)	// pad like R_ScaleView does, correct with smax/tmax
		{
			tw = TexMgr_Pad (tw);
			th = TexMgr_Pad (th);
		}
#endif
		R_ScaleFBO_Delete ();
		GL_GenFramebuffersFunc (1, &rs_fbo);
		GL_BindFramebufferFunc (GL_FRAMEBUFFER, rs_fbo);

		glGenTextures (1, &rs_fbo_color);
		glBindTexture (GL_TEXTURE_2D, rs_fbo_color);
		glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA, tw, th, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		GL_FramebufferTexture2DFunc (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, rs_fbo_color, 0);

#ifndef VITA	// desktop GL needs an explicit depth attachment
		GL_GenRenderbuffersFunc (1, &rs_fbo_depth);
		GL_BindRenderbufferFunc (GL_RENDERBUFFER, rs_fbo_depth);
		GL_RenderbufferStorageFunc (GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, tw, th);
		GL_FramebufferRenderbufferFunc (GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rs_fbo_depth);
#else
		// vitaGL: do NOT allocate a depth renderbuffer here. The linked
		// vintage crashes (data abort, NULL deref in initDepthStencilBuffer)
		// when glRenderbufferStorage is called with a depth format --
		// verified from a device psp2dmp capture of the r_renderscale path.
		// Leaving depthbuffer_ptr NULL makes vitaGL auto-allocate a hidden
		// depth surface at the FBO's size on first scene begin (gxm.c),
		// and glCheckFramebufferStatus below still reports COMPLETE with
		// only the color texture attached.
#endif

		if (GL_CheckFramebufferStatusFunc (GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		{
			GL_BindFramebufferFunc (GL_FRAMEBUFFER, 0);
			R_ScaleFBO_Delete ();
			rs_fbo_failed = true;
			Con_Warning ("r_renderscale: FBO incomplete, staying at native resolution\n");
			return false;
		}
		rs_fbo_w = w; rs_fbo_h = h; rs_fbo_tw = tw; rs_fbo_th = th;
		// one line per resize -- device diagnostics for the partial-render report
		Con_Printf ("r_renderscale: FBO %ix%i tex %ix%i vrect %ix%i iscale %i eff %i%% npot %i\n",
			w, h, tw, th, r_refdef.vrect.width, r_refdef.vrect.height, iscale,
			(int)(eff * 100.0f), (int)!gl_texture_NPOT);
	Con_Printf ("r_renderscale: blit %i,%i %ix%i screen %ix%i flip %i\n",
			(int)(glx + r_refdef.vrect.x),
			(int)(gly + glheight - r_refdef.vrect.y - r_refdef.vrect.height),
			(int)(r_refdef.vrect.width / iscale),
			(int)(r_refdef.vrect.height / iscale),
			(int)glwidth, (int)glheight, (int)r_renderscale_flip.value);
	}

	// front-buffer rect the blit fills -- deliberately the same rect legacy
	// R_SetupGL/R_ScaleView use for an r_scale pass, so the two compose
	rs_blit_x = glx + r_refdef.vrect.x;
	rs_blit_y = gly + glheight - r_refdef.vrect.y - r_refdef.vrect.height;
	rs_blit_w = r_refdef.vrect.width / iscale;
	rs_blit_h = r_refdef.vrect.height / iscale;

	GL_BindFramebufferFunc (GL_FRAMEBUFFER, rs_fbo);
	return true;
}

/*
=============
R_ScaleFBO_BlitView -- stretch the low-res render back over the view rect
=============
*/
static void R_ScaleFBO_BlitView (void)
{
	float smax, tmax;

	GL_BindFramebufferFunc (GL_FRAMEBUFFER, 0);
	glViewport (rs_blit_x, rs_blit_y, rs_blit_w, rs_blit_h);

	GL_DisableMultitexture ();
	glBindTexture (GL_TEXTURE_2D, rs_fbo_color);

	glDisable (GL_ALPHA_TEST);
	glDisable (GL_DEPTH_TEST);
	glDisable (GL_CULL_FACE);
	glDisable (GL_BLEND);
	glColor4f (1, 1, 1, 1);

	smax = rs_fbo_w / (float)rs_fbo_tw;	// normally 1.0, < 1 when padded
	tmax = rs_fbo_h / (float)rs_fbo_th;

#ifdef VITA
	/* Device report (2026-11-18): the world appeared squeezed into the top
	 * third with black below.  vitaGL does not treat the clip-space quad +
	 * identity matrices the way desktop GL does, but every 2D canvas in
	 * this engine draws fine through a y-down pixel-space glOrtho, so use
	 * that idiom here instead of -1..1 clip coords.  r_renderscale_flip
	 * covers the FBO v-orientation question (vitaGL flips FBO targets by
	 * design; setting it to 1 swaps the two v edges). */
	{
		float bw = (float)rs_blit_w, bh = (float)rs_blit_h;
		float vt = r_renderscale_flip.value ? 0.0f : tmax;	/* top edge v */
		float vb = r_renderscale_flip.value ? tmax : 0.0f;	/* bottom edge v */

		glMatrixMode (GL_PROJECTION);
		glLoadIdentity ();
		glOrtho (0, bw, bh, 0, -99999, 99999);
		glMatrixMode (GL_MODELVIEW);
		glLoadIdentity ();

		glBegin (GL_QUADS);
			glTexCoord2f (0, vt);
			glVertex2f (0, 0);
			glTexCoord2f (smax, vt);
			glVertex2f (bw, 0);
			glTexCoord2f (smax, vb);
			glVertex2f (bw, bh);
			glTexCoord2f (0, vb);
			glVertex2f (0, bh);
		glEnd ();
	}
#else
	glMatrixMode (GL_PROJECTION);
	glLoadIdentity ();
	glMatrixMode (GL_MODELVIEW);
	glLoadIdentity ();

	glBegin (GL_QUADS);
		glTexCoord2f (0, 0);
		glVertex2f (-1, -1);
		glTexCoord2f (smax, 0);
		glVertex2f (1, -1);
		glTexCoord2f (smax, tmax);
		glVertex2f (1, 1);
		glTexCoord2f (0, tmax);
		glVertex2f (-1, 1);
	glEnd ();
#endif

	GL_ClearBindings ();
	rs_fbo_active = false;
}

/*
=============
R_SetupGL
=============
*/
void R_SetupGL (void)
{
	int scale;

	//johnfitz -- rewrote this section
	if (!r_refdef.drawworld)
		scale = 1;	//don't rescale. we can't handle rescaling transparent parts.
	else
		scale =  CLAMP(1, (int)r_scale.value, 4); // ericw -- see R_ScaleView
	// perf B9 -- r_renderscale redirects every pass into a reduced FBO
	rs_fbo_active = R_ScaleFBO_Resize ();
	if (rs_fbo_active)
		glViewport (0, 0, rs_fbo_w, rs_fbo_h);
	else
	glViewport (glx + r_refdef.vrect.x,
				gly + glheight - r_refdef.vrect.y - r_refdef.vrect.height,
				r_refdef.vrect.width / scale,
				r_refdef.vrect.height / scale);
	//johnfitz

	#if 1	//Spike: these should be equivelent. gpus tend not to use doubles in favour of speed, so no loss there.
	{
		mat4_t mat;
		Matrix4_ProjectionMatrix(r_fovx, r_fovy, NEARCLIP, gl_farclip.value, false, frustum_skew, 0, mat);
		glMatrixMode(GL_PROJECTION);
		glLoadMatrixf(mat);

		Matrix4_ViewMatrix(r_refdef.viewangles, r_refdef.vieworg, mat);
		glMatrixMode(GL_MODELVIEW);
		glLoadMatrixf(mat);
    }
	#else
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity ();
	GL_SetFrustum (r_fovx, r_fovy); //johnfitz -- use r_fov* vars

//	glCullFace(GL_BACK); //johnfitz -- glquake used CCW with backwards culling -- let's do it right

	glMatrixMode(GL_MODELVIEW);
    glLoadIdentity ();

    glRotatef (-90,  1, 0, 0);	    // put Z going up
    glRotatef (90,  0, 0, 1);	    // put Z going up
    glRotatef (-r_refdef.viewangles[2],  1, 0, 0);
    glRotatef (-r_refdef.viewangles[0],  0, 1, 0);
    glRotatef (-r_refdef.viewangles[1],  0, 0, 1);
    glTranslatef (-r_refdef.vieworg[0],  -r_refdef.vieworg[1],  -r_refdef.vieworg[2]);
    #endif

	//
	// set drawing parms
	//
	if (gl_cull.value)
		glEnable(GL_CULL_FACE);
	else
		glDisable(GL_CULL_FACE);

	glDisable(GL_BLEND);
	glDisable(GL_ALPHA_TEST);
	glEnable(GL_DEPTH_TEST);
}

/*
=============
R_Clear -- johnfitz -- rewritten and gutted
=============
*/
void R_Clear (void)
{
	unsigned int clearbits;

	// perf B9 -- R_Clear is the frame's first GL call, so bind the
	// r_renderscale target right here; otherwise the clear lands on the front
	// buffer and the FBO accumulates forever (ghost trails + stale depth).
	// R_SetupGL binds again per pass -- harmless, same target.
	rs_fbo_active = R_ScaleFBO_Resize ();
	if (rs_fbo_active)
		glViewport (0, 0, rs_fbo_w, rs_fbo_h);

	clearbits = GL_DEPTH_BUFFER_BIT;
	// from mh -- if we get a stencil buffer, we should clear it, even though we don't use it
	if (gl_stencilbits)
		clearbits |= GL_STENCIL_BUFFER_BIT;
	if (gl_clear.value && !skyroom_drawn && r_refdef.drawworld)
		clearbits |= GL_COLOR_BUFFER_BIT;
	glClear (clearbits);
}

/*
===============
R_SetupScene -- johnfitz -- this is the stuff that needs to be done once per eye in stereo mode
===============
*/
void R_SetupScene (void)
{
	R_PushDlights ();
	R_AnimateLight ();
	r_framecount++;
	R_SetupGL ();
}

/*
===============
R_SetupView -- johnfitz -- this is the stuff that needs to be done once per frame, even in stereo mode
===============
*/
void R_SetupView (void)
{
	int viewcontents;	//spike -- rewrote this a little
	int i;
	Fog_SetupFrame (); //johnfitz

// build the transformation matrix for the given view angles
	VectorCopy (r_refdef.vieworg, r_origin);
	AngleVectors (r_refdef.viewangles, vpn, vright, vup);

	if (r_refdef.drawworld)
	{
// current viewleaf
		r_oldviewleaf = r_viewleaf;
		r_viewleaf = Mod_PointInLeaf (r_origin, cl.worldmodel);
		viewcontents = r_viewleaf->contents;

		//spike -- FTE_ENT_SKIN_CONTENTS -- added this loop for moving water volumes, to avoid v_cshift etc hacks.
		for (i = 0; i < cl.num_entities && viewcontents == CONTENTS_EMPTY; i++)
		{
			mleaf_t *subleaf;
			vec3_t relpos;
			if (cl.entities[i].model && cl.entities[i].model->type==mod_brush)
			{
				VectorSubtract(r_origin, cl.entities[i].origin, relpos);
				if (cl.entities[i].angles[0] || cl.entities[i].angles[1] || cl.entities[i].angles[2])
				{	//rotate the point, just in case.
					vec3_t axis[3], t;
					AngleVectors(cl.entities[i].angles, axis[0], axis[1], axis[2]);
					VectorCopy(relpos, t);
					relpos[0] = DotProduct(t, axis[0]);
					relpos[0] = -DotProduct(t, axis[1]);
					relpos[0] = DotProduct(t, axis[2]);
				}
				subleaf = Mod_PointInLeaf (relpos, cl.entities[i].model);
				if ((char)cl.entities[i].skinnum < 0)
					viewcontents = ((subleaf->contents == CONTENTS_SOLID)?(char)cl.entities[i].skinnum:CONTENTS_EMPTY);
				else
					viewcontents = subleaf->contents;
			}
		}
	}
	else
		viewcontents = CONTENTS_EMPTY;

	V_SetContentsColor (viewcontents);
	V_CalcBlend ();

	r_cache_thrash = false;

	//johnfitz -- calculate r_fovx and r_fovy here
	r_fovx = r_refdef.fov_x;
	r_fovy = r_refdef.fov_y;
	if (r_waterwarp.value)
	{
		if (viewcontents == CONTENTS_WATER || viewcontents == CONTENTS_SLIME || viewcontents == CONTENTS_LAVA)
		{
			//variance is a percentage of width, where width = 2 * tan(fov / 2) otherwise the effect is too dramatic at high FOV and too subtle at low FOV.  what a mess!
			r_fovx = atan(tan(DEG2RAD(r_refdef.fov_x) / 2) * (0.97 + sin(cl.time * 1.5) * 0.03)) * 2 / M_PI_DIV_180;
			r_fovy = atan(tan(DEG2RAD(r_refdef.fov_y) / 2) * (1.03 - sin(cl.time * 1.5) * 0.03)) * 2 / M_PI_DIV_180;
		}
	}
	//johnfitz

	R_SetFrustum (r_fovx, r_fovy); //johnfitz -- use r_fov* vars

	if (r_refdef.drawworld)
	{
		R_MarkSurfaces (); //johnfitz -- create texture chains from PVS

		R_CullSurfaces (); //johnfitz -- do after R_SetFrustum and R_MarkSurfaces

		if (!skyroom_drawn)
			R_UpdateWarpTextures (); //johnfitz -- do this before R_Clear
	}

	R_Clear ();

	//johnfitz -- cheat-protect some draw modes
	r_drawflat_cheatsafe = r_fullbright_cheatsafe = r_lightmap_cheatsafe = false;
	r_drawworld_cheatsafe = r_refdef.drawworld;
	if ((cl.maxclients == 1 || COM_CheckParm ("-editor") || Cvar_VariableValue ("editor_mode")) && r_refdef.drawworld)	//r100/r101 editor exception
	{
		if (!r_drawworld.value) r_drawworld_cheatsafe = false;

		if (r_drawflat.value) r_drawflat_cheatsafe = true;
		else if (r_fullbright.value || !cl.worldmodel->lightdata) r_fullbright_cheatsafe = true;
		else if (r_lightmap.value) r_lightmap_cheatsafe = true;
	}
	//johnfitz
}

//==============================================================================
//
// RENDER VIEW
//
//==============================================================================

/*
=============
R_DrawEntitiesOnList
=============
*/
static void R_MuzzleFlashMove (entity_t *e);	/* r274 */
void R_DrawEntitiesOnList (qboolean alphapass) //johnfitz -- added parameter
{
	int		i;

	if (!r_drawentities.value)
		return;

	//johnfitz -- sprites are not a special case
	for (i=0 ; i<cl_numvisedicts ; i++)
	{
		currententity = cl_visedicts[i];

		//johnfitz -- if alphapass is true, draw only alpha entites this time
		//if alphapass is false, draw only nonalpha entities this time
		if ((ENTALPHA_DECODE(currententity->alpha) < 1 && !alphapass) ||
			(ENTALPHA_DECODE(currententity->alpha) == 1 && alphapass))
			continue;

		//johnfitz -- chasecam
		if (currententity == &cl.entities[cl.viewentity])
			currententity->angles[0] *= 0.3;
		//johnfitz

		//spike -- this would be more efficient elsewhere, but its more correct here.
		if (currententity->eflags & EFLAGS_EXTERIORMODEL)
			continue;

		{
			double	perf_t0 = Perf_ModelT0 ();	// perf B11: per-model ENT cost

			switch (currententity->model->type)
			{
				case mod_alias:
					R_DrawAliasModel (currententity);
					break;
				case mod_brush:
					R_DrawBrushModel (currententity);
					break;
				case mod_sprite:
					R_MuzzleFlashMove (currententity);
					R_DrawSpriteModel (currententity);
					break;
				case mod_ext_invalid:
					//nothing. could draw a blob instead.
					break;
			}
			Perf_ModelDraw (currententity->model->name, perf_t0);
		}
	}
}

/*
=============
R_DrawViewModel -- johnfitz -- gutted
=============
*/
/* r273b (user: "the pink dot in wrong spot" on the assault rifle and rocket
 * launcher): a muzzle vertex belongs to ONE model -- vertex 908 of
 * v_needle.mdl is not a vertex of v_ar2.mdl, so the index has to be looked up
 * per viewmodel. tools/muzzle.py's `list` prints the frontmost vertex of any
 * viewmodel, so this table is just the answers it gave. r_muzzle_vert still
 * overrides it for experimenting. */
typedef struct
{
	const char	*model;
	int			vert;
	float		off[3];		/* model space, world units: out of the mouth */
} muzzle_entry_t;

static const muzzle_entry_t muzzle_table[] =
{
	/* r273g (user: "rocket launcher is by hands, pistol is by the ironsight,
	 * sniper I dont see it"): these are rim vertices from
	 * `tools/muzzle.py list`, the seam duplicates that ring a barrel mouth.
	 * r273i (user: "rocket is backwards. the nozzle was identified as the
	 * butt"): v_rocket is modelled facing -x, so its mouth is the MINIMUM x
	 * end (ring 713-748 at x=38), not the maximum. Use `--axis=-x` on that
	 * model. The off[] column pushes the mark out of the tube, because a rim
	 * vertex sits inside it ("pistol is still inside the nozzle").
	 * r273j (user: "needler has none?"): the loader builds its vertex
	 * buffer from the triangles, so a vertex no triangle references has no
	 * mesh slot and nothing can be drawn there. The needler's 903-910 and
	 * the plasma rifle's 695-705 are exactly those decoys. `tools/muzzle.py
	 * list` now ranks referenced vertices only. */
	/* r273l (user: "both the sniper and pistol were super off, but you seem
	 * like you moved it left and below the nozzle ... now the assault rifle is
	 * too high"): the per-gun y/z offsets were the mistake. A tip plane also
	 * catches the front sight or a hand, so its centroid is not the bore, and
	 * nudging toward it pushed the mark sideways and down. The mark now sits
	 * exactly on the chosen ring vertex with a small push along the barrel
	 * (+x) and nothing else; r_muzzle_off still overrides it live.
	 * The rocket is the +x annulus (two concentric rings = a tube mouth). */
	/* r278 (user: "once you figure out which weapon is pistol vs shotgun,
	 * add comments to the code please lmao"): the model names lie. Solitude
	 * keeps Quake's v_shot.mdl for the MAGNUM and wears the shotgun on
	 * v_shot2.mdl, so "shot" in a filename means pistol here and "shot2"
	 * means shotgun. The mapping is authoritative in qcc-src/weapons.qc
	 * W_UpdateWeapon: WEAPON_PISTOL -> v_shot.mdl (the Magnum),
	 * WEAPON_SHOT -> v_shot2.mdl (the shotgun), WEAPON_AR -> v_nail.mdl
	 * (the Assault Rifle). v_shotgun.mdl is only precached and never
	 * assigned to a weaponmodel, so its row is kept harmless rather than
	 * deleted; if a gun ever fails to draw a mark, check the model name in
	 * the `DBG muzzle progs/...` console line before touching this table. */
	{ "v_shot",	564, { 5, 0, 0 } },	/* MAGNUM  (WEAPON_PISTOL) */
	/* r279 (user: "you went backwards"): 869 is a stray spike -- with the
	 * blend fix it flew clean off the gun, so the mid-body look was the blend
	 * error, not the wrong vertex. Back to 814, the rim of the x=225 bore
	 * ring, which is the only bore-sized hole in the mesh. */
	/* r280 (user: "every other gun the pink follows when I reload. shotgun it
	 * stays static"): 814 does not move with the pump -- it is a piece of the
	 * receiver that happens to sit at the muzzle at rest. 869 is frontmost in
	 * 17 of the 48 frames and swings from x=229 to x=112 through the pump, so
	 * it is the vertex that actually rides the barrel. */
	{ "v_shot2",	869, { 0, 0, 0 } },	/* SHOTGUN (WEAPON_SHOT) -- "shot2", not "shotgun" */
	{ "v_shotgun",	823, { 2, 0, 0 } },	/* precached only, never a player viewmodel */
	{ "v_rocket",	866, { 6, 0, 0 } },	/* ROCKET LAUNCHER, bore is the +x annulus */
	{ "v_uzi",	474, { 2, 0, 0 } },	/* SMG */
	{ "v_sniper",	524, { 2, 0, 0 } },	/* SNIPER RIFLE */
	{ "v_plpist",	829, { 5, 0, 0 } },	/* PLASMA PISTOL (covenant, no powder flash) */
	{ "v_needle",	442, { 2, 0, 0 } },	/* NEEDLER -- 914 is a spike that swings x 140..241 */
	{ "v_plrifle",	502, { 2, 0, 0 } },	/* PLASMA RIFLE */
	{ "v_nail",	683, { 2, 0, 0 } },	/* ASSAULT RIFLE (WEAPON_AR) */
	{ "v_ar2",	683, { 2, 0, 0 } },	/* same mesh as v_nail, alternate name */
	{ "v_skull",	455, { 0, 0, 0 } },	/* SKULL */
	{ "v_br",	 88, { 0, 0, 0 } },	/* BATTLE RIFLE */
	{ "v_sword",	272, { 0, 0, 0 } },	/* ENERGY SWORD */
	{ NULL,		  0, { 0, 0, 0 } }
};

static const muzzle_entry_t *R_MuzzleEntry (const char *name)
{
	const char	*base, *dot;
	int			i, len;

	if (!name)
		return NULL;

	/* Compare the file stem exactly. q_strcasestr would let "v_shot" match
	 * "v_shotgun" and "v_nail" match "v_nailgun". */
	base = strrchr (name, '/');
	base = base ? base + 1 : name;
	dot = strrchr (base, '.');
	len = dot ? (int)(dot - base) : (int)strlen (base);

	for (i = 0; muzzle_table[i].model; i++)
		if ((int)strlen (muzzle_table[i].model) == len &&
		    !q_strncasecmp (base, muzzle_table[i].model, len))
			return &muzzle_table[i];

	return NULL;
}

/* r273e (user sent three screenshots: the dot sat beside the gun on every
 * weapon): the old code guessed which pose was being drawn from
 * e->lerp.state.currentpose, but the mesh is sampled from lerpdata.pose1 /
 * pose2 inside R_DrawAliasModel. So this file no longer computes a point at
 * all -- it only says WHICH vertex to mark, and r_alias.c reads that vertex
 * out of the very pose it is drawing, inside the model's own matrix. */
int	r_muzzle_marker_vert = -1;
int	r_muzzle_marker_dyn = 0;	/* r281: mark the pose's own extreme vertex */
float	r_muzzle_marker_off[3];		/* r273i: model space, world units */

/* r273j: when a gun is first drawn with r_muzzle_debug on, list the five
 * most-forward and five most-rearward vertices of the mesh, so a mark that
 * landed on the wrong end can be moved with r_muzzle_vert without guessing.
 * The indices are what r_muzzle_vert wants; the numbers in brackets are raw
 * model-space x. */
static void R_MuzzleReport (entity_t *e)
{
	static char	last[64];
	aliashdr_t	*hdr;
	aliasmesh_t	*desc;
	trivertx_t	*verts;
	const char	*nm;
	struct { int v; float x; } hi[5], lo[5];
	int		pose, i, j;

	if (!r_muzzle_debug.value || !e || !e->model || !e->model->cache.data)
		return;

	nm = e->model->name;
	if (!nm || !strcmp (nm, last))
		return;
	Q_strncpy (last, nm, sizeof (last));

	hdr = (aliashdr_t *)e->model->cache.data;
	if (hdr->poseverttype != PV_QUAKE1 || hdr->numverts_vbo <= 0 || !hdr->meshdesc || !hdr->vertexes)
		return;

	desc = (aliasmesh_t *)((byte *)hdr + hdr->meshdesc);
	verts = (trivertx_t *)((byte *)hdr + hdr->vertexes);
	pose = e->lerp.state.currentpose;
	if (pose < 0 || pose >= hdr->nummorphposes)
		pose = 0;

	for (i = 0; i < 5; i++)
	{
		hi[i].v = -1; hi[i].x = -1e9f;
		lo[i].v = -1; lo[i].x = 1e9f;
	}

	for (j = 0; j < hdr->numverts_vbo; j++)
	{
		float	x = verts[pose * hdr->numverts_vbo + j].v[0];
		int	v = desc[j].vertindex;

		if (x > hi[4].x)
		{
			for (i = 4; i > 0 && hi[i-1].x < x; i--)
				hi[i] = hi[i-1];
			hi[i].v = v; hi[i].x = x;
		}
		if (x < lo[4].x)
		{
			for (i = 4; i > 0 && lo[i-1].x > x; i--)
				lo[i] = lo[i-1];
			lo[i].v = v; lo[i].x = x;
		}
	}

	Con_Printf ("muzzle %s: front", nm);
	for (i = 0; i < 5; i++)
		Con_Printf (" %d(%.0f)", hi[i].v, hi[i].x);
	Con_Printf (" | back");
	for (i = 0; i < 5; i++)
		Con_Printf (" %d(%.0f)", lo[i].v, lo[i].x);
	Con_Printf ("\n");
}

static int R_MuzzleVertexFor (entity_t *e)
{
	aliashdr_t		*hdr;
	const muzzle_entry_t	*ent;
	int			vert;

	if (!e || !e->model || !e->model->cache.data)
		return -1;

	hdr = (aliashdr_t *) e->model->cache.data;
	ent = R_MuzzleEntry (e->model->name);

	vert = (int) r_muzzle_vert.value;
	if (vert < 0 && ent)
		vert = ent->vert;

	/* r281 (user: "every other gun the pink follows when I reload. shotgun it
	 * stays static", then "back to being not at the front"): no fixed vertex
	 * can work here. This model's frames translate the whole mesh, so the
	 * vertex furthest along the barrel is a DIFFERENT vertex in different
	 * poses (869 is front in 17 of 48 frames, 874-876 during the pump). So
	 * this gun marks the pose's own extreme point along +x at draw time. */
	/* r282 (user drew a purple circle on the nozzle and a red one on the
	 * stock): the nozzle is the LOW-x end of this model -- the +x end is the
	 * hand and stock. So the dynamic mark takes the minimum, not the
	 * maximum: -1 = low end, +1 = high end, 0 = use the stored vertex. */
	/* r282b (user: "wtf? you added it to the butt?" -- so the low-x end is
	 * the stock and the nozzle is the HIGH-x end after all): +1 takes the
	 * pose's maximum along x. -1 = low end, +1 = high end, 0 = stored
	 * vertex. The earlier fixed vertex 869 was never the extreme, which is
	 * why it always read mid-model. */
	r_muzzle_marker_dyn = (ent && !strcmp (ent->model, "v_shot2")) ? 1 : 0;
	if (vert < 0 || vert >= hdr->numverts)
		return -1;

	/* r273i: r_muzzle_off wins while measuring, so a gun can be dialled in
	 * live from the console instead of rebuilding for every guess. */
	if (sscanf (r_muzzle_off.string, "%f %f %f",
			&r_muzzle_marker_off[0], &r_muzzle_marker_off[1], &r_muzzle_marker_off[2]) != 3)
	{
		if (ent)
			VectorCopy (ent->off, r_muzzle_marker_off);
		else
			r_muzzle_marker_off[0] = r_muzzle_marker_off[1] = r_muzzle_marker_off[2] = 0.0f;
	}

	return vert;
}

/* r274: first-person muzzle flash 2.0.
 *
 * QuakeC still spawns the flash as a world sprite at a hand-tuned offset
 * (weapons.qc muzzleflash2/3/4/5), which is why it slides and lags on the
 * recoil frame. We already trust a per-gun muzzle point, so when a flash
 * sprite appears next to the camera we move that sprite onto the barrel tip
 * of the held gun before it is drawn. Other players' flashes are far away
 * and keep their QuakeC offsets.
 */
static qboolean R_MuzzleModelPoint (entity_t *e, vec3_t out)
{
	aliashdr_t		*hdr;
	aliasmesh_t		*desc;
	trivertx_t		*verts, *tv = NULL;
	const muzzle_entry_t	*ent;
	float			off[3];
	int			vert, pose, i, k;

	if (!e || !e->model || e->model->type != mod_alias || !e->model->cache.data)
		return false;

	hdr = (aliashdr_t *) e->model->cache.data;
	if (hdr->poseverttype != PV_QUAKE1 || hdr->numverts_vbo <= 0 ||
	    !hdr->meshdesc || !hdr->vertexes)
		return false;

	ent = R_MuzzleEntry (e->model->name);
	vert = (int) r_muzzle_vert.value;
	if (vert < 0 && ent)
		vert = ent->vert;
	if (vert < 0 || vert >= hdr->numverts)
		return false;

	if (sscanf (r_muzzle_off.string, "%f %f %f", &off[0], &off[1], &off[2]) != 3)
	{
		if (ent)
			VectorCopy (ent->off, off);
		else
			off[0] = off[1] = off[2] = 0.0f;
	}

	/* The drawn pose comes from the frame table, so the flash and the gun
	 * agree even before the model has been drawn this frame. */
	pose = (int) e->frame;
	if (pose < 0 || pose >= hdr->numframes)
		pose = 0;
	pose = hdr->frames[pose].firstpose;
	if (pose < 0 || pose >= hdr->nummorphposes)
		pose = 0;

	desc = (aliasmesh_t *) ((byte *) hdr + hdr->meshdesc);
	verts = (trivertx_t *) ((byte *) hdr + hdr->vertexes);

	/* r282c (user: "the muzzle flash is still at the back?"): this path feeds
	 * the flash, and it still used the stored vertex, so a gun whose tip
	 * moves between poses put the flash on the receiver. Honour the same
	 * dyn end the marker uses. */
	if (ent && (r_muzzle_marker_dyn = (!strcmp (ent->model, "v_shot2") ? 1 : 0)) != 0)
	{
		int	bestj = -1;
		float	bestx = (r_muzzle_marker_dyn > 0) ? -1e9f : 1e9f;

		for (i = 0; i < hdr->numverts_vbo; i++)
		{
			float	x = verts[pose * hdr->numverts_vbo + i].v[0];

			if (r_muzzle_marker_dyn > 0 ? (x > bestx) : (x < bestx))
			{
				bestx = x;
				bestj = i;
			}
		}

		if (bestj >= 0)
			tv = &verts[pose * hdr->numverts_vbo + bestj];
	}
	else
	for (i = 0; i < hdr->numverts_vbo; i++)
		if (desc[i].vertindex == vert)
		{
			tv = &verts[pose * hdr->numverts_vbo + i];
			break;
		}

	if (!tv)
		return false;

	for (k = 0; k < 3; k++)
		out[k] = tv->v[k] * hdr->scale[k] + hdr->scale_origin[k] + off[k];

	return true;
}

static void R_MuzzleFlashMove (entity_t *e)
{
	vec3_t	p;
	float	m[16];
	int	i;

	if (!e || !e->model || e->model->type != mod_sprite || !e->model->name)
		return;
	if (!q_strcasestr (e->model->name, "muzzle"))
		return;
	if (!r_drawviewmodel.value || chase_active.value || hud_mapshot.value)
		return;
	if (!cl.viewent.model)
		return;

	/* QuakeC puts the local flash 28-55 units in front of the eye; anything
	 * further out belongs to somebody else. */
	for (i = 0; i < 3; i++)
	{
		float	d = e->origin[i] - r_refdef.vieworg[i];

		if (d > 120.0f || d < -120.0f)
			return;
	}

	if (!R_MuzzleModelPoint (&cl.viewent, p))
		return;

	/* Same transform R_DrawAliasModel gives the gun, so the flash lands
	 * exactly where the barrel is pointing. */
	glPushMatrix ();
	glLoadIdentity ();
	R_RotateForEntity (cl.viewent.origin, cl.viewent.angles, 16);
	glGetFloatv (GL_MODELVIEW_MATRIX, m);
	glPopMatrix ();

	for (i = 0; i < 3; i++)
		e->origin[i] = m[i] * p[0] + m[4 + i] * p[1] + m[8 + i] * p[2] + m[12 + i];
}

void R_DrawViewModel (void)
{
	if (!r_drawviewmodel.value || !r_drawentities.value || chase_active.value || skyroom_drawing/*silly depthrange*/ || hud_mapshot.value)
		return;

	if (cl.items & IT_INVISIBILITY || cl.stats[STAT_HEALTH] <= 0)
		return;

	currententity = &cl.viewent;
	if (!currententity->model)
		return;

	//johnfitz -- this fixes a crash
	if (currententity->model->type != mod_alias)
		return;
	//johnfitz

	// hack the depth range to prevent view model from poking into walls
	glDepthRange (0, 0.3);
	{
		double	perf_t0 = Perf_ModelT0 ();	// perf B11

		/* r273: draw the muzzle point as a magenta dot in the model's own
		 * space, so a screenshot says whether tools/muzzle.py's vertex
		 * numbers land on the barrel mouth. r273b: r_muzzle_vert >= 0 takes
		 * the point from the current pose (poseverts_mdl), which is what the
		 * flash will use -- a frozen number drifts on the recoil frame.
		 * r273c (user: "I ofc cant see the front of the gun standing behind
		 * it"): r_muzzle_debug 2 also draws the gun ON ITS OWN, turned to a
		 * three-quarter view in front of the camera, so the barrel mouth and
		 * the dot can actually be seen.
		 * r273d (user: "no dot seen but I also only see the back side of the
		 * model in front"): the dot is drawn INSIDE the alias model's own
		 * matrix now (R_DrawAliasModel reads r_muzzle_marker), so it can no
		 * longer drift off the mesh the way a separately rebuilt transform
		 * did, and the preview is turned round to show the FRONT. */
		{
			R_MuzzleReport (currententity);
			if (r_muzzle_debug.value)
				r_muzzle_marker_vert = R_MuzzleVertexFor (currententity);
			R_DrawAliasModel (currententity);
			r_muzzle_marker_vert = -1;
			Perf_ModelDraw (currententity->model->name, perf_t0);
		}

		if (r_muzzle_debug.value >= 2)
		{
			entity_t	e = *currententity;
			vec3_t		fwd, right, up;
			double		perf_t0 = Perf_ModelT0 ();

			AngleVectors (currententity->angles, fwd, right, up);
			e.origin[0] = r_refdef.vieworg[0] + fwd[0] * 90 + right[0] * 14 + up[0] * 2;
			e.origin[1] = r_refdef.vieworg[1] + fwd[1] * 90 + right[1] * 14 + up[1] * 2;
			e.origin[2] = r_refdef.vieworg[2] + fwd[2] * 90 + right[2] * 14 + up[2] * 2;
			e.angles[YAW] = currententity->angles[YAW] + 145;	/* r273d: barrel mouth towards the camera */
			e.angles[PITCH] = currententity->angles[PITCH] - 10;
			e.angles[ROLL] = 0;
			/* r273e: the preview is a throwaway copy, so pin its lerp state
			 * to the values above -- otherwise r_lerpmove blends it back
			 * toward the gun's own origin and the preview drifts. */
			VectorCopy (e.origin, e.previousorigin);
			VectorCopy (e.origin, e.currentorigin);
			VectorCopy (e.angles, e.previousangles);
			VectorCopy (e.angles, e.currentangles);
			e.lerpflags = 0;

			if (r_muzzle_debug.value)
				r_muzzle_marker_vert = R_MuzzleVertexFor (&e);
			R_DrawAliasModel (&e);
			r_muzzle_marker_vert = -1;
			Perf_ModelDraw (e.model->name, perf_t0);
		}
	}
	glDepthRange (0, 1);
}

/*
================
R_EmitWirePoint -- johnfitz -- draws a wireframe cross shape for point entities
================
*/
void R_EmitWirePoint (vec3_t origin)
{
	int size=8;

	glBegin (GL_LINES);
	glVertex3f (origin[0]-size, origin[1], origin[2]);
	glVertex3f (origin[0]+size, origin[1], origin[2]);
	glVertex3f (origin[0], origin[1]-size, origin[2]);
	glVertex3f (origin[0], origin[1]+size, origin[2]);
	glVertex3f (origin[0], origin[1], origin[2]-size);
	glVertex3f (origin[0], origin[1], origin[2]+size);
	glEnd ();
}

/*
================
R_EmitWireBox -- johnfitz -- draws one axis aligned bounding box
================
*/
void R_EmitWireBox (vec3_t mins, vec3_t maxs)
{
#ifdef VITA
	glBegin (GL_QUADS);
	glVertex3f (mins[0], mins[1], mins[2]);
	glVertex3f (mins[0], mins[1], maxs[2]);
	glVertex3f (maxs[0], mins[1], mins[2]);
	glVertex3f (maxs[0], mins[1], maxs[2]);
	glVertex3f (maxs[0], mins[1], mins[2]);
	glVertex3f (maxs[0], mins[1], maxs[2]);
	glVertex3f (maxs[0], maxs[1], mins[2]);
	glVertex3f (maxs[0], maxs[1], maxs[2]);
	glVertex3f (maxs[0], maxs[1], mins[2]);
	glVertex3f (maxs[0], maxs[1], maxs[2]);
	glVertex3f (mins[0], maxs[1], mins[2]);
	glVertex3f (mins[0], maxs[1], maxs[2]);
	glVertex3f (mins[0], maxs[1], mins[2]);
	glVertex3f (mins[0], maxs[1], maxs[2]);
	glVertex3f (mins[0], mins[1], mins[2]);
	glVertex3f (mins[0], mins[1], maxs[2]);
	glEnd ();
#else
	glBegin (GL_QUAD_STRIP);
	glVertex3f (mins[0], mins[1], mins[2]);
	glVertex3f (mins[0], mins[1], maxs[2]);
	glVertex3f (maxs[0], mins[1], mins[2]);
	glVertex3f (maxs[0], mins[1], maxs[2]);
	glVertex3f (maxs[0], maxs[1], mins[2]);
	glVertex3f (maxs[0], maxs[1], maxs[2]);
	glVertex3f (mins[0], maxs[1], mins[2]);
	glVertex3f (mins[0], maxs[1], maxs[2]);
	glVertex3f (mins[0], mins[1], mins[2]);
	glVertex3f (mins[0], mins[1], maxs[2]);
	glEnd ();
#endif
}

/*
================
R_ShowBoundingBoxes -- johnfitz

draw bounding boxes -- the server-side boxes, not the renderer cullboxes
================
*/
void R_ShowBoundingBoxes (void)
{
	extern		edict_t *sv_player;
	vec3_t		mins,maxs;
	edict_t		*ed;
	int			i;
	qcvm_t 		*oldvm;	//in case we ever draw a scene from within csqc.

	if (!r_showbboxes.value || cl.maxclients > 1 || !r_drawentities.value || !sv.active)
		return;

	glDisable (GL_DEPTH_TEST);
	glPolygonMode (GL_FRONT_AND_BACK, GL_LINE);
	GL_PolygonOffset (OFFSET_SHOWTRIS);
	glDisable (GL_TEXTURE_2D);
	glDisable (GL_CULL_FACE);
	glColor3f (1,1,1);

	oldvm = qcvm;
	PR_SwitchQCVM(NULL);
	PR_SwitchQCVM(&sv.qcvm);
	for (i=0, ed=NEXT_EDICT(qcvm->edicts) ; i<qcvm->num_edicts ; i++, ed=NEXT_EDICT(ed))
	{
		if (ed == sv_player)
			continue; //don't draw player's own bbox

//		if (r_showbboxes.value != 2)
//			if (!SV_VisibleToClient (sv_player, ed, sv.worldmodel))
//				continue; //don't draw if not in pvs

		if (ed->v.mins[0] == ed->v.maxs[0] && ed->v.mins[1] == ed->v.maxs[1] && ed->v.mins[2] == ed->v.maxs[2])
		{
			//point entity
			R_EmitWirePoint (ed->v.origin);
		}
		else
		{
			//box entity
			if (ed->v.solid == SOLID_BSP && (ed->v.angles[0]||ed->v.angles[1]||ed->v.angles[2]) && pr_checkextension.value)
				R_EmitWireBox (ed->v.absmin, ed->v.absmax);
			else
			{
				VectorAdd (ed->v.mins, ed->v.origin, mins);
				VectorAdd (ed->v.maxs, ed->v.origin, maxs);
				R_EmitWireBox (mins, maxs);
			}
		}
	}
	PR_SwitchQCVM(NULL);
	PR_SwitchQCVM(oldvm);

	glColor3f (1,1,1);
	glEnable (GL_TEXTURE_2D);
	glEnable (GL_CULL_FACE);
	glPolygonMode (GL_FRONT_AND_BACK, GL_FILL);
	GL_PolygonOffset (OFFSET_NONE);
	glEnable (GL_DEPTH_TEST);

	Sbar_Changed (); //so we don't get dots collecting on the statusbar
}

/*
================
R_ShowTris -- johnfitz
================
*/
void R_ShowTris (void)
{
	extern cvar_t r_particles;
	int i;

	if (r_showtris.value < 1 || r_showtris.value > 2 || (cl.maxclients > 1 && !COM_CheckParm ("-editor") && !Cvar_VariableValue ("editor_mode")))	//r100/r101 editor exception
		return;

	if (r_showtris.value == 1)
		glDisable (GL_DEPTH_TEST);
	glPolygonMode (GL_FRONT_AND_BACK, GL_LINE);
	GL_PolygonOffset (OFFSET_SHOWTRIS);
	glDisable (GL_TEXTURE_2D);
	glColor3f (1,1,1);
//	glEnable (GL_BLEND);
//	glBlendFunc (GL_ONE, GL_ONE);

	if (r_drawworld.value)
	{
		R_DrawWorld_ShowTris ();
	}

	if (r_drawentities.value)
	{
		for (i=0 ; i<cl_numvisedicts ; i++)
		{
			currententity = cl_visedicts[i];

			if (currententity == &cl.entities[cl.viewentity]) // chasecam
				currententity->angles[0] *= 0.3;

			switch (currententity->model->type)
			{
			case mod_brush:
				R_DrawBrushModel_ShowTris (currententity);
				break;
			case mod_alias:
				R_DrawAliasModel_ShowTris (currententity);
				break;
			case mod_sprite:
				R_DrawSpriteModel (currententity);
				break;
			default:
				break;
			}
		}

		// viewmodel
		currententity = &cl.viewent;
		if (r_drawviewmodel.value && !hud_mapshot.value	/* r84 */
			&& !chase_active.value
			&& cl.stats[STAT_HEALTH] > 0
			&& !(cl.items & IT_INVISIBILITY)
			&& currententity->model
			&& currententity->model->type == mod_alias)
		{
			glDepthRange (0, 0.3);
			R_DrawAliasModel_ShowTris (currententity);
			glDepthRange (0, 1);
		}
	}

	if (r_particles.value)
	{
		R_DrawParticles_ShowTris ();
	}

//	glBlendFunc (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
//	glDisable (GL_BLEND);
	glColor3f (1,1,1);
	glEnable (GL_TEXTURE_2D);
	glPolygonMode (GL_FRONT_AND_BACK, GL_FILL);
	GL_PolygonOffset (OFFSET_NONE);
	if (r_showtris.value == 1)
		glEnable (GL_DEPTH_TEST);

	Sbar_Changed (); //so we don't get dots collecting on the statusbar
}

/*
================
R_DrawShadows
================
*/
void R_DrawShadows (void)
{
	int i;

	if (!r_shadows.value || !r_drawentities.value || r_drawflat_cheatsafe || r_lightmap_cheatsafe)
		return;

	// Use stencil buffer to prevent self-intersecting shadows, from Baker (MarkV)
	if (gl_stencilbits)
	{
		glClear(GL_STENCIL_BUFFER_BIT);
		glStencilFunc(GL_EQUAL, 0, ~0);
		glStencilOp(GL_KEEP, GL_KEEP, GL_INCR);
		glEnable(GL_STENCIL_TEST);
	}

	for (i=0 ; i<cl_numvisedicts ; i++)
	{
		currententity = cl_visedicts[i];

		if (currententity->model->type != mod_alias)
			continue;

		if (currententity == &cl.viewent)
			return;

		GL_DrawAliasShadow (currententity);
	}

	if (gl_stencilbits)
	{
		glDisable(GL_STENCIL_TEST);
	}
}

/*
================
R_RenderScene
================
*/
void R_RenderScene (void)
{
	static entity_t r_worldentity;	//so we can make sure currententity is valid
	currententity = &r_worldentity;
	R_SetupScene (); //johnfitz -- this does everything that should be done once per call to RenderScene

	Fog_EnableGFog (); //johnfitz

	Perf_Begin (PERF_WLD);	//perf B1
	Sky_DrawSky (); //johnfitz

	R_DrawWorld ();
	Perf_End (PERF_WLD);	//perf B1
	currententity = NULL;

	S_ExtraUpdate (); // don't let sound get messed up if going slow

	Perf_Begin (PERF_ENT);	//perf B1
	if (r_refdef.drawworld)
		R_DrawShadows (); //johnfitz -- render entity shadows

	R_DrawEntitiesOnList (false); //johnfitz -- false means this is the pass for nonalpha entities
	Perf_End (PERF_ENT);	//perf B1

	Perf_Begin (PERF_WLD);	//perf B1
	R_DrawWorld_Water (); //johnfitz -- drawn here since they might have transparency

	Perf_End (PERF_WLD);	//perf B1
	Perf_Begin (PERF_ENT);	//perf B1
	R_DrawEntitiesOnList (true); //johnfitz -- true means this is the pass for alpha entities

	{
		double	perf_t0 = Perf_ModelT0 ();	// perf B11: dlights are part of ENT too

		R_RenderDlights (); //triangle fan dlights -- johnfitz -- moved after water
		Perf_ModelDraw ("dlights (fan)", perf_t0);
	}
	Perf_End (PERF_ENT);	//perf B1

	Perf_Begin (PERF_PRT);	//perf B1
	if (r_refdef.drawworld)
	{
		R_DrawParticles ();
#ifdef PSET_SCRIPT
		PScript_DrawParticles();
#endif
	}

	Perf_End (PERF_PRT);	//perf B1
	Fog_DisableGFog (); //johnfitz

	Perf_Begin (PERF_ENT);	//perf B1
	R_DrawViewModel (); //johnfitz -- moved here from R_RenderView
	Perf_End (PERF_ENT);	//perf B1

	R_ShowTris (); //johnfitz

	R_ShowBoundingBoxes (); //johnfitz
}

static GLuint r_scaleview_texture;
static int r_scaleview_texture_width, r_scaleview_texture_height;

/*
=============
R_ScaleView_DeleteTexture
=============
*/
void R_ScaleView_DeleteTexture (void)
{
	glDeleteTextures (1, &r_scaleview_texture);
	r_scaleview_texture = 0;
}

/*
================
R_ScaleView

The r_scale cvar allows rendering the 3D view at 1/2, 1/3, or 1/4 resolution.
This function scales the reduced resolution 3D view back up to fill 
r_refdef.vrect. This is for emulating a low-resolution pixellated look,
or possibly as a perforance boost on slow graphics cards.
================
*/
void R_ScaleView (void)
{
#ifndef VITA
	float smax, tmax;
	int scale;
	int srcx, srcy, srcw, srch;

	// copied from R_SetupGL()
	scale = CLAMP(1, (int)r_scale.value, 4);
	srcx = glx + r_refdef.vrect.x;
	srcy = gly + glheight - r_refdef.vrect.y - r_refdef.vrect.height;
	srcw = r_refdef.vrect.width / scale;
	srch = r_refdef.vrect.height / scale;

	if (scale == 1 || !r_refdef.drawworld)
		return;

	// make sure texture unit 0 is selected
	GL_DisableMultitexture ();

	// create (if needed) and bind the render-to-texture texture
	if (!r_scaleview_texture)
	{
		glGenTextures (1, &r_scaleview_texture);

		r_scaleview_texture_width = 0;
		r_scaleview_texture_height = 0;
	}
	glBindTexture (GL_TEXTURE_2D, r_scaleview_texture);

	// resize render-to-texture texture if needed
	if (r_scaleview_texture_width < srcw
		|| r_scaleview_texture_height < srch)
	{
		r_scaleview_texture_width = srcw;
		r_scaleview_texture_height = srch;

		if (!gl_texture_NPOT)
		{
			r_scaleview_texture_width = TexMgr_Pad(r_scaleview_texture_width);
			r_scaleview_texture_height = TexMgr_Pad(r_scaleview_texture_height);
		}

		glTexImage2D (GL_TEXTURE_2D, 0, GL_RGBA, r_scaleview_texture_width, r_scaleview_texture_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		glTexParameteri (GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	}

	// copy the framebuffer to the texture
	glBindTexture (GL_TEXTURE_2D, r_scaleview_texture);
	glCopyTexSubImage2D (GL_TEXTURE_2D, 0, 0, 0, srcx, srcy, srcw, srch);

	// draw the texture back to the framebuffer
	glDisable (GL_ALPHA_TEST);
	glDisable (GL_DEPTH_TEST);
	glDisable (GL_CULL_FACE);
	glDisable (GL_BLEND);

	glViewport (srcx, srcy, r_refdef.vrect.width, r_refdef.vrect.height);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity ();
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity ();

	// correction factor if we lack NPOT textures, normally these are 1.0f
	smax = srcw/(float)r_scaleview_texture_width;
	tmax = srch/(float)r_scaleview_texture_height;

	glBegin (GL_QUADS);
	glTexCoord2f (0, 0);
	glVertex2f (-1, -1);
	glTexCoord2f (smax, 0);
	glVertex2f (1, -1);
	glTexCoord2f (smax, tmax);
	glVertex2f (1, 1);
	glTexCoord2f (0, tmax);
	glVertex2f (-1, 1);
	glEnd ();

	// clear cached binding
	GL_ClearBindings ();
#endif
}

static qboolean R_SkyroomWasVisible(void)
{
	qmodel_t *model = cl.worldmodel;
	texture_t *t;
	size_t i;
	extern cvar_t r_fastsky;
	if (!skyroom_enabled || r_fastsky.value)
		return false;
	for (i=0 ; i<model->numtextures ; i++)
	{
		t = model->textures[i];
		if (t && t->texturechains[chain_world] && t->texturechains[chain_world]->flags & SURF_DRAWSKY)
			return true;
	}
	return false;
}

/*
================
R_RenderView
================
*/
void R_RenderView (void)
{
	static qboolean skyroom_visible;
	double	time1, time2;

	if (r_norefresh.value)
		return;

	if (!cl.worldmodel)
		Sys_Error ("R_RenderView: NULL worldmodel");

	time1 = 0; /* avoid compiler warning */
	if (r_speeds.value || r_perfhud.value >= 2)	// perf mode 2 reuses these counters
	{
		if (r_speeds.value)	// the ms line needs glFinish to be honest, but that
		{			// sync also stalls Vita's pipelined renderer
			glFinish ();	// (60->20fps); the perf HUD counts CPU-side
			time1 = Sys_DoubleTime ();	// tallies only, so it never pays for it
		}

		//johnfitz -- rendering statistics
		rs_brushpolys = rs_aliaspolys = rs_skypolys = rs_particles = rs_fogpolys = rs_megatexels =
		rs_dynamiclightmaps = rs_aliaspasses = rs_skypasses = rs_brushpasses = rs_dlights = 0;
	}
	else if (gl_finish.value)
		glFinish ();

	//Spike -- quickly draw the world from the skyroom camera's point of view.
	skyroom_drawn = false;
	if (skyroom_enabled && skyroom_visible)
	{
		vec3_t vieworg;
		vec3_t viewang;
		VectorCopy(r_refdef.vieworg, vieworg);
		VectorCopy(r_refdef.viewangles, viewang);
		VectorMA(skyroom_origin, skyroom_origin[3],vieworg, r_refdef.vieworg); //allow a little paralax

		if (skyroom_orientation[3])
		{
			vec3_t axis[3];
			float ang = skyroom_orientation[3] * cl.time;
			if (!skyroom_orientation[0]&&!skyroom_orientation[1]&&!skyroom_orientation[2])
			{
				skyroom_orientation[0] = 0;
				skyroom_orientation[1] = 0;
				skyroom_orientation[2] = 1;
			}
			VectorNormalize(skyroom_orientation);
			RotatePointAroundVector(axis[0], skyroom_orientation, vpn, ang);
			RotatePointAroundVector(axis[1], skyroom_orientation, vright, ang);
			RotatePointAroundVector(axis[2], skyroom_orientation, vup, ang);
			VectorAngles(axis[0], axis[2], r_refdef.viewangles);
		}

		skyroom_drawing = true;
		R_SetupView ();
		//note: sky boxes are generally considered an 'infinite' distance away such that you'd not see paralax.
		//that's my excuse for not handling r_stereo here, and I'm sticking to it.
		R_RenderScene ();

		VectorCopy(vieworg, r_refdef.vieworg);
		VectorCopy(viewang, r_refdef.viewangles);
		skyroom_drawn = true;	//disable glClear(GL_COLOR_BUFFER_BIT)
	}
	skyroom_drawing = false;
	//skyroom end

	R_SetupView (); //johnfitz -- this does everything that should be done once per frame

	//johnfitz -- stereo rendering -- full of hacky goodness
	if (r_stereo.value)
	{
		float eyesep = CLAMP(-8.0f, r_stereo.value, 8.0f);
		float fdepth = CLAMP(32.0f, r_stereodepth.value, 1024.0f);

		AngleVectors (r_refdef.viewangles, vpn, vright, vup);

		//render left eye (red)
		glColorMask(1, 0, 0, 1);
		VectorMA (r_refdef.vieworg, -0.5f * eyesep, vright, r_refdef.vieworg);
		frustum_skew = 0.5 * eyesep * NEARCLIP / fdepth;
		srand((int) (cl.time * 1000)); //sync random stuff between eyes

		R_RenderScene ();

		//render right eye (cyan)
		glClear (GL_DEPTH_BUFFER_BIT);
		glColorMask(0, 1, 1, 1);
		VectorMA (r_refdef.vieworg, 1.0f * eyesep, vright, r_refdef.vieworg);
		frustum_skew = -frustum_skew;
		srand((int) (cl.time * 1000)); //sync random stuff between eyes

		R_RenderScene ();

		//restore
		glColorMask(1, 1, 1, 1);
		VectorMA (r_refdef.vieworg, -0.5f * eyesep, vright, r_refdef.vieworg);
		frustum_skew = 0.0f;
	}
	else
	{
		R_RenderScene ();
	}
	//johnfitz

	//Spike: flag whether the skyroom was actually visible, so we don't needlessly draw it when its not (1 frame's lag, hopefully not too noticable)
	if (r_viewleaf->contents == CONTENTS_SOLID || r_drawflat_cheatsafe || r_lightmap_cheatsafe)
		skyroom_visible = false;	//don't do skyrooms when the view is in the void, for framerate reasons while debugging.
	else
		skyroom_visible = R_SkyroomWasVisible();
	skyroom_drawn = false;
	//skyroom end

	// perf B9 -- stretch the reduced-resolution render back over the view first
	if (rs_fbo_active)
		R_ScaleFBO_BlitView ();

	R_ScaleView ();

	//johnfitz -- modified r_speeds output
	time2 = Sys_DoubleTime ();
	if (r_pos.value)
		Con_Printf ("x %i y %i z %i (pitch %i yaw %i roll %i)\n",
			(int)cl.entities[cl.viewentity].origin[0],
			(int)cl.entities[cl.viewentity].origin[1],
			(int)cl.entities[cl.viewentity].origin[2],
			(int)cl.viewangles[PITCH],
			(int)cl.viewangles[YAW],
			(int)cl.viewangles[ROLL]);
	else if (r_speeds.value == 2)
		Con_Printf ("%3i ms  %4i/%4i wpoly %4i/%4i epoly %3i lmap %4i/%4i sky %1.1f mtex\n",
					(int)((time2-time1)*1000),
					rs_brushpolys,
					rs_brushpasses,
					rs_aliaspolys,
					rs_aliaspasses,
					rs_dynamiclightmaps,
					rs_skypolys,
					rs_skypasses,
					TexMgr_FrameUsage ());
	else if (r_speeds.value)
		Con_Printf ("%3i ms  %4i wpoly %4i epoly %3i lmap\n",
					(int)((time2-time1)*1000),
					rs_brushpolys,
					rs_aliaspolys,
					rs_dynamiclightmaps);
	//johnfitz
}

