/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*
*  $Author: smith $
*  $Date: 2002/10/12 09:32:49 $
*  $Revision: 1.27 $
************************************************************************* */

#include "system.h"
#include "structs.h"
#include "config.h"
#include "events.h"
#include "craft.h"
#include "db.h"
#include "utils.h"
#include "util_num.h"
#include "util_mem.h"
#include "utility.h"
#include "comm.h"
#include "timers.h"
#include "vnum.h"
#include "spells.h"
#include "util_str.h"
#include "skills.h"
#include "act.h"
#include "occur.h"

craft_event::craft_event(char_data* player, craft_stage* stage)
        : event_t("craft skill (%s)", GET_NAME(player)) {
    m_player = player->Ident();
    m_stage = stage;
}

craft_event::~craft_event(void) {
    char_data* ch = player();

    if(ch) {
        ch->timers[CRAFT_TIMER] = 0;
        REMOVE_BIT(ch->mob_act, ACT_INTER);
        REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
        REMOVE_BIT(ch->mob_act, ACT_CONCEN);
        OccurToMob(ch, NULL, occurTimeOut, 0, NULL);
    }
}

void craft_event::process(int now) {
    craft_stage*	stage = m_stage;
    char_data*	ch = player();

    if(!ch) {
        delete this;
        return;
    }

    if(now)			// called from event code
    {
        if(stage->skill < 0 ||	// use skill == -1 for no skill check
                number(1, 100) < GET_SKILL(ch, stage->skill)) {
            if(stage->succ_to_char)
                send_to_char(stage->succ_to_char, ch);
            if(stage->succ_to_room)
                act(stage->succ_to_room, stage->hide, ch, 0, 0, TO_ROOM);

            stage = ++m_stage; // next stage

            if(!stage->skill)	// done?
            {
                complete(TRUE);
                delete this;
                return;
            }
        } else {
            if(stage->fail_to_char)
                send_to_char(stage->fail_to_char, ch);
            if(stage->fail_to_room)
                act(stage->fail_to_room, stage->hide, ch, 0, 0, TO_ROOM);
            complete(FALSE);
            delete this;
            return;
        }
    }

    requeue();
}

void craft_event::requeue(void) {
    char_data* ch = player();

    if(m_stage->mana) {
        if(m_stage->mana > GET_MANA(ch)) {
            send_to_char("You don't have the energy to finish\n\r", ch);
            delete this;
            return;
        }
        use_mana(ch, m_stage->mana);
    }

    if(m_stage->start_to_char)
        send_to_char(m_stage->start_to_char, ch);
    if(m_stage->start_to_room)
        act(m_stage->start_to_room, m_stage->hide, ch, 0, 0, TO_ROOM);

    WAIT_STATE(ch, m_stage->duration + 1);
    SET_BIT(ch->mob_act, ACT_IMMOBILE);
    SET_BIT(ch->mob_act, ACT_INTER);

    queue(next_pulse(m_stage->duration), TRUE);
}

void abort_craft(char_data* ch) {
    event_t* event;
    if(ch->timers[CRAFT_TIMER] && FindTypedEvent(ch->timers[CRAFT_TIMER],event))
        event->abort();
}

void do_abort(COMMAND_ARGS) {
    if(!ch->timers[CRAFT_TIMER]) {
        send_to_char("Yeah right...\n\r", ch);
        return;
    }

    abort_craft(ch);

    send_to_char("OK\n\r", ch);
}


void do_craft(COMMAND_ARGS) {

booted=false; // static init of sstring_t, dont worry about freeing.
    static craft_types_t	craft_types[] = {
                                             { "arrow",	craft_arrow,		OBJ_ARROW	},
                                             { "bow",	craft_bow,		OBJ_BOW		},
                                             { "violin",	craft_instrument,	OBJ_VIOLIN	},
                                             { "lute",	craft_instrument,	OBJ_LUTE	},
                                             { "flute",	craft_instrument,	OBJ_FLUTE	},
                                             { "pipes",	craft_instrument,	OBJ_PIPES	},
                                             { "harp",	craft_instrument,	OBJ_HARP	},
                                             { "drum",	craft_instrument,	OBJ_DRUM	},
                                             { (const char*) NULL,		NULL }
                                         };
booted=true;

    craft_types_t*	type;
    char buf[MAX_INPUT_LENGTH];

    one_argument(argument,buf);

    if(!buf) {
        send_to_char("Have you been neglecting your thorazine lately?\n\r",ch);
        return;
    }

    for(type = craft_types ; type->name ; type++)
        if(!str_cmp(buf, type->name)) {
            (*type->proc)(ch, type);
            return;
        }

    send_to_char("You can craft one of:\n\r", ch);
    for(type = craft_types ; type->name ; type++)
        print_ch(ch, "\t%s\n\r", (const char*) type->name);
}

