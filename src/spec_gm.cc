/*
 * Copr. 1995-9 David W. Berry -- All Rights Reserved
 *
 *  $Author: smith $
 *  $Date: 2002/01/18 15:54:51 $
 *  $Revision: 1.42 $
 */

#include "system.h"

#include <cctype>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "comm.h"
#include "find.h"
#include "spec.h"
#include "spells.h"
#include "util_str.h"
#include "constants.h"
#include "utility.h"
#include "multiclass.h"
#include "act.h"
#include "util_num.h"
#include "utils.h"
#include "util_mem.h"
#include "engine.h"
#include "hero.h"
#include "channels.h"
#include "sblock.h"
#include "skill_sorter.h"

void ShowPracs(struct char_data* ch, int max, int clss);
void PracSpell(struct char_data* ch, int max, int clss, char* arg);
int GainLevel(struct char_data *ch, int clss, struct char_data* mast);

/*************************/
/*** Guildmaster procs ***/
/*************************/

int GuildMaster(struct char_data* mast, struct char_data* ch,
                OccurType type, int cmd, char* arg, int clss,
                int fight[][MAX_SET_SIZE], int peace[][MAX_SET_SIZE]) {
    switch(type) {
    case occurCreate:
        init_atts(mast, 100, 100);
        init_skills(mast, clss);
        return TRUE;

    case occurIdle:
        return do_abilities(mast, NULL, fight, peace);

    case occurCombat:
    case occurFume:
        return do_abilities(mast, ch, fight, peace);

    case occurCommand: {
            int	mask = 1 << clss;
            int max = GET_LEVEL(mast, clss);

            if(cmd != 243 && cmd != 170 && cmd != 164)
                return FALSE;

            if(!mast ||
                    check_soundproof(ch) ||
                    !ch->skills ||
                    !HasClass(ch, mask))
                return FALSE;

            if(!HasClass(mast, mask))
                max = GET_MAX_LEVEL(mast);

            if(max < 50)
                max -= 10;
            else
                max = MAX_LEVEL;

            switch(cmd) {
            case 243:		/* gain */
                if(GET_LEVEL(ch, clss) < max)
                    GainLevel(ch, clss, mast);
                else
                    send_to_char("I cannot train you.\n\r", ch);
                break;

            case 170:
            case 164:		/* practice */
                while(*arg && *arg == ' ')
                    arg++;
                if(!*arg)
                    ShowPracs(ch, max, clss);
                else {
                    // unhide the character (since practice command not unhiding them)
                    unhide(ch);
                    PracSpell(ch, max, clss, arg);
                }
                break;
            }
            return TRUE;
        }
        break;
    }

    return FALSE;
}

int GainLevel(struct char_data *ch, int clss, struct char_data* mast) {
    if (IS_NPC(ch)) {
        send_to_char(
            "Perhaps you should return to your original form first.\n\r", ch);
        return TRUE;
    }

    if(GET_LEVEL(ch, clss) == MAX_LEVEL) {
        send_to_char("You've learned all there is to learn.\n\r", ch);
        return TRUE;
    }

    experience_t exp = EXP_TO_LEVEL(ch, GET_LEVEL(ch, clss) + 1);

    if (GET_EXP(ch) < exp) {
        send_to_char("You haven't got enough experience!\n\r",ch);
        return TRUE;
    }

    GET_EXP(ch) -= exp;

    send_to_char("You raise a level\n\r", ch);
    advance_level(ch, clss);

    {
        char	buf[256];
        snprintf(buf, sizeof(buf),  "%s, congratulations on your advancement!",
                 GET_NAME(ch));
        do_comm(mast, buf, 416);
    }

    add_char_to_hero_list(ch);

    do_save(ch, "", 0);

    return TRUE;
}

void ShowPracs(struct char_data* ch, int max, int clss) {
    int level = GET_LEVEL(ch, clss);

    if(level < max)
        max = level;

    print_ch(ch, "You have %d practice sessions left.\n\r\n\r",
             ch->spells_to_learn);

    sorted_skills	skills(clss, max, true);
    int			type = 0;

    while(!skills.empty()) {
        spell_info*	spell = skills.top();
        skills.pop();

        if(spell->type() != type) {
            print_ch(ch, "\n\rYou can practice the following %ss:\n\r",
                     spell->stype());
            type = spell->type();
        }

        if(spell->CanLearn(ch))
            print_ch(ch,"[%d] %s (%s)\n\r",
                     spell->min_level[clss], spell->name,
                     how_good(ch->skills[spell->skill].learned));
    }
}

void PracSpell(struct char_data* ch, int max, int clss, char* arg) {
    struct spell_info* spell;
    int percent, number;

    if(IS_NPC(ch)) {
        send_to_char("I don't teach monsters.\n\r", ch);
        return;
    }

    if(!(spell = locate_spell(arg, FALSE)) ||
            (spell->min_level[clss] > max) ||
            (spell->targets & TAR_NOTEACH)) {
        send_to_char("I don't know of that skill\n\r", ch);
        return;
    }

    if(!spell->min_level[clss] ||
            spell->min_level[clss] > GET_LEVEL(ch, clss)) {
        send_to_char("You don't know of that skill\n\r", ch);
        return;
    }

    if(ch->spells_to_learn <= 0) {
        send_to_char("You don't seem to be able to practice now.\n\r", ch);
        return;
    }

    number = spell->skill;

    /* Certain skills and spells may only be learned in the guild */
    max = SkillCap(ch, number);

    if(ch->skills[number].learned >= max) {
        send_to_char("I can teach you no more, you are as learned as can be.\n\r", ch);
        return;
    }

    send_to_char("You practice a while...\n\r", ch);
    ch->spells_to_learn--;

    percent = ch->skills[number].learned + int_app[GET_INT(ch)].learn;
    ch->skills[number].learned = min(max, percent);

    if (ch->skills[number].learned >= max)
        send_to_char("You are now learned in this area.\n\r", ch);
}

/*** smart procs for guildmasters ***/

int mage_guildmasters(struct char_data *targ, struct char_data *ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_ICE_STORM, SPELL_CHAIN_ELECTROCUTION, SPELL_ACID_RAIN,
                                            SPELL_LAVA_STORM, 0},
                                           {SPELL_DISPEL_MAGIC, 0},
                                           {SPELL_ELECTRIC_FIRE, SPELL_ACID_BLAST, SPELL_FIREBALL,
                                            SPELL_FROST_CLOUD, 0},
                                           {SPELL_CHILL_TOUCH, SPELL_BURNING_HANDS, SPELL_SHOCKING_GRASP,
                                            SPELL_ENERGY_DRAIN, SPELL_ELECTROCUTE, SPELL_FIRE_WIND,
                                            SPELL_FLAMESTRIKE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_FIRESHIELD, SPELL_STONE_FIST, 0},
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       MAGE_LEVEL_IND, fight, peace);
}

int cleric_guildmasters(struct char_data *targ, struct char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_POISON_GAS, 0},
                                           {SPELL_DISPEL_MAGIC, 0},
                                           {SPELL_HARMFUL_TOUCH, SPELL_WITHER, SPELL_RUPTURE, SPELL_IMPLODE,
                                            SPELL_DISINTEGRATE, 0},
                                           {SPELL_PARALYSIS, SPELL_WEAKNESS, SPELL_BLINDNESS, SPELL_POISON,
                                            SPELL_CURSE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_SANCTUARY, 0},
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS,
                                            SPELL_CURE_CRITIC, SPELL_HEAL, SPELL_REMOVE_CURSE, 0},
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       CLERIC_LEVEL_IND, fight, peace);
}

int thief_guildmasters (struct char_data *targ, struct char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_BACKSTAB, SKILL_CIRCLE, 0},
                                           {SKILL_DISARM, SKILL_KICK, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_HIDE, SKILL_SNEAK, 0},
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       THIEF_LEVEL_IND, fight, peace);
}

int warrior_guildmasters (struct char_data *targ, struct char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_BERSERK, 0},
                                           {SKILL_BASH, SKILL_KICK, SKILL_DISARM, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       WARRIOR_LEVEL_IND, fight, peace);
}

int paladin_guildmasters(struct char_data *targ, struct char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_BASH, SKILL_KICK, SKILL_HOLY_WARCRY, SKILL_DISARM, 0},
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_CRITIC,
                                            SPELL_CURE_SERIOUS, SKILL_LAY_ON_HANDS, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS,
                                            SPELL_CURE_CRITIC, SKILL_LAY_ON_HANDS, 0},
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       PALADIN_LEVEL_IND, fight, peace);
}

int druid_guildmasters (struct char_data *targ, struct char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SPELL_CREEPING_DOOM, SPELL_GEYSER, SPELL_EARTHQUAKE,
                                            SPELL_WIND_STORM, 0},
                                           {SPELL_CALL_LIGHTNING, SPELL_THORN, SPELL_VINE, SPELL_SUNRAY,
                                            SPELL_FAERIE_FIRE, SPELL_ANSUM, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_CAMOUFLAGE, 0},
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       DRUID_LEVEL_IND, fight, peace);
}

int psi_guildmasters (struct char_data *targ, struct char_data *ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_PSIONIC_BLAST, SKILL_THOUGHT_THROW,
                                            SPELL_FEAR, SKILL_PHANTASMAL, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_THOUGHT_FORTRESS, SKILL_SPELL_SHIELD,
                                            SKILL_ILLUSIONARY_SHROUD, SKILL_INVIS, 0},
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       PSI_LEVEL_IND, fight, peace);
}

int ranger_guildmasters (struct char_data *targ, struct char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp) {
    static int fight[][MAX_SET_SIZE] = {
                                           {SKILL_THRUST, SKILL_KICK, SPELL_WEB, SPELL_FAERIE_FIRE, 0},
                                           {0}
                                       };
    static int peace[][MAX_SET_SIZE] = {
                                           {SKILL_CAMOUFLAGE, 0},
                                           {0}
                                       };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       RANGER_LEVEL_IND, fight, peace);
}

int shifter_guildmasters (struct char_data *targ, struct char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp) {
    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       SHIFTER_LEVEL_IND, NULL, NULL);
}

int bard_guildmasters (struct char_data *targ, struct char_data *ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp) {
    return GuildMaster(targ, ch, type, cmd, (char *) arg,
                       BARD_LEVEL_IND, NULL, NULL);
}


void do_practice(COMMAND_ARGS) {
    int clss;
    string_block sb;

    for ( ; isspace(*argument); argument++)
        ;

    if (!argument || (clss = WhichClass(*argument)) < 0) {
        send_to_char("Which class? Try <m|c|w|t|p|d|s|r|h|b>\n\r",ch);
        return;
    }

    sorted_skills	skills(clss, -1, true);
    int			type = 0;

    while(!skills.empty()) {
        spell_info*	spell = skills.top();
        skills.pop();

        if(spell->targets & TAR_RACIAL)
            continue;

        if(type != spell->type()) {
            sb.printf("\n\r%s have the following %ss:\n\r",
                      pc_class_plurals[clss], spell->stype());
            sb.printf("Level  %s\n\r", spell->stype());
            type = spell->type();
        }

        if(GET_LEVEL(ch, clss))
            sb.printf("[%2d]   %-20s (%s)\n\r",
                      spell->min_level[clss], spell->name,
                      how_good(ch->skills[spell->skill].learned));
        else
            sb.printf("[%2d]   %-20s\n\r",
                      spell->min_level[clss], spell->name);
    }

    sb.append("\n\r");

    sb.page_string(ch);
}

