/*
  Various utilities for handling traps
  * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/09 16:38:34 $
*  $Revision: 1.32 $
*/

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "spells.h"
#include "trap.h"
#include "comm.h"
#include "db.h"
#include "constants.h"
#include "multiclass.h"
#include "utility.h"
#include "fight.h"
#include "spell_util.h"
#include "opinion.h"
#include "handler.h"
#include "act.h"
#include "recept.h"
#include "magicutils.h"
#include "race.h"
#include "utils.h"
#include "vnum.h"
#include "util_num.h"

/* forward declarations */
bool TriggerTrap( char_data *ch, obj_data *i);

/*   FIXME: unused function
void do_settrap( char_data *, char *, int ) {

     parse for directions 

     trap that affects all directions is an AE trap 

     parse for type       
     parse for level      

}
*/

bool CheckForMoveTrap(char_data *ch, int dir) {
    room_data* rp = real_roomp(ch->in_room);
    if (!rp)
        return false;
// no movement traps in civilised rooms.
    if(IS_SET(rp->room_flags, CIVILIZED))
        return false;

    OBJ_IN_GDLIST(i, rp->contents) {
        if ((ITEM_TYPE(i) == ITEM_TRAP) &&
                (IS_SET(GET_TRAP_EFF(i),TRAP_EFF_MOVE)) &&
                (GET_TRAP_CHARGES(i) > 0))
            if (IS_SET(GET_TRAP_EFF(i), TrapDir[dir]))
                return TriggerTrap(ch, i);
    } END;

    return false;
}

bool CheckForInsideTrap(char_data *ch, obj_data *i) {
    OBJ_IN_GDLIST(t, i->contains) {
        if ((ITEM_TYPE(t) == ITEM_TRAP) &&
                 (IS_SET(GET_TRAP_EFF(t),TRAP_EFF_OBJECT)) &&
                 (GET_TRAP_CHARGES(t) > 0)) {
            return TriggerTrap(ch, t);
        }
    } END;

    return false;
}

bool CheckForAnyTrap(char_data *ch, obj_data *i) {
    if ((ITEM_TYPE(i) == ITEM_TRAP) &&
            (GET_TRAP_CHARGES(i) > 0))
        return TriggerTrap(ch, i);

    return false;
}



bool CheckForGetTrap(char_data *ch, obj_data *i) {
    if ((ITEM_TYPE(i) == ITEM_TRAP) &&
            (IS_SET(GET_TRAP_EFF(i),TRAP_EFF_OBJECT)) &&
            (GET_TRAP_CHARGES(i) > 0)) {
        return TriggerTrap(ch, i);
    }
    return false;
}



bool TriggerTrap( char_data *ch, obj_data *i) {
    int adj, fireperc, roll;

    if (ITEM_TYPE(i) == ITEM_TRAP) {
        if (i->value[TRAP_CHARGES]) {
            adj = GET_TRAP_LEV(i) - GET_MAX_LEVEL(ch);
            adj -= dex_app[GET_DEX(ch)].reaction * 5;
            fireperc = 95 + adj;
            roll = number(1,100);
            if (roll < fireperc) {   /* trap is sprung */
                act("You hear a strange noise...", true, ch, 0, 0, TO_ROOM);
                act("You hear a strange noise...", true, ch, 0, 0, TO_CHAR);
                GET_TRAP_CHARGES(i) -= 1;
                if (IS_SET(GET_TRAP_EFF(i),TRAP_EFF_ROOM)) {
                    CHAR_IN_GDLIST(v, real_roomp(ch->in_room)->people) {
                        FindTrapDamage(v,i);
                    } END;
                } else {
                    FindTrapDamage(ch,i);
                }
                return true;
            }
        }
    }
    return false;
}

void FindTrapDamage( char_data *v, obj_data *i) {
    /*
       trap types < 0 are special
    */

    if (GET_TRAP_DAM_TYPE(i) >= 0) {
        TrapDamage(v,GET_TRAP_DAM_TYPE(i),3*GET_TRAP_LEV(i),i);
    } else {
        TrapDamage(v, GET_TRAP_DAM_TYPE(i), 0,i);
    }

}

void TrapDamage(char_data *v, int damtype, int amnt, obj_data *t) {
    room_data* rp;
    amnt = SkipImmortals(v, NULL, amnt);
    rp = real_roomp(v->in_room);
    if(rp && IS_SET(rp->room_flags, PEACEFUL))
        amnt=0;
    if (amnt == 0) {
        return;
    }
    if(rp && IS_SET(rp->room_flags, CIVILIZED))
        print_log("Trap firing in civilised room %ld.",v->in_room);

    if (IS_AFFECTED(v, AFF_SANCTUARY))
        amnt = max((int)(amnt/2), 0); /* Max 1/2 damage when sanct'd */

    amnt = PreProcDam(v, damtype, amnt);

    if (saves_spell(v, SAVING_PETRI, 0))
        amnt = max((int)(amnt/2),0);

    DamageStuff(v, damtype, amnt);

    amnt=max(amnt,0);

    use_hp(v, amnt);

    update_pos(v);

    TrapDam(v, damtype, amnt, t);

    InformMess(v);
    if (GET_POS(v) == POSITION_DEAD)
    {
        if (!IS_NPC(v))
	{
	    rp = real_roomp(v->in_room);
	    if(0 != rp)
	    {
                print_log("%s killed by a trap at %s",
                          GET_NAME(v).c_str(),
			  rp->name.c_str());
	    }
        }

        die(v);
    }
}

void TrapDam(char_data *v, int damtype, int amnt, obj_data *t) {

    char desc[20];
    char buf[132];

    /* easier than dealing with message(ug) */
    switch(damtype) {
    case TRAP_DAM_PIERCE:
        strncpy(desc,"pierced",sizeof(desc));
        break;
    case TRAP_DAM_SLASH:
        strncpy(desc,"sliced",sizeof(desc));
        break;
    case TRAP_DAM_BLUNT:
        strncpy(desc,"pounded",sizeof(desc));
        break;
    case TRAP_DAM_FIRE:
        strncpy(desc,"seared",sizeof(desc));
        break;
    case TRAP_DAM_COLD:
        strncpy(desc, "frozen",sizeof(desc));
        break;
    case TRAP_DAM_ACID:
        strncpy(desc, "corroded",sizeof(desc));
        break;
    case TRAP_DAM_ENERGY:
        strncpy(desc, "blasted",sizeof(desc));
        break;
    case TRAP_DAM_SLEEP:
        strncpy(desc, "knocked out",sizeof(desc));
        break;
    case TRAP_DAM_TELEPORT:
        strncpy(desc, "transported",sizeof(desc));
        break;
    default:
        strncpy(desc, "blown away",sizeof(desc));
        break;
    }

    if ((damtype != TRAP_DAM_TELEPORT)   &&
            (damtype != TRAP_DAM_SLEEP)) {
        if (amnt > 0) {
            snprintf(buf, sizeof(buf), "$n is %s by $p!", desc);
            act(buf,true,v,t,0,TO_ROOM);
            snprintf(buf, sizeof(buf), "You are %s by $p!", desc);
            act(buf,true,v,t,0,TO_CHAR);
        } else {
            snprintf(buf, sizeof(buf), "$n is almost %s by $p!", desc);
            act(buf,true,v,t,0,TO_ROOM);
            snprintf(buf, sizeof(buf), "You are almost %s by $p!", desc);
            act(buf,true,v,t,0,TO_CHAR);
        }
    }

    if (damtype == TRAP_DAM_TELEPORT) {
        TrapTeleport(v);
    } else if (damtype == TRAP_DAM_SLEEP) {
        TrapSleep(v);
    }

}


void TrapTeleport(char_data *v) {
    int to_room;

    if (saves_spell(v,SAVING_SPELL, 0)) {
        send_to_char("You feel strange, but the effect fades.\n\r",v);
        return;
    }

    do {
        to_room = number(0, top_of_world);
    } while (IS_SET(real_roomp(to_room)->room_flags, NO_TRAVEL_IN));

    act("$n slowly fade out of existence.", false, v,0,0,TO_ROOM);
    char_from_room(v);
    char_to_room(v, to_room);
    act("$n slowly fade in to existence.", false, v,0,0,TO_ROOM);

    do_look(v, "", 0);

    if (IS_SET(real_roomp(to_room)->room_flags, DEATH) &&
            !IS_IMMORTAL(v)) {
        do_death_trap(v);
    }
}

void TrapSleep(char_data *v) {
    if ( !saves_spell(v, SAVING_SPELL, IMM_SLEEP) )  {
        MakeAffect(NULL, v, SPELL_TYPE_POTION,
                   SPELL_SLEEP, 12, 0,
                   APPLY_NONE, 0, AFF_SLEEP,
                   APPLY_LAST);

        if (GET_POS(v)>POSITION_SLEEPING)    {
            act("You feel very sleepy ..... zzzzzz",false,v,0,0,TO_CHAR);
            act("$n goes to sleep.",true,v,0,0,TO_ROOM);
            SET_POS(v, POSITION_SLEEPING);
        }
    } else {
        send_to_char("You feel sleepy,but you recover\n\r",v);
    }

}


void InformMess( char_data *v) {

    switch (GET_POS(v)) {
    case POSITION_MORTALLYW:
        act("$n is mortally wounded.",
            true, v, 0, 0, TO_ROOM);
        act("You are mortally wounded.",
            false, v, 0, 0, TO_CHAR);
        break;
    case POSITION_INCAP:
        act("$n is incapacitated.",
            true, v, 0, 0, TO_ROOM);
        act("You are incapacitated.",
            false, v, 0, 0, TO_CHAR);
        break;
    case POSITION_STUNNED:
        act("$n is stunned.",
            true, v, 0, 0, TO_ROOM);
        act("You're stunned.",
            false, v, 0, 0, TO_CHAR);
        break;
    case POSITION_DEAD:
        act("$n is dead! R.I.P.", true, v, 0, 0, TO_ROOM);
        act("You are dead!  Sorry...", false, v, 0, 0, TO_CHAR);
        break;
    default:  /* >= POSITION SLEEPING */
        break;
    }
}

void do_death_trap(char_data* v) {
    char_data* tmp;

    print_log("%s hit a death trap: %ld", GET_NAME(v).c_str(), v->in_room);

    if((tmp = FindChar(v->mounted_on)) != 0) {
        v->mounted_on = 0;
        tmp->ridden_by = 0;
        do_death_trap(tmp);
    }
    if((tmp = FindChar(v->ridden_by)) != 0) {
        v->ridden_by = 0;
        tmp->mounted_on = 0;
        do_death_trap(tmp);
    }

    death_cry(v);
    if (IS_SET(v->mob_act, ACT_POLYSELF)) {
        /*
         *   take char from storage, to room
         */
        tmp = pop_character(v);
        char_from_room(tmp);
        char_to_room(tmp, v->in_room);
        SwitchStuff(v, tmp);
        extract_char(v);
        v = tmp;
    }

    StuffToRoom(v, v->in_room);

    char_from_room(v);

    send_to_char("You bite the big one in a DT!\n\r", v);
    char_to_room(v, ROOM_PORTAL);

    OfferChar(v, AUTO_RENT);
    SaveChar(v, AUTO_RENT);
}





