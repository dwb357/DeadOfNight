/* ************************************************************************
 *  file: mobact.c , mobile action module.                 part of dikumud *
 *  usage: procedures generating 'intelligent' behavior in the mobiles.    *
 *  copyright (c) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1997/04/09 05:08:00 $
*  $Revision: 1.23 $
 ************************************************************************* */

#include "config.h"

#include <stdio.h>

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
#include "hash.h"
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

/* forward declarations */
int AssistFriend( struct char_data *ch);
int SameRace( struct char_data *ch1, struct char_data *ch2);
int MobFriend( struct char_data *ch, struct char_data *f);
int GetDamage(struct obj_data *w, struct char_data *ch);
int GetDamBonus(struct obj_data *w);
int GetHandDamage (struct char_data *ch);
int mobile_sounds(struct char_data* ch);

struct char_data *aggro_scan(struct char_data *mob, int range, int cnd, int *tdr) 
{
   int i, r, rm = mob->in_room;
   struct char_data *spud;

   for (i=0;i<6;i++) {
      r = 0;
      rm = mob->in_room;
      while (r<range) {
         if (clearpath(mob, rm,i)) {
            rm = real_roomp(rm)->dir_option[i]->to_room;
            r++;
            for (spud=real_roomp(rm)->people;spud;spud=spud->next_in_room) {
               if ((CAN_SEE(mob,spud))&&(!IS_MOB(spud))&&(GET_MAX_LEVEL(spud)<61)) {
                  if(!IS_SET(mob->mob_act,ACT_STAY_ZONE) ||
		     (real_roomp(rm)->zone==real_roomp(mob->in_room)->zone))
		  {
                     *tdr = i; 
                     if (cnd==0) return spud;
/*
                     if ((cnd==1)&&(is_pissed(mob,spud))) return spud;
*/
                  }
               }
            }
         } else {
            r = range + 1;
         }
      }
   }
   return NULL;
}

int mobile_guardian(struct char_data *ch)
{
    struct char_data *targ = 0;
    int i;
  
    if (ch->in_room > -1) {
	if ((!ch->master) || (!IS_AFFECTED(ch, AFF_CHARM)))
	    return FALSE;
	if (ch->master->fighting) { /**/
	    for(i=0; i<10 ;i++) {
		if((targ = FindAnAttacker(ch->master)))
		    break;
	    }
      
	    if(!targ)
		return FALSE;
	    
	    if (!SameRace(targ, ch)) {
		if (IsHumanoid(ch)) {
		    act("$n screams 'I must protect my master!'", 
			FALSE, ch, 0, 0, TO_ROOM);
		} else {
		    act("$n growls angrily!", 
			FALSE, ch, 0, 0, TO_ROOM);
		}
		if ((CAN_SEE(ch, targ)) && (ch->in_room == ch->master->in_room))
		{
		    hit(ch, targ,0);
		    return TRUE;
		}
	    }
	}
    }

    return FALSE;
}

int mobile_wander(struct char_data *ch)
{
    int	door = 0;
    struct room_direction_data	*exitp = 0;
    struct room_data*	rp = 0;
    struct room_data*	dst;
  
    if(GET_POS(ch) != POSITION_STANDING ||
       (door = number(0, 15)) > 5 ||
       (rp = real_roomp(ch->in_room)) == NULL ||
       (exitp = EXIT(rp, door)) == NULL ||
       !exit_ok(exitp, &dst) ||
       IS_SET(dst->room_flags, NO_MOB) ||
       IS_SET(dst->room_flags, DEATH) ||
       (IS_SET(ch->mob_act, ACT_STAY_ZONE) &&
	(rp->zone != real_roomp(ch->in_room)->zone)))
	return FALSE;
  
    if (IsHumanoid(ch) ? CAN_GO_HUMAN(rp, door) : CAN_GO(rp, door)) {
	if (ch->last_direction == door) {
	    ch->last_direction = -1;
	} else {
	    ch->last_direction = door;
	    go_direction(ch, door, 0);
	    return TRUE;
	}
    }

    return FALSE;
}

void ClearHunt (struct char_data *ch)
{
    path_kill(ch->hunt_info);
    ch->hunt_info = 0;
}

void FoundHated (struct char_data *ch, struct char_data *targ)
{
  if (check_peaceful(ch, "This room is too peaceful to fight in.\n\r")) {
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

  hit (ch, targ, 0);
}

int MobHunt(struct char_data *ch)
{
  int res, dest;
  struct char_data* vict;
  
  if(IS_PC(ch))
      return 0;

  if(!ch->hunt_info)
    return 0;
  
  if(ch->persist<=0)
  {
    path_kill(ch->hunt_info);
    ch->hunt_info = 0;
    return 0;
  }

  ch->persist -= 1;
  vict = ch->hunt_info->victim;
  dest = ch->hunt_info->dest;

  if((res = track(ch)) != -1)
  {
    go_direction(ch, res, 1);
    if(vict)
    {
      if(vict->in_room == ch->in_room)
      {
	if(Hates(ch, vict))
	  FoundHated (ch, vict);
	path_kill(ch->hunt_info);
	ch->hunt_info = 0;
      }
    }
    else if(dest == ch->in_room)
    {
      path_kill(ch->hunt_info);
      ch->hunt_info = 0;
    }
    return 1;
  }
  return 0;
}

int MobScavenge(struct char_data *ch)
{
  struct obj_data *best_obj=0, *obj=0;
  int max;
  
  if ((real_roomp(ch->in_room))->contents && !number(0,5)) {
    for (max = 1,best_obj = 0,obj = (real_roomp(ch->in_room))->contents;
	 obj; obj = obj->next_content) {
      if (CAN_GET_OBJ(ch, obj)) {
	if (obj->cost > max) {
	  best_obj = obj;
	  max = obj->cost;
	}
      }
    } /* for */
    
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

void mobile_activity(struct char_data *ch)
{
    struct char_data *tmp_ch = 0;
 
    /* polies don't do auto actions */
    if(IS_SET(ch->mob_act, ACT_POLYSELF))
	return;

    if(IS_PC(ch)) 
    {
	print_log("mobile_activity: %s is a pc!", GET_NAME(ch));
	return;
    }

    /* some status checking for errors */
    if(!real_roomp(ch->in_room))
    {
	log("Char not in correct room.  moving to RECALL ");
	char_from_room(ch);
	char_to_room(ch, ROOM_RECALL);
    }

    /* bound mobs are unable to do specials */
    if (ch->binded_by)
	return;
    
    /* neither do lurkers */
    if(IS_SET(ch->mob_act, ACT_LURKER))
	return;
    
    if(MobHunt(ch))
	return;
    
    /* check to see if the monster is possessed */
    ring_log(0, "Doing mob actions: %s\n", GET_NAME(ch));
    
    /* if we're already fighting or sleeping don't do any of this stuff */
    if(ch->fighting)
	return;
    
    if(OccurToMob(ch, NULL, occurIdle, 0, NULL))
	return;
	
    if(!AWAKE(ch))
	return;
    
    if(AssistFriend(ch))
	return;
    
    if (IS_SET(ch->mob_act, ACT_SCAVENGER) && MobScavenge(ch))
	return;

    if (!IS_SET(ch->mob_act, ACT_SENTINEL) && mobile_wander(ch))
	return;

    if ((GET_HIT(ch) < (GET_MAX_HIT(ch)/2)) &&
	IS_SET(ch->mob_act, ACT_AFRAID) &&
	((tmp_ch = FindAFearee(ch)) != NULL))
    {
	do_flee(ch, "", 0);
	return;
    }
    
    if (IS_SET(ch->mob_act, ACT_HATEFUL) && (tmp_ch = FindAHatee(ch)))
    {
	FoundHated (ch, tmp_ch);
	return;
    }

    if (IS_SET(ch->mob_act, ACT_AFRAID) &&
	(tmp_ch = FindAFearee(ch))!= NULL)
    {
	do_flee(ch, "", 0);
	return;
    }

    if (IS_SET(ch->mob_act,ACT_AGGRESSIVE))
    {
	tmp_ch = FindVictim(ch);
	if (tmp_ch)
	{
	    if (check_peaceful(ch,
			       "You can't seem to exercise your violent tendencies.\n\r"))
	    {
		act("$n growls impotently", TRUE, ch, 0, 0, TO_ROOM);
		return;
	    }

	    /* check to see if the player is aggressive towards aggressive mobs */
	    if (IS_SET(tmp_ch->flags,PLR_AGGR)
		&& (!tmp_ch->fighting) &&
		CAN_SEE(tmp_ch, ch))
	    {
		act("$n fumes with rage and attacks $N for no reason!",
		    TRUE,tmp_ch,0,ch,TO_ROOM);
		act("You fume with rage and heroicly attack $N!",
		    FALSE,tmp_ch,0,ch,TO_CHAR);
		hit(tmp_ch, ch, 0);
		return;
	    }

	    if(!OccurToMob(ch, tmp_ch, occurFume, 0, NULL))
		hit(ch, tmp_ch, 0);
	    return;
	}
    }
    if (IS_SET(ch->mob_act, ACT_META_AGG))
    {
	tmp_ch = FindMetaVictim(ch);
	if (tmp_ch) {
			if (check_peaceful(ch,
					   "You can't seem to exercise your violent tendencies.\n\r")) {
													   act("$n growls impotently", TRUE, ch, 0, 0, TO_ROOM);
													   return;
												       }

			/* check to see if the player is aggressive towards aggressive mobs */
			if (IS_SET(tmp_ch->flags, PLR_AGGR)
			    && (!tmp_ch->fighting))
			{
			    act("$n fumes with rage and attacks $N for no reason!",
				TRUE,tmp_ch,0,ch,TO_ROOM);
			    act("You fume with rage and heroicly attack $N!",
				FALSE,tmp_ch,0,ch,TO_CHAR);
			    hit(tmp_ch, ch, 0);
			    return;
			}

			if(!OccurToMob(ch, tmp_ch, occurFume, 0, NULL))
			    hit(ch, tmp_ch, 0);
			return;
		    }
    }

    if (IS_SET(ch->mob_act, ACT_GUARDIAN) && mobile_guardian(ch))
	return;
}
  
  
  
int SameRace( struct char_data *ch1, struct char_data *ch2)
{    
    if ((!ch1) || (!ch2))
      return(FALSE);
    
    if (ch1 == ch2)
      return(TRUE);
    
    if (IS_NPC(ch1) && IS_NPC(ch2) && ch1->nr == ch2->nr)
	return (TRUE);
    
    if (in_group(ch1,ch2))
      return(TRUE);
    
    if (GET_RACE(ch1) == GET_RACE(ch2)) {
      return(TRUE);
    }
    
    return(FALSE);
}
  
int AssistFriend( struct char_data *ch)
{
    struct char_data *damsel, *targ, *tmp_ch;
    struct room_data* rp;
    
    damsel = 0;
    targ = 0;
  
    if(!(rp = real_roomp(ch->in_room)))
    {
	char_to_room(ch, ROOM_VOID);
	return FALSE;
    }
  
    /* if we're the only one in the room, don't bother */
    if(rp->mob_count <= 1)
	return FALSE;
    
    /* if we're blind, don't bother */
    if(IS_AFFECTED(ch, AFF_BLIND))
	return FALSE;
    
    if (check_peaceful(ch, ""))
	return FALSE;
  
    /* wimps don't assist */
    if(IS_SET(ch->mob_act, ACT_WIMPY))
	return FALSE;
    
    /*
       find the people who are fighting
       */
  
    for(tmp_ch = rp->people ; tmp_ch ; tmp_ch = tmp_ch->next_in_room)
    {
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
    }
  
    if (damsel) 
    {
	/*
	   check if the people in the room are fighting.
	   */
	targ = FindAnAttacker(damsel);
	if (targ && targ->fighting && (targ->in_room == ch->in_room))
	{
	    if (!IS_AFFECTED(ch, AFF_CHARM) || ch->master != targ) 
	    {
		hit(ch, targ, 0);
		return TRUE;
	    }
	}
    }
    return FALSE;
}
  
void FindABetterWeapon(struct char_data *mob)
{
  struct obj_data *o, *best;
  /*
    pick up and wield weapons
    Similar code for armor, etc.
    */
  
  /* check whether this mob can wield */
  if (!HasHands(mob)) return;
  
  if (!real_roomp(mob->in_room)) return;
  
  /* check room */
  best = 0;
  for (o = real_roomp(mob->in_room)->contents; o; o = o->next_content) {
    if (best && IS_WEAPON(o)) {
      if (GetDamage(o,mob) > GetDamage(best,mob)) {
	best = o;
      }
    } else {
      if (IS_WEAPON(o)) {
	best = o;
      }
    }
  }
  /* check inv */
  for (o = mob->carrying; o; o=o->next_content) {
    if (best && IS_WEAPON(o)) {
      if (GetDamage(o,mob) > GetDamage(best,mob)) {
	best = o;
      }
    } else {
      if (IS_WEAPON(o)) {
	best = o;
      }
    }
  }
  
  if (mob->equipment[WEAR_ONHAND]) {
    if (best) {
       if (GetDamage(mob->equipment[WEAR_ONHAND],mob) >= GetDamage(best,mob)) {
          best = mob->equipment[WEAR_ONHAND];
       }
    } else {
      best = mob->equipment[WEAR_ONHAND];
    }
  }

  if (best) {
     if (GetHandDamage(mob) > GetDamage(best, mob)) {
        best = 0;
     }
  } else {
    return;  /* nothing to choose from */
  }

  if (best) {
      /*
	out with the old, in with the new
      */
      if (best->carried_by == mob) {
	 if (mob->equipment[WEAR_ONHAND]) {
            do_remove(mob, OBJ_NAME(mob->equipment[WEAR_ONHAND]), 0);
	 }
         do_wield(mob, OBJ_NAME(best), 0);
      } else if (best->equipped_by == mob) {
	/* do nothing */
	  return;
      } else {
         do_get(mob, OBJ_NAME(best), 0);
      }      
  } else {
    if (mob->equipment[WEAR_ONHAND]) {
      do_remove(mob, OBJ_NAME(mob->equipment[WEAR_ONHAND]), 0);
    }
  }
}
      
int GetDamage(struct obj_data *w, struct char_data *ch) 
{
    int ave;
    struct char_data*	victim = FindChar(ch->fighting);
    
    /*
       return the average damage of the weapon, with plusses.
       */

    ave = (int) (((double) w->value[2]/2.0 + 0.5) *
		 (double) w->value[1]);
  
    ave += GetDamBonus(w);

    /*
       check for immunity:
       */
    if (victim)
    {
	ave = PreProcDam(victim, ITEM_TYPE(w), ave);
	ave = WeaponCheck(ch, victim, ITEM_TYPE(w), ave, w);
    }
    return(ave);
}
      
int GetDamBonus(struct obj_data *w)
{
   int j, tot=0;

    /* return the damage bonus from a weapon */
   for(j=0; j<MAX_OBJ_AFFECT; j++) {
      if (w->affected[j].location == APPLY_DAMROLL || 
	  w->affected[j].location == APPLY_HITNDAM) {
	  tot += w->affected[j].modifier;	
	}
    }
    return(tot);
}
	      
int GetHandDamage(struct char_data *ch) 
{
    int num, size, ave;
    struct char_data*	victim = FindChar(ch->fighting);

    /*
       return the hand damage of the weapon, with plusses.
       dam += dice(ch->damnodice, ch->damsizedice);
       
       */

    num  = ch->damnodice;
    size = ch->damsizedice;
  
    ave = (int) (((double) size/2.0 + 0.5) * (double) num);

    /*
       check for immunity:
       */
    if (victim) {
	ave = PreProcDam(victim, TYPE_HIT, ave);
	ave = WeaponCheck(ch, victim, TYPE_HIT, ave, NULL);
    }
    return(ave);
}

/*
  check to see if a mob is a friend

*/


int MobFriend( struct char_data *ch, struct char_data *f)
{
    if(ch->master == f)	
	return TRUE;
    
    if (SameRace(ch, f)) {
	if (IS_GOOD(ch)) {
	    return IS_GOOD(f);
	} else if (IS_NPC(f))
	    return(TRUE);
    }
    return(FALSE);
}

int mobile_sounds(struct char_data* ch)
{
    char buf[256];
    
    if(ch->sounds && !IS_PC(ch) && (number(0, 5) == 0))
    {
	if (ch->default_pos > POSITION_SLEEPING)
	{
	    if (GET_POS(ch) > POSITION_SLEEPING)
		MakeNoise(ch->in_room, ss_data(ch->sounds),
			  ss_data(ch->distant_snds));
	    else if (GET_POS(ch) == POSITION_SLEEPING)
	    {
		/*
		 * snore 
		 */	 
		sprintf(buf, "%s snores loudly.\n\r", GET_NAME(ch));
		MakeNoise(ch->in_room, buf, 
			  "You hear a loud snore nearby.\n\r");
	    }
	}
	else if (GET_POS(ch) == ch->default_pos)
	{
	    /*
	     * Make the sound
	     */       
	    MakeNoise(ch->in_room,
		      ss_data(ch->sounds),
		      ss_data(ch->distant_snds));
	}

	return 1;
    }

    return 0;
}

int go_direction(struct char_data *ch, int dir, int tracking)
{
    struct room_data *rp = real_roomp(ch->in_room);
    struct room_data *new_room;
    
    if (ch->fighting)
	return 0;
    if (!IS_PC(ch))
    {
	new_room=real_roomp(rp->dir_option[dir]->to_room);
	if(!tracking)
	{
	    if(IS_SET(new_room->room_flags, NO_MOB))
		return 0;
	}
	if(IS_SET(ch->mob_act, ACT_STAY_ZONE) &&
	   new_room->zone != rp->zone)
	    return 0;
    }
    if (!IS_SET(EXIT(rp,dir)->exit_info, EX_CLOSED))
    {
	do_move(ch, "", dir+1);
	return 1;
    }
    else if ( IsHumanoid(ch) && !IS_SET(EXIT(rp,dir)->exit_info, EX_LOCKED) )
    {
	open_door(ch, dir);
	return 1;
    }
    return 0;
}
