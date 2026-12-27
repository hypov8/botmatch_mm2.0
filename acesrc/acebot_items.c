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
//  acebot_items.c - This file contains all of the 
//                   item handling routines for the 
//                   ACE bot, including fact table support
//           
///////////////////////////////////////////////////////////////////////

#include "../g_local.h" //DIR_SLASH
#include "acebot.h"

//int	num_players;
int num_items;
int nodeFileComplet = 0;
//int num_bots;


item_table_t item_table[MAX_EDICTS];


//hypov8
//has item been picked up?
qboolean ACEIT_CheckIfItemExists(edict_t *self)
{
	int i;
	if (self->acebot.node_goal == INVALID_BOTNODE)
		return true;
	if (nodes[self->acebot.node_goal].type != BOTNODE_ITEM)
		return true;
	if (self->acebot.targetPlayerNode > level.framenum)
		return true; //hypov8 player.

	//add hypov8 chect if item is still valid
	for (i = 0; i < num_items; i++)	{
		if (item_table[i].node == self->acebot.node_goal)
		{
			if (item_table[i].ent && !item_table[i].ent->solid)
				return false;
			return true; //found. still exist
		}
	}
	return false;
}


///////////////////////////////////////////////////////////////////////
// Can we get there?
///////////////////////////////////////////////////////////////////////
qboolean ACEIT_IsItemReachable(edict_t *self, edict_t *item, botItemID_t botItemID)
{
	trace_t trace;
	vec3_t itemOrigin, player_move_up;
	vec_t jump_height;
	vec3_t minx, maxx;

	//hypo todo: check/cleanup. SRG. do we need on crouch?

	VectorCopy(item->s.origin, itemOrigin);

	//special. trig push dont have origin
	if (botItemID == ITEMLIST_TRIG_PUSH )//"trigger_push"
	{
		vec3_t v1, v2;
		VectorCopy(item->maxs, v1);
		VectorCopy(item->mins, v2);
		itemOrigin[0] = (v1[0] - v2[0]) / 2 + v2[0];
		itemOrigin[1] = (v1[1] - v2[1]) / 2 + v2[1];
		itemOrigin[2] = (v1[2] - v2[2]) / 2 + v2[2];
	}
	else
	{
		float minz = item->mins[2] - self->mins[2];
		itemOrigin[2] += minz; // BOTNODE_SHIFT + 2;//hypov8 move item origin to match player. "items" are 15 units.
	}

	jump_height = itemOrigin[2] - self->s.origin[2];
	if (jump_height > 60 || jump_height < -16.0f)
		return false;

	VectorCopy(self->mins, minx);
	VectorCopy(self->maxs, maxx);
	minx[2] += 18;// Stepsize/rough terain. hypov8 note: can get caught trying to goto crouch spots!!!
	minx[0] = minx[1] = -15;//stop it catching on walls
	maxx[0] = maxx[1] = 15;
	

	trace = gi.trace(self->s.origin, minx, maxx, itemOrigin, self, MASK_BOT_SOLID_FENCE);
	
	// Yes we can see it
	if (trace.fraction == 1.0)
		return true;
	else
	{
		float dist = VectorDistanceFlat(itemOrigin, self->s.origin);

		//hypov8 also check ledges for items
		if (dist <128) //jump?
		{
			//match player height to entity
			VectorCopy(self->s.origin, player_move_up);
			player_move_up[2] = itemOrigin[2];

			//move player bbox back down
			minx[2] -= 18;
			//hypo can we jump up?
			trace = gi.trace(player_move_up, minx, maxx, itemOrigin, self, MASK_BOT_SOLID_FENCE); 

			if (trace.allsolid == 0 && trace.startsolid == 0 && trace.fraction == 1.0)
			{
				if (dist <= 64){
					;//hypov8 should we check this later..
					//self->acebot.canJump_itemID= 
					//self->acebot.isJumpToCrate = true;
					//self->acebot.crate_time = level.framenum + 3;
				}
				return true;
			}
		}
	}
	return false;
}

#if 0 //hypov8 not used??
///////////////////////////////////////////////////////////////////////
// Visiblilty check 
///////////////////////////////////////////////////////////////////////
qboolean ACEIT_IsVisible(edict_t *self, vec3_t goal)
{
	trace_t trace;
	
	trace = gi.trace (self->s.origin, vec3_origin, vec3_origin, goal, self, MASK_OPAQUE);
	
	// Yes we can see it
	if (trace.fraction == 1.0)
		return true;
	else
		return false;

}
#endif


static int ACEIT_ClipNameIndex(gitem_t *item)
{
	int index = ITEM_INDEX(item);
	if (!index)
		return CLIP_NONE;

	index = itemToAce[index];

	switch (index)
	{
		case ITEMLIST_BLACKJACK:
		case ITEMLIST_CROWBAR:          return CLIP_NONE;

		case ITEMLIST_PISTOL:
		case ITEMLIST_SPISTOL:         return CLIP_PISTOL;

		case ITEMLIST_SHOTGUN:         return CLIP_SHOTGUN;
		case ITEMLIST_TOMMYGUN:        return CLIP_TOMMYGUN;
		case ITEMLIST_HEAVYMACHINEGUN: return CLIP_SLUGS;
		case ITEMLIST_GRENADELAUNCHER: return CLIP_GRENADES;
		case ITEMLIST_BAZOOKA:         return CLIP_ROCKETS;
		case ITEMLIST_FLAMETHROWER:    return CLIP_FLAMEGUN;
	}

	return CLIP_NONE;
}


///////////////////////////////////////////////////////////////////////
//  Weapon changing support
///////////////////////////////////////////////////////////////////////
qboolean ACEIT_ChangeWeapon (edict_t *ent, gitem_t *item)
{
	int			ammo_index;
	gitem_t		*ammo_item;
	int			clip_index; //ammon on wep

		
	// see if we're already using it
	if (item == ent->client->pers.weapon)
		return true; 

	// Has not picked up weapon yet
	if(!ent->client->pers.inventory[ITEM_INDEX(item)])
		return false;

	// Do we have ammo for it?
	if (item->ammo)
	{
		ammo_item = FindItem(item->ammo);
		ammo_index = ITEM_INDEX(ammo_item);
		clip_index = ACEIT_ClipNameIndex(item);


		if ((!ent->client->pers.inventory[ammo_index] && !ent->client->pers.weapon_clip[clip_index]) 
			&& !g_select_empty->value)
			return false;
	}

	// Change to this weapon
	ent->client->newweapon = item;
	
	return true;
}


//add hypov8
qboolean ACEIT_Needs_Armor(edict_t *bot, int itemIndex)// char * itemName)
{

	switch (itemIndex)
	{
		//light
		case ITEMLIST_ARMORHELMET:
		{
			if ((bot->client->pers.inventory[aceID_toItemID[ITEMLIST_ARMORHELMET]] > 80) ||
				(bot->client->pers.inventory[aceID_toItemID[ITEMLIST_ARMORHELMETHEAVY]] > 50))
				return false;
		}break;
		case ITEMLIST_ARMORJACKET:
		{
			if ((bot->client->pers.inventory[aceID_toItemID[ITEMLIST_ARMORJACKET]] > 80) ||
				(bot->client->pers.inventory[aceID_toItemID[ITEMLIST_ARMORJACKETHEAVY]] > 50))
				return false;
		}break;
		case ITEMLIST_ARMORLEGS:
		{
			if ((bot->client->pers.inventory[aceID_toItemID[ITEMLIST_ARMORLEGS]] > 80) ||
				(bot->client->pers.inventory[aceID_toItemID[ITEMLIST_ARMORLEGSHEAVY]] > 50))
				return false;
		}break;

		//heavy
		case ITEMLIST_ARMORHELMETHEAVY:
		case ITEMLIST_ARMORJACKETHEAVY:
		case ITEMLIST_ARMORLEGSHEAVY:
		{
			if (bot->client->pers.inventory[aceID_toItemID[itemIndex]] > 50)
				return false;
		}break;
	}

	return true;
}


///////////////////////////////////////////////////////////////////////
// Determins the NEED for an item
//
// This function can be modified to support new items to pick up
// Any other logic that needs to be added for custom decision making
// can be added here. For now it is very simple.
///////////////////////////////////////////////////////////////////////
float ACEIT_ItemNeed(edict_t *self, int aceItemID, float timestamp, int spawnflags)
{
	//weapon search multiplyer. stop bot using pistol to much
	int nedWepMulti = (self->acebot.num_weps <= 4) ? 2.0 : 1.0;

	// Make sure item is at least close to being valid
		// Make sure item is at least close to being valid
	if (aceItemID < ITEMLIST_NULL || aceItemID > ITEMLIST_END)
		return 0.0;


	//hypov8 make bot ignore all items if they have cash
	if ((int)teamplay->value == 1)
	{
		if ((self->client->pers.currentcash >= MAX_CASH_PLAYER || self->client->pers.bagcash >= 100))
		{
			if (aceItemID != ITEMLIST_SAFEBAG1 && self->client->pers.team == TEAM_1)
				return 0.0;
			if (aceItemID != ITEMLIST_SAFEBAG2 && self->client->pers.team == TEAM_2)
				return 0.0;
		}
	}

// BEGIN HITMEN
	if (sv_hitmen->value /*enable_hitmen*/)
	{	//skip items that are auto asigned
		switch (aceItemID)
		{
			//weapons
			case ITEMLIST_PISTOL:
			case ITEMLIST_SPISTOL:
			case ITEMLIST_TOMMYGUN:
			case ITEMLIST_SHOTGUN:
			case ITEMLIST_GRENADELAUNCHER:
			case ITEMLIST_FLAMETHROWER:
			case ITEMLIST_BAZOOKA:
			case ITEMLIST_HEAVYMACHINEGUN:
			// Ammo
			case ITEMLIST_GRENADES: 
			case ITEMLIST_SHELLS: 
			case ITEMLIST_BULLETS: 
			case ITEMLIST_ROCKETS: 
			case ITEMLIST_AMMO308:
			case ITEMLIST_CYLINDER:	
			case ITEMLIST_FLAMETANK:
			return 0.0;
			break;

		}
	}
// END


	//hypov8 calculate if we need the ammo, then the gun
	if (spawnflags & (DROPPED_ITEM | DROPPED_PLAYER_ITEM))
	{
		//todo: if wep... first
		switch (aceItemID)
		{
			// Weapons that are droped. when player dies..
		case ITEMLIST_PISTOL:  //"Bullets"
		case ITEMLIST_SPISTOL: //"Bullets"
		case ITEMLIST_TOMMYGUN:        if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_BULLETS]]   < self->client->pers.max_bullets)  return 0.3*nedWepMulti; break;
		case ITEMLIST_SHOTGUN:         if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_SHELLS]]    < self->client->pers.max_shells)   return 0.4*nedWepMulti; break;
		case ITEMLIST_GRENADELAUNCHER: if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_GRENADES]]  < self->client->pers.max_grenades) return 0.3*nedWepMulti; break;
		case ITEMLIST_FLAMETHROWER:    if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_FLAMETANK]] < self->client->pers.max_cells)    return 0.6*nedWepMulti; break;
		case ITEMLIST_BAZOOKA:         if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_ROCKETS]]   < self->client->pers.max_rockets)  return 1.5*nedWepMulti; break;
		case ITEMLIST_HEAVYMACHINEGUN: if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_AMMO308]]   < self->client->pers.max_slugs)    return 1.5*nedWepMulti; break;
		}
	}


	switch (aceItemID)
	{
		// Health
		case ITEMLIST_HEALTH_SMALL:
		case ITEMLIST_HEALTH_LARGE:
		case ITEMLIST_ADRENALINE: if (self->health < 100) return 4.0 - (float)self->health / 100.0f;break; // worse off, higher priority
			
		// Cash
		//case ITEMLIST_CASHROLL:
		//case ITEMLIST_CASHBAGLARGE: //hypov8 let cash fall for 5 sec first
		//case ITEMLIST_CASHBAGSMALL: if (/*timestamp &&*/ timestamp <= level.time + 55) return 4.0;break;

		// Weapons
		case ITEMLIST_CROWBAR:         if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_CROWBAR]])         return 0.1;             break;
		case ITEMLIST_PISTOL:          if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_PISTOL]])          return 0.1*nedWepMulti; break;
		case ITEMLIST_SPISTOL:         if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_SPISTOL]])         return 0.1*nedWepMulti; break;
		case ITEMLIST_SHOTGUN:         if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_SHOTGUN]])         return 2.8*nedWepMulti; break;
		case ITEMLIST_TOMMYGUN:        if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_TOMMYGUN]])        return 2.8*nedWepMulti; break;
		case ITEMLIST_GRENADELAUNCHER: if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_GRENADELAUNCHER]]) return 2.8*nedWepMulti; break;
		case ITEMLIST_FLAMETHROWER:    if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_FLAMETHROWER]])    return 2.8*nedWepMulti; break;
		case ITEMLIST_BAZOOKA:         if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_BAZOOKA]])         return 3.0*nedWepMulti; break;
		case ITEMLIST_HEAVYMACHINEGUN: if (!self->client->pers.inventory[aceID_toItemID[ITEMLIST_HEAVYMACHINEGUN]]) return 3.0*nedWepMulti; break;

		// Ammo
		case ITEMLIST_GRENADES:  if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_GRENADES]]  < self->client->pers.max_grenades) return 0.3; break;
		case ITEMLIST_SHELLS:    if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_SHELLS]]    < self->client->pers.max_shells)   return 0.4; break;
		case ITEMLIST_BULLETS:   if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_BULLETS]]   < self->client->pers.max_bullets)  return 0.3; break;
		case ITEMLIST_ROCKETS:   if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_ROCKETS]]   < self->client->pers.max_rockets)  return 1.5; break;
		case ITEMLIST_AMMO308:   if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_AMMO308]]   < self->client->pers.max_slugs)    return 1.5; break;
		case ITEMLIST_CYLINDER:  if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_BULLETS]]   < self->client->pers.max_bullets)  return 1.4; break;
		case ITEMLIST_FLAMETANK: if (self->client->pers.inventory[aceID_toItemID[ITEMLIST_FLAMETANK]] < self->client->pers.max_cells)    return 0.6; break;

		// Armor light
		case ITEMLIST_ARMORHELMET:      if (ACEIT_Needs_Armor(self, ITEMLIST_ARMORHELMET))      return 0.4; break;
		case ITEMLIST_ARMORJACKET:      if (ACEIT_Needs_Armor(self, ITEMLIST_ARMORJACKET))      return 0.4; break;
		case ITEMLIST_ARMORLEGS:        if (ACEIT_Needs_Armor(self, ITEMLIST_ARMORLEGS))        return 0.4; break;
		// Armor heavy
		case ITEMLIST_ARMORHELMETHEAVY: if (ACEIT_Needs_Armor(self, ITEMLIST_ARMORHELMETHEAVY)) return 0.8; break;
		case ITEMLIST_ARMORJACKETHEAVY: if (ACEIT_Needs_Armor(self, ITEMLIST_ARMORJACKETHEAVY)) return 0.8; break;
		case ITEMLIST_ARMORLEGSHEAVY:   if (ACEIT_Needs_Armor(self, ITEMLIST_ARMORLEGSHEAVY))   return 0.8; break;


		// Bagman
		case ITEMLIST_SAFEBAG1:
			if ((int)teamplay->value == 1)
			{	//deposit cash
				if (self->client->pers.team == TEAM_1 && (self->client->pers.currentcash >= 50 || self->client->pers.bagcash >= 50))
				{
					//ToDo: set long term goal if cash was picked up
					return 4.0;
				}
				else if (self->client->pers.team == TEAM_2)
				{	//if enamy safe has cash and player is not full
					if (team_cash[TEAM_1] > 0 && self->client->pers.bagcash < MAX_BAGCASH_PLAYER)
						return 4.0;
				}
			}
			break;
		case ITEMLIST_SAFEBAG2:
			if ((int)teamplay->value == 1)
			{	//deposit cash
				if (self->client->pers.team == TEAM_2 && (self->client->pers.currentcash >= 50 || self->client->pers.bagcash >= 50))
				{
					//ToDo: set long term goal if cash was picked up
					return 4.0;
				}
				else if (self->client->pers.team == TEAM_1)
				{	//if enamy safe has cash and player is not full
					if (team_cash[TEAM_2] > 0 && self->client->pers.bagcash < MAX_BAGCASH_PLAYER)
						return 4.0;
				}
			}
			break;
		case ITEMLIST_CASHROLL:
		case ITEMLIST_CASHBAGSMALL:
		case ITEMLIST_CASHBAGLARGE:
			if ((int)teamplay->value == 1)
			{
				//hypov8 let cash fall for 3 sec first
				if (timestamp <= level.time + 57)
				{
					if ((self->client->pers.currentcash < 60 && self->client->pers.bagcash < 60))
					{
						//ToDo: set long term goal if cash was picked up
						return 4.0;
					}
				}
			}
			break;


		// Weapon Mods
		case ITEMLIST_HMG_COOL_MOD:
			if (!(self->client->pers.pistol_mods & WEAPON_MOD_COOLING_JACKET)) 
				return 1.2; 
			break;
		case ITEMLIST_PISTOLMOD_DAMAGE:
			if (!(self->client->pers.pistol_mods & WEAPON_MOD_DAMAGE))
				return 0.5;
			break;
		case ITEMLIST_PISTOLMOD_RELOAD:
			if (!(self->client->pers.pistol_mods & WEAPON_MOD_RELOAD))
				return 0.5;
			break;
		case ITEMLIST_PISTOLMOD_ROF:
			if (!(self->client->pers.pistol_mods & WEAPON_MOD_ROF))
				return 0.5;
			break;
	

		case ITEMLIST_PACK: 
			if (self->client->pers.max_bullets < 300) //must not have pack yet. does not check low ammo..
				return 0.5; 
			break;

		case ITEMLIST_TELEPORTER:
		case ITEMLIST_TRIG_PUSH://"trigger_push"
			if (self->acebot.state == BOTSTATE_WANDER)//!self->acebot.node_goal)
			{
				if ((rand() % 10) == 5)
					return 0.1;
			}
			else
			{
				if ((rand() % 20) == 5)
					return 0.1;
			}
			break;

		//case ITEMLIST_TELEPORTER:
		//	return 0.1;

		default:	
			return 0.0;			
	}

	return 0.0;	
}


//hypo add. get gun items after spawning
float ACEIT_ItemNeed_justSpawned(edict_t *self, int aceItemID, float timestamp, int spawnflags)
{
	//gitem_t *itemArmor;
	int kpItemID;

	// Make sure item is at least close to being valid
	if (aceItemID < ITEMLIST_NULL || aceItemID > ITEMLIST_END)
		return 0.0;

	kpItemID = aceID_toItemID[aceItemID];

	// Make sure item is at least close to being valid
	if (kpItemID < 0 || kpItemID > 100)
		return 0.0;

	switch (aceItemID)
	{
		// Weapons
	case ITEMLIST_CROWBAR: if (!self->client->pers.inventory[kpItemID])return 0.1; break;
	case ITEMLIST_PISTOL:
	case ITEMLIST_SPISTOL:
	case ITEMLIST_SHOTGUN:
	case ITEMLIST_TOMMYGUN:
	case ITEMLIST_GRENADELAUNCHER:
	case ITEMLIST_FLAMETHROWER:	if (!self->client->pers.inventory[kpItemID]) return 2.8; break; //was 1.8

	case ITEMLIST_BAZOOKA:
	case ITEMLIST_HEAVYMACHINEGUN: if (!self->client->pers.inventory[kpItemID]) return 3.0; break; //was 2.0


	case ITEMLIST_PISTOLMOD_DAMAGE:
		if (!(self->client->pers.pistol_mods & WEAPON_MOD_DAMAGE))
			return 0.5;
		break;
	case ITEMLIST_PISTOLMOD_RELOAD:
		if (!(self->client->pers.pistol_mods & WEAPON_MOD_RELOAD))
			return 0.5;
		break;
	case ITEMLIST_PISTOLMOD_ROF:
		if (!(self->client->pers.pistol_mods & WEAPON_MOD_ROF))
			return 0.5;
		break;

	default:
		return 0.0;
	}
	return 0.0;
}

//lookup items and assign them a bot item index. 
//enable faster lookup later
void ACEIT_InitClassnameToIndex()
{
	int i;
	for (i = 0; i < 256; i++)
	{
		itemToAce[i] = ITEMLIST_INVALID;
		aceID_toItemID[i] = 0;
	}
	//armor
	itemToAce[ITEM_INDEX(FindItemByClassname("item_armor_helmet"))]       = ITEMLIST_ARMORHELMET;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_armor_jacket"))]       = ITEMLIST_ARMORJACKET;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_armor_legs"))]         = ITEMLIST_ARMORLEGS;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_armor_helmet_heavy"))] = ITEMLIST_ARMORHELMETHEAVY;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_armor_jacket_heavy"))] = ITEMLIST_ARMORJACKETHEAVY;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_armor_legs_heavy"))]   = ITEMLIST_ARMORLEGSHEAVY;
	//misc items
	itemToAce[ITEM_INDEX(FindItemByClassname("item_adrenaline"))]         = ITEMLIST_ADRENALINE;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_health_lg"))]          = ITEMLIST_HEALTH_LARGE;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_health_sm"))]          = ITEMLIST_HEALTH_SMALL;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_pack"))]               = ITEMLIST_PACK;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_cashroll"))]           = ITEMLIST_CASHROLL;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_cashbaglarge"))]       = ITEMLIST_CASHBAGLARGE;
	itemToAce[ITEM_INDEX(FindItemByClassname("item_cashbagsmall"))]       = ITEMLIST_CASHBAGSMALL;

	//weapons
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_blackjack"))]       = ITEMLIST_BLACKJACK;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_crowbar"))]         = ITEMLIST_CROWBAR;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_pistol"))]          = ITEMLIST_PISTOL;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_spistol"))]         = ITEMLIST_SPISTOL;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_shotgun"))]         = ITEMLIST_SHOTGUN;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_tommygun"))]        = ITEMLIST_TOMMYGUN;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_heavymachinegun"))] = ITEMLIST_HEAVYMACHINEGUN;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_grenadelauncher"))] = ITEMLIST_GRENADELAUNCHER;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_bazooka"))]         = ITEMLIST_BAZOOKA;
	itemToAce[ITEM_INDEX(FindItemByClassname("weapon_flamethrower"))]    = ITEMLIST_FLAMETHROWER;

	//ammo
	itemToAce[ITEM_INDEX(FindItemByClassname("ammo_grenades"))]  = ITEMLIST_GRENADES;
	itemToAce[ITEM_INDEX(FindItemByClassname("ammo_shells"))]    = ITEMLIST_SHELLS;
	itemToAce[ITEM_INDEX(FindItemByClassname("ammo_bullets"))]   = ITEMLIST_BULLETS;
	itemToAce[ITEM_INDEX(FindItemByClassname("ammo_rockets"))]   = ITEMLIST_ROCKETS;
	itemToAce[ITEM_INDEX(FindItemByClassname("ammo_308"))]       = ITEMLIST_AMMO308;
	itemToAce[ITEM_INDEX(FindItemByClassname("ammo_cylinder"))]  = ITEMLIST_CYLINDER;
	itemToAce[ITEM_INDEX(FindItemByClassname("ammo_flametank"))] = ITEMLIST_FLAMETANK;

	//mods
	itemToAce[ITEM_INDEX(FindItem("Pistol_Mods"))] = ITEMLIST_WEAPON_MOD; // "pistol_mod_damage", "pistol_mod_reload","pistol_mod_rof" , "hmg_mod_cooling"


	//should not happen. but just incase.
	if (itemToAce[0] != ITEMLIST_INVALID)
		itemToAce[0] = ITEMLIST_INVALID; //todo: warn. entity list invalid?

	//use aceID to lookup kp entity
	for (i = 1; i < 256; i++)
	{
		if (itemToAce[i] != ITEMLIST_INVALID)
			aceID_toItemID[itemToAce[i]] = i;
	}
}


///////////////////////////////////////////////////////////////////////
// Convert a classname to its index value
//
// I prefer to use integers/defines for simplicity sake. This routine
// can lead to some slowdowns I guess, but makes the rest of the code
// easier to deal with.
///////////////////////////////////////////////////////////////////////
botItemID_t ACEIT_ClassnameToIndex(edict_t *item, qboolean updateID)
{
	botItemID_t botItemID = ITEMLIST_INVALID;

	if (item->acebot.botEntityID > 0)
		return item->acebot.botEntityID;
	else if (!updateID)
		return ITEMLIST_INVALID;		

	if (item->classname == NULL)
		return ITEMLIST_INVALID;

	//not an item...
	if (item->item == NULL) //func_explosive
	{
		//misc items
		if (strcmp(item->classname, "trigger_push") == 0)
			return ITEMLIST_TRIG_PUSH;
		if (strcmp(item->classname, "misc_teleporter") == 0)
			return ITEMLIST_TELEPORTER;
		if (strcmp(item->classname, "func_plat") == 0)
			return ITEMLIST_FUNCPLAT;

		//projectiles
		if (strcmp(item->classname, "rocket") == 0)
			return ITEMLIST_ROCKET;
		if (strcmp(item->classname, "grenade") == 0)
			return ITEMLIST_GRENADE;

		if (strcmp(item->classname, "dm_safebag") == 0)
		{
			if (item->style == 1)
				return ITEMLIST_SAFEBAG1;
			else if (item->style == 2)
				return ITEMLIST_SAFEBAG2;
			//should not be other than 1or2
		}
		return ITEMLIST_INVALID;
	}

	botItemID = ITEM_INDEX(item->item);
	if (botItemID < 1)
		return ITEMLIST_INVALID;

	botItemID = itemToAce[botItemID];


	//special item
	if (botItemID == ITEMLIST_SAFEBAG)
	{
		switch (item->style)
		{
			case 1:
				return ITEMLIST_SAFEBAG1;
			case 2:
				return ITEMLIST_SAFEBAG2;
		}
	}

	//special item
	else if (botItemID == ITEMLIST_WEAPON_MOD)
	{
		int modIndex = item->count; //weapon mod uses this as index
		switch ( modIndex)
		{
			case 1:
				return ITEMLIST_PISTOLMOD_ROF;
			case 2:
				return ITEMLIST_PISTOLMOD_RELOAD;
			case 3:
				return ITEMLIST_PISTOLMOD_DAMAGE;
			case 4:
				return ITEMLIST_HMG_COOL_MOD;
		}
	}

	return botItemID;
}


///////////////////////////////////////////////////////////////////////
// Only called once per level, when saved will not be called again
//
// Downside of the routine is that items can not move about. If the level
// has been saved before and reloaded, it could cause a problem if there
// are items that spawn at random locations.
//
#if HYPODEBUG
#define DEBUG_ACE // uncomment to write out items to a file.
#endif
///////////////////////////////////////////////////////////////////////
void ACEIT_BuildItemNodeTable(qboolean reLinkEnts)
{
	edict_t *items;
	botItemID_t item_index;
	short i;
	vec3_t v, v1, v2, itm_pos;
	botnode_t node;

#ifdef DEBUG_ACE
	FILE *pOut; // for testing
	cvar_t	*game_dir;
	char buf[MAX_QPATH], *dir;

	game_dir = gi.cvar("game", "", 0);
	dir = game_dir->string[0] ? game_dir->string : "main";
	Com_sprintf(buf, sizeof(buf), "%s/items.txt", dir);

	pOut = fopen(buf, "wt");
	if (pOut == NULL) //hypov8 botmatch/items.txt
	{
		gi.dprintf(" ACE: WARNING: Cant open %s\n", buf);
		return;
	}

	fprintf(pOut, "Map: %s\n",level.mapname);
#endif

	num_items = 0;

	// Add game items
	items = g_edicts + (int)maxclients->value + BODY_QUEUE_SIZE +1;
	for (; items < &g_edicts[globals.num_edicts]; items++)
	{
		qboolean XY_Match = false;

		// filter invalid items. caution: can be invalid if level starts to early
		if (items->solid == SOLID_NOT)
			continue;
		if (!items->classname)
			continue;

		VectorCopy(items->s.origin, itm_pos);

		/////////////////////////////////////////////////////////////////
		// Items
		/////////////////////////////////////////////////////////////////
		item_index = ACEIT_ClassnameToIndex(items, true);

		////////////////////////////////////////////////////////////////
		// SPECIAL NAV NODE DROPPING CODE
		////////////////////////////////////////////////////////////////
		// Special node dropping for platforms
		if (item_index == ITEMLIST_FUNCPLAT) //"func_plat"
		{
			if (!reLinkEnts)
			{ //todo: set id in entity?
				item_table[num_items].node = ACEND_AddNode(items, BOTNODE_PLATFORM, true);
				item_table[num_items].ent = items;
				item_table[num_items].item = ITEMLIST_FUNCPLAT;
				num_items++;
				continue; //add hypov8
			}
			//item_index = ITEMLIST_END;
		}

		// Special node dropping for teleporters
		else if (item_index == ITEMLIST_TELEPORTER) //"misc_teleporter"
		{
			if (!reLinkEnts)
			{
				item_table[num_items].node = ACEND_AddNode(items, BOTNODE_TELEPORTER, true);
				item_table[num_items].item = ITEMLIST_TELEPORTER;
				num_items++;
				continue; //add hypov8
			}
			//item_index = ITEMLIST_END;
		}

		// Special node dropping for trigger_push
		else if (item_index == ITEMLIST_TRIG_PUSH) //"trigger_push"
		{
			if (!reLinkEnts)
				ACEND_AddNode(items, BOTNODE_TRIGPUSH, true); //BOTNODE_JUMP
			continue; //just drop a node. not linked to an entity
		}


#ifdef DEBUG_ACE
		if (item_index == ITEMLIST_INVALID)
			fprintf(pOut, "%-10s item: %-25s node: %4d pos: ( %8.2f %8.2f %8.2f )\n", 
				"Rejected", items->classname, -1, itm_pos[0], itm_pos[1], itm_pos[2]);
		/*else
			fprintf(pOut, "%-10s item: %-25s node: %4d pos: %.2f %.2f %.2f\n", 
				"", items->classname, item_table[num_items].node, itm_pos[0], itm_pos[1], itm_pos[2]);*/
#endif		

		if (item_index == ITEMLIST_INVALID)
			continue;

		// add a pointer to the item entity
		item_table[num_items].ent = items;
		item_table[num_items].item = item_index;

		// If new, add nodes for items
		if (!reLinkEnts)
		{
			// Add a new node at the item's location.
			item_table[num_items].node = ACEND_AddNode(items, BOTNODE_ITEM, true);
			num_items++;
		}
		else // Now if rebuilding, just relink ent structures 
		{
			///////////////////////
			// Find matching node to map iteam
			for (i = 0; i < numnodes; i++)
			{
				node = nodes[i];
				if (node.type == BOTNODE_ITEM  // valid/routable item types
					|| node.type == BOTNODE_TELEPORTER 
					|| node.type == BOTNODE_DRAGON_SAFE 
					|| node.type == BOTNODE_NIKKISAFE 
					|| node.type == BOTNODE_PLATFORM)
				{
					///////////////////////////////////////////////////
					//get items location, shift up to match route table
					VectorCopy(itm_pos, v);
					if (node.type == BOTNODE_PLATFORM)
					{
						VectorCopy(items->maxs, v1);
						VectorCopy(items->mins, v2);
						//hypov8 snap items to short!!!
						// To get the center
						v[0] = (v1[0] - v2[0]) / 2 + v2[0];
						v[1] = (v1[1] - v2[1]) / 2 + v2[1];
						v[2] = items->maxs[2] + items->pos2[2]; //+ BOTNODE_PLATFORM_32;
					}
					// shift nodes up to match PathMap creation height of 24 units
					v[2] += ACEND_NodeOffset(node.type);

					///////////////////////////////
					//do we have a matching node XY
					if (v[0] == node.origin[0] && v[1] == node.origin[1])
						XY_Match = true;

					///////////////////////////////
					//old format fixes
					//node moved down in v38..
					if (node.type == BOTNODE_TELEPORTER && XY_Match){
						if (v[2] == node.origin[2] - 16)
							node.origin[2] -= 16;
					}

					//////////////////////////////////
					// found a match now link to facts
					if (XY_Match &&	v[2] == node.origin[2])
					{					
						item_table[num_items].node = i;
#ifdef DEBUG_ACE
						fprintf(pOut, "%-10s item: %-25s node: %4d pos: ( %+8.2f %+8.2f %+8.2f )\n", 
							"Relink", items->classname, item_table[num_items].node, itm_pos[0], itm_pos[1], itm_pos[2]);
#endif							
						num_items++;
						break; //add hypov8. stop it serching for new items. will get stuck if item is at same origin
					}
				}
			}

			//cant find a match.
			if (i == numnodes)
			{
				level.aceNodesCurupt++;

				//no node matchig XY cords. posible crc issue?
				if (XY_Match == false 
					&& numnodes < MAX_BOTNODES 
					&& num_items < MAX_EDICTS 
					&& item_index != ITEMLIST_END)
				{	
					if (item_index == ITEMLIST_FUNCPLAT) //"func_plat"
					{
						item_table[num_items].node = ACEND_AddNode(items, BOTNODE_PLATFORM, true);
					}
					else if (item_index == ITEMLIST_TELEPORTER) //"misc_teleporter"
					{
						item_table[num_items].node = ACEND_AddNode(items, BOTNODE_TELEPORTER, true);
					}
					else if (item_index == ITEMLIST_TRIG_PUSH) //"trigger_push"
					{
						ACEND_AddNode(items, BOTNODE_TRIGPUSH, true); //converted to BOTNODE_JUMP...
						//continue; //just drop a node. not linked to an entity
					}
					else
					{
						item_table[num_items].node = ACEND_AddNode(items, BOTNODE_ITEM, true);//hypov8 todo: should we add a node
					}

					if (item_index != ITEMLIST_TRIG_PUSH)
					{
#ifdef DEBUG_ACE
						fprintf(pOut, "%-10s item : %-25s node: %4d pos: ( %+8.2f %+8.2f %+8.2f ) (matching XY:%s)\n",
							"link fix", items->classname, item_table[num_items].node, itm_pos[0], itm_pos[1], itm_pos[2], XY_Match ? "true" : "false");
#endif
						num_items++;
					}
				}
				else
				{
#ifdef DEBUG_ACE
					fprintf(pOut, "%-10s item : %-25s node: %4d pos: ( %+8.2f %+8.2f %+8.2f ) (matching XY:%s)\n",
						"link fail", items->classname, -1, itm_pos[0], itm_pos[1], itm_pos[2], XY_Match ? "true" : "false");
#endif
				}

#ifdef HYPODEBUG //allways show in my debug ver
				gi.dprintf(" ACE: WARNING: Relink item:%s pos:( %1.1f %1.1f %1.1f ) match_XY:%s\n",
					items->classname, itm_pos[1], itm_pos[2], XY_Match? "true": "false" );
#endif
			}
		}
	}

#ifdef DEBUG_ACE
	fclose(pOut);
#endif

}



