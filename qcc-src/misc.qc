
/*QUAKED info_null (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for spotlights, etc.
*/
//var void() info_null = SUB_Remove;

/*QUAKED info_notnull (0 0.5 0) (-4 -4 -4) (4 4 4)
Used as a positional target for lightning.
*/
void() info_notnull = {};

//============================================================================

float START_OFF = 1;

void() light_use =
{
	if (self.spawnflags & START_OFF)
	{
		lightstyle(self.style, "m");
		self.spawnflags = self.spawnflags - START_OFF;
	}
	else
	{
		lightstyle(self.style, "a");
		self.spawnflags = self.spawnflags | START_OFF;
	}
};

/*QUAKED light (0 1 0) (-8 -8 -8) (8 8 8) START_OFF
Non-displayed light.
Default light value is 300
Default style is 0
If targeted, it will toggle between on or off.
*/
void() light =
{
	if (!self.targetname)
	{       // inert light
		remove(self);
		return;
	}
	
	if (self.style >= 32)
	{
		self.use = light_use;
		if (self.spawnflags & START_OFF)
			lightstyle(self.style, "a");
		else
			lightstyle(self.style, "m");
	}
};

/*QUAKED light_fluoro (0 1 0) (-8 -8 -8) (8 8 8) START_OFF
Non-displayed light.
Default light value is 300
Default style is 0
If targeted, it will toggle between on or off.
Makes steady fluorescent humming sound
*/
void() light_fluoro =
{
	if (self.style >= 32)
	{
		self.use = light_use;
		if (self.spawnflags & START_OFF)
			lightstyle(self.style, "a");
		else
			lightstyle(self.style, "m");
	}
	
	precache_sound ("ambience/fl_hum1.wav");
	ambientsound (self.origin, "ambience/fl_hum1.wav", 0.5, ATTN_STATIC);
};

/*QUAKED light_fluorospark (0 1 0) (-8 -8 -8) (8 8 8)
Non-displayed light.
Default light value is 300
Default style is 10
Makes sparking, broken fluorescent sound
*/
void() light_fluorospark =
{
	if (!self.style)
		self.style = 10;

	precache_sound ("ambience/buzz1.wav");
	ambientsound (self.origin, "ambience/buzz1.wav", 0.5, ATTN_STATIC);
};

/*QUAKED light_globe (0 1 0) (-8 -8 -8) (8 8 8)
Sphere globe light.
Default light value is 300
Default style is 0
*/
void() light_globe =
{
	precache_model ("progs/s_light.spr");
	setmodel (self, "progs/s_light.spr");
	self.alpha = 0.5;
	makestatic (self);
};

void() FireAmbient =
{
	precache_sound ("ambience/fire1.wav");
// attenuate fast
	ambientsound (self.origin, "ambience/fire1.wav", 0.5, ATTN_STATIC);
};

/*QUAKED light_torch_small_walltorch (0 .5 0) (-10 -10 -20) (10 10 20)
Short wall torch
Default light value is 200
Default style is 0
*/
void() light_torch_small_walltorch =
{
	precache_model ("progs/flame.mdl");
	setmodel (self, "progs/flame.mdl");
	FireAmbient ();
	makestatic (self);
};

/*QUAKED light_flame_large_yellow (0 1 0) (-10 -10 -12) (12 12 18)
Large yellow flame ball
*/
void() light_flame_large_yellow =
{
	precache_model ("progs/flame2.mdl");
	setmodel (self, "progs/flame2.mdl");
	self.frame = 1;
	self.alpha = 0.5;
	FireAmbient ();
	makestatic (self);
};

/*QUAKED light_flame_small_yellow (0 1 0) (-8 -8 -8) (8 8 8) START_OFF
Small yellow flame ball
*/
void() light_flame_small_yellow =
{
	precache_model ("progs/flame2.mdl");
	setmodel (self, "progs/flame2.mdl");
	self.alpha = 0.5;
	FireAmbient ();
	makestatic (self);
};

/*QUAKED light_flame_small_white (0 1 0) (-10 -10 -40) (10 10 40) START_OFF
Small white flame ball
*/
void() light_flame_small_white =
{
	precache_model ("progs/flame2.mdl");
	setmodel (self, "progs/flame2.mdl");
	self.alpha = 0.5;
	FireAmbient ();
	makestatic (self);
};

//============================================================================


/*QUAKED misc_fireball (0 .5 .8) (-8 -8 -8) (8 8 8)
Lava Balls
*/

void() fire_fly =
{
	local vector vel;

	vel_x = (random() * 100) - 50;
	vel_y = (random() * 100) - 50;
	vel_z = self.speed + (random() * 200);

	PRJ_FireProjectile (world, "progs/lavaball.mdl", self.origin, vel, PE_NONE, 20, MOD_FIREBALL, 5);
	newmis.movetype = MOVETYPE_BOUNCE;
	newmis.alpha = 0.9;
	
	self.nextthink = time + (random() * 5) + 3;
	self.think = fire_fly;
};

void() misc_fireball =
{
	
	precache_model ("progs/lavaball.mdl");
	self.classname = "fireball";
	self.nextthink = time + 0.1 + (random() * 4.9);
	self.think = fire_fly;
	if (!self.speed)
		self.speed = 1000;
};

//============================================================================


/* r238 (user: "do fusion coils respawn? they should"): a destroyed coil used
 * to remove() itself, so the map was permanently short one piece of cover and
 * one chain-reaction starter. Keep the entity alive, hide it, and rebuild it
 * after COIL_RESPAWN_DELAY seconds -- same silent bring-back Halo does. */
float COIL_RESPAWN_DELAY = 30;

void() coil_respawn =
{
	self.classname = "misc_explobox";
	self.takedamage = DAMAGE_AIM;
	self.solid = SOLID_BBOX;
	self.movetype = MOVETYPE_TOSS;
	self.health = 20;
	self.velocity = '0 0 0';
	self.avelocity = '0 0 0';
	/* r258 (user: "they wont respawn"): come back where the box was placed,
	 * not wherever the corpse happened to land -- and as itself, not always
	 * as a fusion coil. */
	setorigin (self, self.coil_home);
	setmodel (self, self.coil_mdl);
	self.flags = self.flags | FL_ONGROUND;
	self.groundentity = world;
	self.think = coil_shove;
	self.nextthink = time + 0.25;
};

/* r256 (user: "does quake have any sense of physics? ... is it possible to
 * make floor guns, fusion coils, entities move when you walk into them?"):
 * walking into a TOSS bbox does not move it -- the player just stops against
 * it. So the coil polls for a player inside its own footprint and shoves
 * itself away, which reads as "you kicked it". 4 Hz, one findradius per coil. */
void() coil_shove =
{
	local entity p;
	local vector away;

	self.nextthink = time + 0.25;
	self.think = coil_shove;

	if (self.solid != SOLID_BBOX)
		return;

	p = findradius (self.origin, 56);
	while (p)
	{
		if ((p.flags & FL_CLIENT) && p.health > 0 && vlen(p.velocity) > 60)
		{
			away = self.origin - p.origin;
			away_z = 0;
			if (vlen(away) < 1)
				away = '1 0 0';
			self.velocity = normalize(away) * 110 + '0 0 90';
			/* r259: yaw, not roll -- '0 0 N' is ROLL in Quake's angle order and
		 * rolled the canister onto its side, right through the upright hull. */
			self.avelocity = '0 120 0';
			/* r257: same trap as the damage kick -- a resting box is
			 * FL_ONGROUND and TOSS will not integrate any velocity. */
			self.flags = self.flags - (self.flags & FL_ONGROUND);
			self.groundentity = world;
			return;
		}
		p = p.chain;
	}
};

/* r256 (user: "Chain reactions with air detonation"): a destroyed coil is no
 * longer an instant explosion. It goes inert, gets thrown away from whatever
 * killed it, tumbles, and detonates a fraction of a second later -- so a
 * chain reads as A pops -> B is launched -> B bursts in mid air -> C is
 * launched, instead of the whole line popping on one frame. */
void() barrel_explode =
{
	local entity corpse;
	local vector dir, up;

	self.takedamage = DAMAGE_NO;
	self.classname = "explo_box";
	self.health = 0;

	/* r258: the husk becomes inert scenery and is brought back at its spawn
	 * point after COIL_RESPAWN_DELAY. A separate debris entity does the
	 * flying and the mid-air burst, so a box that sails out of the world no
	 * longer takes the respawn with it (the engine removes entities that
	 * fall below -4096, and an invisible corpse never came back). */
	self.solid = SOLID_NOT;
	self.model = string_null;
	self.velocity = '0 0 0';
	self.avelocity = '0 0 0';
	self.flags = self.flags | FL_ONGROUND;

	if (deathmatch)
	{
		self.nextthink = time + COIL_RESPAWN_DELAY;
		self.think = coil_respawn;
	}
	else
		self.nextthink = 0;

	corpse = spawn ();
	corpse.classname = "coil_debris";
	/* r260 (user: "it still goes through walls"): the debris is NOT
	 * physics-simulated any more. The sv_phys instrumentation kept printing
	 * "hit frac 0.00 n 0 1 0" -- the swept box started already inside
	 * geometry ("startsolid"), and SV_Move then returns endpos == origin, so
	 * SV_PushEntity can never push an overlapping box back out: the canister
	 * rendered inside / through the wall. A traceline can never enter
	 * geometry, so the arc is integrated in QC and the burst happens exactly
	 * on the wall face. */
	corpse.movetype = MOVETYPE_BOUNCE;
	corpse.solid = SOLID_BBOX;
	corpse.effects = EF_FLAG1;	// r285: turn the tumble about the can's middle
	corpse.takedamage = DAMAGE_NO;
	corpse.enemy = self.enemy;
	corpse.owner = self.owner;
	setmodel (corpse, self.coil_mdl);
	/* r259 (user: "90% of its body sinks into the earth... checks at least
	 * part of it is not going through"): r258 passed self.mins/self.maxs to
	 * setsize, but those are progs-side variables the engine never fills in
	 * (there is no "mins"/"maxs" in fielddefs), so the debris got a ZERO
	 * hull -- a point trace that sinks through floors and slips through
	 * walls. Use the real hull for each prop model. */
	if (self.coil_mdl == "maps/b_exbox2.bsp")
		setsize (corpse, '0 0 0', '32 32 32');
	else
		setsize (corpse, '-10 -10 0', '10 10 48');
	setorigin (corpse, self.origin + '0 0 2');

	/* r283 (user: "im sick of the fusion coil always moving the same direction
	 * when I hit it. it should go away from the last trajectory bullet first of
	 * all, and second of all should have more than one animated path"): launch
	 * along the shot that killed it, with a random speed, a random sideways
	 * scatter and a random tumble, so no two coils fly the same arc. */
	up = '0 0 0';
	/* r283d (user: "halos flies up in the air spinning, yours spins around
	 * horizontally like someone is spinning it around"): a can shot at chest
	 * height with a mostly horizontal push skims the floor and pops on the
	 * first touch, which reads as one preset arc. Halo's can goes UP, so the
	 * launch is mostly vertical and the horizontal part only carries it. */
	up_z = 200 + random() * 200;	// profile: Z boost 200-400

	if (vlen (self.coil_dir) > 0.1)
	{
		dir = normalize (self.coil_dir);
		corpse.velocity = dir * (150 + random() * 200) + up;	// XY 150-350
		corpse.velocity_x = corpse.velocity_x + (random() - 0.5) * 90;
		corpse.velocity_y = corpse.velocity_y + (random() - 0.5) * 90;
	}
	else if (self.enemy != world && vlen (self.origin - self.enemy.origin) > 1)
	{
		/* r283: an explosion with no bullet behind it still throws the can
		 * away from whoever set it off. */
		dir = normalize (self.origin - self.enemy.origin);
		corpse.velocity = dir * (240 + random() * 120) + up;
	}
	else
		corpse.velocity = '0 0 0' + up * 1.6;

	/* r283d (user: "yours spins around horizontally like someone is spinning it
	 * around"): in Quake an entity's angles are an absolute orientation, so
	 * adding to angles_y every frame turns the can about the WORLD vertical --
	 * a turntable spin, which is what the old 180-480 yaw rate looked like.
	 * Pitch and roll are what read as tumbling end over end, so those lead now
	 * and yaw is a slow drift. */
	/* r284b (user: "why is it wiggling around?"): two large Euler rates at once
	 * do not compose into a rigid tumble -- Quake angles are an absolute
	 * pitch/yaw/roll triple, so a fast pitch plus a fast roll makes the can
	 * wobble around its own diagonal instead of turning over. One dominant
	 * axis is what reads as a real spin. */
	corpse.avelocity_x = 240 + random() * 160;	// pitch: the tumble
	corpse.avelocity_y = 20 + random() * 40;	// yaw: a slow drift
	corpse.avelocity_z = 0;				// no roll: it only wobbles
	/* r284: health doubles as the "blast has gone off" flag on the body, and
	 * the fuse is what staggers a chain instead of popping the whole row. */
	corpse.health = 0;
	corpse.coil_blast = time + 0.05 + random() * 0.12;
	corpse.attack_finished = time + 6;	// hard cap if it never settles
	corpse.think = coil_body_think;
	corpse.nextthink = time + 0.02;

	if (!deathmatch)
		remove (self);
};

/* r284 (user: "im okay with a fuse. and also trying bounce again"): the blast
 * happens where the can died, on a short per-can fuse, and the body flies on
 * afterwards -- Halo's coil bursts and the can itself sails away. The fuse also
 * staggers a chain: A bursts, B bursts a tenth of a second later, instead of
 * the whole row popping on one frame (what r256 was written to stop).
 *
 * The flight is the engine's own MOVETYPE_BOUNCE this time: SV_Physics_Toss
 * gives it gravity, a 1.5 backoff (about half the speed back off a surface),
 * avelocity spin and a natural stop once it comes down slower than 60 u/s.
 * r260 abandoned engine physics because a debris box that spawns already inside
 * geometry can never be pushed out -- this body is the coil that was resting on
 * the floor and is launched upward, so it starts in free space. */
void() coil_blast_now =
{
	local entity head;
	local vector blastdir;

	self.origin = self.origin + '0 0 8';

	head = findradius (self.origin, 280);
	while (head)
	{
		if (head != self && head.takedamage)
		{
			blastdir = head.origin - self.origin;
			blastdir_z = 0;
			if (vlen (blastdir) > 1)
				head.coil_dir = normalize (blastdir);
		}
		head = head.chain;
	}

	T_RadiusDamage (self, self.enemy, 200, 280, self, MOD_EXPLOBOX);

	/* r219/r246: the yellow fire sprite, three of them for the r268 blast. */
	CreateExplosion (self.origin + '0 0 32');
	CreateExplosion (self.origin + '26 0 46');
	CreateExplosion (self.origin + '-22 20 18');
};

void() coil_body_gone =
{
	remove (self);
};

void() coil_body_think =
{
	self.nextthink = time + 0.1;
	self.think = coil_body_think;

	if (!self.health && time >= self.coil_blast)
	{
		self.health = 1;
		coil_blast_now ();
		return;
	}

	/* Settled: the engine zeroes velocity and sets FL_ONGROUND when a bounce
	 * comes down slower than 60 u/s. Rest scorched for a moment, then go. */
	if (self.health && (self.flags & FL_ONGROUND) && vlen (self.velocity) < 1)
	{
		self.think = coil_body_gone;
		self.nextthink = time + 1.5;
		return;
	}

	if (time >= self.attack_finished)
	{
		self.think = coil_body_gone;
		self.nextthink = time;
	}
};

/*QUAKED misc_explobox (0 .5 .8) (0 0 0) (32 32 64)
TESTING THING
*/

void() misc_explobox =
{
	local float     oldz;
	
	self.solid = SOLID_BBOX;
	/* r256 (user: "Coils slide/tumble when shot or walked into"): these used
	 * to be MOVETYPE_NONE scenery. TOSS gives them gravity, and its physics
	 * step applies avelocity every frame, so a kicked coil visibly rolls
	 * while its bbox stays axis-aligned (the classic Quake look). The kick
	 * itself comes from T_Damage (Combat.qc) and coil_shove below. */
	self.movetype = MOVETYPE_TOSS;
	precache_model ("progs/Fusion_coil.mdl");
	setmodel (self, "progs/Fusion_coil.mdl");
	setsize (self, '-10 -10 0', '10 10 48');
	precache_sound ("weapons/r_exp3.wav");
	self.health = 20;
	self.th_die = barrel_explode;
	self.takedamage = DAMAGE_AIM;
	self.think = coil_shove;
	self.nextthink = time + 0.25;

	self.origin_z = self.origin_z + 2;
	oldz = self.origin_z;
	droptofloor();
	self.coil_home = self.origin;		// r258: where it comes back
	self.coil_mdl = "progs/Fusion_coil.mdl";	// r258: and as what
	if (oldz - self.origin_z > 250)
	{
		dprint ("item fell out of level at ");
		dprint (vtos(self.origin));
		dprint ("\n");
		remove(self);
	}
};




/*QUAKED misc_explobox2 (0 .5 .8) (0 0 0) (32 32 64)
Smaller exploding box, REGISTERED ONLY
*/

void() misc_explobox2 =
{
	local float     oldz;
	
	self.solid = SOLID_BBOX;
	self.movetype = MOVETYPE_NONE;
	precache_model2 ("maps/b_exbox2.bsp");
	setmodel (self, "maps/b_exbox2.bsp");
	setsize (self, '0 0 0', '32 32 32');
	precache_sound ("weapons/r_exp3.wav");
	self.health = 20;
	self.th_die = barrel_explode;
	self.takedamage = DAMAGE_AIM;

	self.origin_z = self.origin_z + 2;
	oldz = self.origin_z;
	droptofloor();
	self.coil_home = self.origin;		// r258: where it comes back
	self.coil_mdl = "maps/b_exbox2.bsp";	// r258: and as what
	if (oldz - self.origin_z > 250)
	{
		dprint ("item fell out of level at ");
		dprint (vtos(self.origin));
		dprint ("\n");
		remove(self);
	}
};

//============================================================================

float SPAWNFLAG_SUPERSPIKE      = 1;
float SPAWNFLAG_LASER = 2;

void() spikeshooter_use =
{
	if (self.spawnflags & SPAWNFLAG_LASER)
	{
		sound (self, CHAN_VOICE, "enforcer/enfire.wav", 1, ATTN_NORM);
		PRJ_FireProjectile(self,
			"progs/laser.mdl",
			self.origin,
			self.movedir * 600,
			PE_LASER,
			15,
			MOD_LASER,
			5);
		newmis.alpha = 0.5;
	}
	else
	{
		sound (self, CHAN_VOICE, "weapons/spike2.wav", 1, ATTN_NORM);
		if (self.spawnflags & SPAWNFLAG_SUPERSPIKE)
		{
			PRJ_FireProjectile(self,
				"progs/s_spike.mdl",
				self.origin,
				self.movedir * 500,
				PE_SUPERSPIKE,
				18,
				MOD_SUPERSPIKE,
				6);
		}
		else
		{
			PRJ_FireProjectile(self,
				"progs/spike.mdl",
				self.origin,
				self.movedir * 500,
				PE_SPIKE,
				9,
				MOD_SPIKE,
				6);
		}
	}
};

void() shooter_think =
{
	spikeshooter_use ();
	self.nextthink = time + self.wait;
	newmis.velocity = self.movedir * 500;
};


/*QUAKED trap_spikeshooter (0 .5 .8) (-8 -8 -8) (8 8 8) superspike laser
When triggered, fires a spike in the direction set in QuakeEd.
Laser is only for REGISTERED.
*/

void() trap_spikeshooter =
{
	SetMovedir ();
	self.use = spikeshooter_use;
	if (self.spawnflags & SPAWNFLAG_LASER)
	{
		precache_model2 ("progs/laser.mdl");
		
		precache_sound2 ("enforcer/enfire.wav");
		precache_sound2 ("enforcer/enfstop.wav");
	}
	else
		precache_sound ("weapons/spike2.wav");
};


/*QUAKED trap_shooter (0 .5 .8) (-8 -8 -8) (8 8 8) superspike laser
Continuously fires spikes.
"wait" time between spike (1.0 default)
"nextthink" delay before firing first spike, so multiple shooters can be stagered.
*/
void() trap_shooter =
{
	trap_spikeshooter ();
	
	if (self.wait == 0)
		self.wait = 1;
	self.nextthink = time + self.wait;
	self.think = shooter_think;
};



/*
===============================================================================


===============================================================================
*/

void() make_bubbles;
void() bubble_bob;

/*QUAKED air_bubbles (0 .5 .8) (-8 -8 -8) (8 8 8)

testing air bubbles
*/

noref var void() air_bubbles = SUB_Remove;

void() make_bubbles =
{
local entity    bubble;

	bubble = spawn();
	setmodel (bubble, "progs/s_bubble.spr");
	setorigin (bubble, self.origin);
	bubble.movetype = MOVETYPE_NOCLIP;
	bubble.solid = SOLID_NOT;
	bubble.velocity = '0 0 15';
	bubble.nextthink = time + 0.5;
	bubble.think = bubble_bob;
	bubble.classname = "bubble";
	bubble.frame = 0;
	bubble.bubble_state = 0;
	bubble.alpha = 0.4;
	setsize (bubble, '-8 -8 -8', '8 8 8');
	self.nextthink = time + random() + 0.5;
	self.think = make_bubbles;
};

void() bubble_split =
{
local entity    bubble;
	bubble = spawn();
	setmodel (bubble, "progs/s_bubble.spr");
	setorigin (bubble, self.origin);
	bubble.movetype = MOVETYPE_NOCLIP;
	bubble.solid = SOLID_NOT;
	bubble.velocity = self.velocity;
	bubble.nextthink = time + 0.5;
	bubble.think = bubble_bob;
	bubble.classname = "bubble";
	bubble.frame = 1;
	bubble.bubble_state = 10;
	setsize (bubble, '-8 -8 -8', '8 8 8');
	self.frame = 1;
	self.bubble_state = 10;
	if (self.waterlevel != 3)
		remove (self);
};

void() bubble_bob =
{
local float             rnd1, rnd2, rnd3;

	self.bubble_state = self.bubble_state + 1;
	if (self.bubble_state == 4)
		bubble_split();
	if (self.bubble_state == 20)
		remove(self);

	rnd1 = self.velocity_x + (-10 + (random() * 20));
	rnd2 = self.velocity_y + (-10 + (random() * 20));
	rnd3 = self.velocity_z + 10 + random() * 10;

	if (rnd1 > 10)
		rnd1 = 5;
	if (rnd1 < -10)
		rnd1 = -5;
		
	if (rnd2 > 10)
		rnd2 = 5;
	if (rnd2 < -10)
		rnd2 = -5;
		
	if (rnd3 < 10)
		rnd3 = 15;
	if (rnd3 > 30)
		rnd3 = 25;
	
	self.velocity_x = rnd1;
	self.velocity_y = rnd2;
	self.velocity_z = rnd3;
		
	self.nextthink = time + 0.5;
	self.think = bubble_bob;
};

/*~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>
~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~<~>~*/

/*QUAKED viewthing (0 .5 .8) (-8 -8 -8) (8 8 8)

Just for the debugging level.  Don't use
*/

noref var void() viewthing = SUB_Remove;

/*
==============================================================================

SIMPLE BMODELS

==============================================================================
*/

void() func_wall_use =
{       // change to alternate textures
	self.frame = 1 - self.frame;
};

/*QUAKED func_wall (0 .5 .8) ?
This is just a solid wall if not inhibitted
*/
void() func_wall =
{
	self.angles = '0 0 0';
	self.movetype = MOVETYPE_PUSH;  // so it doesn't get pushed by anything
	self.solid = SOLID_BSP;
	self.use = func_wall_use;
	setmodel (self, self.model);
};

/* r286 (user: "wondering if we can get that crate working"): a wooden crate
 * drawn as brushes in the map. The engine spawns any classname by looking up
 * a QC function of that name (pr_edict.c: ED_FindFunction("spawnfunc_%s")
 * first, then the bare classname), so this function existing is what makes
 * the class real. Static and solid; health/th_die goes here when crates
 * should break instead of just standing there.
 */
void() wooden_crate =
{
	if (self.model)
	{
		// Brush entity: the crate was drawn in the map, so it is lit by the
		// level and QC only has to make it solid.
		self.movetype = MOVETYPE_PUSH;	// static: nothing pushes it around
		self.solid = SOLID_BSP;
		setmodel (self, self.model);
		return;
	}

	/* r287 (user: "I dont get it. I have to make a box and texture it myself?"):
	 * no -- a point entity draws the shared 32x32x32 crate model, so placing a
	 * crate is one click in the editor. Its origin is the middle of its base,
	 * so it rests on the floor point it was placed at. */
	precache_model2 ("maps/b_woodcrate.bsp");
	setmodel (self, "maps/b_woodcrate.bsp");
	setsize (self, '-16 -16 0', '16 16 32');
	/* r289 (user: "after I jump onto them im slow"): MOVETYPE_NONE made the
	 * crate a box the player's own hull sits flush against -- top and side
	 * planes coplanar with the player box -- and every step re-clipped
	 * against them. MOVETYPE_PUSH is what Quake uses for solid things you
	 * stand on (the brush path below already used it). */
	self.movetype = MOVETYPE_PUSH;
	self.solid = SOLID_BBOX;
};


/*QUAKED func_illusionary (0 .5 .8) ?
A simple entity that looks solid but lets you walk through it.
*/
void() func_illusionary =
{
	self.angles = '0 0 0';
	self.movetype = MOVETYPE_NONE;
	self.solid = SOLID_NOT;
	setmodel (self, self.model);
	makestatic (self);
};

/*QUAKED func_episodegate (0 .5 .8) ? E1 E2 E3 E4
This bmodel will appear if the episode has allready been completed, so players can't reenter it.
*/
void() func_episodegate =
{
	if (!(serverflags & self.spawnflags))
		return;                 // can still enter episode

	self.angles = '0 0 0';
	self.movetype = MOVETYPE_PUSH;  // so it doesn't get pushed by anything
	self.solid = SOLID_BSP;
	self.use = func_wall_use;
	setmodel (self, self.model);
};

/*QUAKED func_bossgate (0 .5 .8) ?
This bmodel appears unless players have all of the episode sigils.
*/
void() func_bossgate =
{
	if ( (serverflags & 15) == 15)
	{
		remove(self);
		return;         // all episodes completed
	}
	self.angles = '0 0 0';
	self.movetype = MOVETYPE_PUSH;  // so it doesn't get pushed by anything
	self.solid = SOLID_BSP;
	self.use = func_wall_use;
	setmodel (self, self.model);
};

//============================================================================
/*QUAKED ambient_suck_wind (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_suck_wind =
{
	precache_sound ("ambience/suck1.wav");
	ambientsound (self.origin, "ambience/suck1.wav", 1, ATTN_STATIC);
};

/*QUAKED ambient_drone (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_drone =
{
	precache_sound ("ambience/drone6.wav");
	ambientsound (self.origin, "ambience/drone6.wav", 0.5, ATTN_STATIC);
};

/*QUAKED ambient_flouro_buzz (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_flouro_buzz =
{
	precache_sound ("ambience/buzz1.wav");
	ambientsound (self.origin, "ambience/buzz1.wav", 1, ATTN_STATIC);
};
/*QUAKED ambient_drip (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_drip =
{
	precache_sound ("ambience/drip1.wav");
	ambientsound (self.origin, "ambience/drip1.wav", 0.5, ATTN_STATIC);
};
/*QUAKED ambient_comp_hum (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_comp_hum =
{
	precache_sound ("ambience/comp1.wav");
	ambientsound (self.origin, "ambience/comp1.wav", 1, ATTN_STATIC);
};
/*QUAKED ambient_thunder (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_thunder =
{
	precache_sound ("ambience/thunder1.wav");
	ambientsound (self.origin, "ambience/thunder1.wav", 0.5, ATTN_STATIC);
};
/*QUAKED ambient_light_buzz (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_light_buzz =
{
	precache_sound ("ambience/fl_hum1.wav");
	ambientsound (self.origin, "ambience/fl_hum1.wav", 0.5, ATTN_STATIC);
};
/*QUAKED ambient_swamp1 (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_swamp1 =
{
	precache_sound ("ambience/swamp1.wav");
	ambientsound (self.origin, "ambience/swamp1.wav", 0.8, ATTN_NONE);
};
/*QUAKED ambient_swamp2 (0.3 0.1 0.6) (-10 -10 -8) (10 10 8)
*/
void() ambient_swamp2 =
{
	precache_sound ("ambience/swamp2.wav");
	ambientsound (self.origin, "ambience/swamp2.wav", 0.8, ATTN_NONE);
};
