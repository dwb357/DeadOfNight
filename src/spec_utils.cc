/*
*
*  $Author: dwb $
*  $Date: 1998/11/05 01:33:44 $
*  $Revision: 1.11 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "constants.h"
#include "db.h"
#include "comm.h"
#include "find.h"
#include "multiclass.h"
#include "act.h"
#include "util_num.h"
#include "utils.h"
#include "utility.h"
#include "spelltab.h"
#include "fight.h"
#include "spells.h"

char *how_good(int percent)
{
    if (percent == 0)
	return "not learned";
    else if (percent <= 10)
	return "awful";
    else if (percent <= 20)
	return "bad";
    else if (percent <= 40)
	return "poor";
    else if (percent <= 55)
	return "average";
    else if (percent <= 70)
	return "fair";
    else if (percent <= 80)
	return "good";
    else if (percent <= 85)
	return "very good";
    else
	return "Superb";
}

/* ********************************************************************
*  General special procedures for mobiles                             *
***********************************************************************/

/* SOCIAL GENERAL PROCEDURES

If first letter of the command is '!' this will mean that the following
command will be executed immediately.

"G",n      : Sets next line to n
"g",n      : Sets next line relative to n, fx. line+=n
"m<dir>",n : move to <dir>, <dir> is 0,1,2,3,4 or 5
"w",n      : Wake up and set standing (if possible)
"c<txt>",n : Look for a person named <txt> in the room
"o<txt>",n : Look for an object named <txt> in the room
"r<int>",n : Test if the npc in room number <int>?
"s",n      : Go to sleep, return false if can't go sleep
"e<txt>",n : echo <txt> to the room, can use $o/$p/$N depending on
             contents of the **thing
"E<txt>",n : Send <txt> to person pointed to by thing
"B<txt>",n : Send <txt> to room, except to thing
"?<num>",n : <num> in [1..99]. A random chance of <num>% success rate.
             Will as usual advance one line upon sucess, and change
             relative n lines upon failure.
"O<txt>",n : Open <txt> if in sight.
"C<txt>",n : Close <txt> if in sight.
"L<txt>",n : Lock <txt> if in sight.
"U<txt>",n : Unlock <txt> if in sight.    */

/* Execute a social command.                                        */
void exec_social(struct char_data *npc, char *cmd, int next_line,
                 int *cur_line, void **thing)
{
    bool ok;

    if(FIGHTING(npc))
	return;

    ok = TRUE;

    switch (*cmd) {

    case 'G' :
	*cur_line = next_line;
	return;

    case 'g' :
	*cur_line += next_line;
	return;

    case 'e' :
	act(cmd+1, FALSE, npc, (struct obj_data*) *thing, *thing, TO_ROOM);
	break;

    case 'E' :
	act(cmd+1, FALSE, npc, 0, *thing, TO_VICT);
	break;

    case 'B' :
	act(cmd+1, FALSE, npc, 0, *thing, TO_NOTVICT);
	break;

    case 'm' :
	do_move(npc, "", *(cmd+1)-'0'+1);
	break;

    case 'w' :
	if (GET_POS(npc) != POSITION_SLEEPING)
	    ok = FALSE;
	else
	    GET_POS(npc) = POSITION_STANDING;
	break;

    case 's' :
	if (GET_POS(npc) <= POSITION_SLEEPING)
	    ok = FALSE;
	else
	    GET_POS(npc) = POSITION_SLEEPING;
	break;

    case 'c' :			/* Find char in room */
	*thing = get_char_room_vis(npc, cmd+1);
	ok = (*thing != 0);
	break;

    case 'o' :			/* Find object in room */
	*thing = get_obj_in_list_vis(npc, cmd+1, real_roomp(npc->in_room)->contents);
	ok = (*thing != 0);
	break;

    case 'r' :			/* Test if in a certain room */
	ok = (npc->in_room == atoi(cmd+1));
	break;

    case 'O' :			/* Open something */
	do_open(npc, cmd+1, 0);
	break;

    case 'C' :			/* Close something */
	do_close(npc, cmd+1, 0);
	break;

    case 'L' :			/* Lock something  */
	do_lock(npc, cmd+1, 0);
	break;

    case 'U' :			/* UnLock something  */
	do_unlock(npc, cmd+1, 0);
	break;

    case '?' :			/* Test a random number */
	if (atoi(cmd+1) <= number(1,100))
	    ok = FALSE;
	break;

    default:
	break;
    }				/* End Switch */

    if (ok)
	(*cur_line)++;
    else
	(*cur_line) += next_line;
}

void npc_steal(struct char_data *ch,struct char_data *victim)
{
  int gold;
  
  if(IS_NPC(victim)) return;
  if(!IS_IMMORTAL(victim)) return;

  if (AWAKE(victim) && (number(0,GET_MAX_LEVEL(ch)) == 0)) {
    act("You discover that $n has $s hands in your wallet.",FALSE,ch,0,victim,TO_VICT);
    act("$n tries to steal gold from $N.",TRUE, ch, 0, victim, TO_NOTVICT);
  } else {
    /* Steal some gold coins */
    gold = (int) ((GET_GOLD(victim)*number(1,10))/100);
    if (gold > 0) {
      GET_GOLD(ch) += gold;
      GET_GOLD(victim) -= gold;
    }
  }
}


/*************************************************************************/
/*** the following are semi-smart procs for various "type" casters     ***/
/*** the best spell is choosen from those available, instead of random ***/
/*************************************************************************/

int bestlevel(int spellno);
int choose_best(struct char_data *ch, int spell_list[])
{
    int best_spell = -1, best_rate = 0;
    spell_info* info = 0;
    char_data* victim = FindChar(ch->fighting);
 
    for(int i = 0 ; spell_list[i] ; ++i)
	if((GET_MAX_LEVEL(ch) >= bestlevel(spell_list[i])) &&
	   (info = spell_by_number(spell_list[i])) != 0 &&
	   (info->logic(ch, victim) > best_rate))
	{
	    best_rate = info->logic(ch, victim);
	    best_spell = i;
	}

    return best_spell;
}

int typecaster(struct char_data *ch, int area_affect, int spell_list[],
               char *buf, int cmd)
{
    struct char_data *vict;
    struct spell_info *ability;
    int choice;

    if (cmd || !AWAKE(ch))
	return(FALSE);

    if (!(vict = FindChar(ch->fighting)))
	return (FALSE);

    if(GET_POS(ch)<POSITION_STANDING) {
	if (IS_PC(ch))
	    return (FALSE);
	if(GET_POS(ch) > POSITION_SITTING)
	    return FALSE;
	StandUp(ch);
	return (TRUE);
    }

    choice=0;
    if (area_affect > 0 &&
	ch->attackers > 1 &&
	GET_MAX_LEVEL(ch)>=bestlevel(area_affect) &&
	(ability = spell_by_number(area_affect)) != 0 &&
	ability->logic(ch, FindChar(ch->fighting)) > 0)
	choice = area_affect;
    else
	choice = choose_best(ch, spell_list);

    if((ability = spell_by_number(choice)) != 0)
    {
	act(buf, TRUE, ch, 0, 0, TO_ROOM);
	ability->cast(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
	return TRUE;
    }

    return FALSE;
}



int attack_convict(struct char_data* ch)
{
    struct char_data* targ;
    struct room_data* rp;
    struct char_data* nch;

    if((rp = real_roomp(ch->in_room)) == NULL)
	return 0;

    CHAR_IN_LIST(targ, rp->people)
	char*	why = 0;

        if(IS_SET(targ->flags, PLR_LOSER))
	{
            why = "$n says 'You LOSER! You don't deserve to liiive!'";
	start_fighting:
	    if(!IS_SET(rp->room_flags, PEACEFUL)) {
		act(why, FALSE, ch, NULL, targ, TO_ROOM);
		hit(ch, targ, TYPE_UNDEFINED);
		return TRUE;
	    }
	    else
	    {
		act("$n spits on the floor and invites $N to step outside",
		    FALSE, ch, NULL, targ, TO_ROOM);
		act("$n spits on the floor and invites you to step outside",
		    FALSE, ch, NULL, targ, TO_VICT);
	    }
	}
	else if(IS_SET(targ->flags, PLR_PKILLER))
	{
	    why = "$n screams 'Murder! Scum of the earth!'";
	    goto start_fighting;
	}
        else if(IS_SET(targ->flags, PLR_THIEF))
	{
            why = "$n screams 'You pathetic thieving scumbag!'";
	    goto start_fighting;
	}
    END;

    return FALSE;
}

