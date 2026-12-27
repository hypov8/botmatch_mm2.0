///////////////////////////////////////////////////////////////////////
//
//  ACE - Quake II Bot Base Code
//
//  Version 1.0
//
//  This file is Copyright(c), Steve Yeager 1998, All Rights Reserved
//
//
//	All other files are Copyright(c) Id Software, Inc.
//
//	Please see liscense.txt in the source directory for the copyright
//	information regarding those files belonging to Id Software, Inc.
//	
//	Should you decide to release a modified version of ACE, you MUST
//	include the following text (minus the BEGIN and END lines) in the 
//	documentation for your modification.
//
//	--- BEGIN ---
//
//	The ACE Bot is a product of Steve Yeager, and is available from
//	the ACE Bot homepage, at http://www.axionfx.com/ace.
//
//	This program is a modification of the ACE Bot, and is therefore
//	in NO WAY supported by Steve Yeager.

//	This program MUST NOT be sold in ANY form. If you have paid for 
//	this product, you should contact Steve Yeager immediately, via
//	the ACE Bot homepage.
//
//	--- END ---
//
//	I, Steve Yeager, hold no responsibility for any harm caused by the
//	use of this source code, especially to small children and animals.
//  It is provided as-is with no implied warranty or support.
//
//  I also wish to thank and acknowledge the great work of others
//  that has helped me to develop this code.
//
//  John Cricket    - For ideas and swapping code.
//  Ryan Feltrin    - For ideas and swapping code.
//  SABIN           - For showing how to do true client based movement.
//  BotEpidemic     - For keeping us up to date.
//  Telefragged.com - For giving ACE a home.
//  Microsoft       - For giving us such a wonderful crash free OS.
//  id              - Need I say more.
//  
//  And to all the other testers, pathers, and players and people
//  who I can't remember who the heck they were, but helped out.
//
///////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////
//
//  acebot_spawn.c - This file contains all of the 
//                   spawing support routines for the ACE bot.
//
///////////////////////////////////////////////////////////////////////

#include "../g_local.h" //DIR_SLASH
#include "../m_player.h" //DIR_SLASH
#include "acebot.h"

// BEGIN HITMEN
#include "../g_hitmen.h" //DIR_SLASH
// END

typedef struct cvarTmp_s
{
	char name[64];
	char value[32];
} cvarTmp_t;

cvarTmp_t curCvar[10]; //temp set cvars from <level>.cfg
int cvarCount = 0;
bot_skin_t randomBotSkins[64];


void ACESP_ConfigCvarReset()
{
	int i;
	for (i = 0; i < cvarCount; i++)
	{
		gi.cvar_forceset(curCvar[i].name, curCvar[i].value);
	}

	cvarCount = 0; //just incase
}

///////////////////////////////////////////////////////////////////////
// Had to add this function in this version for some reason.
// any globals are wiped out between level changes....so
// load the bots from a file.
//
// Side effect/benifit are that the bots persist between games.
///////////////////////////////////////////////////////////////////////
void ACESP_LoadBots()
{
	FILE *pIn;
	char buffer[MAX_STRING_LENGTH], tmpStr1[128], tmpStr2[128];
	cvar_t	*game_dir, *map_name, *tmp;
	char filename[MAX_QPATH], *dir;
	char *line, *token;
	bot_skin_t player; // name, skin, team, skill;


	//hypo mod folder for bots dir
	map_name = gi.cvar("mapname", "", 0);
	game_dir = gi.cvar("game", "", 0);
	dir = game_dir->string[0] ? game_dir->string : "main";

	//check for individual bot config
	Com_sprintf(filename, sizeof(filename), 
		"%s/bots/%s.cfg", 
		dir, map_name->string); // botmatch/bots/mapname.cfg

	pIn = fopen(filename, "r");
	if (pIn == NULL)
	{	
		//check for default bot config
		Com_sprintf(filename, sizeof(filename), 
			"%s/bots/_default.cfg", 
			dir);
		pIn = fopen(filename, "r");
		if (pIn == NULL)
		{
			gi.dprintf(" ACE: Failed to open %s.\n", filename);
			return; // bail
		}
	}

	cvarCount = 0;
	while (fgetline(pIn, buffer))
	{
		line = buffer;

		token = COM_Parse(&line);
		if (token[0] == '\0')
			continue;
		/*{
			if (i != 2 && i != 3) //allow null skin and null team
				break;
		}*/

		//per level cvars
		if (!Q_strcasecmp(token, "cvarset"))
		{
			if (cvarCount >= 10)
				continue;

			//cvar
			token = COM_Parse(&line);
			if (token[0] == '\0')
				continue;
			strcpy(tmpStr1, token);

			//value
			token = COM_Parse(&line);
			if (token[0] == '\0')
				continue;
			strcpy(tmpStr2, token);

			//get orig value
			tmp = gi.cvar(tmpStr1, "0", 0);
			strncpy(curCvar[cvarCount].name, tmp->name, 64);
			strncpy(curCvar[cvarCount].value, tmp->string, 32);
			curCvar[cvarCount].name[63] = 0;
			curCvar[cvarCount].value[31] = 0;

			//force cvar update
			gi.cvar_forceset(tmpStr1, tmpStr2);

			cvarCount++;
			continue;
		}


		//<name>
		strcpy(player.name, token);

		//<skin>
		token = COM_Parse(&line);
		if (token[0] == '\0')
			strcpy(player.skin, "");
		else
			strcpy(player.skin, token);

		//<team>
		token = COM_Parse(&line);
		if (token[0] == '\0' || (int)sv_bot_auto_team->value != 0) //force team to auto
			strcpy(player.team, "");
		else
			strcpy(player.team, token);

		//<skill>
		token = COM_Parse(&line);
		if (token[0] == '\0')
			player.skill = 1.0f;
		else
			player.skill = (float)atof((const char *)token);
			

		if (player.skill > 2) 
			player.skill = 2;
		else if (player.skill < 0.0f) 	
			player.skill = 0.0f;

		if (teamplay->value) // name, skin, team 
			ACESP_SpawnBot(
				player.name,
				player.skin,
				player.team,
				player.skill); //sv addbot thugBot "male_thug/009 031 031" dragon
		else // name, skin			
			ACESP_SpawnBot(
				player.name,
				player.skin,
				"\0",
				player.skill); //sv addbot thugBot "male_thug/009 031 031"
	}

	fclose(pIn);
}

void ACESP_CheckSpawnBots()
{
	if (!level.bots_spawned)
	{
		int i, count = 0;
		edict_t	*doot;

		//hypov8 allows to add 1 bot and rest will join. with no players
		for_each_player_inc_bot(doot, i)
		{
			count++;
		}

		if (count)		
		{
			ACESP_LoadBots();
			level.bots_spawned = true;
		}
	}
}

static  void ACESP_PutClientInServer(edict_t *bot, qboolean respawn, int team);

///////////////////////////////////////////////////////////////////////
// Called by PutClient in Server to actually release the bot into the game
// Keep from killin' each other when all spawned at once
///////////////////////////////////////////////////////////////////////
static void ACESP_HoldSpawn(edict_t *self)
{
	//ACESP_Respawn(self);

	if (!(level.modeset == MATCH || level.modeset == PUBLIC))
	{
		self->deadflag = 0;
		gi.dprintf("bot respawned after match\n");
		return; //hypov8 dont respawn, fixes last person dying loosing there mouse pitch
	}

	if (teamplay->value)
		ACESP_PutClientInServer(self, true, self->client->pers.team);
	else
		ACESP_PutClientInServer(self, true, 0);

	// add a teleportation effect
	self->s.event = EV_PLAYER_TELEPORT;

	// hold in place briefly
	self->client->ps.pmove.pm_flags = PMF_TIME_TELEPORT;
	self->client->ps.pmove.pm_time = 14;

	self->client->respawn_time = level.time; // +5;//hypov8 add 5 secs to respawn


	safe_bprintf (PRINT_MEDIUM, "%s entered the game\n", self->client->pers.netname);
}



/*
===========
ACESP_ClientConnect

Called when a player begins connecting to the server.
The game can refuse entrance to a client by returning false.
If the client is allowed, the connection process will continue
and eventually get to ClientBegin()
Changing levels will NOT cause this to be called again, but
loadgames will.
============
*/
static void ACESP_ClientConnect(edict_t *ent, char *userinfo)
{
	char *bestWepName = '\0';

	//hypov8 add randomness to best wep when connected. each map
	ent->acebot.randomWeapon = rand() % 3;
	//hypo another random, try make hmg more domanant
	if (ent->acebot.randomWeapon != 0)
		ent->acebot.randomWeapon = rand() % 3;

	switch (ent->acebot.randomWeapon)
	{
	case 0: bestWepName = "Heavy machinegun"; break;
	case 1: bestWepName = "Bazooka"; break;
	case 2: bestWepName = "Tommygun"; break;
	}

	gi.dprintf("%s (bestwep: %s)\n", ent->client->pers.netname, bestWepName);

	if (password->string[0])
		Info_SetValueForKey(userinfo, "password", password->string);


	// add bot's name/skin/hand to userinfo
	Info_SetValueForKey(userinfo, "ver", "121");
	Info_SetValueForKey(userinfo, "fov", "90");
	Info_SetValueForKey(userinfo, "rate", "25000");
	Info_SetValueForKey(userinfo, "extras", "0000");
	Info_SetValueForKey(userinfo, "gl_mode", "1");
	Info_SetValueForKey (userinfo, "hand", "2"); // bot is center handed for now!
	Info_SetValueForKey(userinfo, "ip", "loopback");
	Info_SetValueForKey(userinfo, "msg", "0");
	Info_SetValueForKey(userinfo, "ver", "121");
	Info_SetValueForKey(userinfo, "country", "Botville");
	//hypov8 todo ip?

	ClientConnect(ent, userinfo); //todo return test fail??

	ent->client->showscores = NO_SCOREBOARD;
	ent->acebot.is_bot = true; //not needed
}

void ACESP_ResetBotState(edict_t *ent)
{
	ent->acebot.isTrigPush = false;
	ent->acebot.enemyID = 0; //hypo add
	ent->acebot.num_weps = 2;  //hypo add. 2= pistol+pipe //hitmen?
	ent->acebot.lastDamageTimer = 0;  //hypo add
	ent->acebot.enemyAddFrame = 0;	//hypov8 add
	ent->acebot.tauntTime = level.framenum + (random() * 100);
	//ent->acebot.spawnedTime = level.framenum + 30; //hypo add 3 seconds to look for weps?
	ent->acebot.SRGoal_frameNum = 0;
	ent->enemy = NULL;
	ent->movetarget = NULL;
	ent->acebot.state = BOTSTATE_MOVE;
	ent->acebot.suicide_timeout = level.time + 15.0;

	// Set the current node
	ent->acebot.node_ent = NULL;
	ent->acebot.next_move_time = level.time;
	ent->acebot.node_current = ACEND_FindClosestReachableNode(ent, BOTNODE_DENSITY, BOTNODE_ALL);
	ent->acebot.node_goal = ent->acebot.node_current;
	ent->acebot.node_next = ent->acebot.node_current;
	if (ent->acebot.node_current == BOTNODE_INVALID) 
		ent->acebot.state = BOTSTATE_WANDER;

	// BEGIN HITMEN
	if (sv_hitmen->value) //todo: check this
		ACEAI_PickLongRangeGoal(ent);//todo: lrg weapon
	else
	//END
		if (!ACEAI_PickShortRangeGoalSpawned(ent))
			ACEAI_PickLongRangeGoal(ent);//todo: lrg weapon
}



///////////////////////////////////////////////////////////////////////
// Modified version of id's code
///////////////////////////////////////////////////////////////////////
static void ACESP_PutClientInServer(edict_t *bot, qboolean respawn, int team)
{
	//vec3_t	spawn_origin, spawn_angles;

	ClientBegin(bot); //use kingpin code

	bot->classname = "bot"; // "bot"
	bot->acebot.botEntityID = ITEMLIST_BOT;
	//bot->acebot.is_jumping = false;

	bot->client->pers.team = team;
	bot->client->pers.noantilag = true;
	bot->client->ps.fov = 90;

	//hypo
	bot->client->resp.is_spawn = true;
	bot->inuse = true;
	bot->acebot.is_bot = true;
	bot->s.angles[PITCH] = 0;
	bot->s.angles[YAW] = 0;// spawn_angles[YAW];
	bot->s.angles[ROLL] = 0;
	VectorCopy(bot->s.angles, bot->client->ps.viewangles);
	VectorCopy(bot->s.angles, bot->client->v_angle);

	ACESP_ResetBotState(bot);
}


///////////////////////////////////////////////////////////////////////
// Respawn the bot
///////////////////////////////////////////////////////////////////////
void ACESP_Respawn (edict_t *ent)
{
#if 1
	if (ent->acebot.is_bot)
	{
		ACESP_ResetBotState(ent);		
	}

#else
	if (!(level.modeset == MATCH || level.modeset == PUBLIC))
	{
		self->deadflag = 0;
		gi.dprintf("bot respawned after match\n");
		return; //hypov8 dont respawn, fixes last person dying loosing there mouse pitch
	}


	CopyToBodyQue (self);

	if (teamplay->value)
		ACESP_PutClientInServer(self, true, self->client->pers.team);
	else
		ACESP_PutClientInServer (self,true,0);

	// add a teleportation effect
	self->s.event = EV_PLAYER_TELEPORT;

		// hold in place briefly
	self->client->ps.pmove.pm_flags = PMF_TIME_TELEPORT;
	self->client->ps.pmove.pm_time = 14;

	self->client->respawn_time = level.time; // +5;//hypov8 add 5 secs to respawn
#endif
}

// Will become bot name...
static int ACESP_GetBotIndex()
{
	edict_t *bot;
	int	i, last_bot_id=0;
	
	// This is for the naming of the bots
	for (i = (int)maxclients->value; i > 0; i--)
	{
		bot = g_edicts + i;
		if (!bot->acebot.is_bot)
			continue;

		if(bot->acebot.count > last_bot_id) //hypov8 todo: move to zclient->ace...
			last_bot_id = bot->acebot.count;
	}
	return last_bot_id + 1;
}

///////////////////////////////////////////////////////////////////////
// Find a free client spot
///////////////////////////////////////////////////////////////////////
static edict_t *ACESP_FindFreeClient (void)
{
	edict_t *bot = NULL;
	int	i;
	int max_clients = (int)maxclients->value;
	int count_bot;
	int count_plyr;
	int max_count=0;

	ACEAI_CalculatePlayerCounts();
	count_bot = level.ace_num_activeBots;
	count_plyr = level.ace_num_activePlayers;


	//only effective after level playable
	if (count_bot || count_plyr)
	{
		int total = count_bot + count_plyr;
		int maxBotPlyr = (int)sv_bot_max_players->value;
		int maxBot = (int)sv_bot_max->value;

		if (maxBotPlyr && total >= maxBotPlyr)
			return NULL;
		if (maxBot && count_bot >= maxBot)
			return NULL;			
	}
	
	// This is for the naming of the bots
	/*for (i = max_clients; i > 0; i--)
	{
		bot = g_edicts + i;
		if (!bot->acebot.is_bot)
			continue;
		
		if(bot->acebot.count > max_count)
			bot->acebot.count = max_count;
	}*/

	// Check for free spot
	for (i = max_clients; i > 0; i--)
	{
		bot = g_edicts + i;

		if (!bot->inuse)
			break;
	}

	//bot->count = max_count + 1; // Will become bot name...

	if (bot->inuse)
		bot = NULL;
	
	return bot;
}


///////////////////////////////////////////////////////////////////////
// Set the name of the bot and update the userinfo
///////////////////////////////////////////////////////////////////////
static void ACESP_SetName(edict_t *bot, char *in_name, char *userinfo,
	int bot_index, char *out_name)
{
	// Set the name for the bot.
	if (!in_name || in_name[0] == '\0')
		sprintf(out_name, "HypBot_%d", bot_index);
	else
		strcpy(out_name, in_name);

	Info_SetValueForKey(userinfo, "name", out_name);
}

static void ACESP_SetSkin(edict_t *bot, char *skin, char *userinfo)
{
	char bot_skin[MAX_INFO_STRING];

	bot_skin[0] = 0;

	if(skin != NULL && skin[0] != '\0')
		strcpy(bot_skin, skin);

	// skin
	if(bot_skin == NULL || bot_skin[0] == '\0')
	{
#if 1
		// randomly choose skin 
		int randomSkin = rand() % 56;
		switch (randomSkin)
		{
			//bitch
			case 0:		strcpy(bot_skin, "female_chick/001 005 005");	break;
			case 1:		strcpy(bot_skin, "female_chick/040 006 014");	break;
			case 2:		strcpy(bot_skin, "female_chick/006 009 010");	break;
			case 3:		strcpy(bot_skin, "female_chick/006 006 006");	break;
			case 4:		strcpy(bot_skin, "female_chick/010 012 015");	break;
			case 5:		strcpy(bot_skin, "female_chick/003 013 006");	break;
			case 6:		strcpy(bot_skin, "female_chick/018 015 020");	break;
			case 7:		strcpy(bot_skin, "female_chick/044 017 013");	break;
			case 8:		strcpy(bot_skin, "female_chick/044 019 015");	break;
			case 9:		strcpy(bot_skin, "female_chick/020 020 020");	break;
			case 10:	strcpy(bot_skin, "female_chick/032 032 032"); 	break;
			case 11:	strcpy(bot_skin, "female_chick/046 040 010");	break;
			case 12:	strcpy(bot_skin, "female_chick/061 042 060");	break;
			case 13:	strcpy(bot_skin, "female_chick/600 049 056");	break;
			case 14:	strcpy(bot_skin, "female_chick/059 056 056"); 	break;
			case 15:	strcpy(bot_skin, "female_chick/058 058 056");	break;
			case 16:	strcpy(bot_skin, "female_chick/080 059 059");	break;
			case 17:	strcpy(bot_skin, "female_chick/046 072 011");	break;
			//thug
			case 18:	strcpy(bot_skin, "male_thug/004 004 004"); 	break;
			case 19:	strcpy(bot_skin, "male_thug/008 005 005"); 	break;
			case 20:	strcpy(bot_skin, "male_thug/008 008 008"); 	break;
			case 21:	strcpy(bot_skin, "male_thug/010 010 010");		break;
			case 22:	strcpy(bot_skin, "male_thug/011 011 011");		break;
			case 23:	strcpy(bot_skin, "male_thug/012 012 012");		break;
			case 24:	strcpy(bot_skin, "male_thug/010 013 014");		break;
			case 25:	strcpy(bot_skin, "male_thug/015 015 015");		break;
			case 26:	strcpy(bot_skin, "male_thug/016 016 016"); 	break;
			case 27:	strcpy(bot_skin, "male_thug/017 017 017"); 	break;
			case 28:	strcpy(bot_skin, "male_thug/018 027 023"); 	break;
			case 29:	strcpy(bot_skin, "male_thug/009 019 017"); 	break;
			case 30:	strcpy(bot_skin, "male_thug/031 045 120"); 	break;
			case 31:	strcpy(bot_skin, "male_thug/071 071 071"); 	break;
			case 32:	strcpy(bot_skin, "male_thug/073 073 073"); 	break;
			case 33:	strcpy(bot_skin, "male_thug/024 132 048"); 	break;
			case 34:	strcpy(bot_skin, "male_thug/070 130 052"); 	break;
			case 35:	strcpy(bot_skin, "male_thug/500 123 053"); 	break;
			//runt
			case 36:	strcpy(bot_skin, "male_runt/001 001 017"); 	break;
			case 37:	strcpy(bot_skin, "male_runt/004 002 009"); 	break;
			case 38:	strcpy(bot_skin, "male_runt/004 004 004"); 	break;
			case 39:	strcpy(bot_skin, "male_runt/004 004 013"); 	break;
			case 40:	strcpy(bot_skin, "male_runt/003 005 004"); 	break;
			case 41:	strcpy(bot_skin, "male_runt/010 010 017"); 	break;
			case 42:	strcpy(bot_skin, "male_runt/011 011 013"); 	break;
			case 43:	strcpy(bot_skin, "male_runt/011 012 041"); 	break;
			case 44:	strcpy(bot_skin, "male_runt/019 013 047"); 	break;
			case 45:	strcpy(bot_skin, "male_runt/011 014 132"); 	break;
			case 46:	strcpy(bot_skin, "male_runt/020 016 300"); 	break;
			case 47:	strcpy(bot_skin, "male_runt/021 017 071"); 	break;
			case 48:	strcpy(bot_skin, "male_runt/035 019 132"); 	break;
			case 49:	strcpy(bot_skin, "male_runt/017 024 023"); 	break;
			case 50:	strcpy(bot_skin, "male_runt/019 026 013"); 	break;
			case 51:	strcpy(bot_skin, "male_runt/073 072 072"); 	break;
			case 52:	strcpy(bot_skin, "male_runt/120 120 120"); 	break;
			case 53:	strcpy(bot_skin, "male_runt/121 121 121"); 	break;
			case 54:	strcpy(bot_skin, "male_runt/072 142 017"); 	break;
			default:
			case 55:	strcpy(bot_skin, "male_runt/140 140 140"); 	break;

		}
#else
		int randomSkin = rand() % 3;

		if (randomSkin == 0) // chick model with random skin		head				body			legs
			sprintf(bot_skin,"female_chick/%03d %03d %03d", 
			1 + (rand() % 22), 12 + (rand() % 10), 1 + (rand() % 6));
		else if (randomSkin == 1) // thug model with random skin
			sprintf(bot_skin,"male_thug/%03d %03d %03d", 
			8 + (rand() % 24), 1 + (rand() % 36), 1 + (rand() % 17));
		else
		{
			int runtHead[] = {001,002}
			int head;
			int body;
			head = 1 + (rand() % 25);
			body = 1 + (rand() % 8);

			sprintf(bot_skin, "male_runt/%03d %03d %03d", 
				1 + (rand() % 24), 1 + (rand() % 36), 1 + (rand() % 17));
		}
#endif
	}
	//else
	//	strcpy(bot_skin,skin);

	Info_SetValueForKey(userinfo, "skin", bot_skin);

#if 0
	{
		edict_t	*doot;
		int j;
		// send joined info if bot was added during gameplay
		gi.dprintf("ACE: bot (%s) connected\n", bot_name);

		for_each_player(doot, j)
			safe_cprintf(doot, PRINT_CHAT, "%s connected from %s\n", bot_name, bot->client->pers.country);
	}
#endif	

	//ACESP_ClientConnect(bot, userinfo);

	//ACESP_SaveBots(); // make sure to save the bots
}

//pick team with least players
static void ACESP_SetTeam(edict_t *bot, char *team)
{
	int	team_count[3] = {0,0,0};
	int	i;
	edict_t *dood;

	bot->client->pers.team = 0;
	if ((int)teamplay->value == 0)
		return;

	if (team != NULL && team[0] != '\0') // && team[0] != '0') //hypo console spits out '\0'
	{
		if (team[0] == 'd' || team[0] == 'D' || team[0] == '1')
			bot->client->pers.team = TEAM_1;
		else if (team[0] == 'n' || team[0] == 'N' || team[0] == '2')
			bot->client->pers.team = TEAM_2;
	}


	// assign teams if string failed
	if (!bot->client->pers.team)
	{
		//count bots+players
		for_each_player_inc_bot(dood, i)
		{
			team_count[dood->client->pers.team]++;
		}

		//matching counts. try balance using bots only
		if (team_count[TEAM_1] == team_count[TEAM_2])
		{
			for_each_player_inc_bot(dood, i)
			{
				if (dood->acebot.is_bot)
					team_count[dood->client->pers.team]++;
			}
		}


		if (team_count[TEAM_1] < team_count[TEAM_2])
			bot->client->pers.team = TEAM_1;
		else if (team_count[TEAM_2] < team_count[TEAM_1])
			bot->client->pers.team = TEAM_2;
		else //matching counts.
			bot->client->pers.team = (rand() % 2)? TEAM_1:TEAM_2; //add random choice
	}
}


///////////////////////////////////////////////////////////////////////
// Player added
// Count players/bots and remove if to many
///////////////////////////////////////////////////////////////////////
void ACESP_PlayerAdded(edict_t *ent)
{
	if (!ent->acebot.is_bot && level.bots_spawned && sv_bot_max_players->value)
	{	
		edict_t	*bot;
		int i, j, total, team = 0, counts[3] = {0,0,0};

		ACEAI_CalculatePlayerCounts();
		total = level.ace_num_activeBots + level.ace_num_activePlayers;

		//int total = num_bots + num_players+1; //+1 for new player(g_runframe not called yet)

		if (total > (int)sv_bot_max_players->value)
		{
			if (teamplay->value)
			{
				for_each_player_inc_bot(bot, i)
				{
					counts[bot->client->pers.team]++;
				}
				//get team with most players
				if (counts[1] > counts[2])
					team = 1;
				else if (counts[2] > counts[1])
					team = 2;
				else
					team = (rand() % 2)? TEAM_1:TEAM_2;
			}

			//if teamplay and no match found, get any bot
			for (j = 0; j < 2; j++)
			{
				for_each_player_inc_bot(bot, i)
				{
					//valid and ingame?
					if (!bot->solid
						|| !bot->acebot.is_bot
						|| !bot->client->pers.spectator == PLAYING
						|| !bot->movetype == MOVETYPE_WALK)
						continue;

					//matching team? only remove bot from team with most players
					if (team && team == bot->client->pers.team)
						continue;

					//delete last added bot
					ACESP_RemoveBot(bot->client->pers.netname, true);
					level.botsRemoved++;
					return;
				}
				//skip team test, if none found in first pass(j)
				team = 0; 
			}
		}
	}
}


///////////////////////////////////////////////////////////////////////
// Player removed
// Re'add a bot if we are below limit
///////////////////////////////////////////////////////////////////////
void ACESP_PlayerRemoved(edict_t *ent)
{
	int count;

	if (!ent->acebot.is_bot && level.bots_spawned && sv_bot_max_players->value && level.botsRemoved)
	{
		ACEAI_CalculatePlayerCounts();
		count = level.ace_num_activeBots + level.ace_num_activePlayers;
		//int count = num_bots + num_players-1;

		if (count < (int)sv_bot_max_players->value 
			&& /*num_bots*/ level.ace_num_activeBots < sv_bot_max->value)
		{
			//level.ace_num_activePlayers--; // add before g_runframe had a chance to update
			ACESP_SpawnBot_Random('\0', "\0", "\0", 1.0f);
			level.botsRemoved--;
		}
	}
}


///////////////////////////////////////////////////////////////////////
// Spawn the bot
///////////////////////////////////////////////////////////////////////
void ACESP_SpawnBot (char *name, char *skin, char *team, float skill)
{
	edict_t	*bot;
	int  bot_index;
	char userinfo[MAX_INFO_STRING];
	char bot_name[MAX_INFO_STRING];
	
	bot = ACESP_FindFreeClient ();
	
	if (!bot)
	{
		gi.dprintf("Server is full, increase bot/player max values.\n");
		return;
	}

	//hypov8 added here when multiple bots get added at match start(g_runframe not called yet)
	//num_bots++;
	level.ace_num_activeBots++;

	bot_index = ACESP_GetBotIndex();
	bot->acebot.count = bot_index;
	bot->acebot.is_bot = true;
	bot->flags &= ~FL_GODMODE;
	bot->health = 0;
	meansOfDeath = MOD_UNKNOWN;
	bot->acebot.enemyID = 0;
	bot->yaw_speed = 100; // yaw speed //hypov8 bots turn speed
	bot->acebot.botSkillMultiplier = skill;
	strncpy(bot->client->pers.country, "Botville", sizeof(bot->client->pers.country) - 1); //GeoIP2
	bot->client->pers.team = 0; //hypo set default
	bot->inuse = true;

	// To allow bots to respawn
	memset (userinfo, 0, sizeof(userinfo));
	ACESP_SetName(bot, name, userinfo, bot_index, bot_name);
	ACESP_SetSkin(bot, skin, userinfo);

	ACESP_ClientConnect(bot, userinfo);
	
	ACESP_SetTeam(bot, team);

	G_InitEdict (bot);

	//InitClientResp (bot->client);
	//hypov8 reset scores?
	//InitClientResp(bot->client);

	//bot->client->pers.team = team2;
	// locate ent at a spawn point
	ACESP_PutClientInServer(bot, false, bot->client->pers.team /*TEAM_NONE*/);

	// make sure all view stuff is valid
	ClientEndServerFrame (bot);

}


///////////////////////////////////////////////////////////////////////
// Load a predefined bot cfg
// used with addbot command
// hypov8 todo: load once
///////////////////////////////////////////////////////////////////////

int ACESP_LoadRandomBotCFG(void)
{
	FILE *pIn;
	char buffer[MAX_STRING_LENGTH];
	int count;
	cvar_t	*game_dir;
	char filename[MAX_QPATH], *dir;
	char *line, *token;
	//static qboolean flip;

	level.bots_spawned = true;

	game_dir = gi.cvar("game", "", 0);
	dir = game_dir->string[0] ? game_dir->string : "main";
	Com_sprintf(filename, sizeof(filename), "%s/bots/_vote_bots.cfg", dir);

	count = 0;
	pIn = fopen(filename, "r");
	if (pIn == NULL)
	{
		gi.dprintf(" ACE: Failed to open %s.\n", filename);
		return 0;
	}

	while (fgetline(pIn, buffer))
	{
		if (count >= 64)
			break;

		line = buffer;
		token = COM_Parse(&line);
		if (token[0] == '\0')
			continue;

		//<name>
		strcpy(randomBotSkins[count].name, token);

		//<"skin">
		token = COM_Parse(&line);
		if (token[0] == '\0')
			strcpy(randomBotSkins[count].skin, "");
		else
			strcpy(randomBotSkins[count].skin, token);

		//<team>
		token = COM_Parse(&line);
		if (token[0] == '\0')
			strcpy(randomBotSkins[count].team, "");
		else
			strcpy(randomBotSkins[count].team, token);

		//<skill>
		token = COM_Parse(&line);
		if (token[0] == '\0')
			randomBotSkins[count].skill = 1.0f;
		else
			randomBotSkins[count].skill = (float)atof((const char *)token);

		if (randomBotSkins[count].skill > 2)
			randomBotSkins[count].skill = 2;
		else if (randomBotSkins[count].skill < 0.0f)
			randomBotSkins[count].skill = 0.0f;

		count++; //add to skin count
	}

	fclose(pIn);
	return count;
}


void ACESP_SpawnBot_Random(char *name, char *skin, char *team, float skill)
{
	edict_t	*bot;
	int i, j, k, l, count;
	int randm, numBotCFGs;
	int countArray[64]; //64 max players

	level.bots_spawned = true;

	numBotCFGs = ACESP_LoadRandomBotCFG(); //check file every time?
	if (numBotCFGs)
	{
		// run through all players/bots names. add a random bot
		memset(&countArray, false, sizeof(countArray));
		j = 0;
		if (numBotCFGs)
		{
			//1024 should n more than enough times to test random
			for (k = 0; k < 1024; k++) 
			{
				count = 0; 
				randm = rand() % numBotCFGs;

				for_each_player_inc_bot(bot, i)
				{
					//if (!bot->acebot.is_bot) continue; //hypo allow clients to use bot names?
					if (Q_stricmp(randomBotSkins[randm].name, bot->client->pers.netname) == 0)
					{
						count++;
						break;
					}
				}

				if (!count)
				{
					if (teamplay->value) // name, skin, team 
						ACESP_SpawnBot(
							randomBotSkins[randm].name, 
							randomBotSkins[randm].skin, 
							team, 
							randomBotSkins[randm].skill); //sv addbot thugBot "male_thug/009 031 031" dragon
					else // name, skin			
						ACESP_SpawnBot(
							randomBotSkins[randm].name, 
							randomBotSkins[randm].skin,
							"\0", 
							randomBotSkins[randm].skill); //sv addbot thugBot "male_thug/009 031 031"
					
					return;
				}

				countArray[randm] = true;

				//check if every cfg name has been compared( because of random)
				for (l = 0; l < numBotCFGs; l++)
				{
					if (countArray[l] == false)
						break;

					//run out of names. spawn generic
					if (l == numBotCFGs-1)
						ACESP_SpawnBot(name, skin, team, 1.0f);
				}
			}
		}
	}
	else	//no bot cfg
		ACESP_SpawnBot(name, skin, team, 1.0f);
}


///////////////////////////////////////////////////////////////////////
// Remove a bot by name or all bots
///////////////////////////////////////////////////////////////////////
void ACESP_RemoveBot(char *name, qboolean print)
{
	int i;
	qboolean freed = false, removeall = false;
	edict_t *bot;


	ACEAI_CalculatePlayerCounts();

	if (!level.bots_spawned || /*num_bots*/ level.ace_num_activeBots<= 0) /*|| !(level.modeset == MATCH || level.modeset == PUBLIC)*/
	{
		//gi.dprintf("Cannot use removebot right now\n");
		return;
	}

	if (!Q_stricmp(name, "all"))
		removeall = true;

	for (i = (int)maxclients->value; i > 0; i--) //search end of list first(bots)
	{
		bot = g_edicts + i ;

		if (!bot->inuse)
			continue;

		if(bot->acebot.is_bot) //hypov8 Q_stricmp
		{
			if (removeall 
				|| !Q_stricmp(bot->client->pers.netname, name)
				|| !Q_stricmp(name, "single"))
			{
				freed = true;
				if (print)
					safe_bprintf (PRINT_MEDIUM, "%s (bot) removed\n", bot->client->pers.netname);

				ClientDisconnect(bot);//add hypov8
				bot->svflags |= SVF_NOCLIENT;

				if (game.clients[i-1].pers.is_bot)
					memset(&game.clients[i-1], 0, sizeof(gclient_t)) ;

				//hypov8 remove 1 bot then exit
				if (!removeall) 
					break;
			}
		}
	}

	if(!freed)	
		gi.dprintf("%s (bot) not found\n", name);
		//safe_bprintf (PRINT_MEDIUM, "%s not found\n", name);
}


//respawn(self);
void ACESP_KillBot(edict_t *self)
{
	self->client->latched_buttons = 0;
	self->acebot.suicide_timeout = level.time + 10.0; //reset since not using ACESP
	self->flags &= ~FL_GODMODE; //hypov8 added. shown as player killed them selves now
	self->health = 0;
	meansOfDeath = MOD_BOT_SUICIDE;		//hypov8 added. shown as player killed them selves now
	VectorSet(self->velocity, 0, 0, 0);	//hypo stop movement
#if HYPODEBUG
	gi.dprintf(" ACE: Bot %s Stuck at XYZ:(%f, %f, %f)\n", self->client->pers.netname, self->s.origin[0], self->s.origin[1], self->s.origin[2]);
#endif
#if 1
	respawn(self);
#else
	player_die(self, self, self, 100000, vec3_origin, 0, 0); //hypov8 add null
#endif
}


//fix for using console to change map
void ACESP_FreeBots(void)
{
	int		i;

	for (i = 0; i < game.maxclients; i++)
	{
		if (game.clients[i].pers.is_bot)
			memset(&game.clients[i], 0, sizeof(gclient_t)) ;
	}
}
