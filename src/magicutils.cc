/*
**  magicutils -- stuff that makes the magic files easier to read.
*
*  $Author: dwbx $
*  $Date: 1998/07/16 22:56:39 $
*  $Revision: 1.19 $
*/

#include "config.h"

#include <stdio.h>
#include <assert.h>

#include "structs.h"
#include "comm.h"
#include "spells.h"
#include "handler.h"
#include "multiclass.h"
#include "utility.h"
#include "fight.h"
#include "db.h"
#include "act.h"
#include "utils.h"
#include "periodic.h"

void SwitchStuff( struct char_data *giver, struct char_data *taker)
{
    struct obj_data *obj, *next;
    int j;
  
    /*
     *  take all the stuff from the giver, put in on the
     *  taker
     */
  
    for (j = 0; j< MAX_WEAR; j++) {
	if (giver->equipment[j]) {
	    obj = unequip_char(giver, j);
	    obj_to_char(obj, taker);
	}
    }
  
    for (obj = giver->carrying; obj; obj = next) {
	next = obj->next_content;
	obj_from_char(obj);
	obj_to_char(obj, taker);
    }
  
    /*
     *    gold...
     */

    GET_GOLD(taker) = GET_GOLD(giver);
  
    /*
     *   hit point, mana, movement, experience, align
     */

    GET_MANA(taker)=GET_MANA(giver);
    GET_MOVE(taker)=GET_MOVE(giver);
    GET_HIT(taker)=GET_HIT(giver);

    update_regens(taker, updateAll);
  
    GET_EXP(taker) = GET_EXP(giver);
    GET_ALIGNMENT(taker) = GET_ALIGNMENT(giver);

    /*
     *  set savings throws, etc, if going into a mob
     */

    /*
     *  transfer class, level, spells/skills
     */
    taker->trust = giver->trust;
    taker->god_cmds = giver->god_cmds;
    
#if 0
    /* transfer skills backwards so they learn as well */
    if (IS_NPC(taker)) 
#endif
    {
	taker->clss = giver->clss;
	if (!taker->skills)
	    SpaceForSkills(taker);
	for (j = 0; j< MAX_SKILLS; j++) {
	    taker->skills[j].learned = giver->skills[j].learned;
	    taker->skills[j].recognize = giver->skills[j].recognize;
	}
	for (j = 0;j<=MAX_LEVEL_IND;j++) {
	    taker->level[j] = giver->level[j];
	    taker->high_level[j] = giver->high_level[j];
	}
    }

    SET_MAX_LEVEL(taker);
    
    /*
     *  aliases
     */
    taker->aliases = giver->aliases;
    giver->aliases = 0;

    /*
     *  transfer hunger/thirst conditions
     */
    taker->conditions[FULL] = max(giver->conditions[FULL], (byte) 1);
    taker->conditions[THIRST] = max(giver->conditions[THIRST], (byte) 1);
    taker->conditions[DRUNK] = max(giver->conditions[DRUNK], (byte) 0);

    /*
     *  set the timer to 0 to avoid any autorent timer conflictions...
     */
    if (!IS_NPC(taker))
	taker->timer=0;

    taker->birth=giver->birth;

    /*
     *  transfer special flags and all affects
     */
    taker->flags = giver->flags;
    taker->guild = giver->guild;
    taker->guild_level = giver->guild_level;

    trans_affects(giver, taker);

    /*
     * transfer some ACT_* flags
     */
#define PORT_FLAGS	ACT_IT
    taker->mob_act = ((taker->mob_act & ~PORT_FLAGS) |
		      (giver->mob_act & PORT_FLAGS));
}


void FailCharm(struct char_data *victim, struct char_data *ch)
{
  if (IS_NPC(victim)) {
      StartFight(ch, victim, 0, true);
  } else {
    send_to_char("You feel charmed, but the feeling fades.\n\r",victim);
  }
}

void FailSleep(struct char_data *victim, struct char_data *ch)
{
  
  send_to_char("You feel sleepy for a moment,but then you recover\n\r",victim);
  if (IS_NPC(victim))
    if ((!victim->fighting) && (GET_POS(victim) > POSITION_SLEEPING))
	StartFight(ch, victim, 0, true);
}


void FailPara(struct char_data *victim, struct char_data *ch)
{
  send_to_char("You feel frozen for a moment,but then you recover\n\r",victim);
  if (IS_NPC(victim))
    if ((!victim->fighting) && (GET_POS(victim) > POSITION_SLEEPING))
	StartFight(ch, victim, 0, true);
}

void FailCalm(struct char_data *victim, struct char_data *ch)
{
    send_to_char("You feel happy and easygoing, but the effect soon fades.\n\r",victim);
    if (IS_NPC(victim))
	StartFight(ch, victim, 0, true);
}

int summon_check(struct char_data* ch)
{
    room_data* rp = real_roomp(ch->in_room);

    if(IS_SET(rp->room_flags, NO_SUMMON))
    {
	send_to_char("A mysterious force prevents your summoning\n\r", ch);
	return 1;
    }

    return 0;
}

