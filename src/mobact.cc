/* ************************************************************************
 *  file: mobact.c , mobile action module.                 part of dikumud *
 *  usage: procedures generating 'intelligent' behavior in the mobiles.    *
 *  copyright (c) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/04/24 10:21:12 $
*  $Revision: 1.56 $
 ************************************************************************* */

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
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
#include "ringlog.h"
#include "race.h"
#include "util_mem.h"
#include "utils.h"
#include "occur.h"
#include "vnum.h"
#include "util_num.h"

/* forward declarations */
bool AssistFriend( char_data *ch);
bool MobFriend( char_data *ch, char_data *f);
bool mobile_sounds(char_data* ch);

char_data *aggro_scan(char_data *mob, int range, int cnd, int *tdr) {
    int i, r, rm = mob->in_room;

    for (i=0;i<6;i++) {
        r = 0;
        rm = mob->in_room;
        while (r<range) {
            if (clearpath(mob, rm,i)) {
                rm = real_roomp(rm)->dir_option[i]->to_room;
                r++;
                CHAR_IN_GDLIST(spud, real_roomp(rm)->people) {
                    if(CAN_SEE(mob, spud) &&
                            !IS_MOB(spud) &&
                            !IS_GOD(spud) &&
                            (!IS_SET(mob->mob_act, ACT_STAY_ZONE) ||
                             real_roomp(rm)->zone ==
                             real_roomp(mob->in_room)->zone)) {
                        *tdr = i;
                        if (cnd==0)
                            return spud;
                    }
		} END;
            } else {
                r = range + 1;
            }
        }
    }
    return NULL;
}

bool mobile_guardian(char_data *ch) {
    char_data *targ = 0;
    int i;

    if (ch->in_room > -1) {
        if ((!ch->master) || (!IS_AFFECTED(ch, AFF_CHARM)))
            return false;
        char_data* master = FindChar(ch->master);
        if (master->fighting) {
            for(i=0; i<10 ;i++) {
                if((targ = FindAnAttacker(master)))
                    break;
            }

            if(!targ)
                return false;

            if (!SameRace(targ, ch)) {
                if (IsHumanoid(ch)) {
                    act("$n screams 'I must protect my master!'",
                        false, ch, 0, 0, TO_ROOM);
                } else {
                    act("$n growls angrily!",
                        false, ch, 0, 0, TO_ROOM);
                }
                if ((CAN_SEE(ch, targ)) && (ch->in_room == master->in_room)) {
                    hit(ch, targ,0);
                    return true;
                }
            }
        }
    }

    return false;
}

bool mobile_wander(char_data *ch) {
    int	door = 0;
    room_direction_data	*exitp = 0;
    room_data*	rp = 0;
    room_data*	dst;

    if(GET_POS(ch) != POSITION_STANDING ||
            (door = number(0, 15)) > 5 ||
            (rp = real_roomp(ch->in_room)) == NULL ||
            (exitp = EXIT(rp, door)) == NULL ||
            !exit_ok(exitp, &dst) ||
            IS_SET(dst->room_flags, NO_MOB) ||
            IS_SET(dst->room_flags, DEATH) ||
            (IS_SET(ch->mob_act, ACT_STAY_ZONE) &&
             (rp->zone != real_roomp(ch->in_room)->zone)))
        return false;

    if (IsHumanoid(ch) ? CAN_GO_HUMAN(rp, door) : CAN_GO(rp, door)) {
        if (ch->last_direction == door) {
            ch->last_direction = -1;
        } else {
            ch->last_direction = door;
            go_direction(ch, door, 0);
            return true;
        }
    }

    return false;
}

void FoundHated (char_data *ch, char_data *targ) {
    if (check_peaceful(ch, "This room is too peaceful to fight in.\n\r")) {
        return;
    }

    if (IsHumanoid(ch)) {
        act ("You see $N and fumes with rage...",true,ch,0,targ,TO_CHAR);
        act ("$n sees $N and fumes with rage...",true,ch,0,targ,TO_NOTVICT);
        act ("$n sees you and fumes with rage...",true,ch,0,targ,TO_VICT);
    } else {
        act ("You growl ferociously at $N...",true,ch,0,targ,TO_CHAR);
        act ("$n growls ferociously at $N...",true,ch,0,targ,TO_NOTVICT);
        act ("$n growls ferociously at you...",true,ch,0,targ,TO_VICT);
    }

    hit (ch, targ, 0);
}

bool MobHunt(char_data *ch) {
    int res, dest;
    char_data* vict;

    if(IS_PC(ch))
        return false;

    if(!ch->hunt_info)
        return false;

    if(ch->persist<=0) {
        ClearHunt(ch);
        return false;
    }

    ch->persist -= 1;
    vict = FindChar(ch->hunt_info->victim);
    dest = ch->hunt_info->dest;

    if((res = track(ch)) != -1) {
        go_direction(ch, res, 1);
        if(vict) {
            if(vict->in_room == ch->in_room) {
                if(Hates(ch, vict))
                    FoundHated (ch, vict);
                ClearHunt(ch);
            }
        } else if(dest == ch->in_room) {
            ClearHunt(ch);
        }
        return true;
    }
    return false;
}

bool MobScavenge(char_data *ch) {
    room_data* rp = real_roomp(ch->in_room);

    if(!rp->contents.empty() && !number(0,5)) {
        int max = 1;
        obj_data *best_obj = 0;

        OBJ_IN_GDLIST(obj, rp->contents) {
            if (CAN_GET_OBJ(ch, obj)) {
                if (obj->cost > max) {
                    best_obj = obj;
                    max = best_obj->cost;
                }
            }
	} END;

        if (best_obj) {
            if (CheckForAnyTrap(ch, best_obj))
                return true;

            obj_from_room(best_obj);
            obj_to_char(best_obj, ch);
            act("$n gets $p.",false,ch,best_obj,0,TO_ROOM);
            if((!CAN_WEAR(best_obj, WEAR_ONHAND)) && (can_wear_test(ch,best_obj)))
                do_wear(ch,fname(OBJ_NAME(best_obj)), cmd_fake); /*** wear item ***/
            return true;
        }
    }
    return false;
}

void do_attack(char_data* ch, char_data* vict) {
    if(!OccurToMob(ch, vict, occurFume, cmd_fake, NULL))
        hit(ch, vict, 0);
}

bool mobile_activity(char_data *ch) {
    char_data *tmp_ch = 0;

    // has the mob croaked already and it got missed?
    if(!FindLiveChar(ch->Ident())) {
        print_log("mobile_activity: %s says, \"But I'm dead!\"",
                  GET_NAME(ch).c_str());
        return false;
    }

    /* polies don't do auto actions */
    if(IS_SET(ch->mob_act, ACT_POLYSELF))
        return false;

    if(IS_PC(ch)) {
        print_log("mobile_activity: %s is a pc!", GET_NAME(ch).c_str());
        return false;
    }

    if (ch->in_room == -1)
    {
        print_log("mobile_activity: %s says, \"But I'm dead??\"",
                  GET_NAME(ch).c_str());
        return false;
    }

    /* some status checking for errors */
    if(!real_roomp(ch->in_room)) {
        print_log("Room %ld nonexistent: moving %s to RECALL",
                  ch->in_room, GET_NAME(ch).c_str());
        char_from_room(ch);
        char_to_room(ch, ROOM_RECALL);
    }

    /* bound mobs are unable to do specials */
    if (ch->binded_by)
        return true;

    /* neither do lurkers */
    if(IS_SET(ch->mob_act, ACT_LURKER))
        return true;

    if(MobHunt(ch))
        return true;

    /* check to see if the monster is possessed */
    ring_log(0, "Doing mob actions: %s\n", GET_NAME(ch).c_str());

    /* if we're already fighting or sleeping don't do any of this stuff */
    if(ch->fighting)
        return true;

    if(OccurToMob(ch, NULL, occurIdle, cmd_fake, NULL))
        return true;

    if(!AWAKE(ch))
        return true;

    if(AssistFriend(ch))
        return true;

    if (IS_SET(ch->mob_act, ACT_SCAVENGER) && MobScavenge(ch))
        return true;

    if (!IS_SET(ch->mob_act, ACT_SENTINEL) && mobile_wander(ch))
        return true;

    if ((GET_HIT(ch) < (GET_MAX_HIT(ch)/2)) &&
            IS_SET(ch->mob_act, ACT_AFRAID) &&
            ((tmp_ch = FindAFearee(ch)) != NULL)) {
        do_flee(ch, "", cmd_fake);
        return true;
    }

    if (IS_SET(ch->mob_act, ACT_HATEFUL) && (tmp_ch = FindAHatee(ch))) {
        FoundHated (ch, tmp_ch);
        return true;
    }

    if (IS_SET(ch->mob_act, ACT_AFRAID) &&
            (tmp_ch = FindAFearee(ch))!= NULL) {
        do_flee(ch, "", cmd_fake);
        return true;
    }

    if (IS_SET(ch->mob_act, ACT_AGGRESSIVE) ||
            IS_SET(ch->mob_act, ACT_META_AGG)) {
        tmp_ch = FindVictim(ch, IS_SET(ch->mob_act, ACT_META_AGG));
        if (tmp_ch) {
            if (check_peaceful(ch,
                               "You can't seem to exercise your violent tendencies.\n\r")) {
                act("$n growls impotently", true, ch, 0, 0, TO_ROOM);
                return true;
            }

            /* check to see if the player is aggressive */
            if(IS_SET(tmp_ch->flags, PLR_AGGR) &&
                    (!tmp_ch->fighting) &&
                    CAN_SEE(tmp_ch, ch)) {
                act("$n fumes with rage and attacks $N for no reason!",
                    true,tmp_ch,0,ch,TO_ROOM);
                act("You fume with rage and heroically attack $N!",
                    false,tmp_ch,0,ch,TO_CHAR);
                hit(tmp_ch, ch, 0);
                return true;
            }

            do_attack(ch, tmp_ch);
            return true;
        }
    }

    if (IS_SET(ch->mob_act, ACT_GUARDIAN) && mobile_guardian(ch))
        return true;
    return true;
}



bool SameRace( char_data *ch1, char_data *ch2) {
    if ((!ch1) || (!ch2))
        return false;

    if (ch1 == ch2)
        return true;

    if (IS_NPC(ch1) && IS_NPC(ch2) && ch1->nr == ch2->nr)
        return true;

    if (in_group(ch1,ch2))
        return true;

    if (GET_RACE(ch1) == GET_RACE(ch2)) {
        return true;
    }

    return false;
}

bool AssistFriend( char_data *ch) {
    char_data *damsel, *targ;
    room_data* rp;

    damsel = 0;
    targ = 0;

    if(!(rp = real_roomp(ch->in_room))) {
        char_to_room(ch, ROOM_VOID);
        return false;
    }

    /* if we're the only one in the room, don't bother */
    if(rp->mob_count <= 1)
        return false;

    /* if we're blind, don't bother */
    if(IS_AFFECTED(ch, AFF_BLIND))
        return false;

    if (check_peaceful(ch, ""))
        return false;

    /* wimps don't assist */
    if(IS_SET(ch->mob_act, ACT_WIMPY))
        return false;

    /*
       find the people who are fighting
       */

    CHAR_IN_GDLIST(tmp_ch, rp->people) {
        char_data*	race = NULL;

        if(tmp_ch->fighting && CAN_SEE(ch, tmp_ch)) {
            if(tmp_ch->nr == ch->nr) {
                damsel = tmp_ch;
                break;
            } else if(MobFriend(tmp_ch, ch))
                race = tmp_ch;
        }

        if(!damsel)
            damsel = race;
    } END;

    if (damsel) {
        /*
           check if the people in the room are fighting.
           */
        targ = FindAnAttacker(damsel);
        if (targ && targ->fighting && (targ->in_room == ch->in_room)) {
            if (!IS_AFFECTED(ch, AFF_CHARM) || ch->master != targ->Ident()) {
                hit(ch, targ, 0);
                return true;
            }
        }
    }
    return false;
}

obj_data* FindABetterWeapon(char_data *mob, obj_data* best, obj_data* obj) {
    if(!best || !IS_WEAPON(best))
        return obj;

    if(!obj || !IS_WEAPON(obj))
        return best;

    return GetDamage(best, mob) >= GetDamage(obj, mob) ? best : obj;
}

obj_data* FindABetterWeapon(char_data *mob, obj_data* best, GDLIST& list) {
    int		dam = best ? GetDamage(best, mob) : 0;

    OBJ_IN_GDLIST(obj, list) {
        if(IS_WEAPON(obj)) {
            int		t = GetDamage(obj, mob);

            if(!best || (t > dam)) {
                best = obj;
                dam = t;
            }
        }
    } END;

    return best;
}

void FindABetterWeapon(char_data *mob) {
    obj_data *best;
    obj_data *item;
    /*
      pick up and wield weapons
      Similar code for armor, etc.
    */

    /* check whether this mob can wield */
    if (!HasHands(mob))
        return;

    if (!real_roomp(mob->in_room))
        return;

    /* check room */
    best = FindABetterWeapon(mob, NULL, real_roomp(mob->in_room)->contents);

    /* check inv */
    best = FindABetterWeapon(mob, best, mob->carrying);

    /* check current weapon */
    best = FindABetterWeapon(mob, best, FindObject(mob->equipment[WEAR_ONHAND]));
    // direct pass OK, FindABetterWeapon understands NULL.

    if(!best)
        return;

    if (GetHandDamage(mob) > GetDamage(best, mob)) {
        if ((item=FindObject(mob->equipment[WEAR_ONHAND]))) {
            do_remove(mob, OBJ_NAME(item), cmd_fake);
        }
    } else {
        /*
          out with the old, in with the new
        */
        if (best->carried_by == mob->Ident()) {
            if ((item=FindObject(mob->equipment[WEAR_ONHAND]))) {
                do_remove(mob, OBJ_NAME(item), cmd_fake);
            }
            do_wield(mob, OBJ_NAME(best), cmd_fake);
        } else if (best->equipped_by == mob->Ident()) {
            /* do nothing */
            return;
        } else {
            do_get(mob, OBJ_NAME(best), cmd_fake);
        }
    }
}

/*
  check to see if a mob is a friend

*/


bool MobFriend( char_data *ch, char_data *f) {
    if(ch->master == f->Ident())
        return true;

    if (SameRace(ch, f)) {
        if (IS_GOOD(ch)) {
            return IS_GOOD(f);
        } else if (IS_NPC(f))
            return true;
    }
    return false;
}

bool mobile_sounds(char_data* ch) {
    char buf[256];

    if(ch->sounds && !IS_PC(ch) && (number(0, 5) == 0)) {
        if (ch->default_pos > POSITION_SLEEPING) {
            if (GET_POS(ch) > POSITION_SLEEPING)
                MakeNoise(ch->in_room, ch->sounds, ch->distant_snds);
            else if (GET_POS(ch) == POSITION_SLEEPING) {
                /*
                 * snore
                 */
                snprintf(buf, sizeof(buf),
                         "%s snores loudly.\n\r", GET_NAME(ch).c_str());
                MakeNoise(ch->in_room, buf,
                          "You hear a loud snore nearby.\n\r");
            }
        } else if (GET_POS(ch) == ch->default_pos) {
            /*
             * Make the sound
             */
            MakeNoise(ch->in_room, ch->sounds, ch->distant_snds);
        }

        return true;
    }

    return false;
}

bool go_direction(char_data *ch, int dir, int tracking) {
    room_data *rp = real_roomp(ch->in_room);
    room_data *new_room;

    if (ch->fighting)
        return false;
    if (!IS_PC(ch)) {
        new_room=real_roomp(rp->dir_option[dir]->to_room);
        if(!tracking) {
            if(IS_SET(new_room->room_flags, NO_MOB))
                return false;
        }
        if(IS_SET(ch->mob_act, ACT_STAY_ZONE) &&
                new_room->zone != rp->zone)
            return false;
    }
    if (!IS_SET(EXIT(rp,dir)->exit_info, EX_CLOSED)) {
        do_move(ch, "", static_cast<CmdType>(dir+1));
        return true;
    } else if ( IsHumanoid(ch) && !IS_SET(EXIT(rp,dir)->exit_info, EX_LOCKED) ) {
        open_door(ch, dir);
        return true;
    }
    return false;
}
