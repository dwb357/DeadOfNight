/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/10/15 06:43:39 $
*  $Revision: 1.48.2.1 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "comm.h"
#include "skills.h"
#include "spells.h"
#include "handler.h"
#include "utility.h"
#include "util_num.h"
#include "constants.h"
#include "multiclass.h"
#include "magicutils.h"
#include "periodic.h"
#include "craft.h"
#include "db.h"
#include "find.h"
#include "occur.h"
#include "fight.h"
#include "spec.h"
#include "act.h"

class prayer_event : public affected_type {
public:
    prayer_event(char_data* ch)
            : affected_type(ch, ch, SPELL_TYPE_SPELL, SKILL_PRAYER, 0, 0,
                            APPLY_NONE, 0, AFF_MEDITATE,
                    APPLY_LAST) {}

    void process(int) {
        char_data* ch = dynamic_cast<char_data*>(holder());

        if(ch&&(ch->fighting || GET_POS(ch)!=POSITION_RESTING ||
                !IS_AFFECTED(ch, AFF_MEDITATE))) {
            send_to_char("Your god is pleased and rewards your devotion.\n\r",
                         ch);
        }

        delete this;
    }
};

void do_prayer (COMMAND_ARGS) {
    if (!can_do(ch, SKILL_PRAYER, FALSE))
        return;

    if (HasClass(ch, CLASS_PALADIN) && GET_ALIGNMENT(ch) < 350) {
        send_to_char("Your god will not reward such wicked behaviour.\n\r",
                     ch);
        return;
    }

    if(IS_SET(ch->affected_by, AFF_MEDITATE)) {
        send_to_char("You are already deep in prayer.\n\r", ch);
        return;
    }

    if ( ch->skills[SKILL_PRAYER].learned < dice (1,101) ) {
        send_to_char("You attempt to pray to your deity, but lose focus.\n\r",
                     ch);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_PRAYER, 0);
    } else {
        ch->position = POSITION_RESTING; /* is meditating */
        send_to_char("You kneel, lowering your head, and begin praying to your deity.\n\r",ch);
        act ("$n kneels, lowering $s head, and begins praying to $s deity.",TRUE,ch,0,0,TO_ROOM);
        prayer_event* ev = new prayer_event(ch);
        ev->requeue();
        update_regens(ch, updateAll);
    }

    WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

static craft_stage consecrate_stages[] =
    {
        {
            PULSE_VIOLENCE,		SKILL_CONSECRATE,	100,

            "You light some sweet incense and move about the room.\n\r",
            "$n lights some sweet incense and moves about the room.",

            "The spirits just don't seem to be with you today.\n\r",
            "$n sighs unhappily and looks around.",
            "",
            "",

            FALSE
        },

        {
            PULSE_VIOLENCE,		SKILL_CONSECRATE,	100,

            "You settle into deep prayer.\n\r",
            "$n settles into deep prayer.",

            "Concentrate!  You've got to concentrate better.\n\r",
            "$n sighs unhappily and looks around.",
            "",
            "",

            FALSE
        },

        {
            PULSE_VIOLENCE,		SKILL_CONSECRATE,	100,

            "You begin to dance around the room.\n\r",
            "$n begins to dance around the room.",

            "'one - two - THREE - four' you club footed ox!\n\r",
            "$n trips over his own feet and goes sprawling",

            "It is done.  You sigh happily.\n\r",
            "$n sighs and pronounces, 'It is done!'",

            FALSE
        },

        {
            0,			0,			0
        }
    };

static craft_stage desecrate_stages[] =
    {
        {
            PULSE_VIOLENCE,		-1,			10,

            "You spread foul incense around the room.\n\r",
            "$n begins to spread foul incense around the room.",

            "You just can't go through with it.\n\r",
            "$n sighs in disgust.",
            "",
            "",

            FALSE
        },

        {
            PULSE_VIOLENCE,		-1,			10,

            "You defecate on everything in sight.\n\r",
            "$n defecates on everything in sight.",

            "You just can't go through with it.\n\r",
            "$n sighs in disgust.",

            "It is done.  You cackle maniacally.\n\r",
            "$n cackles maniacally and pronounces, 'It is done!'",

            FALSE
        },

        {
            0,			0,			0
        }
    };

class consecrate : public craft_event {
public:
    consecrate(char_data* ch, bool reverse)
        : craft_event(ch, reverse ? desecrate_stages : consecrate_stages) {
        m_reverse = reverse;
    }

    void complete(bool success) {
        char_data*	ch = player();

        if(!ch)
            return;

        if(success) {
            room_data*	rp = real_roomp(ch->in_room);

            if(!rp)
                return;

            if(m_reverse) {
                if(RoomHasProc(rp, god_protected)) {
                    if(IS_AFFECTED(ch, AFF_CHARM))
                        ch = FindChar(ch->master);
                    act("$n is hit by a bolt of lightning from the blue.",
                        FALSE, ch, NULL, NULL, TO_ROOM);
                    act("A lightning bolt strikes you from above.",
                        FALSE, ch, NULL, NULL, TO_CHAR);
                    use_hp(ch, dice(GET_MAX_LEVEL(ch), 24));
                    update_pos(ch);
                    DamageEpilog(NULL, ch, DEATH_GOD_PROT);
                } else if(IS_SET(rp->room_flags, CIVILIZED))
                    send_to_char("Nothing happens.\n\r", ch);
                else
                    bit_affect_from_room(rp, SACRED);
            } else {
                if(IS_SET(rp->room_flags, CIVILIZED))
                    send_to_char("Nothing happens.\n\r", ch);
                else
                    MakeAffect(ch, rp, SPELL_TYPE_SKILL, SKILL_CONSECRATE, GET_MAX_LEVEL(ch)*2, 0, APPLY_NONE, 0, SACRED, APPLY_LAST);

                StartVampire(rp);
            }
            equip_align_update(ch);
        } else if(!m_reverse)
            LearnFromMistake(ch, SKILL_CONSECRATE, 1);
    }

private:
    bool m_reverse;
};

void do_consecrate(COMMAND_ARGS) {
    room_data*	rp = real_roomp(ch->in_room);

    if(!rp) {
        send_to_char("Where are you anyway?\n\r", ch);
        print_log("Consecrate used by %s in unknown room %d",
                  GET_NAME(ch).c_str(), ch->in_room);
    } else if(IS_SET(rp->room_flags, SACRED)) {
        send_to_char("This is already holy ground.\n\r", ch);
    } else if(!can_do(ch, SKILL_CONSECRATE, false))
        ;
    else {
        print_log("%s consecrating %s (%ld)",
                  GET_REAL_NAME(ch).c_str(), rp->name.c_str(), rp->number);
        consecrate*	e = new consecrate(ch, false);
        e->process(0);
    }
}

void do_desecrate(COMMAND_ARGS) {
    room_data*	rp = real_roomp(ch->in_room);

    if(!rp) {
        send_to_char("Where are you anyway?\n\r", ch);
        print_log("Desecrate used by %s in unknown room %d",
                  GET_NAME(ch).c_str(), ch->in_room);
    } else if(!IS_SET(rp->room_flags, SACRED)) {
        send_to_char("This is not holy ground.\n\r", ch);
    } else {
        print_log("%s desecrating %s (%ld)",
                  GET_NAME(ch).c_str(), rp->name.c_str(), rp->number);
        consecrate*	e = new consecrate(ch, true);
        e->process(0);
    }
}


static craft_stage last_rite_stages[] =
    {
        {
            PULSE_VIOLENCE,		SKILL_LAST_RITE,	5,

            "You begin to dig a shallow grave.\n\r",
            "$n begins to dig a hole in the ground.",

            "Damn!  A rock, can't finish it here.\n\r",
            "$n mutters as $s shovel hits a rock.",

            "You finish your hole and plant the corpse.\n\r",
            "$n finishes the grave and says a few words over the corpse."
        },

        {
            0,			0,			0
        }
    };

class last_rite : public craft_event {
public:
    last_rite(char_data* ch, obj_data* corpse)
    : craft_event(ch, last_rite_stages) {
        m_corpse = corpse->Ident();
    }

    void complete(bool success) {
        char_data*	ch = player();

        if(!ch)
            return;

        if(success) {
            obj_data*	obj = FindObject(m_corpse);

            if(obj) {
                obj->char_vnum = 0;	// prevent spirit counting
                extract_obj(obj);
            }
        } else
            LearnFromMistake(ch, SKILL_LAST_RITE, 1);
    }

private:
    GAMEDATA	m_corpse;
};

void do_last_rite(COMMAND_ARGS) {
    obj_data*	corpse;
    room_data*	rp = real_roomp(ch->in_room);

    if(!rp) {
        send_to_char("Where are you anyway?\n\r", ch);
        print_log("last rite used by %s in unknown room %d",
                  GET_NAME(ch).c_str(), ch->in_room);
    } else if(!can_do(ch, SKILL_LAST_RITE, false))
        ;
    else if((corpse = get_obj_in_list_vis(ch, argument, rp->contents)) == NULL)
        send_to_char("You can't seem to find it.\n\r", ch);
    else if(corpse->type_flag != ITEM_CONTAINER ||
            corpse->value[3] == 0 ||
            strncmp(corpse->name, "corpse ", 7))
        send_to_char("You can only give last rites to corpses.\n\r", ch);
    else {
        last_rite* evt = new last_rite(ch, corpse);
        evt->process(0);
    }
}
