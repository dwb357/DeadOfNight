/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 16:38:40 $
*  $Revision: 1.71 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include <cctype>

#include "structs.h"
#include "config.h"
#include "race.h"
#include "spells.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "interp.h"
#include "fight.h"
#include "utility.h"
#include "constants.h"
#include "multiclass.h"
#include "skills.h"
#include "parse.h"
#include "spell_util.h"
#include "act.h"
#include "magicutils.h"
#include "spelltab.h"
#include "newsaves.h"
#include "spell_proc.h"
#include "trap.h"
#include "util_str.h"
#include "find.h"
#include "track.h"
#include "vnum.h"
#include "opinion.h"
#include "multiclass.h"
#include "utils.h"
#include "occur.h"
#include "craft.h"
#include "util_num.h"

/*** forward declarations ***/
/*** support routines ***/
/*** skill procs ***/
void do_rescue(COMMAND_ARGS) {
    char_data *victim, *tmp_ch;

    if (!can_do(ch, SKILL_RESCUE, false))
        return;

    if (!(victim=set_target(ch, argument, SKILL_RESCUE)))
        return;

    if (ch->fighting == victim->Ident()) {
        send_to_char("How can you rescue someone you are trying to kill?\n\r",
                     ch);
        return;
    }

    if(victim == ch) {
        send_to_char("You rescue yourself, how heroic!\n\r", ch);
        return;
    }

    if (victim->attackers >= 3) {
        send_to_char("You can't get close enough to them to rescue!\n\r", ch);
        return;
    }

    tmp_ch = 0;
    CHAR_IN_GDLIST(tmp, real_roomp(ch->in_room)->people) {
        if(tmp->fighting == victim->Ident()) {
            tmp_ch=tmp;
            break;
        }
    } END;

    if (!tmp_ch || tmp_ch->fighting != victim->Ident()) {
        act("But nobody is fighting $M?", false, ch, 0, victim, TO_CHAR);
        return;
    }

    if (GET_MOVE(ch) < 10) {
        act("You don't have enough mobility to attempt a rescue.",
            true,ch,0,0,TO_CHAR);
        return;
    }

    WAIT_STATE(victim, 6);

    if (number(1, 101) > GET_SKILL(ch, SKILL_RESCUE)) {
        use_move(ch, 5);
        act("You try to rescue $N but fail utterly.",false,ch,0,victim,TO_CHAR);
        act("$n tries to rescue you but fails utterly.",true,ch,0,victim,TO_VICT);
        act("$n tries to rescue $N but fails utterly.",true,ch,0,victim,TO_ROOM);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_RESCUE, 0);
        return;
    }

    use_move(ch, 10);
    send_to_char("Banzai! To the rescue...\n\r", ch);
    act("You are rescued by $N, you are confused!", false, victim, 0, ch, TO_CHAR);
    act("$n heroically rescues $N.", false, ch, 0, victim, TO_NOTVICT);

    if (victim->fighting == tmp_ch->Ident())
        stop_fighting(victim);
    if (tmp_ch->fighting)
        stop_fighting(tmp_ch);
    if (ch->fighting)
        stop_fighting(ch);

    set_fighting(ch, tmp_ch);
    set_fighting(tmp_ch, ch);
}

void do_kick(COMMAND_ARGS) {
    char_data *victim;
    int percent;

    if (!can_do(ch, SKILL_KICK, false))
        return;

    if (!(victim=set_target(ch, argument, SKILL_KICK)))
        return;

    if (ch->attackers > 3) {
        send_to_char("There's no room to kick!\n\r",ch);
        return;
    }

    if ((victim->Ident() != ch->fighting) && victim->attackers > 3) {
        send_to_char("You can't get close enough to them to kick!\n\r", ch);
        return;
    }

    if (MOUNTED(victim) && !IS_AFFECTED(ch, AFF_FLYING)) {
        send_to_char("What are you going to do?  Jump up in the air, and kick them off their mount?\n\r", ch);
        return;
    }

    if (GET_MOVE(ch) < 30) {
        act("You don't have enough mobility to kick.",true,ch,0,0,TO_CHAR);
        return;
    }

    percent = (20-(GET_AC(victim)/10)) + number(1,101);

    WAIT_STATE(ch, 4);

    if (percent > GET_SKILL(ch, SKILL_KICK)) {
        use_move(ch, 5);
        damage(ch, victim, 0, SKILL_KICK, NULL);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_KICK, 0);
    } else {
        use_move(ch, 10);
        damage(ch, victim, dice(GET_MAX_LEVEL(ch),3), SKILL_KICK, NULL);
    }
}

void push_message(char_data *ch, char_data *victim, int cmd, bool succeed) {

    char buf[MAX_STRING_LENGTH];
    if (succeed) {
        snprintf(buf, sizeof(buf), "$n throws $mself against you, pushing you %s!",
                 (const char*) dir_desc[cmd]);
        act(buf,false,ch,0,victim,TO_VICT);
        snprintf(buf, sizeof(buf), "You throw yourself against $N and push $M %s!",
                 (const char*) dir_desc[cmd]);
        act(buf,false,ch,0,victim,TO_CHAR);
        snprintf(buf, sizeof(buf), "$n throws $mself against $N and pushes $M out of the room %s!", (const char*) dir_desc[cmd]);
        act(buf,false,ch,0,victim,TO_NOTVICT);
    } else {
        snprintf(buf, sizeof(buf), "$n throws $mself against you, but fails to accomplish anything.");
        act(buf,false,ch,0,victim,TO_VICT);
        snprintf(buf, sizeof(buf), "You throw yourself against $N and fail to push $M anywhere.");
        act(buf,false,ch,0,victim,TO_CHAR);
        snprintf(buf, sizeof(buf), "$n throws $mself against $N and bounces off.");
        act(buf,false,ch,0,victim,TO_NOTVICT);
    }
}

void do_push(COMMAND_ARGS) {
    char_data *victim;
    char name[MAX_INPUT_LENGTH], dir[MAX_INPUT_LENGTH];
    int dr, ch_str, ch_wt, vi_wt;
    room_data* rp;

    if (!can_do(ch, SKILL_PUSH, false))
        return;

    half_chop(argument, name, dir);

    if (!(victim=set_target(ch, name, SKILL_PUSH)))
        return;

    if (ch->fighting) {
        send_to_char("You're too busy fighting to try and push someone!\n\r", ch);
        return;
    }

    if (victim->attackers > 0) {
        send_to_char("You can't get close enough to them to push!\n\r", ch);
        return;
    }

    if (GET_MOVE(ch) < 10) {
        act("You don't have enough mobility to push.",true,ch,0,0,TO_CHAR);
        return;
    }

    if (IS_SET(real_roomp(ch->in_room)->room_flags, NO_PUSH)) {
        send_to_char("Some mystical force prevents you from pushing here.\n\r", ch);
        return;
    }

    if (GET_POS(victim)!=POSITION_STANDING) {
        send_to_char("That person is not in any position to be pushed.\n\r", ch);
        return;
    }

    if (victim->ridden_by) {
        send_to_char("That creature is being ridden, and is unpushable.\n\r", ch);
        return;
    }

    if (!*dir) {
        send_to_char("Which direction do you wish to push them in?\n\r", ch);
        return;
    }

    dr=search_block(dir, dirs, false);
    if (dr==-1) {
        send_to_char("Push which way?\n\r", ch);
        return;
    }

    rp = real_roomp(ch->in_room);

    if (!CAN_GO(rp, dr) || EXIT(rp, dr)->to_room==NOWHERE) {
        send_to_char("There's no exit in that direction.\n\r", ch);
        return;
    }

    use_move(ch, 10);

    WAIT_STATE(ch, PULSE_VIOLENCE * 2);

    if (!IS_PC(victim)) {
        if (GET_MAX_LEVEL(victim)>GET_MAX_LEVEL(ch) ||
                number(1,101)>GET_SKILL(ch, SKILL_PUSH)) {
            LearnFromMistake(ch, SKILL_PUSH, false);
            send_to_char("You try to push, but just manage to annoy your victim!\n\r", ch);
            act("You become very angry as $n tries to push you around!",true,ch,0,victim,TO_VICT);
            act("$n tries to push $N but only manages to anger $M!", true,ch,0,victim,TO_ROOM);
            AddHated(victim, ch);
            StartFight(ch, victim, 0, false);
            return;
        }
    }

    ch_str = GET_STR(ch);
    ch_wt = GET_WEIGHT(ch);
    vi_wt = GET_WEIGHT(victim);
    if ((ch_wt/30)>ch_str)
        ch_str = ch_wt/30;

    if (number(1,30)<((15+ch_str-vi_wt/30))) {
        if (number(1,9)<4 && !IS_PC(victim)) {
            act("$n is tired of being pushed around and attacks!",true,victim,0,0,TO_ROOM);
            send_to_char("You're tired of being pushed around and attack!\n\r", victim);
            AddHated(victim, ch);
            StartFight(ch, victim, 0, true);
            return;
        }
        push_message(ch,victim,dr,true);
        MoveOne(victim,dr);
        AddHated(victim, ch);
        return;
    }

    push_message(ch,victim,dr,false);
}

void do_berserk(COMMAND_ARGS) {
    char_data*	victim = FindChar(ch->fighting);

    if (!can_do(ch, SKILL_BERSERK, false))
        return;

    if(IS_AFFECTED(ch, AFF_BERSERK)) {
        send_to_char("You are already berserk!\n\r", ch);
        return;
    }

    if (!victim) {
        send_to_char("That would be a waste since you are not fighting.\n\r",
                     ch);
        return;
    }

    if (victim->in_room != ch->in_room) {
        print_log("do_berserk found %s fighting mob that's gone",
                  GET_NAME(ch).c_str());
        send_to_char("Your opponent isn't here anymore...\n\r", ch);
        return;
    }

    if (GET_MOVE(ch)<10) {
        send_to_char("You are too low on movement to berserk.\n\r", ch);
        return;
    }

    WAIT_STATE(ch, 4);

    if (number(1, 101) > GET_SKILL(ch, SKILL_BERSERK)) {
        act("$n tries to go berserk but only succeeds in tiring $mself.",true,ch,0,0,TO_ROOM);
        send_to_char(
            "You try to go berserk but only succeed in tiring yourself.\n\r", ch);
        charge_mana(ch, SKILL_BERSERK, false);
        use_move(ch, 5);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_BERSERK, 0);
    } else {
        charge_mana(ch, SKILL_BERSERK, true);
        use_move(ch, 10);
        SET_BIT(ch->affected_by, AFF_BERSERK);
        send_to_char("You go BERSERK!\n\r", ch);
        act("$n's eyes glow madly, as $e starts foaming at the mouth!",
            true,ch,0,0,TO_ROOM);
    }
}

/*** doorbash procs ***/

void raw_unlock_door( char_data *ch,
                      room_direction_data *exitp, int door) {
    room_data *rp;
    room_direction_data *back = 0;

    REMOVE_BIT(exitp->exit_info, EX_LOCKED);
    /* now for unlocking the other side, too */
    rp = real_roomp(exitp->to_room);
    if (rp &&
            (back = rp->dir_option[rev_dir[door]]) &&
            back->to_room == ch->in_room) {
        REMOVE_BIT(back->exit_info, EX_LOCKED);
    } else {
        print_log("Inconsistent door locks in rooms %ld->%ld",
                  ch->in_room, exitp->to_room);
    }
}

void raw_open_door(char_data *ch, int dir)
/* remove all necessary bits and send messages */ {
    room_direction_data *exitp, *back = 0;
    room_data	*rp;
    char	buf[MAX_INPUT_LENGTH];

    rp = real_roomp(ch->in_room);
    if (rp==NULL) {
        print_log("NULL rp in open_door() for %s.", PERS(ch,ch).c_str());
    }

    exitp = rp->dir_option[dir];

    REMOVE_BIT(exitp->exit_info, EX_CLOSED);
    /* now for opening the OTHER side of the door! */
    if (exit_ok(exitp, &rp) &&
            (back = rp->dir_option[rev_dir[dir]]) &&
            (back->to_room == ch->in_room))    {
        REMOVE_BIT(back->exit_info, EX_CLOSED);
        if (back->keyword && !IS_SET(back->exit_info, EX_SECRET)) {
            snprintf(buf, sizeof(buf),  "The %s is opened from the other side.\n\r",
                     fname(back->keyword));
            send_to_room(buf, exitp->to_room);
        } else {
            send_to_room("The door is opened from the other side.\n\r",
                         exitp->to_room);
        }
    }
}

void slam_into_wall( char_data *ch, room_direction_data *exitp) {
    char doorname[128];
    char buf[256];

    if (exitp->keyword && *exitp->keyword) {
        if (IS_SET(exitp->exit_info, EX_SECRET)) {
            strncpy(doorname, "wall",sizeof(doorname));
        } else {
            strncpy(doorname, fname(exitp->keyword),sizeof(doorname));
        }
    } else {
        strncpy(doorname, "barrier",sizeof(doorname));
    }
    print_ch(ch, "You slam against the %s with no effect\n\r", doorname);
    send_to_char("OUCH!  That REALLY Hurt!\n\r", ch);
    snprintf(buf, sizeof(buf),  "$n crashes against the %s with no effect\n\r", doorname);
    act(buf, false, ch, 0, 0, TO_ROOM);
    use_hp(ch, number(1, 10) * 2);
    if (GET_HIT(ch) < 0)
	ch->hit = 0;
    SET_POS(ch, POSITION_STUNNED);
    return;
}

void do_doorbash(COMMAND_ARGS) {
    int dir;
    room_direction_data *exitp;
    int roll;
    room_data* rp = real_roomp(ch->in_room);

    if (!can_do(ch, SKILL_DOORBASH, false))
        return;

    if (GET_MOVE(ch) < 10) {
        send_to_char("You don't have enough mobility to doorbash.\n\r", ch);
        return;
    }

    if(find_container(ch, argument, NULL, &dir)) {
        act("$n looks around, bewildered.", false, ch, 0, 0, TO_ROOM);
        return;
    }

    exitp = EXIT(rp, dir);
    if (!exitp) {
        send_to_char("You shouldn't have gotten here.\n\r", ch);
        return;
    }

    if (dir == UP) {
        if (real_roomp(exitp->to_room)->sector_type == SECT_AIR &&
                !IS_AFFECTED(ch, AFF_FLYING)) {
            send_to_char("You have no way of getting there!\n\r", ch);
            return;
        }
    }

    act("$n charges $Twards.", false, ch, 0, (const void*) dirs[dir], TO_ROOM);
    print_ch(ch, "You charge %swards.\n\r", (const char*) dirs[dir]);

    WAIT_STATE(ch, PULSE_VIOLENCE*3);

    if (!IS_SET(exitp->exit_info, EX_CLOSED)) {
        if(RawMove(ch, dir))
            use_move(ch, 10);
        return;
    }

    use_move(ch, 10);

    if (IS_SET(exitp->exit_info, EX_LOCKED) &&
            IS_SET(exitp->exit_info, EX_PICKPROOF)) {
        slam_into_wall(ch, exitp);
        return;
    }

    /*
      now we've checked for failures, time to check for success;
    */
    if (ch->skills.empty()) {
        send_to_char("You're just a goofy mob.\n\r", ch);
    } else if (!GET_SKILL(ch, SKILL_DOORBASH)) {
        send_to_char("You just don't know the nuances of door-bashing.\n\r",
                     ch);
        slam_into_wall(ch, exitp);
    } else if ((roll = number(1, 100) > GET_SKILL(ch, SKILL_DOORBASH))) {
        slam_into_wall(ch, exitp);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_DOORBASH, 0);
    } else {
        /*
          unlock and open the door
        */
        act("$n slams into the $T, and it bursts open!",
            false, ch, 0, (void*) fname(exitp->keyword), TO_ROOM);
        print_ch(ch, "You slam into the %s, and it bursts open!\n\r",
                 exitp->keyword ? fname(exitp->keyword) : "door");
        raw_unlock_door(ch, exitp, dir);
        raw_open_door(ch, dir);
        use_hp(ch, number(1, 5));

        /*
          Now a dex check to keep from flying into the next room
        */
        roll = number(1, MAX_STAT);
        if (roll > GET_DEX(ch) && RawMove(ch, dir))
            use_move(ch, 10);
    }
}

void do_disarm(COMMAND_ARGS) {
    int mods;
    char_data *victim;
    obj_data *w;

    if (!can_do(ch, SKILL_DISARM, false))
        return;

    if (!(victim=set_target(ch, argument, SKILL_DISARM)))
        return;

    if (GET_MOVE(ch) < 10) {
        send_to_char("You don't have enough mobility to try and disarm.",ch);
        return;
    }

    if (ch->attackers > 3) {
        send_to_char("There is no room to disarm!\n\r", ch);
        return;
    }

    if(!StartFight(ch, victim, 1, false))
        return;

    mods = dex_app[GET_DEX(victim)].reaction - dex_app[GET_DEX(ch)].reaction;
    if (!(w=FindObject(ch->equipment[WEAR_ONHAND])) ||
            GET_ITEM_TYPE(w) != ITEM_WEAPON)
        mods += 4;

    if(!(w=FindObject(victim->equipment[WEAR_ONHAND]))) {
        send_to_char("They don't have a weapon you fool!\n\r", ch);
        return;
    }

    if(NewSkillSave(ch, victim, SKILL_DISARM, mods, 0) ||
            IS_SET(w->extra_flags, ITEM_NODROP)) {
        use_move(ch, 5);
        act("You try to disarm $N, but fail miserably.",
            true, ch, 0, victim, TO_CHAR);
        act("$n does a nifty fighting move, but doesn't accomplish anything.",
            true, ch, 0, 0, TO_ROOM);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_DISARM, 0);
    } else {
        use_move(ch, 10);
        w = unequip_char(victim, WEAR_ONHAND);
        act("$n makes an impressive fighting move.",
            true, ch, 0, 0, TO_ROOM);
        act("You send $p flying from $N's grasp.",
            true, ch, w, victim, TO_CHAR);
        act("$p flies from your grasp.", true, ch, w, victim, TO_VICT);
        obj_to_room(w, victim->in_room);
        if (victim->equipment[LOADED]) {
            w = unequip_char(victim, LOADED);
            obj_to_room(w, victim->in_room);
        }
    }

    if (GET_POS(victim) > POSITION_SLEEPING && !victim->fighting)
        set_fighting(victim, ch);

    WAIT_STATE(ch, 4);
}

void do_charge(COMMAND_ARGS) {
    int range, dir;
    char_data* targ;
    obj_data* wielded;
    int w_type;
    bool dead = false;

    if(!can_do(ch, SKILL_CHARGE, false))
        return;

    if(!MOUNTED(ch)) {
        send_to_char("You must be mounted to charge.\n\r", ch);
        return;
    }

    wielded = FindObject(ch->equipment[WEAR_ONHAND]);
    w_type = Getw_type(wielded);
    if(w_type != TYPE_SPEAR) {
        send_to_char("You need a spear or lance for this.\n\r", ch);
        return;
    }

    if(!(targ = get_char_linear(ch, argument, &range, &dir))) {
        send_to_char("There's nobody around by that name.\n\r", ch);
        return;
    }

    if(range != 1) {
        send_to_char("You can only charge into adjacent rooms.\n\r", ch);
        return;
    }

    if(check_peaceful(targ, "")) {
        send_to_char("It's too peaceful and serene there.\n\r", ch);
        return;
    }

    if(targ->attackers > 0) {
        send_to_char("There's not enough room around them.\n\r", ch);
        return;
    }

    WAIT_STATE(ch, 4);

    // move into the target room
    {
        int was_in = ch->in_room;

        if(!RawMove(ch, dir))
            return;

        if(GET_MOVE(ch) < 25 ) {
            send_to_char("You're far too tired to be charging about.\n\r", ch);
            return;
        } else // charge em some movement
            use_move( ch, 20 );

        int now_in = ch->in_room;

        char_from_room(ch);
        char_to_room(ch, was_in);

        act("$n charges $T.",
            true, ch, NULL, (const void*) dirs[dir], TO_ROOM);
        print_ch(ch, "You charge %s.\n\r", (const char*) dirs[dir]);

        char_from_room(ch);
        char_to_room(ch, now_in);

        do_look(ch, "", 0);

        char buf[80];
        snprintf(buf, sizeof(buf),  "$n charges $N from the %s.", (const char*) dirs[rev_dir[dir]]);
        act(buf, true, ch, NULL, targ, TO_ROOM);

        snprintf(buf, sizeof(buf),  "$n charges you from the %s.", (const char*) dirs[rev_dir[dir]]);
        act(buf, true, ch, NULL, targ, TO_VICT);
    }

    // see if they manage to make the charge and stay on the horse
    {
        int chance = max(GET_SKILL(ch, SKILL_RIDE) *
                         GET_SKILL(ch, SKILL_CHARGE), 9500);

        if(number(1, 10000) >= chance) {
            act("$n is thrown from their mount.",
                true, ch, NULL, NULL, TO_ROOM);
            send_to_char("You are dismounted in your charge.\n\r", ch);

            Dismount(ch, POSITION_SITTING);
            WAIT_STATE(ch, PULSE_VIOLENCE * 2);
            return;
        }
    }

    bool hit = false;

    // see if they hit the target...
    {
        int thaco = CalcThaco(ch, wielded);

        StartFight(ch, targ, 0, false);

        if(HitOrMiss(ch, targ, thaco) > 1) {
            int dam = GetWeaponDam(ch, targ, wielded, w_type);
            if(dam >= 0) {
                int mult = (GET_LEVEL(ch, WARRIOR_LEVEL_IND) - 20) / 10;
                dam *= mult;

                dead = damage(ch, targ, dam, w_type, wielded);

                hit = true;
            }
        }
    }

    // deal with a miss
    if(!hit) {
        int was_in = ch->in_room;

        MissVictim(ch, targ, SKILL_CHARGE, w_type, wielded);

        if(RawMove(ch, dir))	// move to next room if possible
        {
            int now_in = ch->in_room;

            char_from_room(ch);
            char_to_room(ch, was_in);

            act("$n charges $T.",
                true, ch, NULL, (const void*) dirs[dir], TO_ROOM);
            print_ch(ch, "Your momentum carries you %s.\n\r", (const char*) dirs[dir]);

            char_from_room(ch);
            char_to_room(ch, now_in);

            do_look(ch, "", 0);

            act("$n charges in from the $T.",
                true, ch, NULL, (const void*) dirs[rev_dir[dir]], TO_ROOM);

            set_charging(targ, ch, dir);
            WAIT_STATE(ch, PULSE_VIOLENCE * 2);
        }

        WAIT_STATE(ch, PULSE_VIOLENCE * 1);
    }

    // or a hit
    else if(targ && !dead && GET_POS(targ) > POSITION_SITTING) {
        act("$n is knocked off their feet.",
            true, targ, NULL, NULL, TO_ROOM);
        send_to_char("You are knocked on your keister.\n\r", targ);

        targ->position = POSITION_SITTING;
        WAIT_STATE(targ, PULSE_VIOLENCE);
    }
}

class forge_craft : public craft_event {
private:
    static craft_stage	stages[];
    int			mVNum;

public:
    forge_craft(char_data* player_in, int vnum, const char* name = NULL)
            : craft_event(player_in, stages) {
        mVNum = vnum;
    }

    ~forge_craft(void) {}

    void complete(bool success) {
        obj_data*	obj;
        char_data*	ch = player();

        if(!ch)
            return;

        if(success) {
            /* build the final result */
            if(!(obj = make_object(mVNum, VIRTUAL))) {
                log("Serious screwup in do_forge");
                return;
            }

	    int level = GET_LEVEL(ch, WARRIOR_LEVEL_IND);
	    SetObjectLevel(obj, level - OBJ_LEVEL_SLOP);

            obj->cost_per_day = (GetObjectLevel(obj) - 25) * 1000;
            obj->cost = level * 1000;
            if(IS_SET(obj->wear_flags, ITEM_WEAR_OFFHAND)) {			// off-hand weapon
                obj->value[1] = ((level - 25) *
                                 GET_SKILL(ch, SKILL_FORGE)
                                 / 1000);
                obj->value[2] = obj->value[1];
            } else {			// primary weapon
                obj->value[1] = ((level - 25) *
                                 GET_SKILL(ch, SKILL_FORGE) /
                                 500);
                obj->value[2] = obj->value[1];
                if(IS_SET(obj->extra_flags, ITEM_TWO_HANDED))
                    obj->value[1] += 2;
            }

            for(unsigned int i = 0 ; i < obj->affected.size() ; ++i) {
                if(obj->affected[i].location == APPLY_HITNDAM)
                    obj->affected[i].modifier = (level - 50) / 20;
            }

            obj_to_char(obj, ch);
        } else {
            LearnFromMistake(ch, SKILL_FORGE, 1);
        }
    }
};

craft_stage	forge_craft::stages[] =
    {
        {
            PULSE_VIOLENCE,		SKILL_FORGE,	20,

            "You begin to refine the ore into iron.\n\r",
            "$n begins to refine the ore into iron.",

            "You fail to get any useful iron.\n\r",
            "$n grunts and places $s hands on $s hips in exasperation.",

            "You manage to refine the ore.\n\r",
            "$n manages to produce iron from the ore.",

            false
        },
        {
            PULSE_VIOLENCE,		SKILL_FORGE,	20,

            "You begin to hammer the iron into shape.\n\r",
            "$n begins to hammer the iron into shape.",

            "You fracture the iron in the attempt.\n\r",
            "$n strikes the iron and fractures it into scraps.",

            "You successfully rough-shape the weapon.\n\r",
            "$n manages to produce a rough weapon.",

            false
        },
        {
            PULSE_VIOLENCE,		SKILL_FORGE,	10,

            "You begin to hone and polish the weapon.\n\r",
            "$n begins to hone and polish the weapon.",

            "You fracture the weapon in the attempt.\n\r",
            "$n snaps the weapon in two in frustration.",

            "You produce a fine weapon.\n\r",
            "$n sighs and inspects $s newly made weapon.",

            false
        },
        {
            0,			0,			0
        }
    };

class forge_info_t {
public:
    const char*	keyword;
    int		vnum;
    int		ore;
};

const forge_info_t forge_info[] = {
                                      { "dagger",	VNUM_FORGE_DAGGER,	1
                                      },
                                      { "mace",	VNUM_FORGE_MACE,	2 },
                                      { "sword",	VNUM_FORGE_SWORD,	2 },
                                      { "spear",	VNUM_FORGE_SPEAR,	3 },
                                      { "axe",	VNUM_FORGE_AXE,		3 },
                                      { (const char*) NULL }
                                  };

void forge_weapon(char_data *ch, const char* args) {
    const forge_info_t* info;
    char buf[MAX_INPUT_LENGTH];

    if(!can_do(ch, SKILL_FORGE, false)) // can they even use the forge skill?
        return;

    args = one_argument(args, buf); // find out what they want to make
    if(!buf[0]) {
        send_to_char("forge what?\n\r", ch);
        return;
    }

    // see if it's something we know about
    for(info = forge_info ;
            info->keyword && strcmp(info->keyword, buf) ;
            ++info)
        ;
    if(!info->keyword) {
        send_to_char("You can't figure out how to forge that.\n\r", ch);
        return;
    }

    // see if they have the requisite ORE here...
    {
        obj_data*	ores[10];
        int		count = 0;

        // find enough ore to make the item
        OBJ_IN_GDLIST(obj, ch->carrying) {
            if(ObjVnum(obj) == VNUM_FORGE_ORE)
                ores[count++] = obj;
            if(count >= info->ore)
                break;
	} END;

        // did they have it?
        if(count < info->ore) {
            send_to_char("You haven't got enough ore to make that.\n\r", ch);
            return;
        }

        // extract enough ore to make the item
        for(int i = 0 ; i < info->ore ; ++i)
            extract_obj(ores[i]);
    }

    // see if they're naming it
    while(isspace(*args))
        args++;
    if(!*args)
        args = NULL;

    // start the creation process
    (new forge_craft(ch, info->vnum, args))->process(0);
}

void christen_weapon(char_data *ch, const char* args) {
    if(!can_do(ch, SKILL_FORGE, false))
        return;

    // find out what they want to christen
    char buf[MAX_INPUT_LENGTH];
    args = one_argument(args, buf);
    if(!*buf) {
        send_to_char(
            "Yes, yes, christen it we must, but what must we christen?\n\r", ch);
        return;
    }

    // see if they've got it
    obj_data* weapon = get_obj_vis_accessible(ch, buf);
    if(!weapon) {
        send_to_char("You don't seem to have one handy.\n\r", ch);
        return;
    }

    // make sure they made it
    if(!IS_SET(weapon->extra_flags, ITEM_PLAYER_MADE) ||
            weapon->loader != real_character(ch)->name) {
        send_to_char("You can only christen weapons you made.\n\r", ch);
        return;
    }

    // find out what they want to call it
    args = get_quoted(args, buf);
    strip_pad(buf);
    if(!*buf) {
        send_to_char("Har har, I get to make up me own name fer it?\n\r",
                     ch);
        return;
    }

    char message[MAX_STRING_LENGTH];
    snprintf(message, MAX_STRING_LENGTH - 1,
             "$n christens %s '$p'.",
             weapon->short_description.c_str());

    // set it's short name
    weapon->short_description = buf;

    // set it's keywords
    weapon->name = weapon->short_description;

    act(message, true, ch, weapon, NULL, TO_ROOM);
    act("You christen it '$p'.", true, ch, weapon, NULL, TO_CHAR);
}

void repair_weapon(char_data* ch, obj_data* obj) {
    if(IS_SET(obj->extra_flags, ITEM_PLAYER_MADE)) {
        send_to_char("That can't be repaired.\n\r", ch);
        return;
    }

    obj_data* nw = make_object(obj->item_number, REAL);
    if(!nw) {
        send_to_char("You've never seen one before.\n\r", ch);
        return;
    }

    if(nw->value[2] <= obj->value[2]) {
        send_to_char("It looks fine to you.\n\r", ch);
        obj->value[2] = nw->value[2];
        goto done;
    }

    {
        int cost = (SCALE_WEAPON_COST(obj->cost) * 2 *
                    (nw->value[2] - obj->value[2]) / nw->value[2]);
        if(cost > GET_GOLD(ch)) {
            print_ch(ch, "You can't afford %d for materials.\n\r", cost);
            goto done;
        }

        GET_GOLD(ch) -= cost;
        print_ch(ch, "You pay %d gold for materials.\n\r", cost);
    }

    act("$n fiddles with $p.", true, ch, obj, ch, TO_ROOM);

    if(number(1, 100) < GET_SKILL(ch, SKILL_REPAIR)) {
        act("You fix $p.", true, ch, obj, NULL, TO_CHAR);
        obj->value[2] = nw->value[2];
    } else {
        act("You damage $p.", true, ch, obj, NULL, TO_CHAR);
        obj->value[2] = number(1, min(nw->value[2] / 2, 1));
    }

done:
    if(nw)
        extract_obj(nw);
}

void repair_armor(char_data* ch, obj_data* obj) {
    if(obj->value[0] >= obj->value[1]) {
        send_to_char("It looks just fine to you.\n\r", ch);
        obj->value[0] = obj->value[1];
        return;
    }

    int cost = 2 * obj->cost * (obj->value[1] - obj->value[0]) / obj->value[1];

    if(cost > GET_GOLD(ch)) {
        print_ch(ch,"You can't afford the %d gold for materials.\n\r", cost);
        return;
    }

    GET_GOLD(ch) -= cost;

    print_ch(ch, "You spend %d gold on materials.\n\r", cost);
    // changed $N to $n - Smith
    act("$n fiddles with $p.", true, ch, obj, NULL, TO_ROOM);

    if(number(1, 100) < GET_SKILL(ch, SKILL_REPAIR)) {
        act("You fix $p.", true, ch, obj, NULL, TO_CHAR);
        obj->value[0] = obj->value[1];
    } else {
        act("You damage $p.", true, ch, obj, NULL, TO_CHAR);
        obj->value[0] = number(1, min(obj->value[1] / 2, 1));
    }
}

void warrior_repair(char_data *ch, const char* args) {
    char buf[MAX_INPUT_LENGTH];
    args = one_argument(args, buf);
    if(!*buf) {
        send_to_char("Repair what?\n\r", ch);
        return;
    }

    obj_data* obj = get_obj_vis_accessible(ch, buf);
    if(!obj) {
        send_to_char("You can't find anything like that.\n\r", ch);
        return;
    }

    switch(obj->type_flag) {
    case ITEM_WEAPON:
        repair_weapon(ch, obj);
        break;
    case ITEM_ARMOR:
        repair_armor(ch, obj);
        break;
    default:
        send_to_char("You haven't a clue how to fix it.\n\r", ch);
    }
}

int forge(room_data* rp, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    char buf[MAX_INPUT_LENGTH];
    const char* args = (const char*) arg;

    if(type != occurHuh)
        return false;

    args = one_argument(args, buf);

    if(!strcmp(buf, "forge"))
        forge_weapon(ch, args);
    else if(!strcmp(buf, "christen"))
        christen_weapon(ch, args);
    else if(!strcmp(buf, "repair"))
        warrior_repair(ch, args);
    else
        return false;

    return true;
}

void do_compare(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    obj_data* item1;
    obj_data* item2;

    if(!HasClass(ch, CLASS_WARRIOR)) {
        send_to_char("You don't have the experience necessary to judge.\n\r",
                     ch);
        return;
    }

    argument = one_argument(argument, buf);
    if(!*buf) {
        send_to_char("Compare what?\n\r", ch);
        return;
    }
    if((item1 = get_obj_vis_accessible(ch, buf)) == NULL) {
        print_ch(ch, "You can't find %s\n\r", buf);
        return;
    }

    argument = one_argument(argument, buf);
    if(!*buf) {
        send_to_char("Compare it to what?\n\r", ch);
        return;
    }
    if((item2 = get_obj_vis_accessible(ch, buf)) == NULL) {
        print_ch(ch, "You can't find %s\n\r", buf);
        return;
    }

    if(item1->type_flag != item2->type_flag) {
        send_to_char("You can't compare them.\n\r", ch);
        return;
    }

    int		cmp = 0;

    switch(item1->type_flag) {
    case ITEM_WEAPON:
    case ITEM_MISSILE:
    case ITEM_FIREWEAPON:
        cmp = GetDamage(item1, ch) - GetDamage(item2, ch);
        break;

    case ITEM_ARMOR:
        cmp = GetArmor(item1, ch) - GetArmor(item2, ch);
        break;

    default:
        send_to_char("You can't compare them.\n\r", ch);
        return;
    }

    if(cmp > 0)
        act("You think $p would serve you better.",
            false, ch, item1, NULL, TO_CHAR);
    else if(cmp < 0)
        act("You think $p would serve you better.",
            false, ch, item2, NULL, TO_CHAR);
    else
        send_to_char("You think they'd serve you equally well.\n\r", ch);

    if(item1->affected.size() != 0)
        act("$p seems to have some magical properties.",
            false, ch, item1, NULL, TO_CHAR);

    if(item2->affected.size() != 0)
        act("$p seems to have some magical properties.",
            false, ch, item2, NULL, TO_CHAR);
}

