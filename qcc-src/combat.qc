
void() info_player_start;
void(entity targ, entity attacker, INTEGER mod) ClientObituary;
void(entity inflictor, entity attacker, float damage, float radius, entity ignore, INTEGER mod) T_RadiusDamage;
void(entity inflictor, entity attacker, float damage, float radius, entity ignore, INTEGER mod) T_RadiusFullDamage;

#ifdef MONSTERS
void() monster_death_use;
void() FoundTarget;
#endif

//============================================================================

/*
============
CanDamage

Returns true if the inflictor can directly damage the target.  Used for
explosions and melee attacks.
============
*/
BOOL(entity targ, entity inflictor) CanDamage =
{
// bmodels need special checking because their origin is 0,0,0
	if (targ.movetype == MOVETYPE_PUSH)
	{
		traceline(inflictor.origin, 0.5 * (targ.absmin + targ.absmax), TRUE, self);
		if (trace_fraction == 1)
			return TRUE;
		if (trace_ent == targ)
			return TRUE;
		return FALSE;
	}
	
	traceline(inflictor.origin, targ.origin, TRUE, self);
	if (trace_fraction == 1)
		return TRUE;
	traceline(inflictor.origin, targ.origin + '15 15 0', TRUE, self);
	if (trace_fraction == 1)
		return TRUE;
	traceline(inflictor.origin, targ.origin + '-15 -15 0', TRUE, self);
	if (trace_fraction == 1)
		return TRUE;
	traceline(inflictor.origin, targ.origin + '-15 15 0', TRUE, self);
	if (trace_fraction == 1)
		return TRUE;
	traceline(inflictor.origin, targ.origin + '15 -15 0', TRUE, self);
	if (trace_fraction == 1)
		return TRUE;

	return FALSE;
};


/*
============
Killed
============
*/
void(entity targ, entity attacker, INTEGER mod) Killed =
{
	local entity oself;

	oself = self;
	self = targ;
	
	if (self.health < -99)
		self.health = -99;              // don't let sbar look bad if a player

	self.enemy = attacker;

	if (self.movetype == MOVETYPE_PUSH || self.movetype == MOVETYPE_NONE)
	{       // doors, triggers, etc
		self.th_die ();
		self = oself;
		return;
	}

// bump the monster counter
#ifdef MONSTERS
	if (self.flags & FL_MONSTER)
	{
		killed_monsters = killed_monsters + 1;
		WriteByte (MSG_ALL, SVC_KILLEDMONSTER);
		monster_death_use();
	}
#endif

	ClientObituary(self, attacker, mod);
	
	self.takedamage = DAMAGE_NO;
	self.touch = SUB_Null;
	self.effects = 0;

	self.th_die ();
	
	self = oself;
};

/*
OnSameTeam
*/
BOOL(entity targ, entity attacker) OnSameTeam = 
{
#ifndef NETQUAKE
	local string targteam;
	local string attackerteam;
#endif

	if (attacker == targ)
		return TRUE;

	if (targ.classname != "player" || attacker.classname != "player")
		return FALSE;

	if (coop)
		return TRUE;

	if (teamplay == 0)
		return FALSE;

#ifdef NETQUAKE
// NQ team check
	if (!targ.team)
		return FALSE;

	if (targ.team == attacker.team)
		return TRUE;
#else
// QW team check
	targteam = stringclientinfokey(targ, "team");
	attackerteam = stringclientinfokey(attacker, "team");

	if (targteam == "")
		return FALSE;

	if (targteam == attackerteam)
		return TRUE;
#endif

	return FALSE;
};

/*
DisallowFriendlyFire	
*/
BOOL(entity targ, entity attacker, INTEGER mod) DisallowFriendlyFire =
{
	if (targ == attacker && teamplay != 1)
		return FALSE;

	if (OnSameTeam(targ, attacker) && (teamplay == 1 || teamplay == 3))
		return TRUE;
	
	return FALSE;
}; 

/*
============
T_Damage

The damage is coming from inflictor, but get mad at attacker
This should be the only function that ever reduces health.
============
*/
void(entity targ, entity inflictor, entity attacker, float damage, INTEGER mod) T_Damage=
{
	local   vector  dir;
	local   entity  oldself;
	local   float   save;
	local   float   take;
	local   float   dd_bear;       // r124: damage-indicator bearing

	if (!targ.takedamage)
		return;

	/* r283c (user: "they still only seem to have one way they go"): a rocket,
	 * plasma bolt, needle or grenade IS the trajectory, but only hitscan goes
	 * through TraceAttack -- so a prop killed by a projectile had no direction
	 * and fell back to "away from the attacker", which is the same every time.
	 * Take the missile's own velocity as the push direction. */
	if (inflictor != world && inflictor != targ && vlen (inflictor.velocity) > 10)
		targ.coil_dir = normalize (inflictor.velocity);

// used by buttons and triggers to set activator for target firing
	damage_attacker = attacker;

// set mod
	damage_mod = mod;

// check for quad damage powerup on the attacker
	if (attacker.super_damage_finished > time && mod != MOD_SQUISH)
	{
		if (deathmatch == 4)
			damage = damage * 8;
		else
			damage = damage * 4;
	}

// save damage based on the target's armor level

	save = ceil(targ.armortype*damage);
	if (save >= targ.armorvalue)
	{
		save = targ.armorvalue;
		targ.armortype = 0;     // lost all armor
		targ.items = targ.items - (targ.items & (IT_ARMOR1 | IT_ARMOR2 | IT_ARMOR3));
	}
	
	targ.armorvalue = targ.armorvalue - save;
	take = ceil(damage-save);

// add to the damage total for clients, which will be sent as a single
// message at the end of the frame
// FIXME: remove after combining shotgun blasts?
	if (targ.flags & FL_CLIENT)
	{
		targ.dmg_take = targ.dmg_take + take;
		targ.dmg_save = targ.dmg_save + save;
		targ.dmg_inflictor = inflictor;
	}

	damage_inflictor = inflictor;        

// r124: directional damage indicator. The client has no idea who shot it, so
// work out the bearing relative to the victim's view here and ship it as a
// dmgdir stringcmd (0 = attacker dead ahead, positive = to the right).
	if (targ.ishuman && attacker != world && attacker != targ && take > 0)
	{
		dd_bear = vectoyaw(attacker.origin - targ.origin) - targ.v_angle_y;
		while (dd_bear > 180)
			dd_bear = dd_bear - 360;
		while (dd_bear < -180)
			dd_bear = dd_bear + 360;
		// r124: three plain stuffcmds, no strcat. In this build `strcat` does
		// not resolve to a real string builtin of the server VM, so the first
		// version shipped a bare number with no prefix and no newline: the
		// client printed `Unknown command "22.17...play"` and the indicator
		// never fired. The client accumulates stuffcmd text until it sees the
		// newline, so the three pieces arrive as one command line.
		stuffcmd(targ, "dmgdir ");
		stuffcmd(targ, ftos(dd_bear));
		stuffcmd(targ, "\n");
	}


// figure momentum add
	/* r256 (user: "add the same velocity += dir * damage * 1.75 knockback that
	 * players get"): loose physics props now take the kick too. Entities with
	 * takedamage == DAMAGE_NO return above, so items and gibs are unaffected. */
	if ( (inflictor != world) && (targ.movetype == MOVETYPE_WALK
		|| targ.movetype == MOVETYPE_TOSS || targ.movetype == MOVETYPE_BOUNCE) )
	{
		dir = targ.origin - (inflictor.absmin + inflictor.absmax) * 0.5;
		dir = normalize(dir);
		// Set kickback for smaller weapons
		//targ.velocity = targ.velocity + dir * damage * 8;
		targ.velocity = targ.velocity + dir * damage * 1.75;
		
		// Rocket Jump modifiers
		if (rj > 1 && attacker == targ) 
			if (targ.classname == "player")
				targ.velocity = targ.velocity + dir * damage * rj;

		/* r257 (user: "I cant push them and they dont fly anywhere"): a
		 * prop that was droptofloor()'d still carries FL_ONGROUND, and
		 * SV_Physics_Toss returns immediately while that flag is set -- so
		 * the velocity above was assigned and then never integrated. Lift
		 * the prop off the floor so the kick actually moves it. */
		if (targ.movetype == MOVETYPE_TOSS || targ.movetype == MOVETYPE_BOUNCE)
		{
			targ.flags = targ.flags - (targ.flags & FL_ONGROUND);
			targ.groundentity = world;
		}
	}



// check for godmode or invincibility
	if (targ.flags & FL_GODMODE)
		return;
	if (targ.invincible_finished >= time)
	{
		if (targ.invincible_sound < time)
		{
			sound (targ, CHAN_ITEM, "items/protect3.wav", 1, ATTN_NORM);
			targ.invincible_sound = time + 2;
		}
		return;
	}

// team play damage avoidance
	if (DisallowFriendlyFire(targ, attacker, mod))
		return;

// do the damage
	targ.health = targ.health - take;
    /* uncomment for damage logging
    bprint(attacker.netname);
    bprint("did [");
    bprint(ftos(take));
    bprint(" damage to ");
    bprint(targ.netname);
    bprint(" health=");
    bprint(ftos(targ.health));
    bprint("\n");
    */
	if (targ.health <= 0)
	{
		Killed (targ, attacker, mod);
		return;
	}

// react to the damage
	oldself = self;
	self = targ;

#ifdef MONSTERS
	if ( (self.flags & FL_MONSTER) && attacker != world)
	{
	// get mad unless of the same class (except for soldiers)
		if (self != attacker && attacker != self.enemy)
		{
			if ( (self.classname != attacker.classname) 
			|| (self.classname == "monster_army" ) )
			{
				if (self.enemy.classname == "player")
					self.oldenemy = self.enemy;
				self.enemy = attacker;
				FoundTarget ();
			}
		}
	}
#endif

	if (self.th_pain)
	{
		self.th_pain (attacker, take);
	}

	self = oldself;
};

/*
============
T_RadiusDamage
============
*/
void(entity inflictor, entity attacker, float damage, float radius, entity ignore, INTEGER mod) T_RadiusDamage =
{
	local   float   points;
	local   entity  head;
	local   vector  org;

	head = findradius(inflictor.origin, radius);
	
	while (head)
	{
		if (head != ignore)
		{
			if (head.takedamage)
			{
				org = head.origin + (head.mins + head.maxs)*0.5;
				points = 0.5*vlen (inflictor.origin - org);
				if (points < 0)
					points = 0;
				points = damage - points;
				
				if (head == attacker)
					points = points * 0.5;
				if (points > 0)
				{
					if (CanDamage (head, inflictor))
						T_Damage (head, inflictor, attacker, points, mod);
				}
			}
		}
		head = head.chain;
	}
};

/*
============
T_RadiusFullDamage
============
*/
void(entity inflictor, entity attacker, float damage, float radius, entity ignore, INTEGER mod) T_RadiusFullDamage =
{
    local   entity  head;
    local   vector  org;

    head = findradius(inflictor.origin, radius);

    while (head)
    {
        if (head != ignore) {
            if (head.takedamage) {
                org = head.origin + (head.mins + head.maxs) * 0.5;
                SpawnBlood(org, 20);
                if (CanDamage(head, inflictor))
                    T_Damage(head, inflictor, attacker, damage, mod);
            }
        }
        head = head.chain;
    }
};