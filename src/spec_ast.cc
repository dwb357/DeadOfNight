/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 05:14:59 $
*  $Revision: 1.29 $
*/
#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "engine.h"
#include "spells.h"
#include "smart_mobs.h"
#include "multiclass.h"
#include "spec.h"
#include "db.h"
#include "comm.h"
#include "find.h"
#include "util_str.h"
#include "utility.h"
#include "act.h"
#include "handler.h"
#include "periodic.h"
#include "act.h"
#include "utils.h"
#include "vnum.h"
#include "trap.h"
#include "util_num.h"

bool astral_pool(char_data *targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int x, index, exit;
    char buf[256];

    /* here are the destinations for the pools. you can have up to 10
       exits for each pool, and you must terminate the set with a 0.
       when a pc enters a pool, an exit is choosen at random from the
       set and that is where the pc will come out. */

    static int pool_exits[][11]=
        {
            { 0 },					/* 7350 used to be sauria */
            {5568, 5567, 5583, 5529, 5545, 0},	/* 7351 abyss */
            {5012, 5018, 5020, 5025, 5021, 0},      /* 7352 tower sorcery */
            {6040, 6035, 6036, 6030, 6026, 0},	/* 7353 cthulhu */
            {5719, 5702, 5703, 5700, 5705, 0},	/* 7354 hades */
            {6322, 6326, 6354, 6372, 6319, 0},	/* 7355 troy */
            {4657, 4675, 4662, 4682, 4738, 0},      /* 7356 tyrsis */
            {5151, 5155, 5156, 5164, 5196, 0},      /* 7357 monguls */
            {2218, 2216, 2210, 2211, 2184, 0},      /* 7358 drow city */
            {6664, 6659, 6656, 6652, 6653, 0},      /* 7359 camelot */
            {3901, 3916, 3915, 3931, 3954, 0},      /* 7360 hill giants */
            {5761, 5785, 5781, 5762, 5764, 0},	/* 7361 galaxy */
            {4454, 4455, 4456, 4460, 4469, 0},	/* 7362 undercaves I */
            {3450, 3453, 3470, 3471, 3465, 0},	/* 7363 mistamere */
            {4188, 4169, 4170, 4177, 4187, 0},	/* 7364 orshingal */
        };

    if (type != occurCommand || (cmd!=7 && cmd!=15 && cmd!=166))
        return false;

    one_argument((const char *) arg, buf);
    if (!*buf)
        return false;
    if (targ != get_char_room_vis(ch, buf))
        return false;
    index= MobVnum(targ) - FIRST_POOL_MOB;
    x=0;
    while (pool_exits[index][x])
        x++;
    exit=pool_exits[index][number(0,x-1)];
    if (!real_roomp(exit)) {
        print_log("illegal room in color pools at index %d, room %d.", index,
                  exit);
        send_to_char("This color pool is experiencing technical difficulties.\n\r",
                     ch);
        return true;
    }

    if (cmd==7) {
        act("$n slowly wades into the pool and is enveloped by the lights.", 0,
            ch, 0, 0, TO_ROOM);
        send_to_char("You slowly wade into the shimmering lights of the pool...\n\r",
                     ch);
        send_to_char("A floating sensation overcomes you as the lights grow intense all around....\n\r",ch);
        send_to_char("The feeling fades as the lights dissipate and you arrive...\n\r\n\r",ch);

        char_from_room(ch);
        char_to_room(ch, exit);
        do_look(ch, "", 0);
    } else {
        send_to_char("As you gaze into the pool, you become mesmerized by the swirling lights.\n\r",ch);
        send_to_char("An image begins to emerge as you look more closely...\n\r\n\r",
                     ch);
        act("$n gazes into the swirling lights and color of the pool.", 0, ch, 0,
            0, TO_ROOM);

        send_to_char(real_roomp(exit)->description, ch);
    }

    return true;
}

/* Smart mobs for astral plane */
bool githyanki_knight(char_data *targ, char_data *ch,
                     OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_DISPEL_MAGIC, SKILL_BERSERK, 0},
                                           {SKILL_BASH, SKILL_KICK, SKILL_DISARM, SKILL_DODGE, 0},
                                           {SKILL_THRUST, SPELL_SANCTUARY, SPELL_HEAL, 0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, 0},
                                           {SPELL_HEAL, 0},
                                           {0},
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 300, 300);
        init_skills(targ, CLERIC_LEVEL_IND);
        init_skills(targ, RANGER_LEVEL_IND);
        init_skills(targ, WARRIOR_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}


bool astral_cleric(char_data *targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_DISPEL_MAGIC, SPELL_EARTHQUAKE, 0},
                                           {SPELL_ANIMATE_DEAD, SPELL_HEAL, SPELL_SANCTUARY, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, 0},
                                           {SPELL_HEAL, SPELL_ANIMATE_DEAD, 0},
                                           {0},
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 200, 200);
        init_skills(targ, CLERIC_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}

bool astral_psionist (char_data* targ, char_data *ch,
                     OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_PSIONIC_BLAST, SKILL_PHANTASMAL, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_SPELL_SHIELD, SKILL_INVIS, SKILL_ILLUSIONARY_SHROUD, 0},
                                           {SPELL_SHIELD, SPELL_HEAL, SPELL_SANCTUARY, 0},
                                           {0},
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 300, 300);
        init_skills(targ, PSI_LEVEL_IND);
        init_skills(targ, CLERIC_LEVEL_IND);
        return false;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}


bool githyanki_mage (char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_ICE_STORM, SPELL_EARTHQUAKE, 0},
                                           {SPELL_DISPEL_MAGIC, SPELL_WEB, 0},
                                           {SPELL_CHILL_TOUCH, SPELL_DISINTEGRATE, SPELL_ACID_BLAST, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, SPELL_FIRESHIELD, 0},
                                           {SPELL_HEAL, SPELL_SHIELD, SPELL_ARMOR, 0},
                                           {0},
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 300, 300);
        init_skills(targ, CLERIC_LEVEL_IND);
        init_skills(targ, MAGE_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}

bool astral_beholder (char_data* targ, char_data *ch,
                     OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_DISPEL_MAGIC, SKILL_KICK, SKILL_BASH, SKILL_BERSERK,
                                            SKILL_DISARM, SKILL_DODGE, SKILL_SPELL_SHIELD, 0},
                                           {SKILL_PSIONIC_BLAST, SPELL_ENERGY_DRAIN, SPELL_DISINTEGRATE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, SPELL_FIRESHIELD, SPELL_INVISIBLE, 0},
                                           {SPELL_HEAL, SPELL_SHIELD, SPELL_ARMOR, SPELL_STONE_FIST,
                                            SKILL_THOUGHT_FORTRESS, 0},
                                           {0},
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 500, 500);
        init_skills(targ, MAGE_LEVEL_IND);
        init_skills(targ, WARRIOR_LEVEL_IND);
        init_skills(targ, PSI_LEVEL_IND);
        init_skills(targ, CLERIC_LEVEL_IND);
        init_skills(targ, RANGER_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}


/*
   defining thieves is pointless since they have no offensive spells/skills
   unless they are agg/turbo and use backstab (which guildmasters are not
   of course). however, we'll give them disarm for now.
*/

bool astral_spy (char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_DISARM, SKILL_BACKSTAB, SKILL_DODGE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_HIDE, SKILL_SNEAK, 0},
                                           {0}
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 200, 200);
        init_skills(targ, THIEF_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }
    return false;
}




bool astral_ranger (char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_KICK, SPELL_DISPEL_MAGIC, SKILL_DODGE, SKILL_BERSERK, 0},
                                           {SKILL_THRUST, SKILL_DISARM, SPELL_HEAL, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_HEAL, 0},
                                           {SPELL_SANCTUARY, SPELL_ARMOR, 0},
                                           {0}
                                       };

    switch(type) {
    case occurCreate:
        init_atts(targ, 400, 400);
        init_skills(targ, RANGER_LEVEL_IND);
        init_skills(targ, CLERIC_LEVEL_IND);
        init_skills(targ, WARRIOR_LEVEL_IND);
        return true;

    case occurIdle:
        return do_abilities(targ, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(targ, ch, fight, peace);

    default:
        return false;
    }

    return false;
}


/* Getting to astral plane */
#define BERRY_CHAR \
"\n\rMy, that berry had an unusual taste!\n\r\
...UHO..I dont feel so good.\n\r\
AARRRGGHHH!  You are torn out of reality as mortals know it.\n\r\
You drift aimlessly in nothingness, for what seems like days.\n\r\
When reality comes into focus...you are elsewhere?!?\n\r"

#define BERRY_ROOM \
"\n\rA strange fuzziness forms around $n!\n\r\
A tear in the fabric of reality appears above you...\n\r\
$n is sucked up into the tear!\n\r\
The tear disappears as quickly as it formed.\n\r\
$n IS GONE!!!\n\r"

#define BERRY_SHOUT \
"AARRRGGGGHHH, I'm being sucked in...."

bool astral_berry(obj_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    obj_data* berry;

    if (type != occurCommand || cmd != 12)
        return false;

    if(!(berry = get_obj_in_list_vis(ch, (const char*) arg, ch->carrying))) {
        send_to_char("You can't find it!\n\r", ch);
        return true;
    }

    if(!ObjHasProc(berry, astral_berry))
        return false;

    if(FIGHTING(ch)) {
        send_to_char("You're much too busy for that.\n\r", ch);
        return true;
    }

    do_eat(ch, (const char *) arg, 12);

    /* now let's see if they still have the object, if they do, for
       some reason they couldn't eat it */
    if(get_obj_in_list_vis(ch, (const char*) arg, ch->carrying) == berry)
        return true;

    /* looks like they managed to eat it, go ahead and transport them */
    send_to_char(BERRY_CHAR, ch);
    do_shout(ch, BERRY_SHOUT, 0);
    act(BERRY_ROOM, true, ch, 0, 0, TO_ROOM);
    char_from_room(ch);
    char_to_room(ch, ROOM_ASTRAL_ENTRY);
    do_look(ch, "", 15);

    return true;
}

bool mana_regen(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    if(type == occurIdle) {
        if (GET_MANA(targ) < GET_MAX_MANA(targ)) {
            use_mana(targ, -50);
            send_to_char("You regain mana!!\n\r", targ);
            act("$n rejuvenates!", true, targ, 0, 0, TO_ROOM);
            return true;
        }
    }

    return false;
}

void destroy_gate(char_data *gate) {
    char_data*	ch;

    if((ch = FindChar(gate->other_gate)) != NULL) {
        ch->other_gate = 0;	// prevent ugly recursion...
        destroy_gate(ch);
    }

    act("The gateway flares suddenly and then collapses in on itself!",
        false,gate,0,0,TO_ROOM);

    extract_char(gate);
}

bool gate_proc(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    int old_room, tar_room;
    char buf[256];
    char_data* other;

    switch(type) {
    case occurIdle:
        if(!FindChar(targ->other_gate) || targ->fighting)
            destroy_gate(targ);
        return true;

    case occurCommand:
        if (cmd!=7 && cmd!=15 && cmd!=166)
            return false;

        one_argument((const char *) arg, buf);
        if (!*buf)
            return false;

        if (targ != get_char_room_vis(ch, buf))
            return false;

        old_room = ch->in_room;
        tar_room = ch->in_room;

        if((other = FindChar(targ->other_gate)) != NULL &&
                real_roomp(other->in_room))
            tar_room = other->in_room;

        if (cmd==15 || cmd==166) {
            act("You shelter your eyes and peer into the gateway...",
                false,ch,0,0,TO_CHAR);
            act("$n shelters $s eyes and peers into the gateway.",
                true,ch,0,0,TO_ROOM);
            send_to_char(real_roomp(tar_room)->description, ch);
            list_char_in_room(real_roomp(tar_room)->people, ch);
        } else if(ch->fighting) {
            send_to_char("You're a little busy right now\n\r", ch);
        } else {
            act("You feel a violent lurch as you step into the gateway...",
                false,ch,0,0,TO_CHAR);
            act("There is a surge of energy as $n steps into the gateway...",
                true,ch,0,0,TO_ROOM);
            char_from_room(ch);
            char_to_room(ch, tar_room);
            act("You stagger as you suddenly arrive at the other end...",
                false,ch,0,0,TO_CHAR);
            act("There is a surge of energy as $n suddenly appears...",
                true,ch,0,0,TO_ROOM);
            if(sp->extra == SKILL_LESSER_GATE)
                destroy_gate(targ);
            do_look(ch, "", 0);
        }

        if (IS_SET(real_roomp(ch->in_room)->room_flags, DEATH) &&
                !IS_IMMORTAL(ch))
            do_death_trap(ch);

        return true;

    default:
        return false;
    }

    return false;
}

