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
//  acebot.h - Main header file for ACEBOT
// 
// 
///////////////////////////////////////////////////////////////////////

#ifndef _ACEBOT_H
#define _ACEBOT_H

//add hypov8
#include "../voice_punk.h"
#include "../voice_bitch.h"

//hypov8 func to stop bot looking up/down when not needed
#define ACE_Look_Straight(target,player,out) (out[0]=target[0],out[1]=target[1],out[2]=player[2])

vec3_t ACE_look_out; //hypov8 global var
#define BOT_JUMP_VEL (400) //360
#define BOT_FORWARD_VEL 400 //(160*1.5) //340 //hypov8 kp default
#define BOT_SIDE_VEL 400 //(160*1.5) //cl_anglespeedkey->value)	//hypov8 kp default 1.5

//bot time. allow some errors in float. only run every 0.1 seconds anyway
#define BOTFRAMETIME 0.098

// Only 100 allowed for now (probably never be enough edicts for 'em
#define MAX_BOTS 100

// Platform states
#define	STATE_TOP			0
#define	STATE_BOTTOM		1
#define STATE_UP			2
#define STATE_DOWN			3

// Maximum nodes
#define MAX_BOTNODES ((short)1000)
//const static short MAX_BOTNODES = 1000;

// Link types
#define INVALID_BOTNODE -1

#define INVALID_PATH -1

// Node types
typedef enum{
	BOTNODE_INVALID=-1,
	BOTNODE_MOVE,
	BOTNODE_LADDER,
	BOTNODE_PLATFORM,
	BOTNODE_TELEPORTER,
	BOTNODE_ITEM,
	BOTNODE_WATER,
	BOTNODE_GRAPPLE,     // BEGIN HITMEN
	BOTNODE_JUMP,
	BOTNODE_DRAGON_SAFE, //hypov8 todo:
	BOTNODE_NIKKISAFE,   //hypov8 todo:
	BOTNODE_TRIGPUSH,    //hypov8 add for trigger_push todo:? using jump nodes
	BOTNODE_ALL = 99     // For selecting all nodes
} botNodeType_t;

// Node height adjustment. items are usualy 16 high. we move every item up +8 above player height (32 units)
#define BOTNODE_MOVE_8 8		//player droped entity
#define BOTNODE_LADDER_8 8		//player droped entity
#define BOTNODE_PLATFORM_32 32
#define BOTNODE_TELEPORTER_16 16
#define BOTNODE_ITEM_16 16
#define BOTNODE_WATER_8 8		//player droped entity
#define BOTNODE_GRAPPLE_0 0
#define BOTNODE_JUMP_8 8		//player droped entity
#define BOTNODE_DRAGON_SAFE_8 8
#define BOTNODE_NIKKISAFE_8 8
#define BOTNODE_TRIGPUSH_0 0
#define BOTNODE_SHIFT 8 //move node back down to player height



// Density setting for nodes
#define BOTNODE_DENSITY			128
#define BOTNODE_DENSITY_DBL		(BOTNODE_DENSITY*2)
#define BOTNODE_DENSITY_LRG		(BOTNODE_DENSITY*3)
#define BOTNODE_DENSITY_JUMP	320
#define BOTNODE_DENSITY_HALVE	64
#define BOTNODE_DENSITY_THIRD	42
#define BOTNODE_DENSITY_QUART	32
#define BOTNODE_DENSITY_STAIR	192
#define BOTNODE_DENSITY_LOCAL	(BOTNODE_DENSITY*0.75) //add hypov8 allow only very close node to add a link. 
													//needs to be shorter then 1/2 way betweeen BOTNODE_DENSITY

// Bot state types
typedef enum botMove_t{
	BOTSTATE_NONE, //none
	BOTSTATE_MOVE, //moving
	BOTSTATE_ATTACK,
	BOTSTATE_WANDER,
	BOTSTATE_FLEE
}botMoveState_t;

#define MOVE_LEFT 0
#define MOVE_RIGHT 1
#define MOVE_FORWARD 2
#define MOVE_BACK 3


// KingPin Item defines 
typedef enum botItemID_t{
	ITEMLIST_INVALID = -1,
	ITEMLIST_NULL,
	ITEMLIST_ARMORHELMET,
	ITEMLIST_ARMORJACKET,
	ITEMLIST_ARMORLEGS,
	ITEMLIST_ARMORHELMETHEAVY,
	ITEMLIST_ARMORJACKETHEAVY,
	ITEMLIST_ARMORLEGSHEAVY,

	//weapons
	ITEMLIST_WEP_START,
	ITEMLIST_BLACKJACK = ITEMLIST_WEP_START, // BEGIN HITMEN
	ITEMLIST_CROWBAR,
	ITEMLIST_PISTOL,
	ITEMLIST_SPISTOL,
	ITEMLIST_SHOTGUN,
	ITEMLIST_TOMMYGUN,
	ITEMLIST_HEAVYMACHINEGUN,
	ITEMLIST_GRENADELAUNCHER,
	ITEMLIST_BAZOOKA,
	ITEMLIST_FLAMETHROWER,
	ITEMLIST_WEP_END = ITEMLIST_FLAMETHROWER,

	//ammo
	ITEMLIST_GRENADES,
	ITEMLIST_SHELLS,
	ITEMLIST_BULLETS,
	ITEMLIST_ROCKETS,
	ITEMLIST_AMMO308,
	ITEMLIST_CYLINDER,
	ITEMLIST_FLAMETANK,

	//teamplay cash
	ITEMLIST_CASHROLL,
	ITEMLIST_CASHBAGSMALL,
	ITEMLIST_CASHBAGLARGE,
	//teamplat safe
	ITEMLIST_SAFEBAG, //handle specific safe later(style 1/2)
	ITEMLIST_SAFEBAG1,
	ITEMLIST_SAFEBAG2,

	//item_battery				29
	//item_jetpack				30
	//item_flashlight	33

	ITEMLIST_HEALTH_SMALL,
	ITEMLIST_HEALTH_LARGE,
	ITEMLIST_ADRENALINE,
	ITEMLIST_PACK,

	ITEMLIST_WEAPON_MOD, //handle specific mod later
	ITEMLIST_PISTOLMOD_DAMAGE,
	ITEMLIST_PISTOLMOD_RELOAD,
	ITEMLIST_PISTOLMOD_ROF,
	ITEMLIST_HMG_COOL_MOD,

	ITEMLIST_TRIG_PUSH,
	ITEMLIST_TELEPORTER,
	ITEMLIST_FUNCPLAT,

	ITEMLIST_BOT,
	ITEMLIST_PLAYER,

	//projectiles
	ITEMLIST_ROCKET,
	ITEMLIST_GRENADE,

	ITEMLIST_END
}botItemID_t;

typedef struct gitem_s gitem_t;//needed for ->acebot.


// Node structure
typedef struct botnode_s
{
	vec3_t origin; // Using Id's representation
	short type;   // type of node
} botnode_t;

// Node structure
typedef struct botnode_file_s
{
	short origin[3]; // Using Id's representation
	short type;   // type of node

} botnode_file_t;

typedef struct item_index_s
{
	int itemIndex; //get items index
	int aceID; //convert item to ace index
} item_index_t;

//fix for constant string lookups
int itemToAce[MAX_ITEMS];
int aceID_toItemID[MAX_ITEMS];

typedef struct item_table_s
{
	botItemID_t item;
	float weight;
	edict_t *ent;
	short node; //hypov8 was int

} item_table_t;

#if 0
// Node file
typedef struct botNodeFile_s
{
	//header
	int  version;
	int nodefinal;
	short numnodes;
	int num_items;

	//data
	botnode_t nodes[MAX_BOTNODES];
	short path_table[MAX_BOTNODES][MAX_BOTNODES];

	//calculated info
	item_table_t item_table[MAX_EDICTS];
	int numitemnodes;
	int numnodesHook;

} botNodeFile_t;

botNodeFile_t navFile; //todo
#endif
typedef struct bot_skin_s
{
	char name[32];
	char skin[64];
	char team[32];
	float skill; //hypov8 add skill multiplyer 0.0 to 2.0
} bot_skin_t;

typedef struct //bot->acebot.xxx
{
	qboolean	is_bot;
	//qboolean	is_jumping;

	// For bot movement
	int	isOnLadder;						//hypov8 add. stop bots aiming when on ladders. added top of latter = 2
	qboolean	isJumpToCrate;			//hypov8 tryto get bot to jump upto item
	qboolean	isTrigPush;				//add hypov8 trig push. dont move
	qboolean	is_Jumping;				//jump node last used

	int			ladder_time;			//server framenum bot was on a ladder
	int			crate_time; 

	vec3_t		move_vector;
	float		next_move_time;
	float		wander_timeout;
	float		suicide_timeout;


	// bot node movement
	short		node_current;			// current node
	short		node_goal;				// current goal node
	short		node_next;				// the node that will take us one step closer to our goal
	int			node_timeout;
	int			node_tries;
	edict_t		*node_ent;				//store goal. its posible it was picked up early with SRG
	
	int			state;					//wander/goal

	//hypov8 aim recalculate on shoot
	vec3_t		enemyOrigin;			//store enamy origin untill we shoot with filre_lead
	float		bot_accuracy;			//store accuracy untill we shoot with filre_lead

	int			flame_frameNum;			//aim accurecy last's longer

	//hypo new bot skill func
	int			enemyID;				//if new target. dont shoot straight away
	int			enemyAddFrame;			//dont keep old targets in memory for to long? will ignore skill on 2nd sight
	int			enemyChaseFrame;		//enemy search	
	vec_t		enemyOriginZoffset;		//look down amount for rl, fence etc..
	vec3_t		enemyRL_Offset;			//store rocket offset untill we can shoot

	float		botSkillDeleyTimer;		//timer to allow bot to start attacking. level.time
	int			botSkillDeleyTimer2;	//timer for rocket/nal dodge
	qboolean	last_dodgeRocket;		//true/false
	float		botSkillMultiplier;		//add skill per bot 0.0 to 2.0
	float		botSkillCalculated;		//store skill+multiplyer here. quick acess

	qboolean	isChasingEnemy; //

	int			water_time;				//add hypov8 keep jumping out of water

	int			plateWaitTim;			//give up waiting at func_plat
	int			dodge_time;				// time bot last moved sideways from player
	int			dodge_dir;

	int			uTurnCount;				//hypov8 count times bot got stuck n turned
	int			uTurnTime;				//hypov8 get last time bot turned

	int			num_weps;				//hypov8 added to compare bots invitory changed. select weapon?
	int			randomWeapon;			//hypov8 select a random weapon to be there poirity, reset per level

	float		moveDirVel;				// 360 deg velocity
	//float		moveFlatVel;			//horozontal velocity

	vec3_t		oldOrigin;				//hypov8 store last position for calculating velocity
	vec3_t		oldAngles;
	vec3_t		deathAngles;			//hypov8 store angles for dead body

	qboolean	is_validTarget;			//set who is shootable. once every frame
	qboolean	is_hunted;				//bot will attack this persone with brute force:)
	int			lastDamageTimer;		//last time bot took damage. make bot attack quicker

	int			tauntTime;				//hypov8 random taunt timmer
	qboolean	aimLegs;				//hypo aim for head with rl. used when a low fence/rail is blocking player

	int			trigPushTimer;			// bot will free move with trigger push
	qboolean	isMovingUpPushed; 

	//int			spawnedTime;			//store time just spawned, so they can collect better weps
	int			last_forwardDir;
	int			last_forwardTime;
	int			last_strafeTime;		//frame since strafed. make strafe go for longer
	int			last_strafeDir;
	int			last_moveFwdTime;
	int			targetPlayerNode;		//add hypov8. target node was a player LRG


	//player movement auto route
	short		pm_last_node;			//last node
	int			pm_playerJumpTime;		//add hypov8 store last jump time for auto rout
	int			pm_jumpPadMove;			//add hypov8. connect nodes after using a trig_push
	int			pm_hookActive;			//add hypov8. hook 1=route, 2=enabled but dont route
	qboolean	PM_firstPlayer;			//use this player to route
	int			PM_Jumping;				//PathMap jump. 1=jump 2=landing

	float		hookDistLast;
	float		hookDistCurrent;			//
	int			SRGoal_frameNum;			//stop bot trying for SR goal so oftern
	int			SRGoal_onLadder;

	qboolean attack_toggle; //toggle/click fire button to respawn

	edict_t *goalentity;
	int      count; //used to index bot. for naming of bot. will increment every time a bot is added

	//level entity quick lookup ID
	botItemID_t botEntityID; //store entity as id. instead of using classnames

} acebot_t;


//RLE compresion
typedef struct {
	short value; // The value
	unsigned char count;   // How many times the value appears consecutively
} RLENode;


//extern int num_players;
//extern int num_bots;

//extern edict_t *players[MAX_CLIENTS];		// pointers to all players in the game

// extern decs
extern botnode_t nodes[MAX_BOTNODES]; 
extern item_table_t item_table[MAX_EDICTS];
extern short numnodes;
extern int num_items;
extern int stopNodeUpdate;		// add hypov8

//bot_skin_t randomBotSkins[64];
//char VoteBotRemoveName[8][32];
//float menuBotSkill; //hypov8 global skill. for menu
extern char voteAddBot[32]; //team
extern char voteRemoveBot[32]; //name
extern float voteBotSkill; //skill 0.0 to 4.0


void ClientDisconnect(edict_t *ent); //hypov8
void Cmd_Yes_f(edict_t *ent);
void Cmd_No_f(edict_t *ent);
void Cmd_AntiLag_f(edict_t *ent, char *value); //hypov8 add
void Teamplay_AutoJoinTeam( edict_t *self );


////////////////////////////
// id Function Protos I need
void     LookAtKiller (edict_t *self, edict_t *inflictor, edict_t *attacker);
void     ClientObituary (edict_t *self, edict_t *inflictor, edict_t *attacker);
void     TossClientWeapon (edict_t *self);
void     ClientThink (edict_t *ent, usercmd_t *ucmd);
void     SelectSpawnPoint (edict_t *ent, vec3_t origin, vec3_t angles);
void     ClientUserinfoChanged (edict_t *ent, char *userinfo);
void     CopyToBodyQue (edict_t *ent);
qboolean ClientConnect (edict_t *ent, char *userinfo); //hypov8 enabled
void     ClientBegin (edict_t *ent); //hypov8 enabled
void     Use_Plat (edict_t *ent, edict_t *other, edict_t *activator);
void     func_explosive_touch(edict_t *self, edict_t *other, cplane_t *plane, csurface_t *surf); //acebot
void     FetchClientEntData(edict_t *ent); // HYPOV8_ADD

//////////////
// acebot_ai.c protos
void     ACEAI_Think (edict_t *self);
void     ACEAI_PickLongRangeGoal(edict_t *self);
qboolean ACEAI_PickShortRangeGoal_Player(edict_t *self, qboolean reCheck); //add hypov8
void	 ACEAI_Reset_Goal_Node(edict_t *self, float wanderTime, char* eventName);
qboolean ACEAI_PickShortRangeGoalSpawned(edict_t *self);
//qboolean ACEAI_InfrontBot(edict_t *self, edict_t *other) //add hypov8
void	ACEAI_G_RunFrame(void);
void ACEAI_CalculatePlayerCounts();


////////////////
// acebot_cmds.c protos
qboolean ACECM_Commands(edict_t *ent);
void     ACECM_LevelEnd(void);
void	 ACECM_BotDebug(qboolean changeState); //add hypov8
void	 ACECM_BotAdd(char *cmd2, char *cmd3, char *cmd4, char* skill); //add hypov8
int		 ACECM_ReturnBotSkillWeb(void); //add hypov8
float	 ACECM_ReturnBotSkillFloat(int skill);
int		 ACECM_ReturnBotSkillWeb_var(float skill); //add hypov8
qboolean ACECM_G_Activate_f(edict_t *ent);
qboolean ACECM_G_PutAway_f(edict_t *ent);
qboolean ACECM_G_Use_f(edict_t *ent, char*s);
qboolean ACECM_G_SelectNextItem(edict_t *ent);
qboolean ACECM_G_SelectPrevItem(edict_t *ent);
void	 ACECM_BotScoreboardVote(edict_t *ent);
void	 ACECM_BotScoreboardAdd(edict_t *ent);
void	 ACECM_BotScoreboardRemove(edict_t *ent);
void	 ACECM_BotScoreboardSkill(edict_t *ent);

void	 safe_cprintf (edict_t *ent, int printlevel, char *fmt, ...);
void	 safe_centerprintf (edict_t *ent, char *fmt, ...);
void	 safe_bprintf (int printlevel, char *fmt, ...);
void	 debug_printf (char *fmt, ...);





/////////////////
// acebot_items.c protos
qboolean ACEIT_IsVisible(edict_t *self, vec3_t goal);
qboolean ACEIT_IsItemReachable(edict_t *self,edict_t *goal, botItemID_t botItemID);
qboolean ACEIT_ChangeWeapon (edict_t *ent, gitem_t *item);
float    ACEIT_ItemNeed(edict_t *self, int item, float timestamp, int spawnflags); //hypo add spawnflags. for droped items
botItemID_t ACEIT_ClassnameToIndex(edict_t *item, qboolean updateID);
void        ACEIT_BuildItemNodeTable (qboolean rebuild);
float       ACEIT_ItemNeed_justSpawned(edict_t *self, int item, float timestamp, int spawnflags); //add hypov8
qboolean    ACEIT_CheckIfItemExists(edict_t *self); //add hypov8
void        ACEIT_InitClassnameToIndex();

////////////////////
// acebot_movement.c protos
void     ACEMV_Move(edict_t *self, usercmd_t *ucmd);
void     ACEMV_Attack (edict_t *self, usercmd_t *ucmd);
void     ACEMV_Wander (edict_t *self, usercmd_t *ucmd);
void     ACEMV_JumpPadUpdate(edict_t *bot/*, float pushSpeed*/); //add hypov8
void     ACEMV_Attack_CalcRandDir(edict_t *self, vec3_t aimdir); //aim directly at enamy but shoot off target(random)
void     ACESP_KillBot(edict_t *self);


/////////////////
// acebot_nodes.c protos
short		ACEND_GetNextNode(short current, short goal);
int			ACEND_FindCost(short from, short to);
short		ACEND_FindCloseReachableNode(edict_t *self, int dist, short type);
short		ACEND_FindClosestReachableNode(edict_t *self, int range, short type);
void		ACEND_SetGoal(edict_t *self, short goal_node,edict_t *goal_ent);
qboolean	ACEND_FollowPath(edict_t *self);
//void		ACEND_GrapFired(edict_t *self);
void		ACEND_PathMap(edict_t *self, qboolean check_jump);
void		ACEND_InitNodes(void);
void		ACEND_ShowNode(short node, int isTmpNode);
void		ACEND_DrawPath();
void		ACEND_ShowPath(edict_t *self, short goal_node);
short		ACEND_AddNode(edict_t *self, short type, qboolean isBuildingTable);
void		ACEND_UpdateNodeEdge(edict_t *self, short from, short to, qboolean stopJumpNodes, qboolean stopTeleNodes, qboolean checkSight, qboolean isTrigPush);
void		ACEND_RemoveNodeEdge(edict_t *self, short from, short to);
void		ACEND_RemovePaths(edict_t *self, short from); // add hypov8
void		ACEND_RemoveallPaths(edict_t *self); //add hypov8
void		ACEND_SaveNodes();
void		ACEND_LoadNodes();
void		ACEND_DebugNodesLocal(void); //add hypov8
void		ACEND_PathMap_ToTeleporter(edict_t *player); //add hypov8
void		ACEND_PathMap_ToTeleporterDest(edict_t *player); //add hypov8
void		ACEND_PathToTrigPush(edict_t *player); //add hypov8
void		ACEND_PathToTrigPushDest(edict_t *player); //add hypov8
short		ACEND_FindClosestNode(edict_t *self, int range, short type); //add hypov8
void		ACEND_HookActivate(edict_t *self); //add hypov8
void		ACEND_HookDeActivate(edict_t *self); //add hypov8
qboolean	ACEND_PathMapValidPlayer(edict_t *self);
float		VectorDistanceFlat(vec3_t vec1, vec3_t vec2);

vec_t ACEND_NodeOffset(short type);//hypov8 keep height consistant

/////////////////
// acebot_spawn.c protos
void		ACESP_ConfigCvarReset();
void		ACESP_LoadBots();
void		ACESP_CheckSpawnBots();
void		ACESP_Respawn (edict_t *self);
//char		*ACESP_SetName(edict_t *bot, char *name, char *skin/*, char *team*/);
void		ACESP_SpawnBot (      char *name, char *skin, char *team, float skill);
void		ACESP_SpawnBot_Random(char *name, char *skin, char *team, float skill); //add hypov8
void		ACESP_ReAddBots();
void		ACESP_RemoveBot(char *name, qboolean print);
void		ACESP_FreeBots(void); //add hypov8
//int			ACESP_LoadRandomBotCFG(void);// load custom bot file
void		ACESP_PlayerAdded(edict_t *ent);
void		ACESP_PlayerRemoved(edict_t *ent);


/////////////////
// acebot_compresss.c protos
int ACECOMP_RLE_Compress(const short *input, int row_size, RLENode *output);

#endif