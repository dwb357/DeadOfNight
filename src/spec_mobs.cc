/*
*  $Author: dwb $
*  $Date: 1998/10/16 04:55:07 $
*  $Revision: 1.91 $
*/

#include "config.h"
#include <stdio.h>
#include <ctype.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "db.h"
#include "find.h"
#include "spells.h"
#include "constants.h"
#include "spec.h"
#include "interp.h"
#include "area.h"
#include "opinion.h"
#include "fight.h"
#include "race.h"
#include "spelltab.h"
#include "utility.h"
#include "act.h"
#include "spell_proc.h"
#include "multiclass.h"
#include "util_str.h"
#include "handler.h"
#include "spell_util.h"
#include "skills.h"
#include "recept.h"
#include "trap.h"
#include "hero.h"
#include "track.h"
#include "vnum.h"
#include "periodic.h"
#include "utility.h"
#include "utils.h"
#include "util_mem.h"
#include "smart_mobs.h"

/* Data declarations */
struct social_type {
  char *cmd;
  int next_line;
};

/* forward declarations */
int attack_convict(struct char_data* ch);

/* special procs for mobs */

int mayor(struct char_data* targ, struct char_data *ch,
	  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    static char open_path[] =
	"W3a3003b33000c111d0d111Oe333333Oe22c222112212111a1S.";
  
    static char close_path[] =
	"W3a3003b33000c111d0d111CE333333CE22c222112212111a1S.";
  
    static char *path;
    static int index;
    static bool move = FALSE;
  
    if(type != occurIdle)
	return FALSE;
	
    if (!move) 
    {
	if (time_info.hours == 6) 
	{
	    move = TRUE;
	    path = open_path;
	    index = 0;
	}
	else if (time_info.hours == 20) 
	{
	    move = TRUE;
	    path = close_path;
	    index = 0;
	}
	else
	    return FALSE;
    }
  
    if(GET_POS(targ) < POSITION_SLEEPING || FIGHTING(targ))
	return FALSE;
  
    switch (path[index]) 
    {
    case '0' :
    case '1' :
    case '2' :
    case '3' :
	do_move(targ,"",path[index]-'0'+1);
	break;
    
    case 'W' :
	GET_POS(targ) = POSITION_STANDING;
	act("$n awakens and groans loudly.",FALSE,targ,0,0,TO_ROOM);
	break;
    
    case 'S' :
	GET_POS(targ) = POSITION_SLEEPING;
	act("$n lies down and instantly falls asleep.",
	    FALSE,targ,0,0,TO_ROOM);
	break;
    
    case 'a' :
	do_say(targ, "Hello Honey!", 0);
	do_action(targ, "", 131);
	break;
    
    case 'b' :
	do_say(targ,
	       "What a view! I must get something done about that dump!",
	       0);
	break;
    
    case 'c' :
	do_say(targ,
	       "Vandals! Youngsters nowadays have no respect for anything!",
	       0);
	break;
    
    case 'd' :
	do_say(targ, "Good day, citizens!", 0);
	break;
    
    case 'e' :
	do_say(targ, "I hereby declare the bazaar open!", 0);
	break;
    
    case 'E' :
	do_say(targ, "I hereby declare Midgaard closed!", 0);
	break;
    
    case 'O' :
	do_unlock(targ, "gate", 0);
	do_open(targ, "gate", 0);
	break;
    
    case 'C' :
	do_close(targ, "gate", 0);
	do_lock(targ, "gate", 0);
	break;
    
    case '.' :
	move = FALSE;
	break;
    
    }

    index++;

    return TRUE;
}

int RepairGuy(struct char_data* targ,  struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int cost, ave;
    struct obj_data *obj;
    bool super;
    char buf[256];
    
    if(type != occurReceive)
	return FALSE;
	
    if (!AWAKE(targ))
	return(FALSE);

    obj = (struct obj_data*) cmd;
    
    if(ITEM_TYPE(obj) != ITEM_ARMOR ||
       obj->value[1] <= 0 ||
       obj->level > GET_MAX_LEVEL(ch) ||
       IS_SET(obj->extra_flags, ITEM_PLAYER_MADE))
    {
	if (check_soundproof(targ))
	    act("$N shakes $S head.\n\r", 
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	else
	    act("$N says 'I can't fix that...'", 
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	goto return_it;
    }
    
    if(obj->value[1] <= obj->value[0])
    {
	if(check_soundproof(targ))
	    act("$N shakes $S head.\n\r",
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	else
	    act("$N says 'I can't fix that...'", 
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	goto return_it;
    }
    
    /* get the value of the object */
    cost = obj->cost;

    cost *= (obj->value[1] -
	     obj->value[0]); 

    cost /= obj->value[1];  

    if((super = (GET_MAX_LEVEL(targ) > 25))) /* super repair guy */
	cost *= 2;

    /* racial adjustments, really should be based on full racial
       reactions table, but... */
    if (GET_RACE(ch) == RACE_HALFORC && GET_RACE(targ) == RACE_DWARF)
	cost = cost * 12 / 10;

    if (GET_RACE(targ) == GET_RACE(ch)) {
	cost /= 2;
	if (!check_soundproof(targ)) {
	  act("$N says 'Hello friend! Any news of our homeland?'",
	      TRUE,ch,0,targ,ACT_TO_CHAR|ACT_TO_ROOM);
	}
    }

    if (cost > GET_GOLD(ch)) {
	if (check_soundproof(targ)) {
	    act("$N shakes $S head.\n\r", 
		TRUE, ch, 0, targ, ACT_TO_ROOM|ACT_TO_CHAR);
	} else {
	    act("$N says 'I'm sorry, you don't have enough money.'", 
		TRUE, ch, 0, targ, ACT_TO_ROOM|ACT_TO_CHAR);
	}
	goto return_it;
    }

    GET_GOLD(ch) -= cost;

    sprintf(buf, "You give $N %d coins.",cost);
    act(buf,TRUE,ch,0,targ,TO_CHAR);
    act("$n gives some money to $N.",TRUE,ch,0,targ,TO_ROOM);

	/* fix the armor */
    act("$N fiddles with $p.",TRUE,ch,obj,targ,ACT_TO_CHAR|ACT_TO_ROOM);
    if(super)
	obj->value[0] = obj->value[1];
    else
    {
	ave = max(obj->value[0], 
		  (obj->value[0] + 
		   obj->value[1] ) /2);
	obj->value[0] = ave;
	obj->value[1] = ave;
    }

    if (check_soundproof(targ)) 
    {
	act("$N smiles broadly.",
	    TRUE, ch, 0, targ, ACT_TO_CHAR|ACT_TO_ROOM);
    }
    else if(GET_RACE(ch) == RACE_HALFORC && GET_RACE(targ) == RACE_DWARF)
    {
	act("$N says 'Here is your armor, PIG.'",
	    TRUE, ch, 0, targ, ACT_TO_CHAR|ACT_TO_ROOM);
    }
    else
    {
	  act("$N says 'All fixed.'",
	      TRUE, ch, 0, targ, ACT_TO_CHAR|ACT_TO_ROOM);
    }	    

return_it:
    obj_from_char(obj);
    obj_to_char(obj, ch);

    return TRUE;
}

int WeaponGuy(struct char_data* targ,  struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int cost, ave;
    struct obj_data *obj, *nw = 0;
    bool super;
    char buf[256];
    
    if(type != occurReceive)
	return FALSE;
	
    if (!AWAKE(targ))
	return(FALSE);

    obj = (struct obj_data*) cmd;
    
    if(ITEM_TYPE(obj) != ITEM_WEAPON ||
       obj->level > GET_MAX_LEVEL(ch) ||
       IS_SET(obj->extra_flags, ITEM_PLAYER_MADE))
    {
	if (check_soundproof(targ))
	    act("$N shakes $S head.\n\r", 
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	else
	    act("$N says 'I can't fix that...'", 
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	goto return_it;
    }
    
    nw = make_object(obj->item_number, REAL);
    if(!nw)
    {
	if(check_soundproof(targ))
	{
	    act("$N shakes $S head.\n\r",
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	}
	else
	    do_say(targ, "I don't know what that is.", 17);
	goto return_it;
    }

    if(obj->value[2] == nw->value[2])
    {
	if(check_soundproof(targ))
	    act("$N chuckles slightly.\n\r",
		TRUE, ch, 0, targ, ACT_TO_CHAR | ACT_TO_ROOM);
	else
	    do_say(targ, "That doesn't need repair.", 17);
	goto return_it;
    }
    
    /* get the value of the object */
    cost = SCALE_WEAPON_COST(obj->cost);

    cost *= nw->value[2] - obj->value[2];

    cost /= nw->value[2];

    if((super = (GET_MAX_LEVEL(targ) > 25))) /* super repair guy */
	cost *= 2;

    /* racial adjustments, really should be based on full racial
       reactions table, but... */
    if (GET_RACE(ch) == RACE_HALFORC && GET_RACE(targ) == RACE_DWARF)
	cost = cost * 12 / 10;

    if (GET_RACE(targ) == GET_RACE(ch)) {
	cost /= 2;
	if (!check_soundproof(targ)) {
	  act("$N says 'Hello friend! Any news of our homeland?'",
	      TRUE,ch,0,targ,ACT_TO_CHAR|ACT_TO_ROOM);
	}
    }

    if (cost > GET_GOLD(ch)) {
	if (check_soundproof(targ)) {
	    act("$N shakes $S head.\n\r", 
		TRUE, ch, 0, targ, ACT_TO_ROOM|ACT_TO_CHAR);
	} else {
	    act("$N says 'I'm sorry, you don't have enough money.'", 
		TRUE, ch, 0, targ, ACT_TO_ROOM|ACT_TO_CHAR);
	}
	goto return_it;
    }

    GET_GOLD(ch) -= cost;

    sprintf(buf, "You give $N %d coins.",cost);
    act(buf,TRUE,ch,0,targ,TO_CHAR);
    act("$n gives some money to $N.",TRUE,ch,0,targ,TO_ROOM);

	/* fix the weapon */
    act("$N fiddles with $p.",TRUE,ch,obj,targ,ACT_TO_CHAR|ACT_TO_ROOM);
    if(super)
	obj->value[2] = nw->value[2];
    else
    {
	ave = max(nw->value[2], 
		  (obj->value[2] +
		   nw->value[2]) / 2);
	obj->value[2] = ave;
    }

    if (check_soundproof(targ)) 
    {
	act("$N smiles broadly.",
	    TRUE, ch, 0, targ, ACT_TO_CHAR|ACT_TO_ROOM);
    }
    else if(GET_RACE(ch) == RACE_HALFORC && GET_RACE(targ) == RACE_DWARF)
    {
	act("$N says 'Here's your pigsticker.'",
	    TRUE, ch, 0, targ, ACT_TO_CHAR|ACT_TO_ROOM);
    }
    else
    {
	act("$N says 'All fixed.'",
	    TRUE, ch, 0, targ, ACT_TO_CHAR|ACT_TO_ROOM);
    }	    

return_it:
    if(nw)
	extract_obj(nw);
    
    obj_from_char(obj);
    obj_to_char(obj, ch);

    return TRUE;
}

int MidgaardCitizen(struct char_data* targ, struct char_data *ch,
		    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    switch(type)
    {
    case occurCombat:
	if(!AWAKE(targ) && check_soundproof(targ))
	{
	    if (number(0,18) == 0)
	    {
		act("$n shouts 'Guards! Help me! Please!'", 
		    TRUE, targ, 0, 0, ACT_TO_ZONE);
		CallForGuard(targ, ch, 3, MIDGAARD);
	    }
	    else
		act("$n shouts 'Guards!  Help me! Please!'",
		    TRUE, targ, 0, 0, TO_ROOM);
	}
	break;
    }

    return FALSE;
}

int geyser(struct char_data* targ, struct char_data *ch,
	   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if(type == occurIdle && AWAKE(targ) && number(0,3) == 0)
    {
	act("You erupt.", 1, targ, 0, 0, TO_CHAR);
	cast_spell(SPELL_GEYSER, GET_MAX_LEVEL(targ), targ,
		   "", SPELL_TYPE_SPELL, 0, 0);

	return(TRUE);
    }
    return FALSE;
}

int green_slime(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *cons;
    int found = FALSE;

    if(type == occurIdle && AWAKE(targ))
    {
	for (cons = real_roomp(targ->in_room)->people ;
	     cons ;
	     cons = cons->next_in_room)
	    if((!IS_NPC(cons)) && !IS_IMMORTAL(cons))
	    {
		send_to_char(
"A mass of slime erupts, covering your body!", cons);
		cast_spell(SPELL_ACID_BLAST, GET_MAX_LEVEL(targ), targ,
			   "", SPELL_TYPE_SPELL, cons, 0);
		found = TRUE;
	    }
    }
    
    return found;
}

int thief(struct char_data* targ, struct char_data *ch,
	  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *cons;

    if(type == occurIdle && AWAKE(targ) && GET_POS(targ) == POSITION_STANDING)
    {
	for(cons = real_roomp(targ->in_room)->people; cons;
	    cons = cons->next_in_room )
	    if(!IS_NPC(cons) &&
	       !IS_IMMORTAL(cons) &&
	       (number(1,5)<=2) && CAN_SEE(targ, cons))
	    {
		npc_steal(targ, cons);
		return TRUE;
	    }
    }
    
    return FALSE;
}

int Summoner(struct char_data* targ, struct char_data *ch,
	     OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_list *i;
    struct char_data* vict = 0;
    
    if(type != occurIdle ||
       !AWAKE(targ) ||
       check_soundproof(targ) ||
       targ->fighting ||
       !IS_SET(targ->hatefield, HATE_CHAR) || // hate anybody specific?
       GET_HIT(targ) < (GET_MAX_HIT(targ) * 3 / 4))	// 75% healed?
	return(FALSE);

    for (i = targ->hates.clist; i; i = i->next)
    {
	if ((vict = FindChar(i->who)))
	{
	    if (IS_PC(vict))
		break;
	    vict = NULL;
	}
    }

    if(!vict)
	return FALSE;
    
    act("$n utters the words 'Your ass is mine!'.", 
	1, targ, 0, 0, TO_ROOM);
    spell_summon(GET_MAX_LEVEL(targ), targ, SPELL_TYPE_SPELL, vict, 0);

    if (targ->in_room == vict->in_room) 
	hit(targ, ch, 0);

    return TRUE;
}

int replicant(struct char_data* targ,  struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *mob;

    if((type == occurIdle) &&
       (GET_HIT(targ) < GET_MAX_HIT(targ)) &&
       (mob_index[targ->nr].number < 25))
    {
	act("Drops of $n's blood hit the ground and another one springs up!",
	    TRUE, targ, 0, 0, TO_ROOM);
	mob = make_mobile(targ->nr, REAL);
	char_to_room(mob, targ->in_room);
	act("Two undamaged opponents face you now.", 
	    TRUE, targ, 0, 0, TO_ROOM);
	GET_HIT(targ) = GET_MAX_HIT(targ);
	update_regens(targ, updateHP);
	GET_POS(targ) = POSITION_STANDING;
	GET_POS(mob) = POSITION_STANDING;
	if((ch = FindChar(targ->fighting)) != NULL)
	{
	    AddHated(targ, ch);
	    AddHated(mob, ch);
	    StartFight(mob, ch, false, true);
	}
	return TRUE;
    }

    return FALSE;

}

int fido(struct char_data* targ, struct char_data *ch,
	 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    register struct obj_data *i;
    register struct room_data *rp = 0;
  
    if (type != occurIdle ||
	!AWAKE(targ) || 
	(rp = real_roomp(targ->in_room)) == 0)
	return(FALSE);
    
    for (i = rp->contents; i; i = i->next_content)
    {
	if (GET_ITEM_TYPE(i)==ITEM_CONTAINER && i->value[3]) 
	{
	    struct obj_data* temp;
	    
	    act("$n savagely devours a corpse.", FALSE, targ, 0, 0, TO_ROOM);

	    while((temp = i->contains) != NULL)
	    {
		obj_from_obj(temp);
		obj_to_room(temp, targ->in_room);
	    }

	    extract_obj(i);

	    return(TRUE);
	}
    }
    return(FALSE);
}

int janitor(struct char_data* targ, struct char_data *ch,
	    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *i;

    if(type != occurIdle || !AWAKE(targ))
        return(FALSE);
  
    for (i = real_roomp(targ->in_room)->contents; i; i = i->next_content) {
        if (IS_SET(i->wear_flags, ITEM_TAKE) && 
            ((i->type_flag == ITEM_DRINKCON) ||
             (i->cost <= 10))) {
            act("$n picks up some trash.", FALSE, targ, 0, 0, TO_ROOM);
      
            obj_from_room(i);
            obj_to_char(i, targ);
            if((!CAN_WEAR(i, ITEM_WEAR_ONHAND)) && (can_wear_test(targ,i))) 
		do_wear(targ,fname(OBJ_NAME(i)),0);
            return(TRUE);
        }
    }
    return(FALSE);
}

int tormentor(struct char_data* targ, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if(type == occurCommand && IS_PC(ch) && !IS_IMMORTAL(ch))
	return TRUE;

    return(FALSE);
}

int RustMonster(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *t_item;
    int t_pos;

    if((type != occurIdle && type != occurCombat && type != occurFume)
       || !AWAKE(targ))
	return FALSE;
  
    if(!ch && !(ch = FindVictim(targ)))
	return FALSE;
    
    /*
     **   choose an item of armor or a weapon that is metal
     **  since metal isn't defined, we'll just use armor and weapons   
     */

    /*
     **  choose a weapon first, then if no weapon, choose a shield,
     **  if no shield, choose breast plate, then leg plate, sleeves,
     **  helm
     */

    if (ch->equipment[WEAR_ONHAND]) 
    {
	t_item = ch->equipment[WEAR_ONHAND];
	t_pos = WEAR_ONHAND;
    }
    else if (ch->equipment[WEAR_OFFHAND]) 
    { 
	t_item = ch->equipment[WEAR_OFFHAND];
	t_pos = WEAR_OFFHAND;
    }
    else if (ch->equipment[WEAR_BODY]) 
    {
	t_item = ch->equipment[WEAR_BODY];
	t_pos = WEAR_BODY;
    }
    else if (ch->equipment[WEAR_LEGS]) 
    {
	t_item = ch->equipment[WEAR_LEGS];
	t_pos = WEAR_LEGS;
    }
    else if (ch->equipment[WEAR_ARMS]) 
    {
	t_item = ch->equipment[WEAR_ARMS];
	t_pos = WEAR_ARMS;
    }
    else if (ch->equipment[WEAR_HEAD]) 
    {
	t_item = ch->equipment[WEAR_HEAD];
	t_pos = WEAR_HEAD;
    }
    else 
    {
	return(FALSE);
    }

    /*
     **  item makes save (or not)
     */
    if (DamageOneItem(ch, ACID_DAMAGE, t_item)) 
    {
	t_item = unequip_char(ch, t_pos);
	if (t_item) 
	    /*
	     **  if it doesn't make save, falls into a pile of scraps
	     */
	    MakeScrap(ch, t_item, ACID_DAMAGE);
    }

    return TRUE;
}

int temple_labrynth_liar(struct char_data* targ, struct char_data *ch,
			 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if(type != occurIdle || !AWAKE(targ) || check_soundproof(targ))
	return FALSE;
    
    switch (number(0, 15)) 
    {
    case 0:	do_say(targ, "I'd go west if I were you.", 0);		break;
    case 1:	do_say(targ, "I heard that Vile is a cute babe.", 0);	break;
    case 2:	do_say(targ, "Going east will avoid the beast!", 0);	break;
    case 4:	do_say(targ, "North is the way to go.", 0);		break;
    case 6:	do_say(targ, "Dont dilly dally go south.", 0);		break;
    case 8:	do_say(targ, "Great treasure lies ahead", 0);		break;
    case 10:	
	do_say(targ,
"I wouldn't kill the sentry if I were more than level 9. No way!", 0);
	break;
    case 12:	do_say(targ, "I am a very clever liar.", 0);		break;
    case 14:	do_say(targ, "Loki is a really great guy!", 0);		break;
    default:	do_say(targ, "Then again I could be wrong!", 0);		break;
    }

    return TRUE;
}

int temple_labrynth_sentry(struct char_data* targ, struct char_data *ch,
			   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch;
  
    if(type != occurCombat || !AWAKE(targ) || check_soundproof(targ))
	return FALSE;
    
    /* Find a dude to do very evil things upon ! */
  
    for (tch=real_roomp(targ->in_room)->people; tch; tch = tch->next_in_room) 
    {
	if( GET_MAX_LEVEL(tch)>10 && CAN_SEE(targ, tch)) 
	{
	    act("The sentry snaps out of his trance and ...", 
		1, targ, 0, 0, TO_ROOM);
	    do_say(targ, "You will die for your insolence, pig-dog!", 0);
	    if ( GET_POS(tch) > POSITION_SITTING)
		cast_spell(SPELL_FIREBALL, 15, targ, "", SPELL_TYPE_SPELL,
			   tch, 0);
	    return TRUE;
	}
	else
	{
	    act("The sentry looks concerned and continues to push you away",
		1, targ, 0, 0, TO_ROOM);
	    do_say(targ,
"Leave me alone. My vows do not permit me to kill you!", 0);
	}
    }
    return FALSE;
}


#define NN_LOOSE  0
#define NN_FOLLOW 1
#define NN_STOP   2

int NudgeNudge(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *vict;
    
    if(type != occurIdle || !AWAKE(targ) || targ->fighting)
	return(FALSE);
  
    switch(sp->extra) {
    case NN_LOOSE:
	/*
	 ** find a victim
	 */
	vict = FindAnnoy(targ);
	if (!vict)
	    return(FALSE);
	/* start following */
	if (circle_follow(targ, vict)) {
	    return(FALSE);
	}
	if (targ->master)
	    stop_follower(targ, false);
	add_follower(targ, vict, false);
	sp->extra = NN_FOLLOW;
	if (!check_soundproof(targ))
	    do_say (targ, "Good Evenin' Squire!" , 0 );
	act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	break;
    case NN_FOLLOW:
	switch(number(0,20)) {
	case 0:
	    if (!check_soundproof(targ))
		do_say  (targ, "Is your wife a goer?  Know what I mean, eh?", 0 );
	    act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    break;
	case 1:
	    act ("$n winks at you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n winks at you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n winks at $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    act ("$n winks at $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    if (!check_soundproof(targ))
		do_say  (targ, "Say no more!  Say no MORE!", 0);   
	    break;
	case 2:
	    if (!check_soundproof(targ)) {
		do_say  (targ, "You been around, eh?", 0);
		do_say  (targ, "...I mean you've ..... done it, eh?", 0);
	    }
	    act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    break;
	case 3:
	    if (!check_soundproof(targ))
		do_say  (targ, "A nod's as good as a wink to a blind bat, eh?", 0);  
	    act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    act ("$n nudges you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n nudges $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    break;
	case 4:
	    if (!check_soundproof(targ))
		do_say  (targ, "You're WICKED, eh!  WICKED!", 0);
	    act ("$n winks at you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n winks at you.", FALSE, targ, 0, 0, TO_CHAR);
	    act ("$n winks at $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    act ("$n winks at $N.", FALSE, targ, 0, targ->master, TO_ROOM);
	    break;
	case 5:
	    if (!check_soundproof(targ))
		do_say  (targ, "Wink. Wink.", 0);
	    break;
	case 6:
	    if (!check_soundproof(targ))
		do_say  (targ, "Nudge. Nudge.", 0);
	    break;
	case 7:
	case 8:
	    sp->extra = NN_STOP;
	    break;
	default:
	    break;
	}
	break;
    case NN_STOP:
	/*
	 **  Stop following
	 */
	if (!check_soundproof(targ))
	    do_say(targ, "Evening, Squire", 0);
	stop_follower(targ, false);
	sp->extra = NN_LOOSE;
	break;
    default:
	sp->extra = NN_LOOSE;
	break;
    }  

    return TRUE;
}

int citizen(struct char_data* targ, struct char_data *ch,
	    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if(type == occurCombat && AWAKE(targ) && !check_soundproof(targ))
    {
	if (number(0,18) == 0)
	{
	    act("$n shouts 'Guards! Help me! Please!'", 
		TRUE, targ, 0, 0, ACT_TO_ZONE);
	}
	else
	    act("$n shouts 'Guards!  Help me! Please!'",
		TRUE, targ, 0, 0, TO_ROOM);
    }

    return FALSE;
}

int cityguard(struct char_data* targ, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch, *evil;
    struct char_data* vict;
    int max_evil;
  
    if(!AWAKE(targ))
	return FALSE;
    
    switch(type)
    {
    case occurIdle:
	if(attack_convict(targ))
	    return TRUE;
	
	max_evil = 1000;
	evil = 0;
  
	if (!check_peaceful(targ, ""))
	{
	    for (tch=real_roomp(targ->in_room)->people; tch;
		 tch = tch->next_in_room) 
	    {
		if (IS_NPC(tch) &&
		    IsUndead(tch) &&
		    CAN_SEE(targ, tch) &&
		    targ->master != tch) 
		{
		    if (!check_soundproof(targ))
			act("$n screams 'EVIL!!!  BANZAI!  SPOOON!'", 
			    FALSE, targ, 0, 0, TO_ROOM);
			hit(targ, tch, TYPE_UNDEFINED);
		    return TRUE;
		}
		if((vict = FindChar(tch->fighting)))
		{
		    if ((GET_ALIGNMENT(tch) < max_evil) &&
			(IS_NPC(tch) || IS_NPC(vict)))
		    {
			max_evil = GET_ALIGNMENT(tch);
			evil = tch;
		    }
		}
	    }
  
	    if(evil)
	    {
		vict = FindChar(evil->fighting);
    
		if (GET_ALIGNMENT(vict) >= 0)
		{
		    if (GET_HIT(vict) > GET_HIT(targ) ||
			(vict->attackers > 3)) 
		    {
			if (!check_soundproof(targ))
			    act("$n screams 'PROTECT THE INNOCENT! BANZAI!!! CHARGE!!! SPOON!'", 
				FALSE, targ, 0, 0, TO_ROOM);
			if(targ->master == evil)
			    do_action(targ, fname(GET_NAME(evil)), 130);
			else
			    hit(targ, evil, TYPE_UNDEFINED);
			return TRUE;
		    }
		    else
		    {
			if (!check_soundproof(targ))
			    act("$n yells 'There's no need to fear!  A Cityguard is here!'", 
				FALSE, targ, 0, 0, TO_ROOM);

			if (!targ->skills)
			    SpaceForSkills(targ);

			if (!targ->skills[SKILL_RESCUE].learned)
			    targ->skills[SKILL_RESCUE].learned = GET_MAX_LEVEL(targ)*3+30;
			if(targ->master == evil)
			    do_action(targ, fname(GET_NAME(evil)), 130);
			else
			    do_rescue(targ, GET_NAME(vict), 0);
			return TRUE;
		    }
		}
	    }
	}
	break;
	
    case occurCombat:
	if (!check_soundproof(targ)) 
	{
	    if (number(0,20) == 0)
	    {
		act("$n shouts 'To me, my fellows! I am in need of thy aid!'",
		    TRUE, targ, 0, 0, ACT_TO_ZONE);
		CallForGuard(targ, FindChar(targ->fighting), 3, MIDGAARD);
	    }
	    else
		act("$n shouts 'To me, my fellows! I need thy aid!'", 
		    TRUE, targ, 0, 0, TO_ROOM);
	}
    }
    
    return FALSE;
}

int banana(struct char_data* targ, struct char_data *ch,
	    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if ((cmd >= 1) && (cmd <= 6) &&
	(GET_POS(ch) == POSITION_STANDING) &&
	(IS_PC(ch))) {
	if (!saves_spell(ch, SAVING_PARA, IMM_HOLD)) {
	    act("$N tries to leave, but slips on a banana and falls.",
		TRUE, ch, 0, ch, TO_NOTVICT);
	    act("As you try to leave, you slip on a banana.",
		TRUE, ch, 0, ch, TO_VICT);
	    GET_POS(ch) = POSITION_SITTING;
	    return(TRUE); /* stuck */
	}
	return(FALSE);	/* he got away */
    }
    return(FALSE);
}

int Ringwraith(struct char_data* targ,  struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    char buf[256];
    struct char_data *victim;
    static int	howmanyrings=-1;
    struct obj_data	*ring;
    struct wraith_hunt {
	int	ringnumber;
	int	chances;
    } *wh;
    int	rnum;
    
    if(type == occurDelete)
    {
	if(sp->extra)
	{
	    void* ptr = (void*) sp->extra;
	    FREE(ptr);
	    sp->extra = 0;
	}
	return FALSE;
    }
    
    if(type != occurIdle || !AWAKE(targ) || !IS_NPC(targ))
	return FALSE;

    if (howmanyrings==-1) {	/* how many one rings are in the game? */
	howmanyrings = 1;
	get_obj_vis_world(targ, "999.one ring.", &howmanyrings);
    }
  
    if (sp->extra==0) {	/* does our ringwraith have his state info? */
	CREATE(wh, struct wraith_hunt, 1);
	sp->extra = (int) wh;
	wh->ringnumber=0;
    } else
	wh = (struct wraith_hunt*)sp->extra; /* yuck, talk to loki about the act_ptr */
  
    if (!wh->ringnumber) {	/* is he currently tracking a ring */
	wh->chances=0;
	wh->ringnumber = number(1,howmanyrings++);
    }
  
    sprintf(buf, "%d.one ring.", (int)wh->ringnumber); /* where is this ring? */
    if (NULL== (ring=get_obj_vis_world(targ, buf, NULL))) {
	/* there aren't as many one rings in the game as we thought */
	howmanyrings = 1;
	get_obj_vis_world(targ, "999.one ring.", &howmanyrings);
	wh->ringnumber = 0;
	return FALSE;
    }
  
    rnum = room_of_object(ring);
  
    if (rnum != targ->in_room) {
	path_kill(targ->hunt_info);
	targ->hunt_info = path_to_room(targ->in_room, rnum, 5000, HUNT_GLOBAL);
	if(!targ->hunt_info)
	{
	    wh->ringnumber = 0;
	    return FALSE;
	}
	go_direction(targ, path_dir(targ->in_room, targ->hunt_info), 0);
	return TRUE;
    }
  
    /* the ring is in the same room! */
  
    if ((victim = char_holding(ring)) != 0) {
	if (victim==targ) {
	    obj_from_char(ring);
	    extract_obj(ring);
	    wh->ringnumber=0;
	    act("$n grimaces happily.", FALSE, targ, NULL, victim, TO_ROOM);
	} else {
	    switch (wh->chances) {
	    case 0:
		do_wake(targ, GET_NAME(victim), 0);
		if (!check_soundproof(targ))
		    act("$n says '$N, give me The Ring'.", FALSE, targ, NULL, victim,
			TO_ROOM);
		else 
		    act("$n pokes you in the ribs.", FALSE, targ, NULL, victim, TO_ROOM);
		wh->chances++;
		return(TRUE);
		break;
	    case 1:
		if (IS_NPC(victim)) {
		    act("$N quickly surrenders The Ring to $n.", FALSE, targ, NULL, victim,
			TO_ROOM);
		    if (ring->carried_by)
			obj_from_char(ring);
		    else if (ring->equipped_by)
			unequip_char(victim, ring->eq_pos);
		    obj_to_char(ring, targ);
		} else {
		    if (!check_soundproof(targ))
			act("$n says '$N, give me The Ring *NOW*'.", 
			    FALSE, targ, NULL, victim,
			    TO_ROOM);
		    else {
			act("$n pokes you in the ribs very painfully.", 
			    FALSE, targ, NULL, victim, TO_ROOM);
		    }

		    wh->chances++;
		}
		return(TRUE);
		break;
	    default:
		if (check_peaceful(targ, "Damn, he's in a safe spot.\n\r")) {
		    if (!check_soundproof(targ))
			act("$n says 'You can't stay here forever, $N'.", FALSE, targ,
			    NULL, victim, TO_ROOM);
		} else {
		    if (!check_soundproof(targ))
			act("$n says 'I guess I'll just have to get it myself'.", FALSE, targ,
			    NULL, victim, TO_ROOM);
		    hit(targ, victim, TYPE_UNDEFINED);
		}
		break;
	    }
	}
    } else if (ring->in_obj) {
	/* the ring is in an object */
	obj_from_obj(ring);
	obj_to_char(ring, targ);
	act("$n gets the One Ring.", FALSE, targ, NULL, victim, TO_ROOM);
	return TRUE;
    } else if (ring->in_room != NOWHERE) {
	obj_from_room(ring);
	obj_to_char(ring, targ);
	act("$n gets the Ring.", FALSE, targ, NULL, 0, TO_ROOM);
	return TRUE;
    } else {
	log("a One Ring was completely disconnected!?");
	wh->ringnumber = 0;
    }

    return FALSE;
}

/***********************************************************************

			   CHESSBOARD PROCS

 ***********************************************************************/

/*
 *  list of room #s
 */

int jugglernaut(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *tmp_obj;
    int i;
  
    if(type != occurIdle)
	return(FALSE);
  
    if (GET_POS(targ) == POSITION_STANDING) {
    
	if (number(0,3)) return FALSE;
    
	/* juggle something */
    
	if (IS_CARRYING_N(targ) < 1) return FALSE;
    
	i = number(0,IS_CARRYING_N(targ));
	for (tmp_obj = targ->carrying; tmp_obj && i > 0 ; i--) {
	    tmp_obj = tmp_obj->next_content;
	}
    
	if(!tmp_obj)
	    return FALSE;
	
	if (number(0,6)) {
	    if (number(0,2)) {
		act("$n tosses $p high into the air and catches it.", TRUE, targ, tmp_obj, NULL, TO_ROOM);
	    }  else {
		act("$n sends $p whirling.", TRUE, targ, tmp_obj, NULL, TO_ROOM);
	    }
	} else {
	    act("$n tosses $p but fumbles it!", TRUE, targ, tmp_obj, NULL, TO_ROOM);
	    obj_from_char(tmp_obj);
	    obj_to_room(tmp_obj, targ->in_room);
	}
	return(TRUE);		/* don't move, I dropped something */
    }

    return(FALSE);
}

int delivery_elf(struct char_data* targ, struct char_data *ch,
		 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
#define ELF_INIT     0
#define ELF_RESTING  1
#define ELF_GETTING  2
#define ELF_DELIVERY 3
#define ELF_DUMP 4
#define ELF_RETURN_TOWER   5
#define ELF_RETURN_HOME    6
    
    if(type != occurIdle)
	return(FALSE);
  
    if (targ->fighting)
	return FALSE;

    if(targ->hunt_info)
	return FALSE;
  
    switch(sp->extra) {
    
    case ELF_INIT:
	if (targ->in_room == 0) {
	    /* he has been banished to the Void */
	} else if (targ->in_room != Elf_Home) {
	    if (GET_POS(targ) == POSITION_SLEEPING) {
		do_wake(targ, "", 0);
		do_stand(targ, "", 0);
	    }
	    do_say(targ, "Woah! How did i get here!", 0);
	    do_emote(targ, "waves his arm, and vanishes!", 0);
	    char_from_room(targ);
	    char_to_room(targ, Elf_Home);
	    do_emote(targ, "arrives with a Bamf!", 0);
	elf_sleep:
	    do_emote(targ, "yawns", 0);
	    do_sleep(targ, "", 0);
	    sp->extra = ELF_RESTING;
	} else {
	    sp->extra = ELF_RESTING;
	}
	return TRUE;
    case ELF_RESTING:
	if(time_info.hours == 7 && real_roomp(targ->in_room)->contents)
	{
	    do_wake(targ, "", 0);
	    do_stand(targ, "", 0);
	    sp->extra = ELF_GETTING;
	    return TRUE;
	}
	break;
    
    case ELF_GETTING:
	do_get(targ, "all.loaf", 0);
	do_get(targ, "all.biscuit", 0);
	if(targ->carrying)
	    sp->extra = ELF_DELIVERY;
	else
	    goto elf_sleep;
	return TRUE;

    case ELF_DELIVERY:
	if (targ->in_room != Bakery) {
	    track_to_room(targ, Bakery, 200, HUNT_GLOBAL|HUNT_THRU_DOORS);

	} else {
	    do_give(targ, "6*biscuit grocer", 0);
	    do_give(targ, "6*loaf grocer", 0);
	    do_say(targ, "That'll be 33 coins, please.", 0);
	    sp->extra = ELF_DUMP;
	    return TRUE;
	}
	break;
	
    case ELF_DUMP:
	if (targ->in_room != Dump)   {
	    track_to_room(targ, Dump, 200, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    do_drop(targ, "all.biscuit", 0);
	    do_drop(targ, "all.loaf", 0);
	    sp->extra = ELF_RETURN_TOWER;
	    return(TRUE);
	}
	break;

    case ELF_RETURN_TOWER:
	if (targ->in_room != Ivory_Gate)   {
	    track_to_room(targ, Ivory_Gate, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    sp->extra = ELF_RETURN_HOME;
	}	 
	break;

    case ELF_RETURN_HOME:
	if (targ->in_room != Elf_Home)   {
	    track_to_room(targ, Elf_Home, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    if (time_info.hours > 21) {
		do_say(targ, "Done at last!", 0);
		do_sleep(targ, "", 0);
		sp->extra = ELF_RESTING;
		return(TRUE);
	    } else {
		do_say(targ, "An elf's work is never done.", 0);
		sp->extra = ELF_GETTING;
	    }
	}
	break;

    default:
	sp->extra = ELF_INIT;
	return(FALSE);
    }
    
    return FALSE;
}

int delivery_beast(struct char_data* targ, struct char_data *ch,
		   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *o;
  
    if(type != occurIdle)
	return(FALSE);
  
    if (time_info.hours == 6 && targ->carrying) {
	if(GET_POS(targ) == POSITION_SLEEPING)
	    do_wake(targ, "", 0);
	else
	    do_drop(targ, "all",0);
	return TRUE;
    } else if (time_info.hours == 5) {
	if (number(0,1)) {
	    if((o = make_object(OBJ_LOAF, VIRTUAL)) != 0)
		obj_to_char(o, targ);
	} else {
	    if((o = make_object(OBJ_BISCUIT, VIRTUAL)) != 0)
		obj_to_char(o, targ);
	}
    } else {
	if (GET_POS(targ) > POSITION_SLEEPING) {
	    do_sleep(targ, "", 0);
	    return TRUE;
	}
    }

    return FALSE;
}

/*
 * ABYSS Special Procs
 */
int Keftab(struct char_data* targ, struct char_data *ch,
	   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int found = FALSE, targ_item;
    struct char_data *i;
  
    if(type != occurIdle)
	return FALSE;
  
    if (!targ->hunt_info) {
	/* find a victim */
    
	found = FALSE;
	EACH_CHARACTER(iter, i)
	{
	    if (!IS_NPC(targ))
	    {
		for(targ_item = SWORD_ANCIENTS ;
		    !found && (targ_item <= SWORD_ANCIENTS + 20);
		    targ_item++)
		{
		    if ((HasObject(i, targ_item))&&(GET_MAX_LEVEL(i) < 30))
		    {
			AddHated(targ, i);
			SetHunting(targ, i);
			found = TRUE;
		    }
		}
	    }
	}
	END_AITER(iter);
    } else {
    
	/* check to make sure that the victim still has an item */
	for(targ_item = SWORD_ANCIENTS ;
	    !found && (targ_item <= SWORD_ANCIENTS + 20);
	    targ_item++)
	{
	    if ((HasObject(targ->hunt_info->victim, targ_item))
		&&(GET_MAX_LEVEL(targ->hunt_info->victim) < 30))
		found = TRUE;
	}
	if(!found)
	    ClearHunt(targ);
    }

    return found;
}

int StormGiant(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if (IS_PC(targ))
	return (FALSE);

    if(type != occurCombat || !AWAKE(targ) || type != occurFume)
	return FALSE;

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    if (number(1,5) >= 4)
    {
	act("$n creates a crackling ball of electricity!", 
	    TRUE, targ, 0, 0,TO_ROOM);
	cast_spell(SPELL_ELECTROCUTE, GET_MAX_LEVEL(targ), targ, "",
		   SPELL_TYPE_SPELL, ch, 0);
	return (TRUE);
    }

    return FALSE;
}

/*
**  NEW THALOS MOBS:******************************************************
*/

#define NTMWMORN    0
#define NTMSTARTM   1
#define NTMGOALNM   2
#define NTMGOALEM   3
#define NTMGOALSM   4
#define NTMGOALWM   5
#define NTMGOALOM   6
#define NTMWNIGHT   7 
#define NTMSTARTN   8
#define NTMGOALNN   9
#define NTMGOALEN   10
#define NTMGOALSN   11
#define NTMGOALWN   12
#define NTMGOALON   13
#define NTMSUSP     14
#define NTM_FIX     15

int NewThalosMayor(struct char_data* targ, struct char_data *ch,
		   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if(type != occurIdle || !AWAKE(targ)) 
	return(FALSE);
  
    if(targ->hunt_info)
	return FALSE;
      
    switch(sp->extra) {	/* state info */
    case NTMWMORN:		/* wait for morning */
	if (time_info.hours == 6) {
	    sp->extra = NTMGOALNM;
	}
	break;
    case NTMGOALNM:		/* north gate */   
	if (targ->in_room != NTMNGATE) {
	    track_to_room(targ, NTMNGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * unlock and open door.
	     */
	    do_unlock(targ, " gate", 0);
	    do_open(targ, " gate", 0);
	    sp->extra = NTMGOALEM;
	    return TRUE;
	}
	break;
    case NTMGOALEM:      
	if (targ->in_room != NTMEGATE) {
	    track_to_room(targ, NTMEGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * unlock and open door.
	     */
	    do_unlock(targ, " gate", 0);
	    do_open(targ, " gate", 0);
	    sp->extra = NTMGOALSM;
	    return TRUE;
	}
	break;
    case NTMGOALSM:     
	if (targ->in_room != NTMSGATE) {
	    track_to_room(targ, NTMSGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * unlock and open door.
	     */
	    do_unlock(targ, " gate", 0);
	    do_open(targ, " gate", 0);
	    sp->extra = NTMGOALWM;
	    return TRUE;
	}
	break;
	    
    case NTMGOALWM:      
	if (targ->in_room != NTMWGATE) {
	    track_to_room(targ, NTMWGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * unlock and open door.
	     */
	    do_unlock(targ, " gate", 0);
	    do_open(targ, " gate", 0);
	    sp->extra = NTMGOALOM;
	    return TRUE;
	}
	break;
    case NTMGOALOM:      
	if (targ->in_room != NTMOFFICE) {
	    track_to_room(targ, NTMOFFICE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    sp->extra = NTMWNIGHT;
	}
	break;
	    
    case NTMWNIGHT:		/* go back to wait for 7pm */
	if (time_info.hours == 19) {
	    sp->extra = NTMGOALNN;
	}
	break;
	    
    case NTMGOALNN:		/* north gate */      
	if (targ->in_room != NTMNGATE) {
	    track_to_room(targ, NTMNGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * lock and open door.
	     */
	    do_lock(targ, " gate", 0);
	    do_close(targ, " gate", 0);
	    sp->extra = NTMGOALEN;
	    return TRUE;
	}
	break;
	    
    case NTMGOALEN:      
	if (targ->in_room != NTMEGATE) {
	    track_to_room(targ, NTMEGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * lock and open door.
	     */
	    do_lock(targ, " gate", 0);
	    do_close(targ, " gate", 0);
	    sp->extra = NTMGOALSN;
	    return TRUE;
	}
	break;
    case NTMGOALSN:      
	if (targ->in_room != NTMSGATE) {
	    track_to_room(targ, NTMSGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * lock and open door.
	     */
	    do_lock(targ, " gate", 0);
	    do_close(targ, " gate", 0);
	    sp->extra = NTMGOALWN;
	    return TRUE;
	}
	break;
    case NTMGOALWN:      
	if (targ->in_room != NTMWGATE) {
	    track_to_room(targ, NTMWGATE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    /*
	     * unlock and open door.
	     */
	    do_lock(targ, " gate", 0);
	    do_close(targ, " gate", 0);
	    sp->extra = NTMGOALOM;
	    return TRUE;
	}
	break;
    case NTMGOALON:     
	if (targ->in_room != NTMOFFICE) {
	    track_to_room(targ, NTMOFFICE, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
	} else {
	    sp->extra = NTMWMORN;
	}
	break;
    case NTM_FIX:
	/*
	 * move to correct spot (office)
	 */
	do_say(targ, "Woah! How did i get here!", 0);
	char_from_room(targ);
	char_to_room(targ, NTMOFFICE);
	sp->extra = NTMWMORN;
	return TRUE;
    default:
	sp->extra = NTM_FIX;
	break;
    }

    return FALSE;
}

int SultanGuard(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch, *evil;
    struct char_data* vict;
    int max_evil;
  
    if(!AWAKE(targ))
	return false;
    
    switch(type)
    {
    case occurCombat:
	if (AWAKE(targ) && !check_soundproof(targ)) {
	    if (number(0,20) == 0) {
		if (targ->fighting)
		    CallForGuard(targ, ch, 3, NEWTHALOS);
		act("$n shouts 'To me, my fellows! I am in need of thy aid!'", 
		    TRUE, targ, 0, 0, ACT_TO_ZONE);
	    } else {
		act("$n shouts 'To me, my fellows! I need thy aid!'", 
		    TRUE, targ, 0, 0, TO_ROOM);
	    }
	}
	break;

    case occurIdle:
	max_evil = 1000;
	evil = 0;
  
	if (check_peaceful(targ, ""))
	    return FALSE;
  
	for (tch=real_roomp(targ->in_room)->people; tch; tch = tch->next_in_room) {
	    if(IS_SET(tch->flags, PLR_PKILLER))
	    {
		if(!check_soundproof(targ))
		    act("$n screams 'MURDERER!!!'",
			FALSE, targ, 0, 0, TO_ROOM);
		hit(targ, tch, TYPE_UNDEFINED);
		return TRUE;
	    }
	    if ((vict = FindChar(tch->fighting)))
	    {
		if ((GET_ALIGNMENT(tch) < max_evil) &&
		    (IS_NPC(tch) || IS_NPC(vict))) {
		    max_evil = GET_ALIGNMENT(tch);
		    evil = tch;
		}
	    }
	}
  
	if (evil && (GET_ALIGNMENT(FindChar(evil->fighting)) >= 0))
	{
	    if (!check_soundproof(targ))
	    {
		act("$n screams 'PROTECT THE INNOCENT! BANZAI!!! CHARGE!!! SPOON!'", 
		    FALSE, targ, 0, 0, TO_ROOM);
	    }
	    hit(targ, evil, TYPE_UNDEFINED);
	    return(TRUE);
	}
    }
    
    return FALSE;
}

/******************Mordilnia citizens************************************/

int MordGuard(struct char_data* targ, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch, *evil;
    int max_evil;
  
    if(!AWAKE(targ))
	return false;
    
    switch(type)
    {
    case occurCombat:
	if (!check_soundproof(targ)) {
	    if (number(0,20) == 0) {
		act("$n shouts 'To me, my fellows! I am in need of thy aid!'",
		    TRUE, targ, 0, 0, TO_ROOM);
		if (targ->fighting)
		    CallForGuard(targ, FindChar(targ->fighting), 3, MORDILNIA);
	    } else {
		act("$n shouts 'To me, my fellows! I need thy aid!'", 
		    TRUE, targ, 0, 0, TO_ROOM);
	    }
	}
	break;
	
    case occurIdle:
	max_evil = 1000;
	evil = 0;
  
	if (check_peaceful(targ, ""))
	    break;
  
	for (tch=real_roomp(targ->in_room)->people; tch; tch = tch->next_in_room) {
	    if(IS_SET(tch->flags, PLR_PKILLER))
	    {
		if(!check_soundproof(targ))
		    act("$n screams 'MURDERER!!!'",
			FALSE, targ, 0, 0, TO_ROOM);
		hit(targ, tch, TYPE_UNDEFINED);
		return TRUE;
	    }
	    if (tch->fighting) {
		if ((GET_ALIGNMENT(tch) < max_evil) &&
		    (IS_NPC(tch) || IS_NPC(FindChar(tch->fighting)))) {
		    max_evil = GET_ALIGNMENT(tch);
		    evil = tch;
		}
	    }
	}
  
	if (evil && (GET_ALIGNMENT(FindChar(evil->fighting)) >= 0)) {
	    if (!check_soundproof(targ)) {
		act("$n screams 'PROTECT THE INNOCENT! BANZAI!!! CHARGE!!! SPOON!'", 
		    FALSE, targ, 0, 0, TO_ROOM);
	    }
	    hit(targ, evil, TYPE_UNDEFINED);
	    return(TRUE);
	}
    }
    
    return FALSE;
}

/* gypsy village mobs */
int StatTeller(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int choice;

    if(IS_PC(targ))
	return FALSE;

    switch(type)
    {

    case occurCommand:
	if (cmd == 56) {	/* buy */
	    /*
	     ** randomly tells a player 3 of his/her stats.. for a price
	     */
	    if (GET_GOLD(ch)< 1000) {
		send_to_char("You do not have the money to pay me.\n\r", ch);
		return(TRUE);
	    } else {
		GET_GOLD(ch)-=1000;
	    }

	    choice = number(0,2);
	    switch(choice) {
	    case 0:
		print_ch(ch, "STR: %d, WIS: %d, DEX: %d\n\r", GET_STR(ch), GET_WIS(ch), GET_DEX(ch));
		break;
	    case 1:
		print_ch(ch, "INT: %d, DEX:  %d, CON: %d \n\r", GET_INT(ch), GET_DEX(ch), GET_CON(ch));
		break;
	    case 2:
		print_ch(ch, "CON: %d, INT: %d , WIS: %d \n\r", GET_CON(ch), GET_INT(ch), GET_WIS(ch));
		break;
	    default:
		send_to_char("We are experiencing Technical difficulties\n\r", ch);
	    }
	    return(TRUE);
	}
	break;
	
    case occurCombat:
	/*
	 **  in combat, issues a more potent curse.
	 */
	if(ch && !IS_AFFECTED(targ, AFF_CHARM) && StartFight(targ, ch, false, false))
	{
	    act("$n gives you the evil eye!  You feel your vitality ebbing away", 
		FALSE, targ, 0, ch, TO_VICT);
	    act("$n gives $N the evil eye!  $N seems weaker!", 
		FALSE, targ, 0, ch, TO_NOTVICT);
	    ch->max_hit -= 10;
	    if(ch->max_hit < 0)
		ch->max_hit = 0;
	    use_hp(ch, 10);
	    update_pos(ch);
	    if(GET_POS(ch) == POSITION_DEAD)
	    {
		act("$n withers away into nothingness!",
		    FALSE, ch, 0, 0, TO_ROOM);
		act("$n sucks the last of your body away",
		    FALSE, targ, 0, ch, TO_VICT);
	    }
	    DamageEpilog(targ, ch);
	    return TRUE;
	}
	break;
	
    }

    return(FALSE);
}

/* utility for thrower */
int ThrowChar(struct char_data *ch, struct char_data *v, int dir)
{
    struct room_data *rp;
    int or;

    rp = real_roomp(v->in_room);
    if (rp && rp->dir_option[dir] &&
	EXIT(rp, dir)->to_room && 
	EXIT(rp, dir)->to_room != NOWHERE) {
	if (v->fighting) {
	    stop_fighting(v);
	}
	print_ch(ch, "%s picks you up and throws you %s\n\r", 
		GET_NAME(ch), dirs[dir]);
	or = v->in_room;
	char_from_room(v);
	char_to_room(v,(real_roomp(or))->dir_option[dir]->to_room);
	do_look(v, "\0",15);
    
	if (IS_SET(RM_FLAGS(v->in_room), DEATH) && !IS_IMMORTAL(v)) {
	    do_death_trap(v);
	}
	return TRUE;
    }
    return FALSE;
}

int ThrowerMob(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    /*
     **  Throws people in various directions
     */

    switch(type)
    {
    case occurCombat:
	if(AWAKE(targ))
	{
	    /*
	     **  take this person and throw them
	     */
	    if(ch && targ->in_room == 13912)
		return ThrowChar(targ, ch, 1); /* throw chars to the east */
	}
	break;
	
    case occurCommand:
	if(targ->in_room == 13912 && cmd == 1)
	{
	    send_to_char("The Troll blocks your way.\n", ch);
	    return(TRUE);
	}
	break;
	
    }

    return(FALSE);
}

#ifdef LATTIMORE
/* utilities used by lattimore */
/* Returns the index to the dude who did it */
int affect_status(struct memory *mem, struct char_data *ch,
		  struct char_data *t, int aff_status)
{
    int i;

    if(mem->c)
    {
	for(i = 0;i < mem->c; ++i)
	    if(!(strcmp(GET_NAME(t),mem->names[i])))
	    {
		mem->status[i] += aff_status;
		return(i);
		break;
	    }
	RECREATE(mem->names, char*, mem->c);
	RECREATE(mem->status, int, mem->c);
    }
    else
    {
	CREATE(mem->names, char*, 1);
	CREATE(mem->status, int, 1);
    }

    mem->names[mem->c] = str_dup(GET_NAME(t));
    mem->status[mem->c] = aff_status;
    ++mem->c;
    return(mem->c-1);
}

char *lattimore_descs[] = {
    "A small orc is trying to break into a locker.\n\r",
    "A small orc is walking purposefully down the hall.\n\r",
    "An orc is feeding it's face with rat stew.\n\r",
    "A small orc is cowering underneath a bunk\n\r",
    "An orc sleeps restlessly on a bunk.\n\r",
    "There is an orc stading on a barrel here.\n\r",
    "An orc is traveling down the corridor at high speed.\n\r"
    };

int lattimore(struct char_data* targ, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
#define Lattimore_Initialize  0
#define Lattimore_Lockers     1
#define Lattimore_FoodRun     2
#define Lattimore_Eating      3
#define Lattimore_GoHome      4
#define Lattimore_Hiding      5
#define Lattimore_Sleeping    6
#define Lattimore_Run         7
#define Lattimore_Item        8
    struct memory *mem;
    struct char_data *t;
    struct obj_data *obj = 0;

    switch(type)
    {
    case occurDelete:
	if(sp->extra)
	    FREE((void*) sp->extra);
	break;
	
    case occurIdle:
	if (!targ->hunt_info) {
	    if(!sp->extra) {
		CREATE(mem, struct memory, 1);
		mem->pointer = mem->c = mem->index = 0;
		sp->extra = (int) mem;
	    }
	    else mem = (struct memory *) sp->extra;

	    if (targ->master) {
		mem->pointer = 0;
		return(FALSE);
	    }
	    if(!AWAKE(targ)) return(FALSE);
    
	    if (targ->fighting) {
		struct char_data*	vict = FindChar(targ->fighting);
	    
		if(!IS_MOB(vict) && CAN_SEE(targ,vict))
		    affect_status(mem, targ, vict, -5);
		if(mem->status[mem->index] < 0) {
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[6]);
		    mem->pointer = Lattimore_Run;
		}
		else if(mem->status[mem->index] > 19) mem->pointer = Lattimore_Item;
		return(FALSE);
	    }

	    switch(mem->pointer) {
    
		/* This case is used at startup, and after player interaction*/
	    case Lattimore_Initialize:
  
		if((time_info.hours < 5) || (time_info.hours > 21)) {
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[3]);
		    if(targ->in_room != Barracks) {
			char_from_room(targ);
			char_to_room(targ, Barracks);
		    }
		    mem->pointer = Lattimore_Hiding;
		}
		else if(time_info.hours < 11) {
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[4]);
		    if(targ->in_room != Barracks) {
			char_from_room(targ);
			char_to_room(targ, Barracks);
		    }
		    mem->pointer = Lattimore_Sleeping;
		}
		else if((time_info.hours < 16) ||
			((time_info.hours > 17) && (time_info.hours < 22))) {
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[0]);
		    if(targ->in_room != Barracks) {
			char_from_room(targ);
			char_to_room(targ, Barracks);
		    }
		    mem->pointer = Lattimore_Lockers;
		}
		else if(time_info.hours < 19) {
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[1]);
		    mem->pointer = Lattimore_FoodRun;
		}
		break;
        
	    case Lattimore_Lockers:
  
		if(time_info.hours == 17) {
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[1]);
		    mem->pointer = Lattimore_FoodRun;
		}
		else if(time_info.hours > 21) {
		    act("$n cocks his head, as if listening.",
			FALSE, targ, 0, 0, TO_ROOM);
		    act("$n looks frightened, and dives under the nearest bunk.",
			FALSE, targ, 0, 0, TO_ROOM);
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[3]);
		    mem->pointer = Lattimore_Hiding;
		    return TRUE;
		}
		break;
        
	    case Lattimore_FoodRun:
	
		if (targ->in_room != Kitchen) {
		    track_to_room(targ, Kitchen, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
		    if(!targ->hunt_info)
		    {
			act("$n says 'Man, am I lost!'", FALSE, targ, 0, 0, TO_ROOM);
			track_to_room(targ, Barracks, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
			if(!targ->hunt_info)
			{
			    char_from_room(targ);
			    char_to_room(targ, Barracks);
			}
		    }
		}
		else {
		    act("$n gets utensils off the counter, and ladels himself some stew."
			, FALSE, targ, 0, 0, TO_ROOM);
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[2]);
		    mem->pointer = Lattimore_Eating;
		}
		return TRUE;
		break;
	
	    case Lattimore_Eating:
        
		if(time_info.hours > 18) {
		    act("$n rubs his stomach and smiles happily.",
			FALSE, targ, 0, 0, TO_ROOM);
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[1]);
		    mem->pointer = Lattimore_GoHome;
		}
		else if(!number(0,2)) {
		    act("$n gets some bread from the oven to go with his stew.",
			FALSE, targ, 0, 0, TO_ROOM);
		    act("$n dips the bread in the stew and eats it.",
			FALSE, targ, 0, 0, TO_ROOM);
		}
		return TRUE;
		break;
	
	    case Lattimore_GoHome:
  
		if (targ->in_room != Barracks) {
		    track_to_room(targ, Barracks, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
		    if(!targ->hunt_info)
		    {
			act("$n says 'Man, am I lost!'", FALSE, targ, 0, 0, TO_ROOM);
			if(!targ->hunt_info)
			{
			    char_from_room(targ);
			    char_to_room(targ, Barracks);
			}
		    }
		}
		else {
		    act("$n pulls out a crowbar and tries to open another locker.",
			FALSE, targ, 0, 0, TO_ROOM);
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[0]);
		    mem->pointer = Lattimore_Lockers;
		}
		return TRUE;
		break;
  
	    case Lattimore_Hiding:
  
		if ((time_info.hours > 5) && (time_info.hours < 22)) {
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[4]);
		    mem->pointer = Lattimore_Sleeping;
		}
		break;
	
	    case Lattimore_Sleeping:
  
		if (time_info.hours > 11) {
		    act("$n awakens, rises and stretches with a yawn.",
			FALSE, targ, 0, 0, TO_ROOM);
		    act("$n pulls out a crowbar and tries to open another locker.",
			FALSE, targ, 0, 0, TO_ROOM);
		    ss_free(targ->long_descr);
		    targ->long_descr = ss_make(lattimore_descs[0]);
		    mem->pointer = Lattimore_Lockers;
		}
		return TRUE;
		break;
	
	    case Lattimore_Run:
  
		if (targ->in_room != Storeroom && targ->in_room != Trap) {
		    if(targ->in_room == EarthQ) return(FALSE);
		    track_to_room(targ, Storeroom, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
		    if(!targ->hunt_info)
		    {
			act("$n says 'Man, am I lost!'", FALSE, targ, 0, 0, TO_ROOM);
			track_to_room(targ, Kitchen, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
			if(!targ->hunt_info)
			{
			    char_from_room(targ);
			    char_to_room(targ, Barracks);
			}
		    }
		}
		else if(targ->in_room == Trap) {
		    if(!IS_AFFECTED(targ,AFF_FLYING)) {
			/* Get him up off the floor */
			act("$n grins evilly, and quickly stands on a barrel.",
			    FALSE, targ, 0, 0, TO_ROOM);
			SET_BIT(targ->affected_by, AFF_FLYING);
			ss_free(targ->long_descr);
			targ->long_descr = ss_make(lattimore_descs[5]);
			mem->index = 0;
		    }
		    else ++mem->index;
		    /* Wait a while, then go home */
		    if(mem->index == 50) {
			go_direction(targ, 1, 0);
			mem->pointer = Lattimore_GoHome;
			REMOVE_BIT(targ->affected_by, AFF_FLYING);
			ss_free(targ->long_descr);
			targ->long_descr = ss_make(lattimore_descs[1]);
		    }
		}
		return TRUE;
		break;

	    case Lattimore_Item:
  
		if (targ->in_room != Conf) {
		    track_to_room(targ, Conf, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
		    if(!targ->hunt_info)
		    {
			act("$n says 'Man, am I lost!'", FALSE, targ, 0, 0, TO_ROOM);
			track_to_room(targ, Barracks, 100, HUNT_GLOBAL|HUNT_THRU_DOORS);
			if(!targ->hunt_info)
			{
			    char_from_room(targ);
			    char_to_room(targ, Barracks);
			}
		    }
		}
		else {
		    for(t=real_roomp(targ->in_room)->people;t;t=t->next_in_room)
			if(!IS_NPC(t) && CAN_SEE(targ,t))
			    if(!(strcmp(mem->names[mem->index],GET_NAME(t)))) {
				act("$n crawls under the large table.",
				    FALSE, targ, 0, 0, TO_ROOM);
				if(!(obj = make_object(PostKey, VIRTUAL)))
				    return FALSE;
				if ((IS_CARRYING_N(t)+1) < CAN_CARRY_N(t)) {
				    act("$N emerges with $p, and gives it to you.",
					FALSE, t, obj, targ, TO_CHAR);
				    act("$n emerges with $p, and gives it to $N.",
					FALSE, targ, obj, t, TO_ROOM);
				    obj_to_char(obj,t);
				}
				else {
				    act("$n emerges with $p, and drops it for $N.",
					FALSE, targ, obj, t, TO_ROOM);
				    obj_to_room(obj,targ->in_room);
				}
			    }
		    /* Dude's not here - oh well, go home. */
		    mem->status[mem->index] = 0; /* Duty discharged */
		    mem->pointer = Lattimore_GoHome;
		}
		return TRUE;
		break;
	
	    default:
		mem->pointer = Lattimore_Initialize;
		break;

	    }
	}
	break;
	
    case occurReceive:
	if(!sp->extra) 
	{
	    CREATE(mem, struct memory, 1);
	    sp->extra = (int) mem;
	    mem->pointer = mem->c = mem->index = 0;
	}
	else
	    mem = (struct memory *) sp->extra;

	obj = (struct obj_data*) cmd;
	
	switch(obj->type_flag) {
	    
	case ITEM_FOOD:
	    if(obj->value[3]) {
		act("$n sniffs $p, then discards it with disgust.", 
		    TRUE, targ, obj, 0, TO_ROOM);
		obj_from_char(obj);
		obj_to_room(obj,targ->in_room);
		if(!IS_MOB(ch) && CAN_SEE(targ,ch))
		    mem->index = affect_status(mem, targ, ch, -5);
	    }
	    else
	    {
		act("$n takes $p and hungrily wolfs it down.", 
		    TRUE, targ, obj, 0, TO_ROOM);
		extract_obj(obj);
		if(!IS_MOB(ch) && CAN_SEE(targ,ch))
		    mem->index = affect_status(mem, targ, ch, 4);
	    }
	    break;

	case ITEM_KEY:
	    /* What he really wants */
	    if(ObjVnum(obj) == CrowBar) 
	    {
		act("$n takes $p and jumps up and down in joy.", 
		    TRUE, targ, obj, 0, TO_ROOM);
		obj_from_char(obj);
		if (!targ->equipment[WEAR_OFFHAND]) 
		    equip_char(targ, obj, WEAR_OFFHAND);
		if(!IS_MOB(ch) && CAN_SEE(targ,ch))
		    mem->index = affect_status(mem, targ, ch, 20);
	    }
	    break;

	default:
	    /* Any other types of items */
	    act("$n looks at $p curiously.", TRUE, targ, obj, 0, TO_ROOM);
	    if(!IS_MOB(ch) && CAN_SEE(targ,ch))
		mem->index = affect_status(mem, targ, ch, 1);
	    break;
	}

	if(mem->index > 0)
	{
	    /* They gave something to him, and the status was affected,
	       now we set the pointer according to the status value */
	    if(mem->status[mem->index] < 0) 
	    {
		ss_free(targ->long_descr);
		targ->long_descr = ss_make(lattimore_descs[6]);
		mem->pointer = Lattimore_Run;
	    }
	    else if(mem->status[mem->index] > 19) 
	    {
		ss_free(targ->long_descr);
		targ->long_descr = ss_make(lattimore_descs[6]);
		mem->pointer = Lattimore_Item;
	    }
	}

	return(TRUE);
    }

    return(FALSE);
}
#endif

int trapper(struct char_data* targ, struct char_data *ch,
	    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch = 0;

    if (!AWAKE(targ))
	return (FALSE);

    switch(type)
    {
    case occurIdle:
	// attack anybody walking on us
	for (tch=real_roomp(targ->in_room)->people;tch;tch=tch->next_in_room)
	    if(targ != tch && !IS_IMMORTAL(tch) &&
	       !IS_AFFECTED(tch,AFF_FLYING)) 
	    {
		set_fighting(targ,tch);
		return(TRUE);
	    }
	return FALSE;
	
    case occurCombat:
    case occurFume:

    /* Okay, the idea is this: If the PC or NPC in this room isn't flying,
       it is walking on the trapper. Doesn't matter if it's sneaking, or
       invisible, or whatever. The trapper will attack both PCs and NPCs,
       so don't have a lot of wandering NPCs around it. */

	if(type == occurCombat)
	    tch = FindChar(targ->fighting);
	else
	    tch = ch;
	
	if (IS_IMMORTAL(tch))
	    return(FALSE);
    
	/* Equipment must save against crush - will fail 25% of the time */
	DamageStuff(tch,TYPE_CRUSH,number(0,7));
    
	/* Make the poor sucker save against paralzyation, or suffocate */
	if(saves_spell(tch,SAVING_PARA, 0)) 
	{
	    act("You can hardly breathe, $N is suffocating you!",
		FALSE, tch, 0, targ, TO_CHAR);
	    act("$N is stifling $n, who will suffocate soon!",
		FALSE, tch, 0, targ, TO_ROOM);
	}
	else
	{
	    act("You gasp for air inside $N!",
		FALSE, tch, 0, targ, TO_CHAR);
	    act("$N stifles you. You asphyxiate and die!",
		FALSE, tch, 0, targ, TO_CHAR);
	    act("$n has suffocated inside $N!",
		FALSE, tch, 0, targ, TO_ROOM);
	    act("$n is dead!", FALSE, tch, 0, targ, TO_ROOM);
	    GET_POS(tch) = POSITION_DEAD;
	    DamageEpilog(ch, tch);
	}
	return(TRUE);
    }

    return FALSE;
}

int trogcook(struct char_data* targ, struct char_data *ch,
	     OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch;
    struct obj_data *corpse;
    char buf[MAX_INPUT_LENGTH];

    if (!AWAKE(targ)) return (FALSE);
  
    if(type != occurIdle)
	return FALSE;
	
    for (tch=real_roomp(targ->in_room)->people; tch; tch = tch->next_in_room)
	if(IS_NPC(tch) && IsAnimal(tch) && CAN_SEE(targ, tch)) 
	{
	    if (!check_soundproof(targ))
		act("$n cackles 'Something else for the pot!'",
		    FALSE,targ,0,0,TO_ROOM);
	    hit(targ, tch, TYPE_UNDEFINED);
	    return (TRUE);
	}
  
    corpse = get_obj_in_list_vis(targ,"corpse",
				 real_roomp(targ->in_room)->contents);
    if (corpse)
    {
	do_get(targ, "corpse", -1	/* irrelevant */);
	act("$n cackles 'Into the soup with it!'", FALSE, targ, 0, 0, TO_ROOM);
	sprintf(buf, "put corpse pot");
	command_interpreter(targ, buf, 1);
	return(TRUE);
    }

    return FALSE;
}

#ifdef TROG_SHAMAN
int shaman(struct char_data* targ, struct char_data *ch,
	   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *god, *tch;
  
    if((type == occurCombat || type == occurIdle) &&
       AWAKE(targ) &&
       number(0,3) == 0) {
	for (tch=real_roomp(targ->in_room)->people; tch; tch = tch->next_in_room)
	    if(!IS_NPC(tch) && GET_MAX_LEVEL(tch) > 20 && CAN_SEE(targ, tch)) {
		if(!(god = get_char_room_vis(targ, DEITY_NAME))) {
		    act("$n screams 'Golgar, I summon thee to aid thy servants!'",
			FALSE, targ, 0, 0, TO_ROOM);
		    if(number(0,8) == 0) {
			act("There is a blinding flash of light!",
			    FALSE, targ, 0, 0, TO_ROOM);
			god = make_mobile(DEITY, VIRTUAL);
			char_to_room(god, targ->in_room);
		    }
		    return TRUE;
		}
		else if(number(0,2) == 0)
		{
		    act("$n shouts 'Now you will die!'",
			FALSE, targ, 0, 0, TO_ROOM);	
		}
		break;
	    }
    }

    return FALSE;
}

int golgar(struct char_data* targ, struct char_data *ch,
	   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *shaman, *tch;
    struct char_data* vict;
    
    if(type == occurIdle)
    {
	if(!(shaman = get_char_room_vis(targ, SHAMAN_NAME)))
	{
	    for (tch=real_roomp(targ->in_room)->people; tch;
		 tch=tch->next_in_room)
		if(IS_NPC(tch) && (GET_RACE(tch) == RACE_TROGLODYTE))
		{
		    if((vict = FindChar(tch->fighting)) && !IS_NPC(vict))
		    {
			act("$n growls 'Death to those attacking my people!'",
			    FALSE, targ, 0, 0, TO_ROOM);
			hit(targ, vict, TYPE_UNDEFINED);
			return TRUE;
		    }
		}
	    
	    if(number(0,5) == 0)
	    {
		act("$n slowly fades into ethereal emptiness.",
		    FALSE, targ, 0, 0, TO_ROOM);
		extract_char(targ);
		return TRUE;
	    }
	}
	else if(!shaman->fighting)
	{
	    act("$n growls 'How dare you summon me!'",
		FALSE, targ, 0, 0, TO_ROOM);
	    hit(targ, shaman, TYPE_UNDEFINED);
	    return TRUE;
	}
	else
	{
	    act("$n screams 'You dare touch my holy messenger!? DIE!'",
		FALSE, targ, 0, 0, TO_ROOM);
	    hit(targ, FindChar(shaman->fighting), TYPE_UNDEFINED);
	    return TRUE;
	}
    }

    return FALSE;
}
#endif

int troguard(struct char_data* targ, struct char_data *ch,
	     OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch, *good;
    int max_good;
  
    if (!AWAKE(targ))
	return (FALSE);

    switch(type)
    {
	
    case occurCombat:
	if (!check_soundproof(targ)) {
	    act("$n shouts 'The enemy is upon us! Help me, my brothers!'", 
		TRUE, targ, 0, 0, TO_ROOM);
	    if (targ->fighting)
		CallForGuard(targ, FindChar(targ->fighting), 3, TROGCAVES);
	}
	break;

    case occurIdle:
	max_good = -1001;
	good = 0;
  
	for (tch=real_roomp(targ->in_room)->people; tch; tch = tch->next_in_room)
	    if ((GET_ALIGNMENT(tch) > max_good) && !IS_IMMORTAL(tch) &&
		(!IS_NPC(tch) || (IS_NPC(tch) && (GET_RACE(tch) != RACE_TROGLODYTE))))
	    {
		max_good = GET_ALIGNMENT(tch);
		good = tch;
	    }
  
	if (check_peaceful(targ, ""))
	    return FALSE;
  
	if (good) {
	    if (!check_soundproof(targ))
		act("$n screams 'Die invading scum! Take that!'", 
		    FALSE, targ, 0, 0, TO_ROOM);
	    hit(targ, good, TYPE_UNDEFINED);
	    return(TRUE);
	}
    }

    return(FALSE);
}

#ifdef TROG_SHAMAN
int keystone(struct char_data* targ, struct char_data *ch,
	     OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    /* Must be a unique identifier for this mob type, or we lose */
				  
    struct char_data *ghost, *master, *vict;
    int i;
				  
    if (!AWAKE(targ)) return(FALSE);
  
    switch(type)
    {
    case occurIdle:
	if(time_info.hours == 22) {
	    if(!(ghost = get_char_vis_world(targ, Identifier, 0))) {
		act("$n cries 'Awaken my soldiers! Our time is nigh!'",
		    FALSE, targ, 0, 0, TO_ROOM);
		act("You suddenly feel very, very afraid.",
		    FALSE, targ, 0, 0, TO_ROOM);
		for (i = START_ROOM;i < END_ROOM; ++i)
		    if(number(0,2) == 0) {
			ghost = make_mobile(GhostSoldier, VIRTUAL);
			char_to_room(ghost, i);
		    }
		    else if(number(0,7) == 0) {
			ghost = make_mobile(GhostLieutenant, VIRTUAL);
			char_to_room(ghost, i);
		    }
		act("You hear a strange cry that fills your soul with fear!",
		    FALSE, targ, 0, 0, ACT_TO_ZONE);
		return TRUE;
	    }
	}
	break;
	
    case occurCombat:
	if((vict = FindChar(targ->fighting))) {
	    if(IS_NPC(vict) &&
	       !IS_SET(vict->mob_act,ACT_POLYSELF))
		if((master = vict->master) && CAN_SEE(targ,master)) {
		    stop_fighting(targ);
		    hit(targ, master, TYPE_UNDEFINED);
		}
	    if (GET_POS(targ) == POSITION_STANDING) {
		FighterMove(targ);
	    } else {
		StandUp(targ);
	    }
	    CallForGuard(targ, FindChar(targ->fighting), 3, OUTPOST);
	    return TRUE;
	}
    }

    return(FALSE);
}

int ghostsoldier(struct char_data* targ, struct char_data *ch,
		 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tch, *good, *master;
    int max_good;
    struct char_data* vict;
    
    if(time_info.hours > 4 && time_info.hours < 22) {
	act("$n slowly fades out of existence.", FALSE, targ, 0, 0, TO_ROOM);
	extract_char(targ);
	return(TRUE);
    }

    switch(type)
    {
    case occurIdle:
	max_good = -1001;
	good = 0;
  
	/* What is a ghost Soldier doing in a peaceful room? */
	if (check_peaceful(targ, ""))
	    return FALSE;
  
	for (tch=real_roomp(ch->in_room)->people; tch; tch = tch->next_in_room)
	    if(!MobHasProc(tch, ghostsoldier) &&
	       !MobHasProc(tch, keystone) &&
	       (GET_ALIGNMENT(tch) > max_good) &&
	       !IS_IMMORTAL(tch) &&
	       IS_NPC(tch)) { /* Attack only npc's */
		max_good = GET_ALIGNMENT(tch);
		good = tch;
	    }

	if (good) {
	    if (!check_soundproof(targ))
		act("$N attacks you with an unholy scream!",FALSE, good, 0, targ, TO_CHAR);
	    hit(targ, good, TYPE_UNDEFINED);
	    return(TRUE);
	}
	break;
	
    case occurCombat:
	if((vict = FindChar(targ->fighting))) {
	    if(IS_NPC(vict) &&
	       !IS_SET(vict->mob_act,ACT_POLYSELF))
		if((master = vict->master) && CAN_SEE(targ,master)) {
		    stop_fighting(targ);
		    hit(targ, master, TYPE_UNDEFINED);
		}
	    if (GET_POS(targ) == POSITION_STANDING) {
		FighterMove(targ);
	    } else {
		StandUp(targ);
	    }
	    CallForGuard(targ, vict, 3, OUTPOST);
	    return TRUE;
	}
	break;
    }
    
    return(FALSE);
}
#endif

/****************************************/
/*** new and updated mob procs by bjh ***/
/****************************************/

int lone_troll (struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct obj_data *i, *temp, *next_obj, *next_r_obj;
   
    if (type != occurIdle || !AWAKE(targ))
	return(FALSE);

    /*** go through contents of room ***/   
    for (i=real_roomp(targ->in_room)->contents; i; i=next_r_obj) {
	next_r_obj=i->next_content;

	/*** check for a corpse ***/
	if (GET_ITEM_TYPE(i)==ITEM_CONTAINER && i->value[3]) {
	    act("$n plunders a corpse and then hungrily devours it!",
		FALSE, targ, 0, 0, TO_ROOM);

	    /*** go through items contained in the corpse ***/
	    for (temp=i->contains; temp; temp=next_obj) {
		next_obj=temp->next_content;

		/*** take item from corpse if possible ***/
		if (IS_SET(temp->wear_flags, ITEM_TAKE)) {
		    obj_from_obj(temp);
		    obj_to_char(temp,targ);

		    /*** wear item if not a weapon ***/
		    if((!CAN_WEAR(temp, ITEM_WEAR_ONHAND)) &&
		       (can_wear_test(targ,temp))) 
			do_wear(targ,fname(OBJ_NAME(temp)),0);

		    /*** cannot take item, so transfer from corpse to room ***/      
		} else {
		    obj_from_obj(temp);
		    obj_to_room(temp,targ->in_room);
		}
	    }
	    /*** destroy the corpse ***/
	    extract_obj(i);
	    return(TRUE);
	}
    }
    return(FALSE);
}

int tyrsis_magician (struct char_data* targ, struct char_data *ch,
		     OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if(type == occurCombat &&
       AWAKE(targ) &&
       number(0,1) &&
       targ->fighting) {
	command_interpreter (targ, "use ball", 1);
	return (TRUE);
    }

    return FALSE;
}

int snake(struct char_data* targ, struct char_data *ch,
	  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *vict;

    if (IS_PC(targ))
	return (FALSE);

    if(type != occurCombat || !AWAKE(targ) || type != occurFume)
	return(FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    if (!(vict = FindChar(targ->fighting)))
	return (FALSE);
  
    act("$n strikes at $N!", TRUE, targ, 0, vict, TO_NOTVICT);
    act("$n strikes at you!", TRUE, targ, 0, vict, TO_VICT);
    cast_spell(SPELL_POISON, GET_MAX_LEVEL(targ), targ, "",
	       SPELL_TYPE_SPELL, vict, 0);
    return (TRUE);
}

int blink(struct char_data* targ,  struct char_data *ch,
	  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if (IS_PC(targ))
	return (FALSE);

    if(type != occurCombat || !AWAKE(targ))
	return(FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    if (GET_HIT(targ) < GET_MAX_HIT(targ)/3) {
	act("$n blinks!",TRUE,targ,0,0,TO_ROOM);
	cast_spell(SPELL_TELEPORT, GET_MAX_LEVEL(targ), targ, 
		   "", SPELL_TYPE_SPELL, targ, 0);
	return(TRUE);
    }

    return(FALSE);
}

int ghoul(struct char_data* targ, struct char_data *ch,
	  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *vict;
 
    if (IS_PC(targ))
	return (FALSE);

    if(type != occurCombat || !AWAKE(targ) ||
       !targ->fighting || type != occurFume)
	return(FALSE);
  
    if (!(vict = FindChar(targ->fighting)))
	return (FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    if(!IS_AFFECTED(vict, AFF_PARALYSIS) && number(1, 2) == 1)
    {
	act("$n touches $N!", TRUE, targ, 0, vict, TO_NOTVICT);
	act("$n touches you!", TRUE, targ, 0, vict, TO_VICT);
	cast_spell(SPELL_PARALYSIS, GET_MAX_LEVEL(targ), targ, "", 
		   SPELL_TYPE_SPELL, vict, 0);
	return (TRUE);
    }
    else
	return FALSE;
}

int CarrionCrawler(struct char_data* targ, struct char_data *ch,
		   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *vict;
  
    if (type != occurCombat || !AWAKE(targ) ||
	!targ->fighting || type != occurFume)
	return(FALSE);

    if (IS_PC(targ))
	return (FALSE);

    if (!(vict=FindVictim(targ)))
	return (FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    if(!IS_AFFECTED(vict, AFF_PARALYSIS) && number(1, 2) == 1)
    {
	act("$n touches $N!", TRUE, targ, 0, vict, TO_NOTVICT);
	act("$n touches you!", TRUE, targ, 0, vict, TO_VICT);
	cast_spell(SPELL_PARALYSIS, GET_MAX_LEVEL(targ), targ, "", 
		   SPELL_TYPE_SPELL, vict, 0);
	return (TRUE);
    }
    else
	return FALSE;
}

int vampire(struct char_data* targ, struct char_data *ch,
	    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *vict;

    if (IS_PC(targ))
	return (FALSE);

    if (type != occurCombat || !AWAKE(targ) || type != occurFume)
	return(FALSE);

    if (!(vict = FindChar(targ->fighting)))
	return (FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }
  
    act("$n grasps $N!", TRUE, targ, 0, vict, TO_NOTVICT);
    act("$n grasps you!", TRUE, targ, 0, vict, TO_VICT);
    cast_spell(SPELL_VAMPYRIC_TOUCH, GET_MAX_LEVEL(targ), targ,
	       "", SPELL_TYPE_SPELL, vict, 0);

    return (TRUE);
}

int wraith(struct char_data* targ, struct char_data *ch,
	   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *vict;

    if (IS_PC(targ))
	return (FALSE);

    if (type != occurCombat || !AWAKE(targ) || type != occurFume)
	return(FALSE);

    if (!(vict = FindChar(targ->fighting)))
	return (FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    act("$n touches $N!", TRUE, targ, 0, vict, TO_NOTVICT);
    act("$n touches you!", TRUE, targ, 0, vict, TO_VICT);
    cast_spell(SPELL_ENERGY_DRAIN, GET_MAX_LEVEL(targ), targ,
	       "", SPELL_TYPE_SPELL, vict, 0);

    return (TRUE);
}

int shadow(struct char_data* targ, struct char_data *ch,
	   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{	
    if (IS_PC(targ))
	return (FALSE);

    if (type != occurCombat || !AWAKE(targ) || type != occurFume)
	return(FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }
  
    act("$n touches $N!", TRUE, targ, 0, ch, TO_NOTVICT);
    act("$n touches you!", TRUE, targ, 0, ch, TO_VICT);
    cast_spell(SPELL_CHILL_TOUCH, GET_MAX_LEVEL(targ), targ, "",
	       SPELL_TYPE_SPELL, ch, 0);

    return (TRUE);
}

int coldcaster(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int spell_list[]={SPELL_CHILL_TOUCH, SPELL_FROST_CLOUD, 0};

    if(type == occurCombat)
	return typecaster(targ, SPELL_ICE_STORM, spell_list,
			  "$n calls upon $s cold abilities!", cmd);
    else
	return FALSE;
}

int firecaster(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int spell_list[]={SPELL_BURNING_HANDS, SPELL_FIRE_WIND, SPELL_FLAMESTRIKE,
		      SPELL_FIREBALL, 0};

    if(type == occurCombat)
	return typecaster(targ, SPELL_LAVA_STORM, spell_list,
			  "$n draws upon $s fiery powers!", cmd);
    else
	return FALSE;
}

int eleccaster(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int spell_list[]={SPELL_SHOCKING_GRASP, SPELL_ELECTROCUTE,
		      SPELL_ELECTRIC_FIRE, 0};

    if(type == occurCombat)
	return typecaster(targ, SPELL_CHAIN_ELECTROCUTION, spell_list,
			  "$n calls upon $s electric abilities!", cmd);
    else
	return FALSE;
}

int web_slinger(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *vict;

    if (type != occurCombat || !AWAKE(targ) || !targ->fighting)
	return(FALSE);

    if (!(vict = FindChar(targ->fighting)))
	return (FALSE);

    if(GET_POS(targ)<POSITION_STANDING) {
	if (IS_PC(targ))
	    return (FALSE);
	StandUp(targ);
	return (TRUE);
    }

    act("$n throws sticky webs at $N!", TRUE, targ, 0, vict, TO_NOTVICT);
    act("$n throws sticky webs at you!", TRUE, targ, 0, 0, TO_VICT);
    cast_spell(SPELL_WEB, GET_MAX_LEVEL(targ), targ,
	       "", SPELL_TYPE_SPELL, vict, 0);

    return (TRUE);
}

/*** uses psi mindblast skill ***/

int mindflayer(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int real_mana, flag=FALSE;

    if (type != occurCombat || !AWAKE(targ))
	return (FALSE);

    if(!FIGHTING(targ))
	return (FALSE);

    if (!targ->skills)
	SpaceForSkills(targ);

    if (!(targ->clss & CLASS_PSI)) { /* should'nt be necessary, but */
	targ->clss += CLASS_PSI;	   /* will do it just to be safe  */
	targ->level[PSI_LEVEL_IND]=GET_MAX_LEVEL(targ);
	targ->skills[SKILL_PSIONIC_BLAST].learned=101;
	flag=TRUE;
    }

    real_mana=targ->mana;
    targ->mana=25;

    do_psi_attack (targ, "", 389);

    targ->mana=real_mana;

    if (flag) {
	targ->clss -= CLASS_PSI;
	targ->level[PSI_LEVEL_IND]=0;
	targ->skills[SKILL_PSIONIC_BLAST].learned=0;
    }

    return TRUE;
}


/*** the following special_proc is for the elf guards of the rivendell area.
     the routine processes all the chars in the room and sets the guard to
     attack the most evil aligned pc or npc. ***/ 

int attack_evil (struct char_data* targ, struct char_data *ch,
		 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data *tempch, *evilch;
    int evil_align=-350;

    /*** do nothing if asleep or fighting ***/
    if (type != occurIdle || !AWAKE(targ) || FIGHTING(targ))
	return (FALSE);
   
    /*** find the most evil pc or npc in the room (except for gods :) ***/
    evilch=NULL;
    for (tempch=real_roomp(targ->in_room)->people; tempch;
	 tempch=tempch->next_in_room)
    {
	if(IS_SET(tempch->flags, PLR_PKILLER))
	{
	    if(!check_soundproof(targ))
		act ("$n screams 'Thou art a murderer and must be DESTROYED!'",
		    FALSE, targ, 0, 0, TO_ROOM);
	    hit(targ, tempch, TYPE_UNDEFINED);
	    return TRUE;
	}
        if(IS_SET(tempch->flags, PLR_THIEF))
	{
            if(!check_soundproof(targ))
                act ("$n screams 'Thou are a thief and must be DESTROYED!'",
                    FALSE, targ, 0, 0, TO_ROOM);
            hit(targ, tempch, TYPE_UNDEFINED);
            return TRUE;
	}
        if(IS_SET(tempch->flags, PLR_LOSER))
	{
            if(!check_soundproof(targ)) {
                do_action(targ,"",27);
                act ("$n says 'We don't need your kind around here BOY'",
                    FALSE, targ, 0, 0, TO_ROOM);
	    }
            hit(targ, tempch, TYPE_UNDEFINED);
            return TRUE;
	}

	if (GET_ALIGNMENT(tempch)<=evil_align && (!IS_IMMORTAL(tempch)) && CAN_SEE(targ,tempch)) {
	    evil_align=GET_ALIGNMENT(tempch); 
	    evilch=tempch;
	}
    }
   
    /*** if we found an evil pc or npc then attack it ***/
    if (evilch && (!check_peaceful(targ,""))) {
        if (GET_POS(targ)<POSITION_STANDING) {
            StandUp(targ);
            return (TRUE);
        }
	if (!check_soundproof(targ)) {

	    act ("$n screams 'Thy heart is EVIL! Thou must be DESTROYED!'",
		 FALSE, targ, NULL, evilch, TO_ROOM);
	}
	hit (targ, evilch, TYPE_UNDEFINED);
	return (TRUE);
    }

    /*** not fighting and no evil chars found ***/
    return (FALSE);
}

int possession_mob (struct char_data* targ, struct char_data *ch,
		    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data*	tempch;
    struct char_data*	vict = NULL;

    switch(type)
    {
    case occurIdle:
	// possession zombies can't abide the presence of other
	//  undead, rather jealous chaps you might say...
	for(tempch = real_roomp(targ->in_room)->people ; 
	    tempch && !vict;
	    tempch = tempch->next_in_room)
	{
	    if(targ != tempch && 
	       tempch->race == RACE_UNDEAD &&
	       !IS_IMMORTAL(tempch) &&
	       CAN_SEE(targ, tempch)) 
	    {
		vict = tempch;
		break;
	    }
	}
	break;

    case occurCombat:
	vict = FindChar(targ->fighting);
	break;
    }

    if(!AWAKE(targ) || check_peaceful(targ, "") || !vict)
	return FALSE;
    
    if (GET_POS(targ) < POSITION_STANDING) 
    {
        StandUp(targ);
        return (TRUE);
    }

    if(number(1, 3) == 1)	// 33% chance to cast
        return (FALSE);

    act ("$n laughs insanely and reaches out with a clawed black hand!",
        TRUE, targ, 0, 0, TO_ROOM);
    cast_spell(SPELL_VAMPYRIC_TOUCH, GET_MOB_LEVEL(targ), targ, "", 
	       SPELL_TYPE_SPELL, vict, 0);

    return (TRUE);
}

int wild_undead(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct char_data*	tempch;
    struct char_data*	vict = NULL;
    struct char_data*	boss = NULL;
    int		      	boss_level = GET_MAX_LEVEL(targ) - 1;

    switch(type)
    {
    case occurIdle:
	// search the room for both the highest level
	//  similar undead in the room and the first
	//  player.
	for(tempch = real_roomp(targ->in_room)->people ; 
	    tempch ;
	    tempch = tempch->next_in_room)
	{
	    if(CAN_SEE(targ, tempch) &&
	       !IS_SET(tempch->flags, PLR_NOHASSLE))
	    {
		if(targ->nr == tempch->nr)
		{
		    if(GET_MAX_LEVEL(tempch) > boss_level)
		    {
			boss = tempch;
			boss_level = GET_MAX_LEVEL(tempch);
		    }
		}
		else if(!vict && !IS_NPC(tempch))
		{
		    vict = tempch;
		}
	    }
	}

	// if we found somebody to be a boss and it isn't
	//  and we aren't already following them, then
	//  follow them and join their group 
	if(boss && (boss != targ) && (targ->master != boss))
	{
	    if(targ->master)
		stop_follower(targ, false);

	    add_follower(targ, boss, false);

	    SET_BIT(targ->mob_act, ACT_GUARDIAN);
	    SET_BIT(targ->affected_by, AFF_GROUP);
	    SET_BIT(boss->affected_by, AFF_GROUP);

	    return TRUE;	// we done enough for now
	}
	break;

    case occurCombat:
	vict = FindChar(targ->fighting);
	break;
    }

    if(GET_MAX_LEVEL(targ) < 15)
	return FALSE;
    
    if(!AWAKE(targ) || check_peaceful(targ, "") || !vict)
	return FALSE;
    
    if (GET_POS(targ) < POSITION_STANDING) 
    {
        StandUp(targ);
        return (TRUE);
    }

    if(number(1, 2) == 1)	// 50% chance to cast
        return (FALSE);

    act ("$n laughs insanely and reaches out with a clawed black hand!",
        TRUE, targ, 0, 0, TO_ROOM);
    cast_spell(SPELL_VAMPYRIC_TOUCH, GET_MOB_LEVEL(targ), targ, "", 
	       SPELL_TYPE_SPELL, vict, 0);

    return (TRUE);
}

int fire_elemental(struct char_data* targ, struct char_data *ch,
		   OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if (type != occurCombat || !AWAKE(targ) || !targ->fighting)
	return (FALSE);

    if (GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    act("$n draws upon its abilities and unleashes a lava storm!",
	TRUE,targ,0,0,TO_ROOM);
    int level = GET_MOB_LEVEL(targ);
    if(!IS_PC(targ))
	level += 20;
    cast_spell(SPELL_LAVA_STORM, level, targ, "", SPELL_TYPE_SPELL,
	       FindChar(targ->fighting), 0);

    return (TRUE);
}

int water_elemental(struct char_data* targ, struct char_data *ch,
		    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if (type != occurCombat || !AWAKE(targ) || !targ->fighting)
	return (FALSE);

    if (GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    act("$n draws upon its abilities and unleashes a geyser!",
	TRUE,targ,0,0,TO_ROOM);
    int level = GET_MOB_LEVEL(targ);
    if(!IS_PC(targ))
	level += 20;
    cast_spell(SPELL_GEYSER, level, targ, "", SPELL_TYPE_SPELL,
		FindChar(targ->fighting), 0);

    return (TRUE);
}

int air_elemental(struct char_data* targ, struct char_data *ch,
		  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if (type != occurCombat || !AWAKE(targ) || !targ->fighting)
	return (FALSE);

    if (GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    act("$n draws upon its abilities and unleashes a windstorm!",
	TRUE,targ,0,0,TO_ROOM);
    int level = GET_MOB_LEVEL(targ);
    if(!IS_PC(targ))
	level += 20;
    cast_spell(SPELL_WIND_STORM, level, targ, "", SPELL_TYPE_SPELL,
	       FindChar(targ->fighting), 0);

    return (TRUE);
}

int earth_elemental(struct char_data* targ, struct char_data *ch,
		    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    if (type != occurCombat || !AWAKE(targ) || !targ->fighting)
	return (FALSE);

    if (GET_POS(targ)<POSITION_STANDING) {
	StandUp(targ);
	return (TRUE);
    }

    act("$n draws upon its abilities and unleashes an earthquake!",
	TRUE,targ,0,0,TO_ROOM);
    
    int level = GET_MOB_LEVEL(targ);
    if(!IS_PC(targ))
	level += 20;
    cast_spell(SPELL_EARTHQUAKE, level, targ, "", SPELL_TYPE_SPELL,
	       FindChar(targ->fighting), 0);

    return (TRUE);
}

int bounty_hunter(struct char_data* targ, struct char_data* ch,
		  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct descriptor_data *i;
    struct char_data *found;
    int level, my_lev = GET_MAX_LEVEL(targ);
  
    if(type != occurIdle || targ->fighting)
	return(FALSE);

    if(attack_convict(targ))	/* if we've found one */
    {
	if(targ->hunt_info)	/* cancel any in progress track */
	    ClearHunt(targ);
	return 1;
    }
  
    if (!targ->hunt_info)		/* if we don't have a target */
    {
	found = NULL;
	level = 0;
	
	EACH_DESCRIPTOR(iter, i)
	{
	    struct char_data*	ch = NULL;
	    
	    if(i->connected == CON_PLAYING && 
	       (ch = i->character) &&
	       IS_PC(ch) &&
	       (ch->flags & (PLR_PKILLER | PLR_THIEF)) &&
	       (GET_MAX_LEVEL(ch) <= my_lev))
	    {
		SetHunting(targ, ch); /* try to set them hunting */
		if(targ->hunt_info)
		{
		    act("You go in search of $N",
			TRUE, targ, NULL, ch, TO_CHAR);
		    act("$n gets a determined look on his face",
			TRUE, targ, NULL, ch, TO_ROOM);
		    break;
		}
	    }
	}
	END_ITER(iter);
	
	if(targ->hunt_info)
	    return TRUE;
    }
    else
    {
	/* check to make sure that the victim still has a pkill bit */
	if(!IS_SET(targ->hunt_info->victim->flags, PLR_PKILLER) &&
	   !IS_SET(targ->hunt_info->victim->flags, PLR_THIEF))
	{
	    act("You sense $N has changed their evil ways",
		TRUE, targ, NULL, targ->hunt_info->victim, TO_CHAR);
	    act("$n spits in disgust.",
		TRUE, targ, NULL, NULL, TO_ROOM);
	    ClearHunt(targ);
	}
    }

    return FALSE;
}

int liquid_proc(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    static int legal[]=
    { 1, 2, 3, 4, 5, 6, 7	/*dirs and enter*/,
      8				/*exits*/,
      16			/*score*/,
      38			/*help*/,
      39			/*who*/,
      42			/*stand*/,
      54			/*news*/,
      62			/*weather*/,
      69			/*save*/,
      76			/*time*/, 
      168			/*info*/,
      174			/*levels*/,
      199			/*brief*/,
      200			/*wizlist*/, 
      201			/*consider*/,
      212			/*credits*/,
      213			/*compact*/,
      215			/*deafen*/,
      236			/*attribute*/,
      237			/*world*/, 
      238			/*allspells*/,
      259			/*spells*/,
      320			/*commands*/, 
      337			/*display*/, 
      341			/*color*/,
      347			/*notell*/, 
      348			/*flags*/, 
      350			/*autoexit*/, 
      351			/*helptopics*/,
      400			/*motd*/, 
      404			/*page*/, 
      417			/*channels*/, 
      234			/*whozone*/,
      41			/*echo*/, 
      204			/*return*/, 
      15			/*look*/, 
      253			/*leech*/, 
      0};
    int *x;
    
    if(type != occurCommand)
	return FALSE;
    
    if(targ != ch)
    {				/* intercept others looking at the pool */
	if(cmd != 15 && cmd != 166) // not look or examine
	    return FALSE;
	
	if(targ != get_char_room_vis(ch, (char *) arg)) // not targeting pool
	    return FALSE;
	
	send_to_char("The pool seems almost alive as the murky liquid swirls about.\n\r", ch);
	act("$n looks curiously at $N.",TRUE,ch,0,targ,TO_ROOM);
	act("$n looks curiously at you.",TRUE,ch,0,targ,TO_VICT);
	return (TRUE);
    }

    if (!cmd)
	return (FALSE);

    for(x = legal ; *x ; ++x)
	if (*x == cmd) {
	    act("You notice some strange motions in $n...",
		TRUE,targ,0,0,TO_ROOM);
	    return (FALSE);
	}

    send_to_char("You can't do much of anything in this form.\n\r", targ);
    return (TRUE);
}

int cocoon_proc(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    static int legal[]=
    { 204			/*return*/,
      16			/*score*/,
      38			/*help*/, 
      39			/*who*/, 
      54			/*news*/,
      69			/*save*/, 
      76			/*time*/, 
      168			/*info*/, 
      174			/*levels*/,
      200			/*wizlist*/, 
      212			/*credits*/, 
      215			/*deafen*/, 
      236			/*attribute*/, 
      237			/*world*/, 
      238			/*allspells*/,
      259			/*spells*/, 
      320			/*commands*/, 
      341			/*color*/,
      347			/*notell*/, 
      348			/*flags*/, 
      351			/*helptopics*/,
      400			/*motd*/,
      404			/*page*/, 
      417			/*channels*/, 
      234			/*whozone*/,
      41			/*echo*/, 0};
    int *x;

    if(type == occurIdle)
    {
	use_hp(targ, -hit_gain(targ));
	use_mana(targ, -mana_gain(targ));
	use_move(targ, -move_gain(targ));
	send_to_char("You regenerate...\n\r", targ);
	return (TRUE);
    }	    
    if(type != occurCommand)
	return FALSE;
    
    if(targ != ch)
    {				/* intercept others looking at the pool */
	if(cmd != 15 && cmd != 166) // not look or examine
	    return FALSE;
	
	if(targ != get_char_room_vis(ch, (char *) arg)) // not targeting pool
	    return FALSE;
	
	send_to_char(
"The cocoon pulsates slowly and you see movement through its skin.\n\r", 
		     ch);
	act("$n examines $N.",TRUE,ch,0,targ,TO_ROOM);
	act("$n examines you closely.",TRUE,ch,0,targ,TO_VICT);
	return (TRUE);
    }

    if (!cmd)
	return (FALSE);

    for(x = legal ; *x ; ++x)
	if (*x == cmd) {
	    act("You notice some movement from within $n...",
		TRUE,targ,0,0,TO_ROOM);
	    return (FALSE);
	}

    send_to_char("You can't do much in this regenerative state.\n\r", targ);
    return (TRUE);
}

int mob_hero_ring(struct char_data* targ, struct char_data *ch,
		  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    int action=0;
    int rl,i;
    struct obj_data *ring, *obj;
    char buf[MAX_STRING_LENGTH];

    if(type != occurCommand || cmd != 98)
	return(FALSE);
    
    if( (rl=real_object(HERO_RING))==-1)
    {
	log("The Hero Ring is missing!");
	return(FALSE);
    }

    if(IS_NPC(ch))
	return(FALSE);
	
    if (is_top_hero(ch))
    {
	action=2;
	for(i=1;i<=obj_index[rl].number;i++)
	{
	    /* where is this ring? */
	    sprintf(buf, "%d.hero ring.", i); 
	    if((ring = get_obj(buf)) == NULL)
		/* there aren't as many hero rings in the game as we thought */
		break;
	    else if(ch == char_holding(ring))
		action=0;
	}
    }

    switch(action)
    {
    case 0:			/* default, not hero  */
	act("As you bow, $N smiles to you.",
	    TRUE,ch,0,targ,TO_CHAR);
	act("As $N bows, you smile to $M.",
	    TRUE,ch,0,targ,TO_CHAR);
	act("$N smiles as $n bows to $M.",
	    TRUE,ch,0,targ,TO_ROOM);
	sprintf(buf,"%s, I am looking for the hero of the land.",
		GET_REAL_NAME(targ));
	do_say(targ, buf, 0);
	do_say(targ, "Have you seen such a one?", 0);
	break;

    case 2:
	if(!(obj=make_object(rl,REAL)))
	    return(FALSE);
	act("As you bow, $N smiles and bestows upon you the $p.",
	    TRUE,ch,obj,targ,TO_CHAR);
	act("As $N bows, you smile and hand over the $p.",
	    TRUE,targ,obj,ch,TO_CHAR);
	act("As $n bows, $N smiles and hands the $p to $m.",
	    TRUE,ch,obj,targ,TO_ROOM);
	obj_to_char(obj,ch);
	break;
    }

    return(TRUE);
}

int herohunter_go(struct char_data *ch,int rnum)
{
    unsigned long rmflags;

    rmflags=RM_FLAGS(rnum);

    if(ch->in_room==rnum)
	return FALSE;
  
    if( IS_SET(rmflags,GOD_RM) || IS_SET(rmflags,IMMORT_RM) )
	return FALSE;
    else
    {
	act("The $n dematerializes.",FALSE,ch,NULL,NULL,TO_ROOM);
	char_from_room(ch);
	char_to_room(ch,rnum);
	act("The $n materializes in the room.",FALSE,ch,NULL,NULL,TO_ROOM);
	return TRUE;
    }
}

int herohunter_take(struct char_data *ch,
		    struct obj_data *obj, struct char_data *victim)
{
    if((!obj)||(!ch)||(!victim))
	return(FALSE);
  
    if (obj->carried_by)
	obj_from_char(obj);
    else if (obj->equipped_by)
	unequip_char(victim, obj->eq_pos);
    else if (obj->in_obj)
	obj_from_obj(obj);
    obj_to_char(obj, ch);
  
    return TRUE;
}


int herohunter(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    char buf[256];
    struct char_data *victim;
    int i;
    static int nr=-1;
    static int	howmanyrings=-1;
    struct obj_data	*ring=NULL;
    struct wraith_hunt {
	int	ringnumber;
	int	chances;
    } *wh;
    int	rnum;

    switch(type)
    {
    case occurDelete:
	if(sp->extra)
	{
	    void* ptr = (void*) sp->extra;
	    FREE(ptr);
	    sp->extra = 0;
	}
	break;
	
    case occurIdle:
	if(!IS_NPC(targ))
	    break;
	
	if(GET_POS(targ)<POSITION_STANDING)
	{
	    do_wake(targ,"",0);
	    do_stand(targ,"",0);
	    return(TRUE);
	}
        
	if (nr==-1)
	    nr=real_object(HERO_RING);
  
	/* does our ringwraith have his state info? */
	if (sp->extra==0) {	
	    CREATE(wh, struct wraith_hunt, 1);
	    sp->extra = (int) wh;
	    wh->ringnumber=0;
	} else
	    wh = (struct wraith_hunt*)sp->extra;
	/* yuck, talk to loki about the act_ptr */

	/* how many hero rings are in the game? */
	if ( (howmanyrings=obj_index[nr].number) <1) {
	    /* no hero rings available to search for */
	    wh->ringnumber=0;
	    wh->chances=0;
	    return(herohunter_go(targ,HEROHUNTER_HOME));
	}
    
	/* is he currently tracking a ring */
	if (!wh->ringnumber) {	
	    wh->chances=0;
	    wh->ringnumber = 0;
      
	    for(i=1;i<=howmanyrings;i++)
	    {
		/* where is this ring? */
		sprintf(buf, "%d.hero ring.", i); 
		if (NULL== (ring=get_obj_vis_world(targ, buf, NULL))) {
		    /* there aren't as many hero rings in the game as we thought */
		    return FALSE;
		} else {
		    if( (victim=char_holding(ring)) != NULL)
		    {
			if( is_top_hero( victim ) )
			{
			    /* dude carrying ring is a hero, so skip it */
			    ring=NULL;
			    continue;
			}
		    }
		    rnum = room_of_object(ring);
  
		    if (rnum != targ->in_room) 
		    {
			wh->ringnumber=i;
			return(herohunter_go(targ,rnum));
		    }
		}
	
		if(ring)
		{
		    /* if we got this far, then we have found a ring that needs
		     * to be collected!.
		     */
		    wh->ringnumber=i;
		    wh->chances=0;
		    break;
		}
	    }	
	}
    
	if( (wh->ringnumber) && (!ring) )
	{
	    sprintf(buf, "%d.hero ring.", wh->ringnumber); 
	    if (NULL== (ring=get_obj_vis_world(targ, buf, NULL))) {
		wh->ringnumber=0;
		return(herohunter_go(targ,HEROHUNTER_HOME));
	    }
	    victim=char_holding(ring);
	}
	else
	    return FALSE;

	if(victim)
	    if(is_top_hero(victim))
	    {
		wh->ringnumber=0;
		return FALSE;
	    }
    
	if( (rnum = room_of_object(ring)) !=targ->in_room)
	    return(herohunter_go(targ,rnum));
        
	/* the ring is in the same room! */
  
	if (victim) {
	    if (victim==targ) {
		obj_from_char(ring);
		extract_obj(ring);
		wh->ringnumber=0;
		act("$n grimaces happily.", FALSE, targ, NULL, victim, TO_ROOM);
	    } else {
		switch (wh->chances) {

		case 0:
		    do_wake(targ, GET_NAME(victim), 0);
		    if (!check_soundproof(targ))
		    {
			act("$n says '$N, give me the $p'.", FALSE, targ, ring, victim,
			    TO_VICT);
			act("$n says '$N, give me the $p'.", FALSE, targ, ring, victim,
			    TO_ROOM);
		    }
		    else 
		    {
			act("$n pokes you in the ribs.", FALSE, targ, NULL, victim,
			    TO_VICT);
			act("$n pokes $N in the ribs.", FALSE, targ, NULL, victim,
			    TO_ROOM);
		    }
		
		    wh->chances++;
		    return(TRUE);
		    break;

		case 1:
		    if (!IS_PC(victim)) {
			act("$N quickly surrenders the $p to $n.", FALSE, targ, ring,
			    victim,	TO_ROOM);
			return(herohunter_take(targ,ring,victim));
		    } else {
			if (!check_soundproof(targ))
			{
			    act("$n says '$N, give me the $p *NOW*'.", 
				FALSE, targ, ring, victim,
				TO_VICT);
			    act("$n says '$N, give me the $p *NOW*'.", 
				FALSE, targ, ring, victim,
				TO_ROOM);
			} else {
			    act("$n pokes $N in the ribs very painfully.", 
				FALSE, targ, NULL, victim, TO_ROOM);
			    act("$n pokes you in the ribs very painfully.", 
				FALSE, targ, NULL, victim, TO_VICT);
			}
			wh->chances++;
		    }
		    return(TRUE);
		    break;

		default:
		    act("Something powerful overwhelmes you...\n\r"
			"You surrender the $p to $n.", FALSE, targ, ring,
			victim,	TO_VICT);
		    act("$N quickly surrenders the $p to $n.", FALSE, targ, ring,
			victim,	TO_ROOM);
		    return(herohunter_take(targ,ring,victim));
		}
	    }
	} else if (ring->in_obj) {
	    /* the ring is in an object */
	    act("$n gets the $p from the $P.", FALSE, targ, ring, ring->in_obj,
		TO_ROOM);
	    obj_from_obj(ring);
	    obj_to_char(ring, targ);
	    return TRUE;
	} else if (ring->in_room != NOWHERE) {
	    obj_from_room(ring);
	    obj_to_char(ring, targ);
	    act("$n gets the $p.", FALSE, targ, ring, 0, TO_ROOM);
	    return TRUE;
	} else {
	    log("a Hero Ring was completely disconnected!?");
	    wh->ringnumber = 0;
	}
    }

    return FALSE;
}


int lag_monster(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{

    if(type == occurCommand && !IS_IMMORTAL(ch))
	WAIT_STATE(ch, 2 * PULSE_VIOLENCE);
    
    return(FALSE);
}

int sugar_plum(struct char_data* targ, struct char_data *ch,
	       OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct room_data*	rp;
    struct char_data*	bard;
    
    switch(type)
    {
    case occurEnter:
	if(!ch && (rp = real_roomp(targ->in_room)) != 0)
	    rp->light += 100;
	break;

    case occurLeft:
	if(!ch && (rp = real_roomp(targ->in_room)) != 0)
	    rp->light -= 100;
	break;

    case occurAbandon:
	sp->interest |= interestIdle;
	SET_BIT(targ->mob_act, ACT_IDLE);
	queue_mobile_activity(targ);
	break;
	
    case occurIdle:
	if(!IS_AFFECTED(targ, AFF_CHARM))
	{
	    act("$n feels lost and alone and goes home.",
		TRUE, targ, NULL, NULL, TO_ROOM);
	    send_to_char("Abandoned, you go home.\n", targ);
	    extract_char(targ);
	    return true;
	}
	else
	    sp->interest &= ~interestIdle;
	break;
    }

    return FALSE;
}

int punching_bag(struct char_data* targ, struct char_data *ch,
		 OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    char	buf[MAX_STRING_LENGTH];
    
    if(type == occurDamage)
    {
	switch(cmd)
	{
	case updateHP:	
	    snprintf(buf, sizeof(buf), "I used hp %d-%d/%d",
		     (int) arg, GET_HIT(targ), GET_MAX_HIT(targ));
	    break;
	case updateMana:
	    snprintf(buf, sizeof(buf), "I used mana %d-%d/%d",
		     (int) arg, GET_MANA(targ), GET_MAX_MANA(targ));
	    break;
	case updateMove:
	    snprintf(buf, sizeof(buf), "I used move %d-%d/%d",
		     (int) arg, GET_MOVE(targ), GET_MAX_MOVE(targ));
	    break;
	}

	do_say(targ, buf, 0);
    }
    
    return FALSE;
}

int pawn_owner (char_data* owner, char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    obj_data *obj;
    int cost, discount, vone, vtwo;
    char argm[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];

    if (type != occurCommand || (cmd != 56) && (cmd != 57) && (cmd != 58))
	return(FALSE);

    if(!(CAN_SEE(owner, ch)))
    {
	do_say(owner, "I don't trade with someone I can't see!", 17);
	return(TRUE);
    };

    switch(cmd)
    {
    case 56:
	sprintf(buf, "%s Sorry bud, I only BUY stuff!!", GET_REAL_NAME(ch));
	do_tell(owner, buf, 19);
	break;

    case 58:
	only_argument((char *) arg, argm);
	if(!(*argm))	
	{
	    sprintf(buf, "%s What do you want to value??", GET_REAL_NAME(ch));
	    do_tell(owner, buf, 19);
	    return TRUE;
	}
  
	if (!( obj = get_obj_in_list_vis(ch, argm ,ch->carrying)))
	{
	    sprintf(buf, "%s You are not carrying that item!",
		    GET_REAL_NAME(ch));
	    do_tell(owner, buf, 19);
	    return TRUE;
	}
  
	if (IS_OBJ_STAT(obj, ITEM_NODROP)) 
	{
	    send_to_char("You can't let go of it, it must be CURSED!\n\r", ch);
	    return TRUE;
	}

	if (obj->contains)
	{
	    sprintf(buf,
		    "%s Perhaps you would like to empty it before selling it?",
		    GET_REAL_NAME(ch));
	    do_tell(owner, buf, 19);
	    return TRUE;
	}

	cost = obj->cost;
	vone = (int)(cost * 0.15);
	vtwo = (int)(cost * 0.31);

	if(vtwo > 100000)
	    vtwo = 100000;	/* max of 100k for any single item */

	/* stop people from selling scrolls they create for too much */
	if(obj->type_flag == ITEM_SCROLL) 
	{
	    vone = 1;
	    vtwo = 50;
	}

	sprintf(buf, "%s I value this item at %d to %d coins.",
		GET_REAL_NAME(ch), vone, vtwo);
	do_tell(owner, buf, 19);
	break;
	
    case 57:
	only_argument((char *) arg, argm);
  
	if(!(*argm))	
	{
	    sprintf(buf, "%s What do you want to pawn??", GET_REAL_NAME(ch));
	    do_tell(owner, buf, 19);
	    return TRUE;
	}
  
	if (!( obj = get_obj_in_list_vis(ch, argm, ch->carrying))) 
	{
	    sprintf(buf, "%s You are not carrying that item!",
		    GET_REAL_NAME(ch));
	    do_tell(owner, buf, 19);
	    return TRUE;
	}
  
	if (IS_OBJ_STAT(obj, ITEM_NODROP)) 
	{
	    send_to_char("You can't let go of it, it must be CURSED!\n\r", ch);
	    return TRUE;
	}

	if (obj->contains)
	{
	    sprintf(buf,
		    "%s Perhaps you would like to empty it before selling it?",
		    GET_REAL_NAME(ch));
	    do_tell(owner, buf, 19);
	    return TRUE;
	}

	if (GET_GOLD(ch)>2000000) 
	{
	    sprintf(buf, "%s My, your pouch is full.  Visit a bank!",
		    GET_REAL_NAME(ch));
	    do_tell(owner, buf, 19);
	    return TRUE;
	}

	cost = obj->cost;
	discount = 7 + number(7,24);
	cost = cost * discount / 100;
	if(obj->type_flag == ITEM_SCROLL)
	    cost = number(1, 50);

	if(cost > 100000)
	    cost = 100000;

	sprintf(buf, "$N gives you %d coins for $p.", cost);
	act(buf, FALSE, ch, obj, owner, TO_CHAR);
	act("$n pawns $p.", FALSE, ch, obj, 0, TO_ROOM);

	GET_GOLD(ch) += cost;
	PAWN_SHOP += cost;	/* keep track of all this money,
				   make sure nothing goes out of control */ 
	obj_from_char(obj);
	if (obj == NULL) 
	{
	    send_to_char("As far as I am concerned, you are out..\n\r", ch);
	    return TRUE;
	}

	extract_obj(obj);
	break;
    }
    
    return TRUE;
}

int SpellCost(struct char_data* ch, spell_info* spell)
{
    int i;
    int cost = 100;
    int mask;

    for(i = 0, mask = 1 ; i <= MAX_LEVEL_IND ; ++i, mask <<= 1)
	if(HasClass(ch, mask) &&
	   spell->min_level[i] &&
	   (GET_LEVEL(ch, i) >= spell->min_level[i]) &&
	   (cost > spell->min_level[i]))
	{
	    cost = spell->min_level[i];
	}

    return cost * cost * 500;
}

int caster_for_hire(struct char_data* targ, struct char_data *ch,
		    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    spell_info*		info;
    int			cost;
    char*		ptr = (char*) arg;
    char		buf[256];

    /* make sure we're doing a buy, we don't do anything else */
    if(type != occurCommand || cmd != 56)
	return FALSE;

    /* skip the spaces */
    while(isspace(*ptr))
	ptr++;
	
    /* see if we can do this one */
    if((info = locate_spell(ptr, false)) == NULL ||
       !CanLearn(targ, info))
    {
	do_say(targ, "I'm afraid I've never heard of that one.", 0);
	return TRUE;
    }

    /* figure out how much to charge */
    if((cost = SpellCost(targ, info)) > GET_GOLD(ch))
    {
	do_say(targ, "You can't afford it!", 0);
	return TRUE;
    }

    /* enough mana? */
    if(info->min_usesmana > GET_MANA(targ))
    {
	do_say(targ, "I'm a little tired right now, try again later.", 0);
	do_sleep(targ, "", 0);
	return TRUE;
    }

    /* see if we should cast it on the loser */
    if(IS_SET(info->targets, TAR_SELF_ONLY) ||
       !IS_SET(info->targets, TAR_CHAR_ROOM))
    {
	do_say(targ, "I can't cast that on you.", 0);
	return TRUE;
    }

    if(IS_SET(info->targets, TAR_VIOLENT))
    {
	do_say(targ, "Attacking you after taking your money would be rude.", 
	       0);
	return TRUE;
    }

    /* visible? */
    if(!CAN_SEE(targ, ch))
    {
	do_say(targ, "I would, but I can't see you.", 0);
	return TRUE;
    }

    /* pay for it */
    GET_GOLD(ch) -= cost;

    /* last but not least, cast it */
    sprintf(buf, " '%s' #c%ld", info->name, ch->Ident());
    do_cast(targ, buf, 0);

    return TRUE;
}

int death_knell(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    switch(type)
    {
    case occurDeath:
	act(ss_data((sstring_t*) sp->extra),
	    FALSE, targ, NULL, ch, TO_WORLD | ACT_TO_ROOM | ACT_TO_CHAR);
	break;

    case occurDelete:
	if(sp->extra)
	    ss_free((sstring_t*) sp->extra);
	sp->extra = 0;
	break;

    case occurInit:
    {
	char* p = (char*) arg;
	while(isspace(*p))
	    p++;
	if(*p)
	    sp->extra = (long) ss_make(p);
	else
	    sp->extra = (long) ss_make(
		"$n screams 'I have been slain by $N, the vilainous cur!'"
		);
	break;
    }
    }

    return false;
}

