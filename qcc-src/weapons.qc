/*
*/
vector  puff_org;
void (entity targ, entity inflictor, entity attacker, float damage, INTEGER mod) T_Damage;
void () player_run;
void(entity inflictor, entity attacker, float damage, float radius, entity ignore, INTEGER mod) T_RadiusDamage;
void(entity inflictor, entity attacker, float damage, float radius, entity ignore, INTEGER mod) T_RadiusFullDamage;
void(vector org, float damage) SpawnBlood;
void() SuperDamageSound;
void () player_reload1;
void () player_stand1;
void (entity client) pre_player_pull;
void() Setup_Gametype;
void(entity client) Update_Slowmo;
void(entity client) Slowmo;
void(entity client, float howmuch) Add_Slowmo;
// called by worldspawn
void() W_Precache =
{
	precache_model ("progs/pod.mdl");
    precache_model ("progs/g_ghost.mdl");
    precache_model ("progs/g_warthog.mdl");
    precache_model ("progs/banshee.mdl");
	precache_sound ("weapons/r_exp3.wav"); 		 // new rocket explosion
	precache_sound ("weapons/rocket1i.wav");        // spike gun
	precache_sound ("weapons/uzi.wav");  		// Uzi
	precache_sound ("weapons/sgun1.wav"); 		 //RL
	precache_sound ("weapons/pistol.wav"); 		// player shotgun
	precache_sound ("weapons/grenade.wav"); 		// grenade launcher
	precache_sound ("weapons/bounce.wav");   		// grenade bounce
	precache_sound ("weapons/sniper.wav"); 		// sniperrifle
	precache_sound ("weapons/shottie.wav"); 		// shottie
	precache_sound ("weapons/needler.wav"); 		// needler 
	precache_sound ("weapons/ar1.wav"); 		//Sound effects for asault rifle
	precache_sound ("weapons/br_fire.wav");		// r212: Battle Rifle
	//precache_model ("GFX/s_fblood.spr");		//Flood blood	
	precache_model ("progs/PL_BULL.spr");
	precache_model ("sprites/s_smoke2.spr");
	precache_sound ("weapons/bigneedler.wav");
	precache_model ("progs/needler_dust.spr");
	precache_model ("progs/plasma_glow.spr");
	precache_model ("progs/plasma.mdl");
	precache_model ("progs/plasma.spr");	// r290: the bolt is a sprite now
	precache_model ("progs/plasma_blue.spr");	// r292: the rifle's bolt
	precache_sound ("weapons/ppist.wav");	
	precache_sound ("weapons/grenpick.wav");


	//Voice announcer
	precache_sound ("slayer.wav");
    precache_sound ("gameover.wav");
	// Solitude precaches
	
	// Weapons (first-person)
	precache_model ("progs/v_shotgun.mdl");
	precache_model ("progs/v_rocket.mdl");
	precache_model ("progs/v_uzi.mdl");
	precache_model ("progs/v_sniper.mdl");
	precache_model ("progs/v_plpist.mdl");
	precache_model ("progs/v_needle.mdl");
	precache_model ("progs/v_plrifle.mdl");
	precache_model ("progs/v_nail.mdl");
	precache_model ("progs/v_skull.mdl");
	precache_model ("progs/v_br.mdl");	// r212: Battle Rifle viewmodel
	
	// Weapons sounds
	//Reload
	precache_sound ("weapons/reload/pistol.wav");
	precache_sound ("weapons/reload/needler.wav");
	precache_sound ("weapons/reload/ar.wav"); 
	precache_sound ("weapons/reload/sniper.wav");	
	precache_sound ("weapons/reload/uzi.wav"); 
	precache_sound ("weapons/reload/rocket.wav");
	precache_sound ("weapons/reload/shottie.wav"); // reload sounds
	// weapon drop sounds
    precache_sound ("weapons/w_drop1.wav");
    precache_sound ("weapons/w_drop2.wav");
    precache_sound ("weapons/w_drop3.wav");
	//melee
	precache_sound ("weapons/melee/needler.wav");
	precache_sound ("weapons/melee/pistol.wav");
	
	// Grenades
	precache_model ("progs/fraggren.mdl");
	precache_model ("progs/plasgren.mdl");
	precache_model ("sprites/s_plasma4.spr");
	precache_model ("sprites/plasma3.spr");
    precache_model ("sprites/plasma_explosion.spr");
	precache_sound ("weapons/plasma_blow.wav");
	precache_sound ("weapons/plasma_throw.wav");
	precache_sound ("weapons/plasma_charge.wav");	// r247: charge-up whine
	precache_sound ("weapons/plasma_vent.wav");	// r250: overheat vent hiss
	precache_sound ("weapons/pbounce.wav");
	precache_model ("progs/s_smoke1.spr");		// Smoke from explosion

	
	// Dropped weapons
	precache_model ("progs/g_shot.mdl");
	precache_model ("progs/g_pistol.mdl");
	precache_model ("progs/g_nail.mdl");
	precache_model ("progs/g_uzi.mdl");
	precache_model ("progs/g_rocket.mdl");
	precache_model ("progs/g_sniper.mdl");
	precache_model ("progs/g_needler.mdl");
	precache_model ("progs/g_plpist.mdl");	
	precache_model ("progs/g_skull.mdl");
	precache_model ("progs/bullet.mdl");
	
	
	// projectiles
	precache_model ("progs/sniperbullet.mdl");		
	precache_model ("progs/needproy.mdl");		// Needler Projectile
	precache_model ("progs/Bigneedproy.mdl");		// Needler Projectile
	precache_model ("progs/needpro2.mdl");		// Embedded needle
	precache_model ("sprites/muzzleflash.spr");
	precache_model ("sprites/muzzleflash1.spr");  //ar original flash
	precache_model ("sprites/muzzleflash2.spr");
	precache_model ("sprites/pistolmuzzleflash.spr");
	precache_model ("sprites/muzzleN.spr");		// Needler Muzzle flash	
	
	//misc precaches
	precache_sound ("weapons/zoom.wav");
	precache_sound ("weapons/zoom2.wav");
	

	//Needler Extra
	precache_sound ("weapons/nb.wav");
	precache_sound ("weapons/crystal.wav");

    // Energy Sword
    precache_sound ("weapons/sword.wav");

	//Equip sounds
	precache_sound ("weapons/equip/ar.wav");
	precache_sound ("weapons/equip/needler.wav");
	precache_sound ("weapons/equip/rocket.wav");
	precache_sound ("weapons/equip/pistol.wav");
	precache_sound ("weapons/equip/shotgun.wav");
	precache_sound ("weapons/equip/sniper.wav");
	precache_sound ("weapons/equip/ppist.wav");
	precache_sound ("weapons/equip/smg.wav");

	// r216: these are all fired by QC but were never cached, so they were
	// silent in game (fteqcc F210 "used but not directly precached").
	precache_sound ("weapons/equip/br.wav");	// player_br fire frame
	precache_sound ("weapons/oddball.wav");		// W_FireSkull
	precache_sound ("items/protect3.wav");		// invincibility chime (T_Damage)
	precache_sound ("player/gib.wav");		// GibPlayer
	precache_sound ("player/udeath.wav");		// GibPlayer
	
	//New Solitude caches
	precache_sound ("weapons/PR_fire.wav");
    precache_sound ("weapons/reload/overheat.wav");

};



/*
===================================
Muzzle flashes
==================================
*/

void() muzzleflash_think = {
self.frame = self.frame + 1;
self.think = SUB_Remove;
self.nextthink = time + 0.02;
};

void() muzzleflash2 = {
local entity muzzle;
muzzle = spawn();
muzzle.owner = self;


muzzle.solid = SOLID_NOT;

setmodel(muzzle,"sprites/muzzleflash1.spr");
setorigin(muzzle,self.origin + v_forward * 28 + v_right * 6 + '0 0 19');
muzzle.think = muzzleflash_think;
muzzle.nextthink = time + 0.01;
};

// B10-muzzle v2: sniper keeps its own function (from perf/b10-muzzle) - shares
// muzzleflash2's art but NOT its offset: the long barrel puts the muzzle far
// forward and on the centerline, so the flash sits at the crosshair instead of
// hovering at the hand. Static style (no follow/roll).
// 2026-11-14: sits near screen center, offset ~5% down-right from middle:
// v_right +5, z 17 (eye/center line is z 22 at the 50-unit barrel depth,
// 1 unit ~ 1% of screen).  Earlier 18-right variants were too far off-axis.
void() muzzleflashsniper = {
local entity muzzle;
muzzle = spawn();
muzzle.owner = self;

muzzle.solid = SOLID_NOT;

setmodel(muzzle,"sprites/muzzleflash1.spr");
setorigin(muzzle,self.origin + v_forward * 50 + v_right * 5 + '0 0 17');
muzzle.think = muzzleflash_think;
muzzle.nextthink = time + 0.01;
};
void() muzzleflash_think1 = {
self.frame = self.frame + 1;
self.think = SUB_Remove;
self.nextthink = time + 0.01;
};

// r118 (user): sz = footprint multiplier via the engine 'scale' extfield.
// Shottie passes 1 (stock), the SMG passes 0.5 (flash was too big).
void(float sz, float lateral, float lift) muzzleflash3 = {
local entity muzzle;
muzzle = spawn();
muzzle.owner = self;


muzzle.solid = SOLID_NOT;
muzzle.movetype = MOVETYPE_NONE;


setmodel(muzzle,"sprites/muzzleflash.spr");
muzzle.scale = sz;
setorigin(muzzle,self.origin + v_forward * 35 + v_right * lateral + '0 0 15');
muzzle.origin_z = muzzle.origin_z + lift;
muzzle.think = muzzleflash_think1;
muzzle.nextthink = time + 0.01;
};
void() muzzleflash_think2 = {
/* r128: pistolmuzzleflash.spr has a single frame, so the old
 * `self.frame = self.frame + 1` asked the renderer for frame 1 of a
 * one-frame sprite -- it logged "no such frame" and drew frame 0 anyway.
 * The bump was doing nothing; just expire the flash. */
self.think = SUB_Remove;
self.nextthink = time + 0.02;
};

void() muzzleflash4 = {
local entity muzzle;
muzzle = spawn();
muzzle.owner = self;


muzzle.solid = SOLID_NOT;
muzzle.movetype = MOVETYPE_NONE;


setmodel(muzzle,"sprites/muzzleflash2.spr");
setorigin(muzzle,self.origin + v_forward * 55 + v_right * 10 + '0 0 13');
muzzle.think = muzzleflash_think1;
muzzle.nextthink = time + 0.01;
};

void() muzzleflash5 = {
local entity muzzle;
muzzle = spawn();
muzzle.owner = self;


muzzle.solid = SOLID_NOT;
muzzle.movetype = MOVETYPE_NONE;


setmodel(muzzle,"sprites/pistolmuzzleflash.spr");
setorigin(muzzle,self.origin + v_forward * 44 + v_right * 4 + '0 0 18');	// B10-muzzle v2: barrel-tip offset (pistol had no flash at all until this wiring)
muzzle.think = muzzleflash_think2;
muzzle.nextthink = time + 0.01;
};

void() muzzleflash_think3 = {
self.frame = self.frame + 1;
self.think = SUB_Remove;
self.nextthink = time + 0.01;
};
void() muzzleflash_think6 = {
self.frame = self.frame + 2;
self.think = SUB_Remove;
self.nextthink = time + 0.02;
};
void() muzzleflash6 = {
local entity muzzle;
muzzle = spawn();
muzzle.owner = self;


muzzle.solid = SOLID_NOT;
muzzle.movetype = MOVETYPE_NONE;


setmodel(muzzle,"sprites/muzzleN.spr");
setorigin(muzzle,self.origin + v_forward * 35 + v_right * 10 + '0 0 17');
muzzle.think = muzzleflash_think6;
muzzle.nextthink = time + 0.01;
};

void() muzzleflash7 = {
local entity muzzle;
muzzle = spawn();
muzzle.owner = self;


muzzle.solid = SOLID_NOT;
muzzle.movetype = MOVETYPE_NONE;


setmodel(muzzle,"sprites/muzzleflash.spr");
setorigin(muzzle,self.origin + v_forward * 45 + v_right * 2 + '0 0 17');
muzzle.think = muzzleflash_think1;
muzzle.nextthink = time + 0.01;
};

#define crandom() (2*(random()-0.5))

void() W_UpdateWeapon;
/*
Ammo update functions
*/
// xavior: FIXME instead of using W_SetCurrentAmmo!
//Mexicouger: Handle the Ammo count HUD here, rather than PlayerPreThink. It is way more efficient Memory wise.(10-15 fps)
void(entity ent) W_UpdateAmmoCounts =
{
	// solitude
	switch (ent.weapon)
	{
		case WEAPON_PISTOL:
			ent.currentammo = ent.ammo_shells;
			ent.armorvalue = ent.exshells;
			break;
		case WEAPON_SKULL:
			ent.currentammo = ent.ammo_shells;
			ent.armorvalue = ent.exshells;
			break;
		case WEAPON_SHOT:
			ent.currentammo = ent.ammo_shells2;
			ent.armorvalue = ent.exshells2;
			break;
		case WEAPON_AR:
			ent.currentammo = ent.ammo_nails;
			ent.armorvalue = ent.exnails;
			break;
		case WEAPON_UZI:
			ent.currentammo = ent.ammo_hshells;
			ent.armorvalue = ent.exhshells;
			break;
		case WEAPON_RL:
			ent.currentammo = ent.ammo_rockets;
			ent.armorvalue = ent.exrockets;
			break;
		case WEAPON_SNIPER:
			ent.currentammo = ent.ammo_sniper;
			ent.armorvalue = ent.exsniper;
			break;
		case WEAPON_PPISTOL:
			// r200: no magazine. STAT_AMMO carries battery %, STAT_ARMOR heat %.
			ent.currentammo = ent.bat_pp * 100;
			ent.armorvalue = ent.heat_pp * 100;
			break;
		case WEAPON_SWORD:
			ent.currentammo = ent.ammo_sword;
			ent.armorvalue = ent.exsword;
			break;
		case WEAPON_NEEDLER:
			ent.currentammo = ent.ammo_needler;
			ent.armorvalue = ent.exneedler;
			break;
		case WEAPON_PRIFLE:
			ent.currentammo = ent.bat_pr * 100;
			ent.armorvalue = ent.heat_pr * 100;
			break;
		case WEAPON_BR:
			ent.currentammo = ent.ammo_br;
			ent.armorvalue = ent.exbr;
			break;
		default:
			ent.currentammo = 12;
			break;
	}
};

// Damage per individual bullets
float (float t_wep) W_BulletDamage =
{
	switch (t_wep) {
		case WEAPON_SNIPER:
            if (trace_endpos_z > trace_ent.origin_z + 20)
            {
                return 200; //headshot
            }
		return 80; // r213: Halo 3 body damage (was 70)
			break;
		case WEAPON_PISTOL:
            if (trace_endpos_z > trace_ent.origin_z + 20)
            {
                return 40; //headshot
            }
		return 15;
			break;
		case WEAPON_UZI:
			// r213 (Halo 3): the SMG fires TWO bullets per trigger (W_FireUzi +
			// the silent W_FireNail2 slug, r119-approved feel), so 2.5 each =
			// 5.0 per trigger, which is the Halo 3 SMG number.
			return 2.5;
			break;
		case WEAPON_AR:
			return 7.5; // r213: Halo 3 Assault Rifle (was 6.5)
			break;
        case WEAPON_BR:
            return 6; // r212: Halo 3 BR is 6 per round; the 3-round burst is 18
            break;
		case WEAPON_SHOT:
			return 11; // r213: Halo 3 shotgun -> 10 pellets = 110 per shell (2-shot on 130hp)
			break;
//        case WEAPON_PPISTOL:
//            // Please see Plasma_Diffuse()
//            break;
//        case WEAPON_PRIFLE:
//            // DAMAGE IS DONE IN Plasma_Diffuse()
//            break;
		default:
			return 4;
			break;
	}
	return 4;
};

// cliptype 1 = max size per clip
// cliptype 0 = max extra ammo the player can carry
float (float wep, float cliptype) W_GetMaxClip =
{
    if (cvar("infinite_ammo") && cliptype == 0) return 99999; // todo: fix plasma* weapon's infinite_ammo
	// solitude
	switch (wep)
	{
		case WEAPON_PISTOL:
			if (cliptype)
				return 12;
			else
				return 24; //90
			break;
		case WEAPON_SKULL:
			if (cliptype)
				return 12;
			else
				return 90; //90
			break;
		case WEAPON_SHOT:
			if (cliptype)
				return 6;
			else
				return 20; //30
			break;
		case WEAPON_AR:
			if (cliptype)
				return 32;
			else
				return 120; //560
			break;
        case WEAPON_BR:
            if(cliptype)
                return 36;
            else
                return 144; //144
            break;
		case WEAPON_UZI:
			if (cliptype)
				return 60;
			else
				return 180; //560
			break;
		case WEAPON_RL:
			if (cliptype)
				return 2;
			else
				return 6; //6
			break;
		case WEAPON_SNIPER:
			if (cliptype)
				return 4;
			else
				return 20; //20
			break;
		case WEAPON_PPISTOL:
			if (cliptype)
				return 100;
			else
				return 90; //90
			break;
		case WEAPON_SWORD:
			if (cliptype)
				return 0;		// should be 0 - infinite or 999?
			else
				return 0; //0 or 999?
			break;
		case WEAPON_NEEDLER:
			if (cliptype)
				return 20;
			else
				return 90; //80
			break;
		case WEAPON_PRIFLE:
			if (cliptype)
				return 100;
			else
				return 90; //90
			break;
		default:
			if (cliptype)
				return 1;
			else
				return 90; //90
			break;
	}
	return 1;
};

/*
====================
r213: Halo 3 bloom (cone growth + recovery)

The five automatic weapons widen their cone with every shot and recover it
over time; every other weapon keeps its fixed spread. Values are Halo 3
degrees converted to FireBullets spread units (tan of the per-axis angle):
  0.10deg 0.0017 | 0.15deg 0.0026 | 0.50deg 0.0087
  1.25deg 0.0218 | 2.75deg 0.0480 | 3.00deg 0.0524

sv_bloom 0 restores the pre-r213 fixed cone -- each call site still passes its
old literal, so the two modes can be A/B'd live without a recompile.
====================
*/
float (float w) W_BloomWeapon =
{
	if (w == WEAPON_AR || w == WEAPON_UZI || w == WEAPON_BR
	    || w == WEAPON_PRIFLE || w == WEAPON_NEEDLER)
		return 1;
	return 0;
};

float (float w) W_BloomMin =
{
	switch (w)
	{
	case WEAPON_AR:      return 0.0017;	// 0.10 deg
	case WEAPON_UZI:     return 0.0218;	// 1.25 deg
	case WEAPON_BR:      return 0.0026;	// 0.15 deg
	case WEAPON_PRIFLE:  return 0.0087;	// 0.50 deg
	case WEAPON_NEEDLER: return 0.0;	// 0 deg
	}
	return 0;
};

float (float w) W_BloomMax =
{
	switch (w)
	{
	case WEAPON_AR:      return 0.0524;	// 3.00 deg
	case WEAPON_UZI:     return 0.0480;	// 2.75 deg
	case WEAPON_BR:      return 0.0087;	// 0.50 deg
	case WEAPON_PRIFLE:  return 0.0218;	// 1.25 deg
	case WEAPON_NEEDLER: return 0.0524;	// 3.00 deg
	}
	return 0;
};

// added per shot (per bullet for the SMG's twin slug)
float (float w) W_BloomStep =
{
	switch (w)
	{
	case WEAPON_AR:      return 0.01014;	// full cone in ~0.5s of fire
	case WEAPON_UZI:     return 0.00349;
	case WEAPON_BR:      return 0.00082;
	case WEAPON_PRIFLE:  return 0.00349;
	case WEAPON_NEEDLER: return 0.03280;	// full cone in ~0.2s
	}
	return 0;
};

// recovered per second (the guide's bloom-recovery seconds)
float (float w) W_BloomRecover =
{
	switch (w)
	{
	case WEAPON_AR:      return 0.1014;	// 0.5s
	case WEAPON_UZI:     return 0.0525;	// 0.5s
	case WEAPON_BR:      return 0.0122;	// 0.5s
	case WEAPON_PRIFLE:  return 0.0262;	// 0.5s
	case WEAPON_NEEDLER: return 0.5240;	// 0.1s
	}
	return 0;
};

void (float w) W_BloomAdd =
{
	if (!W_BloomWeapon(w))
		return;
	if (cvar("sv_bloom") <= 0)
		return;
	// start the ramp at the weapon's minimum cone, whatever state .bloom is in
	if (self.bloom < W_BloomMin(w))
		self.bloom = W_BloomMin(w);
	self.bloom = self.bloom + W_BloomStep(w);
	if (self.bloom > W_BloomMax(w))
		self.bloom = W_BloomMax(w);
};

// cone to hand to FireBullets; `legacy` is the old fixed spread
vector (float w, vector legacy) W_Spread =
{
	local vector sp;
	local float s;

	if (!W_BloomWeapon(w))
		return legacy;
	if (cvar("sv_bloom") <= 0)
		return legacy;

	s = self.bloom;
	if (s < W_BloomMin(w))
		s = W_BloomMin(w);
	if (s > W_BloomMax(w))
		s = W_BloomMax(w);
	sp_x = s;
	sp_y = s;
	sp_z = 0;
	return sp;
};

float (entity ent) W_CanFire =
{
	switch (ent.weapon)
	{
		case IT_AXE:
			return TRUE;
			break;
		case WEAPON_PISTOL:
			if (ent.ammo_shells <= 0)
				return FALSE;
			break;
		case WEAPON_SKULL:
			if (ent.ammo_shells <= 0)
				return TRUE;
			break;
		case WEAPON_SHOT:
			if (ent.ammo_shells2 <= 0)
				return FALSE;
			break;
		case WEAPON_AR:
			if (ent.ammo_nails <= 0)
				return FALSE;
			break;
		case WEAPON_UZI:
			if (ent.ammo_hshells <= 0)
				return FALSE;
			break;
		case WEAPON_RL:
			if (ent.ammo_rockets <= 0)
				return FALSE;
			break;
		case WEAPON_SNIPER:
			if (ent.ammo_sniper <= 0)
				return FALSE;
			break;
		case WEAPON_PPISTOL:
			// r205: the battery is the ammo. ammo_ppistol is a leftover clip
			// counter that nothing refills any more, so a single stale zero
			// used to make the gun silent forever.
			return TRUE;
			break;
		case WEAPON_SWORD:
			if (ent.ammo_sword <= 0)
				return FALSE;
			break;
		case WEAPON_NEEDLER:
			if (ent.ammo_needler <= 0)
				return FALSE;
			break;
		case WEAPON_PRIFLE:
			// r205: battery-gated, same as the pistol
			return TRUE;
			break;
		case WEAPON_BR:
			if (ent.ammo_br <= 0)
				return FALSE;
			break;
		default:
			return TRUE;
			break;
	}
	return TRUE;
};

void() Draw_Scope = {
    if (self.pfov < 90) {
        stuffcmd (self, "cl_scope 1\n");
        //stuffcmd(self, "cl_yawspeed 0.3\n");
        stuffcmd (self, "r_drawviewmodel 0\n");
	} else {
        stuffcmd (self, "cl_scope 0\n");
        //stuffcmd(self, "cl_yawspeed 1\n");
        stuffcmd (self, "r_drawviewmodel 1\n");
	}
};

void ( float zamt ) Set_Zoom =
{
	// r_zoom is a MAGNIFICATION (0/1 = none, 2 = 2x, 6 = 6x) applied to the
	// projection -- the player's "fov" cvar (menu slider) is never written,
	// so reloads and weapon switches can never clobber it.
	/* r120 (user): ONE complete command string, exactly like cl_melee_range
	 * and cl_scope. stuffcmd emits a separate svc_stufftext per call, so the
	 * old "r_zoom " + value + "\n" split delivered three broken commands and
	 * the cvar was never set -- the zoom sound played, nothing magnified. */
	if (zamt >= 5.5)
		stuffcmd (self, "r_zoom 6\n");
	else if (zamt >= 1.5)
		stuffcmd (self, "r_zoom 2\n");
	else
		stuffcmd (self, "r_zoom 0\n");
	Draw_Scope();
};

void () WeaponZoom =
{
	float tozoom;

	if (self.health < 1)
		return;
	
	switch (self.weapon)
	{
		case WEAPON_SNIPER:
			if (self.pfov < FOV_DEFAULT)
				{	tozoom = 15;
					sound (self, CHAN_AUTO, "weapons/zoom.wav", 1, ATTN_NORM);
				}
			else {
				tozoom = 45;
				sound (self, CHAN_AUTO, "weapons/zoom2.wav", 1, ATTN_NORM);
						}
			break;
		case WEAPON_PISTOL:
			tozoom = 45;
			sound (self, CHAN_AUTO, "weapons/zoom2.wav", 1, ATTN_NORM);
		break;
		case WEAPON_RL:
			tozoom = 45;
			sound (self, CHAN_AUTO, "weapons/zoom2.wav", 1, ATTN_NORM);
		break;
	default:
		tozoom = 90;
	}

	
	if (self.pfov == tozoom)
		tozoom = FOV_DEFAULT;

	self.pfov = tozoom;	
	if (tozoom >= FOV_DEFAULT)
		Set_Zoom( 0 );	// clear
	else
		Set_Zoom( FOV_DEFAULT / tozoom );	// 45 -> 2x, 15 -> 6x
};
	
/*
================
W_FireAxe
================
*/
void(float lunge) W_FireSword =
{
	local   vector  source;
	local   vector  org;

	makevectors (self.v_angle);
	source = self.origin + '0 0 16';
	traceline (source, source + v_forward*96, FALSE, self);

	if (trace_fraction == 1.0)
		return;
	
	org = trace_endpos - v_forward*4;

	if (trace_ent.takedamage)
	{
		SpawnBlood (org, 20);
		/* r116 (user: "an attack from it should be fatal... I have to hit
		 * them like three times"): the sword must execute. r213: Halo 3's 150
		 * still one-shots the 130hp spawn, so the r116 intent is preserved
		 * while the number matches Halo. */
		if (lunge) {
            T_Damage(trace_ent, self, self, 150, MOD_AXE);
        } else {
            T_Damage(trace_ent, self, self, 150, MOD_AXE);
        }
	}
	else
	{       // hit wall

		sound (self, CHAN_WEAPON, "player/axhit2.wav", 1, ATTN_NORM);

		TE_gunshot(org);
	}
};


//============================================================================

/*
================
SpawnMeatSpray
================
*/
void(vector org, vector vel) SpawnMeatSpray =
{
	local   entity missile;

	missile = spawn ();
	missile.owner = self;
	missile.movetype = MOVETYPE_BOUNCE;
	missile.solid = SOLID_NOT;

	makevectors (self.angles);

	missile.velocity = vel;
	missile.velocity_z = missile.velocity_z + 250 + 50*random();

	missile.avelocity = '3000 1000 2000';
	
// set missile duration
	missile.nextthink = time + 1;
	missile.think = SUB_Remove;
	GibTrackNew(missile);	// perf B6: counted + capped (helper swaps the think)

	setmodel (missile, "progs/zom_gib.mdl");
	setsize (missile, '0 0 0', '0 0 0');            
	setorigin (missile, org);
};

/*
==============================================================================

MULTI-DAMAGE

Collects multiple small damages into a single damage

==============================================================================
*/

entity  multi_ent;
float   multi_damage;
INTEGER multi_mod;

vector  blood_org;
float   blood_count;


float   puff_count;

void() ClearMultiDamage =
{
	multi_ent = world;
	multi_damage = 0;
	blood_count = 0;
	puff_count = 0;
	multi_mod = MOD_NONE;
};

void() ApplyMultiDamage =
{
	if (!multi_ent)
		return;
	T_Damage (multi_ent, self, self, multi_damage, multi_mod);
};

void(entity hit, float damage, INTEGER mod) AddMultiDamage =
{
	if (!hit)
		return;
	
	if (hit != multi_ent || mod != multi_mod)
	{
		ApplyMultiDamage ();
		multi_damage = damage;
		multi_ent = hit;
	}
	else
		multi_damage = multi_damage + damage;
};

void() Multi_Finish =
{
	if (puff_count)
		TE_gunshot(puff_org);

	if (blood_count)
		SpawnBlood(blood_org, blood_count);
};

/*
==============================================================================
BULLETS
==============================================================================
*/

/*
================
TraceAttack
================
*/
void(float damage, vector dir, INTEGER mod) TraceAttack =
{
	local   vector  vel, org;
	
	/* r283 (user: "it should go away from the last trajectory bullet"): record
	 * the shot's direction on whatever it hit, so a fusion coil is thrown the
	 * way the round was travelling instead of radially away from the shooter. */
	if (trace_ent != world)
		trace_ent.coil_dir = dir;	// r283b: world takes no assignments

	vel = normalize(dir + v_up*crandom() + v_right*crandom());
	vel = vel + 2*trace_plane_normal;
	vel = vel * 200;

	org = trace_endpos - dir*4;

	/* r252 (user: "the sniper particles on the surfaces it hit should just be
	 * one single particle exactly where the shot landed. maybe one big grey
	 * central, and if it hits a player then it can have 3-5 blood particles
	 * spurt out"): a sniper round now leaves ONE mark on geometry -- placed
	 * on the surface itself (trace_endpos + normal) instead of the generic
	 * 8-dot burst 4 units back -- and on a body it sprays 3-5 blood dots
	 * instead of the shield sparks. Barrels, coils and other breakables
	 * still fall through to the normal paths below. */
	if (self.weapon == WEAPON_SNIPER)
	{
		if (!trace_ent.takedamage)
		{
			particle (trace_endpos + trace_plane_normal*2, '0 0 0', 11, 1);
			return;
		}

		if ((trace_ent.flags & FL_CLIENT) || (trace_ent.flags & FL_MONSTER))
		{
			blood_count = blood_count + 3 + floor(random()*3);
			blood_org = org;
			AddMultiDamage (trace_ent, damage, mod);
			return;
		}

		/* r264 (user: "the sniper change seems reverted... we had it use 1
		 * impact dot with conditional blood spots"): a damageable target that
		 * is not a character (barrel, coil, glass, breakable) still gets the
		 * SAME single surface dot. Falling through to the generic chain below
		 * drew the old multi-dot puff for anything above 30 health, which is
		 * what read as the feature being gone. */
		particle (trace_endpos + trace_plane_normal*2, '0 0 0', 11, 1);
		AddMultiDamage (trace_ent, damage, mod);
		return;
	}

	if (trace_ent.takedamage && trace_ent.health <= 30)
	{
		blood_count = blood_count + 1;
		blood_org = org;
		AddMultiDamage (trace_ent, damage, mod);
	}
	else if (trace_ent.health > 30)
	{
	particle (org, '0 0 0', 109, ParticleScaled(6));
	puff_org = org;
	AddMultiDamage (trace_ent, damage, mod);
	}
	else if (!trace_ent.takedamage)
	{
	particle (org, '0 0 0', 11, ParticleScaled(8));
	puff_org = org;
	}
	else
	{
		puff_count = puff_count + 1;
	}
};
/*
================
FireBullets

Used by shotgun, super shotgun, and enemy soldier firing
Go to the trouble of combining multiple pellets into a single damage call.
================
*/
void(float shotcount, vector dir, vector spread, INTEGER mod) FireBullets =
{
	local   vector direction;
	local   vector  src;
	
	makevectors(self.v_angle);

	/* r253 (user: "I dont think the bullet is tracking my crosshair"): the
	 * vanilla trace starts at the WAIST. self.origin is 24 units above the
	 * feet (VEC_HULL_MIN z -24) and view_ofs is 22 above that, so every
	 * hitscan ray was a line PARALLEL to the crosshair but 22 units below
	 * it: at 256 units that is 4.9 degrees (~60 px at 720p), and the scope
	 * magnifies it. `src_z` was assigned here in 1996 and never used -- it
	 * was meant to lift the trace, and never did. Start at the eye. */
	src = self.origin + self.view_ofs + v_forward*10;

	ClearMultiDamage ();

	traceline (src, src + dir*2048, FALSE, self);
	puff_org = trace_endpos - dir*4;

	while (shotcount > 0)
	{
		direction = dir + crandom()*spread_x*v_right + crandom()*spread_y*v_up;
		traceline (src, src + direction*2048, FALSE, self);
			
		if (trace_fraction != 1.0)
			TraceAttack (W_BulletDamage(self.weapon), direction, mod);

		shotcount = shotcount - 1;
	}
	ApplyMultiDamage ();
	Multi_Finish ();
};

/*
========================================
###################################################

Touch Functions (explosions, Bullets, etc)

##################################################
========================================
*/
/*
==============================

Rocket Launcher Explosion

==============================
*/
void() Rocket_Explode0 =
{
	// r213 (Halo 3): the missile now has a real direct hit (240) separate from
	// the splash (80 up to 180u). `other` is the entity the missile touched --
	// the engine sets it for touch handlers, so this stays a void() function.
	local entity hit;
	local vector dir, org;
	local float step;

	hit = other;
	dir = normalize (self.velocity);
	self.velocity = '0 0 0';

	if (pointcontents(self.origin) == CONTENT_SKY)
	{
		remove(self);
		return;
	}

	// r267 (user): the blast has to start in free space. A rocket that hits the
	// floor or a wall leaves its origin inside that surface, every CanDamage
	// trace from there starts solid, and the shot that landed at an enemy's feet
	// dealt no splash at all ("when my rocket hit the ground etc near an enemy
	// they dont get damaged"). Walk the blast point back along the missile's own
	// path -- out of whatever it just hit -- until it is in open air.
	org = self.origin;
	if (vlen (dir) > 0)
	{
		step = 4;
		while (step <= 24)
		{
			org = self.origin - dir * step;
			if (pointcontents (org) == CONTENT_EMPTY)
				break;
			step = step + 4;
		}
	}
	if (pointcontents (org) != CONTENT_EMPTY)
		org = self.origin + '0 0 8';
	self.origin = org;

	if (hit != world && hit != self.owner && hit.takedamage)
		T_Damage (hit, self, self.owner, 240, MOD_ROCKET);

	// splash skips the direct target so a hit body cannot take both.
	// r267 (user): stock 80/180 only reached 160u (T_RadiusDamage subtracts
	// 0.5 * distance), so a near miss did nothing at all. 110/220 reaches 220u
	// and still hurts out at the edge of the fireball.
	T_RadiusDamage (self, self.owner, 110, 220, hit, MOD_ROCKET);

	CreateExplosion (self.origin);
	remove(self);
};
void() remove_bullet =
{
remove(self);
};
void(vector org) Pistol_Touch =
{
	local vector p_a, p_b;
	local float zdif;
	self.velocity = '0 0 0';
	if (pointcontents(self.origin) == CONTENT_SKY)
	{
		remove_bullet();
		return;
	}
if (other.takedamage)
	 {
		p_a_z = self.origin_z;
		p_b_z = other.origin_z;
		
		zdif = vlen(p_a - p_b);
		if (zdif > 20)	
			{
			T_Damage (other, self, self.owner, 50, MOD_SOLITUDE);
			//Add_Slowmo(self.owner, 1);
			}
		else
			{
			spawn_touchblood (8);
			T_Damage (other, self, self.owner, 6, MOD_SOLITUDE);
			}
	}
	else
	{
		particle (self.origin, '0 0 0', 6, ParticleScaled(10));
		puff_org = self.origin;
	}	
	self.model = "";
	self.nextthink = time + 1;
	self.think = remove_bullet;
};

/*
================
W_FirePistol
================
*/
void() W_FirePistol =
{
	local vector dir;
	local entity missile;
	
	muzzleflash5();
	sound (self, CHAN_WEAPON, "weapons/pistol.wav", 1, ATTN_NORM); 
	VK_smallkick(self);
	self.ammo_shells -= 1;
	W_UpdateAmmoCounts(self);

	switch(deathmatch)
		{

	case SWAT:
	{
	dir = aim (self, 1000);
	pistolsmoke (self.origin);
	missile = spawn ();
	missile.owner = self;
	missile.movetype = MOVETYPE_FLYMISSILE;
	missile.solid = SOLID_BBOX;
	missile.classname = "Pistol";
		
// set missile speed	

	makevectors (self.v_angle);
	missile.velocity = aim(self, 1000);
	missile.velocity =  v_forward;
	missile.velocity = missile.velocity * 4000;
	missile.angles = vectoangles(missile.velocity);
	
	missile.touch = Pistol_Touch;

	setmodel (missile, "progs/bullet.mdl");
	setsize (missile, '0 0 0', '0 0 0');		
	setorigin (missile, missile.origin);	
	break;
	}
	default:
	{
	dir = aim (self, 100000);
	pistolsmoke (self.origin);
	FireBullets (1, dir, '0 0 0', MOD_SOLITUDE);
	break;
	}
		}
};

/*
================
W_FireSkull
================
*/
void() W_FireSkull =
{
	local vector dir;

	sound (self, CHAN_WEAPON, "weapons/oddball.wav", 1, ATTN_NORM); 

	VK_smallkick(self);
	
	self.ammo_shells -= 1;
	W_UpdateAmmoCounts(self);

	dir = aim (self, 100000);
	FireBullets (1, dir, '0 0 0', MOD_SOLITUDE);
};

// r200: plasma state machine, one call per frame BEFORE the attack_finished
// early-out, because heat has to keep cooling while the weapon is idle.
void() Plasma_Tick =
{
	local float dt;

	if (self.health <= 0)
		return;
	if (self.pheat_time == 0)
	{
		self.pheat_time = time;
		self.bat_pp = 1; self.bat_pr = 1;
		self.heat_pp = 0; self.heat_pr = 0;
		self.over_pp = 0; self.over_pr = 0;
		self.charge_pp = 0;
		return;
	}
	dt = time - self.pheat_time;
	self.pheat_time = time;
	if (dt < 0) dt = 0;
	if (dt > 0.1) dt = 0.1;

	// cooling only while that gun is not being fired, or while it vents
	if (self.over_pp || self.weapon != WEAPON_PPISTOL || !self.button0)
		self.heat_pp = self.heat_pp - 0.45 * dt;
	if (self.over_pr || self.weapon != WEAPON_PRIFLE || !self.button0)
		self.heat_pr = self.heat_pr - 0.40 * dt;
	if (self.heat_pp < 0) self.heat_pp = 0;
	if (self.heat_pr < 0) self.heat_pr = 0;
	if (self.over_pp && self.heat_pp <= 0)
	{
		self.over_pp = 0;
		self.weaponframe = 0;   // r207: vent pose is over, back to idle
		self.wepanim = 0;
	}
	if (self.over_pr && self.heat_pr <= 0) self.over_pr = 0;

	/* r250 (user: "when cooling down from reaching red, there should be a
	 * cooldown sound, and the gun should kinda shake like its overheated"):
	 * latch the vent state so the hiss and the viewmodel shake start once
	 * when the gun locks out and are cleared when it is cool again. The
	 * engine side is the v_vmshake cvar (view.c, CalcGunAngle). */
	if ((self.over_pp || self.over_pr) && !self.over_pp_shake)
	{
		self.over_pp_shake = 1;
		sound (self, CHAN_AUTO, "weapons/plasma_vent.wav", 1, ATTN_NORM);
		stuffcmd (self, "v_vmshake 1\n");
	}
	else if (!self.over_pp && !self.over_pr && self.over_pp_shake)
	{
		self.over_pp_shake = 0;
		stuffcmd (self, "v_vmshake 0\n");
	}

	// r204: switching away while the trigger is held used to leave charge_pp
	// stuck above zero, and the release path in W_WeaponFrame then called
	// W_Attack() on EVERY frame -- the new gun fired hundreds of times a
	// second. The charge belongs to the pistol only; drop it otherwise.
	if (self.weapon != WEAPON_PPISTOL)
	{
		self.charge_pp = 0;
		self.pp_held = 0;
	}

	// plasma pistol charge: one second to full, then it burns battery
	if (self.weapon == WEAPON_PPISTOL && self.button0 && !self.over_pp)
	{
		/* r247 (user: "the plasma weapons need a charging up sound effect"):
		 * charge_pp climbs 0 -> 1.0 over exactly one second and was silent.
		 * The sample is one second long and ends on an arming ping, so it
		 * finishes right as the overcharge becomes available. CHAN_WEAPON
		 * means the release/fire sound replaces it naturally. */
		/* r291 (user: "when I charge for <1s its high pitched sound of charge but
		 * I feel I didnt charge hardly at all so shouldnt get sound"): the whine
		 * used to start on the first frame of the hold, so a tap that was never
		 * going to be a charged shot still paid for it. It starts only once the
		 * hold is worth something -- the same 0.25 s floor W_FirePPCharge uses. */
		if (self.charge_pp < 0.25 && self.charge_pp + dt >= 0.25)
			sound (self, CHAN_WEAPON, "weapons/plasma_charge.wav", 1, ATTN_NORM);
		self.charge_pp = self.charge_pp + dt;
		if (self.charge_pp > 1.0)
		{
			self.charge_pp = 1.0;
			self.bat_pp = self.bat_pp - 0.03 * dt;
			if (self.bat_pp < 0) self.bat_pp = 0;
		}
	}
};

void () Cooldown_Think =
{
	local entity oself;
	oself = self;

	if (self.owner == world || self.owner.classname != "player") {
		remove(self);
		return;
	}
	// r200: battery weapons do not regenerate; cooling lives in Plasma_Tick
	
	self.nextthink = time + .05;
};

void ( float t_weap, float w_heat ) W_AddHeat =
{
	if (self.pp_cooldown == world) {
		self.pp_cooldown = spawn();
		self.pp_cooldown.owner = self;
		self.pp_cooldown.weapon = t_weap;
		self.pp_cooldown.think = Cooldown_Think;
		self.pp_cooldown.nextthink = time + .05;
	}

	switch ( t_weap ) {
		case WEAPON_PPISTOL:
			self.exppistol += w_heat;
			break;
		case WEAPON_PRIFLE:
			self.exprifle += w_heat;
			break;
	}
};

void() Glow_Touch =
{
	self.velocity = '0 0 0';
	self.think = SUB_Remove;
	self.nextthink = time + .3;
	self.touch = SUB_Null;
	self.nextthink = time + .15;
};

void() W_FireGlow =
{
	local entity plasma;

	plasma = spawn ();
	plasma.owner = self;
	plasma.movetype = 9;
	plasma.solid = 2;

	if (self.classname != "player") {
        plasma.origin = self.origin + '0 0 16';	/* r276: no model to read */
        plasma.velocity = normalize(self.enemy.origin - self.origin);
        plasma.velocity = plasma.velocity * 2000;
        plasma.angles = vectoangles(plasma.velocity);
	} else {
        makevectors (self.v_angle);
        plasma.origin = W_MuzzleOrigin (WEAPON_PPISTOL);	/* r276: the barrel */
        plasma.velocity = v_forward;
        plasma.velocity = (plasma.velocity * 3000);			// Note: needs sv_maxvelocity set to something like 10,000 at least!
        plasma.angles = vectoangles (plasma.velocity);
	}
	plasma.touch = Glow_Touch;
	setmodel (plasma, "progs/plasma_glow.spr");
	
	setsize (plasma, '0 0 0', '0 0 0');
	setorigin (plasma, plasma.origin);	/* r276: the barrel, not the eye */
};

void () Plasma_Diffuse =
{
	self.velocity = '0 0 0';
	self.think = SUB_Remove;
	self.nextthink = time + .3;
	self.touch = SUB_Null;
	if (other.takedamage) {
        // plasma weapons do lots of damage to shields, but low damage to body
        /* r244 (user: "plasma pistol uncharged takes a billion hits to blow
         * up a fusion coil"): the 0.3 body penalty was applied to EVERY
         * target at or below 50 health, including objects. A fusion coil has
         * 20 health, so an uncharged bolt (0.7 * 10 * 0.3) did 2.1 damage and
         * a coil needed ~10 hits. The penalty is meant for flesh, so gate it
         * on the target actually being a character. */
        /* r255 (user: "rifle should be usually better than pistol"): the old
         * 1.0 / 0.3 pair had no shield reward, only a flesh punishment, so
         * the plasma rifle fell to 18-27 DPS late in every fight -- the exact
         * moment it matters. Shield burn 1.5x, flesh burn 0.75x. Rifle now
         * runs 90-135 DPS on shields and 45-67 on flesh; the tap pistol is
         * 70 / 35, so the rifle stays ahead in both states. */
        float damage_modifier = 1;
        if (other.flags & FL_CLIENT || other.flags & FL_MONSTER) {
            if (other.health > 50) {
                damage_modifier = 1.5;
            } else {
                damage_modifier = 0.75;
            }
        }
        // hit indicator
        /* r244 (user: "I only want light blue and light purple"): the yellow
         * 109 spark is gone from plasma entirely -- violet 144 + light blue
         * 244 keep the whole weapon family in the blue/violet range. */
		if (other.health >= 30) {
		    particle (self.origin, '0 0 0', 144, ParticleScaled(5)); //violet
            particle (self.origin, '0 0 0', 244, ParticleScaled(5)); //blue
		} else {
            particle (self.origin, '0 0 0', 144, ParticleScaled(3)); //violet
            particle (self.origin, '0 0 0', 244, ParticleScaled(2)); //blue
		    spawn_touchblood (8);
		}
		T_Damage (other, self, self.owner, damage_modifier*10*self.health /*health of plasma bullet*/, MOD_SOLITUDE);
    }
    else if (!trace_ent.takedamage)
    {
        /* r242/r243/r245 (user: wall hits were "a few pitiful grey dots", then
         * "purple red shoots up blue sparks fall down", then "I still see
         * yellow red blue"): the old pair was palette 11 (171,171,171 grey) +
         * 47 (139,139,203 periwinkle). particle() carries NO random spread in
         * this engine -- R_RunParticleEffect sets vel = dir*15 -- so one call
         * with a vertical dir is a stream, not a splash. Fire several calls
         * with random directions instead. The colours are exact indices since
         * r245 (the engine no longer random-hops within the 8-entry ramp, and
         * block 240-247 held brown/yellow/white neighbours of "light blue"). */
        local vector pdir;
        local float pi;

        for (pi = 0; pi < 6; pi = pi + 1)
        {
            pdir_x = random() * 2 - 1;
            pdir_y = random() * 2 - 1;
            pdir_z = random() * 2 - 1;
            particle (self.origin, pdir, 244, ParticleScaled(2)); //light blue
        }
        for (pi = 0; pi < 3; pi = pi + 1)
        {
            pdir_x = random() * 2 - 1;
            pdir_y = random() * 2 - 1;
            pdir_z = random() * 2 - 1;
            particle (self.origin, pdir, 208, ParticleScaled(2)); //deep blue
        }
        for (pi = 0; pi < 6; pi = pi + 1)
        {
            pdir_x = random() * 2 - 1;
            pdir_y = random() * 2 - 1;
            pdir_z = random() * 2 - 1;
            particle (self.origin, pdir, 144, ParticleScaled(2)); //light purple
        }
        particle (self.origin, '0 0 0', 245, ParticleScaled(4)); //pale blue sparkle
    }
    self.nextthink = time + .15;
};


void( float w_heat ) W_FirePPistol =
{
	local entity plasma;
	local float ptake;
	muzzleflash4();
	sound (self, CHAN_AUTO, "weapons/ppist.wav", 1, ATTN_NORM); 

	VK_smallkick(self);
	
	if (w_heat < 3)
		ptake = 1;
	else if (w_heat < 7)
		ptake = 2;
	else if (w_heat < 12)
		ptake = 3;
	else if (w_heat < 15)
		ptake = 4;
	else
		ptake = 6;
		
	// r200: 0.25% of the battery and a fixed slug of heat per bolt
	self.bat_pp = self.bat_pp - 0.0025;
	if (self.bat_pp < 0) self.bat_pp = 0;
	self.heat_pp = self.heat_pp + 0.05;
	if (self.heat_pp >= 1.0) { self.heat_pp = 1.0; self.over_pp = 1; }
	W_UpdateAmmoCounts(self);

	plasma = spawn ();
	plasma.health = 0.7;		// r200: 7.0 damage per bolt
	plasma.owner = self;
	plasma.movetype = 9;
	plasma.solid = 2;
	plasma.effects = EF_FLAG4;
	plasma.classname = "missile";
	if (self.classname != "player")
	{
        plasma.velocity = normalize(self.enemy.origin - self.origin);
        plasma.velocity = plasma.velocity * 2000;
        plasma.angles = vectoangles(plasma.velocity);
	}
	else
	{
        makevectors (self.v_angle);
        plasma.velocity = v_forward;
        plasma.velocity = (plasma.velocity * 3000);			// Note: needs sv_maxvelocity set to something like 10,000 at least!
        plasma.angles = vectoangles (plasma.velocity);
	}
	plasma.touch = Plasma_Diffuse;
	plasma.nextthink = (time + 5);
	plasma.think = Plasma_Diffuse;
	setmodel (plasma, "progs/plasma.spr");	/* r290 (user: "the plasma projectile
	 * sprite. its so low quality and ugly"): plasma.mdl is ten vertices and
	 * sixteen triangles, which reads as a blob at any distance. The 54x54
	 * plasma sprite was sitting unused in progs/ the whole time. */
	plasma.scale = 0.26;	/* r291/r292b (user: "both the charged shot and normal shot should be smaller") */
	W_FireGlow();
	
	setsize (plasma, '0 0 0', '0 0 0');
	setorigin (plasma, ((self.origin + (v_forward * 8)) + '0 0 16'));  //setorigin (plasma, ((self.origin + (v_forward * 8)) + '0 0 16'));
	// r205: this was a zero-vector hitscan left over from a copy-paste --
	// it fired a phantom bullet along '0 0 0' on every plasma bolt.
	if (ptake > 5)
		ptake = 10;
	
	// r200: heat accounted for above
	
};



// r200: released overcharge - 10% battery, gun goes straight to a vent lock.
// 40 * 10 in Plasma_Diffuse = 400 damage, which one-shots a 130 hp player.
// r248 (user: "a charged shot should scale with the amount of charge. are you
// implying its boolean charged vvs uncharged. the player should be rewarded
// for holding a charge"): it WAS boolean -- under 1.0 s fired a plain
// 7-damage bolt and at 1.0 s the full 400-damage overcharge, so 0.1 s and
// 0.95 s cost the same and paid the same. The release now takes the charge
// as an argument: anything held past 0.25 s fires a burst whose damage,
// battery cost and heat all scale with the hold. The damage curve is
// quadratic so the last part of the second is the valuable part --
// power 0.5 (0.625 s hold) = 10.5 (~105 dmg), power 1.0 (1.0 s) = 40 (400 dmg).
void(float charge) W_FirePPCharge =
{
	local entity plasma;
	local float power;

	power = (charge - 0.25) / 0.75;
	if (power < 0) power = 0;
	if (power > 1) power = 1;

	sound (self, CHAN_WEAPON, "weapons/ppist.wav", 1, ATTN_NORM);
	VK_smallkick(self);

	self.bat_pp = self.bat_pp - 0.10 * power;
	if (self.bat_pp < 0) self.bat_pp = 0;
	self.heat_pp = self.heat_pp + power;
	if (self.heat_pp >= 1.0) { self.heat_pp = 1.0; self.over_pp = 1; }
	W_UpdateAmmoCounts(self);

	plasma = spawn ();
	plasma.health = 0.7 + 39.3 * power * power;
	plasma.owner = self;
	plasma.movetype = 9;
	plasma.solid = 2;
	plasma.effects = EF_FLAG4;
	plasma.classname = "missile";
	makevectors (self.v_angle);
	if (self.classname != "player")
		plasma.velocity = normalize(self.enemy.origin - self.origin) * 2000;
	else
		plasma.velocity = v_forward * 3000;
	plasma.angles = vectoangles(plasma.velocity);
	plasma.touch = Plasma_Diffuse;
	plasma.nextthink = (time + 5);
	plasma.think = Plasma_Diffuse;
	setmodel (plasma, "progs/plasma.spr");
	/* r290 (user: "and it doesnt change when you charge"): the bolt grows with
	 * the hold, so a full overcharge is visibly a different shot from a tap. */
	plasma.scale = 0.26 + 0.44 * power;
	setsize (plasma, '0 0 0', '0 0 0');
	setorigin (plasma, ((self.origin + (v_forward * 8)) + '0 0 16'));
	W_FireGlow();
};

/* r275: the muzzle is where the barrel is, not the eye.
 *
 * tools/muzzle.py measures each viewmodel's barrel tip (see tools/MUZZLE.md);
 * these are those points in model space, where +x is forward, +y is left and
 * +z is up. QuakeC cannot read a model, so the numbers are baked -- the
 * client's flash uses the same table in gl_rmain.c.
 */
vector(float wep) W_MuzzleOffset =
{
	if (wep == WEAPON_NEEDLER)
		return '36.8 -6.4 -10.7';
	if (wep == WEAPON_PRIFLE)
		return '24.9 -4.4 -3.4';
	if (wep == WEAPON_RL)
		return '45.9 -14.5 0.2';
	if (wep == WEAPON_PPISTOL)	/* r276 */
		return '35.1 -7.3 -8.5';
	return '0 0 0';
};

/* Needs makevectors (self.v_angle) to have run. */
vector(float wep) W_MuzzleOrigin =
{
	local vector mo;

	mo = W_MuzzleOffset (wep);
	return self.origin + self.view_ofs
		+ v_forward * mo_x + v_right * (0 - mo_y) + v_up * mo_z;
};

void () W_FirePlasmaRifle = {
    local entity plasma;
    local vector spread, dir, jitter;
    spread = W_Spread(WEAPON_PRIFLE, '0.02 0.02 0');	// r213: bloom
    W_BloomAdd(WEAPON_PRIFLE);

    self.prifle_heat += 1;
    sound (self, CHAN_AUTO, "weapons/PR_fire.wav", 1, ATTN_NORM);


    VK_smallkick(self);

    // r200: 0.25% battery and a fixed slug of heat per bolt
    self.bat_pr = self.bat_pr - 0.0025;
    if (self.bat_pr < 0) self.bat_pr = 0;
    self.heat_pr = self.heat_pr + 0.045;
    if (self.heat_pr >= 1.0) { self.heat_pr = 1.0; self.over_pr = 1; }
    W_UpdateAmmoCounts(self);

    plasma = spawn ();
    /*
     * originally 1 - mattthw.
     * Gets multiplied *10 = 14.5 in Plasma_Diffuse(). If player has under 50 health it does
     * x*10*0.25 = 3.5
     */
    plasma.health = 1.0;	// r200: 10.0 damage per bolt
    plasma.owner = self;
    plasma.movetype = 9;
    plasma.solid = 2;

    makevectors (self.v_angle);
    plasma.origin = W_MuzzleOrigin (WEAPON_PRIFLE);	// r275: the barrel
    traceline (self.origin + self.view_ofs, self.origin + self.view_ofs + v_forward*4096, TRUE, self);
    jitter_x = (crandom()*spread_x)*vlen(trace_endpos - plasma.origin);
    jitter_y = (crandom()*spread_y)*vlen(trace_endpos - plasma.origin);
    dir = normalize ((plasma.origin - (trace_endpos + jitter)));

    //plasma.velocity =  v_forward + crandom()*spread_x*v_right + crandom()*spread_y*v_up;
    plasma.velocity =  dir * -1;
    plasma.velocity = (plasma.velocity * 6000);			// Note: needs sv_maxvelocity set to something like 10,000 at least!
    plasma.angles = vectoangles (plasma.velocity);
    plasma.touch = Plasma_Diffuse;
    plasma.nextthink = (time + 5);
    plasma.think = Plasma_Diffuse;
    /* r292 (user: "plasma rifle is meant to be blue, while plasma pistol is
     * radioactive green"): the rifle fires the blue bolt -- the same
     * 128 px spr32 ball as the pistol's, drawn a touch smaller
     * because it travels twice as fast. */
    setmodel (plasma, "progs/plasma_blue.spr");
    plasma.scale = 0.42;
    setsize (plasma, '0 0 0', '0 0 0');
    setorigin (plasma, plasma.origin);
    //setorigin (plasma, ((self.origin + (v_forward * 8)) + '0 0 16'));  //setorigin (plasma, ((self.origin + (v_forward * 8)) + '0 0 16'));

    //W_StickyNadeLauncher();

    // r200: heat accounted for above
            //self.weaponheat++;
};

/*
==================================
Fire The Shotgun
=================================
*/
void () W_FireShotgun =
{
	local vector dir;

	sound (self, CHAN_WEAPON, "weapons/shottie.wav", 1, ATTN_NORM);
	// r217 (user: "shotgun muzzle flash is too big and too low"): 0.6 of the
	// generic flash art, and lifted 5 units (z 20 vs the 22 eye line) so it
	// sits on the barrel instead of under the gun. sz 1 / lift 0 was stock.
	muzzleflash3(0.6, 5, 5); // shottie flash
	self.punchangle_x = CONTENT_EMPTY;
	self.ammo_shells2 -= 1;
	self.currentammo -= 1;
	W_UpdateAmmoCounts(self);
	dir = aim (self, 100000);
	// r216 (user: "I cant get kills with the shotgun"): 10 pellets x 11 = 110
	// could not one-shot a 130hp spawn, so a perfect point-blank blast still
	// needed two shells. Halo 3's M90 is a 12-pellet gun: 12 x 11 = 132, which
	// one-shots at true point blank and falls to 2-3 shells as the cone spreads.
	FireBullets (12, dir, '0.13 0.13 0', MOD_SOLITUDE);	// r213: 7.4deg cone (Halo 7.5), was 0.2 = 11.3
	pistolsmoke (self.origin + (v_forward * 13) + '0 0 14');
};

/*
===============================
Fire the Assault rifle
=================================
*/
void () W_FireAR =
{
	local vector dir;
	local float r;
	r = random();

	self.ammo_nails -= 1;
	W_UpdateAmmoCounts(self);
    sound (self, CHAN_AUTO, "weapons/ar1.wav", 1, ATTN_NORM);

	self.punchangle_x = -2;
	muzzleflash2(); //ar flash
	dir = aim (self, 100000);
	FireBullets (1, dir, W_Spread(WEAPON_AR, '0.05 0.05 0.02'), MOD_SOLITUDE);
	W_BloomAdd(WEAPON_AR);

};

/*
====================================
Fire the Battle Rifle (r212)
One hitscan per round; the 3-round burst and its timing live in W_Attack.
====================================
*/
void () W_FireBR =
{
	local vector dir;

	self.ammo_br -= 1;
	W_UpdateAmmoCounts(self);
	sound (self, CHAN_AUTO, "weapons/br_fire.wav", 1, ATTN_NORM);

	self.punchangle_x = -2;
	muzzleflash2(); // same flash as the AR
	dir = aim (self, 100000);
	// Halo 3 cone is 0.15..0.50 deg; 0.008 is ~0.46 deg per axis.
	FireBullets (1, dir, W_Spread(WEAPON_BR, '0.008 0.008 0'), MOD_SOLITUDE);
	W_BloomAdd(WEAPON_BR);
};


void (float int) W_FireSpikes;
/*
====================================
Fire the SMG
====================================
*/
void() W_FireUzi =
{
	local vector dir;

	muzzleflash3(0.5, 11, 3);	// r118 (user): SMG flash half size; r118b: lateral 11 = on the uzi nozzle, lift 3 = midway (0 was low, 6 too high)
	sound (self, CHAN_AUTO, "weapons/uzi.wav", 1, ATTN_NORM);
	self.ammo_hshells -= 1;
	W_UpdateAmmoCounts(self);

	self.punchangle_x = -2;
	/* r118b (user): bias the uzi spray 10% right, 5% up — dir is unit length,
	 * so these are fractions of trace distance (~5.7deg/~2.9deg at 2048u).
	 * Cluster felt low-left of the reticle. retune numbers if too much. */
	dir = aim (self, 100000);
	dir = normalize (dir + v_right * 0.10 + v_up * 0.05);
	FireBullets (1, dir, W_Spread(WEAPON_UZI, '0.06 0.06 0.02'), MOD_SOLITUDE);
	W_BloomAdd(WEAPON_UZI);

};

void () W_FireNail2 =
{
	local vector dir;

	//sound (self, CHAN_WEAPON, "weapons/shotgn2.wav", WEAPON_SHOTGUN, ATTN_NORM);
	self.punchangle_x = CONTENT_EMPTY;
	/* r119 (user bug): this is the vanilla super-nailgun remnant — the SMG
	 * still reaches it via W_Attack's animation switch (player_nail2). It
	 * used to decrement ammo_shells2 (the SHOTGUN's pool, WEAPON_SHOTGUN is
	 * #define 1) every SMG click; the shotgun count dropped while firing
	 * the uzi. SMG ammo bookkeeping lives entirely in W_FireUzi
	 * (ammo_hshells). Its one extra silent 0.07-spread bullet stays — the
	 * SMG's two-bullet damage profile is what shipped and feels right. */
	dir = aim (self, 100000);
	FireBullets (WEAPON_SHOTGUN, dir, W_Spread(WEAPON_UZI, '0.07 0.07 0'), MOD_SOLITUDE);
	W_BloomAdd(WEAPON_UZI);	// r213: the twin slug blooms the SMG too
};

/*
====================================
Fire the Sniper Rifle
=====================================
*/
void() W_FireSniper =
{
	local vector dir;

	sound (self, CHAN_WEAPON, "weapons/sniper.wav", 1, ATTN_NORM); 

	VK_bigkick(self);
	self.ammo_sniper -= 1;
	W_UpdateAmmoCounts(self);
	
	muzzleflashsniper(); // B10-muzzle v2: flash on the crosshair
	dir = aim (self, 100000);
	pistolsmoke (self.origin + (v_forward * 13) + '0 0 14');
	FireBullets (1, dir, '0 0 0', MOD_SOLITUDE);
};

// r103: sv_max_needles rework -- the B2 per-shooter live-needle count now
// gates PARTICLE bursts only, never the shot itself. 0 (default) = unlimited
// FX; nonzero just thins sparkle/dust while that shooter already has cap+
// needles in flight. Damage, sound, ammo are unaffected.
float(entity shooter) NeedleFxAllowed =
{
	local float cap;
	cap = cvar("sv_max_needles");
	if (cap <= 0)
		return 1;
	return (shooter.live_needles < cap);
};

void () NeedleExplode =
{
	self.enemy.needles -= 1;
	T_Damage (self.enemy, self, self.owner, 4, MOD_SOLITUDE);
	sound (self, CHAN_AUTO, "weapons/crystal.wav", 1, ATTN_NORM);
	if (NeedleFxAllowed(self.owner))	// r103: FX gate, never a firing gate
	{
		particle (self.origin, '6 6 6', 149, ParticleScaled(40));
		createpinkdust(self.origin);
	}
	remove(self);
};

void () NeedlePreExplode =
{
	local vector m_height;
	m_height_x = self.armorvalue;
	
	if (self.enemy.health <= 0) {
		remove(self);
		return;
	}
	
	if (time > self.health) {
		NeedleExplode();
		return;
	}
	
	self.origin = self.enemy.origin + m_height;

	self.nextthink = time + .02;
};

void ( entity f_plyr, entity t_plyr, float at_height ) Add_Needle =
{
	local entity needle;
	local float f_p_height;
	f_p_height = at_height - t_plyr.origin_x;
	
	if (other == world) {
		_bprint( "Add_Needle: Cannot assign to world! FIX!!\n");
		return;
	}
	
	if (other.health <= 0)
		return;
		
	t_plyr.needles += 1;
		
	if (t_plyr.needles >= 8) {	// r213: Halo 3 supercombine at 8 needles (was 12); damage deliberately unchanged at 150
		t_plyr.needles -= 7;
		sound (self, CHAN_AUTO, "weapons/crystal.wav", 1, ATTN_NORM);
		if (NeedleFxAllowed(f_plyr))	// r103: FX gate, never a firing gate
		{
			particle (self.origin, '0 0 8', 149, ParticleScaled(60));
			createpinkdust(self.origin);
		}
		T_Damage (t_plyr, self, f_plyr, 150, MOD_SOLITUDE);
		remove(self);
		return;
	}
		
	needle = spawn();
	needle.classname = "needle";
	needle.touch = SUB_Null;
	needle.solid = SOLID_NOT;
	needle.movetype = MOVETYPE_FLY;
	needle.effects = EF_FLAG3;
	needle.health = time + 3;
	needle.armorvalue = f_p_height;
	needle.enemy = t_plyr;
	needle.owner = f_plyr;
	setmodel (needle, "progs/needpro2.mdl");
	needle.think = NeedlePreExplode;
	needle.nextthink = time;
};


vector(entity proj) bounce_off_wall =		// returns the velocity for bouncing off walls
{
	local vector vec;
	local float backoff, change;

// get the trace_plane_normal of the surface we hit
	makevectors (proj.angles);
	v_forward_z = v_forward_z * -1;
	traceline (proj.origin, proj.origin + v_forward*64, FALSE, proj);

	if (trace_fraction == 1)
		return proj.velocity;

// the entity's velocity is not what we want, so set default
	proj.velocity = v_forward * 500;//proj.old_velocity;

// calculate dot product
	backoff = (proj.velocity * trace_plane_normal);
	backoff = backoff * 1.5;

// finish
	change = trace_plane_normal_x * backoff;
	vec_x = proj.velocity_x - change;

	if (vec_x > -0.1 && vec_x < 0.1)
		vec_x = 0;

	change = trace_plane_normal_y * backoff;
	vec_y = proj.velocity_y - change;

	if (vec_y > -0.1 && vec_y < 0.1)
		vec_y = 0;

	change = trace_plane_normal_z * backoff;
	vec_z = proj.velocity_z - change;

	if (vec_z > -0.1 && vec_z < 0.1)
		vec_z = 0;
	sound (self, CHAN_WEAPON, "weapons/nb.wav", 1, ATTN_NORM);
// set correct angles of our new velocity
	proj.angles = vectoangles (vec);
	// this is required to make downward slopes not stop the projectile
	proj.flags = proj.flags - ( proj.flags & FL_ONGROUND );
	return vec;
}

void () bounce_a =
{
	self.velocity = bounce_off_wall( self );
	
	self.nextthink = (time + 0.2);
	self.think = NeedlerHome;
};

void () Bounce_Off_Walls =
{
	self.nextthink = time;
	self.think = bounce_a;

	if (self.velocity == '0 0 0')
	{
		if (self.counted_needle)	// B2: shared with Mario needles; only counted ones track
			self.owner.live_needles -= 1;
		remove (self);
	}
};


void () Needler_Touch =
{
	
	if (other.takedamage != FALSE && other.health > 0) {
		T_Damage (other, self, self.owner, 7, MOD_SOLITUDE);	
		Add_Needle(self.owner, other, self.origin_x);
	}
	else if (self.lives > 0) {
		Bounce_Off_Walls ();
		self.lives -= 1;
		return;
	}
	
	if (self.counted_needle)		// B2: hit or bounce-exhausted end of life
		self.owner.live_needles -= 1;
	remove(self);
};

void() NeedlerHome =
{
	local vector dir, vtemp, wantdir;
	local entity te;
	local float maxmove;
	local float bestdist;
	local entity best;
	maxmove = 200;		// maximum xyz value we're allowed to change in mid-air (was 60 at 0.5s think - needles flew straight past moving players)
	
	// issue #44 fix: was a 0.5s think with steering only at each beat, so a
	// 550 u/s needle covered ~275 units of stale heading between corrections.
	// Now 0.1s think with 3.3x turn authority. B2: re-acquisition of the
	// NEAREST valid target now requires the current enemy to be missing or
	// dead (was: unconditional re-lock every 0.3 s - a full-edict-chain
	// findradius per needle per third-second, which grew slower as leaked
	// entities accumulated). Still rate-limited to ~3 Hz so targetless
	// needles cannot re-scan every beat (Vita QC budget; see #38).
	if (time > self.armorvalue)		// enforce the 15 s lifetime stamped at spawn (was never read)
	{
		if (self.counted_needle)
			self.owner.live_needles -= 1;
		remove(self);
		return;
	}
	if ((self.enemy == world || self.enemy.health <= 0) && (time - self.delay) >= 0.3)
	{
		self.delay = time;			// reuse as last-retarget stamp (unused on needles)
		te = findradius(self.origin, 950);
		best = world;
		bestdist = 950;
		while (te)
		{
			// r102: skip friendly players when acquiring a target -- OnSameTeam()
			// is gamemode-aware (teamplay compares team VALUES; FFA teamplay 0
			// leaves every player valid). Monsters unaffected. (The loop in
			// NeedleAI.qc MarioHome got the same guard; THAT one is the legacy
			// Bigneedproy variant, this NeedlerHome is what the needler fires.)
			if ( (te.classname == "player" || te.flags & FL_MONSTER) && te.health > 0 && te != self.owner
				&& !(te.classname == "player" && OnSameTeam(te, self.owner)) )
			{
				vtemp = te.origin - self.origin;
				if (vlen(vtemp) < bestdist)
				{
					bestdist = vlen(vtemp);
					best = te;
				}
			}
			te = te.chain;
		}
		if (best != world)
			self.enemy = best;
	}
	
	if (self.enemy != world && self.enemy.health > 0) {
		vtemp = (self.enemy.origin + '0 0 10');
		dir = normalize ((vtemp - self.origin));
		wantdir = (dir * 550); // was 550
		wantdir_x = wantdir_x - self.velocity_x;
		if (wantdir_x > maxmove)
			wantdir_x = maxmove;
		if (wantdir_x < -maxmove)
			wantdir_x = -maxmove;
		wantdir_y = wantdir_y - self.velocity_y;
		if (wantdir_y > maxmove)
			wantdir_y = maxmove;
		if (wantdir_y < -maxmove)
			wantdir_y = -maxmove;
		wantdir_z = wantdir_z - self.velocity_z;
		if (wantdir_z > maxmove)
			wantdir_z = maxmove;
		if (wantdir_z < -maxmove)
			wantdir_z = -maxmove;
		

		self.velocity += wantdir;//(dir * 550);
	}
	self.angles = vectoangles (self.velocity);
	
	self.nextthink = (time + 0.1);
	self.think = NeedlerHome;
};	
void() W_FireNeedler =
{
	local entity fshell;
	local float r;
	local vector spread;
	// r103: B2's fire-blocking cap REMOVED -- a gfx preset must never deny
	// gunplay (at Performance=8 the needler silently fizzled past 8 airborne
	// needles). sv_max_needles now only gates needle impact FX (NeedleFxAllowed).
	r = random();
	/* r276 (user: "given its an alien weapon I dont think it needs a human
	 * yellow flash"): muzzleflash6 drew sprites/muzzleN.spr, the same yellow
	 * burst as the human guns. The needle already reads as a firing weapon. */
	sound (self, CHAN_WEAPON, "weapons/needler.wav", 1, ATTN_NORM); 

	spread = W_Spread(WEAPON_NEEDLER, '0.04 0.04 0');	// r213: bloom
	W_BloomAdd(WEAPON_NEEDLER);
	
	VK_smallkick(self);
	
	self.needler_heat += 1;
	self.ammo_needler -= 1;
	W_UpdateAmmoCounts(self);
	
	fshell = spawn ();
	fshell.owner = self;
	fshell.movetype = 9;
	fshell.solid = 2;
	fshell.effects = EF_FLAG3;
	fshell.classname = "missile";
	if (self.classname != "player")
	{
	fshell.velocity = normalize(self.enemy.origin - self.origin);
	fshell.origin = self.origin + '0 0 16';
	fshell.velocity = fshell.velocity * 550;
	fshell.angles = vectoangles(fshell.velocity);
	}
	else
	{
	makevectors (self.v_angle);
	fshell.origin = W_MuzzleOrigin (WEAPON_NEEDLER);	// r275: the barrel
	traceline (self.origin + self.view_ofs, self.origin + self.view_ofs + v_forward*4096, TRUE, self);
	fshell.velocity = normalize (trace_endpos - fshell.origin) + crandom()*spread_x*v_right + crandom()*spread_y*v_up;
	fshell.velocity = (fshell.velocity * 550);
	fshell.angles = vectoangles (fshell.velocity);	
	}
	fshell.touch = Needler_Touch;
	fshell.armorvalue = time + 15;		// amount of time the needler projectile should stay alive
	fshell.nextthink = (time + 0.2);
	fshell.think = NeedlerHome;
	fshell.lives = 1;
	
	setmodel (fshell, "progs/needproy.mdl");
	setsize (fshell, '0 0 0', '0 0 0');
	setorigin (fshell, fshell.origin);  //setorigin (fshell, ((self.origin + (v_forward * 8)) + '0 0 16'));
	if (pointcontents(fshell.origin) == CONTENT_SKY) {	// B2: was self.origin + remove(self) - killed the SHOOTER at sky and leaked the needle
	remove(fshell);
	return;
	}
	fshell.counted_needle = 1;	// B2: tracked in owner.live_needles (expiry + cap)
	self.live_needles += 1;
};

float(vector veca, vector vecb) crossproduct =
{
	local float result;
	result = veca_x * vecb_y - vecb_x * veca_y;
	return result;
};

void () W_Melee =
{
	local vector source;	local vector org;	
	local vector def;

	makevectors (self.v_angle);
	source = (self.origin + '0 0 16');
	traceline (source, (source + (v_forward * 64)), FALSE, self);
	if ((trace_fraction == 1))
	{
		self.punchangle_x = -2;
		return;
	}
	self.punchangle_x = CONTENT_SOLID;
	org = (trace_endpos - (v_forward * 4));
	
	makevectors (trace_ent.v_angle);
	def = v_right;
	
	if (trace_ent.takedamage)
	{
		trace_ent.axhitme = 1;
		SpawnBlood (org, 20);
		
		makevectors (self.v_angle);
        // max_health is 130 for solitude. Let's make 2 melee hits sufficient to kill (halo 3 style)
        // doc: https://github.com/id-Software/Quake/blob/bf4ac424ce754894ac8f1dae6a3981954bc9852d/QW/progs/combat.qc#L102
        T_Damage (trace_ent, self, self, 75, MOD_SOLITUDE);
//		if (crossproduct (def, v_forward) > 0)
//			T_Damage (trace_ent, self, self, 100, MOD_SOLITUDE);
//		else
//			T_Damage (trace_ent, self, self, 50, MOD_SOLITUDE);
	}

};

/*
==============================================================================

ROCKETS

==============================================================================
*/

/*
================
W_FireRocket
================
*/
void() W_FireRocket =
{

	local entity missile;

	self.ammo_rockets -= 1;
	W_UpdateAmmoCounts(self);
	muzzleflash3(1, 5, 0); 
	sound (self, CHAN_WEAPON, "weapons/sgun1.wav", 1, ATTN_NORM);

	self.punchangle_x = -2;

	missile = spawn ();
	missile.owner = self;
	missile.movetype = MOVETYPE_FLYMISSILE;
	missile.solid = SOLID_BBOX;
	missile.classname = "Rocket";
		
// set missile speed	

	makevectors (self.v_angle);
	/* r172 (user: "the rocket ignores my aiming"): aim() is the engine's
	 * auto-aim. It snaps to any entity inside the sv_aim cone and then
	 * flattens the pitch onto the target's raw z delta, so a 15-degree
	 * downward shot flies level at a distant bot. Projectiles fire exactly
	 * where the player looks; hitscan keeps the assist. */
	missile.origin = W_MuzzleOrigin (WEAPON_RL);	// r275: the barrel
	traceline (self.origin + self.view_ofs, self.origin + self.view_ofs + v_forward*4096, TRUE, self);
	missile.velocity = normalize (trace_endpos - missile.origin) * 1000;
	missile.angles = vectoangles(missile.velocity);
	
	missile.touch = Rocket_Explode0;
	
// set missile duration
	missile.nextthink = time + 5;
	missile.think = SUB_Remove;

	setmodel (missile, "progs/missile.mdl");
	setsize (missile, '0 0 0', '0 0 0');		
	setorigin (missile, missile.origin);	/* r276: the barrel, not the eye */

};

/*
===============================================================================
LIGHTNING
===============================================================================
*/

void(entity from, float damage, INTEGER lmod) LightningHit =
{
	TE_lightningblood(trace_endpos);

	T_Damage (trace_ent, from, from, damage, lmod);
};

/*
=================
LightningDamage
=================
*/
void(vector p1, vector p2, entity from, float damage, INTEGER lmod) LightningDamage =
{
	local entity            e1, e2;
	local vector            f;
	
	f = p2 - p1;
	f = normalize(f);
	f_x = 0 - f_y;
	f_y = f_x;
	f_z = 0;
	f = f*16;

	e1 = e2 = world;

	traceline (p1, p2, FALSE, self);

	if (trace_ent.takedamage)
		LightningHit (from, damage, lmod);
	e1 = trace_ent;

	traceline (p1 + f, p2 + f, FALSE, self);
	if (trace_ent != e1 && trace_ent.takedamage)
		LightningHit (from, damage, lmod);
	e2 = trace_ent;

	traceline (p1 - f, p2 - f, FALSE, self);
	if (trace_ent != e1 && trace_ent != e2 && trace_ent.takedamage)
		LightningHit (from, damage, lmod);
};


void() W_FireLightning =
{
	local   vector          org;
	local   float           cells;
	local   INTEGER		expmod;

	if (self.ammo_cells_real < 1)
	{
		W_WeaponSwitch (W_BestWeapon ());
		return;
	}

// explode if under water
	if (self.waterlevel > 1)
	{
		if (deathmatch > 3)
		{
			if (random() <= 0.5)
			{
				T_Damage (self, self, self.owner, 4000, MOD_SELFWATER);
				return;
			}
		}

		cells = self.ammo_cells_real;
		self.ammo_cells_real = 0;
		W_WeaponSwitch (W_BestWeapon ());
		expmod = MOD_SHAFTWATER;
		if (self.watertype == CONTENT_SLIME)
			expmod = MOD_SHAFTSLIME;
		else if (self.watertype == CONTENT_LAVA)
			expmod = MOD_SHAFTLAVA;
		T_RadiusDamage (self, self, 35*cells, 40+35*cells, world, expmod);
		return;
	}

	if (self.lightning_sound < time)
	{
		sound (self, CHAN_WEAPON, "weapons/lhit.wav", 1, ATTN_NORM);
		self.lightning_sound = time + 0.6;
	}
	VK_smallkick(self);

	if (deathmatch != 4)
	{
		self.ammo_cells_real -= 1;
		W_UpdateAmmoCounts(self);
	}

	org = self.origin + '0 0 16';
	
	traceline (org, org + v_forward*600, TRUE, self);

	TE_lightning2(self, org, trace_endpos);

	LightningDamage (self.origin, trace_endpos + v_forward*4, self, 30, MOD_SHAFT);
};

void () GrenadeExplode =
{		
	if (self.selnade == GRENADE_REGULAR)
	CreateExplosion(self.origin);
	
	else {
	CreatePlasmaExplosion(self.origin);
	sound (self, CHAN_WEAPON, "weapons/plasma_blow.wav", 1, ATTN_NORM);
	}
	
	T_RadiusDamage (self, self.owner, 190, 160, world, MOD_SOLITUDE);
	
	remove(self);
};

// perf B10-impl: Halo 3-style sticky plasma nade trail. Sprites (networked
// entities), not particles, so every client sees them - and NOT an effects
// bit: cl_main.c consumes only BRIGHTFIELD/MUZZLEFLASH/BRIGHTLIGHT/DIMLIGHT
// plus the modelflags OR-channel, so EF_FLAG2/ef_blue on the nade draw
// nothing. plasma_glow.spr is already precached (Procs) - zero new assets.
// No dlight on the trail ever: a moving dlight re-creates the per-frame
// R_MarkLights/lightmap re-bake cost B3/B10 exist to remove. Gated by
// sv_grenade_trail, registered engine-side in host.c (QC cvar() is
// read-only in this fork - B2/B6 precedent).
void () Stick =
{
	if (((self.enemy != world) && (self.enemy.health > 1)))
	{
		self.think = Stick;
		self.touch = Stick;
		self.effects = EF_FLAG2;
		self.origin = self.enemy.origin;
	}
	else
	{
		GrenadeExplode ();
		return;
	}
	self.exshells = (self.exshells + 1);
	if ((self.exshells > 15))
	{
		GrenadeExplode ();
		return;
	}
	self.nextthink = (time + 0.1);
};
void () StickyTouch =
{
	if (((other == self.owner) || (other == world)))
	{
		return;
	}
	self.exshells = MSG_BROADCAST;
	self.movetype = MOVETYPE_NOCLIP;
	self.think = Stick;
	self.touch = Stick;
	self.nextthink = (time + 0.1);
	self.avelocity = VEC_ORIGIN;
	self.velocity = VEC_ORIGIN;
	self.enemy = other;
};

float (entity p1, entity p2) Get_ZDiff =
{
	local vector p_a, p_b;
	local float zdif;
	
	p_a_z = p1.origin_z;
	
	p_b_z = p2.origin_z;
	
	zdif = vlen(p_a - p_b);

	return (zdif);
}

void () StickyNade_Stick =
{
	local vector zd;
	
	if (self.enemy != world && self.enemy.health > 0) {
		zd_z = self.armorvalue;

		self.origin = self.enemy.origin + zd;
	}
	
	
	if (self.weapon < time) {
		GrenadeExplode();
		return;
	}
	
	// B10-impl: end the attach flash when its short fuse is up. The engine
	// blue trail rides the origin updates above, so a nade stuck to a
	// moving host keeps painting trail right off the body for free.
	if (self.trail_flash_end != 0)
	{
		if (self.trail_flash_end < time)
		{
			self.effects = (EF_FLAG2 + 8*16777216);
			self.trail_flash_end = 0;
		}
	}
	self.nextthink = time + 0.1;
};

void () GrenadeBounce =
{
	local vector spot1;
	local vector spot2;

	if (self.selnade == GRENADE_STICKY)
	{
		if ((pointcontents (self.origin) == -6.000000))
		{
			remove (self);
			return;
		}
		if (other.takedamage)
		{
			if (other.origin != '0 0 0') {
				self.armorvalue = Get_ZDiff( self, other );
				self.weapon = self.nextthink;
				self.think = StickyNade_Stick;
				self.enemy = other;
				self.nextthink = time;
			// B10-impl: Halo attach cue - one-shot EF_DIMLIGHT burst (stable
			// r=200 post-B3, culled off-view by B3) that StickyNade_Stick
			// reverts to inert EF_FLAG2 after 0.3 s. No dlight otherwise:
			// a persistent moving one is what this batch exists to remove.
			if (cvar ("sv_grenade_trail") != 0)
			{
				// B10-impl: raw modelflag bit 8 (8<<24) is unclaimed by the
				// engine trail chain - client reads it as "stuck" and sizzles
				// on the spot instead of drawing the flight trail.
				self.effects = (EF_FLAG2 + EF_DIMLIGHT + 8*16777216);
				self.trail_flash_end = (time + 0.3);
			}
			}
			else {
				sound (self, 1, "effects/bodyhit2.wav", 1, 1);
			}
			return;
		}
		if (other.speed)
		{
			sound (self, 1, "weapons/bounce.wav", 1, 1);
			return;
		}
		else
		{
			if (self.selnade == GRENADE_REGULAR)
			sound (self, 1, "weapons/bounce.wav", 1, 1);
			else
			sound (self, 1, "weapons/pbounce.wav", 1, 1);
			self.movetype = 0.000000;
//			self.solid = 0.000000;
			self.solid = 2.000000;	// so they can be EMP'd
			spot1 = self.origin - (normalize (self.velocity) * 20.000000);
			spot2 = self.origin + (normalize (self.velocity) * 20.000000);
			traceline (spot1, spot2, 0.000000, self);
			self.angles = (vectoangles (trace_plane_normal) + '90.000000 0.000000 0.000000');
			setorigin (self, (self.origin + (trace_plane_normal * 6.000000)));
			// B10-impl: welded to level geometry - same stuck bit, so it
			// sizzles through the 1.5 s fuse (setorigin is 3-tabbed inside
			// the sticky/wall branch only; frags never come through here).
			if (cvar ("sv_grenade_trail") != 0)
				self.effects = (EF_FLAG2 + 8*16777216);
		}
	}
	else
	{
		sound (self, 1.000000, "weapons/bounce.wav", 1.000000, 1.000000);
	}
	if ((self.velocity == '0.000000 0.000000 0.000000'))
	{
		self.avelocity = '0.000000 0.000000 0.000000';
	}
	// B10-impl: supersedes the B2 dlight-kill here - frags no longer carry
	// EF_DIMLIGHT at all, and self.effects = 0 would have wiped the trail bit.
	self.nextthink = (time + 1.5);
	self.think = GrenadeExplode;
};
void () W_ThrowGrenade =
{
	local entity missile;
	//local entity mpuff;
	local float vel_up;
	if (self.selnade == GRENADE_REGULAR)
	sound (self, CHAN_WEAPON, "weapons/grenade.wav", 1, ATTN_NORM);
	else
	sound (self, CHAN_WEAPON, "weapons/plasma_throw.wav", 1, ATTN_NORM);
	missile = spawn ();
	missile.owner = self;
	missile.movetype = MOVETYPE_BOUNCE;
	missile.solid = SOLID_BBOX;
	missile.classname = "missile";

	makevectors (self.v_angle);
	
	// looking straight up, don't do "up" velocity
	if (self.v_angle_x <= -70)
		vel_up = 180 + (self.v_angle_x * 2);
	else
		vel_up = 180;

	missile.velocity = (v_forward * 320) + (v_up * vel_up) + (v_right * 5);
	
	missile.avelocity = '300 300 300';		// FIXME: position your grenade model properly! it orbits instead of spinning!
	missile.angles = vectoangles (missile.velocity);
	missile.selnade = self.selnade;
	missile.touch = GrenadeBounce;
	//missile.nextthink = (time + 1.5);
	//missile.think = GrenadeExplode;
	if (self.selnade == GRENADE_STICKY) 
		{
		// B10-impl: no glow, no sprite puffs - the engine keys a blue
		// gradient trail on this exact model (cl_main.c, gated live by
		// sv_grenade_trail), and it paints while the nade sticks too.
		missile.effects = EF_FLAG2;
		setmodel (missile, "progs/plasgren.mdl");
		}
	else 
		{
		// B10-impl: the old EF_DIMLIGHT WAS the "light trail" and the huge
		// resting glow. Grey engine smoke instead: EF_GRENADE modelflag
		// (raw bit 2) lives in the effects high byte -> R_RocketTrail type 1.
		missile.effects = (EF_FLAG2 + 2*16777216);
		setmodel (missile, "progs/fraggren.mdl");
		}
	
	setsize (missile, VEC_ORIGIN, VEC_ORIGIN);
	missile.origin = self.origin + '0 0 16' + v_forward * 20 + (v_right * CONTENT_SKY);	/* r276 (user: "grenades have no muzzle"): thrown from the hand, 20 units ahead of the chest */
	setorigin (missile, missile.origin);
};

//=============================================================================
void(float ox) W_FireSpikes =
{
	if (self.ammo_nails_real < 1)
	{
		W_WeaponSwitch (W_BestWeapon ());
		return;
	}

	sound (self, CHAN_WEAPON, "weapons/rocket1i.wav", 1, ATTN_NORM);
	if (deathmatch != 4)
	{
		self.ammo_nails_real -= 1;
		W_UpdateAmmoCounts(self);
	}

	VK_smallkick(self);
	/* r172: same as the rocket -- exact aim for projectiles. v_forward is
	 * set here because this function may not be preceded by makevectors. */
	makevectors (self.v_angle);
	PRJ_FireProjectile(self,
		"progs/spike.mdl",
		self.origin + '0 0 16' + v_right*ox,
		v_forward * 1000,
		PE_SPIKE,
		9,
		MOD_SPIKE,
		6);
};

void() W_FireSuperSpikes22 =
{
	if (self.ammo_nails_real < 2)
	{
		W_FireSpikes(0);
		return;
	}
	
	sound (self, CHAN_WEAPON, "weapons/spike2.wav", 1, ATTN_NORM);
	if (deathmatch != 4)
	{
		//self.ammo_nails_real -= 2;
		self.ammo_hshells -= 2;
		W_UpdateAmmoCounts(self);
	}

	VK_smallkick(self);
	/* r172: exact aim, see the rocket comment. */
	makevectors (self.v_angle);
	PRJ_FireProjectile(self,
		"progs/s_spike.mdl",
		self.origin + '0 0 16',
		v_forward * 1000,
		PE_SUPERSPIKE,
		18,
		MOD_SUPERSPIKE,
		6);
};

/*
===============================================================================

PLAYER WEAPON USE

===============================================================================
*/
// different from W_CheckNoAmmo due to SSG/SNG being able to fire 1 shot instead of 2...
BOOL(float wep) W_HasAmmo =
{
	switch (wep)
	{
	case IT_SHOTGUN:
		return self.ammo_shells_real >= 1;
	case IT_SUPER_SHOTGUN:
		return self.ammo_shells_real >= 2;
	case IT_NAILGUN:
		return self.ammo_nails_real >= 1;
	case IT_SUPER_NAILGUN:
		return self.ammo_nails_real >= 2;
	case IT_GRENADE_LAUNCHER:
	case IT_ROCKET_LAUNCHER:
		return self.ammo_rockets_real >= 1;
	case IT_LIGHTNING:
		return self.ammo_cells_real >= 1;
	}

	return TRUE;
};

void() W_UpdateWeapon =
{
	/* r278 (user: "once you figure out which weapon is pistol vs shotgun,
	 * add comments to the code please lmao"): the viewmodel filenames do
	 * NOT describe the weapon. Solitude inherited Quake's v_shot.mdl for
	 * the MAGNUM (WEAPON_PISTOL) and put the SHOTGUN on v_shot2.mdl, so
	 * "shot" here means pistol and "shot2" means shotgun. v_shotgun.mdl
	 * is precached but never assigned to a weaponmodel. The engine-side
	 * muzzle table in quakespasm/Quake/gl_rmain.c is keyed on these same
	 * filenames, so keep the two in step. */
	player_run ();          // get out of any weapon firing states

	self.items = self.items - ( self.items & (IT_SHELLS | IT_NAILS | IT_ROCKETS | IT_CELLS) );

	switch (self.weapon)
	{
	case WEAPON_PISTOL:
		self.weaponmodel = "progs/v_shot.mdl";
		self.items = self.items | IT_SHELLS;
		self.ammo_type = AT_SHELLS;
		break;
	case WEAPON_SKULL:
		self.weaponmodel = "progs/v_skull.mdl";
		self.items = self.items | IT_SHELLS;
		self.ammo_type = AT_SHELLS;
		break;
	case WEAPON_SHOT:
		self.weaponmodel = "progs/v_shot2.mdl";
		self.items = self.items | IT_SHELLS;
		self.ammo_type = AT_SHELLS;
		break;
    case WEAPON_BR:
        self.weaponmodel = "progs/v_br.mdl";
        self.items = self.items | IT_NAILS;
        self.ammo_type = AT_NAILS;
        break;
    case WEAPON_AR:
		self.weaponmodel = "progs/v_nail.mdl";	
		self.items = self.items | IT_NAILS;
		self.ammo_type = AT_NAILS;
		break;
	case WEAPON_UZI:
		self.weaponmodel = "progs/v_uzi.mdl";
		self.items = self.items | IT_NAILS;
		self.ammo_type = AT_NAILS; // solitude: ammo_hshells
		break;
	case WEAPON_SNIPER:
		self.weaponmodel = "progs/v_sniper.mdl";
		self.items = self.items | IT_SHELLS;
		self.ammo_type = AT_SHELLS;
		break;
	case WEAPON_RL:
		self.weaponmodel = "progs/v_rocket.mdl";
		self.items = self.items | IT_ROCKETS;
		self.ammo_type = AT_ROCKETS;
		break;
	case WEAPON_PPISTOL:
		self.weaponmodel = "progs/v_plpist.mdl";
		self.items = self.items | IT_CELLS;
		self.ammo_type = AT_CELLS;
		break;
	case WEAPON_SWORD:
		self.weaponmodel = "progs/v_sword.mdl";
		self.items = self.items | IT_CELLS;
		self.ammo_type = AT_CELLS;
		break;
	case WEAPON_NEEDLER:
		self.weaponmodel = "progs/v_needle.mdl";
		self.items = self.items | IT_CELLS;
		self.ammo_type = AT_CELLS;
		break;
	case WEAPON_PRIFLE:
		self.weaponmodel = "progs/v_plrifle.mdl";
		self.items = self.items | IT_CELLS;
		self.ammo_type = AT_CELLS;
		break;
	default:
		self.weaponmodel = "";
	}

	self.weaponframe = 0;
};

void(float weap) W_WeaponSwitch =
{
//    bprint("weaponmodel=[");
//    bprint(self.weaponmodel);
//    bprint("] weaponframe=[");
//    bprint(ftos(self.weaponframe));
//    bprint("]\n");


    // had to comment out. plasma rifle was not updating properly.
    /*
	if (self.weaponmodel != "" && self.weaponframe > 0 && self.weaponframe < 4)    {        // xavior: hackish - may need other checks in the future (frames 1 - 4 are generally firing frames)
        bprint("early return in weapon switch");
        return;
    }
    */

	// skip weapon model/ammo_type update if this isn't a new weapon
	if (self.weapon != weap)
	{
		self.weapon = weap;
		W_UpdateWeapon();
	}

	// always update ammo count
	W_UpdateAmmoCounts(self);

	self.br_burst = 0;	// r212: never carry a half-finished burst across a switch
	self.br_held = 0;	// r213: same for the semi-auto pull state
	self.bloom = 0;		// r213: fresh cone on a fresh weapon
	
	self.pfov = FOV_DEFAULT;
	Set_Zoom ( 0 );
};

float() W_BestWeapon =
{
	float fl;

	if (cvar("nobest") == 0)		// solitude: debug
		return (self.weapon);
		
	if (self.waterlevel <= 1)
		fl = IT_LIGHTNING;
	else
		fl = IT_SUPER_NAILGUN;

	while (1)
	{
		if ( (self.items & fl) && W_HasAmmo(fl) )
			return fl;

		// best weapon order
		switch (fl)
		{
		case IT_SKULL:
			fl = IT_LIGHTNING;
			break;
		case IT_LIGHTNING:
			fl = IT_SUPER_NAILGUN;
			break;
		case IT_SUPER_NAILGUN:
			fl = IT_SUPER_SHOTGUN;
			break;
		case IT_SUPER_SHOTGUN:
			fl = IT_NAILGUN;
			break;
		case IT_NAILGUN:
			fl = IT_SHOTGUN;
			break;
		case IT_SHOTGUN:
		default:
			return IT_AXE; // so we don't get an infinite loop with certain engines
		}
	}
};

BOOL() W_CheckNoAmmo =
{
	if (self.currentammo > 0)
		return TRUE;

	if (self.weapon == IT_AXE)
		return TRUE;
	
	W_WeaponSwitch (W_BestWeapon ());
	
// drop the weapon down
	return FALSE;
};

/*
============
W_Attack

An attack impulse can be triggered now
============
*/
void()	player_shot1;

// Solitude stuff
void () player_hshot;
void () player_hshot_melee;
void () player_uzi_reload;
void () player_shot_melee;
void () player_shot2_melee;
void () player_nail_melee;
void () player_shot_throw;
void () player_shot2_throw;
void () player_nail_throw;

void () player_rl_reload;
void () player_rl_throw;
void () player_rl_melee;

void () player_uzi_throw;

void () player_sniper_melee;
void () player_sniper_throw;

//void()	player_nail1;
void()	player_nail2;
void()	muzzleflash;

void() W_Attack =
{
	float r;
	local float heat_multi, i;
	local vector source;
    local entity te, target;

	if (!W_CanFire (self)) {
		if (self.currentammo == 0) {
			self.br_burst = 0;	// r212: dry gun ends the burst
			if (self.reload_time > time)
				return;
			reload ();
			if (self.needler_heat > 0)
				self.needler_heat = 0;
			if (self.prifle_heat > 0)
				self.prifle_heat = 0;
		}
		return;
	}
	
	// r213: the Battle Rifle is semi-automatic -- one burst per trigger pull.
	// Without this, holding the button let the catch-up loop chain bursts
	// forever (2.42/s) instead of one burst per pull.
	if (self.weapon == WEAPON_BR && self.br_burst <= 0 && self.br_held)
	{
		self.attack_finished = time + 0.05;	// no spin: the loop re-enters
		return;
	}

	makevectors (self.v_angle);                 // calculate forward angle for velocity
	self.show_hostile = time + 1;   // wake monsters up

	if (self.weaponstate == WS_IDLE) // start delay
		self.delay = time + 0.1;

	// animations are dealt with here
	switch (self.weapon) 
	{
	case WEAPON_PISTOL:
		muzzleflash();
		//_bprint(ftos(self.weaponframe), "\n");
		self.weaponframe = 1;
		self.wepanim = 1;
		self.weaponframe_time = time + 0.1;
		break;
	case IT_SKULL:
		muzzleflash();
		self.weaponframe = 1;
		self.wepanim = 1;
		break;
	case IT_NAILGUN:
		muzzleflash();
		self.weaponframe = 1;
		self.wepanim = 1;
		break;
	case IT_SUPER_NAILGUN:
		self.weaponframe = WEAPON_SHOTGUN;
		player_nail2();
		/*
		muzzleflash();
		if (self.weaponframe == 0)
			self.weaponframe = 1;

		if (self.weaponframe & 1)
			player_nail1();
		else
			player_nail2();
		break;		
		*/
	case IT_GRENADE_LAUNCHER:
		// r212: this is WEAPON_SNIPER, and W_FireSniper already calls
		// muzzleflashsniper(). Falling through to the rocket case added a
		// SECOND, differently positioned flash sprite on every sniper shot.
		self.weaponframe = 1;
		break;
	case IT_ROCKET_LAUNCHER:
		self.weaponframe = 1;
		muzzleflash();
		//player_rocket1();
		break;
	case WEAPON_BR:
		muzzleflash2();
		self.weaponframe = 1;
		self.wepanim = 1;
		self.weaponframe_time = time + 0.1;
		break;
	case WEAPON_PPISTOL:
		// r200: semi-auto battery weapon.
		// r206: Halo trigger model. Holding the trigger does NOT fire -- it
		// charges. The shot comes on the RELEASE: a short hold snaps off one
		// bolt, a hold past a second fires the overcharge and vents the gun.
		// pp_held is the "the trigger was actually down" latch, so an idle
		// frame with a leftover charge can never fire by itself.
		r = 0.15;
		if (self.over_pp || self.bat_pp <= 0.0)
		{
			self.charge_pp = 0;
			self.pp_held = 0;
			self.weaponframe = 0;
			self.wepanim = 0;
			break;
		}
		if (self.button0)
		{
			self.pp_held = 1;
			// r207: the gun itself shows the charge. v_plpist.mdl frames
			// 5..13 are the emitter glow ramp (that is what the pre-r200
			// weaponheat ramp drove); 4 + 1..8 lands on exactly those.
			self.weaponframe = 5 + floor (self.charge_pp * 8);
			if (self.weaponframe > 13)
				self.weaponframe = 13;
			self.weaponframe_time = time + 0.2;
		}
		else if (self.pp_held)
		{
			self.pp_held = 0;
			if (self.charge_pp > 0.25)
			{
				/* r248: scaled release -- how long the trigger was held IS
				 * the damage. The full second still vents the gun. */
				W_FirePPCharge(self.charge_pp);
				if (self.charge_pp >= 1.0)
				{
					self.weaponframe = 16;  // r207: vent pose, cleared when over_pp ends
					r = 0.6;
				}
				else
					self.weaponframe = 1;
			}
			else
			{
				W_FirePPistol(1);
				self.weaponframe = 1;   // 0..3 is the firing animation
			}
			self.wepanim = 1;
			/* r277 (user: "make sure plasma pistol also doesnt have a western
			 * style yellow flash. its also alien tech"): muzzleflash() drew
			 * sprites/muzzleflashN.spr -- the same human powder flash the
			 * assault rifle uses. A covenant sidearm should not look like a
			 * musket. */
			self.charge_pp = 0;
			self.weaponframe_time = time + 0.1;
		}
		break;
	case WEAPON_SWORD:
		// See if we should perform a lunge
		makevectors (self.v_angle);
		source = self.origin + '0 0 16';
        te = findradius(source + v_forward*200, 200);
        while (te) {
            if ((te.classname == "player" || te.flags & FL_MONSTER) && te.health > 0 && te != self) {
                target = te;
                
            }
            te = te.chain;
        }
//		traceline (source, target, FALSE, self);
		
		if (target.classname == "player" && target.health > 0) {
            
            //set frame for right lunge animation
            self.weaponframe = 9;
            // calculate lunge direction
            float oldangle = anglemod(self.angles_y);
            float newangle = vectoyaw(target.origin - self.origin);
            float change = newangle - oldangle;
            
            //and make sure the range is sane - specifically adjust it so it can cope with the fact that angles wrap.
            while (change > 180)
                change = change - 360;
            while (change < -180)
                change = change + 360;
//            //now clamp the change to the maximum angle change allowed maxchange could be changepersec*frametime if your entity is thinking at a variable framerate.
            if (change < -90)
                change = -90;
            if (change > 90)
                change = 90;
            float tmp_yaw = anglemod(self.angles_y);
            
            //and calculate the new angle.
            newangle = oldangle + change;
            // make character turn to new angle
            self.ideal_yaw = newangle;
            
            self.yaw_speed = 35;
            
            ChangeYaw();
            tmp_yaw = anglemod(self.angles_y);
            
            
            self.fixangle = TRUE;
            // move forward
			self.velocity = v_forward*700;
            //play sound
            sound (self, CHAN_WEAPON, "weapons/sword.wav", 1, ATTN_NORM);
		}
		else {
			r = random();
			if (r < 0.5)
				self.weaponframe = 19;
			else
				self.weaponframe = 26;
            // sword not very good in quake. lets close some distance even if they miss
            self.velocity = v_forward*420;
            sound (self, CHAN_WEAPON, "weapons/sword.wav", 1, ATTN_NORM);
		}
		self.wepanim = 1;
		self.weaponframe_time = time + 0.1;
		break;
	case WEAPON_PRIFLE:
        if (self.exprifle >= 100) {
            self.wepanim = 0;
            self.exprifle = 99;
            W_UpdateAmmoCounts(self);
            self.weaponframe = 1;
            player_reload1();
            sound (self, CHAN_AUTO, "weapons/reload/overheat.wav", 1, ATTN_NORM);
        }
			
		self.weaponframe = 0; // todo: should it be 1? weird bug on pickup new weapon while holding plasma rifle
		self.wepanim = 1;
		self.weaponframe_time = time + 0.2 /*0.065*/;
		break;
	case WEAPON_PISTOL:
		muzzleflash();
		self.weaponframe = 1;
		self.wepanim = 1;
		self.weaponframe_time = time + 0.1;
		break;
    case WEAPON_SKULL:
		muzzleflash();
		self.weaponframe = 1;
		self.wepanim = 1;
		self.weaponframe_time = time + 0.1;
		break;
	default:
		muzzleflash();
		self.weaponframe = 1;
		self.wepanim = 1;
		self.weaponframe_time = time + 0.1;
		break;
	}

	SuperDamageSound();

	// firing is done here (r is used for round time instead of a temp here)
	switch (self.weapon)
	{
	case WEAPON_PISTOL:
		W_FirePistol ();
		r = 0.40;	// r213: Halo 3 Magnum = 2.5 rps (was 0.3 = 3.33)
		break;
	case WEAPON_SKULL:
		W_FireSkull ();
		r = 0.3;
		break;
	case WEAPON_SHOT:
		W_FireShotgun ();
		r = 0.75;	// r213: Halo 3 = 1.33 rps (was 1.0)
		break;
	case WEAPON_AR:
		W_FireAR();
		r = 0.10;	// r213: Halo 3 = 10 rps (was 0.11 = 9.09)
		break;
	case WEAPON_BR:
		// r212: 3-round burst. Begin a burst on a fresh pull, then space the
		// rounds 0.0667s apart (15 rounds/s, Halo 3); the last round of the
		// burst sets 0.2799s so bursts start every ~0.4133s (2.42/s).
		if (self.br_burst <= 0)
			self.br_burst = 3;
		self.br_held = 1;	// r213: semi-auto gate, cleared when the trigger lifts
		W_FireBR();
		self.br_burst = self.br_burst - 1;
		if (self.br_burst > 0)
			r = 0.0667;
		else
			r = 0.2799;
		break;
	case WEAPON_RL:
		W_FireRocket();
		r = 0.8;	// r213: Halo 3 = 1.25 rps (was 1.6)
		break;
	case WEAPON_UZI:
		W_FireUzi();
		r = 0.0667;	// r213: Halo 3 = 15 rps (was 0.06 = 16.7)
		break;
	case WEAPON_SNIPER:
		W_FireSniper();
		r = 0.7;	// r213: Halo 3 = 1.43 rps (was 0.8)
		break;
	case WEAPON_PPISTOL:
		//W_FirePPistol();
		r = 0.15;
		break;
	case WEAPON_SWORD:
        // W_FireSword is called in W_HandlePlayerFrame()
        //W_FireSword(0);
		r = 1.0;
		break;
	case WEAPON_NEEDLER:
		W_FireNeedler();
		if (self.needler_heat > 10)
			r = 0.07;
		else if (self.needler_heat > 5)
			r = 0.12;
		else
			r = 0.17;
		break;
	case WEAPON_PRIFLE:
		// r200: 6.0 -> 9.0 rounds per second as the gun heats up
		if (self.over_pr || self.bat_pr <= 0.0)
		{
			self.weaponframe = 0;
			self.wepanim = 0;
			break;
		}
		W_FirePlasmaRifle();
		r = 1.0 / (6.0 + 3.0 * self.heat_pr);
		break;
	}

		
	if (self.weaponstate == WS_IDLE)
		self.weaponstate = WS_FIRING1;

	// advance attack time
	if (self.attack_finished <= time)
		self.attack_finished = self.attack_finished + r;
		
	// Frikbot - reloading
	if (self.ishuman != TRUE) {
	//_bprint(ftos(self.currentammo),"\n");
		if (self.currentammo <= 0) {
			reload ();
			self.currentammo = 1;		// so he doesn't run to the player
			return;
		}
	}
};

/*
============
W_ChangeWeapon

============
*/
void() W_ChangeWeapon =
{
	local   float   fl;
	
	switch (self.impulse)
	{
	case 1:
		fl = IT_AXE;
		break;
	case 2:
		fl = IT_SHOTGUN;
		break;
	case 3:
		fl = IT_SUPER_SHOTGUN;
		break;
	case 4:
		fl = IT_NAILGUN;
		break;
	case 5:
		fl = IT_SUPER_NAILGUN;
		break;
	case 6:
		fl = IT_GRENADE_LAUNCHER;
		break;
	case 7:
		fl = IT_ROCKET_LAUNCHER;
		break;
	case 8:
		fl = IT_LIGHTNING;
		break;
	}
	
	
	if (!(self.items & fl))
	{       // don't have the weapon or the ammo
		sprint1 (self, PRINT_HIGH, "no weapon.\n");
		return;
	}
	
/*	if (!W_HasAmmo(fl))
	{       // don't have the ammo
		sprint1 (self, PRINT_HIGH, "not enough ammo.\n");
		return;
	}*/

//
// set weapon, set ammo
//
	W_WeaponSwitch (fl);
};

/*
============
CheatCommand
============
*/
void() CheatCommand =
{
      if (deathmatch || coop)
		return;

#ifndef IMPULSE9
	bprint("Impulse 9 disabled. Use Impulses 14 through 26 to spawn all weapons.\n");
#else
	self.ammo_rockets_real = 100;
	self.ammo_nails_real = 200;
	self.ammo_shells_real = 100;
	self.ammo_cells_real = 100;
	self.items |= IT_AXE |
		IT_SHOTGUN |
		IT_SUPER_SHOTGUN |
		IT_NAILGUN |
		IT_SUPER_NAILGUN |
		IT_GRENADE_LAUNCHER |
		IT_ROCKET_LAUNCHER |
		IT_LIGHTNING |
		IT_AXE |
		WEAPON_NEEDLER |
		WEAPON_PRIFLE |
		WEAPON_SKULL |
		IT_KEY1 | IT_KEY2;
	W_WeaponSwitch (IT_ROCKET_LAUNCHER);
#endif
};

/*
============
CycleWeaponCommand

Go to the next weapon with ammo
============
*/
void() CycleWeaponCommand =
{
	local float w, old;
	w = old = self.weapon;

    if (cvar("custom_secondary") == WEAPON_NONE) {
        return;
    }
	while (1)
	{
		switch (w) {
            case WEAPON_PPISTOL:
                w = WEAPON_PISTOL;
                break;
            case WEAPON_PISTOL:
                w = WEAPON_SHOT;
                break;
            case WEAPON_SHOT:
                w = WEAPON_AR;
                break;
            case WEAPON_AR:
                w = WEAPON_BR;
                break;
            case WEAPON_BR:
                w = WEAPON_UZI;
                break;
            case WEAPON_UZI:
                w = WEAPON_SNIPER;
                break;
            case WEAPON_SNIPER:
                w = IT_ROCKET_LAUNCHER;
                break;
            case IT_ROCKET_LAUNCHER:
                w = WEAPON_NEEDLER;
                break;
            case WEAPON_NEEDLER:
                w = WEAPON_PRIFLE;
                break;
            case WEAPON_PRIFLE:
                w = WEAPON_SKULL;
                break;
            case WEAPON_SKULL:
                w = WEAPON_SWORD;
                break;
            case WEAPON_SWORD:
                w = WEAPON_PPISTOL;
                break;
            default:
                bprint("ERROR: Weapon not found!\n");
		}
	
		// r212: BR ownership lives in .has_br, not in the .items bitmask
		if (w == WEAPON_BR)
		{
			if (self.has_br)
			{
				W_WeaponSwitch (w);
				return;
			}
		}
		else if ( (self.items & w) /*&& W_HasAmmo(w)*/ )
		{
			W_WeaponSwitch (w);
			return;
		}
		if (w == old)	/* cycled the whole chain with nothing to switch to */
			return;
	}

};

/*
============
CycleWeaponCommandBack

r237: same chain as CycleWeaponCommand, walked backwards. Mac bind:
MWHEELUP -> impulse 15 (down stays impulse 10), so scrolling up goes to the
previous weapon instead of forward like both directions used to.
============
*/
void() CycleWeaponCommandBack =
{
	local float w, old;
	w = old = self.weapon;

	if (cvar("custom_secondary") == WEAPON_NONE) {
		return;
	}
	while (1)
	{
		switch (w) {
			case WEAPON_PPISTOL:
				w = WEAPON_SWORD;
				break;
			case WEAPON_SWORD:
				w = WEAPON_SKULL;
				break;
			case WEAPON_SKULL:
				w = WEAPON_PRIFLE;
				break;
			case WEAPON_PRIFLE:
				w = WEAPON_NEEDLER;
				break;
			case WEAPON_NEEDLER:
				w = IT_ROCKET_LAUNCHER;
				break;
			case IT_ROCKET_LAUNCHER:
				w = WEAPON_SNIPER;
				break;
			case WEAPON_SNIPER:
				w = WEAPON_UZI;
				break;
			case WEAPON_UZI:
				w = WEAPON_BR;
				break;
			case WEAPON_BR:
				w = WEAPON_AR;
				break;
			case WEAPON_AR:
				w = WEAPON_SHOT;
				break;
			case WEAPON_SHOT:
				w = WEAPON_PISTOL;
				break;
			case WEAPON_PISTOL:
				w = WEAPON_PPISTOL;
				break;
			default:
				bprint("ERROR: Weapon not found!\n");
		}

		// r212: BR ownership lives in .has_br, not in the .items bitmask
		if (w == WEAPON_BR)
		{
			if (self.has_br)
			{
				W_WeaponSwitch (w);
				return;
			}
		}
		else if ( (self.items & w) )
		{
			W_WeaponSwitch (w);
			return;
		}
		if (w == old)
			return;
	}
};

/*
============
W_SelectLoadoutWeapon

r237: keys 1/2 on Mac = the two Custom Game Rules loadout slots, not fixed
weapon numbers. Both slots are CVAR_SERVERINFO cvars the server can read, so
the selection has to happen here rather than in the client bind.
============
*/
void(float secondary) W_SelectLoadoutWeapon =
{
	local float w;

	w = cvar(secondary ? "custom_secondary" : "custom_primary");

	if (w == WEAPON_NOT_SET)
	{
		// Start_Weapon treats an unset primary as the AR; an unset secondary
		// means the player carries no sidearm at all.
		if (secondary)
			return;
		w = WEAPON_AR;
	}
	if (w == WEAPON_NONE || w == IT_NONE)
		return;

	if (w == WEAPON_BR)
	{
		if (self.has_br)
			W_WeaponSwitch (WEAPON_BR);
		return;
	}
	if (w != 0 && (self.items & w))
		W_WeaponSwitch (w);
};

/*
============
ServerflagsCommand

Just for development
============
*/
void() ServerflagsCommand =
{
      if (deathmatch || coop)
		return;

	serverflags = serverflags * 2 + 1;
};

// self heal
void () Heal =
{
if (self.health >= (self.max_health - 10))
particle (self.origin, '0 0 15',110, ParticleScaled(10));
else
particle (self.origin, '0 0 10', 110, ParticleScaled(1));
	self.health = (self.health + 0.5);
};

// Solitude Reload
void () reload =
{
	
	if (self.reload_time > time)
		return;
	if ( (self.weapon == WEAPON_SHOT) && (self.weaponframe != 0) )
		return;
	if (self.armorvalue > 0 && self.currentammo != W_GetMaxClip(self.weapon, 1)) {
		switch (self.weapon) {
			case WEAPON_PISTOL:
			{
				sound (self, CHAN_WEAPON, "weapons/reload/pistol.wav", 1, ATTN_NORM);
				self.weaponframe = WEAPON_BIG;
				break;
			}
			case WEAPON_SHOT:
			{
				sound (self, CHAN_WEAPON, "weapons/reload/shottie.wav", 1, ATTN_NORM);
				self.weaponframe = 10;
				break;
			}
			case WEAPON_AR:
			{
				sound (self, CHAN_WEAPON, "weapons/reload/ar.wav", 1, ATTN_NORM);
				self.weaponframe = 6;
				break;
			}
			case WEAPON_SNIPER:
			{
				sound (self, CHAN_WEAPON, "weapons/reload/sniper.wav", 1, ATTN_NORM);
				self.weaponframe = 7;
				break;
			}
			case WEAPON_RL:
			{
				sound (self, CHAN_WEAPON, "weapons/reload/rocket.wav", 1, ATTN_NORM);
				self.weaponframe = 11;
				break;
			}
			case WEAPON_NEEDLER:
			{
				sound (self, CHAN_WEAPON, "weapons/reload/needler.wav", 1, ATTN_NORM);
				self.weaponframe = 5;
				break;
			}
			case WEAPON_PPISTOL:
			{
				return;			// No manual reload
			}
            case WEAPON_PRIFLE:
            {
                return; // No manual reload
            }
			default:
			{
				sound (self, CHAN_WEAPON, "weapons/reload/uzi.wav", 1, ATTN_NORM);
				self.weaponframe = 4;
				break;
			}
		}
		self.pfov = FOV_DEFAULT;
		Set_Zoom ( 0 );
		self.attack_finished = (time + 0.2);
		player_reload1 ();		// now that we set the start frame, begin the reload
	}
};
// ------------------------
void() bot_cam_think =
// ------------------------
{

	msg_entity = self;                         
	WriteByte (MSG_ONE, 5);    
	WriteEntity (MSG_ONE, self.goalentity);

	WriteByte (MSG_ONE, 10);  
	WriteAngle(MSG_ONE, self.goalentity.angles_x);    
	WriteAngle(MSG_ONE, self.goalentity.angles_y);    
	WriteAngle(MSG_ONE, self.goalentity.angles_z);

	self.angles = self.goalentity.angles;
	self.fixangle = TRUE;
	
	self.think = bot_cam_think;
	self.nextthink = time + 0.01;
};

// ------------------------
void() make_bot_cam =
// ------------------------
{

	self.goalentity = find(self.goalentity, classname, "player");

	if (self.goalentity.classname != "player" || self.goalentity.health <= 0)
		{
		msg_entity = self;                         
		WriteByte (MSG_ONE, 5);    
		WriteEntity (MSG_ONE, self);           
		WriteByte (MSG_ONE, 10);  
		WriteAngle(MSG_ONE, self.angles_x);    
		WriteAngle(MSG_ONE, self.angles_y);    
		WriteAngle(MSG_ONE, self.angles_z);
		bprint("Back into your body.\n");
		W_SetCurrentAmmo ();
		player_stand1 ();
		return;
		}

	self.weaponmodel = "";
	self.think = bot_cam_think;
	self.nextthink = time + 0.01;
	bprint("Looking through ");
	bprint(self.goalentity.netname);
	bprint("'s eyes.\n");

};
/*
============
ImpulseCommands

============
*/
void() ImpulseCommands =
{
	if (self.impulse == 203)
		make_bot_cam();
    switch (self.impulse) {
        case 1 .. 8:
            W_ChangeWeapon ();
            break;
        case 9:
            CheatCommand ();
            break;
        case 10:
            CycleWeaponCommand();
            pre_player_pull(self);
            break;
        case 15: // r237: previous weapon (Mac MWHEELUP)
            CycleWeaponCommandBack();
            pre_player_pull(self);
            break;
        case 16: // r237: loadout primary (Custom Game Rules > Primary Weapon)
            W_SelectLoadoutWeapon(0);
            pre_player_pull(self);
            break;
        case 17: // r237: loadout secondary (Custom Game Rules > Secondary Weapon)
            W_SelectLoadoutWeapon(1);
            pre_player_pull(self);
            break;
        case 11:
            WeaponZoom ();
            break;
        case 12:
        {
            // r212: dev/test hook -- give the Battle Rifle and switch to it.
            // Console: impulse 12 (the old cheat text claimed 14..26 exist).
            self.has_br = 1;
            self.items = self.items | IT_NAILS;
            self.ammo_br = W_GetMaxClip(WEAPON_BR, 1);
            self.exbr = W_GetMaxClip(WEAPON_BR, 0);
            W_WeaponSwitch(WEAPON_BR);
            stuffcmd (self, "cl_br 1\n");
            break;
        }
        case 14:
        {
            // r213: dev/test hook -- give the plasma pistol and switch to it.
            // Console: impulse 14. No map places a weapon_plasmapistol pickup,
            // so this is the only way to hold one without editing a map.
            self.items = self.items | WEAPON_PPISTOL;
            self.bat_pp = 1;		// battery: 1..0, never refilled
            self.heat_pp = 0;
            self.over_pp = 0;		// vent lock
            self.charge_pp = 0;
            self.pp_held = 0;
            W_WeaponSwitch(WEAPON_PPISTOL);
            break;
        }
        case 13:
            W_UpdateAmmoCounts(self);
            if (self.pickup_time > time) {
                self.canpickup_time = time + .1;
                return;
            }
            if (self.pickup_time > time) {
                self.canpickup_time = time + .1;
                return;
            }
    //		if (time < self.attack_finished)
    //			return;
            self.pfov = FOV_DEFAULT;
            Set_Zoom ( 0 );
            reload ();
            break;
        case 29: // melee
        {
            if (self.weapon == WEAPON_SWORD) {
                self.button0 = TRUE; // energy sword melee should just use the attack functions
            }
            self.pfov = FOV_DEFAULT;
            Set_Zoom ( 0 );
            pre_player_melee ();
            break;
        }
        case 27:
        {
            if (deathmatch == SWAT) {
                self.impulse = 11;
                return;
            }

            if (self.selnade == 1) {
                if (self.nade_lives <= 0)
                return;
                self.nade_lives = self.nade_lives;
                self.selnade = 0;
                NadeCounter(self);
                sound (self, CHAN_WEAPON, "weapons/grenpick.wav", 1, ATTN_NORM);

            }
            else
            {
                if (self.selnade == 0) {
                    if (self.plasma_lives <= 0)
                        return;
                    self.plasma_lives = self.plasma_lives;
                    self.selnade = 1;
                    NadeCounter(self);
                    sound (self, CHAN_WEAPON, "weapons/pbounce.wav", 1, ATTN_NORM);
                }
            }
            break;
        }

        case 28:	//Limiter for stopping a Nade throw if you don't have enough nades.
        {
            if (deathmatch == SWAT)
            {
                if (self.ishuman == TRUE)//Bots can't slowmo
                self.impulse = 39;
                return;
            }

            if (self.attack_finished > time)
                return;
            self.pfov = FOV_DEFAULT;
            Set_Zoom ( 0 );

            /* r112b: LB Melee (Options > Controls, cvar lb_melee, default on).
             * CheckMeleeRange() ran the W_Melee reach test this frame and
             * set self.melee_hint (same state drives the HUD prompt), so the
             * swap only fires when the swing would actually land. Sword and
             * SWAT are already excluded there — the sword's attack IS melee
             * and player_melee has no sword case (default would swallow both
             * the swing and the nade). */
            if (cvar ("lb_melee") != 0 && self.melee_hint != 0)
            {
                pre_player_melee ();
                return;
            }

            if (self.selnade == 0 && self.nade_lives == 0)
            {
                self.impulse = 27;
                return;
            }
            else if (self.selnade == 1 && self.plasma_lives == 0)
            {
                self.impulse = 27;
                return;
            }
            if (self.selnade == GRENADE_REGULAR)
            {
                if (self.nade_lives != 0)
                {
                pre_player_throw_grenade ();
                self.nade_lives -= 1;
                NadeCounter(self);
                return;
                }
                else
                centerprint (self, "No Grenades\n");
            } else {
                if (self.plasma_lives != 0) {
                    pre_player_throw_grenade ();
                    self.plasma_lives -= 1;
                    NadeCounter(self);
                    return;
                } else {
                    centerprint (self, "No Plasma Grenades\n");
                }
            }
            self.attack_finished = time + 2;
            break;
        }
        case 39:
        {

            if (SLOWMO_TOGGLE == OFF)
            {
                SLOWMO_TOGGLE = ON;
                self.slowmo_flags = SLOWMO_ABLE;
            }
            else
            {
                SLOWMO_TOGGLE = OFF;
                localcmd ("cl_overlay 0\n");
                localcmd ("cl_activate 0\n");
                localcmd ("host_framerate 0\n");
                Update_Slowmo(self);
                self.slowmo_flags = SLOWMO_UNABLE;
            }
        }
        break;
	}


	self.impulse = 0;
};

/*
============
W_HandlePlayerFrame

Handle player weapon model
============
*/
// ADDME: This function is actually very useful, but my lazy self is not making full use out of it.
// what shoudl be done in the future is allow this function to handle ALL first-person weapon anims
// including melee, throwgren, fire, etc. Right now it only handles a few weapons firing. The rest
// is done in player.qc >.<
// - avirox
void() W_HandlePlayerFrame =
{
	if (!self.weaponframe && !self.wepanim)
		return;
		
	if (self.weaponframe_time >= time)
		return;
	switch (self.weapon)
	{
	case WEAPON_PISTOL:
		if (self.weaponframe > 3)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 3)
			self.weaponframe = 0;
		//_bprint(ftos(self.weaponframe),"\n");
		break;
	case WEAPON_SKULL:
	self.wepanim = 0;	// No Current Animations
				self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 16)
			self.weaponframe = 0;
		break;
	case WEAPON_SHOT:
		if (self.weaponframe > 9)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 9)
			self.weaponframe = 0;
			
		//_bprint(ftos(self.weaponframe),"\n");
		break;
	case WEAPON_AR:
		if (self.weaponframe > 3)	
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 3)
			self.weaponframe = 0;
		break;
	case WEAPON_BR:
		// r212: same 0..3 fire cycle as the AR (v_br.mdl has 12 frames, the
		// reload count in player_br_reload walks past 3 and is left alone here)
		if (self.weaponframe > 3)
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 3)
			self.weaponframe = 0;
		break;
		
	case WEAPON_UZI:
		// cycle until fire button is released
		if (self.weaponframe > 3)	
			return;
		if (self.currentammo == 0) {
			self.weaponframe = 0;
			return;
		}
		if (self.weaponstate != WS_IDLE)
 		{
			self.weaponframe_time = time + 0.1;
  			self.weaponframe = self.weaponframe + 1;
  			if (self.weaponframe > 2)
  				self.weaponframe = 1;
  		}
  		else
  			self.weaponframe = 0;

		break;
	case WEAPON_RL:
		if (self.weaponframe > 11)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 10)
			self.weaponframe = 0;
		break;
	case WEAPON_SNIPER:
		if (self.weaponframe > 3)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 3)
			self.weaponframe = 0;
		break;
	case WEAPON_PPISTOL:
		if (self.weaponframe > 3)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 3)
			self.weaponframe = 0;
		break;
	case WEAPON_SWORD:
		if (self.weaponframe > 18 && self.weaponframe < 25) {			// Lunge attack
			self.weaponframe = self.weaponframe + 1;
			self.weaponframe_time = time + 0.1;
			if (self.weaponframe == 19)
				W_FireSword(1);
			if (self.weaponframe > 24)
				self.weaponframe = 41;
		}
		else if (self.weaponframe > 25 && self.weaponframe < 32) {
			self.weaponframe = self.weaponframe + 1;
			self.weaponframe_time = time + 0.1;
			if (self.weaponframe == 26)
				W_FireSword(0);
			if (self.weaponframe > 31)
				self.weaponframe = 41;
		} else if (self.weaponframe  >= 9 && self.weaponframe < 19) {
			self.weaponframe = self.weaponframe + 1;
			self.weaponframe_time = time + 0.1;
			if (self.weaponframe == 10)
				W_FireSword(0);			
			if (self.weaponframe > 18)
				self.weaponframe = 41;
		}
		break;
	case WEAPON_NEEDLER:
		if (self.weaponframe > 3)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 3)
			self.weaponframe = 0;
		break;
	case WEAPON_PRIFLE:
        if (self.weaponframe > 3)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
            return;
//        if (self.exprifle >= 100) {
//            self.wepanim = 0;
//            self.exprifle = 99;
//            W_UpdateAmmoCounts(self);
//            self.weaponframe = 1;
//            player_reload1();
//            #ifdef dppc
//            pointparticles(particleeffectnum("pr_OverHeat") ,self.origin, '0 0 1', 1);
//            #endif
            //sound (self, CHAN_AUTO, "weapons/Plsama Rifle/PR_overheat.wav", 1, ATTN_NORM);
//        }
			
		self.weaponframe = 1;
//		self.wepanim = 1;
		self.weaponframe_time = time + 0.2;
        if (self.weaponframe > 3)
            self.weaponframe = 0;
		break;
	default:
		// Solitude
		if (self.weaponframe > 4)		// assume that we're not firing and that animations should be handled in player.qc or elsewhere
			return;
		self.weaponframe = self.weaponframe + 1;
		self.weaponframe_time = time + 0.1;
		if (self.weaponframe > 6)
			self.weaponframe = 0;
	}
	
	self.wepanim = 0;	// turn hack off
};

/* r112b (user): LB-melee state — one gate for both the case 28 swap and the
 * HUD prompt. Same 64u/takedamage reach test as W_Melee, re-run every frame
 * from W_WeaponFrame (ahead of its attack_finished early-return, so it stays
 * fresh). Pushed to the client as cl_melee_range via stuffcmd -- exactly how
 * NadeCounter drives cl_plasmanade -- only when it CHANGES, so no per-frame
 * cbuf spam. */
void() CheckMeleeRange =
{
	local vector msrc;
	local float  on;

	on = 0;
	if (cvar ("lb_melee") != 0 && deathmatch != SWAT && self.weapon != WEAPON_SWORD)
	{
		makevectors (self.v_angle);
		msrc = self.origin + '0 0 16';
		traceline (msrc, msrc + v_forward * 64, FALSE, self);
		if (trace_fraction != 1 && trace_ent.takedamage != 0)
			on = 1;
	}
	if (on == self.melee_hint)
		return;
	self.melee_hint = on;
	if (self.ishuman == TRUE)
	{
		if (on)
			stuffcmd (self, "cl_melee_range 1\n");
		else
			stuffcmd (self, "cl_melee_range 0\n");
	}
};
/*
============
W_WeaponFrame

Called every frame so impulse events can be handled as well as possible
============
*/
void() W_WeaponFrame =
{
	local INTEGER scount;
	local float burst_fired;
	local float bmin;

	W_HandlePlayerFrame();
	Plasma_Tick();
	W_UpdateAmmoCounts(self);	// r201: battery/heat live on the HUD even when
								// the gun is not firing (spawn, switch, cooling)
	CheckMeleeRange ();	// r112b: lb-melee swap/prompt state, fresh before ImpulseCommands

	// r213: Halo bloom recovery -- every frame, firing or not
	bmin = W_BloomMin(self.weapon);
	if (self.bloom > bmin)
	{
		self.bloom = self.bloom - W_BloomRecover(self.weapon) * frametime;
		if (self.bloom < bmin)
			self.bloom = bmin;
	}

	if ((self.health < self.ohealth))
	{
		self.regen = (time + 3);
	}
	self.ohealth = self.health;
	if (((time > self.regen) && (self.health < self.max_health)) && deathmatch != SWAT)
	{
		Heal ();
	}	
	if (time < self.attack_finished)
		return;

	if (self.impulse)
		ImpulseCommands ();
	
	

// check for attack
	if (self.button0)
	{
		scount = 0;
		// play catchup but don't allow more than 4 shots per frame
		while (self.attack_finished <= time)
		{
			if (scount >= 4)
			{
				self.attack_finished = time;
				break;
			}

			W_Attack();
			scount++;
		}
	}
	else
	{
		burst_fired = 0;
		// r204: only the plasma pistol has a release-to-fire step; without
		// this gate a stale charge turned every weapon into a machine gun.
		if (self.weapon == WEAPON_PPISTOL
		    && (self.pp_held || self.charge_pp > 0)) {
			W_Attack();
		}
		// r212: a Battle Rifle burst finishes even if the trigger is released.
		// The gate at the top of this function already enforced the inter-round
		// spacing, so the attack_finished reset below must not run on a round
		// we just fired (it would turn the burst into a frame-rate machine gun).
		else if (self.weapon == WEAPON_BR && self.br_burst > 0)
		{
			W_Attack();
			burst_fired = 1;
		}
		if (self.needler_heat > 0)
			self.needler_heat = 0;
		if (self.prifle_heat > 0)
			self.prifle_heat = 0;
		if (!burst_fired)
		{
			self.attack_finished = time;
			self.weaponstate = WS_IDLE;
		}
		self.br_held = 0;	// r213: trigger is up -- the next pull starts a burst
	}
};

/*
========
SuperDamageSound

Plays sound if needed
========
*/
void() SuperDamageSound =
{
	if (self.super_damage_finished > time)
	{
		if (self.super_sound < time)
		{
			self.super_sound = time + 1;
			sound (self, CHAN_BODY, "items/damage3.wav", 1, ATTN_NORM);
		}
	}
	return;
};

/*
void() testfunction =
{
	local vector v;
	local float a, b, c;

	a = 2;
	b = 4;
	c = 6;
	a *= 2;
	b *= 2;
	c *= 2;
	v = '2 4 6';
	v *= 2;
	if (!a && !b && !c)
		return;

	if (!v)
		return;

	v_x = 23;

	if (self.health && self.ammo_shells && self.ammo_cells)
		return;
};
*/
 
// GOLD: this is now a wrapper for W_UpdateAmmoCounts
void () W_SetCurrentAmmo =
{
	self.weaponframe = 0;
	W_UpdateAmmoCounts(self);
	CheckModel();
}

 
