/**************************************************************************
*  file: newspells.c , Implementation of spells.          Forbidden Lands *
*  Usage : The actual effect of magic.                    (DIKUMUD)       *
*
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information.
*  Copyright (C) 1995-1999 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/09 14:23:27 $
*  $Revision: 1.51 $
************************************************************************* */

#include "config.h"

#include <cstdio>

#include "structs.h"
#include "comm.h"
#include "db.h"
#include "interp.h"
#include "spells.h"
#include "handler.h"
#include "spell_proc.h"
#include "spell_util.h"
#include "multiclass.h"
#include "act.h"
#include "constants.h"
#include "find.h"
#include "spelltab.h"
#include "utility.h"
#include "util_str.h"
#include "magicutils.h"
#include "utils.h"
#include "vnum.h"
#include "fight.h"
#include "periodic.h"
#include "util_num.h"

#include <cassert>

class SPELL_CLASS(knock) : public SpellInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(knock)(void)
            : SpellInfo("knock", SPELL_KNOCK, 12, 10,
                WHILE_STANDING, TAR_IGNORE, levels) {}

    void cast(byte level, struct char_data *ch, const char *arg, int type,
              struct char_data *tar_ch, struct obj_data *tar_obj) {
        int door, other_room;
        struct room_direction_data *back;
        struct obj_data *obj;
        const char* error;

        switch(type) {
        case SPELL_TYPE_SPELL:
        case SPELL_TYPE_SCROLL:
        case SPELL_TYPE_WAND: {

                if((error = find_container(ch, arg, &obj, &door)) != NULL)
                    send_to_char(error, ch);
                else if(obj) {
                    if (obj->type_flag != ITEM_CONTAINER) {
                        print_ch(ch,"%s is not a container.\n\r ",OBJ_NAME(obj));
                    } else if (!IS_SET(obj->value[1], CONT_CLOSED)) {
                        print_ch(ch, "Silly! %s isn't even closed!\n\r ",
                                 OBJ_NAME(obj));
                    } else if (obj->value[2] < 0) {
                        print_ch(ch,"%s doesn't have a lock...\n\r",OBJ_NAME(obj));
                    } else if (!IS_SET(obj->value[1], CONT_LOCKED)) {
                        print_ch(ch,"Hehe.. %s wasn't even locked.\n\r",OBJ_NAME(obj));
                    } else if (IS_SET(obj->value[1], CONT_PICKPROOF)) {
                        print_ch(ch,"%s resists your magic.\n\r",OBJ_NAME(obj));
                    } else {
                        REMOVE_BIT(obj->value[1], CONT_LOCKED);
                        send_to_char("<Click>\n\r", ch);
                        act("$n magically opens $p", FALSE, ch, obj, 0, TO_ROOM);
                    }
                    return;
                } else if(door >= 0) {
                    struct room_direction_data* exit =
                                    EXIT(real_roomp(ch->in_room), door);
                    if (!IS_SET(exit->exit_info, EX_ISDOOR))
                        send_to_char("That's absurd.\n\r", ch);
                    else if (!IS_SET(exit->exit_info, EX_CLOSED))
                        send_to_char("You realize that the door is already open.\n\r", ch);
                    else if (exit->key < 0)
                        send_to_char("You can't seem to spot any lock to pick.\n\r", ch);
                    else if (!IS_SET(exit->exit_info, EX_LOCKED))
                        send_to_char("Oh.. it wasn't locked at all.\n\r", ch);
                    else if (IS_SET(exit->exit_info, EX_PICKPROOF))
                        send_to_char("You seem to be unable to knock this...\n\r", ch);
            else {
                        REMOVE_BIT(exit->exit_info, EX_LOCKED);
                        if (exit->keyword)
                            act("$n magically opens the lock of the $F.", 0, ch, 0,
                                exit->keyword, TO_ROOM);
                        else
                            act("$n magically opens the lock.", TRUE, ch, 0, 0, TO_ROOM);
                        send_to_char("The lock quickly yields to your skills.\n\r", ch);
                        if ((other_room = exit->to_room) != NOWHERE)
                            if ((back = real_roomp(other_room)->dir_option[rev_dir[door]]) != 0)
                                if (back->to_room == ch->in_room)
                                    REMOVE_BIT(back->exit_info, EX_LOCKED);
                    }
                }
            }
            break;
        default:
            log("serious error in Knock.");
            break;
        }
    }
};
REGISTER_SPELL(knock, 22, 0, 0, 0, 0, 0, 0, 0, 0, 0);

class SPELL_CLASS(creation) : public SpellInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(creation)(void)
            : SpellInfo("minor creation", SPELL_MINOR_CREATE, 12, 20,
                WHILE_STANDING, TAR_IGNORE, levels) {}

    void cast(byte level, struct char_data *ch, const char *arg, int type,
              struct char_data *tar_ch, struct obj_data *tar_obj) {
        char buffer[MAX_STRING_LENGTH];
        int obj;
        struct obj_data *o;

        one_argument(arg,buffer);

        if (!str_cmp(buffer, "sword"))
            obj = LONG_SWORD;
        else if (!str_cmp(buffer, "shield"))
            obj=SHIELD;
        else if (!str_cmp(buffer, "bag"))
            obj=BAG;
        else if (!str_cmp(buffer, "barrel"))
            obj=WATER_BARREL;
        else if (!str_cmp(buffer, "food"))
            obj=MUSHROOM;
        else {
            send_to_char("That is beyond your powers to create.\n\r", ch);
            return;
        }

        if (!(o=make_object(obj, VIRTUAL))) {
            log ("screwup in minor create spell.");
            send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
            return;
        }

        obj_to_char(o, ch);

        act("$n waves $s hands and $p suddenly appears.",
            TRUE,ch,o,0,TO_ROOM);
        act("You wave your hands and $p suddenly appears.",
            FALSE,ch,o,0,TO_CHAR);
    }
};
REGISTER_SPELL(creation, 18, 0, 0, 0, 0, 0, 0, 0, 0, 0);

struct PolyType {
    char *name;
    int  level;
    int  number;
};

int FindPoly(const char* name, int level, const PolyType* iChoices) {
    int x, index;

    if(*name) {
        for(x = 0 ; iChoices[x].name ; ++x)
            if(isname(name, iChoices[x].name) &&
                    iChoices[x].level <= level)
                break;

        if (!iChoices[x].name)
            return 0;

        return iChoices[x].number;
    } else {
        for(x = 0, index = 0 ; iChoices[x].name ; ++x)
            if(iChoices[x].level <= level)
                index = x;
            else
                break;

        return iChoices[index].number;
    }

    return 0;
}


class SPELL_CLASS(poly_self) : public SpellInfo {
    const PolyType*	mChoices;

public:
    SPELL_CLASS(poly_self)(const char* iName, int iSkill, int iBeats,
                           int iMana, int iMinPos, int iFlags,
                           byte* iLevels, const PolyType* iChoices)
            : SpellInfo(iName, iSkill, iBeats, iMana, iMinPos, iFlags, iLevels) {
        mChoices = iChoices;
    }

    void cast(byte level, struct char_data *ch, const char *arg, int type,
              struct char_data *tar_ch, struct obj_data *tar_obj) {
        char buffer[40];
        int vnum;
        struct char_data *mob;

        one_argument(arg, buffer);

        if (IS_NPC(ch)) {
            send_to_char("You don't really want to do that.\n\r",ch);
            return;
        }

        if (type != SPELL_TYPE_SPELL) {
            log("illegal call to polymorph");
            return;
        }

        if(!(vnum = FindPoly(buffer, GET_MAX_LEVEL(ch), mChoices))) {
            send_to_char("Could not find anything like that.\n\r", ch);
            return;
        }

        if (!(mob=make_mobile(vnum, VIRTUAL))) {
            log ("screwup in polymorph spell.");
            send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
            return;
        }

        polymorph(ch, mob);
    }

    void polymorph(struct char_data *ch, struct char_data *mob) {
        char buf[256];
        int room = ch->in_room;

        assert(ch);

        if(!ch->desc)
            return;

        /* stop following whomever we were */
        if (ch->master)
            stop_follower(ch, false);
        stop_all_followers(ch);

        /*
         *  set saving throws, etc of mob
         *  Do it before switchstuff, so that affects get
         *  transfered properly for expiration
         */
        mob->damnodice=1;
        mob->damsizedice=2;
        mob->armor=default_ac(mob);
        mob->hitroll=mob->damroll=0;
        mob->apply_saving_throw[0]=0;
        mob->apply_saving_throw[1]=0;
        mob->apply_saving_throw[2]=0;
        mob->apply_saving_throw[3]=0;
        mob->apply_saving_throw[4]=0;

        /* give all the chars eq/etc to the poly */
        SwitchStuff(ch, mob);

        /* stat the poly eating */
        start_eating(mob);

        /* combine names of poly and player */
        snprintf(buf, sizeof(buf), "%s %s", GET_IDENT(mob), GET_IDENT(ch));
        mob->name = buf;

        /* set the polymorphed flag on the player */
        mob->mob_act=0;
        SET_BIT(mob->mob_act, ACT_ISNPC);
        SET_BIT(mob->mob_act, ACT_POLYSELF);

        SET_POS(mob, POSITION_STANDING);

        /* set new hp proportional to old */
        mob->hit = bound(1,
                         ((mob->max_hit * GET_HIT(ch)) /
                          (GET_MAX_HIT(ch) ? GET_MAX_HIT(ch) : 1)),
                         (int) mob->max_hit);

        use_mana(mob, 30);

        /* bring the poly form into the room */
        char_to_room(mob, room);

        /* tell everybody about it */

        act("$n's flesh melts and flows into the shape of $N",
            TRUE,ch,0,mob,TO_ROOM);
        act("Your flesh melts and flows into the shape of $N",
            TRUE,ch,0,mob,TO_CHAR);

        /* switch into the mob */
        push_character(ch, mob);

        /* put the char's original form in storage */
        char_from_room(ch);
        char_to_room(ch, ROOM_STORAGE);

        WAIT_STATE(mob, PULSE_VIOLENCE*2);
    }
};

static const struct PolyType PolyList[] = {
            {"hawk", 8, MOB_FIRST_POLY
            }
            ,
            {"enfan", 10, MOB_FIRST_POLY + 1},
            {"ogre", 15, MOB_FIRST_POLY + 2},
            {"salamander", 20, MOB_FIRST_POLY + 3},
            {"minotaur", 25, MOB_FIRST_POLY + 4},
            {"troglodyte", 30, MOB_FIRST_POLY + 5},
            {"troll", 35, MOB_FIRST_POLY + 6},
            {"drow", 40, MOB_FIRST_POLY + 7},
            {"golem", 45, MOB_FIRST_POLY + 8},
            {"mindflayer", 50, MOB_FIRST_POLY + 9},
            {0, 0, 0},
        };

static byte poly_self_levels[NCLASS] = { 8, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static SPELL_CLASS(poly_self)	poly_self_register(
    "polymorph self", SPELL_POLY_SELF, 12, 30,
    WHILE_STANDING, TAR_IGNORE, poly_self_levels, PolyList
);

class SPELL_CLASS(tree) : public SPELL_CLASS(poly_self) {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(tree)(void)
            : SPELL_CLASS(poly_self)("tree", SPELL_TREE, 12, 30,
                             WHILE_STANDING, TAR_IGNORE, levels, NULL) {}

    void cast(byte level, struct char_data *ch, const char *arg, int type,
              struct char_data *tar_ch, struct obj_data *tar_obj) {
        struct char_data *mob;

        if (IS_NPC(ch)) {
            send_to_char("You don't really want to do that.\n\r",ch);
            return;
        }

        if (!wilderness(ch)) {
            send_to_char(
                "You must be in the wilderness to become one of nature's creations.\n\r",ch);
            return;
        }

        if (type != SPELL_TYPE_SPELL) {
            log("illegal call to tree");
            return;
        }

        if (!(mob=make_mobile(MOB_TREE_POLY, VIRTUAL))) {
            log ("screwup in tree spell.");
            send_to_char(
                "This spell is experiencing technical difficulty.\n\r", ch);
            return;
        }

        /* give 'em appropriate hit pts. */
        int lev = GET_MAX_LEVEL(ch);

        mob->max_hit = dice(min(lev, 25), 8) + lev * 4;

        polymorph(ch, mob);

        /* this has to be done >after< the poly because poly resets */
        mob->hit = GET_MAX_HIT(mob);
        mob->abilities.str = min(25, 10 + lev / 5);
        mob->mult_att = bound(1, lev / 12 + 1, 5);
        mob->damnodice = min(5, (lev / 10) + 1);
        mob->damsizedice = min(6, (lev / 10) + 2);
        mob->hitroll = min(50, lev) + number(0, 4);
        mob->damroll = min(50, lev) + number(0, 4);
        mob->armor = max(-200, 200 - (lev * 6));
    }
};
REGISTER_SPELL(tree, 0, 0, 0, 0, 0, 8, 0, 0, 0, 0);

class SPELL_CLASS(summoning) : public SpellInfo {
public:
    SPELL_CLASS(summoning)(const char* iName,
                           int iNumber,
                           int iBeats,
                           int iMana,
                           int iMinPos,
                           int iFlags,
                           byte* iLevels,
                           const PolyType* iChoices)
            : SpellInfo(iName, iNumber, iBeats, iMana, iMinPos, iFlags, iLevels) {
        mChoices = iChoices;
    }

    void cast(byte level, struct char_data *ch, const char *arg, int type,
              struct char_data *tar_ch, struct obj_data *tar_obj) {
        int vnum;
        char buffer[40];

        if(!CountFollowers(ch, NULL))
            return;

        if(summon_check(ch))
            return;

        one_argument(arg, buffer);

        if(skill == SPELL_ANSUM && !wilderness(ch)) {
            send_to_char (
                "You must be in the wilderness to summon your animals friends.\n\r",ch);
            return;
        }

        if(!(vnum = FindPoly(buffer, GET_MAX_LEVEL(ch), mChoices))) {
            send_to_char("Could not find anything like that.\n\r", ch);
            return;
        }

        summon(GET_MAX_LEVEL(ch), ch, type, vnum);
    }

    char_data* summon(byte level, char_data *ch, int type, int vnum) {
        char_data* victim;

        assert(ch);
        assert(level >= 0);

        if(!(victim = make_mobile(vnum, VIRTUAL))) {
            log("bad mob vnum in summoning::summon");
            return NULL;
        }

        if (IS_SET(victim->mob_act, ACT_HUGE) &&
                IS_SET(real_roomp(ch->in_room)->room_flags, INDOORS)) {
            send_to_char("It's way too big to fit in this room!\n\r", ch);
            extract_char(victim);
            return NULL;
        }

        char_to_room(victim, ch->in_room);

        act("$n waves $s hand, and $N appears!",
            FALSE, ch, 0, victim, TO_ROOM);
        act("You wave your hand, and $N appears!",
            FALSE, ch, 0, victim, TO_CHAR);

        /* make the pet charmed */
        MakeCharmed(ch, victim, level, skill, -4, FALSE);

        victim->exp = 0;

        return victim;
    }

private:
    const PolyType* mChoices;
};


const struct PolyType monsum_list[] = {
                                          { "goblin",		5, MOB_FIRST_MONSUM
                                          },
                                          { "orc",		10, MOB_FIRST_MONSUM + 1 },
                                          { "kobold",		15, MOB_FIRST_MONSUM + 2 },
                                          { "bugbear",	20, MOB_FIRST_MONSUM + 3 },
                                          { "cockatrice",	25, MOB_FIRST_MONSUM + 4 },
                                          { "griffon",	30, MOB_FIRST_MONSUM + 5 },
                                          { "behir",		50, MOB_FIRST_MONSUM + 6 },
                                          { 0 }
                                      };
static byte monsum_levels[NCLASS] = { 5, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
static SPELL_CLASS(summoning) monsum_register(
    "monsum", SPELL_MONSUM, 12, 20,
    WHILE_STANDING | whFighting, TAR_IGNORE,
    monsum_levels, monsum_list
);


static const struct PolyType ansum_list[] = {
            { "fox",		5,  MOB_FIRST_ANSUM + 0
            },
            { "owl",		10, MOB_FIRST_ANSUM + 1 },
            { "stag",		15, MOB_FIRST_ANSUM + 2 },
            { "cougar",		20, MOB_FIRST_ANSUM + 3 },
            { "grizzly",	25, MOB_FIRST_ANSUM + 4 },
            { "treant",		30, MOB_FIRST_ANSUM + 5 },
            { "giant",		50, MOB_FIRST_ANSUM + 6 },
            { 0 }
        };
static byte ansum_levels[NCLASS] = { 0, 0, 0, 0, 0, 5, 0, 0, 0, 0 };
static SPELL_CLASS(summoning) ansum_register(
    "ansum", SPELL_ANSUM, 12, 25,
    WHILE_STANDING | whFighting, TAR_IGNORE,
    ansum_levels, ansum_list
);


class SPELL_CLASS(conjure_elemental) : public SPELL_CLASS(summoning) {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(conjure_elemental)(void)
            : SPELL_CLASS(summoning)("conjure elemental", 93, 12, 20,
                             WHILE_STANDING, TAR_IGNORE, levels, NULL) {}

    void cast(byte level, struct char_data *ch, const char *arg,
              int type, struct char_data *tar_ch,
              struct obj_data *tar_obj)	{
        char buffer[40];
        int mob, obj;
        struct obj_data *sac;

        one_argument(arg,buffer);

        if (!str_cmp(buffer, "fire")) {
            mob = FIRE_ELEMENTAL;
            obj = RED_STONE;
        } else if (!str_cmp(buffer, "water")) {
            mob = WATER_ELEMENTAL;
            obj = PALE_BLUE_STONE;
        } else if (!str_cmp(buffer, "air")) {
            mob = AIR_ELEMENTAL;
            obj = CLEAR_STONE;
        } else if (!str_cmp(buffer, "earth")) {
            mob = EARTH_ELEMENTAL;
            obj = GREY_STONE;
        } else {
            send_to_char("There are no elementals of that type available.\n\r", ch);
            return;
        }

        if (!ch->equipment[WEAR_OFFHAND]) {
            send_to_char("You must be holding the correct elemental stone.\n\r",ch);
            return;
        }

        sac = unequip_char(ch, WEAR_OFFHAND);
        if (sac) {
            obj_to_char(sac, ch);
            if (ObjVnum(sac) != obj) {
                send_to_char("You must have the correct elemental stone to do this.\n\r",ch);
                return;
            }

            extract_obj(sac);

            char_data* victim = summon(GET_MAX_LEVEL(ch), ch, type, mob);
            if(victim) {
                victim->level[WARRIOR_LEVEL_IND] = GET_MAX_LEVEL(ch);
                SET_MAX_LEVEL(victim);
                SET_MOB_LEVEL(victim);
                SetRacialAttribs(victim);
                victim->max_hit = victim->hit = dice(GET_MAX_LEVEL(ch), 20);
                victim->exp = 0;
            }
        } else {
            send_to_char("You must be holding the correct elemental stone..\n\r",ch);
            return;
        }
    }
};
REGISTER_SPELL(conjure_elemental, 12, 0, 0, 0, 0, 24, 0, 0, 0, 0);


class SPELL_CLASS(control_weather) : public SpellInfo {
    static byte levels[NCLASS];
public:
    SPELL_CLASS(control_weather)(void)
            : SpellInfo("control weather", SPELL_CONTROL_WEATHER,
                24, 20, WHILE_STANDING, TAR_IGNORE, levels) {}

    void cast(byte level,struct char_data *ch, const char *arg, int type,
              struct char_data *tar_ch, struct obj_data *tar_obj) {
        char buffer[MAX_STRING_LENGTH];

        switch (type) {
        case SPELL_TYPE_SPELL:

            one_argument(arg,buffer);

            if (str_cmp("better",buffer) && str_cmp("worse",buffer)) {
                send_to_char("Do you want it to get better or worse?\n\r",ch);
                return;
            }
            if (!OUTSIDE(ch)) {
                send_to_char("You need to be outside.\n\r",ch);
                return;
            }

            if(!str_cmp("better",buffer)) {
                if (weather_info.sky == SKY_CLOUDLESS)
                    return;
                if (weather_info.sky == SKY_CLOUDY) {
                    send_to_outdoor("The clouds disappear.\n\r");
                    weather_info.sky=SKY_CLOUDLESS;
                }
                if (weather_info.sky == SKY_RAINING) {
                    if ((time_info.month>3)&&(time_info.month < 14))
                        send_to_outdoor("The rain has stopped.\n\r");
                    else
                        send_to_outdoor("The snow has stopped. \n\r");
                    weather_info.sky=SKY_CLOUDY;
                }
                if (weather_info.sky == SKY_LIGHTNING) {
                    if ((time_info.month>3)&&(time_info.month<14))
                        send_to_outdoor("The lightning has gone, but it is still raining.\n\r");
                    else
                        send_to_outdoor("The blizzard is over, but it is still snowing.\n\r");
                    weather_info.sky=SKY_RAINING;
                }
                return;
            } else {
                if (weather_info.sky == SKY_CLOUDLESS) {
                    send_to_outdoor("The sky is getting cloudy.\n\r");
                    weather_info.sky=SKY_CLOUDY;
                    return;
                }
                if (weather_info.sky == SKY_CLOUDY) {
                    if ((time_info.month > 3) && (time_info.month < 14))
                        send_to_outdoor("It starts to rain.\n\r");
                    else
                        send_to_outdoor("It starts to snow. \n\r");
                    weather_info.sky=SKY_RAINING;
                }
                if (weather_info.sky == SKY_RAINING) {
                    if ((time_info.month>3)&&(time_info.month < 14))
                        send_to_outdoor("You are caught in a lightning storm.\n\r");
                    else
                        send_to_outdoor("You are caught in a blizzard. \n\r");
                    weather_info.sky=SKY_LIGHTNING;
                }
                if (weather_info.sky == SKY_LIGHTNING) {
                    return;
                }

                return;
            }
            break;

        default:
            log("Serious screw-up in control weather!");
            break;
        }
    }
};
REGISTER_SPELL(control_weather, 0, 0, 0, 0, 0, 25, 0, 0, 0, 0);
