/*
Copyright (C) 1996-1997 Id Software, Inc.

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
// gl_hud.c -- status bar code

#include "quakedef.h"

/* ======================================================================
 * visor warp -- Halo visor barrel distortion, HUD ONLY (issue #40, the
 * vertex-time half). CPU-side, applied per vertex at emit time inside the
 * HUD warp windows only: menus, console, the TAB leaderboard
 * (HUD_DrawShield) and the perf overlay stay outside the dome and draw
 * straight. World and viewmodels are untouched -- that is the FBO pass.
 * Shape: the #40 radial expansion, normalized PER AXIS by its own
 * half-extent so horizontal and vertical curvature read equally strong
 * (visual pass: normalizing both axes by h alone curves the wide axis far
 * harder -- reads as a one-axis barrel). The expansion is divided by a
 * constant counter-zoom, tunable with visor_zoom, because the raw warp
 * pushes the corners off frame, and the rim-pinned membrane variant
 * distorted frame-adjacent widgets (radar stretched, capsule lensed).
 * With
 *   hx = glwidth/2, hy = glheight/2,
 *   dx = (x-cx)/hx, dy = (y-cy)/hy,   q = dx*dx + dy*dy  (corner q = 2)
 *   s = (1 + k*q) / (1 + 2*k*v)       k = visor_warp (0..0.25, ship 0.18)
 *                                     v = visor_zoom (0..1, ship 0.65)
 *   out = (cx + dx*hx*s, cy + dy*hy*s).
 * v=1 maps the four screen corners exactly onto the frame (nothing
 * clips); v=0 is the raw expansion (corners may clip). Cost of the
 * zoom: center content scales by 1/(1+2kv) -- at k=0.12, v=1 that is
 * 0.81x -- so the reticle ring and HUD text shrink slightly as k rises.
 * cx/cy/hx/hy/denom are refreshed once per HUD frame (resize guard;
 * visor_zoom is read here, not per vertex). k==0 and non-HUD emission
 * take the identity path, byte-for-byte the old output.
 * ====================================================================== */
cvar_t visor_warp = {"visor_warp", "0.18", CVAR_ARCHIVE};
cvar_t visor_zoom = {"visor_zoom", "0.65", CVAR_ARCHIVE};    /* counter-zoom 0..1 */
cvar_t lb_melee = {"lb_melee", "1", CVAR_ARCHIVE};	/* r112: LB near a damageable target = melee instead of nade. QC reads cvar("lb_melee") in weapons.qc case 28; hint line drawn under the nade count while on. */

static float    hud_warp_k;
static float    hud_warp_cx, hud_warp_cy, hud_warp_hx, hud_warp_hy, hud_warp_denom;
static qboolean hud_warp_busy;    /* only warp-window call trees warp */

void HUD_SetWarpStrength (float k)
{
    float v;

    if (k < 0.0f) k = 0.0f;
    if (k > 0.25f) k = 0.25f;
    hud_warp_k = k;
    v = visor_zoom.value;
    if (v < 0.0f) v = 0.0f;
    if (v > 1.0f) v = 1.0f;
    hud_warp_denom = 1.0f + 2.0f * k * v;    /* corner counter-zoom, tunable */
    hud_warp_cx = (float)glwidth * 0.5f;
    hud_warp_cy = (float)glheight * 0.5f;
    hud_warp_hx = (float)glwidth * 0.5f;
    hud_warp_hy = (float)glheight * 0.5f;
    if (hud_warp_hx < 1.0f)
        hud_warp_hx = 1.0f;    /* degenerate viewport: stay identity-safe */
    if (hud_warp_hy < 1.0f)
        hud_warp_hy = 1.0f;
}

qboolean HUD_WarpActive (void)
{
    return hud_warp_busy && hud_warp_k > 0.0f;
}

void HUD_WarpPoint (float x, float y, float *ox, float *oy)
{
    float dx, dy, s;

    if (!HUD_WarpActive ())
    {
        *ox = x;
        *oy = y;
        return;
    }
    dx = (x - hud_warp_cx) / hud_warp_hx;
    dy = (y - hud_warp_cy) / hud_warp_hy;
    s = (1.0f + hud_warp_k * (dx*dx + dy*dy)) / hud_warp_denom;
    *ox = hud_warp_cx + dx * hud_warp_hx * s;
    *oy = hud_warp_cy + dy * hud_warp_hy * s;
}

/* Open/close a warp window. HUD_Draw wraps its call tree; the mini
 * scorebar (called from Sbar_Draw just outside HUD_Draw) rides the dome
 * too (user), so it opens its own window. Returns the previous state so
 * nesting keeps working; strength is re-read live on enter. */
static qboolean HUD_WarpEnter (void)
{
    qboolean was = hud_warp_busy;
    HUD_SetWarpStrength (visor_warp.value);
    hud_warp_busy = true;
    return was;
}

static void HUD_WarpLeave (qboolean was)
{
    hud_warp_busy = was;
    if (!was)
        HUD_SetWarpStrength (0.0f);
}

/* shorthand for the parametric lists (fans, loops, tris) */
static void HUD_WarpVert (float x, float y)
{
    float ox, oy;
    HUD_WarpPoint (x, y, &ox, &oy);
    glVertex2f (ox, oy);
}

/* Emits one rect inside the CALLER's glBegin(GL_QUADS). uv[4] =
 * {u0,v0,u1,v1}, corners mapped bilinearly. While warping the rect becomes
 * a tess x tess cell grid -- one warped quad keeps its straight edges,
 * which read as broken panel seams (plan). The identity path emits the
 * same four TL,TR,BR,BL verts the legacy code did. */
void HUD_WarpQuad (float x, float y, float w, float h, const float uv[4], int tess)
{
    float ox, oy;
    int i, j;

    if (!HUD_WarpActive ())
    {
        glTexCoord2f (uv[0], uv[1]); glVertex2f (x,   y);
        glTexCoord2f (uv[2], uv[1]); glVertex2f (x+w, y);
        glTexCoord2f (uv[2], uv[3]); glVertex2f (x+w, y+h);
        glTexCoord2f (uv[0], uv[3]); glVertex2f (x,   y+h);
        return;
    }
    if (tess < 2) tess = 2;
    for (j = 0; j < tess; j++)
        for (i = 0; i < tess; i++)
        {
            float f0 = (float)i / (float)tess, f1 = (float)(i+1) / (float)tess;
            float g0 = (float)j / (float)tess, g1 = (float)(j+1) / (float)tess;
            float u0 = uv[0] + (uv[2]-uv[0])*f0, u1 = uv[0] + (uv[2]-uv[0])*f1;
            float v0 = uv[1] + (uv[3]-uv[1])*g0, v1 = uv[1] + (uv[3]-uv[1])*g1;
            glTexCoord2f (u0, v0); HUD_WarpPoint (x+w*f0, y+h*g0, &ox, &oy); glVertex2f (ox, oy);
            glTexCoord2f (u1, v0); HUD_WarpPoint (x+w*f1, y+h*g0, &ox, &oy); glVertex2f (ox, oy);
            glTexCoord2f (u1, v1); HUD_WarpPoint (x+w*f1, y+h*g1, &ox, &oy); glVertex2f (ox, oy);
            glTexCoord2f (u0, v1); HUD_WarpPoint (x+w*f0, y+h*g1, &ox, &oy); glVertex2f (ox, oy);
        }
}

/* glpic_t is private to gl_draw.c; mirror it (layout must stay in sync). */
typedef struct { gltexture_t *gltexture; float sl, tl, sh, th; } hud_glpic_t;

/* Warp-aware Draw_StretchPic: same bind+quad, no state changes.
 * (Scrap_Upload is skipped on purpose: HUD pics never stage through scrap.) */
void HUD_WarpPic (float x, float y, float w, float h, qpic_t *pic)
{
    hud_glpic_t *gl = (hud_glpic_t *)pic->data;
    float uv[4] = { gl->sl, gl->tl, gl->sh, gl->th };

    GL_Bind (gl->gltexture);
    glBegin (GL_QUADS);
    HUD_WarpQuad (x, y, w, h, uv, 4);
    glEnd ();
}

/* Warp-aware Draw_FillRGBA (state recipe mirrored from gl_draw.c). */
static void HUD_WarpFill (float x, float y, float w, float h, float r, float g, float b, float a)
{
    float uv[4] = {0, 0, 1, 1};

    glDisable (GL_TEXTURE_2D);
    glEnable (GL_BLEND);
    glDisable (GL_ALPHA_TEST);
    glColor4f (r, g, b, a);
    glBegin (GL_QUADS);
    HUD_WarpQuad (x, y, w, h, uv, 4);
    glEnd ();
    glColor3f (1,1,1);
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);
}

/* r71: right-pointing filled triangle (mini-overlay caret). Fixed-function,
 * Vita-safe; premul canvas so bake the opacity into rgb at the callsite. */
static void HUD_FillTriRight (float x, float y, float w, float h, float cr, float cg, float cb, float a)
{
    glDisable (GL_TEXTURE_2D);
    glDisable (GL_ALPHA_TEST);
    glEnable (GL_BLEND);
    glBegin (GL_TRIANGLES);
    glColor4f (cr, cg, cb, a);
    HUD_WarpVert (x, y);
    HUD_WarpVert (x, y+h);
    HUD_WarpVert (x+w, y+h*0.5f);
    glEnd ();
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);
    glColor3f (1,1,1);
}

extern cvar_t	waypoint_mode;

qpic_t      *b_up;
qpic_t      *b_down;
qpic_t      *b_left;
qpic_t      *b_right;
qpic_t      *b_lthumb;
qpic_t      *b_rthumb;
qpic_t      *b_lshoulder;
qpic_t      *b_rshoulder;
qpic_t      *b_abutton;
qpic_t      *b_bbutton;
qpic_t      *b_ybutton;
qpic_t      *b_xbutton;
qpic_t      *b_lt;
qpic_t      *b_rt;
// health
qpic_t  *health_red;
qpic_t  *health_blue;
qpic_t  *healthbar_red;
qpic_t  *healthbar_inside;
qpic_t  *healthbar_br;
/*
 * Solitude vars
 */
//
// custom cvars for solitude
cvar_t cl_killmedals = {"cl_killmedals", "0"};
cvar_t cl_plasmanade = {"cl_plasmanade", "2"};
cvar_t cl_melee_range = {"cl_melee_range", "0"};	// r112b: QC stuffcmd — 1 while a lb_melee target is in W_Melee range
cvar_t cl_nadenum = {"cl_nadenum", "0"};	// r111: was "4" — stale default showed on spawn before QC sync
cvar_t cl_nadenum2 = {"cl_nadenum2", "0"};	// r110: alt-type pool count (QC NadeCounter)
cvar_t cl_br = {"cl_br", "0"};	// r212: 1 = player owns the Battle Rifle (QC has_br; not an items bit)
cvar_t cl_round = {"cl_round", "0"};
cvar_t cl_life = {"cl_life", "1"};
cvar_t cl_slowmo = {"cl_slowmo", "5"};
cvar_t cl_respawn = {"cl_respawn", "0"};
cvar_t cl_activate = {"cl_activate", "0"};	//For slowmo
cvar_t cl_scope = {"cl_scope", "0"};
cvar_t cl_ww = {"cl_ww", "0"};		//World weapon print message
cvar_t cl_ch_red = {"cl_ch_red", "0"};
cvar_t cl_ch_blue = {"cl_ch_blue", "1"};
cvar_t hud_nameplates = {"hud_nameplates", "1"};	//r63 issue #39: nameplates-over-reticle
cvar_t cl_debugweapon = {"cl_debugweapon", "0"};	//r65b: print STAT_ACTIVEWEAPON on change (crosshair-shape debugging)
cvar_t hud_mapshot = {"hud_mapshot", "0"};	//r83: one-switch hide of all HUD for map thumbnail shots
cvar_t editor_mode = {"editor_mode", "0"};	//r101: runtime twin of the -editor process parm (cheats + map debug draws), never archived

/* r66 Tracker-0: Halo-style ping motion radar (bottom-left). No movement
 * gating, no equipment - blips refresh on a ping every radar_ping seconds and
 * stay visible (frozen position) for radar_hold seconds. */
cvar_t hud_radar   = {"hud_radar", "1"};     // master toggle
cvar_t radar_range = {"radar_range", "2000"};  // r66b: ~50 m, 1000 was too short
cvar_t radar_ping  = {"radar_ping", "1.5"};   // r66h: was 2.5 (too delayed); live (0) was too accurate for foes
cvar_t radar_hold  = {"radar_hold", "1.0"};   // r66h: was 1.2 - blips now blink off briefly between pings
cvar_t hud_crosshair = {"hud_crosshair", "1"};	//r63 issue #39: dynamic Halo tick crosshair
cvar_t cl_overlay = {"cl_overlay", "0"};
cvar_t hide_hud = {"hide_hud", "0", CVAR_ARCHIVE};	// graphics tab: hides the HUD overlay
cvar_t hud_fps = {"hud_fps", "0", CVAR_ARCHIVE};	// graphics tab: minimal fps chip, no chart panel
cvar_t hud_modecard = {"hud_modecard", "1", CVAR_ARCHIVE};	//r185: match-start gamemode/objective card
//
////Weapon Icons
//qpic_t		*AR;
//qpic_t		*SMG;
//qpic_t		*Sniper;
//qpic_t		*RL;
//qpic_t		*Needler;
//qpic_t		*ppist;
//qpic_t		*Pistol;
//qpic_t		*Shottie;
////World weapons
//qpic_t		*ARW;
//qpic_t		*SMGW;
//qpic_t		*SniperW;
//qpic_t		*RLW;
//qpic_t		*NeedlerW;
//qpic_t		*ppistW;
//qpic_t		*PistolW;
//qpic_t		*ShottieW;
//
////Kill medals
qpic_t		*doublek;
qpic_t		*triple;
qpic_t		*killtrocity;
qpic_t		*killtacular;
//
////Grenade types
//qpic_t		*plasma;
//qpic_t		*frag;
//
//
////Health
//qpic_t		*life90;
//qpic_t		*lifered;
//qpic_t		*health_bar;
//qpic_t		*health_bar_red;
//
////Ammo counter
//qpic_t		*pistolb;
//qpic_t		*shotgunb;
//qpic_t		*arb;
//qpic_t		*needleb;
//qpic_t		*rocketb;
//qpic_t		*smgb;
//qpic_t		*sniperb;
//
////Slowmo graphic
//qpic_t		*clock[9];
//
////Grenade Numbers
//qpic_t		*numbers[5];
//
////Crosshairs
//
////red
//qpic_t		*arred;
//qpic_t		*smgred;
//qpic_t		*sniperred;
//qpic_t		*rlred;
//qpic_t		*pistolred;
//qpic_t		*ppistred;
//qpic_t		*needlerred;
//qpic_t		*plriflered;
//qpic_t		*shotgunred;
//qpic_t		*swordred;
//
////blue
//qpic_t		*arblue;
//qpic_t		*smgblue;
//qpic_t		*sniperblue;
//qpic_t		*rlblue;
//qpic_t		*pistolblue;
//qpic_t		*ppistblue;
//qpic_t		*needlerblue;
//qpic_t		*plrifleblue;
//qpic_t		*shotgunblue;
//qpic_t		*swordblue;
//
//qpic_t		*plasmabar;
//
//typedef struct
//{
//    int points;
//    int negative;
//    float x;
//    float y;
//    float move_x;
//    float move_y;
//    double alive_time;
//} point_change_t;
//
//int  x_value, y_value;
//
//point_change_t point_change[10];

void HUD_Init (void) {
    //Client variables
    Cvar_RegisterVariable (&cl_killmedals);	//Kill medals
    Cvar_RegisterVariable (&cl_plasmanade); //Grenade types
    Cvar_RegisterVariable (&cl_melee_range); //r112b: LB-melee in-range prompt
    Cvar_RegisterVariable (&cl_nadenum);	//A counter for your grenades.
    Cvar_RegisterVariable (&cl_nadenum2);	//r110: the other type's counter
    Cvar_RegisterVariable (&cl_br);		//r212: player owns the Battle Rifle
    Cvar_RegisterVariable (&cl_ww);	//World weapons
    Cvar_RegisterVariable (&cl_round);
    Cvar_RegisterVariable (&cl_life);
    Cvar_RegisterVariable (&cl_slowmo);
    Cvar_RegisterVariable (&cl_activate);
    Cvar_RegisterVariable (&cl_scope);
    Cvar_RegisterVariable (&cl_respawn);
    Cvar_RegisterVariable (&cl_ch_red);
    Cvar_RegisterVariable (&cl_ch_blue);
    Cvar_RegisterVariable (&hud_nameplates);	//r63
    Cvar_RegisterVariable (&hud_crosshair);	//r63
    Cvar_RegisterVariable (&cl_debugweapon);	//r65b
    Cvar_RegisterVariable (&hud_mapshot);	//r83
    Cvar_RegisterVariable (&editor_mode);	//r101
    //r101b: the -editor process parm and the editor_mode cvar are the same
    //switch to every gate (parm || cvar), but the Options Editor row only
    //reads the cvar -- a -editor boot (TrenchBroom profile) showed "off"
    //while debug draws said otherwise. Mirror the parm into the cvar at
    //registration so the menu tells the truth. Session-only like the cvar
    //itself (never archived), and Vita never passes -editor: no device
    //behavior change beyond the display.
    if (COM_CheckParm ("-editor"))
        Cvar_SetValue ("editor_mode", 1);	//name-based (QSS)
    Cvar_RegisterVariable (&hud_radar);	//r66
    Cvar_RegisterVariable (&radar_range);	//r66
    Cvar_RegisterVariable (&radar_ping);	//r66
    Cvar_RegisterVariable (&radar_hold);	//r66
    Cvar_RegisterVariable (&cl_overlay);
    Cvar_RegisterVariable (&hide_hud);
    Cvar_RegisterVariable (&hud_fps);
    Cvar_RegisterVariable (&hud_modecard);	//r185
    Cvar_RegisterVariable (&visor_warp);	//visor: HUD barrel warp (issue #40)
    Cvar_RegisterVariable (&visor_zoom);	//visor: corner counter-zoom
    Cvar_RegisterVariable (&lb_melee);		//r112: LB melee swap + hint

    // buttons
    if (sceKernelGetModel() == 0x20000) { // PSTV
		b_lt = Draw_CachePic ("gfx/butticons/backl1_pstv.tga");
		b_rt = Draw_CachePic ("gfx/butticons/backr1_pstv.tga");
	} else {
		b_lt = Draw_CachePic ("gfx/butticons/backl1.tga");
		b_rt = Draw_CachePic ("gfx/butticons/backr1.tga");
	}
	b_lthumb = Draw_CachePic ("gfx/butticons/backl1.tga"); // Not existent
	b_rthumb = Draw_CachePic ("gfx/butticons/backl1.tga"); // Not existent
	b_lshoulder = Draw_CachePic ("gfx/butticons/backl1.tga"); // Not existent
	b_rshoulder = Draw_CachePic ("gfx/butticons/backl1.tga"); // Not existent
	b_left = Draw_CachePic ("gfx/butticons/dpadleft.tga");
	b_right = Draw_CachePic ("gfx/butticons/dpadright.tga");
	b_up = Draw_CachePic ("gfx/butticons/dpadup.tga");
	b_down = Draw_CachePic ("gfx/butticons/dpaddown.tga");
	b_abutton = Draw_CachePic ("gfx/butticons/fbtncross.tga");
	b_bbutton = Draw_CachePic ("gfx/butticons/fbtncircle.tga");
	b_ybutton = Draw_CachePic ("gfx/butticons/fbtnsquare.tga");
	b_xbutton = Draw_CachePic ("gfx/butticons/fbtntriangle.tga");

    // health
    health_blue = Draw_CachePic ("gfx/hud/health/health_blue.lmp");
    health_red = Draw_CachePic ("gfx/hud/health/health_red.lmp");
    healthbar_inside = Draw_CachePic ("gfx/hud/health/healthbar_inside.tga");
    healthbar_br = Draw_CachePic ("gfx/hud/health/healthbar_br.tga");
    healthbar_red = Draw_CachePic ("gfx/hud/health/healthbar_red.tga");

    //Kill medals
    doublek = Draw_CachePic ("gfx/medals/double.lmp");
    triple = Draw_CachePic ("gfx/medals/triple.lmp");
    killtacular = Draw_CachePic ("gfx/medals/killtacular.lmp");
    killtrocity = Draw_CachePic ("gfx/medals/killtrocity.lmp");

    GLFont_Init ();	/* P2a: TTF HUD text (gl_font.c); conchars fallback if absent */
}

float * rgb(float r, float g, float b) {
    static float rgb[4];
    rgb[0] = r/255.0;
    rgb[1] = g/255.0;
    rgb[2] = b/255.0;
    return rgb;
}

/*
=============
HUD_itoa
=============
*/
int HUD_itoa (int num, char *buf)
{
    char	*str;
    int		pow10;
    int		dig;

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

char *getWeaponName(int w) {
    switch (w) {
        case IT_NAILGUN:
            return "Assault Rifle";
        case IT_LIGHTNING:
            return "Plasma Pistol";
        case IT_SUPER_SHOTGUN:
            return "Shotgun";
        case IT_SUPER_LIGHTNING:
            return "Needler";
        case IT_ROCKET_LAUNCHER:
            return "Rocket Launcher";
        case IT_SHOTGUN:
            return "Magnum";
        case IT_SUPER_NAILGUN:
            return "SMG";
        case IT_GRENADE_LAUNCHER:
            return "Sniper Rifle";
        case IT_AXE:
            return "Energy Sword";
        case IT_SKULL:
            return "Oddball";
        case IT_EXTRA_WEAPON2:
            return "Plasma Rifle";
        case IT_BR:
            return "Battle Rifle";
        default:
            return "Unknown";
    }
}

char *getPickupWeaponString (int value) {
    switch (value) {
        case 1:
            return "Assault Rifle";
        case 2:
            return "Plasma Pistol";
        case 3:
            return "Shotgun";
        case 4:
            return "Needler";
        case 5:
            return "Rocket Launcher";
        case 6:
            return "Magnum";
        case 7:
            return "SMG";
        case 8:
            return "Sniper Rifle";
        case 9:
            return "Battle Rifle";
        case 10:
            return "Energy Sword";
        case 11:
            return "Plasma Rifle";
        default:
            return "";
    }
}

/* ==================== r63: dynamic crosshair + nameplates (issue #39) ====================
 * CL_TraceLine (r_part_fte.c) only traces against BRUSH models - players are
 * alias models - so the reticle "pick" is an angular hit-test against the
 * player entities, and CL_TraceLine does occlusion + world/sky classification.
 * Other players' health is not networked to the client, so plates are
 * name + team tint only (health bar needs a server-side stat - future work).
 * Team test mirrors MiniDeathmatchOverlay's colors-nibble equality heuristic.
 */
extern float CL_TraceLine (vec3_t start, vec3_t end, vec3_t impact, vec3_t normal, int *entnum);

#define HUD_MAXPLATES 8
static struct {
    float sx, sy, factor;   /* screen px + px-per-world-unit at its depth */
    float dist;             /* depth along view forward */
    qboolean teammate;
    qboolean occluded;
    qboolean nearret;       /* r64: crosshair within the target's pixel extent */
    const char *name;
} hud_plate[HUD_MAXPLATES];
static int hud_plate_n;
static int hud_plate_reticle = -1;   /* plate index under the reticle, -1 none */
static qboolean hud_worldhit;        /* crosshair ray hits a brush model */

static void HUD_ScanTargets (void)
{
    vec3_t fwd, right, up, rel, to, impact, normal;
    float fwdamt, latx, laty, tanx, tany, fx, fy, cx, cy, pfrac;
    int me_colors;
    int i, hument;
    entity_t *ent;
    scoreboard_t *sc;

    hud_plate_n = 0;
    hud_plate_reticle = -1;
    hud_worldhit = false;
    if (!deathmatch.value || cl.intermission)
        return;

    AngleVectors (r_refdef.viewangles, fwd, right, up);

    /* where the crosshair ray lands in the world (brushes/inline models only) */
    VectorMA (r_refdef.vieworg, 8192.0f, fwd, to);
    pfrac = CL_TraceLine (r_refdef.vieworg, to, impact, normal, &hument);
    hud_worldhit = (pfrac < 1.0f);

    cx = glwidth * 0.5f;
    cy = glheight * 0.5f;
    tanx = tanf (r_refdef.fov_x * 0.008726646f);   /* 0.5 * pi/180 */
    tany = tanf (r_refdef.fov_y * 0.008726646f);
    /* r65b: teammate test mirrors MiniDeathmatchOverlay - identical FULL
     * colors byte (both nibbles) while teamplay is on. In FFA everyone is
     * a foe; the old bottom-nibble equality turned random bots green just
     * because they shared a palette band. (self.team on the server IS
     * bottom-nibble+1, so in team games byte equality == same team.) */
    me_colors = cl.scores[cl.viewentity - 1].colors;

    for (i = 1; i <= cl.maxclients && i < cl.num_entities && hud_plate_n < HUD_MAXPLATES; i++)
    {
        ent = &cl.entities[i];
        sc = &cl.scores[i - 1];
        if (!ent->model || !*sc->name)
            continue;
        /* r64: dead players swap to the QC corpse model (progs/plyr.mdl =
         * modelindex_dead, Gametypes.qc) - drop the plate the instant they
         * die instead of riding out the respawn timer (user). */
        if (!q_strcasecmp (ent->model->name, "progs/plyr.mdl"))
            continue;

        rel[0] = ent->origin[0] - r_refdef.vieworg[0];
        rel[1] = ent->origin[1] - r_refdef.vieworg[1];
        rel[2] = ent->origin[2] - r_refdef.vieworg[2] + 20.0f;  /* chest/head-ish */
        fwdamt = DotProduct (rel, fwd);
        if (fwdamt < 32.0f || fwdamt > 3200.0f)
            continue;
        latx = DotProduct (rel, right);
        laty = DotProduct (rel, up);

        /* occlusion: trace to the player's chest; a brush model in between hides them */
        to[0] = ent->origin[0]; to[1] = ent->origin[1];
        to[2] = ent->origin[2] + 20.0f;   /* chest target == the rel we just measured */
        if (CL_TraceLine (r_refdef.vieworg, to, impact, normal, &hument) < 0.98f)
            continue;   /* behind geometry */

        fx = cx + latx * ((glwidth * 0.5f) / (fwdamt * tanx));
        fy = cy - laty * ((glheight * 0.5f) / (fwdamt * tany));

        /* r64: per-plate proximity test - crosshair within the player's pixel
         * extent + tick ring (same radius the reticle pick uses). Nameplates
         * only render for players inside this gate. */
        {
            float pdx = fx - cx;
            float pdy = fy - cy;
            float pr  = 24.0f * ((glwidth * 0.5f) / (fwdamt * tanx)) + (float)(14 * HUD_SCALE());
            hud_plate[hud_plate_n].nearret = (pdx * pdx + pdy * pdy < pr * pr);
        }

        hud_plate[hud_plate_n].sx = fx;
        hud_plate[hud_plate_n].sy = fy;
        hud_plate[hud_plate_n].factor = (glwidth * 0.5f) / (fwdamt * tanx);
        hud_plate[hud_plate_n].dist = fwdamt;
        hud_plate[hud_plate_n].teammate = (CL_ServerTeamplay () != 0 && (int)sc->colors == me_colors);
        hud_plate[hud_plate_n].occluded = false;
        hud_plate[hud_plate_n].name = sc->name;
        hud_plate_n++;
    }

    /* reticle pick: smallest |screen offset| within the player's pixel extent + tick ring */
    {
        float best = 1e9f;
        int k;
        for (k = 0; k < hud_plate_n; k++)
        {
            float dx = hud_plate[k].sx - cx;
            float dy = hud_plate[k].sy - cy;   /* r64 fix: was fy (last target's y), not center */
            float r  = 24.0f * hud_plate[k].factor + (float)(14 * HUD_SCALE());
            float d2 = dx * dx + dy * dy;
            /* r101: prefer the traced target. If cl_ch_red fired, the player
             * we aim at has already been traced server-side; pick that plate
             * (nearest screen-center one of them if several match) so an
             * enemy behind a teammate still reads red. Teammate-closer
             * override below only applies to the plain aim path (red 0). */
            qboolean traced = (cl_ch_red.value != 0);
            if (d2 < r * r && (!hud_plate[k].teammate || !traced)
                && hud_plate[k].dist < best)
            {
                best = hud_plate[k].dist;
                hud_plate_reticle = k;
            }
        }
    }
}

/* r65: stroked circle for weapon-specific crosshair shapes. Same GL state
 * sequence as Draw_TrapezoidGrad; premul 2D canvas ignores alpha, so colors
 * arrive pre-baked (cr/cg/cb carry the brightness). */
static void HUD_DrawCircle (float x, float y, float r, float cr, float cg, float cb)
{
    int i, n = 28;
    const float tau = 6.28318530718f;

    glDisable (GL_TEXTURE_2D);
    glEnable (GL_BLEND);
    glDisable (GL_ALPHA_TEST);
    glColor3f (cr, cg, cb);
    glBegin (GL_LINE_LOOP);
    for (i = 0; i < n; i++)
    {
        float a = (float)i * (tau / (float)n);
        HUD_WarpVert (x + r * cosf (a), y + r * sinf (a));
    }
    glEnd ();
    glColor3f (1,1,1);
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);
}

void drawCrosshair(void) {
    float s = HUD_SCALE();
    int gap = (int)(8.0f * s) + 2;
    int len = (int)(5.0f * s) + 2;
    int th  = q_max (2, (int)(2.0f * s));
    int cx  = glwidth / 2;
    int cy  = glheight / 2;
    float cr = 0.35f, cg = 0.65f, cb = 1.00f;   /* r66e: default blue (was white) */

    /* r65d: weapon debug - the Con_Printf-only version was invisible in play
     * (console not open), so draw the raw held-weapon stat on screen now. */
    if (cl_debugweapon.value)
    {
        static char dbg_str[64] = "AW stat: --";
        static int dbg_last = -999;
        int dbg_aw = (int)cl.stats[STAT_ACTIVEWEAPON];
        if (dbg_aw != dbg_last)
        {
            dbg_last = dbg_aw;
            sprintf (dbg_str, "AW=%i (%s)", dbg_aw, getWeaponName (dbg_aw));
            Con_Printf ("drawCrosshair: STAT_ACTIVEWEAPON = %i (%s)\n",
                        dbg_aw, getWeaponName (dbg_aw));
        }
        Draw_TTFString (cx - 60, cy + 46, dbg_str, 1, 1, 0, 1, 12.0f * s);
    }

    if (!hud_crosshair.value)
        return;
    HUD_ScanTargets ();   /* fills hud_plate[] for both crosshair + nameplates */

    /* r66e: reticle is ALWAYS blue unless looking at an enemy - teammate
     * green was wrong (user); ally/world/sky all read blue now. */
    if (hud_plate_reticle >= 0 && !hud_plate[hud_plate_reticle].teammate)
        { cr = 0.90f; cg = 0.25f; cb = 0.25f; }       /* foe red */
    if (cl_ch_red.value)                              /* server push (#399 style) */
        { cr = 0.90f; cg = 0.25f; cb = 0.25f; }

    /* r65b: weapon-specific shapes (user), keyed off the HELD weapon item
     * flags in STAT_ACTIVEWEAPON (same source as drawWeapon's getWeaponName
     * - cl_ww is only the world/pickup weapon and was the earlier bug).
     *   SMG / Sniper            - small ring, tighter than tick spread
     *   Rocket Launcher         - ring at tick spread + small '+' center */
    switch ((int)cl.stats[STAT_ACTIVEWEAPON])
    {
    case IT_SHOTGUN:         /* Pistol - r65e: tiny ring (user: ticks read as
                              * 'no crosshair' and wrong vs sniper/SMG) */
        HUD_DrawCircle (cx, cy, q_max (2.5f, (float)(gap + len) * 0.18f), cr, cg, cb);
        return;
    case IT_ROCKET_LAUNCHER:
        {
            int plen = q_max (3, (int)(3.0f * s));
            HUD_DrawCircle (cx, cy, (float)(gap + len), cr, cg, cb);
            Draw_FillRGBA (cx - plen, cy - 1, plen * 2, 2, cr, cg, cb, 1.0f);
            Draw_FillRGBA (cx - 1, cy - plen, 2, plen * 2, cr, cg, cb, 1.0f);
            return;
        }
    case IT_SUPER_SHOTGUN:  /* Shotgun (buckshot) - plain circle wider
                                   * than the RL ring, no center cross (user) */
        HUD_DrawCircle (cx, cy, (float)(gap + len) * 1.25f, cr, cg, cb);
        return;
    case IT_SUPER_NAILGUN:    /* SMG */
        HUD_DrawCircle (cx, cy, q_max (4.0f, (float)(gap + len) * 0.45f), cr, cg, cb);
        return;
    case IT_GRENADE_LAUNCHER: /* Sniper - r65f: smaller than pistol (user) */
        HUD_DrawCircle (cx, cy, q_max (2.0f, (float)(gap + len) * 0.12f), cr, cg, cb);
        return;
    case IT_BR:               /* Battle Rifle - r212: precision ring, a touch
                               * wider than the sniper's dot */
        HUD_DrawCircle (cx, cy, q_max (3.0f, (float)(gap + len) * 0.25f), cr, cg, cb);
        return;
    default:
        break;
    }

    /* premul 2D canvas ignores alpha - bake brightness into rgb */
    Draw_FillRGBA (cx - gap - len, cy - th / 2, len, th, cr, cg, cb, 1.0f);   /* left  */
    Draw_FillRGBA (cx + gap,       cy - th / 2, len, th, cr, cg, cb, 1.0f);   /* right */
    Draw_FillRGBA (cx - th / 2, cy - gap - len, th, len, cr, cg, cb, 1.0f);   /* up    */
    Draw_FillRGBA (cx - th / 2, cy + gap,       th, len, cr, cg, cb, 1.0f);   /* down  */
}

static void drawNameplates (void)
{
    float s = HUD_SCALE();
    float size = 13.0f * s;   /* r64: 11 -> 13, user wanted them a bit bigger */
    int i;

    if (!hud_nameplates.value)
        return;
    for (i = 0; i < hud_plate_n; i++)
    {
        float al, w, x, y;
        float nr, ng, nb;
        if (!hud_plate[i].nearret)
            continue;   /* r64: names only when the crosshair is near them (user) */
        al = 1.0f - hud_plate[i].dist / 3400.0f;
        if (al < 0.15f)
            continue;
        /* r64: enemy names red, teammate names light blue (was green - user);
         * no underline. */
        if (hud_plate[i].teammate)
            { nr = 0.45f; ng = 0.75f; nb = 1.00f; }
        else
            { nr = 0.90f; ng = 0.25f; nb = 0.25f; }
        w = Draw_TTFWidth (hud_plate[i].name, size);
        x = hud_plate[i].sx - w * 0.5f;
        y = hud_plate[i].sy - 15.0f * s;
        Draw_TTFString ((int)x, (int)y, hud_plate[i].name, nr * al, ng * al, nb * al, al, size);
    }
}

/* r263e (user): the in-game hints ask the binds which key does the job, the
 * same way the menu hints do.
 * r265 (user, "still ugly ... its using old font and not aligned"): the HUD
 * lives on the warped visor dome (visor_warp ships at 0.18 and HUD_Draw opens
 * a warp window), and Draw_TTFString warps with everything else while a flat
 * Draw_FillRGBA body does not -- which is why the chip's box and its label
 * drifted apart. So the body goes through HUD_WarpFill and the label is real
 * TTF, centred on the cap. */
static int HUD_KeyCapLabel (int keynum, char *lab)
{
    const char	*n;
    int		len;

    if (keynum <= 0)
    {
        lab[0] = 0;
        return 0;
    }

    n = Key_KeynumToString (keynum);
    for (len = 0; len < 6 && n[len]; len++)
    {
        char c = n[len];
        if (c >= 'a' && c <= 'z')
            c -= 32;
        lab[len] = c;
    }
    lab[len] = 0;
    return len;
}

/* r265: one place for the chip's metrics, so the width query and the draw can
 * never disagree. A single character gets a tall label (it is the whole cap);
 * a word shrinks to fit. */
static void HUD_KeyCapMetrics (int h, int keynum, char *lab, int *len, float *fs, float *tw, int *w)
{
    *len = HUD_KeyCapLabel (keynum, lab);
    *fs = 0.0f;
    *tw = 0.0f;
    *w = 0;

    if (!*len)
        return;

    *fs = (float)h * (*len > 1 ? 0.72f : 1.12f);
    *tw = Draw_TTFWidth (lab, *fs);
    *w = (int)(*tw + 0.5f) + h * 36 / 100;
    if (*w < h)
        *w = h;
}

static int HUD_KeyCapW (int h, int keynum)
{
    char	lab[8];
    int	len, w;
    float	fs, tw;

    HUD_KeyCapMetrics (h, keynum, lab, &len, &fs, &tw, &w);
    return w;
}

static void HUD_KeyCapDraw (int x, int y, int h, int keynum)
{
    char	lab[8];
    int	len, w, water;
    float	fs, tw;

    HUD_KeyCapMetrics (h, keynum, lab, &len, &fs, &tw, &w);
    if (!len)
        return;

    water = (h * 42) / 100;

    HUD_WarpFill (x + 1, y, w - 2, h, 0.50f, 0.55f, 0.70f, 1.0f);		/* rim */
    HUD_WarpFill (x, y + 1, w, h - 2, 0.50f, 0.55f, 0.70f, 1.0f);
    HUD_WarpFill (x + 1, y + 1, w - 2, water, 0.30f, 0.34f, 0.48f, 1.0f);	/* lit face */
    HUD_WarpFill (x + 1, y + 1 + water, w - 2, h - 2 - water,
                  0.22f, 0.25f, 0.37f, 1.0f);					/* shaded */
    if (h >= 8)
        HUD_WarpFill (x + 2, y + h - 2, w - 4, 1, 0.12f, 0.14f, 0.22f, 1.0f);

    /* Draw_TTFString's y is the baseline and its size draws a cap of
     * 0.479*size (menu-measured), so centre the cap on the box. The font
     * path emits through HUD_WarpQuad, so it follows the same dome as the
     * body above. */
    Draw_TTFString (x + (int)(((float)w - tw) * 0.5f + 0.5f),
                    y + (int)((float)h * 0.5f + fs * 0.2395f + 0.5f),
                    lab, 0.97f, 0.98f, 1.0f, 1.0f, fs);
}

void drawPickupWeapon(void) {
    char *string = getPickupWeaponString((int)cl_ww.value);
    char prompt[64];
    char ammo[10];
    float s = HUD_SCALE();
    float edgeR, textx;
    if (strcmp(string,"") == 0)
        return;
    sprintf(prompt, "Replace with %s.", string);
    /* r104 (user 2026-11-16): shorter copy "Replace with <weapon>", solitude
     * blue like the weapon name (127/191/255), +15% size (16 -> 18.4),
     * raised from glheight*0.26 toward the vertical middle.
     * r111 (user): whole hint RIGHT-justified on the same edge as the
     * rightmost ammo count (identical anchor math to drawWeapon), icon
     * rides in front of the text with a small gap.
     * Y button box (14*s design px) stays centered on the text line:
     * baseline glheight*0.33 - 8*s, cap-center offset scaled with the font. */
    HUD_itoa((int)cl.stats[STAT_ARMOR], ammo);
    edgeR = glwidth*0.899 + Draw_TTFWidth (ammo, 12.75f*s);
    textx = edgeR - Draw_TTFWidth (prompt, 18.4f*s);
    /* r263e (user): the button in front of this prompt is the pickup/reload
     * action, so ask the player's binds instead of always drawing the Vita
     * pad art. The glyph keeps the old box (14*s, same baseline) and stays
     * right-aligned on the prompt, so only its width and shape change. */
#ifdef VITA
    HUD_WarpPic((int)(textx - 14.0f*s - 8.0f*s), (int)(glheight*0.33 - 8*s - 4*s - 8.3f*s),
                (14.0f*s), (14.0f*s), b_ybutton);
#else
    {
        int gh = (int)(14.0f*s + 0.5f);
        int gy = (int)(glheight*0.33 - 8*s - 4*s - 8.3f*s);
        int key = Key_FindBindingForCommand ("impulse 13");
        int gw = HUD_KeyCapW (gh, key);

        if (gw > 0)
            HUD_KeyCapDraw ((int)(textx - 8.0f*s) - gw, gy, gh, key);
    }
#endif
    Draw_TTFString((int)textx, glheight*0.33 - 8*s, prompt, 127/255.0, 191/255.0, 255/255.0, 0.7f, 18.4f*s);
}

/* r185 (user): show the other weapon you are carrying under the primary name,
 * the way the grenade widget already shows its alternate. There is no stat
 * for "the secondary" -- STAT_ACTIVEWEAPON is whichever one is held -- so walk
 * a priority list of owned bits and skip the active one. */
static int HUD_SecondaryWeapon (void)
{
    static const int prio[] = {
        IT_ROCKET_LAUNCHER, IT_GRENADE_LAUNCHER, IT_BR, IT_SUPER_LIGHTNING,
        IT_LIGHTNING, IT_SUPER_SHOTGUN, IT_SUPER_NAILGUN,
        IT_EXTRA_WEAPON2, IT_NAILGUN, IT_SHOTGUN
    };
    int items = (int)cl.stats[STAT_ITEMS];
    int active = (int)cl.stats[STAT_ACTIVEWEAPON];
    int i;

    /* r212: the Battle Rifle has no .items bit -- QC mirrors ownership into
     * cl_br, so fold it into the mask the walker below understands. */
    if (cl_br.value)
        items |= IT_BR;

    for (i = 0; i < (int)(sizeof(prio)/sizeof(prio[0])); i++)
        if ((items & prio[i]) && prio[i] != active)
            return prio[i];
    return 0;
}

/* r198 (user): the weapon module, laid out like the Halo original --
 *
 *   [reserve][ | ][primary weapon]
 *   [rounds in the gun, as pips / plasma draws an energy bar]
 *   [secondary weapon, faded]
 *
 * The client never receives the clip size, only the live round count, so the
 * magazine is mirrored from W_GetMaxClip(w, 1) in weapons.qc. */
static int HUD_WeaponClip (int w)
{
    switch (w)
    {
        case IT_SHOTGUN:          return 12;   /* Pistol         */
        case IT_SUPER_SHOTGUN:    return 6;    /* Shotgun        */
        case IT_NAILGUN:          return 32;   /* Assault Rifle  */
        case IT_SUPER_NAILGUN:    return 60;   /* SMG            */
        case IT_LIGHTNING:        return 100;  /* Plasma Pistol  */
        case IT_EXTRA_WEAPON2:    return 100;  /* Plasma Rifle   */
        case IT_ROCKET_LAUNCHER:  return 2;    /* Rocket Launcher*/
        case IT_GRENADE_LAUNCHER: return 4;    /* Sniper         */
        case IT_SUPER_LIGHTNING:  return 20;   /* Needler        */
        case IT_BR:               return 36;   /* Battle Rifle   */
        default:                  return 0;    /* sword / fists  */
    }
}

/* Energy weapons read as a draining bar, not as a row of bullets. */
static qboolean HUD_WeaponPlasma (int w)
{
    return (w == IT_LIGHTNING || w == IT_EXTRA_WEAPON2);
}

void drawWeapon(void) {
    char primary[30];
    char num[10];
    float s = HUD_SCALE();
    float edgeR, tw, nw, y0, y1, chg;
    float pitch, pipw, piph, rowp;   /* r209: magazine pip grid */
    int active, rounds, reserve, clip, rows, perrow, k, i;

    active  = (int)cl.stats[STAT_ACTIVEWEAPON];
    rounds  = (int)cl.stats[STAT_AMMO];   /* rounds left in the gun       */
    reserve = (int)cl.stats[STAT_ARMOR];  /* reserve pool (armorvalue is
                                           * repurposed as spare ammo)    */
    chg     = cl.stats[STAT_CHARGE] * 0.01f; /* r208: server sends 0..100
                                              * (cl.stats is integral) */
    strcpy(primary, getWeaponName(active));

    /* r19: nudged right (0.70/0.77 -> 0.72/0.79) per user 2026-11-12;
     * r104: whole block closer to the right edge (0.804 -> 0.85) and the
     * ammo rows lowered 0.19 -> 0.165 toward the weapon name (user 2026-11-16)
     * r111 (user): title is RIGHT-justified on the same edge as the
     * rightmost ammo count (reserve at 0.899 + its measured width). */
    /* r200: the battery guns have no reserve -- STAT_AMMO is the battery
     * percentage and STAT_ARMOR the heat load, so show the battery up top. */
    if (HUD_WeaponPlasma (active))
        HUD_itoa (rounds, num);
    else
        HUD_itoa (reserve, num);
    edgeR = glwidth*0.899 + Draw_TTFWidth (num, 18.7f*s);
    y0 = glheight*0.10;
    y1 = y0 + 10.0f*s;   /* r203: the user confirmed the gap was between the
                         * NAME ROW and the AMMO READOUT. The name's ink bottom
                         * lands ~12px below y0 at 720p, so 10*s leaves only a
                         * few px of clearance instead of a blank band. */

    /* row 1: reserve count, then the weapon name -- number on the LEFT,
     * both right-aligned so the name always ends on the module edge.
     * r199: the two are the same size and the same y, so there is nothing
     * to misalign -- a smaller number offset from a bigger name read as a
     * step between them. */
    tw = Draw_TTFWidth (primary, 18.7f*s);
    nw = Draw_TTFWidth (num, 18.7f*s);
    Draw_TTFString (edgeR - tw, y0, primary, 127/255.0, 191/255.0, 255/255.0,1, 18.7f*s);
    Draw_TTFString (edgeR - tw - 3.0f*s - nw, y0, num, 171/255.0, 231/255.0, 255/255.0, 1, 18.7f*s);

    /* row 2: rounds in the gun */
    clip = HUD_WeaponClip (active);
    if (clip > 0)
    {
        if (HUD_WeaponPlasma (active))
        {
            float bw = 96.0f*s, bh = 7.0f*s, frac;   /* r201: matches the width of a
                                                      * 16-pip row (16*6*s) instead of
                                                      * running far past the text */

            frac = (float)rounds / (float)clip;
            if (frac < 0.0f) frac = 0.0f;
            else if (frac > 1.0f) frac = 1.0f;
            HUD_WarpFill (edgeR - bw, y1, bw, bh, 0.22f, 0.30f, 0.44f, 0.45f);
            HUD_WarpFill (edgeR - bw, y1, bw*frac, bh, 0.42f, 0.75f, 1.00f, 0.85f);
            /* r210: ONE meter. Charging and venting are mutually exclusive
             * states, so a heat strip and a separate charge strip were two
             * bars fighting for the same slot. Whichever is larger owns it:
             * white while the gun winds up, red once it is hot enough to vent. */
            {
                float hf = (float)reserve / 100.0f;
                float cf = chg;
                float my = y1 + bh + 1.5f*s;

                if (hf < 0.0f) hf = 0.0f;
                else if (hf > 1.0f) hf = 1.0f;
                if (cf < 0.0f) cf = 0.0f;
                else if (cf > 1.0f) cf = 1.0f;

                HUD_WarpFill (edgeR - bw, my, bw, 3.0f*s, 0.20f, 0.26f, 0.36f, 0.45f);
                if (active == IT_LIGHTNING && cf > hf)
                {
                    HUD_WarpFill (edgeR - bw, my, bw*cf, 3.0f*s,
                                  0.95f, 1.00f, 1.00f, 0.95f);
                }
                else if (hf > 0.0f)
                {
                    HUD_WarpFill (edgeR - bw, my, bw*hf, 3.0f*s,
                                  1.00f, 0.55f - 0.40f*hf, 0.12f, 0.90f);
                }
            }
            y1 += bh + 6.0f*s;
        }
        else
        {
            /* r209: ALWAYS show the true magazine. One row up to 16, two up
             * to 32, three beyond that (the SMG's 60), with the pip pitch and
             * height shrinking so a 60-round drum still fits the module
             * instead of being silently truncated at 32. */
            if (clip <= 16)      { rows = 1; perrow = clip; }
            else if (clip <= 32) { rows = 2; perrow = (clip + 1) / 2; }
            else                 { rows = 3; perrow = (clip + 2) / 3; }

            pitch = 96.0f*s / (float)perrow;    /* never wider than the battery bar */
            if (pitch > 6.0f*s) pitch = 6.0f*s;
            pipw = pitch * 0.55f;
            piph = (rows > 2) ? 6.0f*s : 8.0f*s;
            rowp = piph + 3.0f*s;

            for (k = 0; k < rows; k++)
            {
                int first = k * perrow;
                int n = clip - first;
                float total;

                if (n <= 0) break;
                if (n > perrow) n = perrow;
                total = n*pitch - (pitch - pipw);
                for (i = 0; i < n; i++)
                {
                    float px = edgeR - total + i*pitch;
                    if (first + i < rounds)
                    {
                        HUD_WarpFill (px, y1 + piph*0.2f, pipw, piph, 0.72f, 0.85f, 1.00f, 0.95f);
                        HUD_WarpFill (px + pipw*0.25f, y1, pipw*0.5f, piph*0.2f, 0.72f, 0.85f, 1.00f, 0.95f);
                    }
                    else
                    {
                        /* r211 (user): spent rounds are not drawn -- an empty
                         * slot reads as "fired" well enough, and a grid of
                         * faint ghosts made the module look busy. The pip
                         * positions still advance, so the row does not
                         * reflow as the magazine empties. Kept here in case
                         * we want the ghost pips back.
                        HUD_WarpFill (px, y1 + piph*0.2f, pipw, piph, 0.30f, 0.38f, 0.50f, 0.30f);
                        HUD_WarpFill (px + pipw*0.25f, y1, pipw*0.5f, piph*0.2f, 0.30f, 0.38f, 0.50f, 0.30f);
                        */
                    }
                }
                y1 += rowp;
            }
        }
    }

    /* row 3: the weapon you would switch to. r204: Draw_TTFString puts the
     * glyph tops ~0.37*size ABOVE its y, so the old 2*s started the text
     * inside the last pip row -- the secondary name overlapped the bullets. */
    {
        int sec = HUD_SecondaryWeapon ();
        if (sec)
        {
            const char *sn = getWeaponName (sec);
            float sw = Draw_TTFWidth (sn, 12.0f*s);
            Draw_TTFString (edgeR - sw, y1 + (clip > 0 ? 7.0f*s : 10.0f*s), sn,
                            94/255.0, 127/255.0, 140/255.0, 1, 12.0f*s);
        }
    }
}

void drawGrenades() {
    char nadename[10];
    char nadecount[2];
    char altcount[2];
    const char *secname = NULL;
    float s = HUD_SCALE();
    float edge, x, y1, y2, c1w, n1w, c2w, n2w, p1w, p2w;
    int count = (int)cl_nadenum.value;
    int alt = (int)cl_nadenum2.value;	// r110: other pool, its own number
    if ((int)cl_plasmanade.value == 1) {
        strcpy(nadename, "Plasma");
        secname = "Frags";        /* r109: secondary type below (user) */
    } else if ((int)cl_plasmanade.value == 2) {
        strcpy(nadename, "Frags");
        secname = "Plasma";
    } else {
        nadename[0] = 0;
    }
    HUD_itoa(count, nadecount);
    /* r109b (user, spasm0068): was jammed against the screen edge and the
     * secondary row had no count + stayed bright when empty. Now the block
     * MIRRORS drawWeapon: weapon starts at glwidth*0.85, this block is
     * right-aligned at glwidth*0.15 (the mirrored edge), rows at the same
     * heights (name row 0.10, numbers row 0.165-8s). Primary 16.15px,
     * secondary 12px with the ALT pool's own count (cl_nadenum2, r110). Dimming MUST be rgb-only: the premul 2D canvas blends
     * GL_ONE,ONE_MINUS_SRC_ALPHA, so glColor alpha barely darkens drawn
     * text (same trap as M_HintIcon r108). Zero count -> both rows gray
     * (halo3 text-state rule). Blue left-dpad switch hint stays parked. */
    edge = glwidth*0.15;
    y1 = glheight*0.10;
    /* r112b (user): contextual LB-Melee prompt — while the option is on AND
     * QC says a damageable target is inside W_Melee reach (cl_melee_range,
     * stuffcmd'd each time it changes, same mechanism as cl_plasmanade),
     * REPLACE the nade block with "<LB icon> Melee". Same icon-rides-in-front
     * recipe as the Replace-with-weapon hint (r111); backl1.tga is 32x16,
     * kept native 2:1. */
    if (lb_melee.value != 0 && (int)cl_melee_range.value != 0 && b_lshoulder)
    {
        const char *m = "Melee";
        float ms = 16.15f*s;
#ifdef VITA
        float mw = 28.0f*s, mh = 14.0f*s;
        float mx = edge - (mw + 8.0f*s + Draw_TTFWidth (m, ms));
        HUD_WarpPic ((int)mx, (int)(y1 - 13.0f*s), mw, mh, b_lshoulder);
        Draw_TTFString (mx + mw + 8.0f*s, y1, m,
                        171/255.0, 231/255.0, 255/255.0, 1, ms);
#else
        /* r263e (user): same treatment as the pickup prompt -- the melee
         * action's own key, in the HUD's own chip. */
        int gh = (int)(14.0f*s + 0.5f);
        int key = Key_FindBindingForCommand ("impulse 29");
        float gw = (float)HUD_KeyCapW (gh, key);
        float mx = edge - (gw + 8.0f*s + Draw_TTFWidth (m, ms));

        if (gw > 0)
            HUD_KeyCapDraw ((int)mx, (int)(y1 - 13.0f*s), gh, key);
        Draw_TTFString (mx + gw + 8.0f*s, y1, m,
                        171/255.0, 231/255.0, 255/255.0, 1, ms);
#endif
        return;
    }
    if (!nadename[0])
        return;
    c1w = Draw_TTFWidth (nadecount, 16.15f*s);
    n1w = Draw_TTFWidth (nadename, 16.15f*s);
    p1w = c1w + 6.0f + n1w;
    x = edge - p1w;
    y2 = glheight*0.165 - 8*s;
    if (count == 0)
    {
        Draw_TTFString(x, y1, nadecount, 0.45, 0.45, 0.45, 0.75, 16.15f*s);
        Draw_TTFString(x + c1w + 6.0f, y1, nadename, 0.45, 0.45, 0.45, 0.75, 16.15f*s);
    }
    else
    {
        Draw_TTFString(x, y1, nadecount, 171/255.0, 231/255.0, 255/255.0, 1, 16.15f*s);
        Draw_TTFString(x + c1w + 6.0f, y1, nadename, 171/255.0, 231/255.0, 255/255.0, 1, 16.15f*s);
    }
    {  float sr = 12.0f*s;
    HUD_itoa(alt, altcount);
    c2w = Draw_TTFWidth (altcount, sr);
    n2w = Draw_TTFWidth (secname, sr);
    p2w = c2w + 5.0f + n2w;
    x = edge - p2w;
    /* r110: secondary row is the ALT pool — dims on alt's own count, and
     * the "bright when empty" defect was the premul-alpha trap: rgb dim only. */
    if (alt == 0)
    {
        Draw_TTFString(x, y2, altcount, 0.45, 0.45, 0.45, 0.75, sr);
        Draw_TTFString(x + c2w + 5.0f, y2, secname, 0.45, 0.45, 0.45, 0.75, sr);
    }
    else
    {
        Draw_TTFString(x, y2, altcount, 94/255.0, 127/255.0, 140/255.0, 1, sr);
        Draw_TTFString(x + c2w + 5.0f, y2, secname, 94/255.0, 127/255.0, 140/255.0, 1, sr);
    }
    }
}

int oldsheilds;
int sheildrechargeplaying = 0;
int sheildbleepplaying = 0;
int nullplaying = 0;
int sheilds_channel;

/* P2a: Halo-style procedural shield capsule (chamfered octagon fan).
 * Replaces the health_blue/health_red .lmp frames + the old per-hitpoint
 * overdraw loop (up to 130 Draw_Fill passes per frame). Same GL state
 * recipe as Draw_Fill so it composites identically under CANVAS_DEFAULT. */
static void Draw_GeomCapsule (float x, float y, float w, float h, float c,
                              float r, float g, float b, float a)
{
    glDisable (GL_TEXTURE_2D);
    glEnable (GL_BLEND);
    glDisable (GL_ALPHA_TEST);
    glColor4f (r, g, b, a);
    glBegin (GL_TRIANGLE_FAN);
        glVertex2f (x + w*0.5f, y + h*0.5f);
        glVertex2f (x + c,     y);
        glVertex2f (x + w - c, y);
        glVertex2f (x + w,     y + c);
        glVertex2f (x + w,     y + h - c);
        glVertex2f (x + w - c, y + h);
        glVertex2f (x + c,     y + h);
        glVertex2f (x,         y + h - c);
        glVertex2f (x,         y + c);
        glVertex2f (x + c,     y);
    glEnd ();
    glColor3f (1,1,1);
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);
}

/* P2a r15 (user: "its still an octogon... I said follow the / and \\ with
 * the cut", "diagonal glitch lines", "weird neon blue hue"): the cell is a
 * MIRROR TRAPEZOID — one full-height / on the left end (x,y+h)->(x+d,y) and
 * its mirror \ on the right. No vertical end faces, no extra corner cuts.
 * Every layer passes the SAME d and layers nest by plain insets, so all
 * diagonals are parallel — r14's per-layer mismatched bevels were the
 * glitch lines. One shared vertical ramp (ry, rh); calm Halo blues, not
 * neon.
 * r17 (user: "the trapezoid should have rounded corners"): every corner is
 * replaced by a 3-point quadratic-Bezier fillet (entry, mid, exit), giving
 * a 12-gon fanned from vertex 0. Entry/exit points lie ON the original
 * edges, so nested layers keep parallel slants; s is clamped to 38% of the
 * shorter of top-flat/diagonal so thin fills stay near-sharp instead of
 * self-overlapping. Vertex colors are still exact samples of one global
 * vertical ramp, so the fan stays linear-accurate (no radial artifacts). */
static void Draw_TrapezoidGrad (float x, float y, float w, float h, float d,
                                float rt, float gt, float bt,
                                float rb, float gb, float bb, float a,
                                float ry, float rh)
{
    float cx[4], cy[4];
    float px[12], py[12];
    int i, n = 0;
    float s, top, diag;

    if (d * 2.0f > w) d = w * 0.5f;

    cx[0] = x + d;     cy[0] = y;
    cx[1] = x + w - d; cy[1] = y;
    cx[2] = x + w;     cy[2] = y + h;
    cx[3] = x;         cy[3] = y + h;

    top  = w - 2.0f * d;
    diag = sqrtf (d * d + h * h);
    s = h * 0.18f;
    if (s > 0.38f * top)  s = 0.38f * top;
    if (s < 0.0f) s = 0.0f;
    if (s > 0.38f * diag) s = 0.38f * diag;

    for (i = 0; i < 4; i++)
    {
        int p = (i + 3) & 3, q = (i + 1) & 3;
        float ux = cx[p] - cx[i], uy = cy[p] - cy[i];
        float vx = cx[q] - cx[i], vy = cy[q] - cy[i];
        float ul = sqrtf (ux*ux + uy*uy), vl = sqrtf (vx*vx + vy*vy);
        float ex, ey, xx, xy;
        if (ul > 0.0f) { ux /= ul; uy /= ul; }
        if (vl > 0.0f) { vx /= vl; vy /= vl; }
        ex = cx[i] + ux * s;  ey = cy[i] + uy * s;
        xx = cx[i] + vx * s;  xy = cy[i] + vy * s;
        px[n] = ex; py[n] = ey; n++;
        px[n] = (ex + 2.0f*cx[i] + xx) * 0.25f;   /* Bezier t=0.5 */
        py[n] = (ey + 2.0f*cy[i] + xy) * 0.25f; n++;
        px[n] = xx; py[n] = xy; n++;
    }

    glDisable (GL_TEXTURE_2D);
    glEnable (GL_BLEND);
    glDisable (GL_ALPHA_TEST);
    glBegin (GL_TRIANGLE_FAN);
        for (i = 0; i <= n; i++)
        {
            int k = (i == n) ? 0 : i;
            float t = (py[k] - ry) / rh;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            glColor4f (rt + (rb-rt)*t, gt + (gb-gt)*t, bt + (bb-bt)*t, a);
            HUD_WarpVert (px[k], py[k]);   /* visor: color rides the warped vertex */
        }
    glEnd ();
    glColor3f (1,1,1);
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);
}

/* P2a r9: all 10%% segment ticks in ONE quad batch (no per-tick state
 * churn; user: "should not make the game lag"). r15: ticks are slanted
 * parallel to the trapezoid ends ("/" like the left edge, same d over the
 * fill height), spaced 1/10 of the full inner width, stopping at the fill
 * edge. r16: width + color are params — the dark 2px ladder read as
 * "ghetto", now 1px light-blue hairlines at low alpha. */
static void Draw_CapsuleTicks (float x, float y, float fw, float h, float fullw, float d,
                               float r, float g, float b, float al)
{
    int i;
    glDisable (GL_TEXTURE_2D);
    glEnable (GL_BLEND);
    glDisable (GL_ALPHA_TEST);
    glColor4f (r, g, b, al);
    glBegin (GL_QUADS);
    for (i = 1; i < 10; i++)
    {
        float tx = x + fullw * (i * 0.1f);
        if (tx >= x + fw - 1.0f)
            break;
        glVertex2f (tx,         y + h);
        glVertex2f (tx + 1,     y + h);
        glVertex2f (tx + 1 + d, y);
        glVertex2f (tx + d,     y);
    }
    glEnd ();
    glColor3f (1,1,1);
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);
}

void drawHealth(void)
{
    /* r19: the death guard was always false ('cl.stats' is an array — the
     * pointer compare never fires); mirror sbar.c:841 and test STAT_HEALTH.
     * Leaderboard (sb_showscores) hide was already intended. */
    if(cl.stats[STAT_HEALTH] <= 0 || deathmatch.value == DM_SWAT || sb_showscores) {
        return;
    }
    int sheilds = (int)cl.stats[STAT_HEALTH];
    struct PicAttr health_blue_attr = getHudPicAttr(0.5, 0.07, health_blue);

    /* r111 (user): bar 50% wider — Halo 3's shield bar is wider than our
     * 120px original, and the visor warp squishes it horizontally. Widen,
     * then re-apply getHudPicAttr's anchor model so it stays centred. */
    health_blue_attr.width *= 1.5f;
    health_blue_attr.x = (int)(health_blue_attr.xpercent*glwidth
                               - health_blue_attr.xpercent*health_blue_attr.width);

    /* Halo 3 manual, shields: solid blue when healthy, flash red when
     * depleted. The mod's bar has always been fed by STAT_HEALTH; keep the
     * old 130-oversize fraction so >100 looks the same as before.
     * P2a tier-1: gradient fill, 1/10 segment ticks, recharge sweep and a
     * white hit-flash (user 2026-11-12). */
    {
        static float shownfrac   = -1.0f;
        static float dmgflash    = 0.0f;
        static int   prevsheilds = -1;
        float hp    = sheilds;
        float frac  = hp / 130.0f;
        float inset, slant, tflash, fw;
        qboolean depleted;
        if (frac > 1.0f) frac = 1.0f;
        if (frac < 0.0f) frac = 0.0f;
        inset = health_blue_attr.height * 0.18f;
        slant = health_blue_attr.height * 0.35f;
        depleted = (sheilds <= 30);
        tflash = realtime * 3.0f;
        tflash -= (float)((int)tflash);

        if (shownfrac < 0.0f) shownfrac = frac;
        if (prevsheilds >= 0 && sheilds < prevsheilds) dmgflash = 0.30f;  /* r59c: longer */
        prevsheilds = sheilds;
        dmgflash -= host_frametime;
        if (dmgflash < 0.0f) dmgflash = 0.0f;
        { float k = (float)host_frametime * 8.0f; if (k > 1.0f) k = 1.0f;
          shownfrac += (frac - shownfrac) * k; }
        fw = (health_blue_attr.width - 2*inset) * shownfrac;

        /* r58e: all bar rgb premultiplied x0.7 (premul canvas ignores alpha)
         * for "30% more transparent" (user 2026-11-12); anchor 0.10 -> 0.07. */
        /* P2a r15: mirror-trapezoid layers sharing ONE slant d so every
         * diagonal is parallel (kills the "glitch lines"), calm translucent
         * blues ("neon" was too hot). Depleted: hollow bar, outline itself
         * flashes red at 3 Hz — r14b behavior kept. All ramp via ry/rh over
         * the full bar height — r14 kept. */
        if (depleted)
        {
            /* r101b: depleted flashes RED again (user 2026-11-13: "why does
             * the healthbar doesnt flash red at < 30% ... it flashed but its
             * blue now" -- reversing the r59c blue-identity request).
             * Same 3Hz pulse mechanics, classic low-shield red palette. */
            float pk = (tflash > 0.5f) ? 1.0f : 0.35f;
            Draw_TrapezoidGrad (health_blue_attr.x, health_blue_attr.y,
                                health_blue_attr.width, health_blue_attr.height, slant,
                                1.00f, 0.30f + 0.20f*pk, 0.26f + 0.10f*pk,
                                0.62f, 0.08f, 0.10f,
                                0.28f + 0.30f*pk,
                                health_blue_attr.y, health_blue_attr.height);
        }
        else
        {
            Draw_TrapezoidGrad (health_blue_attr.x, health_blue_attr.y,
                                health_blue_attr.width, health_blue_attr.height, slant,
                                0.245f, 0.385f, 0.546f, 0.084f, 0.196f, 0.336f, 0.40f,
                                health_blue_attr.y, health_blue_attr.height);
        }
        Draw_TrapezoidGrad (health_blue_attr.x + 2, health_blue_attr.y + 2,
                            health_blue_attr.width - 4, health_blue_attr.height - 4, slant,
                            0.035f, 0.063f, 0.126f, 0.014f, 0.035f, 0.084f, 0.50f,
                            health_blue_attr.y, health_blue_attr.height);
        /* value fill: deeper calmer blue (only while not depleted) + r16
         * gloss/shadow bands top & bottom 30% for cylinder-like depth */
        if (!depleted && fw > 1.0f)
        {
            Draw_TrapezoidGrad (health_blue_attr.x + inset, health_blue_attr.y + inset,
                                fw, health_blue_attr.height - 2*inset, slant,
                                0.224f, 0.385f, 0.56f,
                                0.049f, 0.168f, 0.315f,
                                0.38f,
                                health_blue_attr.y, health_blue_attr.height);
            /* r18: gloss/shadow as flat inset strips, NOT mini-trapezoids.
             * The short bands reused the full slant, so their diagonals
             * were far shallower than the fill's and stuck out past the
             * edge (user 2026-11-12). Strips start/end past the slant so
             * they can never protrude. */
            {
                int bx = (int)(health_blue_attr.x + inset + slant + 2.0f);
                int bw = (int)(fw - 2.0f*slant - 4.0f);
                if (bw > 2)
                {
                    HUD_WarpFill (bx, (int)(health_blue_attr.y + inset + 1.0f), bw, 2,
                                  0.315f, 0.525f, 0.70f, 0.35f);
                    HUD_WarpFill (bx, (int)(health_blue_attr.y + health_blue_attr.height - inset - 3.0f), bw, 2,
                                  0.014f, 0.028f, 0.07f, 0.35f);
                }
            }
            /* r17: segment ticks removed — Halo 3 bars don't have them
             * (user 2026-11-12: "I dont need ticks"). Draw_CapsuleTicks
             * stays in the file, unused (Wno-unused-function covers it). */
            /* hit flash: pale ghost of the fill fading over 0.18s */
            if (dmgflash > 0.0f)
                Draw_TrapezoidGrad (health_blue_attr.x + inset, health_blue_attr.y + inset,
                                    fw, health_blue_attr.height - 2*inset, slant,
                                    0.525f, 0.595f, 0.665f, 0.385f, 0.49f, 0.616f,
                                    0.60f * (dmgflash / 0.30f),   /* r59c: stronger hit flash (user) */
                                    health_blue_attr.y, health_blue_attr.height);
        }
    }

    if ((int)deathmatch.value == DM_SLAYER || (int)deathmatch.value == DM_FIREFIGHT)
    {
        // start sounds
        if (sheilds > oldsheilds && !sheildrechargeplaying)
        {
            S_LocalSound("hud/sheild_recharge.wav");
            sheildrechargeplaying = 1;
        }
        if (sheilds > oldsheilds && !nullplaying)
        {
            S_LocalSound("hud/null.wav");
            nullplaying = 1;
        }
        if (sheilds < 40 && !sheildbleepplaying && sheilds > 20)
        {
            S_LocalSound("hud/sheilds_low_bleep.wav");
            sheildbleepplaying = 1;
        }
        // stop sounds
        if (sheilds == 40 && sheildrechargeplaying)
        {
            sheildrechargeplaying = 0;
            S_StopSound (cl.viewentity, 1);
        }
        if (sheilds == 100 && nullplaying)
        {
            nullplaying = 0;
            S_StopSound (cl.viewentity, 1);
        }
        if (sheilds > 40 && sheildbleepplaying)
        {
            sheildbleepplaying = 0;
            S_StopSound (cl.viewentity, 0);
        }
        oldsheilds = sheilds;
    }
    /* P2a: the .lmp box frames (health_blue/health_red) are retired —
     * the geometry capsule above draws frame + fill; art stays cached for
     * nothing else now, removed from HUD_Init in the relocation pass. */
}

//=============================================================================

struct teaminfo {
    int scoreTotal;
    int color;
};
/* gl_hud.c keeps its own frag ordering: sbar.c already owns a global
 * `fragsort`, and a second definition only linked on hosts whose compiler
 * still defaults to -fcommon (macOS); GCC 12+ on Linux rejects it. */
static int	fragsort[MAX_SCOREBOARD];
struct teaminfo     teamscores[2];
extern char	scoreboardtext[MAX_SCOREBOARD][20];
extern int		scoreboardtop[MAX_SCOREBOARD];
extern int		scoreboardbottom[MAX_SCOREBOARD];
extern int		scoreboardcount[MAX_SCOREBOARD];
extern int		scoreboardlines;

void SortFrags (void)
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

// broken
void TeamSort (void)
{
    int		i, j, k;

    //setup players to sort
    scoreboardlines = 0;
    for (i = 0; i < cl.maxclients; i++)
    {
        if (cl.scores[i].name[0])
        {
            fragsort[scoreboardlines] = i;
            scoreboardlines++;
        }
    }

    // sort by color
    for (i = 0; i < scoreboardlines; i++)
    {
        for (j = 0; j < scoreboardlines - 1 - i; j++)
        {
            if (cl.scores[fragsort[j]].colors < cl.scores[fragsort[j+1]].colors)
            {
                k = fragsort[j];
                fragsort[j] = fragsort[j+1];
                fragsort[j+1] = k;
            }
        }
    }
}

int	ColorForMap (int m)
{
    return m < 128 ? m + 8 : m + 8;
}
/*
==================
Sbar_DeathmatchOverlay
==================
*/
extern unsigned int d_8to24table[256];
void Draw_FillRGBA (int x, int y, int w, int h, float r, float g, float b, float alpha);


/* r135 (user): the mini-scorebar bar. A 1px light-blue outline around the box
 * instead of a tint of the team colour -- drawn as four 1px fills because the
 * backing is translucent, so one filled border rect would wash the whole box
 * light blue -- plus a 1px blue marker where the progress fill ends, so the
 * score reads exactly instead of trailing off into a soft edge. */
static void HUD_ScoreBox (float x, float y, float w, float h, float frac,
                          float tr, float tg, float tb,
                          float fr, float fg, float fb)
{
    /* r185 (user): a bevelled edge instead of a uniform frame. The light
     * comes from the top left, so top and left are the row colour lifted
     * toward white, and bottom and right are the same colour pulled down
     * toward black. Uniform 20% alpha read as "jaggy"; a lit/shadowed pair
     * reads as depth instead of as an outline. */
    float hr, hg, hb, sr, sg, sb;

    if (frac < 0.0f)
        frac = 0.0f;
    else if (frac > 1.0f)
        frac = 1.0f;

    hr = fr + (1.0f - fr) * 0.55f;
    hg = fg + (1.0f - fg) * 0.55f;
    hb = fb + (1.0f - fb) * 0.55f;
    sr = fr * 0.30f;
    sg = fg * 0.30f;
    sb = fb * 0.30f;

    HUD_WarpFill (x - 1, y - 1, w + 2, 1, hr, hg, hb, 0.80f);       /* top    */
    HUD_WarpFill (x - 1, y + h, w + 2, 1, sr, sg, sb, 0.80f);       /* bottom */
    HUD_WarpFill (x - 1, y - 1, 1, h + 2, hr, hg, hb, 0.80f);       /* left   */
    HUD_WarpFill (x + w, y - 1, 1, h + 2, sr, sg, sb, 0.80f);       /* right  */

    HUD_WarpFill (x, y, w, h, tr*0.55f, tg*0.55f, tb*0.55f, 0.55f); /* backing */
    HUD_WarpFill (x, y, w*frac, h, fr, fg, fb, 0.65f);              /* progress fill */
    /* r198 (user): the progress marker is the same lit edge as the top and
     * left borders, not a separate light-blue accent -- a blue tick read as a
     * third colour in a two-colour bar. */
    HUD_WarpFill (x + w*frac, y, 1, h, hr, hg, hb, 0.80f);          /* progress marker */
}

/* r183 (user: "12/25 ... not pretty. just the current count is fine"): the
 * bar still fills against the SERVER's published limit, but the label is the
 * bare score again -- one number inside the box reads as a HUD, two read as
 * a spreadsheet. */
static void HUD_ScoreText (float x, float y, int score, int limit, float s)
{
    char num[16];

    (void) limit;
    HUD_itoa (score, num);
    Draw_TTFString ((int) x, (int) y, num, 1, 1, 1, 1, 15.0f*s);
}

void MiniDeathmatchOverlay (void)
{
    int				i, k, l;
    int				bottom;
    float			y;
    float			boxw, SX;
    int f;
    char			num[12];
    scoreboard_t	*s;

    if (hud_mapshot.value || hide_hud.value)      /* r83: hidden for map-photo capture */
        return;
    if (sb_showscores)          /* r73: score cluster hides under the leaderboard */
        return;
    if (cl_scope.value)         /* r242: the scope lens owns the screen; the
                                 * mode card/time were printed on top of it
                                 * because this is drawn from Sbar_Draw, not
                                 * from HUD_Draw, so r241's early return did
                                 * not reach it */
        return;

    /* visor: the score cluster and the gamemode/timer widget ride the
     * dome too (user: they are HUD). Drawn from Sbar_Draw outside
     * HUD_Draw, so it opens its own warp window. */
    qboolean warp_was = HUD_WarpEnter ();

    y = 0.0;

    /* P2a relocation: score cluster anchors bottom-RIGHT (Halo 3 manual
     * multiplayer-info position), mirroring the author's 8% margin. */
    boxw = (960.0*0.08)*HUD_SCALE();
    SX   = glwidth*0.92 - boxw - 18*HUD_SCALE();   /* room for the right caret */

//    scr_copyeverything = 1;
//    scr_fullupdate = 0;


    // draw the text
    l = scoreboardlines;
    if (l > 2)
    {
        l = 2;
    }
    // time
    char	str[80];
    int		minutes, seconds, tens, units, timex, mt, tt, gap;
    {
        float tl_min = CL_ServerTimelimit ();
        float total = (tl_min > 0) ? tl_min*60 - cl.time : cl.time;
        /* r127: the clock runs past the limit while a round is still going, so
         * it used to go negative. Hold at 0:00 -- the rotation ends the round. */
        if (total < 0)
            total = 0;
        minutes = total / 60;
        seconds = total - 60*minutes;
        tens = seconds / 10;
        units = seconds - 10*tens;
        sprintf (str,"%3i:%i%i", minutes, tens, units);
        /* r131: drawn after the mode label, on the SAME line -- see below. */
    }
    // draw game type
    char gametype[20];
    /* r131: the mode belongs to the SERVER. A client's own deathmatch/teamplay
     * cvars are just its local config, so a client on a dedicated host drew
     * "Slayer" over a Team Slayer match; the server publishes the real values
     * in serverinfo (qcc-src/world.qc StartFrame) and we prefer them here. */
    int hud_teamplay = (int)CL_ServerTeamplay ();
    int hud_deathmatch = (int)CL_ServerDeathmatch ();
    /* r182: the limits as the SERVER set them. The client's own cvars are its
     * config, so fraglimit/timelimit there are 0 unless saved locally. */
    int hud_fraglimit = (int)CL_ServerFraglimit ();
    int hud_teamlimit = (int)CL_ServerTeamlimit ();
    if (hud_deathmatch == DM_SLAYER && hud_teamplay == 0) {
        strcpy(gametype, "Slayer");
    } else if (hud_deathmatch == DM_SLAYER && hud_teamplay == 1) {
        strcpy(gametype, "Team Slayer");
    } else if (hud_deathmatch == DM_SWAT && hud_teamplay == 0) {
        strcpy(gametype, "Swat");
    } else {
        strcpy(gametype, "You Broke My Code");
    }
    Draw_TTFString(SX, glheight*(0.775), gametype, 127/255.0, 191/255.0, 255/255.0, 1, 16.0f*HUD_SCALE());

    /* r131: the clock shares the line with the mode again (r127 had pushed it a
     * line above, which read as a stray label). Right-align it in the bar width
     * when it fits beside the mode; otherwise sit it right after the mode, so a
     * wide mode ("Team Slayer") can never overprint it again. */
    mt = (int)Draw_TTFWidth(gametype, 16.0f*HUD_SCALE());
    tt = (int)Draw_TTFWidth(str, 16.0f*HUD_SCALE());
    gap = (int)(6.0f*HUD_SCALE());
    if (mt + gap + tt > boxw)
        timex = SX + mt + gap;
    else
        timex = SX + (int)(boxw - tt);
    Draw_TTFString(timex, glheight*(0.775), str, 171/255.0, 231/255.0, 255/255.0, 1, 16.0f*HUD_SCALE());

    // begin draw scores
    if (hud_teamplay) {
        TeamSort();
        struct teaminfo teamA;
        struct teaminfo teamB;
        teamA.color = cl.scores[0].colors;
        teamB.color = -1;
        teamA.scoreTotal = 0;
        teamB.scoreTotal = 0;
        // add up scores
        for (i = 0; i < cl.maxclients; i++)
        {
            if (cl.scores[i].name[0])
            {
                if (cl.scores[0].colors == cl.scores[i].colors) {
                    teamA.scoreTotal = teamA.scoreTotal + cl.scores[i].frags;
                } else {
                    teamB.scoreTotal = teamB.scoreTotal + cl.scores[i].frags;
                    teamB.color = cl.scores[i].colors;
                }
                scoreboardlines++;
            }
        }
        // sort. lol.
        if (teamA.scoreTotal > teamB.scoreTotal || (teamA.scoreTotal == teamB.scoreTotal && teamA.color == cl.scores[0].colors)) {
            teamscores[0] = teamA;
            teamscores[1] = teamB;
        } else {
            teamscores[0] = teamB;
            teamscores[1] = teamA;
        }
        // draw scores. only show two lines
        for (i=0; i < 2 && teamB.color >= 0; i++)
        {
            int tl = (hud_teamlimit > 0) ? hud_teamlimit : hud_fraglimit;
            // draw background
            bottom = (teamscores[i].color & 15) <<4;
            bottom = ColorForMap (bottom);
            /* r59d: translucent like the leaderboard rows -- the premul
             * 2D canvas ignores Draw_Fill's alpha (and alpha 1 was an
             * opaque slab), so opacity is baked into rgb here. */
            {
                byte *pc = (byte *)&d_8to24table[bottom];
                float tr = pc[0]/255.0f, tg = pc[1]/255.0f, tb = pc[2]/255.0f;
                float fr = tr*0.85f, fg = tg*0.85f, fb = tb*0.85f;   /* r59e: bright fill (user: mini-overlay "bad colors and no alpha") */
                HUD_ScoreBox (SX, glheight*(0.8+y), boxw, 2.0*CHARZ*HUD_SCALE(),
                              CLAMP (new_max ((float)teamscores[i].scoreTotal/(tl > 0 ? (float)tl : new_max(teamscores[0].scoreTotal, 1.0f)), 0), 0.0f, 1.0f),
                              tr, tg, tb, fr, fg, fb);
            }
            // draw score
            /* r71: blue caret marks my team's bar (#43 addendum; user ask). */
            if (cl.viewentity >= 1 && cl.viewentity <= cl.maxclients &&
                (int)(teamscores[i].color & 15) == (int)(cl.scores[cl.viewentity-1].colors & 15))
                HUD_FillTriRight (SX - 11*HUD_SCALE(), glheight*(0.8+y) + 3.0f*HUD_SCALE(),
                                  7.0f*HUD_SCALE(), 10.0f*HUD_SCALE(),
                                  0.45f*0.95f, 0.75f*0.95f, 1.00f*0.95f, 0.95f);
            f = teamscores[i].scoreTotal;
            HUD_ScoreText (SX + 4*HUD_SCALE(), glheight*(0.8+y) + 13.0f*HUD_SCALE(),
                           f, tl, HUD_SCALE());
            y += (22.0f*HUD_SCALE())/glheight;   /* box height + 2px gap in design px */
        }
        /* r67: client-side teamlimit hack removed -- team scores now live
         * server-side in QuakeC (TeamScore_Add/TopTeamScore) and NextLevel
         * fires from CheckRules against the real teamlimit. */
    } else { // slayer (ffa) or swat
        int myrow = -1, nrows = 0, rowidx[2], ri;
        SortFrags ();
        /* r75: the two visible rows are leader + me (user: last place must
         * still show own score). Rows past the second always clipped off
         * the bottom -- 0.8 anchor + 22px pitch only fits two.
         * r118 DEFECT FIX (user: 4-player DM, I'm third -> rows were leader
         * + second, never me): this scan ran i < l where l was already
         * capped to 2 rows above, so rank 3+ left myrow == -1 and the
         * fallback picked fragsort[1]. Scan the FULL field. */
        for (i = 0; i < scoreboardlines; i++)
            if (fragsort[i] == cl.viewentity - 1)
            {
                myrow = i;
                break;
            }
        if (l > 0)
            rowidx[nrows++] = fragsort[0];
        if (l > 1)
            rowidx[nrows++] = (myrow >= 1) ? fragsort[myrow] : fragsort[1];
        for (ri = 0; ri < nrows; ri++)
        {
            k = rowidx[ri];
            s = &cl.scores[k];
            if (!s->name[0])
                continue;


            bottom = (s->colors & 15) <<4;
            bottom = ColorForMap (bottom);
            f = s->frags;
            HUD_itoa(f, num);
            /* r59d: translucent, as above. */
            {
                byte *pc = (byte *)&d_8to24table[bottom];
                float tr = pc[0]/255.0f, tg = pc[1]/255.0f, tb = pc[2]/255.0f;
                float fr = tr*0.85f, fg = tg*0.85f, fb = tb*0.85f;   /* r59e: bright fill (user: mini-overlay "bad colors and no alpha") */
                HUD_ScoreBox (SX, glheight*(0.8+y), boxw, 2.0*CHARZ*HUD_SCALE(),
                              CLAMP (new_max ((float)f/(hud_fraglimit > 0 ? (float)hud_fraglimit : new_max(cl.scores[fragsort[0]].frags, 1.0f)), 0), 0.0f, 1.0f),
                              tr, tg, tb, fr, fg, fb);
            }
            /* r75: blue caret marks MY row in deathmatch too (user). */
            if (k == cl.viewentity - 1)
                HUD_FillTriRight (SX - 11*HUD_SCALE(), glheight*(0.8+y) + 3.0f*HUD_SCALE(),
                                  7.0f*HUD_SCALE(), 10.0f*HUD_SCALE(),
                                  0.45f*0.95f, 0.75f*0.95f, 1.00f*0.95f, 0.95f);
            // draw score
            HUD_ScoreText (SX + 4*HUD_SCALE(), glheight*(0.8+y) + 13.0f*HUD_SCALE(),
                           f, hud_fraglimit, HUD_SCALE());
            y += (22.0f*HUD_SCALE())/glheight;   /* box height + 2px gap in design px */
        }
    }

    HUD_WarpLeave (warp_was);
}

void drawMedal (void)
{
    qpic_t *drawmedal = NULL;
    switch ((int)cl_killmedals.value) {
        case 1:
            drawmedal = doublek;
            break;
        case 2:
            drawmedal = triple;
            break;
        case 3:
            drawmedal = killtacular;
            break;
        case 4:
            drawmedal = killtrocity;
            break;
        default:
            return;	/* no medal queued (cl_killmedals==0) */
    }
    if (!drawmedal)
        return;		/* missing art must not crash the HUD */
    /* scaled with the sbar, per the old todo: same anchor model as the
     * health pics (fraction of free space, art scaled by HUD_SCALE) */
    /* visor: warp-aware Draw_HudPic -- same state dance (alpha==1 branch),
     * quad emitted through HUD_WarpQuad instead of the straight 4 verts */
    {
        struct PicAttr attr = getHudPicAttr (0.08, 0.5, drawmedal);
        glEnable (GL_BLEND);
        glColor4f (1,1,1,1);
        glDisable (GL_ALPHA_TEST);
        glTexEnvf (GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        HUD_WarpPic (attr.x, attr.y, attr.width, attr.height, drawmedal);
        glTexEnvf (GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_REPLACE);
        glEnable (GL_ALPHA_TEST);
        glDisable (GL_BLEND);
        glColor4f (1,1,1,1);
    }
}

/* P2a: shield bubble stays visible while the TAB leaderboard covers the
 * rest of the sbar (Sbar_DeathmatchOverlay calls this explicitly). */
void HUD_DrawShield (void) {
    int oldcanvas = currentcanvas;
    GL_SetCanvas(CANVAS_DEFAULT);
    drawHealth();
    GL_SetCanvas(oldcanvas);
}

/* r66: translucent filled disc, same fixed-function/premul approach as the
 * shield-bar trapezoids - bake opacity into rgb, alpha passed for form. */
static void HUD_FillCircle (float x, float y, float r, float cr, float cg, float cb, float a)
{
    int i;
    glDisable (GL_TEXTURE_2D);
    glDisable (GL_ALPHA_TEST);
    glEnable (GL_BLEND);
    glBegin (GL_TRIANGLE_FAN);
    glColor4f (cr, cg, cb, a);
    HUD_WarpVert (x, y);
    for (i = 0; i <= 28; i++)
    {
        float ang = (float)i * (6.28318530718f / 28.0f);
        HUD_WarpVert (x + cosf (ang) * r, y + sinf (ang) * r);
    }
    glEnd ();
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);
    glColor3f (1,1,1);
}

#define RADAR_MAXBLIPS 16
typedef struct { float px, py, born; qboolean teammate; } radar_blip_t;
static radar_blip_t radar_blips[RADAR_MAXBLIPS];
static int radar_blips_n;
static float radar_lastping = -1.0f;

static void drawRadar (void)
{
    float s = HUD_SCALE();
    float R, range, period, ph, age, al, d, scale, dx, dy;
    float rcx, rcy, ox, oy, ol, f;
    vec3_t fwd, right, up, rel;
    int me_colors, i, k, n;
    entity_t *ent;
    scoreboard_t *sc;

    if (!hud_radar.value || !deathmatch.value || cl.intermission)
        return;

    s = HUD_SCALE();
    R = 34.0f * s;   /* r66b: was 46 - disc too dominant (user) */
    rcx = 20.0f * s + R;
    rcy = (float)glheight - 20.0f * s - R;
    range = q_max (100.0f, radar_range.value);

    /* backing disc + rim (dark navy so it reads on bright sky, like the bar) */
    /* r66c: one light-blue family (0.45,0.75,1.00) everywhere, different
     * alpha strengths baked into rgb for the premul canvas (user). */
    HUD_FillCircle (rcx, rcy, R, 0.45f*0.22f, 0.75f*0.22f, 1.00f*0.22f, 0.55f);   /* r66e: +disc, closes the rim gap feel */

    /* FOV cone: screen up = view forward, +/-45 deg wedge */
    glDisable (GL_TEXTURE_2D);
    glDisable (GL_ALPHA_TEST);
    glEnable (GL_BLEND);
    glBegin (GL_TRIANGLE_FAN);
    {
        /* r66c: fan pulsed like the menu cursor (same sinf recipe) since we
         * have no sweep yet - and widened to 150 deg, "still too small" (user) */
        float pulse = 0.06f + 0.14f * (0.5f + 0.5f * sinf ((float)realtime * 2.2f));   /* r66g: way darker - 0.06..0.20 (user: still too solid) */
        glColor4f (0.45f*pulse, 0.75f*pulse, 1.00f*pulse, pulse);
    }
    HUD_WarpVert (rcx, rcy);
    for (k = 0; k <= 16; k++)
    {
        float ang = (-145.0f + (float)k * (110.0f / 16.0f)) * 0.0174532f;   /* r66e: mid -90, was tilted 10 deg left */
        HUD_WarpVert (rcx + cosf (ang) * R * 0.95f, rcy + sinf (ang) * R * 0.95f);
    }
    glEnd ();

    /* r66d: view basis + team anchor computed every frame - ally blips
     * are live now, so they can't depend on the ping block.
     * r66h: yaw-only - AngleVectors folds PITCH into fwd/right, which
     * skewed every blip (and the ping snapshots) whenever the player
     * looked up or down; a top-down radar cares only about heading. */
    {
        float yv = (float)r_refdef.viewangles[1] * 0.0174532f;
        fwd[0] = cosf (yv);   fwd[1] = sinf (yv);   fwd[2] = 0.0f;
        right[0] = sinf (yv); right[1] = -cosf (yv); right[2] = 0.0f;
    }
    me_colors = cl.scores[cl.viewentity - 1].colors;
    scale = R / range;

    /* ping: freeze foes' relative position at screen px on each ping */
    period = q_max (0.5f, radar_ping.value);
    ph = floorf ((float)realtime / period);
    if (ph != radar_lastping)
    {
        radar_lastping = ph;
        n = 0;
        for (i = 1; i <= cl.maxclients && i < cl.num_entities && n < RADAR_MAXBLIPS; i++)
        {
            ent = &cl.entities[i];
            sc = &cl.scores[i - 1];
            if (!ent->model || !*sc->name)
                continue;
            if (i == cl.viewentity)
                continue;
            if (!q_strcasecmp (ent->model->name, "progs/plyr.mdl"))
                continue;   /* corpse */
            rel[0] = ent->origin[0] - r_refdef.vieworg[0];
            rel[1] = ent->origin[1] - r_refdef.vieworg[1];
            rel[2] = 0.0f;
            d = sqrtf (rel[0]*rel[0] + rel[1]*rel[1]);
            if (d > range)
                continue;
            dx = DotProduct (rel, right);
            dy = DotProduct (rel, fwd);
            ox = dx * scale;
            oy = -dy * scale;
            ol = sqrtf (ox*ox + oy*oy);
            if (ol > R * 0.9f)    /* pin far-but-in-range blips to the rim */
            {
                f = (R * 0.9f) / ol;
                ox *= f; oy *= f;
            }
            /* r66d: teammates are always visible via the live pass below -
             * skip them here so they don't double up as fading ping blips */
            if (CL_ServerTeamplay () != 0 && (int)sc->colors == me_colors)
                continue;
            radar_blips[n].px = rcx + ox;
            radar_blips[n].py = rcy + oy;
            radar_blips[n].born = (float)realtime;
            radar_blips[n].teammate = false;
            n++;
        }
        radar_blips_n = n;
    }

    /* blips live radar_hold sec after their ping, fading out */
    al = q_max (0.2f, radar_hold.value);
    for (i = 0; i < radar_blips_n; i++)
    {
        float life = 1.0f - ((float)realtime - radar_blips[i].born) / al;
        if (life <= 0.0f)
            continue;
        if (radar_blips[i].teammate)
            HUD_FillCircle (radar_blips[i].px, radar_blips[i].py,
                            q_max (1.6f, 2.2f * s),
                            0.85f * life, 0.75f * life, 0.20f * life, life);   /* yellow ally */
        else
            HUD_FillCircle (radar_blips[i].px, radar_blips[i].py,
                            q_max (1.6f, 2.2f * s),
                            0.90f * life, 0.25f * life, 0.25f * life, life);   /* red foe */
    }

    /* r66d: allies always visible - live blips every frame, no ping gating */
    if (CL_ServerTeamplay () != 0)
    {
        for (i = 1; i <= cl.maxclients && i < cl.num_entities; i++)
        {
            ent = &cl.entities[i];
            sc = &cl.scores[i - 1];
            if (!ent->model || !*sc->name || i == cl.viewentity)
                continue;
            if (!q_strcasecmp (ent->model->name, "progs/plyr.mdl"))
                continue;
            if ((int)sc->colors != me_colors)
                continue;
            rel[0] = ent->origin[0] - r_refdef.vieworg[0];
            rel[1] = ent->origin[1] - r_refdef.vieworg[1];
            rel[2] = 0.0f;
            d = sqrtf (rel[0]*rel[0] + rel[1]*rel[1]);
            if (d > range)
                continue;
            ox = DotProduct (rel, right) * scale;
            oy = -DotProduct (rel, fwd) * scale;
            ol = sqrtf (ox*ox + oy*oy);
            if (ol > R * 0.9f)
            {
                f = (R * 0.9f) / ol;
                ox *= f; oy *= f;
            }
            al = 1.0f - 0.35f * (d / range);
            HUD_FillCircle (rcx + ox, rcy + oy, q_max (1.6f, 2.2f * s),
                            0.85f * al, 0.75f * al, 0.20f * al, al);   /* yellow ally */
        }
    }

    /* cone left the pipeline states down; restore before the markers */
    glDisable (GL_BLEND);
    glEnable (GL_ALPHA_TEST);
    glEnable (GL_TEXTURE_2D);

    /* r66c: self marker = yellow dot inside blue dot (the axis), always on
     * regardless of blips - replaces the own-player triangle (user) */
    HUD_FillCircle (rcx, rcy, 4.2f * s, 0.45f*0.55f, 0.75f*0.55f, 1.00f*0.55f, 0.85f);
    /* r185 (user: the self marker covered enemies standing next to you): the
     * pip was 2.6 units of radius -- wider than an enemy blip -- so a contact
     * right beside you disappeared under it. Half that still marks the spot. */
    HUD_FillCircle (rcx, rcy, 1.4f * s, 0.95f, 0.85f, 0.20f, 1.0f);
    glColor3f (1,1,1);

    /* rim last so it frames the content */
    HUD_DrawCircle (rcx, rcy, R, 0.45f*0.45f, 0.75f*0.45f, 1.00f*0.45f);   /* r66e: border was too harsh */
}

/* r124: Halo-style directional damage indicator. T_Damage (QuakeC) knows who
 * hit you; the client does not, so the bearing of the attacker relative to
 * your view arrives as `dmgdir <degrees>` (0 = straight ahead, + = right).
 * We fade a tapered arc of blocks on a ring around the crosshair. Cosmetic
 * only - nothing reads it back, so it cannot affect gameplay or netcode. */
static void HUD_DrawDamage (void)
{
    float age, a, r, cx, cy, scale;
    int i, n = 21;

    if (!cl.dmg_time)
        return;

    age = realtime - cl.dmg_time;
    if (age < 0 || age > 1.4f)
        return;

    a = 1.0f - age / 1.4f;      /* fade out over 1.4s */
    a *= a;                     /* snap away early, like Halo */

    scale = HUD_SCALE ();
    cx = glwidth * 0.5f;
    cy = glheight * 0.5f;
    r = 76.0f * scale;

    for (i = 0; i < n; i++)
    {
        float t = (float)i / (float)(n - 1);            /* 0..1 along the arc */
        /* Quake yaw grows COUNTER-clockwise (the mouse subtracts from it), so a
         * positive bearing means the attacker was to the LEFT. Screen x grows
         * to the right, hence the negation. */
        float ang = (-cl.dmg_bearing + (t - 0.5f) * 56.0f) * M_PI_DIV_180;
        float edge = 1.0f - fabs (t - 0.5f) * 2.0f;     /* taper both ends */
        float b = 4.0f * scale * (0.45f + 0.55f * edge);
        float x = cx + (float)sin (ang) * r;
        float y = cy - (float)cos (ang) * r;

        Draw_FillRGBA ((int)(x - b * 0.5f), (int)(y - b * 0.5f),
                       (int)b + 1, (int)b + 1,
                       0.95f, 0.25f, 0.18f, a * 0.9f);
    }
}

/* r186 (user): card stays up much longer so it can actually be read. */
#define MODE_CARD_END 5.0f

/* r185 (user): Halo-style match-start card -- the mode name and its objective,
 * the two lines Halo puts on screen when a round begins. Shown over the first
 * seconds of a map, faded in and out; hud_modecard 0 disables it.
 *
 * r189: the timer is wall clock anchored to the moment this client first sees
 * the map, not cl.time. cl.time is server map time, so joining a round that had
 * already been running meant the card never appeared at all (user report). */
static void HUD_ModeCard (void)
{
    static char card_map[MAX_QPATH];
    static double card_at;
    char name[32], obj[80];
    float s = HUD_SCALE ();
    float t;
    float fade, pw, ph, x, y, bw, ty, tsz, dsz, tadv, padx;
    int dm, tp, limit;

    if (!hud_modecard.value)
        return;

    if (!cl.worldmodel)
    {   /* left the server: arm the card for the next map */
        card_map[0] = 0;
        card_at = 0.0;
        return;
    }
    if (strcmp (card_map, cl.worldmodel->name))
    {   /* new map for this client -- start the clock now */
        strncpy (card_map, cl.worldmodel->name, sizeof (card_map) - 1);
        card_map[sizeof (card_map) - 1] = 0;
        card_at = realtime;
    }
    if (card_at <= 0.0)
        return;

    t = (float)(realtime - card_at);
    if (t < 0.0f || t > MODE_CARD_END)
        return;

    /* r192: no fade in, and a quick fade out -- the card is information, not a
     * transition. It pops on with the level and is gone in half a second. */
    if (t > MODE_CARD_END - 0.4f)
        fade = (MODE_CARD_END - t) / 0.4f;
    else
        fade = 1.0f;
    if (fade < 0.0f) fade = 0.0f;
    if (fade > 1.0f) fade = 1.0f;

    dm    = (int) CL_ServerDeathmatch ();
    tp    = (int) CL_ServerTeamplay ();
    limit = (int) CL_ServerFraglimit ();

    if (dm == DM_SWAT)
    {
        strcpy (name, tp ? "Team Swat" : "Swat");
        if (limit > 0) sprintf (obj, "First to %i frags, no shields", limit);
        else           strcpy (obj, "Most frags, no shields");
    }
    else if (tp)
    {
        strcpy (name, "Team Slayer");
        strcpy (obj, "Kill the enemy team");
    }
    else
    {
        strcpy (name, "Slayer");
        if (limit > 0) sprintf (obj, "First to %i frags", limit);
        else           strcpy (obj, "Most frags when time runs out");
    }

    /* r196: fixed 3.2:1 banner. r194/r195 fitted the box to the words, which
     * made a short objective a near-square block (user). The box is now a
     * rectangle first and the words sit in it.
     *
     * r197: the type is back to its design size and the box is derived from
     * THAT. r196 sized the type off the box instead (tsz = ph * 0.475), which
     * laid 64px type into a 136px plate -- a 1.7x jump over the size the user
     * had already accepted, hence "WHY IS IT SO BIG". The text is the constant;
     * the rectangle is what stretches around it.
     *
     * 0.41 / 1.12 / 0.37 / 0.33 are the measured cap height, line advance and
     * glyph offsets of TTF_AtlasDraw at a given request size (size is scaled by
     * size/GLFONT_BAKEPX, so it is not 1:1 px). */
    {
        float tw, ow, wmax, avail, adv, ink;

        tsz = 22.0f * s;                /* title size -- the same type as r194 */
        dsz = 20.0f * s;                /* description size */

        padx = 16.0f * s;

        adv = tsz * 1.12f;              /* title y -> description y */
        ink = adv + dsz * 0.33f + tsz * 0.37f;

        ph = ink / 0.74f;               /* r202: ink gets 74% -- 78% left the
                                         * title crowding the top bevel (user) */
        pw = ph * 3.2f;                 /* the banner ratio */

        /* a long objective widens the plate, keeping the ratio */
        avail = pw - padx * 2.0f;
        tw    = Draw_TTFWidth (name, tsz);
        ow    = Draw_TTFWidth (obj, dsz);
        wmax  = (tw > ow ? tw : ow);
        if (wmax > avail)
        {
            pw = wmax + padx * 2.0f;
            ph = pw / 3.2f;
        }

        x  = glwidth * 0.5f - pw * 0.5f;
        y  = glheight * 0.70f - ph * 0.5f;  /* r186: sits 30% up from the bottom */

        /* centre the INK box: cancel the 0.37*size upward offset */
        ty   = y + (ph - ink) * 0.5f + tsz * 0.37f + 1.5f * s;  /* r202: bias
                                                                 * the block down */
        tadv = adv;
    }

    /* r189: warp with the rest of the HUD. Draw_FillRGBA is flat, but the text
     * above it goes through TTF_AtlasDraw -> HUD_WarpQuad, so a flat plate
     * behind warped glyphs is exactly what made the card look detached and the
     * text look off-centre (user). */
    HUD_WarpFill (x, y, pw, ph, 0.13f, 0.22f, 0.48f, 0.55f*fade);

    /* r186: same bevel as the score bars -- light on the top/left, dark on the
     * bottom/right, so the card reads as a raised plate like the rest of the HUD. */
    bw = 1.0f * s;
    if (bw < 1.0f) bw = 1.0f;
    HUD_WarpFill (x, y, pw, bw, 0.59f, 0.60f, 0.66f, 0.80f*fade);
    HUD_WarpFill (x, y, bw, ph, 0.59f, 0.60f, 0.66f, 0.80f*fade);
    HUD_WarpFill (x, y + ph - bw, pw, bw, 0.03f, 0.03f, 0.07f, 0.80f*fade);
    HUD_WarpFill (x + pw - bw, y, bw, ph, 0.03f, 0.03f, 0.07f, 0.80f*fade);

    /* r194: neutral accent. The light blue read as a second colour against the
     * white type, not as part of the plate (user). */
    HUD_WarpFill (x, y, 3*s, ph,
                  1.00f, 1.00f, 1.00f, 0.60f*fade);
    Draw_TTFString ((int)(x + padx), (int)ty, name,
                    1.0f, 1.0f, 1.0f, fade, tsz);
    Draw_TTFString ((int)(x + padx), (int)(ty + tadv), obj,
                    0.76f, 0.78f, 0.82f, fade, dsz);
}

/* r234/r235 (#17): sniper scope overlay. QC's Draw_Scope (weapons.qc) already
 * stuffcmds cl_scope 1/0 around every zoom and hides the viewmodel, so the
 * engine only has to draw.
 *
 * r235 (user, Halo reference shot): the lens is a wide rounded rectangle and
 * the field OUTSIDE it stays visible, dimmed -- not the 2022 opaque ellipse.
 * gfx/hud/scope_frame.png is the generated sheet (tools/gen_scope_frame.py):
 * 480x272 RGBA, alpha 0 inside the lens, 0.57 dark navy outside, light rim.
 * Drawing it needs real alpha blending, which the HUD canvas only has for
 * premultiplied textures, and alpha test must be off or the 0.57 field would
 * be discarded. Falls back to the old gfx/CH/scope.lmp if the PNG is absent.
 *
 * Drawn before HUD_WarpEnter: the lens rim is a fixed screen-space frame, not
 * a visor-warped widget. */
/* one rounded-corner arc of the scope rim, as a thin triangle strip; caller
 * owns the GL colour/blend state (screen space, y down, angles in degrees) */
static void HUD_ScopeRimArc (float cx, float cy, float r, float t,
                             float a0, float a1, int seg)
{
    int i;
    glBegin (GL_TRIANGLE_STRIP);
    for (i = 0; i <= seg; i++)
    {
        float ang = (a0 + (a1 - a0) * (float)i / (float)seg) * (float)M_PI / 180.0f;
        float co = cosf (ang), si = sinf (ang);
        glVertex2f (cx + (r - t * 0.5f) * co, cy + (r - t * 0.5f) * si);
        glVertex2f (cx + (r + t * 0.5f) * co, cy + (r + t * 0.5f) * si);
    }
    glEnd ();
}

static void HUD_DrawScope (void)
{
    extern cvar_t r_zoom;
    extern qboolean premul_hud;
    static qpic_t *pic_rect, *pic_circle;
    static qboolean scope_tried, scope_soft;
    qboolean circle;
    float s, lx0, lx1, ly0, ly1, cx, cy, rad, t, ca, cr, cg, cb, lw;
    char label[8];

    if (!cl_scope.value)
        return;

    /* r236 (user): the magnum gets the same treatment with a circular lens.
     * IT_SHOTGUN is this fork's pistol slot (see getWeaponName). */
    circle = ((int)cl.stats[STAT_ACTIVEWEAPON] == IT_SHOTGUN);

    if (!scope_tried)
    {
        scope_tried = true;
        if (COM_FileExists ("gfx/HUD/scope_frame.png", NULL))
        {
            pic_rect = Draw_CachePic ("gfx/HUD/scope_frame.png");
            scope_soft = true;
            if (COM_FileExists ("gfx/HUD/scope_frame_circle.png", NULL))
                pic_circle = Draw_CachePic ("gfx/HUD/scope_frame_circle.png");
        }
        else
            pic_rect = Draw_CachePic ("gfx/ch/scope.lmp");
    }
    if (!pic_rect)
        return;
    if (!scope_soft || !pic_circle)
        circle = false;     /* missing art -> rectangular lens, never a mix */

    s = (float)glheight / 272.0f;   /* authoring frame -> screen */

    /* lens geometry, in fractions of the generated sheet; keep in sync with
     * tools/gen_scope_frame.py (HW/HH/RADIUS/CIRCLE_R) */
    lx0 = 0.225f * glwidth;
    lx1 = 0.775f * glwidth;
    ly0 = 0.2096f * glheight;
    ly1 = 0.7904f * glheight;
    cx = 0.5f * glwidth;
    cy = 0.5f * glheight;
    rad = (circle ? 82.0f : 9.0f) * s;

    if (scope_soft)
    {
        glEnable (GL_BLEND);
        glBlendFunc (premul_hud ? GL_ONE : GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable (GL_ALPHA_TEST);
        glColor4f (1, 1, 1, 1);
    }

    /* stretch to the viewport: 480x272 is the Vita frame and the same 1.765
     * aspect as every window we ship, so the stretch is invisible. Only the
     * soft dim field lives in the sheet -- it is flat colour, so upscaling it
     * to a 1280x720 (or Retina) framebuffer costs nothing. */
    Draw_StretchPic (0, 0, circle ? pic_circle : pic_rect, glwidth, glheight);

    if (scope_soft)
    {
        /* The rim is vector, not texture: at 1280x720 the sheet would be
         * upscaled 2.7x and the border would be a fat blur. Premultiplied
         * blend (GL_ONE, GL_ONE_MINUS_SRC_ALPHA) -> rgb carries the alpha. */
        t = q_max (1.0f, 1.15f * s);
        ca = 0.88f;
        cr = 198.0f/255.0f * ca; cg = 218.0f/255.0f * ca; cb = 242.0f/255.0f * ca;

        glDisable (GL_TEXTURE_2D);
        glColor4f (cr, cg, cb, ca);

        if (circle)
            HUD_ScopeRimArc (cx, cy, 82.0f * s, t, 0.0f, 360.0f, 64);
        else
        {
            glBegin (GL_QUADS);
            /* top, bottom, left, right straight runs */
            glVertex2f (lx0 + rad, ly0 - t*0.5f); glVertex2f (lx1 - rad, ly0 - t*0.5f);
            glVertex2f (lx1 - rad, ly0 + t*0.5f); glVertex2f (lx0 + rad, ly0 + t*0.5f);
            glVertex2f (lx0 + rad, ly1 - t*0.5f); glVertex2f (lx1 - rad, ly1 - t*0.5f);
            glVertex2f (lx1 - rad, ly1 + t*0.5f); glVertex2f (lx0 + rad, ly1 + t*0.5f);
            glVertex2f (lx0 - t*0.5f, ly0 + rad); glVertex2f (lx0 + t*0.5f, ly0 + rad);
            glVertex2f (lx0 + t*0.5f, ly1 - rad); glVertex2f (lx0 - t*0.5f, ly1 - rad);
            glVertex2f (lx1 - t*0.5f, ly0 + rad); glVertex2f (lx1 + t*0.5f, ly0 + rad);
            glVertex2f (lx1 + t*0.5f, ly1 - rad); glVertex2f (lx1 - t*0.5f, ly1 - rad);
            glEnd ();

            HUD_ScopeRimArc (lx0 + rad, ly0 + rad, rad, t, 180.0f, 270.0f, 10);
            HUD_ScopeRimArc (lx1 - rad, ly0 + rad, rad, t, 270.0f, 360.0f, 10);
            HUD_ScopeRimArc (lx1 - rad, ly1 - rad, rad, t,   0.0f,  90.0f, 10);
            HUD_ScopeRimArc (lx0 + rad, ly1 - rad, rad, t,  90.0f, 180.0f, 10);
        }

        glColor3f (1, 1, 1);
        glEnable (GL_TEXTURE_2D);
        glDisable (GL_BLEND);
        glEnable (GL_ALPHA_TEST);
    }

    if (!scope_soft)
    {
        /* legacy opaque art: repaint its baked "x2" swatch (mask area, clear
         * of the lens rim) so only the live readout shows */
        Draw_FillRGBA ((int)(316.0f * s), (int)(197.0f * s),
                       (int)(28.0f * s), (int)(20.0f * s),
                       39.0f/255.0f, 39.0f/255.0f, 51.0f/255.0f, 1.0f);
    }

    /* live magnification inside the lens, bottom-right (H2A placement) */
    q_snprintf (label, sizeof (label), r_zoom.value >= 5.0f ? "6x" : "2x");
    lw = Draw_TTFWidth (label, 9.0f * s);
    if (circle)
        Draw_TTFString ((int)(cx + 0.45f * rad - lw), (int)(cy + 0.33f * rad),
                        label, 198/255.0f, 218/255.0f, 242/255.0f, 1.0f, 9.0f * s);
    else
        Draw_TTFString ((int)(lx1 - lw - 10.0f * s), (int)(ly1 - 18.0f * s),
                        label, 198/255.0f, 218/255.0f, 242/255.0f, 1.0f, 9.0f * s);
}

void HUD_Draw (void) {
    int oldcanvas = currentcanvas;
    if (key_dest != key_game)   /* P2a: HUD hides for pause/menus/console */
        return;
    if (sb_showscores)          /* r73: crosshair/nameplates/radar/weapon panel
                                 * hide under the leaderboard too (Halo) */
        return;
    if ((int)cl.stats[STAT_HEALTH] <= 0)   /* r95b: whole HUD hidden while dead (user) */
        return;
    if (hud_mapshot.value || hide_hud.value)  /* r83: master switch for map-photo capture;
                                 * hide_hud (Graphics tab) rides the same gate
                                 * without the photo-mode side effects */
        return;
    GL_SetCanvas(CANVAS_DEFAULT);
    HUD_DrawScope();    /* r234 (#17): full-screen lens mask while scoped */
    if (cl_scope.value)
    {   /* r241 (user: "the zoom doesnt hide the rest of the HUD"): while the
         * scope is up the lens replaces the whole HUD -- health, ammo, radar
         * and nameplates all go, like the reference shots.
         * r249 (user: "when I zoom now, I lose teh hud crosshair, which should
         * be kept in the zoom"): the aim point stays. Everything else still
         * goes, so this is the one widget drawn through the scope. */
        drawCrosshair();
        GL_SetCanvas(oldcanvas);
        return;
    }
    /* visor: the dome is on for exactly this call tree; everything that
     * draws outside a warp window (menus, console, leaderboard shield,
     * perf overlay) sees the identity path. */
    qboolean warp_was = HUD_WarpEnter ();
    drawHealth();
    drawWeapon();
    drawGrenades();
    drawMedal();
    drawCrosshair();
    HUD_DrawDamage();   /* r124: directional damage arc */
    drawNameplates();
    drawRadar();   /* r66 Tracker-0 */
    drawPickupWeapon();
    HUD_ModeCard();   /* r185: match-start gamemode/objective card */
    HUD_WarpLeave (warp_was);
//    if (!*cl.scores[1].name) {
//        Draw_ColoredStringScale(0, glheight-(8*0.8f*HUD_SCALE()), "Its too quiet, Chief! Add bots to get started.", 1,1,1,1,0.8f*HUD_SCALE());
//    }
//    if (deathmatch.value == DM_SLAYER || deathmatch.value == DM_SWAT)
//        MiniDeathmatchOverlay ();
    GL_SetCanvas(oldcanvas);
}

extern cvar_t	host_maxfps;	// host.c (mode 2 fps ceiling; not in quakedef.h)

// perf B7 mode 2 - r_perfhud 2: scene load vs fps over the same 3s window.
// Columns stack wpoly (blue) + epoly (orange) per 50ms sample; overlay lines:
// purple = live dlights processed (post-cull; counts in classic AND flashblend
// modes), teal = particles drawn (each line scaled to its own 3s max - shape
// only), lime = fps implied by the displayed frame time against host_maxfps. Explains a dip without turning on r_speeds, whose
// per-frame glFinish alone costs Vita ~40fps. Integer text only (Vita printf).
static void HUD_DrawPerfPolys (void) {
    static double pres[60];
    static int wp[60], ep[60], el[60], pa[60], bx[60], ev[60];
    int oldcanvas = currentcanvas;
    float s, sz, fpsmax;
    int i, x, y, gy, gh, gw, j, n, cur, winmax, scale;

    s = HUD_SCALE();
    sz = 11.0f * s;
    x = (int)(6 * s);
    y = (int)(14 * s);

    GL_SetCanvas(CANVAS_DEFAULT);

    n = Perf_PolyWindow(PERF_C_WPOLY, wp, 60);
    Perf_PolyWindow(PERF_C_EPOLY, ep, 60);
    Perf_PolyWindow(PERF_C_ELIGHT, el, 60);
    Perf_PolyWindow(PERF_C_PARTS, pa, 60);
    Perf_PolyWindow(PERF_C_PASS, bx, 60);
    Perf_PolyWindow(PERF_C_EENTS, ev, 60);
    Perf_PresentWindow(pres, 60);

    Draw_FillRGBA(x - (int)(4 * s), y - (int)(13 * s), (int)(340 * s),
                  (int)(7 * (sz + 3 * s) + 81 * s),
                  20 / 255.0f, 25 / 255.0f, 44 / 255.0f, 0.85f);

    Draw_FillRGBA(x, y - (int)(9 * s), (int)(10 * s), (int)(10 * s),
                  0.60f, 0.95f, 0.35f, 0.95f);       /* lime chip = fps line */
    Draw_TTFString(x + (int)(14 * s), y, va("FPS %3i.%01i", (int)perf_fps, ((int)(perf_fps * 10.0f)) % 10),
                   1.0f, 1.0f, 1.0f, 0.9f, sz);
    Draw_TTFString(x + (int)(168 * s), y, "frames per second", 0.62f, 0.66f, 0.72f, 0.8f, 8.0f * s);
    y += (int)(sz + 3 * s);

    for (i = 0; i < 6; i++) {         /* WPOLY EPOLY ELIGHT PARTS PASS EENTS rows */
        static const float rcol[6][3] = {
            {0.35f, 0.61f, 1.00f}, {1.00f, 0.71f, 0.30f},
            {0.78f, 0.49f, 1.00f}, {0.21f, 0.82f, 0.63f},
            {0.85f, 0.88f, 0.92f}, {0.55f, 0.60f, 0.70f}
        };
        static const char *const rname[6] = {
            "WPOLY", "EPOLY", "ELIGHT", "PARTS", "PASS", "EENTS"
        };
        static const char *const rdef[6] = {
            "world polygons", "entity polygons",
            "lights in view", "particles drawn",
            "draw batches", "visible entities"
        };
        const int *buf = (i == 0) ? wp : (i == 1) ? ep :
            (i == 2) ? el : (i == 3) ? pa : (i == 4) ? bx : ev;
        cur = 0;
        winmax = 0;
        for (j = 0; j < n; j++)
            if (buf[j] > winmax) winmax = buf[j];
        for (j = (n > 5) ? n - 5 : 0; j < n; j++)   /* last ~250ms */
            if (buf[j] > cur) cur = buf[j];
        Draw_FillRGBA(x, y - (int)(9 * s), (int)(10 * s), (int)(10 * s),
                      rcol[i][0], rcol[i][1], rcol[i][2], 0.95f);
        Draw_TTFString(x + (int)(14 * s), y, rname[i],
                       rcol[i][0], rcol[i][1], rcol[i][2], 0.9f, sz);
        Draw_TTFString(x + (int)(76 * s), y, va("%6i / %6i", cur, winmax),
                       0.9f, 0.92f, 0.95f, 0.9f, sz);
        Draw_TTFString(x + (int)(168 * s), y, rdef[i], 0.62f, 0.66f, 0.72f, 0.8f, 8.0f * s);
        y += (int)(sz + 3 * s);
    }

    gy = y + (int)(2 * s);
    gh = (int)(44 * s);
    gw = (int)(330 * s);

    scale = 1000;                                     /* 1k polys floor */
    for (j = 0; j < n; j++)
        if (wp[j] + ep[j] > scale)
            scale = wp[j] + ep[j];
    scale += scale / 10;                              /* 10% headroom */

    for (j = 0; j < n; j++) {                         /* stacked poly columns */
        int px = x + (int)((double)j * gw / 60.0);
        int bw = (int)((double)gw / 60.0) - (int)(1 * s);
        int h1 = (int)((double)wp[j] * gh / scale + 0.5);
        int h2 = (int)((double)(wp[j] + ep[j]) * gh / scale + 0.5);
        if (bw < 1) bw = 1;
        if (h1 > gh) h1 = gh;
        if (h2 > gh) h2 = gh;
        if (h2 > h1)
            Draw_FillRGBA(px, gy + gh - h2, bw, h2 - h1, 1.00f, 0.71f, 0.30f, 0.9f);
        if (h1)
            Draw_FillRGBA(px, gy + gh - h1, bw, h1, 0.35f, 0.61f, 1.00f, 0.9f);
    }

    /* live-dlight (purple) + particle (teal) + draw-batch (white) overlays,
     * each on its own 0..3s-max axis - cross-series height compare is
     * meaningless; rows above carry the exact numbers. Drawn under the
     * fps line. EENTS is deliberately row-only: a count, not a cost. */
    for (i = 0; i < 3; i++) {
        static const float lcol[3][3] = {
            {0.78f, 0.49f, 1.00f}, {0.21f, 0.82f, 0.63f}, {0.85f, 0.88f, 0.92f}
        };
        const int *buf = (i == 0) ? el : (i == 1) ? pa : bx;
        int lmax = (i == 0) ? 8 : (i == 1) ? 256 : 128, fa, fb, ax, bx2, ay, by;
        for (j = 0; j < n; j++)
            if (buf[j] > lmax) lmax = buf[j];
        lmax += lmax / 10;
        for (j = 1; j < n; j++) {
            fa = buf[j - 1];
            fb = buf[j];
            ax = x + (int)((double)(j - 1) * gw / 60.0);
            bx2 = x + (int)((double)j * gw / 60.0);
            ay = gy + gh - (int)((double)fa * gh / lmax + 0.5);
            by = gy + gh - (int)((double)fb * gh / lmax + 0.5);
            if (ay < by)
                Draw_FillRGBA(ax, ay, bx2 - ax + 1, by - ay + (int)(1 * s) + 1,
                              lcol[i][0], lcol[i][1], lcol[i][2], 0.8f);
            else
                Draw_FillRGBA(ax, by, bx2 - ax + 1, ay - by + (int)(1 * s) + 1,
                              lcol[i][0], lcol[i][1], lcol[i][2], 0.8f);
        }
    }

    fpsmax = host_maxfps.value;                       /* fps line: 0..ceiling */
    if (fpsmax < 30.0f)
        fpsmax = 30.0f;
    for (j = 1; j < n; j++) {
        double fa = (pres[j - 1] > 0.0) ? 1000000.0 / pres[j - 1] : 0.0;
        double fb = (pres[j] > 0.0) ? 1000000.0 / pres[j] : 0.0;
        int ax, bx2, ay, by;
        if (!fa || !fb)
            continue;
        if (fa > fpsmax) fa = fpsmax;
        if (fb > fpsmax) fb = fpsmax;
        ax = x + (int)((double)(j - 1) * gw / 60.0);
        bx2 = x + (int)((double)j * gw / 60.0);
        ay = gy + gh - (int)(fa * gh / (double)fpsmax + 0.5);
        by = gy + gh - (int)(fb * gh / (double)fpsmax + 0.5);
        if (ay < by)
            Draw_FillRGBA(ax, ay, bx2 - ax + 1, by - ay + (int)(1 * s) + 1,
                          0.60f, 0.95f, 0.35f, 0.9f);
        else
            Draw_FillRGBA(ax, by, bx2 - ax + 1, ay - by + (int)(1 * s) + 1,
                          0.60f, 0.95f, 0.35f, 0.9f);
    }

    {   /* r118: same half-cap/cap guides mode 1 has (user) */
        int gi;
        for (gi = 1; gi <= 2; gi++) {
            double f = fpsmax * (gi == 1 ? 0.5 : 1.0);
            int yy = gy + gh - (int)(f / fpsmax * (double)gh + 0.5);
            Draw_FillRGBA(x, yy, gw, 1, 0.60f, 0.95f, 0.35f, 0.18f);
            Draw_TTFString(x + gw - (int)(34 * s), yy - (int)(1 * s),
                           va("%i fps", (int)f), 0.60f, 0.95f, 0.35f, 0.55f, 8.0f * s);
        }
    }

    Draw_FillRGBA(x, gy + gh, gw, 1, 0.8f, 0.85f, 0.9f, 0.5f);   /* baseline */
    Draw_TTFString(x + gw - (int)(70 * s), gy - (int)(2 * s), va("%3i fps top", (int)fpsmax),
                   0.60f, 0.95f, 0.35f, 0.9f, 8.0f * s);
    Draw_TTFString(x + (int)(2 * s), gy + gh + (int)(10 * s),
                   "rows: recent / 3s max  lines: shape vs own max",
                   0.62f, 0.66f, 0.72f, 0.8f, 8.0f * s);
}

// perf B1 - r_perfhud overlay. Drawn from SCR_UpdateScreen (not HUD_Draw) so
// it stays visible while dead / on scores - it is a dev tool. Hidden for
// hud_mapshot (clean thumbnails). Text rows: recent = max of last ~250ms,
// window = max over the 3s chart; one stacked frame-time chart below.
void HUD_DrawPerf (void) {
    static double s_qc[60], s_wld[60], s_ent[60], s_prt[60], s_tot[60], s_pres[60];
    static const float col[4][3] = {
        {0.35f, 0.61f, 1.00f},   /* QC  blue */
        {0.21f, 0.82f, 0.63f},   /* WLD teal */
        {1.00f, 0.71f, 0.30f},   /* ENT orange */
        {0.78f, 0.49f, 1.00f}    /* PRT purple */
    };
    int oldcanvas = currentcanvas;
    float s, sz;
    int i, x, y, gy, gh, gw, j, k, n;
    double scale, st, tot;

    if (hud_fps.value >= 2 && !r_perfhud.value && !hud_mapshot.value)  /* r122: 2 = new chip, 1 = native counter */
    {   /* graphics tab "Show FPS": just the number, no chart panel.
         * perf_fps itself is kept ticking by Perf_FpsUpdate (host.c).
         * Chip width is measured from the text so it hugs the number. */
        const char *txt;
        int tx, ty, bw, tw, th, ping = 0;
        s = HUD_SCALE();
        sz = 11.0f * s;
        GL_SetCanvas(CANVAS_DEFAULT);

        /* r124: round-trip ping in ms, under the frame rate. Only meaningful
         * while connected to a server; a local listen server stays at 0 until
         * the first "Client ping times:" reply arrives. */
        if (cls.state == ca_connected && cl.viewentity > 0)
        {
            ping = cl.scores[cl.viewentity - 1].ping;
            if (ping < 0)
                ping = 0;
        }

        txt = va("FPS %3i.%01i", (int)perf_fps, ((int)(perf_fps * 10.0f)) % 10);
        tw = (int)Draw_TTFWidth(txt, sz);
        if (ping > 0)
        {
            int pw = (int)Draw_TTFWidth(va("%i ms", ping), sz * 0.8f);
            if (pw > tw)
                tw = pw;
        }
        bw = tw + (int)(12 * s);            /* 6px breathing room each side */
        th = (int)(sz + 8 * s);
        if (ping > 0)
            th += (int)(sz * 0.8f + 3 * s);
        tx = glwidth - bw - (int)(3 * s);   /* top right (user 2026-11-18) */
        ty = (int)(4 * s);
        Draw_FillRGBA(tx, ty, bw, th,
                      20 / 255.0f, 25 / 255.0f, 44 / 255.0f, 0.55f);
        /* y is the glyph baseline (TTF_AtlasDraw adds ch->yoff*sc), so sit
         * it on a line that centres the caps inside the band, not at ty. */
        Draw_TTFString(tx + (int)(6 * s), ty + (int)(0.75f * sz) + (int)(4 * s),
                       txt, 0.60f, 0.95f, 0.35f, 0.95f, sz);
        if (ping > 0)
            Draw_TTFString(tx + (int)(6 * s),
                           ty + (int)(0.75f * sz) + (int)(4 * s)
                              + (int)(sz * 0.8f + 3 * s),
                           va("%i ms", ping), 0.75f, 0.82f, 0.92f, 0.85f,
                           sz * 0.8f);
    }

    if (!r_perfhud.value || hud_mapshot.value) {
        GL_SetCanvas(oldcanvas);
        return;
    }

    if (r_perfhud.value >= 2) {           /* mode 2: polys vs fps over time */
        HUD_DrawPerfPolys ();
        GL_SetCanvas(oldcanvas);
        return;
    }

    s = HUD_SCALE();
    sz = 11.0f * s;
    x = (int)(6 * s);
    y = (int)(14 * s);

    GL_SetCanvas(CANVAS_DEFAULT);

    n = Perf_RingWindow(PERF_TOTAL, s_tot, 60);   /* 50ms samples, old->new */
    Perf_RingWindow(PERF_QC,  s_qc,  60);
    Perf_RingWindow(PERF_WLD, s_wld, 60);
    Perf_RingWindow(PERF_ENT, s_ent, 60);
    Perf_RingWindow(PERF_PRT, s_prt, 60);
    Perf_PresentWindow(s_pres, 60);            /* displayed us per window */

    Draw_FillRGBA(x - (int)(4 * s), y - (int)(13 * s), (int)(340 * s),
                  (int)(6 * (sz + 3 * s) + 67 * s),
                  20 / 255.0f, 25 / 255.0f, 44 / 255.0f, 0.85f);

    Draw_FillRGBA(x, y - (int)(9 * s), (int)(10 * s), (int)(10 * s),
                  0.60f, 0.95f, 0.35f, 0.95f);   /* lime chip = displayed line */
    Draw_TTFString(x + (int)(14 * s), y, va("FPS %3i.%01i", (int)perf_fps, ((int)(perf_fps * 10.0f)) % 10),
                   1.0f, 1.0f, 1.0f, 0.9f, sz);
    y += (int)(sz + 3 * s);

    for (i = 0; i < PERF_N; i++) {
        double *buf = (i == PERF_QC) ? s_qc : (i == PERF_WLD) ? s_wld :
                      (i == PERF_ENT) ? s_ent : (i == PERF_PRT) ? s_prt : s_tot;
        double cur = 0, winmax = 0;
        int cur_c, max_c;
        float r = 1.0f, g = 1.0f, b = 1.0f;

        for (j = 0; j < n; j++)
            if (buf[j] > winmax)
                winmax = buf[j];
        for (j = (n > 5) ? n - 5 : 0; j < n; j++)   /* last ~250ms */
            if (buf[j] > cur)
                cur = buf[j];

        if (i < 4) { r = col[i][0]; g = col[i][1]; b = col[i][2]; }
        else { r = 0.55f; g = 0.60f; b = 0.70f; }             /* TOTAL = chart backdrop grey */
        if (cur > 16666.0) { r = 0.95f; g = 0.35f; b = 0.30f; }  /* over Vita 60fps budget */

        cur_c = (int)(cur * 0.1 + 0.5);          /* integer centiseconds: */
        max_c = (int)(winmax * 0.1 + 0.5);       /* Vita printf has no float */
        Draw_FillRGBA(x, y - (int)(9 * s), (int)(10 * s), (int)(10 * s),
                      r, g, b, 0.95f);           /* color chip = graph segment */
        Draw_TTFString(x + (int)(14 * s), y, perf_names[i], r, g, b, 0.9f, sz);
        Draw_TTFString(x + (int)(54 * s), y, va("%4i.%02i / %4i.%02i ms",
                       cur_c / 100, cur_c % 100, max_c / 100, max_c % 100),
                       0.9f, 0.92f, 0.95f, 0.9f, sz);

        y += (int)(sz + 3 * s);
    }

    /* frame-time chart: 60 x 50ms columns, buckets stacked inside TOTAL,
     * red top line = 3s max (scale headroom 10%), grey gap = unmeasured */
    gy = y + (int)(2 * s);
    gh = (int)(44 * s);
    gw = (int)(330 * s);
    scale = 1000.0;                               /* 1ms floor */
    for (j = 0; j < n; j++) {
        if (s_tot[j] > scale)
            scale = s_tot[j];
        if (s_pres[j] > scale)
            scale = s_pres[j];                 /* line must fit in the chart */
    }
    scale *= 1.10;

    for (j = 0; j < n; j++) {
        int px = x + (int)((double)j * gw / 60.0);
        int bw = (int)((double)gw / 60.0) - (int)(1 * s);
        int total_h, prev, top;

        if (bw < 1)
            bw = 1;
        tot = s_tot[j];
        total_h = (int)(tot / scale * (double)gh + 0.5);
        Draw_FillRGBA(px, gy + gh - total_h, bw, total_h,
                      0.55f, 0.60f, 0.70f, 0.35f);   /* TOTAL backdrop */
        st = 0;
        for (k = 0; k < 4; k++) {
            double v = (k == 0) ? s_qc[j] : (k == 1) ? s_wld[j] :
                       (k == 2) ? s_ent[j] : s_prt[j];
            if (st + v > tot)
                v = tot - st;                        /* keep stack inside TOTAL */
            if (v < 0)
                v = 0;
            prev = (int)(st / scale * (double)gh + 0.5);
            top  = (int)((st + v) / scale * (double)gh + 0.5);
            if (top > prev)
                Draw_FillRGBA(px, gy + gh - top, bw, top - prev,
                              col[k][0], col[k][1], col[k][2], 0.9f);
            st += v;
        }
    }

    /* fps line (lime) on its OWN axis (user 2026-11-18): on the ms scale a
     * bucket spike buried it at the floor, so a steady 60fps read as a flat
     * line along the bottom. fps 0..host_maxfps maps bottom..top; faint
     * guides + right-margin labels mark half-cap and cap. */
    {
        double fpsmax = host_maxfps.value;
        if (fpsmax < 30)
            fpsmax = 30;
        for (j = 1; j < n; j++) {
            double a2 = s_pres[j - 1], b2 = s_pres[j];
            double fa, fb;
            int    ax, ay, bx2, by, top, hgt;

            if (a2 <= 0.0 || b2 <= 0.0)
                continue;
            fa = 1000000.0 / a2;
            fb = 1000000.0 / b2;
            if (fa > fpsmax) fa = fpsmax;
            if (fb > fpsmax) fb = fpsmax;
            ax = x + (int)((double)(j - 1) * gw / 60.0);
            bx2 = x + (int)((double)j * gw / 60.0);
            ay = gy + gh - (int)(fa / fpsmax * (double)gh + 0.5);
            by = gy + gh - (int)(fb / fpsmax * (double)gh + 0.5);
            top = (ay < by) ? ay : by;
            hgt = ((ay < by) ? by - ay : ay - by) + (int)(1 * s) + 1;
            Draw_FillRGBA(ax, top, bx2 - ax + 1, hgt, 0.60f, 0.95f, 0.35f, 0.9f);
        }
        for (i = 1; i <= 2; i++) {
            double f = fpsmax * (i == 1 ? 0.5 : 1.0);
            int yy = gy + gh - (int)(f / fpsmax * (double)gh + 0.5);
            Draw_FillRGBA(x, yy, gw, 1, 0.60f, 0.95f, 0.35f, 0.18f);
            Draw_TTFString(x + gw - (int)(30 * s), yy - (int)(1 * s),
                           va("%i fps", (int)f), 0.60f, 0.95f, 0.35f, 0.55f, 8.0f * s);
        }
    }

    Draw_FillRGBA(x, gy + gh, gw, 1, 0.8f, 0.85f, 0.9f, 0.5f);              /* baseline */

    GL_SetCanvas(oldcanvas);
}
