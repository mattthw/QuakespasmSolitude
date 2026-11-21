
void() main =
{
// these are just commands the the prog compiler to copy these files

	precache_file ("progs.dat");
	precache_file ("gfx.wad");
	precache_file ("quake.rc");
	precache_file ("default.cfg");

	precache_file ("end1.bin");
	precache_file2 ("end2.bin");

	precache_file ("demo1.dem");
	precache_file ("demo2.dem");
	precache_file ("demo3.dem");

//
// these are all of the lumps from the cached.ls files
//
	precache_file ("gfx/palette.lmp");
	precache_file ("gfx/colormap.lmp");

	precache_file2 ("gfx/pop.lmp");

	precache_file ("gfx/complete.lmp");
	precache_file ("gfx/inter.lmp");

	precache_file ("gfx/ranking.lmp");
	precache_file ("gfx/vidmodes.lmp");
	precache_file ("gfx/finale.lmp");
	precache_file ("gfx/conback.lmp");
	precache_file ("gfx/qplaque.lmp");

	precache_file ("gfx/menudot1.lmp");
	precache_file ("gfx/menudot2.lmp");
	precache_file ("gfx/menudot3.lmp");
	precache_file ("gfx/menudot4.lmp");
	precache_file ("gfx/menudot5.lmp");
	precache_file ("gfx/menudot6.lmp");

	precache_file ("gfx/menuplyr.lmp");
	precache_file ("gfx/bigbox.lmp");
	precache_file ("gfx/dim_modm.lmp");
	precache_file ("gfx/dim_drct.lmp");
	precache_file ("gfx/dim_ipx.lmp");
	precache_file ("gfx/dim_tcp.lmp");
	precache_file ("gfx/dim_mult.lmp");
	precache_file ("gfx/mainmenu.lmp");
	
	precache_file ("gfx/box_tl.lmp");
	precache_file ("gfx/box_tm.lmp");
	precache_file ("gfx/box_tr.lmp");
	
	precache_file ("gfx/box_ml.lmp");
	precache_file ("gfx/box_mm.lmp");
	precache_file ("gfx/box_mm2.lmp");
	precache_file ("gfx/box_mr.lmp");
	
	precache_file ("gfx/box_bl.lmp");
	precache_file ("gfx/box_bm.lmp");
	precache_file ("gfx/box_br.lmp");
	
	precache_file ("gfx/sp_menu.lmp");
	precache_file ("gfx/ttl_sgl.lmp");
	precache_file ("gfx/ttl_main.lmp");
	precache_file ("gfx/ttl_cstm.lmp");
	
	precache_file ("gfx/mp_menu.lmp");
	
	precache_file ("gfx/netmen1.lmp");
	precache_file ("gfx/netmen2.lmp");
	precache_file ("gfx/netmen3.lmp");
	precache_file ("gfx/netmen4.lmp");
	precache_file ("gfx/netmen5.lmp");
	
	precache_file ("gfx/sell.lmp");
	
	precache_file ("gfx/help0.lmp");
	precache_file ("gfx/help1.lmp");
	precache_file ("gfx/help2.lmp");
	precache_file ("gfx/help3.lmp");
	precache_file ("gfx/help4.lmp");
	precache_file ("gfx/help5.lmp");

	precache_file ("gfx/pause.lmp");
	precache_file ("gfx/loading.lmp");

	precache_file ("gfx/p_option.lmp");
	precache_file ("gfx/p_load.lmp");
	precache_file ("gfx/p_save.lmp");
	precache_file ("gfx/p_multi.lmp");	
	
	//Crosshairs
	precache_file ("gfx/ch/ch_ar.lmp");	
	precache_file ("gfx/ch/ch_rar.lmp");
	precache_file ("gfx/ch/ch_smg.lmp");
	precache_file ("gfx/ch/ch_rsmg.lmp");
	
	//Menu stuff
	precache_file ("gfx/menu/multi_0.lmp");
	precache_file ("gfx/menu/multi_1.lmp");
	precache_file ("gfx/menu/options_0.lmp");
	precache_file ("gfx/menu/options_0.lmp");
	precache_file ("gfx/menu/help_0.lmp");
	precache_file ("gfx/menu/help_1.lmp");
	precache_file ("gfx/menu/quit_0.lmp");
	precache_file ("gfx/menu/quit_1.lmp");
	
	precache_file ("gfx/menu/mp/adhoc_0.lmp");
	precache_file ("gfx/menu/mp/adhoc_1.lmp");
	precache_file ("gfx/menu/mp/inf_0.lmp");
	precache_file ("gfx/menu/mp/inf_1.lmp");
	precache_file ("gfx/menu/mp/setup_0.lmp");
	precache_file ("gfx/menu/mp/setup_1.lmp");
	precache_file ("gfx/menu/mp/join_0.lmp");
	precache_file ("gfx/menu/mp/join_1.lmp");
	precache_file ("gfx/menu/mp/create_0.lmp");
	precache_file ("gfx/menu/mp/create_1.lmp");

	


// sounds loaded by C code
	precache_sound ("misc/menu1.wav");
	precache_sound ("misc/menu2.wav");
	precache_sound ("misc/menu3.wav");

	precache_sound ("ambience/water1.wav");
	precache_sound ("ambience/wind2.wav");

// shareware
	precache_file ("maps/start.bsp");

// registered
	precache_file2 ("gfx/pop.lmp");

	};

//=======================
/*QUAKED worldspawn (0 0 0) ?
Only used for the world entity.
Set message to the level name.
Set sounds to the cd track to play.

World Types:
0: medieval
1: metal
2: base
*/
//=======================
void() worldspawn =
{
	local float sol_grav, sol_ms;

	lastspawn = world;
	spotspawn = 0;

	BotInit();  // FrikBot
	ENG_Check();

	/* r181: VOICE_COUNT was only ever set to 1 and never cleared, so the
	 * match-start announcer played at most once per server session -- every
	 * later match was silent. Reset it with the map. */
	VOICE_COUNT = 0;

	sol_grav = cvar("sol_gravity");
	sol_ms = cvar("sol_maxspeed");

	if (sol_grav)
		cvar_set ("sv_gravity", ftos(sol_grav));
	else
		cvar_set ("sv_gravity", "340");

	if (sol_ms)
		cvar_set ("sv_maxspeed", ftos(sol_ms));
	else
		cvar_set ("sv_maxspeed", "200");
		
	cvar_set ("sv_maxvelocity", "10000");				// for the sniper projectile
#ifndef NETQUAKE
// custom map attributes
	if (self.model == "maps/e1m8.bsp")
		cvar_set ("sv_gravity", "100");
#endif				// for the sniper projectile

// the area based ambient sounds MUST be the first precache_sounds

// player precaches     
	W_Precache ();                  // get weapon precaches

// sounds used from C physics code
	precache_sound ("demon/dland2.wav");            // landing thud
	precache_sound ("misc/h2ohit1.wav");            // landing splash

// setup precaches allways needed
	precache_sound ("items/itembk2.wav");           // item respawn sound
	precache_sound ("player/plyrjmp8.wav");         // player jump
	precache_sound ("player/land.wav");                     // player landing
	precache_sound ("player/land2.wav");            // player hurt landing
	precache_sound ("player/drown1.wav");           // drowning pain
	precache_sound ("player/drown2.wav");           // drowning pain
	precache_sound ("player/gasp1.wav");            // gasping for air
	precache_sound ("player/gasp2.wav");            // taking breath
	precache_sound ("player/h2odeath.wav");         // drowning death
    precache_sound ("player/death1.wav");
    precache_sound ("player/death2.wav");
    precache_sound ("player/death3.wav");
    precache_sound ("player/birthday.wav");

	precache_sound ("misc/talk.wav");                       // talk
	precache_sound ("player/teledth1.wav");         // telefrag
	precache_sound ("misc/r_tele1.wav");            // teleport sounds
	precache_sound ("misc/r_tele4.wav");            // teleport sounds
	precache_sound ("misc/r_tele5.wav");            // teleport sounds
	precache_sound ("misc/r_tele2.wav");            // teleport sounds
	precache_sound ("misc/r_tele3.wav");            // teleport sounds
	precache_sound ("weapons/lock4.wav");           // ammo pick up
	precache_sound ("weapons/pkup.wav");            // weapon up
	precache_sound ("items/armor1.wav");            // armor up
	precache_sound ("weapons/lhit.wav");            //lightning
	precache_sound ("weapons/lstart.wav");          //lightning start
	precache_sound ("items/damage3.wav");

	precache_sound ("misc/power.wav");                      //lightning for boss

// player pain sounds

	precache_sound ("player/pain1.wav");

// player death sounds
	precache_sound ("player/beep1.wav");
	precache_sound ("player/beep2.wav");

	precache_sound ("boss1/sight1.wav");

// ax sounds    
	precache_sound ("weapons/ax1.wav");                     // ax swoosh
	precache_sound ("player/axhit1.wav");           // ax hit meat
	precache_sound ("player/axhit2.wav");           // ax hit world

	precache_sound ("player/h2ojump.wav");          // player jumping into water
	precache_sound ("player/slimbrn2.wav");         // player enter slime
	precache_sound ("player/inh2o.wav");            // player enter water
	precache_sound ("player/inlava.wav");           // player enter lava
	precache_sound ("misc/outwater.wav");           // leaving water sound

	precache_sound ("player/lburn1.wav");           // lava burn
	precache_sound ("player/lburn2.wav");           // lava burn

	precache_sound ("misc/water1.wav");                     // swimming
	precache_sound ("misc/water2.wav");                     // swimming

    precache_model ("progs/plyr.mdl");
	precache_model ("progs/player.mdl");
   //vwep start
	precache_model ("progs/player_nail.mdl");
	precache_model ("progs/player_shot.mdl");
	precache_model ("progs/player_snail.mdl");
	precache_model ("progs/player_sshot.mdl");
	precache_model ("progs/player_needler.mdl");
	precache_model ("progs/player_rocket.mdl");
	precache_model ("progs/player_sniper.mdl");
	precache_model ("progs/player_plasma.mdl");

	precache_model ("progs/eyes.mdl");
	precache_sound ("player/tornoff2.wav");

	precache_model ("progs/s_bubble.spr");  // drowning bubbles
	precache_model ("progs/s_explod.spr");  // sprite explosion

	precache_model ("progs/v_axe.mdl");
    precache_model ("progs/v_sword.mdl");
	precache_model ("progs/v_shot.mdl");
	precache_model ("progs/v_nail.mdl");
	precache_model ("progs/v_rock.mdl");
	precache_model ("progs/v_shot2.mdl");
	precache_model ("progs/v_nail2.mdl");

	precache_model ("progs/bolt.mdl");              // for lightning gun
	precache_model ("progs/bolt2.mdl");             // for lightning gun
	precache_model ("progs/bolt3.mdl");             // for boss shock
	precache_model ("progs/lavaball.mdl");  // for testing
	
	precache_model ("progs/missile.mdl");
	precache_model ("progs/grenade.mdl");
	precache_model ("progs/spike.mdl");
	precache_model ("progs/s_spike.mdl");

	precache_model ("progs/backpack.mdl");

	precache_model ("progs/zom_gib.mdl");

	precache_model ("progs/v_light.mdl");
	

//
// Setup light animation tables. 'a' is total darkness, 'z' is maxbright.
//

	// 0 normal
	lightstyle(0, "m");
	
	// 1 FLICKER (first variety)
	lightstyle(1, "mmnmmommommnonmmonqnmmo");
	
	// 2 SLOW STRONG PULSE
	lightstyle(2, "abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcba");
	
	// 3 CANDLE (first variety)
	lightstyle(3, "mmmmmaaaaammmmmaaaaaabcdefgabcdefg");
	
	// 4 FAST STROBE
	lightstyle(4, "mamamamamama");
	
	// 5 GENTLE PULSE 1
	lightstyle(5,"jklmnopqrstuvwxyzyxwvutsrqponmlkj");
	
	// 6 FLICKER (second variety)
	lightstyle(6, "nmonqnmomnmomomno");
	
	// 7 CANDLE (second variety)
	lightstyle(7, "mmmaaaabcdefgmmmmaaaammmaamm");
	
	// 8 CANDLE (third variety)
	lightstyle(8, "mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa");
	
	// 9 SLOW STROBE (fourth variety)
	lightstyle(9, "aaaaaaaazzzzzzzz");
	
	// 10 FLUORESCENT FLICKER
	lightstyle(10, "mmamammmmammamamaaamammma");

	// 11 SLOW PULSE NOT FADE TO BLACK
	lightstyle(11, "abcdefghijklmnopqrrqponmlkjihgfedcba");
	
	// styles 32-62 are assigned by the light program for switchable lights

	// 63 testing
	lightstyle(63, "a");
};

// r229: defined later in client.qc (progs.src loads world.qc first). The
// end-of-match check at the top of StartFrame calls all three.
void() NextLevel;
void() GotoNextMap;
float() TopTeamScore;

void() StartFrame =
{
	BotFrame(); // FrikBot
	timelimit = cvar("timelimit") * 60;
	fraglimit = cvar("fraglimit");
    teamlimit = cvar("teamlimit");
#ifdef NETQUAKE
	deathmatch = cvar("deathmatch");
	coop = cvar("coop");
	teamplay = cvar("teamplay");
#endif
	skill = cvar("skill");

#ifdef NETQUAKE
	// r131: publish the SERVER's mode in serverinfo. A client's own
	// deathmatch/teamplay cvars are just its local config, so the HUD of a
	// client on a dedicated host drew "Slayer" over a Team Slayer match.
	// framecount is still 0 on the first StartFrame of a map, so this runs once.
	if (framecount == 0) {
		if (teamplay)
			localcmd("serverinfo teamplay 1\n");
		else
			localcmd("serverinfo teamplay 0\n");
		if (deathmatch == 3)
			localcmd("serverinfo deathmatch 3\n");
		else if (deathmatch == 2)
			localcmd("serverinfo deathmatch 2\n");
		else
			localcmd("serverinfo deathmatch 1\n");
	}
#endif

#ifdef NETQUAKE
	// r229: end of match is detected here, in the server frame, instead of
	// only through CheckRules (PlayerPreThink). Bots are classname "player"
	// but BotPreFrame returns before CheckRules, so a bot winning a fraglimit
	// round used to leave the map running until the idle rotation below.
	// This also gives every round a readable ending: announce the limit and
	// the winner, then let the intermission show the scoreboard and camera.
	if (deathmatch && !intermission_running && nextmap == "") {
		local entity	me;
		local entity	best;
		local float		over;

		over = 0;
		if (timelimit && time >= timelimit)
			over = 1;
		else if (teamplay && teamlimit && TopTeamScore() >= teamlimit)
			over = 1;
		else if (fraglimit) {
			me = find(world, classname, "player");
			while (me != world) {
				if (me.frags >= fraglimit) {
					over = 1;
					break;
				}
				me = find(me, classname, "player");
			}
		}

		if (over) {
			if (timelimit && time >= timelimit)
				bprint("Timelimit hit.\n");
			else if (teamplay && teamlimit && TopTeamScore() >= teamlimit)
				bprint("Team limit hit.\n");
			else
				bprint("Fraglimit hit.\n");

			best = world;
			me = find(world, classname, "player");
			while (me != world) {
				if (best == world || me.frags > best.frags)
					best = me;
				me = find(me, classname, "player");
			}
			if (best != world) {
				bprint("GAME OVER: ");
				bprint(best.netname);
				bprint(" wins with ");
				bprint(ftos(best.frags));
				bprint(" frags.\n");
			}

			NextLevel();
		}
	}

	// r229: with no human connected nothing runs IntermissionThink, so the
	// intermission clock would never expire and a bot-only server would sit
	// on the finished map. Close the round here in that case.
	if (intermission_running && !rotation_done && cvar("sv_rotation")
		&& time >= intermission_exittime) {
		local entity	hp;
		local float		humans;

		humans = 0;
		hp = find(world, classname, "player");
		while (hp != world) {
			if (hp.ishuman == TRUE)
				humans = 1;
			hp = find(hp, classname, "player");
		}
		if (!humans) {
			rotation_done = 1;
			GotoNextMap();
		}
	}

	// r133: idle rotation. A round only ends through CheckRules, which runs in
	// PlayerPreThink -- and BotPreFrame returns before it for every bot, so a
	// server nobody joined sat on its starting map forever. Track when a human
	// was last connected and, once sv_rotate_empty seconds pass with none, hop
	// to the map named by the same `set <map> <nextmap>` hook GotoNextMap uses.
	//
	// Deliberately changelevel() and not NextLevel(): intermission is exited by
	// IntermissionThink inside PlayerPreThink, which has no players to run for.
	{
		local entity	pe;
		local string	nm;
		local float		idle;

		pe = find(world, classname, "player");
		while (pe != world) {
			if (pe.ishuman == TRUE)
				last_human_time = time;
			pe = find(pe, classname, "player");
		}

		idle = cvar("sv_rotate_empty");
		if (idle > 0 && time - last_human_time >= idle) {
			nm = stringserverinfokey(mapname);
			/* r233: samelevel pins a host to one map for GotoNextMap, but this
			 * idle hop walked the rotation chain anyway, so a pinned 1v1 server
			 * drifted off its map whenever it sat empty. Reload its own map. */
			if (cvar("samelevel") == 1)
				nm = mapname;
			if (nm != "") {
				bprint("idle rotation: ");
				bprint(mapname);
				bprint(" -> ");
				bprint(nm);
				bprint("\n");
				changelevel(nm);
			}
			last_human_time = time + 5;	// don't re-issue while it changes
		}
	}
#endif

	framecount = framecount + 1;
};
void() func_rotating =

{

	self.solid = SOLID_BSP;

	self.movetype = MOVETYPE_PUSH;

	setorigin (self, self.origin);

	setmodel (self, self.model);

	self.classname = "func_rotating";

	setsize (self, self.mins, self.maxs);



	if (!self.speed)

		self.speed = 100;



	if (self.spawnflags & 2) // reverse direction

		self.speed = 0 - self.speed;



	if (self.spawnflags & 64) // not solid

		self.solid = SOLID_NOT;



	if (self.spawnflags & 4)

	{

		self.avelocity_z = self.speed;

		self.avelocity_x = 0;

		self.avelocity_y = 0;

	}

	else if (self.spawnflags & 8)

	{

		self.avelocity_z = 0;

		self.avelocity_x = self.speed;

		self.avelocity_y = 0;

	}

	else

	{

		self.avelocity_z = 0;

		self.avelocity_x = 0;

		self.avelocity_y = self.speed;

	}

};
