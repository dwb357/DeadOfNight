/* ************************************************************************
 *  file: mobact.c , mobile action module.                 part of dikumud *
 *  usage: procedures generating 'intelligent' behavior in the mobiles.    *
 *  copyright (c) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/27 11:02:05 $
*  $Revision: 1.44.2.1.2.1 $
 ************************************************************************* */

#include "config.h"

#include <cstdio>

#include "structs.h"
#include "handler.h"
#include "db.h"
#include "comm.h"
#include "opinion.h"
#include "trap.h"
#include "spells.h"
#include "act.h"
#include "multiclass.h"
#include "fight.h"
#include "utility.h"
#include "constants.h"
#include "mobact.h"
#include "skills.h"
#include "util_str.h"
#include "track.h"
#include "sound.h"
#include "actor.h"
#include "ringlog.h"
#include "race.h"
#include "util_mem.h"
#include "utils.h"
#include "occur.h"
#include "vnum.h"
#include "util_num.h"

/* forward declarations */
int AssistFriend( char_data *ch);
int MobFriend( char_data *ch, char_data *f);
int mobile_sounds(char_data* ch);

char_data *aggro_scan(char_data *mob, int range, int cnd, int *tdr) 
{
    int i, r, rm = mob->in_room;

    for (i=0;i<6;i++) {
	r = 0;
	rm = mob->in_room;
	while (r<range) {
	    if (mob->clearpath(rm,i)) {
		rm = real_roomp(rm)->dir_option[i]->to_room;
		r++;
		CHAR_IN_CHARLIST(spud, real_roomp(rm)->people)
		    if(CAN_SEE(mob, spud) &&
		       !IS_MOB(spud) &&
		       !IS_GOD(spud) &&
		       (!IS_SET(mob->mob_act, ACT_STAY_ZONE) ||
			real_roomp(rm)->zone == 
			real_roomp(mob->in_room)->zone))
			{
			    *tdr = i; 
			    if (cnd==0) return spud;
			}
		END;
	    } else {
		r = range + 1;
	    }
	}
    }
    return NULL;
}

int mobile_guardian(char_data *ch)
{
    char_data *targ = 0;
    int i;
  
    if (ch->in_room > -1) {
	if ((!ch->master) || (!IS_AFFECTED(ch, AFF_CHARM)))
	    return FALSE;
	char_data* master = FindChar(ch->master);
	if (master->fighting)
	{
	    for(i=0; i<10 ;i++) 
	    {
		if((targ = master->FindAnAttacker()))
		    break;
	    }
      
	    if(!targ)
		return FALSE;
	    
	    if (!targ->SameRace(ch)) 
	    {
		if (IsHumanoid(ch)) 
		{
		    act("$n screams 'I must protect my master!'", 
			FALSE, ch, 0, 0, TO_ROOM);
		} 
		else 
		{
		    act("$n growls angrily!", 
			FALSE, ch, 0, 0, TO_ROOM);
		}
		if ((CAN_SEE(ch, targ)) && (ch->in_room == master->in_room))
		{
		    ch->hit_mob(targ,0);
		    return TRUE;
		}
	    }
	}
    }

    return FALSE;
}

int char_data::mobile_wander()
{
    int	door = 0;
    room_direction_data	*exitp = 0;
    room_data*	rp = 0;
    room_data*	dst;
  
    if(GET_POS(this) != POSITION_STANDING ||
       (door = number(0, 15)) > 5 ||
       (rp = real_roomp(in_room)) == NULL ||
       (exitp = EXIT(rp, door)) == NULL ||
       !exit_ok(exitp, &dst) ||
       IS_SET(dst->room_flags, NO_MOB) ||
       IS_SET(dst->room_flags, DEATH) ||
       (IS_SET(mob_act, ACT_STAY_ZONE) &&
	(rp->zone != real_roomp(in_room)->zone)))
	return FALSE;
  
    if (IsHumanoid(this) ? CAN_GO_HUMAN(rp, door) : CAN_GO(rp, door)) {
	if (last_direction == door) {
	    last_direction = -1;
	} else {
	    last_direction = door;
	    go_direction(door, 0);
	    return TRUE;
	}
    }

    return FALSE;
}

void FoundHated (char_data *ch, char_data *targ)
{
  if (ch->check_peaceful("This room is too peaceful to fight in.\n\r")) {
    return;
  }

  if (IsHumanoid(ch)) {
      act ("You see $N and fumes with rage...",TRUE,ch,0,targ,TO_CHAR);
      act ("$n sees $N and fumes with rage...",TRUE,ch,0,targ,TO_NOTVICT);
      act ("$n sees you and fumes with rage...",TRUE,ch,0,targ,TO_VICT);
  } else {
      act ("You growl ferociously at $N...",TRUE,ch,0,targ,TO_CHAR);
      act ("$n growls ferociously at $N...",TRUE,ch,0,targ,TO_NOTVICT);
      act ("$n growls ferociously at you...",TRUE,ch,0,targ,TO_VICT);
  }

  ch->hit_mob(targ, 0);
}

int char_data::MobHunt()
{
  int res, dest;
  char_data* vict;
  
  if(IS_PC(this))
      return 0;

  if(!hunt_info)
    return 0;
  
  if(persist<=0)
  {
    ClearHunt(this);
    return 0;
  }

  persist -= 1;
  vict = hunt_info->victim;
  dest = hunt_info->dest;

  if((res = track(this)) != -1)
  {
    go_direction(res, 1);
    if(vict)
    {
      if(vict->in_room == in_room)
      {
	if(Hates(vict))
	  FoundHated(this, vict);
	ClearHunt(this);
      }
    }
    else if(dest == in_room)
    {
      ClearHunt(this);
    }
    return 1;
  }
  return 0;
}

int MobScavenge(char_data *ch)
{
    room_data* rp = real_roomp(ch->in_room);

    if(!rp->contents.empty() && !number(0,5)) {
	int max = 1;
	obj_data *best_obj = 0;
	
	OBJ_IN_OBJLIST(obj, rp->contents)
	    if (CAN_GET_OBJ(ch, obj)) {
		if (obj->cost > max) {
		    best_obj = obj;
		    max = best_obj->cost;
		}
	    }
	END;
    
	if (best_obj) {
	    if (CheckForAnyTrap(ch, best_obj))
		return TRUE;
      
	    obj_from_room(best_obj);
	    obj_to_char(best_obj, ch);
	    act("$n gets $p.",FALSE,ch,best_obj,0,TO_ROOM);
	    if((!CAN_WEAR(best_obj, WEAR_ONHAND)) && (can_wear_test(ch,best_obj))) 
		do_wear(ch,fname(OBJ_NAME(best_obj)),0); /*** wear item ***/
	    return TRUE;
	}
    }
    return FALSE;
}

void char_data::do_attack(char_data* vict) {
    if(!OccurToMob(vict, occurFume, 0, NULL))
	hit_mob(vict, 0);
}

void char_data::mobile_activity() {
    char_data *tmp_ch = 0;
 
    // has the mob croaked already and it got missed?
    if(Ident() == -1)
    {
	print_log("mobile_activity: %s says, \"But I'm dead!\"",
		  GET_NAME(this));
	return;
    }

    /* polies don't do auto actions */
    if(IS_SET(mob_act, ACT_POLYSELF))
	return;

    if(IS_PC(this)) 
    {
	print_log("mobile_activity: %s is a pc!", GET_NAME(this));
	return;
    }

    /* some status checking for errors */
    if(!real_roomp(in_room))
    {
	print_log("Room %d nonexistent: moving %s to RECALL", 
		  in_room, GET_NAME(this));
	char_from_room();
	char_to_room(ROOM_RECALL);
    }

    /* bound mobs are unable to do specials */
    if (binded_by)
	return;
    
    /* neither do lurkers */
    if(IS_SET(mob_act, ACT_LURKER))
	return;
    
    if(MobHunt())
	return;
    
    /* check to see if the monster is possessed */
    ring_log(0, "Doing mob actions: %s\n", GET_NAME(this));
    
    /* if we're already fighting or sleeping don't do any of this stuff */
    if(fighting)
	return;
    
    if(OccurToMob(NULL, occurIdle, 0, NULL))
	return;
	
    if(!AWAKE(this))
	return;
    
    if(AssistFriend(this))
	return;
    
    if (IS_SET(mob_act, ACT_SCAVENGER) && MobScavenge(this))
	return;

    if (!IS_SET(mob_act, ACT_SENTINEL) && mobile_wander())
	return;

    if ((GET_HIT(this) < (GET_MAX_HIT(this)/2)) &&
	IS_SET(mob_act, ACT_AFRAID) &&
	((tmp_ch = FindAFearee()) != NULL))
    {
	do_flee(this, "", 0);
	return;
    }
    
    if (IS_SET(mob_act, ACT_HATEFUL) && (tmp_ch = FindAHatee()))
    {
	FoundHated (this, tmp_ch);
	return;
    }

    if (IS_SET(mob_act, ACT_AFRAID) &&
	(tmp_ch = FindAFearee())!= NULL)
    {
	do_flee(this, "", 0);
	return;
    }

    if (IS_SET(mob_act, ACT_AGGRESSIVE) ||
	IS_SET(mob_act, ACT_META_AGG))
    {
	tmp_ch = FindVictim(IS_SET(mob_act, ACT_META_AGG));
	if (tmp_ch)
	{
	    if (check_peaceful("You can't seem to exercise your violent tendencies.\n\r"))
	    {
		act("$n growls impotently", TRUE, this, 0, 0, TO_ROOM);
		return;
	    }

	    /* check to see if the player is aggressive */
	    if(IS_SET(tmp_ch->flags, PLR_AGGR) &&
	       (!tmp_ch->fighting) &&
	       CAN_SEE(tmp_ch, this))
	    {
		act("$n fumes with rage and attacks $N for no reason!",
		    TRUE,tmp_ch,0,this,TO_ROOM);
		act("You fume with rage and heroically attack $N!",
		    FALSE,tmp_ch,0,this,TO_CHAR);
		tmp_ch->hit_mob(this, 0);
		return;
	    }

	    do_attack(tmp_ch);
	    return;
	}
    }

    if (IS_SET(mob_act, ACT_GUARDIAN) && mobile_guardian(this))
	return;
}
  
  
  
int char_data::SameRace(char_data *ch2) {    
    if (!ch2)
      return FALSE;
    
    if (this == ch2)
      return TRUE;
    
    if (IS_NPC(this) && IS_NPC(ch2) && nr == ch2->nr)
	return TRUE;
    
    if (in_group(this,ch2))
      return TRUE;
    
    if (GET_RACE(this) == GET_RACE(ch2)) {
      return TRUE;
    }
    
    return FALSE;
}
  
int AssistFriend( char_data *ch)
{
    char_data *damsel, *targ;
    room_data* rp;
    
    damsel = 0;
    targ = 0;
  
    if(!(rp = real_roomp(ch->in_room)))
    {
	ch->char_to_room(ROOM_VOID);
	return FALSE;
    }
  
    /* if we're the only one in the room, don't bother */
    if(rp->mob_count <= 1)
	return FALSE;
    
    /* if we're blind, don't bother */
    if(IS_AFFECTED(ch, AFF_BLIND))
	return FALSE;
    
    if (ch->check_peaceful(""))
	return FALSE;
  
    /* wimps don't assist */
    if(IS_SET(ch->mob_act, ACT_WIMPY))
	return FALSE;
    
    /*
       find the people who are fighting
       */
  
    CHAR_IN_CHARLIST(tmp_ch, rp->people)
	char_data*	race = 0;
	
	if(tmp_ch->fighting && CAN_SEE(ch, tmp_ch))
	{
	    if(tmp_ch->nr == ch->nr)
	    {
		damsel = tmp_ch;
		break;
	    }
	    else if(MobFriend(tmp_ch, ch))
		race = tmp_ch;
	}

	if(!damsel)
	    damsel = race;
    END;
  
    if (damsel) 
    {
	/*
	   check if the people in the room are fighting.
	   */
	targ = damsel->FindAnAttacker();
	if (targ && targ->fighting && (targ->in_room == ch->in_room))
	{
	    if (!IS_AFFECTED(ch, AFF_CHARM) || ch->master != targ->Ident()) 
	    {
		ch->hit_mob(targ, 0);
		return TRUE;
	    }
	}
    }
    return FALSE;
}
  
obj_data* char_data::FindABetterWeapon(obj_data* best, obj_data* obj) {
    if(!best || !IS_WEAPON(best))
	return obj;

    if(!obj || !IS_WEAPON(obj))
	return best;

    return GetDamage(best, this) >= GetDamage(obj, this) ? best : obj;
}
    
obj_data* char_data::FindABetterWeapon(obj_data* best, OBJLIST& list) {
    int		dam = best ? GetDamage(best, this) : 0;

    OBJ_IN_OBJLIST(obj, list)
	if(IS_WEAPON(obj))
	{
	    int		t = GetDamage(obj, this);

	    if(!best || (t > dam))
	    {
		best = obj;
		dam = t;
	    }
	}
    END;

    return best;
}

void char_data::FindABetterWeapon() {
    obj_data *best;
    obj_data *item;
    /*
      pick up and wield weapons
      Similar code for armor, etc.
    */
  
    /* check whether this mob can wield */
    if (!HasHands(this)) return;
  
    if (!real_roomp(in_room)) return;
  
    /* check room */
    best = FindABetterWeapon(NULL, real_roomp(in_room)->contents);

    /* check inv */
    best = FindABetterWeapon(best, carrying);

    /* check current weapon */
    best = FindABetterWeapon(best, FindObject(equipment[WEAR_ONHAND]));
    // direct pass OK, FindABetterWeapon understands NULL.

    if(!best)
	return;

    if (GetHandDamage(this) > GetDamage(best, this))
    {
	if ((item=FindObject(equipment[WEAR_ONHAND]))) {
	    do_remove(this, OBJ_NAME(item), 0);
	}
    }
    else
    {
	/*
	  out with the old, in with the new
	*/
	if (best->carried_by == Ident()) {
	    if ((item=FindObject(equipment[WEAR_ONHAND]))) {
		do_remove(this, OBJ_NAME(item), 0);
	    }
	    do_wield(this, OBJ_NAME(best), 0);
	} else if (best->equipped_by == Ident()) {
	    /* do nothing */
	    return;
	} else {
	    do_get(this, OBJ_NAME(best), 0);
	}      
    }
}
      
/*
  check to see if a mob is a friend

*/


int MobFriend( char_data *ch, char_data *f)
{
    if(ch->master == f->Ident())	
	return TRUE;
    
    if (ch->SameRace(f)) {
	if (IS_GOOD(ch)) {
	    return IS_GOOD(f);
	} else if (IS_NPC(f))
	    return(TRUE);
    }
    return(FALSE);
}

int mobile_sounds(char_data* ch)
{
    char buf[256];
    
    if(ch->sounds && !IS_PC(ch) && (number(0, 5) == 0))
    {
	if (ch->default_pos > POSITION_SLEEPING)
	{
	    if (GET_POS(ch) > POSITION_SLEEPING)
		MakeNoise(ch->in_room, ch->sounds, ch->distant_snds);
	    else if (GET_POS(ch) == POSITION_SLEEPING)
	    {
		/*
		 * snore 
		 */	 
		snprintf(buf, sizeof(buf), 
			 "%s snores loudly.\n\r", GET_NAME(ch));
		MakeNoise(ch->in_room, buf, 
			  "You hear a loud snore nearby.\n\r");
	    }
	}
	else if (GET_POS(ch) == ch->default_pos)
	{
	    /*
	     * Make the sound
	     */       
	    MakeNoise(ch->in_room, ch->sounds, ch->distant_snds);
	}

	return 1;
    }

    return 0;
}

int char_data::go_direction(int dir, int tracking) {
    room_data *rp = real_roomp(in_room);
    room_data *new_room;
    
    if (fighting)
	return 0;
    if (!IS_PC(this))
    {
	new_room=real_roomp(rp->dir_option[dir]->to_room);
	if(!tracking)
	{
	    if(IS_SET(new_room->room_flags, NO_MOB))
		return 0;
	}
	if(IS_SET(mob_act, ACT_STAY_ZONE) &&
	   new_room->zone != rp->zone)
	    return 0;
    }
    if (!IS_SET(EXIT(rp,dir)->exit_info, EX_CLOSED))
    {
	do_move(this, "", dir+1);
	return 1;
    }
    else if ( IsHumanoid(this) && !IS_SET(EXIT(rp,dir)->exit_info, EX_LOCKED) )
    {
	open_door(dir);
	return 1;
    }
    return 0;
}
