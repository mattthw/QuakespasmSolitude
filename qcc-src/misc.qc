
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
	corpse.movetype = MOVETYPE_NONE;
	corpse.solid = SOLID_NOT;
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
	up_z = 320 + random() * 260;

	if (vlen (self.coil_dir) > 0.1)
	{
		dir = normalize (self.coil_dir);
		corpse.velocity = dir * (120 + random() * 180) + up;
		corpse.velocity_x = corpse.velocity_x + (random() - 0.5) * 180;
		corpse.velocity_y = corpse.velocity_y + (random() - 0.5) * 180;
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
	corpse.avelocity_x = 260 + random() * 260;	// pitch: end over end
	corpse.avelocity_y = 60 + random() * 120;	// yaw: slow drift only
	corpse.avelocity_z = 200 + random() * 240;	// roll: also end over end
	corpse.think = coil_debris_fly;
	corpse.cnt = 0;						// r261: bounces so far
	/* r283d: with the vertical pop the can needs longer in the air before it
	 * bursts, or it detonates on the way up. */
	corpse.attack_finished = time + 0.55 + random() * 0.5;
	corpse.nextthink = time + 0.02;

	if (!deathmatch)
		remove (self);
};

/* r260: per-frame ballistic step. Gravity is integrated by hand (800 u/s^2),
 * the move is swept with a traceline so the debris can never end up inside a
 * wall, and the burst happens at the impact point. A 0.25-0.55 s fuse keeps
 * the r256 chain readable: A pops -> B is launched -> B bursts in mid air.
 * r261 (user: "ricochet"): a wall hit now reflects the velocity about the
 * surface normal at 55% speed instead of detonating; the canister only bursts
 * on the ground or when the fuse runs out. */
void() coil_debris_fly =
{
	local vector	step;
	local float		dt, dot;

	dt = 0.02;

	self.velocity_z = self.velocity_z - 800 * dt;
	step = self.velocity * dt;

	traceline (self.origin, self.origin + step, FALSE, self);
	if (trace_fraction < 1)
	{
		/* Back one unit out along the normal before doing anything else:
		 * leaving the origin exactly on the face makes the next trace start
		 * inside the brush, which is the startsolid trap r260 was written to
		 * avoid. */
		setorigin (self, trace_endpos + trace_plane_normal * 1);

		if (trace_plane_normal_z > 0.7 || self.cnt >= 3)
		{
			self.think = coil_debris_detonate;
			self.nextthink = time;
			return;
		}

		dot = self.velocity_x * trace_plane_normal_x
			+ self.velocity_y * trace_plane_normal_y
			+ self.velocity_z * trace_plane_normal_z;
		/* r262 (user: "how come they dont fly or spin as much now"): the
		 * 0.55 restitution plus the floor-equals-detonate rule killed the
		 * flight almost immediately. Bounce off floors as well, and keep
		 * more energy, so a coil skips across the ground before it bursts. */
		self.velocity = (self.velocity - trace_plane_normal * (2 * dot)) * 0.72;
		if (trace_plane_normal_z > 0.7)
			self.velocity_z = self.velocity_z + 70;	// hop instead of scrape
		else
			self.velocity_z = self.velocity_z + 40;
		self.cnt = self.cnt + 1;
		self.nextthink = time + 0.02;
		return;
	}

	setorigin (self, self.origin + step);
	/* r262: tumble on all three axes -- a single slow yaw read as sliding. */
	/* r283: spin at the rates this can was launched with, so the tumble is
	 * different every time instead of the same 150/320/90 every can. */
	self.angles_x = self.angles_x + self.avelocity_x * dt;
	self.angles_y = self.angles_y + self.avelocity_y * dt;
	self.angles_z = self.angles_z + self.avelocity_z * dt;

	if (time >= self.attack_finished)
	{
		self.think = coil_debris_detonate;
		self.nextthink = time;
		return;
	}
	self.nextthink = time + 0.02;
};

void() coil_debris_detonate =
{
	local entity head;
	local vector blastdir;

	/* r268 (user: "fusion coils need bigger blast radius & damage (and
	 * therefore blast effect)"): the canister was a 160/200 pop that only
	 * killed inside 120 units. 200 damage over a 280 radius is lethal within
	 * 200 units (T_RadiusDamage subtracts 0.5*distance) and still bites at the
	 * edge, so a coil is worth shooting next to someone again.
	 * The blast point is lifted out of the surface it landed on first: a
	 * detonation traced from a point inside the floor face starts solid and
	 * CanDamage then throws the whole splash away (the r267 rocket trap). */
	self.origin = self.origin + '0 0 8';
	/* r283b (user: "the other got triggered by the first one, and followed its
	 * path"): a chained can was thrown away from whoever fired the original
	 * shot, so the whole chain flew one way. A blast pushes things away from
	 * ITSELF -- tag everything in range with that radial direction and
	 * barrel_explode will use it. */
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
	// r219 (user: "I like fire bc its a yellow coil not blue"): keep the fire
	// look, but TE_explosion also asked the client for the stock 1024-particle
	// fireball (5 s lifetime) + a 350-radius dlight on top of the sprite. Call
	// the sprite and sound directly: same explosion, no wall of particles, and
	// chain-reacting coils stay readable (and cheap on Vita).
	/* r246 (user: "the fusion coils are yellow green and should explode
	 * yellow. not related to plasma weapon at all"): r244 wrongly swapped
	 * this to CreatePlasmaExplosion. Reverted to the fire explosion -- this
	 * is the r219 decision too ("I like fire bc its a yellow coil"). */
	CreateExplosion (self.origin + '0 0 32');
	/* r268: the fireball has to match the bigger blast. Two more sprites
	 * offset around the core read as one wide burst at no real cost (still
	 * three s_explod sprites, no 1024-particle TE_EXPLOSION -- the r219 rule
	 * that keeps chain reactions readable and cheap on the Vita). */
	CreateExplosion (self.origin + '26 0 46');
	CreateExplosion (self.origin + '-22 20 18');

	/* r258: this entity is the flying corpse, not the prop -- the husk
	 * handles the respawn, so the debris simply goes away. */
	remove (self);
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
