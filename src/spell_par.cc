/**************************************************************************
 *  file: spell_parser.c , Basic routines and parsing      Part of DIKUMUD *
 *  Usage : Interpreter of spells                                          *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1994-9 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/27 05:48:03 $
*  $Revision: 1.72 $
 ************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cassert>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "db.h"
#include "spells.h"
#include "handler.h"
#include "multiclass.h"
#include "spelltab.h"
#include "constants.h"
#include "utility.h"
#include "fight.h"
#include "act.h"
#include "sound.h"
#include "spec.h"
#include "modify.h"
#include "find.h"
#include "periodic.h"
#include "util_str.h"
#include "race.h"
#include "utils.h"
#include "util_mem.h"
#include "cmdtab.h"
#include "spell_util.h"
#include "sblock.h"
#include "util_num.h"

#define MANA_MU 1
#define MANA_CL 1

/* forward declarations */
bool CanLearn(char_data* ch, spell_info* spell);

/* 100 is the MAX_MANA for a character */
#define USE_MANA(ch, si) (si->min_usesmana)


int saving_para(char_data *ch) {
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
        save = min(save, 70 - GET_LEVEL(ch, MAGE_LEVEL_IND));
    if (HasClass(ch, CLASS_CLERIC))
        save = min(save, 75 - GET_LEVEL(ch, CLERIC_LEVEL_IND));
    if (HasClass(ch, CLASS_WARRIOR))
        save = min(save, 80 - GET_LEVEL(ch, WARRIOR_LEVEL_IND));
    if (HasClass(ch, CLASS_THIEF))
        save = min(save, 75 - GET_LEVEL(ch, THIEF_LEVEL_IND));
    if (HasClass(ch, CLASS_BARD))
        save = min(save, 75 - GET_LEVEL(ch, BARD_LEVEL_IND));
    if (HasClass(ch, CLASS_PALADIN))
        save = min(save, 80 - GET_LEVEL(ch, PALADIN_LEVEL_IND));
    if (HasClass(ch, CLASS_DRUID))
        save = min(save, 70 - GET_LEVEL(ch, DRUID_LEVEL_IND));
    if (HasClass(ch, CLASS_PSI))
        save = min(save, 70 - GET_LEVEL(ch, PSI_LEVEL_IND));
    if (HasClass(ch, CLASS_RANGER))
        save = min(save, 80 - GET_LEVEL(ch, RANGER_LEVEL_IND));
    if (HasClass(ch, CLASS_SHIFTER))
        save = min(save, 75 - GET_LEVEL(ch, SHIFTER_LEVEL_IND));

    return save;
}


int saving_rod(char_data *ch) {
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
        save = min(save, 80 - GET_LEVEL(ch, MAGE_LEVEL_IND));
    if (HasClass(ch, CLASS_CLERIC))
        save = min(save, 80 - GET_LEVEL(ch, CLERIC_LEVEL_IND));
    if (HasClass(ch, CLASS_WARRIOR))
        save = min(save, 80 - GET_LEVEL(ch, WARRIOR_LEVEL_IND));
    if (HasClass(ch, CLASS_THIEF))
        save = min(save, 80 - GET_LEVEL(ch, THIEF_LEVEL_IND));
    if (HasClass(ch, CLASS_BARD))
        save = min(save, 80 - GET_LEVEL(ch, BARD_LEVEL_IND));
    if (HasClass(ch, CLASS_PALADIN))
        save = min(save, 80 - GET_LEVEL(ch, PALADIN_LEVEL_IND));
    if (HasClass(ch, CLASS_DRUID))
        save = min(save, 80 - GET_LEVEL(ch, DRUID_LEVEL_IND));
    if (HasClass(ch, CLASS_PSI))
        save = min(save, 80 - GET_LEVEL(ch, PSI_LEVEL_IND));
    if (HasClass(ch, CLASS_RANGER))
        save = min(save, 80 - GET_LEVEL(ch, RANGER_LEVEL_IND));
    if (HasClass(ch, CLASS_SHIFTER))
        save = min(save, 80 - GET_LEVEL(ch, SHIFTER_LEVEL_IND));

    return save;
}


int saving_petri(char_data *ch) {
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
        save = min(save, 80 - GET_LEVEL(ch, MAGE_LEVEL_IND));
    if (HasClass(ch, CLASS_CLERIC))
        save = min(save, 75 - GET_LEVEL(ch, CLERIC_LEVEL_IND));
    if (HasClass(ch, CLASS_WARRIOR))
        save = min(save, 70 - GET_LEVEL(ch, WARRIOR_LEVEL_IND));
    if (HasClass(ch, CLASS_THIEF))
        save = min(save, 75 - GET_LEVEL(ch, THIEF_LEVEL_IND));
    if (HasClass(ch, CLASS_BARD))
        save = min(save, 75 - GET_LEVEL(ch, BARD_LEVEL_IND));
    if (HasClass(ch, CLASS_PALADIN))
        save = min(save, 70 - GET_LEVEL(ch, PALADIN_LEVEL_IND));
    if (HasClass(ch, CLASS_DRUID))
        save = min(save, 80 - GET_LEVEL(ch, DRUID_LEVEL_IND));
    if (HasClass(ch, CLASS_PSI))
        save = min(save, 80 - GET_LEVEL(ch, PSI_LEVEL_IND));
    if (HasClass(ch, CLASS_RANGER))
        save = min(save, 70 - GET_LEVEL(ch, RANGER_LEVEL_IND));
    if (HasClass(ch, CLASS_SHIFTER))
        save = min(save, 75 - GET_LEVEL(ch, SHIFTER_LEVEL_IND));

    return save;
}


int saving_breath(char_data *ch) {
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
        save = min(save, 75 - (GET_LEVEL(ch, MAGE_LEVEL_IND) >> 1));
    if (HasClass(ch, CLASS_CLERIC))
        save = min(save, 75 - GET_LEVEL(ch, CLERIC_LEVEL_IND));
    if (HasClass(ch, CLASS_WARRIOR))
        save = min(save, 70 - (3 * (GET_LEVEL(ch, WARRIOR_LEVEL_IND) >> 1)));
    if (HasClass(ch, CLASS_THIEF))
        save = min(save, 75 - GET_LEVEL(ch, THIEF_LEVEL_IND));
    if (HasClass(ch, CLASS_BARD))
        save = min(save, 75 - GET_LEVEL(ch, BARD_LEVEL_IND));
    if (HasClass(ch, CLASS_PALADIN))
        save = min(save, 70 - (3 * (GET_LEVEL(ch, PALADIN_LEVEL_IND) >> 1)));
    if (HasClass(ch, CLASS_DRUID))
        save = min(save, 80 - (GET_LEVEL(ch, DRUID_LEVEL_IND) >> 1));
    if (HasClass(ch, CLASS_PSI))
        save = min(save, 80 - (GET_LEVEL(ch, PSI_LEVEL_IND) >> 1));
    if (HasClass(ch, CLASS_RANGER))
        save = min(save, 70 - (3 * (GET_LEVEL(ch, RANGER_LEVEL_IND) >> 1)));
    if (HasClass(ch, CLASS_SHIFTER))
        save = min(save, 75 - GET_LEVEL(ch, SHIFTER_LEVEL_IND));

    return save;
}


int saving_spell(char_data *ch) {
    int save = 100;

    if (HasClass(ch, CLASS_MAGIC_USER))
        save = min(save, 75 - (3 * (GET_LEVEL(ch, MAGE_LEVEL_IND) >> 1)));
    if (HasClass(ch, CLASS_CLERIC))
        save = min(save, 75 - (3 * (GET_LEVEL(ch, CLERIC_LEVEL_IND) >> 1)));
    if (HasClass(ch, CLASS_WARRIOR))
        save = min(save, 75 - (GET_LEVEL(ch, WARRIOR_LEVEL_IND) >> 1));
    if (HasClass(ch, CLASS_THIEF))
        save = min(save, 75 - (GET_LEVEL(ch, THIEF_LEVEL_IND) >> 1));
    if (HasClass(ch, CLASS_BARD))
        save = min(save, 75 - (GET_LEVEL(ch, BARD_LEVEL_IND) >> 1));
    if (HasClass(ch, CLASS_PALADIN))
        save = min(save, 75 - GET_LEVEL(ch, PALADIN_LEVEL_IND));
    if (HasClass(ch, CLASS_DRUID))
        save = min(save, 75 - (3 * (GET_LEVEL(ch, DRUID_LEVEL_IND) >> 1)));
    if (HasClass(ch, CLASS_PSI))
        save = min(save, 75 - (3 * (GET_LEVEL(ch, PSI_LEVEL_IND) >> 1)));
    if (HasClass(ch, CLASS_RANGER))
        save = min(save, 75 - GET_LEVEL(ch, RANGER_LEVEL_IND));
    if (HasClass(ch, CLASS_SHIFTER))
        save = min(save, 75 - GET_LEVEL(ch, SHIFTER_LEVEL_IND));

    return save;
}


byte saving_throws(char_data *ch, byte type) {
    char buf[100];
    int save;
    int stat_mod[] = {
                         16,   14,   12,    10,    9,   /* 4  */
                         7,    4,    2,     1,    0,   /* 9  */
                         0,    0,    0,     0,    0,   /* 14 */
                         0,    0,   -1,    -2,   -3,   /* 19 */
                         -4,   -5,   -6,    -8,  -10,   /* 24 */
                         -12,   -13,  -14,   -15, -16,   /* 29 */
                         -20
                     };

    switch (type) {
    case SAVING_PARA:
        save = saving_para(ch);
        save += stat_mod[GET_WIS(ch)];
        break;
    case SAVING_ROD:
        save = saving_rod(ch);
        save += stat_mod[GET_WIS(ch)];
        break;
    case SAVING_PETRI:
        save = saving_petri(ch);
        save += stat_mod[GET_CON(ch)];
        break;
    case SAVING_BREATH:
        save = saving_breath(ch);
        save += stat_mod[GET_DEX(ch)];
        break;
    case SAVING_SPELL:
        save = saving_spell(ch);
        save += stat_mod[GET_INT(ch)];
        break;
    default:
        snprintf(buf, sizeof(buf),
                 "SYSERR: Invalid save type %d passed to saving_throws()",
                 type);
        log(buf);
        save = 100;
        break;
    }

    if (GET_POS(ch) < POSITION_RESTING)
        save += 20;

    return max(1, save);
}



int SPELL_LEVEL(char_data *ch, spell_info* spell) {
    int i, lev = 61, mask = 1;

    for(i = 0 ; i <= MAX_LEVEL_IND ; ++i, mask <<= 1) {
        if(HasClass(ch, mask) && (spell->min_level[i] < lev))
            lev = spell->min_level[i];
    }

    return lev;
}



/* Check if making CH follow VICTIM will create an illegal */
/* Follow "Loop/circle"                                    */
bool circle_follow(char_data *ch, char_data *victim) {
    char_data *k;

    for(k=victim; k; k= FindChar(k->master)) {
        if (k == ch)
            return true;
    }

    return false;
}

/* Called when stop following persons, or stopping charm */
/* This will NOT do if a character quits/dies!!          */
void stop_follower(char_data *ch, bool expire) {
    char_data* master = FindChar(ch->master);

    if (!master)
        return;

    act("You stop following $N.", false, ch, 0, master, TO_CHAR);
    if (IS_AFFECTED(ch, AFF_CHARM)) {
        act("$n no longer follows $N!",
            false, ch, 0, master, TO_ROOM);
        act("$n no longer follows you!",
            false, ch, 0, master, TO_VICT);
        if(!ch->fighting)
            ch->ordered_by=0;

        if(!expire)
            bit_affect_from_char(ch, AFF_CHARM);
    } else if (!IS_SET(ch->flags, PLR_STEALTH) &&
               !IS_SET(ch->mob_act, ACT_TRAILING)) {
        act("$n stops following $N.",
            false, ch, 0, master, TO_NOTVICT);
        act("$n stops following you.",
            false, ch, 0, master, TO_VICT);
    }

    GAMEDATAS::iterator it = find(master->followers.begin(),
                                   master->followers.end(),
                                   ch->Ident());
    if(it != master->followers.end())
        master->followers.erase(it);

    ch->master = 0;

    REMOVE_BIT(ch->affected_by, AFF_CHARM | AFF_GROUP);
    REMOVE_BIT(ch->mob_act, ACT_TRAILING);

    OccurToMob(ch, master, occurAbandon, 0, NULL);
}



/* Called when a character that follows/is followed dies */
void die_follower(char_data *ch) {
    if (ch->master) {
        stop_follower(ch, false);
    }

    // EACH_CHARACTER is the devil if you remove something mid-iteration
    for (;ch->followers.size()>=1;) {
        stop_follower( FindChar( ch->followers.back() ), false );
    }
}



/* Do NOT call this before having checked if a circle of followers */
/* will arise. CH will follow leader                               */
void add_follower(char_data *ch, char_data *leader, bool quiet) {
    assert(!ch->master);

    ch->master = leader->Ident();

    leader->followers.push_back(ch->Ident());

    act("You now follow $N.", false, ch, 0, leader, TO_CHAR);

    if(IS_AFFECTED(ch, AFF_GROUP))
        REMOVE_BIT(ch->affected_by, AFF_GROUP);

    if (!IS_SET(ch->flags, PLR_STEALTH) && !quiet) {
        act("$n starts following you.", true, ch, 0, leader, TO_VICT);
        act("$n now follows $N.", true, ch, 0, leader, TO_NOTVICT);
    }
}

void say_spell( char_data *ch, spell_info* spell) {
    char buf[MAX_STRING_LENGTH], splwd[MAX_BUF_LENGTH];
    char buf2[MAX_STRING_LENGTH];

    int j, offs;

    class syllable {
    public:
        char org[10];
        char repl[10];
    };

    syllable syls[] = {
                                 { " ", " "
                                 },
                                 { "ar", "abra"   },
                                 { "au", "kada"    },
                                 { "bless", "fido" },
                                 { "blind", "nose" },
                                 { "bur", "mosa" },
                                 { "cu", "judi" },
                                 { "ca", "jedi" },
                                 { "de", "oculo"},
                                 { "en", "unso" },
                                 { "light", "dies" },
                                 { "lo", "hi" },
                                 { "mor", "zak" },
                                 { "move", "sido" },
                                 { "ness", "lacri" },
                                 { "ning", "illa" },
                                 { "per", "duda" },
                                 { "ra", "gru"   },
                                 { "re", "candus" },
                                 { "son", "sabru" },
                                 { "se",  "or"},
                                 { "tect", "infra" },
                                 { "tri", "cula" },
                                 { "ven", "nofo" },
                                 {"a", "a"},{"b","b"},{"c","q"},{"d","e"},{"e","z"},{"f","y"},{"g","o"},
                                 {"h", "p"},{"i","u"},{"j","y"},{"k","t"},{"l","r"},{"m","w"},{"n","i"},
                                 {"o", "a"},{"p","s"},{"q","d"},{"r","f"},{"s","g"},{"t","h"},{"u","j"},
                                 {"v", "z"},{"w","x"},{"x","n"},{"y","l"},{"z","k"}, {"",""}
                             };

    strncpy(buf, "",sizeof(buf));
    strncpy(splwd, spell->name,sizeof(splwd));

    offs = 0;

    while(*(splwd+offs)) {
        for(j=0; *(syls[j].org); j++)
            if (strncmp(syls[j].org, splwd+offs, strlen(syls[j].org))==0) {
                strncat(buf, syls[j].repl,sizeof(buf));
                if (strlen(syls[j].org))
                    offs+=strlen(syls[j].org);
                else
                    ++offs;
            }
    }


    snprintf(buf2, sizeof(buf2), "$n utters the words, '%s'", buf);
    snprintf(buf, sizeof(buf), "$n utters the words, '%s'", (const char*) spell->name);

    CHAR_IN_GDLIST(temp_char, real_roomp(ch->in_room)->people)
        if(temp_char != ch) {
            /*
             **  Remove-For-Multi-Class
             */
            if (ch->clss == temp_char->clss)
                act(buf, false, ch, 0, temp_char, TO_VICT);
            else
                act(buf2, false, ch, 0, temp_char, TO_VICT);

    }
    END;
}

bool saves_spell(char_data *ch,
                 word save_type,
                 long immune_type) {
    int save;
    int tries = 1;

    if(immune_type) {
        if(IsImmune(ch, immune_type))	/* immune always saves */
            return true;
        if(IsResist(ch, immune_type))	/* resist gets more saves */
            tries *= 2;
        if(IsSusc(ch, immune_type))		/* suscept gets fewer saves */
            tries /= 2;
    }

    /* Negative apply_saving_throw makes saving throw better! */
    save = ch->apply_saving_throw[save_type] * 2;

    if (!IS_NPC(ch)) {
        /*
         **  Remove-For-Multi-Class
         */
        save += saving_throws(ch, save_type);
        if (IS_GOD(ch))
            return true;
    }

    save = min(max(5, save), 95);

    while(tries-- > 0) {
        if(save < number(1, 100))
            return true;
    }

    return false;
}

bool ImpSaveSpell(char_data *ch, word save_type,
                  int mod, long immune_type) {
    int save;
    int tries = 1;

    if(immune_type) {
        if(IsImmune(ch, immune_type))	/* immune always saves */
            return true;
        if(IsResist(ch, immune_type))	/* resist gets more saves */
            tries *= 2;
        if(IsSusc(ch, immune_type))		/* suscept gets fewer saves */
            tries /= 2;
    }

    /* Positive mod is better for save */

    /* Negative apply_saving_throw makes saving throw better! */

    save = ch->apply_saving_throw[save_type] - mod;


    if (!IS_NPC(ch)) {
        /*
         **  Remove-For-Multi-Class
         */
        save += saving_throws(ch, save_type);
        if (IS_GOD(ch))
            return true;
    }

    save = max(1, save);

    while(tries-- > 0) {
        if(save < number(1, 50))
            return true;
    }

    return false;
}



/* show the spells the player learned */

void do_myspells(COMMAND_ARGS) {
    string_block sb;
    spell_info::iterator i;

    if (!IS_PC(ch)) {
        send_to_char("You ain't nothin' but a hound-dog.\n\r", ch);
        return;
    }

    if (!IS_GOD(ch)) {
        if (BestMagicClass(ch) == WARRIOR_LEVEL_IND) {
            send_to_char("Think you had better stick to fighting...\n\r", ch);
            return;
        } else if (BestMagicClass(ch) == THIEF_LEVEL_IND) {
            send_to_char("Think you should stick to robbing and killing...\n\r", ch);
            return;
        }
    }

    for(i = spell_info::begin() ; i != spell_info::end() ; ++i) {
        spell_info* spell = *i;

        if (spell &&
                CanLearn(ch, spell) &&
                (GET_SKILL(ch, spell->skill) > 0) &&
                spell->type() == SPELL_TYPE_SPELL)
            sb.printf("%-20s  Mana: %3d, %s\n\r",
                      (const char*) spell->name, USE_MANA(ch, spell),
                      how_good(GET_SKILL(ch, spell->skill)));
    }

    sb.append("\n\r");
    sb.page_string(ch);
}

/* Assumes that *argument does start with first letter of chopped string */

void do_cast(COMMAND_ARGS) {
    game_data* target;
    char_data *tar_char;
    spell_info *spell;
    char	buffer[256];

    if (!IsHumanoid(ch) && !IS_IMMORTAL(ch) &&
            !(GET_RACE(ch) == RACE_TREANT && IS_SET(ch->mob_act, ACT_POLYSELF))) {
        send_to_char("Sorry, you don't have the right form for that.\n\r",ch);
        return;
    }

    if (IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char("Sorry, you can't pull your thoughts together.\n\r", ch);
        return;
    }

    if (!IS_IMMORTAL(ch)) {
        if (BestMagicClass(ch) == WARRIOR_LEVEL_IND) {
            send_to_char("Think you had better stick to fighting...\n\r", ch);
            return;
        } else if (BestMagicClass(ch) == THIEF_LEVEL_IND) {
            send_to_char("Think you should stick to robbing and killing...\n\r", ch);
            return;
        }
    }

    if (apply_soundproof(ch))
        return;

    argument = skip_spaces(argument);

    /* If there is no chars in argument */
    if (!(*argument)) {
        send_to_char("Cast which what where?\n\r", ch);
        return;
    }

    argument = get_quoted(argument, buffer);

    if (!*buffer) {
        send_to_char("Your lips do not move, no magic appears.\n\r",ch);
        return;
    }

    argument = skip_spaces(argument);

    {
        bool ambig = false;

        spell = spell_info::SpellByName(buffer, &ambig);

        if(ambig) {
            print_ch(ch, "'%s' is ambiguous, tell me more!\n\r", buffer);
            return;
        }
    }

    if(ch->skills.empty()) {
        send_to_char("You don't know much, do you?\n\r", ch);
    } else if(!spell ||
              IS_SET(spell->targets, TAR_SONG) ||
              IS_SET(spell->targets, TAR_SKILL)) {
        switch (number(1,5)) {
        case 1:
            send_to_char("Bylle Grylle Grop Gryf???\n\r", ch);
            break;
        case 2:
            send_to_char("Olle Bolle Snop Snyf?\n\r",ch);
            break;
        case 3:
            send_to_char("Olle Grylle Bolle Bylle?!?\n\r",ch);
            break;
        case 4:
            send_to_char("Gryffe Olle Gnyffe Snop???\n\r",ch);
            break;
        default:
            send_to_char("Bolle Snylle Gryf Bylle?!!?\n\r",ch);
            break;
        }
    } else if(!IS_SET(spell->minimum_position, 1 << GET_POS(ch))) {
        switch(GET_POS(ch)) {
        case POSITION_SLEEPING :
            send_to_char("You dream about great magical powers.\n\r", ch);
            break;
        case POSITION_RESTING :
            send_to_char("You can't concentrate enough while resting.\n\r",ch);
            break;
        case POSITION_SITTING :
            send_to_char("You can't do this sitting!\n\r", ch);
            break;
        default:
            send_to_char("It seems like you're in pretty bad shape!\n\r",ch);
            break;
        }
    } else if(MOUNTED(ch) && !IS_SET(spell->minimum_position, whMounted)) {
        send_to_char("You can't concentrate aboard this beast.\n\r", ch);
    } else if(FIGHTING(ch) && !IS_SET(spell->minimum_position, whFighting)) {
        send_to_char("You're a little busy right now.\n\r", ch);
    } else if(!IS_IMMORTAL(ch) && !CanLearn(ch, spell)) {
        send_to_char("Sorry, you can't do that.\n\r", ch);
    } else if((IS_SET(spell->targets, TAR_VIOLENT) &&
               check_peaceful(ch, "Impolite magic is banned here.\n\r")) ||
          !spell_target(ch, spell->targets, argument, &target)) {}
    else if(!IS_IMMORTAL(ch) &&
            (GET_MANA(ch) < USE_MANA(ch, spell))) {
        send_to_char("You can't summon enough energy to cast the spell.\n\r", ch);
    } else {
        say_spell(ch, spell);

        bool success = IS_IMMORTAL(ch) ? true :
                       number(1,101) <= GET_SKILL(ch, spell->skill);

        if (!IS_IMMORTAL(ch))
            WAIT_STATE(ch, spell->beats);
        tar_char=NULL;
        if(target&& typeid(*target)==typeid(char_data))
            tar_char=(char_data*) target;

        if(IS_SET(spell->targets, TAR_VIOLENT) && tar_char && tar_char != ch) {
            if(!ch->fighting)
                set_fighting(ch, tar_char);

            if(!tar_char->fighting) {
                player_attack(ch, tar_char);
                set_fighting(tar_char, ch);
            }
        }

        if (!success) {			/* 101% is failure */
            room_data*	rp = real_roomp(ch->in_room);

            send_to_char("You lost your concentration!\n\r", ch);
            use_mana(ch, USE_MANA(ch, spell) / 2);

            if(rp && !IS_SET(rp->room_flags, NO_MAGIC))
                LearnFromMistake(ch, spell->skill, 0);
        } else if(!check_nomagic(ch)) {
            send_to_char("Ok.\n\r",ch);

            spell->cast(GET_LEVEL(ch, BestMagicClass(ch)), ch,
                        argument, SPELL_TYPE_SPELL,
                        target);

            use_mana(ch, USE_MANA(ch, spell));
        }
    }
}

bool spell_target(char_data* ch,
                  int targets, const char* args,
                  game_data** target) {
    static char name[MAX_INPUT_LENGTH];

    *target = NULL;

    if(IS_SET(targets, TAR_IGNORE))
        return true;		/* no target is a good target */

    args = one_argument(args, name);

    if (*name) {
        if(IS_SET(targets, TAR_SELF_ONLY)) {
            if(get_char_room_vis(ch, name) != ch) {
                send_to_char("This may only be done to yourself.\n\r",ch);
                return false;
            }
            *target = ch;
        } else if(IS_SET(targets, TAR_CHAR_ROOM) &&
                  (*target = get_char_room_vis(ch, name))) {
            char_data* tar_ch = (char_data*) *target; // safe since get_char_room called.
            if((tar_ch != ch) &&		// not me
                    ((tar_ch)->attackers > 6 &&
                     ch->fighting != (tar_ch)->Ident())) {
                send_to_char("Too much fighting, you can't get a clear shot.\n\r", ch);
                return false;
            }
        } else if(IS_SET(targets, TAR_CHAR_WORLD) &&
              (*target = get_char_vis(ch, name))) {}
        else if(IS_SET(targets, TAR_OBJ_INV) &&
            (*target = get_obj_in_list_vis(ch, name, ch->carrying))) {}
        else if(IS_SET(targets, TAR_OBJ_ROOM) &&
                (*target = get_obj_in_list_vis(ch, name,
                                            real_roomp(ch->in_room)->contents))) {}
        else if(IS_SET(targets, TAR_OBJ_WORLD) &&
            (*target = get_obj_vis(ch, name))) {}
        else if(IS_SET(targets, TAR_OBJ_EQUIP) &&
            (*target = get_obj_in_equip_vis(ch, name))) {}
        else if (IS_SET(targets, TAR_ROOM)) 
            if (!str_cmp(name,"room"))
                *target = real_roomp(ch->in_room);
    } else if(IS_SET(targets, TAR_SELF_ONLY)) {
        *target = ch;
    } else if(IS_SET(targets, TAR_FIGHT_VICT) && ch->fighting) {
        *target = FindChar(ch->fighting);
    } else if (IS_SET(targets, TAR_DEFAULT_SELF)) {
        *target = ch;
    } else if (IS_SET(targets, TAR_DEFAULT_ROOM)) {
        *target = real_roomp(ch->in_room);
    } else if (targets < TAR_OBJ_INV) {
        send_to_char("Who should this be done to?\n\r", ch);
        return false;
    } else if(!IS_SET(targets, TAR_OBJ_OPTION)) {
        send_to_char("What should this be done to?\n\r", ch);
        return false;
    }
    
    if (*target && typeid(**target)==typeid(char_data))		/* if we're returning a character
        				   make sure it's ok to cast magic
        				   at them. */
    {
        char_data* tar_char = (char_data*) *target;
        if((tar_char != ch) &&
                !CanHurt(ch, tar_char) &&
                IS_SET(targets, TAR_VIOLENT)) {
            send_to_char("Leave the gods alone!\n\r", ch);
            return false;
        }

        if (IS_SET((tar_char)->mob_act, ACT_LIQUID)) {
            send_to_char("You can't do anything to that.\n\r", ch);
            return false;
        }

        if(tar_char == ch) {
            if(IS_SET(targets, TAR_SELF_NONO)) {
                send_to_char("You can not do this to yourself.\n\r", ch);
                return false;
            }
        }
        if(IS_AFFECTED(ch, AFF_CHARM) &&
                IS_SET(targets, TAR_VIOLENT) &&
                (ch->master == (tar_char)->Ident())) {
            send_to_char("You are afraid that it could harm your master.\n\r",
                         ch);
            return false;
        }
    }
    else if(!*target &&			/* otherwise make sure we're */
            !IS_SET(targets, TAR_OBJ_OPTION))	/* returning something... */
    {
        if (IS_SET(targets, TAR_CHAR_WORLD))
            send_to_char("Nobody playing by that name.\n\r", ch);
        else if (IS_SET(targets, TAR_CHAR_ROOM))
            send_to_char("Nobody here by that name.\n\r", ch);
        else if (IS_SET(targets, TAR_OBJ_INV))
            send_to_char("You are not carrying anything like that.\n\r", ch);
        else if (IS_SET(targets, TAR_OBJ_ROOM))
            send_to_char("Nothing here by that name.\n\r", ch);
        else if (IS_SET(targets, TAR_OBJ_WORLD))
            send_to_char("Nothing at all by that name.\n\r", ch);
        else if (IS_SET(targets, TAR_OBJ_EQUIP))
            send_to_char("You are not wearing anything like that.\n\r", ch);
        else if (IS_SET(targets, TAR_OBJ_WORLD))
            send_to_char("Nothing at all by that name.\n\r", ch);

        return false;
    }

    return true;
}

bool has_an_affect_of_chars(char_data* ch, game_data* targ) {
    list<affected_type*>::iterator      aff;
    
    for(aff = targ->affected.begin() ; aff !=targ->affected.end(); aff++) {
        if(ch->GlobalIdent() == (*aff)->caster_id()) {
            return true; 
        }
    }
    return false;
}

void do_dispel(COMMAND_ARGS) {
    char		targ[MAX_INPUT_LENGTH];
    char		spell[MAX_INPUT_LENGTH];
    game_data*	tar;
    spell_info*	si;
    list<affected_type*>::iterator	aff;
    int			snum, count, type;

    argument = get_quoted(argument, targ);
    only_argument(argument, spell);

    snum = -1;
    if(*targ) {
        tar = (game_data*) get_char_room_vis(ch, targ, has_an_affect_of_chars);
        if(!tar) {
            count = 0;
            tar = (game_data*) get_char_vis_world(ch, targ, &count, has_an_affect_of_chars);
            if(!tar) {
                count = 0;
                tar = (game_data*) get_obj_vis_world(ch, targ, &count, has_an_affect_of_chars);
                if(!tar) {
                    count = 0;
                    tar = (game_data*) get_room_vis_world(ch, targ, &count, has_an_affect_of_chars);
                    if (!tar) {
                        send_to_char("You know nothing appropriate.\n\r", ch);
                        return;
                    }
                }
            }
        }

        if(*spell) {
            bool ambig;

            si = spell_info::SpellByName(spell, &ambig);

            if(ambig) {
                print_ch(ch, "%s is ambiguous, give me more.\n\r", spell);
                return;
            }

            if(!si) {
                send_to_char("You don't know of that spell.\n\r", ch);
                return;
            }

            snum = si->skill;
        }
    } else
        tar = ch;

    type = 0;
    bool progressed=false;
    for(aff = tar->affected.begin() ; aff != tar->affected.end(); aff++) {
        if(((*aff)->caster_id() == ch->GlobalIdent()) && (*aff)->mana_cost() &&
                ((snum == -1) || (snum == (*aff)->type()))) {
            char buf[256];
            progressed=true;

            (*aff)->abandon();
            if(ch == tar) {
                print_ch(ch, "You stop paying for your %s\n\r",
                         spell_name((*aff)->type()));
            } else {
                snprintf(buf, sizeof(buf), "You stop paying for $S %s",
                         spell_name((*aff)->type()));
                act(buf, true, ch, NULL, tar, TO_CHAR);
            }
        }
    }
    if (!progressed)
        print_ch(ch, "That thing doesnt seem to have a spell of yours.\n\r");
}

void show_ongoing(char_data* ch, game_data* vict,
                  int type, int cost);

class RoomOngoingMana : public RoomIterator
{
public:
    RoomOngoingMana(char_data* ch) : mChar(ch->GlobalIdent()), mSum(0) {}

    bool operator()(room_data* rp)
    {
	list<affected_type*>::iterator	aff;
	char_data* ch = FindChar(mChar);
	for(aff = rp->affected.begin() ; aff !=rp->affected.end(); aff++)
	{
	    if(mChar == (*aff)->caster_id())
	    {
		show_ongoing(ch, (*aff)->holder(),
			     (*aff)->type(), (*aff)->mana_cost());
		mSum += (*aff)->mana_cost();
	    }
	}

	return false;
    }	

    int GetSum(void) const { return mSum; }

private:
    GAMEDATA mChar;
    int mSum;
};

void do_ongoing_mana(COMMAND_ARGS) 
{
    int				total = 0;
    list<affected_type*>::iterator	aff;
    game_data*		targ;

    EACH_CHARACTER(targ) 
        for(aff = targ->affected.begin() ; aff !=targ->affected.end(); aff++) {
            if(ch->GlobalIdent() == (*aff)->caster_id()) {
                show_ongoing(ch, (*aff)->holder(), (*aff)->type(), (*aff)->mana_cost());
                total += (*aff)->mana_cost();
            }
        }
    END;
    EACH_OBJECT(targ) 
        for(aff = targ->affected.begin() ; aff !=targ->affected.end(); aff++) {
            if(ch->GlobalIdent() == (*aff)->caster_id()) {
                show_ongoing(ch, (*aff)->holder(), (*aff)->type(), (*aff)->mana_cost());
                total += (*aff)->mana_cost();
            }
        }
    END;

    RoomOngoingMana rooms(ch);

    total += rooms.GetSum();

    print_ch(ch, "%-20s %3d\n\r", "Total:", total);
}

void show_ongoing(char_data* ch, game_data* vict,
                  int type, int cost) {
    if(type && cost) {
        print_ch(ch, "%-20s %3d %s\n\r",
                 vict->GetName(), cost,
                 spell_name(type));
    }
}
