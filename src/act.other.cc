/* ************************************************************************
*  file: act.other.c , Implementation of commands.        Part of DIKUMUD *
*  Usage : Other commands.                                                *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cctype>
#include <csignal>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "act.h"
#include "utility.h"
#include "recept.h"
#include "constants.h"
#include "multiclass.h"
#include "fight.h"
#include "modify.h"
#include "spec.h"
#include "spelltab.h"
#include "cmdtab.h"
#include "util_str.h"
#include "find.h"
#include "interp.h"
#include "race.h"
#include "util_mem.h"
#include "utils.h"
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include "sblock.h"
#include "shop.h"
#include "util_num.h"

#include <vector>
#include <stack>

/* external declarations we shouldn't have to make... */
#ifdef __cplusplus
extern "C" {
#endif
    int strcasecmp(const char*, const char*);
#ifndef HPUX

    int strncasecmp(const char*, const char*, size_t n);
#endif
#ifdef __cplusplus
}
#endif

/* forward declarations */
void FailSteal(char_data* ch, char_data* victim, int percent,
               char* mVict, char* mOthers);

void do_gain(COMMAND_ARGS) {
}

void do_guard(COMMAND_ARGS) {
    if(IS_PC(ch)) {
        send_to_char("Sorry. you can't just put your brain on autopilot!\n\r",ch);
        return;
    }

    for(;isspace(*argument); argument++)
        ;

    if (!*argument) {
        if (IS_SET(ch->mob_act, ACT_GUARDIAN)) {
            act("$n relaxes.", FALSE, ch, 0, 0, TO_ROOM);
            send_to_char("You relax.\n\r",ch);
            REMOVE_BIT(ch->mob_act, ACT_GUARDIAN);
        } else {
            SET_BIT(ch->mob_act, ACT_GUARDIAN);
            char_data* master = FindChar(ch->master);
            act("$n alertly watches you.", FALSE, ch, 0, master, TO_VICT);
            act("$n alertly watches $N.", FALSE, ch, 0, master, TO_NOTVICT);
            send_to_char("You snap to attention\n\r", ch);
        }
    } else {
        if (!str_cmp(argument,"on")) {
            if (!IS_SET(ch->mob_act, ACT_GUARDIAN)) {
                SET_BIT(ch->mob_act, ACT_GUARDIAN);
                char_data* master = FindChar(ch->master);
                act("$n alertly watches you.", FALSE, ch, 0, master, TO_VICT);
                act("$n alertly watches $N.", FALSE, ch, 0, master, TO_NOTVICT);
                send_to_char("You snap to attention\n\r", ch);
            }
        } else if (!str_cmp(argument,"off")) {
            if (IS_SET(ch->mob_act, ACT_GUARDIAN)) {
                act("$n relaxes.", FALSE, ch, 0, 0, TO_ROOM);
                send_to_char("You relax.\n\r",ch);
                REMOVE_BIT(ch->mob_act, ACT_GUARDIAN);
            }
        }
    }

    return;
}


void do_beep(COMMAND_ARGS) {
    if (ch->desc)
        send_to_char("\007", ch);
}


void do_cls(COMMAND_ARGS) {
    if (ch->desc)
        send_to_char("\033[H\033[J", ch);
}


void do_junk(COMMAND_ARGS) {
    char targ[MAX_INPUT_LENGTH], newarg[MAX_INPUT_LENGTH];
    obj_data *tmp_object;
    int num, p, count;

    /*
     *   get object name & verify
     */

    only_argument(argument, targ);
    if (*targ) {
        if (getnall(targ,newarg,sizeof(newarg))) {
            num = -1;
            strncpy(targ,newarg,sizeof(targ));
        } else if ((p = getabunch(targ,newarg)) != 0) {
            num = p;
            strncpy(targ,newarg,sizeof(targ));
        } else {
            num = 1;
        }

        count = 0;
        while (num != 0) {
            tmp_object = get_obj_in_list_vis(ch, targ, ch->carrying);
            if (tmp_object) {
                if (IS_OBJ_STAT(tmp_object,ITEM_NODROP)) {
                    send_to_char
                    ("You can't let go of it, it must be CURSED!\n\r", ch);
                    return;
                }
                extract_obj(tmp_object);
                if (num > 0)
                    num--;
                count++;
            } else {
                if (count > 1) {
                    print_ch(ch, "You junk %s (%d).\n\r", targ, count);
                    act("$n junks $T", 1, ch, 0, targ, TO_ROOM);
                } else if (count == 1) {
                    print_ch(ch, "You junk %s.\n\r", targ);
                    act("$n junks $T.", 1, ch, 0, targ, TO_ROOM);
                } else {
                    send_to_char("You don't have anything like that\n\r", ch);
                }
                return;
            }
        }
    } else {
        send_to_char("Junk what?\n\r", ch);
        return;
    }
}

void do_qui(COMMAND_ARGS) {
    send_to_char("You have to write quit - no less, to quit!\n\r",ch);
    return;
}

void do_kil(COMMAND_ARGS) {
    send_to_char("You have to type kill - no less, to kill!\n\r", ch);
    return;
}

void do_hi(COMMAND_ARGS) {
    send_to_char("You have to type hit - no less, to hit!\n\r", ch);
    return;
}

void do_title(COMMAND_ARGS) {
    send_to_char("The title command has been replaced with \"set title\"\n\r",
                 ch);
}

void do_quit(COMMAND_ARGS) {
    if (IS_NPC(ch) || !ch->desc || IS_AFFECTED(ch, AFF_CHARM))
        return;

    if(FIGHTING(ch)) {
        send_to_char("No way! You are fighting.\n\r", ch);
        return;
    }

    if (GET_POS(ch) < POSITION_STUNNED) {
        SET_POS(ch, POSITION_DEAD);
        send_to_char("You die before your time!\n\r", ch);
        DamageEpilog(NULL, ch, DEATH_NORMAL);
        return;
    }

    while(isspace(*argument))
        argument++;

    if(strcmp(argument, "yes")) {
        send_to_char("You might really want to rent at an inn.\n\r"
                     "Use \"quit yes\" to quit and drop everything.\n\r",
                     ch);
        return;
    }

    if(IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char("Suicide is no way to live.\n\r", ch);
        return;
    }

    act("Goodbye, friend.. Come back soon!", FALSE, ch, 0, 0, TO_CHAR);
    act("$n has left the game.", TRUE, ch,0,0,TO_ROOM);

    StuffToRoom(ch, ch->in_room);

    if(SaveChar(NULL, ch, AUTO_RENT, TRUE)) {
        send_to_char("!!! SAVE FAILED !!!\n\r", ch);
        return;
    }

    connected--;

    print_see_log(ch, "%s quits", GET_NAME(ch).c_str());

    extract_char(ch);
}



void do_save(COMMAND_ARGS) {
    /*
      if you change this to just if (IS_NPC(ch)) it will fix the poly save
      for sure, but item duplication is still prevalent unless I find someway
      to autorent link dead polies OR to save them with with their current
      stuff...
      I think I fixed it! if the original body, with no stuff is in room 3,
      then dont save him/her!! 
      */
    if(!IS_PC(ch) || (ch->in_room == 3))
        return;

    equip_align_update(ch);

    if(cmd)
        send_to_char("Saving.\n\r", ch);

    if(SaveChar(NULL, ch, CRASH_RENT, TRUE) && cmd)
        send_to_char("!!!SAVE FAILED!!!\n\r", ch);
}


void do_not_here(COMMAND_ARGS) {
    send_to_char("Sorry, but you cannot do that here!\n\r",ch);
}



void do_idea(COMMAND_ARGS) {
    FILE *fl;

    if (!IS_PC(ch))	{
        send_to_char("Monsters can't have ideas - Go away.\n\r", ch);
        return;
    }

    /* skip whites */
    for (; isspace(*argument); argument++)
        ;

    if (!*argument)	{
        send_to_char
        ("That doesn't sound like a good idea to me.. Sorry.\n\r",ch);
        return;
    }
    if (!(fl = fopen(IDEA_FILE, "a")))	{
        perror ("do_idea");
        send_to_char("Could not open the idea-file.\n\r", ch);
        return;
    }

    fprintf(fl, "%s: %s\n", GET_REAL_NAME(ch).c_str(), argument);

    fclose(fl);

    send_to_char("Thank you.\n\r", ch);
}







void do_typo(COMMAND_ARGS) {
    FILE *fl;

    if (!IS_PC(ch))	{
        send_to_char("Monsters can't spell - leave me alone.\n\r", ch);
        return;
    }

    /* skip whites */
    for (; isspace(*argument); argument++)
        ;

    if (!*argument)	{
        send_to_char("I beg your pardon?\n\r", 	ch);
        return;
    }

    if (!(fl = fopen(TYPO_FILE, "a")))	{
        perror ("do_typo");
        send_to_char("Could not open the typo-file.\n\r", ch);
        return;
    }

    fprintf(fl, "%s[%ld]: %s\n",
            GET_REAL_NAME(ch).c_str(), ch->in_room, argument);

    fclose(fl);

    send_to_char("Thank you.\n\r", ch);
}

void do_bug(COMMAND_ARGS) {
    FILE *fl;

    if (!IS_PC(ch))	{
        send_to_char("You are a monster! Bug off!\n\r", ch);
        return;
    }

    /* skip whites */
    for (; isspace(*argument); argument++)
        ;

    if (!*argument)	{
        send_to_char("Pardon?\n\r",ch);
        return;
    }

    if (!(fl = fopen(BUG_FILE, "a")))	{
        perror ("do_bug");
        send_to_char("Could not open the bug-file.\n\r", ch);
        return;
    }

    fprintf(fl, "%s[%ld]: %s\n", GET_REAL_NAME(ch).c_str(),
	    ch->in_room, argument);

    fclose(fl);

    send_to_char("Thank you.\n\r", ch);
}

void do_afk(COMMAND_ARGS) {
    char message[80] = "";

    if(!IS_PC(ch)) {
        send_to_char("You're just a crazy mob.\n\r", ch);
        return;
    }

    if(!IS_AFK(ch)) {
        send_to_char("You are now AFK.\n\r", ch);
        SET_BIT(ch->flags, PLR_AFK);
        strncpy(message, "$n steps away from the keyboard.",sizeof(message));
    } else {
        send_to_char("You return to the keyboard.\n\r", ch);
        REMOVE_BIT(ch->flags, PLR_AFK);
        strncpy(message, "$n returns to the keyboard.", sizeof(message));
    }

    CHAR_IN_GDLIST(v, real_roomp(ch->in_room)->people)
    if(ch == v)
        continue;
    else if(!is_stealthy(v, ch))
        act(message, FALSE, ch, 0, v, TO_VICT);
    END;
}

void do_brief(COMMAND_ARGS) {
    send_to_char("use \"set brief\" instead\n\r", ch);
}


void do_compact(COMMAND_ARGS) {
    send_to_char("use \"set compact\" instead\n\r", ch);
}

void do_notell(COMMAND_ARGS) {
    send_to_char("use \"set notell\" instead\n\r", ch);
}

void do_flags(COMMAND_ARGS) {
    char buf [512];

    send_to_char("Player selected flags currently affecting your character:\n\r", ch);
    snprintbit(ch->flags, player_bits, buf,sizeof(buf));
    send_to_char(buf, ch);
    send_to_char("\n\r", ch);
}


void do_aggressive(COMMAND_ARGS) {
    send_to_char("use \"set aggressive\" instead\n\r", ch);
}


void do_display(COMMAND_ARGS) {
    send_to_char("use \"set display\" instead\n\r", ch);
}


void do_autoexit(COMMAND_ARGS) {
    send_to_char("use \"set autoexit\" instead\n\r", ch);
}


void do_color(COMMAND_ARGS) {
    send_to_char("use \"set color\" instead\n\r", ch);
}


void do_tag(COMMAND_ARGS) {
    char name[MAX_STRING_LENGTH];
    char_data *mob;

    if ((!IS_SET(ch->mob_act, ACT_IT)) && (GET_TRUST(ch)<TRUST_SAINT)) {
        send_to_char("You can't tag someone unless you're it, Bozo!\n\r",ch);
        return;
    }
    argument = one_argument(argument, name);
    mob = get_char_vis(ch, name);
    if (!mob) {
        send_to_char("You can't seem to find anyone like that in the game!\n\r",ch);
        return;
    }
    if(mob==ch) {
        send_to_char("Whoopee!  You tag yourself!  You are still IT!\n\r", ch);
        return;
    }
    if (mob->in_room!=ch->in_room) {
        send_to_char("You have to catch someone before you can tag them!\n\r",ch);
        return;
    }
    if (!IS_PC(mob)) {
        send_to_char("They aren't playing.\n\r", ch);
        return;
    }

    if(IS_SET(ch->mob_act,ACT_IT))
        REMOVE_BIT(ch->mob_act, ACT_IT);
    if(IS_SET(mob->mob_act,ACT_IT))
        REMOVE_BIT(mob->mob_act,ACT_IT);
    else
        SET_BIT(mob->mob_act,ACT_IT);

    act("$n tags $N and yells 'You're IT!' with insane glee.",
        FALSE,ch,0,mob,TO_ROOM);
    act("You tag $N and yell 'You're it!'.",
        FALSE,ch,0,mob,TO_CHAR);
    act("$n tags you and yells 'You're IT!' with insane glee.",
        FALSE,ch,0,mob,TO_VICT);
}

void do_report(COMMAND_ARGS) {
    char info[160];

    snprintf(info, sizeof(info), "%d/%dHp %d/%dMana %d/%dMove", GET_HIT(ch), GET_MAX_HIT(ch),
             GET_MANA(ch), GET_MAX_MANA(ch), GET_MOVE(ch), GET_MAX_MOVE(ch));

    act("$n reports '$T'", FALSE, ch, 0, info, TO_ROOM);
    print_ch(ch, "You report '%s'\n\r", info);
}

/*
** A mechanical list of all the commands.
*/
void do_commands(COMMAND_ARGS) {
    string_block sb;
    int no;
    command_info* c;

    if (IS_NPC(ch))
        return;

    send_to_char("The following commands are available:\n\r\n\r", ch);

    for(no = 0, c = cmd_list ; c->name ; c++) {
        if ((GET_MAX_LEVEL(ch) >= c->minimum_level) && !c->godcmd) {
            sb.printf("%-13s", (const char*) c->name);
            if (!(++no % 6))
                sb.append("\n\r");
        }
    }

    sb.append("\n\r");
    sb.printf("Total number of commands on system: %d\n\r", no);
    sb.page_string(ch);
}

void add_group(char_data* leader, char_data* follower) {
    if (IS_GOD(follower)) {
        act("You really don't want $N in your group.",
            TRUE, leader, 0, follower, TO_CHAR);
    } else if (IS_GOD(leader)) {
        act("Now now.  That would be CHEATING!",FALSE,leader,0,0,TO_CHAR);
    } else {
        if(leader != follower) {
            act("You are now a member of $N's group.",
                FALSE, follower, 0, leader, TO_CHAR);
            act("$N is now in your group!",
                FALSE, leader, 0, follower, TO_CHAR);
            act("$N is now a member of $n's group.",
                FALSE, leader, 0, follower, TO_ROOM);
        } else {
            act("$n is now a member of their own group.",
                FALSE, leader, 0, 0, TO_ROOM);
            send_to_char("You are now a member of your own group!\n\r",
                         leader);
        }
        SET_BIT(follower->affected_by, AFF_GROUP);
    }
}

void do_group(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    char_data *victim;

    only_argument(argument, name);

    if (!*name) {
        if (!IS_AFFECTED(ch, AFF_GROUP)) {
            send_to_char("But you are a member of no group?!\n\r", ch);
        } else {
            send_to_char("Your group consists of:\n\r", ch);
            if (ch->master)
                victim = FindChar(ch->master);
            else
                victim = ch;

            if (IS_AFFECTED(ch, AFF_GROUP)) {
                char buf[MAX_STRING_LENGTH];

                snprintf(buf, sizeof(buf), "     Leader: $N   [%d,%d,%d]",
                         GET_HIT(victim),GET_MANA(victim),GET_MOVE(victim));
                act(buf,FALSE,ch, 0, victim, TO_CHAR);
            }

            EACH_FOLLOWER(victim, dude)
            if(IS_AFFECTED(dude, AFF_GROUP)) {
                char buf[256];
                snprintf(buf,sizeof(buf),"             $N   [%d,%d,%d]",
                         GET_HIT(dude),
                         GET_MANA(dude),
                         GET_MOVE(dude));
                act(buf,FALSE,ch, 0, dude, TO_CHAR);
            }
            END
        }
    } else if (ch->master) {
        act("You're busy following somebody else.",
            FALSE, ch, 0, 0, TO_CHAR);
    } else if(!strcmp(name, "all")) {
        EACH_FOLLOWER(ch, dude)
        if(!IS_AFFECTED(dude, AFF_GROUP) &&
                !IS_SET(dude->mob_act, ACT_TRAILING) &&
                dude->in_room == ch->in_room)
            add_group(ch, dude);
        END
    } else if (!(victim = get_char_room_vis(ch, name))) {
        send_to_char("No one here by that name.\n\r", ch);
    } else if(victim != ch && victim->master != ch->Ident()) {
        if(IS_SET(victim->mob_act, ACT_TRAILING))
            act("$N must follow you, to enter the group",
                FALSE, ch, 0, victim, TO_CHAR);
    } else if(IS_AFFECTED(victim, AFF_GROUP)) {
        if(victim == ch)
            send_to_char(
                "You're already a group member, use ungroup instead.\n\r", ch);
        else
            send_to_char(
                "They're already a member of the group, use ungroup instead.\n\r", ch);
    } else
        add_group(ch, victim);
}

void remove_group(char_data* leader, char_data* follower) {
    if(IS_SET(follower->mob_act, ACT_TRAILING))
        return;

    if(leader != follower) {
        act("$N has been kicked out of $n's group!",
            FALSE, leader, 0, follower, TO_ROOM);
        act("You are no longer a member of $N's group!",
            FALSE, follower, 0, leader, TO_CHAR);
        act("$N is no longer in your group!",
            FALSE, leader, 0, follower, TO_CHAR);
    } else {
        act("$n is no longer in their own group.",
            FALSE, leader, 0, 0, TO_ROOM);
        send_to_char("You are no longer a member of your group!\n\r", leader);
    }
    REMOVE_BIT(follower->affected_by, AFF_GROUP);
}

void do_ungroup(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    char_data *victim;

    only_argument(argument, name);

    if (ch->master) {
        act("You're busy following somebody else.",
            FALSE, ch, 0, 0, TO_CHAR);
    } else if(!strcmp(name, "all")) {
        EACH_FOLLOWER(ch, dude)
        if(IS_AFFECTED(dude, AFF_GROUP) &&
                !IS_SET(dude->mob_act, ACT_TRAILING))
            remove_group(ch, dude);
        END;
    } else if (!(victim = get_char_room_vis(ch, name))) {
        send_to_char("No one here by that name.\n\r", ch);
    } else if((victim != ch && victim->master != ch->Ident()) ||
              !IS_AFFECTED(victim, AFF_GROUP)) {
        if(victim == ch)
            send_to_char("You aren't in your own group.\n\r", ch);
        else
            act("$N isn't in your group.", FALSE, ch, 0, victim, TO_CHAR);
    } else
        remove_group(ch, victim);
}

void do_split(COMMAND_ARGS) {
    char	buf[MAX_INPUT_LENGTH];
    int         money, members, split;
    char_data	*leader;

    only_argument(argument, buf);

    if(!IS_AFFECTED(ch, AFF_GROUP)) {
        send_to_char("You must be member of a group to split !\n\r", ch);
        return;
    }

    money = atol(buf);
    if(money < 0 || money > GET_GOLD(ch)) {
        send_to_char("You can't split more than you have !\n\r", ch);
        return;
    }

    members = 0;
    leader = FindChar(ch->master);
    if(!leader)
        leader = ch;

    /* count the members of our group in the room */

    if(IS_AFFECTED(leader, AFF_GROUP) &&
            leader->in_room == ch->in_room &&
            IS_PC(leader))
        members++;

    EACH_FOLLOWER(leader, dude)
    if(IS_AFFECTED(dude, AFF_GROUP) &&
            dude->in_room == ch->in_room &&
            IS_PC(dude))
        members++;
    END

    if(!members) {
        send_to_char("Attempt to split among 0 players.\n\r"
                     "Please report !\n\r",
                     ch);
        return;
    }

    if(money>500000) {
        print_log("%s just split %d coins.", GET_NAME(ch).c_str(),money);
    }

    print_ch(ch, "You split %d coins.\n\r", money);

    /* give every member his share */
    split = money / members;
    money = split * members;

    snprintf(buf, sizeof(buf), "%s splits %d coins.\n\rYou receive %d of them.\n\r",
             GET_NAME(ch).c_str(), money, split);

    if(IS_AFFECTED(leader, AFF_GROUP) &&
            leader->in_room == ch->in_room &&
            IS_PC(leader)) {
        GET_GOLD(leader) += split;
        GET_GOLD(ch) -= split;
        if(ch != leader)
            send_to_char(buf, leader);
    }

    EACH_FOLLOWER(leader, dude)
    if(IS_AFFECTED(dude, AFF_GROUP) &&
            dude->in_room == ch->in_room &&
            IS_PC(dude) &&
            can_carry_gold(dude, ch, split, true)) {
        GET_GOLD(dude) += split;
        GET_GOLD(ch) -= split;
    }
    END
}

void do_quaff(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    obj_data *temp;
    int i;
    int equipped;

    equipped = 0;

    only_argument(argument,buf);

    if((temp = FindObject(ch->equipment[WEAR_OFFHAND])) &&
            isname(buf, OBJ_NAME(temp)))
        equipped = WEAR_OFFHAND;
    else if((temp = FindObject(ch->equipment[WEAR_ONHAND])) &&
            isname(buf, OBJ_NAME(temp)))
        equipped = WEAR_ONHAND;
    else if (!(temp = get_obj_in_list_vis(ch,buf,ch->carrying))) {
        act("You do not have that item.",FALSE,ch,0,0,TO_CHAR);
        return;
    }

    if (temp->type_flag!=ITEM_POTION) {
        act("You can only quaff potions.",FALSE,ch,0,0,TO_CHAR);
        return;
    }

    if (!IS_IMMORTAL(ch)) {
        if (GET_COND(ch,THIRST)>22) {
            act("Your stomach can't contain anymore!",FALSE,ch,0,0,TO_CHAR);
            return;
        } else {
            if(GET_COND(ch, THIRST) != -1 && (number(1, 2) == 2))
                GET_COND(ch, THIRST) += 1;
        }
    }

    /*  my stuff */
    if (ch->fighting) {
        if (number(1,MAX_STAT) >
                (GET_DEX(ch) - (equipped ? 0 : 4))) {
            act("$n is jolted and drops $p!  It shatters!",
                TRUE, ch, temp, 0, TO_ROOM);
            act("You arm is jolted and $p flies from your hand, *SMASH*",
                TRUE, ch, temp, 0, TO_CHAR);
            if (equipped)
                temp = unequip_char(ch, equipped);
            extract_obj(temp);
            return;
        }
    }

    act("$n quaffs $p.", TRUE, ch, temp, 0, TO_ROOM);
    act("You quaff $p which dissolves.",FALSE, ch, temp,0, TO_CHAR);

    for (i=1; i<4; i++)
        if (temp->value[i] >= 1) {
            spell_info* spell;
            if(!(spell = spell_by_number(temp->value[i]))) {
                print_log("Illegal Potion Spell: %ld on %s",
                          temp->value[i], OBJ_NAME(temp).c_str());
            } else if(!IS_SET(temp->extra_flags, ITEM_MAGIC) ||
                      !check_nomagic(ch)) {
                spell->cast(temp->value[0], ch,
                            "", SPELL_TYPE_POTION, ch);
            }
        }

    if (equipped)
        temp = unequip_char(ch, equipped);

    extract_obj(temp);
}


void do_recite(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    obj_data *scroll;
    game_data *target;
    int i, bits, equipped;
    spell_info* spell;

    equipped = FALSE;
    target = 0;

    if (ch->skills.empty())
        return;

    if(check_soundproof(ch)) {
        send_to_char("It's way to quiet here for that.\n\r", ch);
        return;
    }

    argument = one_argument(argument, buf);

    if (!(scroll = get_obj_in_list_vis(ch,buf,ch->carrying))) {
        scroll = FindObject(ch->equipment[WEAR_OFFHAND]);
        equipped = TRUE;
        if ((scroll==0) || !isname(buf, OBJ_NAME(scroll))) {
            act("You do not have that item.",FALSE,ch,0,0,TO_CHAR);
            return;
        }
    }

    if (scroll->type_flag!=ITEM_SCROLL)  {
        act("Recite is normally used for scrolls.",FALSE,ch,0,0,TO_CHAR);
        return;
    }

    if(!HasClass(ch, (CLASS_MAGIC_USER |
                      CLASS_CLERIC |
                      CLASS_DRUID |
                      CLASS_PALADIN |
                      CLASS_PSI |
                      CLASS_RANGER))) {
        switch(scroll->value[1]) {
        case SPELL_WORD_OF_RECALL:
            break;

        case SPELL_IDENTIFY:
            if(HasClass(ch, CLASS_BARD))
                break;

        default:
            send_to_char("You can't understand this...\n\r",ch);
            return;
        }
    }

    for(bits = ~0, i = 1 ; i <= 3 ; ++i) {
        if(scroll->value[i] < 1)
            continue;
        if(!(spell = spell_by_number(scroll->value[i]))) {
            print_log("Illegal spell %ld on %s",
                      scroll->value[i], OBJ_NAME(scroll).c_str());
        } else if(!IS_SET(spell->targets, TAR_IGNORE))
            bits &= spell->targets;
    }

    if(!spell_target(ch, bits, argument, &target))
        return;

    act("$n recites $p.", TRUE, ch, scroll, 0, TO_ROOM);
    act("You recite $p which bursts into flame.",FALSE,ch,scroll,0,TO_CHAR);

    if(!check_nomagic(ch)) {
        for (i=1; i<4; i++)
            if (scroll->value[i] >= 1) {
                spell_info* spell;
                if((spell = spell_by_number(scroll->value[i]))) {
                    if(IS_SET(spell->targets, TAR_VIOLENT) &&
                            check_peaceful(ch, "Impolite magic is banned here.\n\r"))
                        continue;
                    spell->cast((byte) scroll->value[0],
                                ch, "", SPELL_TYPE_SCROLL, target);
                }
            }
    }
    if (equipped)
        scroll = unequip_char(ch, WEAR_OFFHAND);

    extract_obj(scroll);
}

void do_use(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    game_data* tmp_target;
    obj_data* stick;
    spell_info* spell;

    argument = one_argument(argument,buf);

    if (!(stick=FindObject(ch->equipment[WEAR_OFFHAND])) ||
            !isname(buf, OBJ_NAME(stick))) {
        act("You do not hold that item in your hand.",FALSE,ch,0,0,TO_CHAR);
        return;
    }

    if(RIDDEN(ch))
        return;

    if (stick->type_flag == ITEM_STAFF)  {
        act("$n taps $p three times on the ground.",
            TRUE, ch, stick, 0,TO_ROOM);
        act("You tap $p three times on the ground.",
            FALSE,ch, stick, 0,TO_CHAR);

        if(stick->value[2] <= 0) {
            send_to_char("The staff seems powerless.\n\r", ch);
            return;
        }

        if(!(spell = spell_by_number(stick->value[3]))) {
            print_log("Illegal Staff Spell: %ld on %s",
                      stick->value[3], OBJ_NAME(stick).c_str());
            return;
        }

        if(IS_SET(spell->targets, TAR_VIOLENT) &&
                check_peaceful(ch, "Impolite magic is banned here.\n\r"))
            return;

        if(check_nomagic(ch))
            return;

        spell->cast((byte) stick->value[0],
                    ch, "", SPELL_TYPE_STAFF, 0);

        stick->value[2]--;
    } else if (stick->type_flag == ITEM_WAND) {
        if(!(spell = spell_by_number(stick->value[3]))) {
            print_log("Illegal spell %ld on %s",
                      stick->value[3], OBJ_NAME(stick).c_str());
        }

        if(!spell_target(ch, spell->targets, argument,
                         &tmp_target))
            return;

	if(0 != tmp_target)
	{
	    if (typeid(*tmp_target)==typeid(char_data)) 
	    {
		act("$n points $p at $N.",
		    TRUE, ch, stick, tmp_target, TO_ROOM);
		act("You point $p at $N.",
		    FALSE,ch, stick, tmp_target, TO_CHAR);
		act("$n points $p at you.",
		    TRUE, ch, stick, tmp_target, TO_VICT);
	    }
	    else if(typeid(*tmp_target)==typeid(obj_data)) 
	    {
		act("$n points $p at $P.",
		    TRUE, ch, stick, tmp_target, TO_ROOM);
		act("You point $p at $P.",
		    FALSE,ch, stick, tmp_target, TO_CHAR);
	    }
	}

        if (IS_SET(spell->targets, TAR_VIOLENT) &&
                check_peaceful(ch, "Impolite magic is banned here.\n\r"))
            return;

        if (stick->value[2] <= 0) /* Is there any charges left? */
        {
            send_to_char("The wand seems powerless.\n\r", ch);
            return;
        }

        if(check_nomagic(ch))
            return;

        stick->value[2]--;

        spell->cast((byte) stick->value[0],
                    ch, argument, SPELL_TYPE_WAND,
                    tmp_target);
    } else
        send_to_char("Use is normally only for wand's and staff's.\n\r", ch);
}

void Dismount(char_data *rider, int pos) {
    char_data* horse = FindChar(MOUNTED(rider));
    if (!horse) {
        print_log("Dismount called on %s, with no valid mount",
		  GET_NAME(rider).c_str());
        MOUNTED(rider) = 0;
        return;
    }
    MOUNTED(rider) = 0;
    RIDDEN(horse) = 0;
    SET_POS(rider, pos);
}

void ThrowRider(char_data *horse, int pos) {
    char_data* rider = FindChar(RIDDEN(horse));
    if (!rider) {
        print_log("ThrowRider called on %s, with no valid rider",
		  GET_NAME(horse).c_str());
        RIDDEN(horse) = 0;
        return;
    }
    MOUNTED(rider) = 0;
    RIDDEN(horse) = 0;
    SET_POS(rider, pos);
}

void do_mount(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    int check;
    char_data *horse;

    if (cmd == 394 || cmd == 396) {
        only_argument(argument, name);

        if (!(horse = get_char_room_vis(ch, name))) {
            send_to_char("Mount what?\n\r", ch);
            return;
        }

        if (!IsHumanoid(ch)) {
            send_to_char("You can't ride things!\n\r", ch);
            return;
        }

        if (IsRideable(horse)) {

            if (GET_POS(horse) < POSITION_STANDING) {
                send_to_char("Your mount must be standing.\n\r", ch);
                return;
            }

            if (RIDDEN(horse)) {
                send_to_char("This beast is already ridden.\n\r", ch);
                return;
            } else if (MOUNTED(ch)) {
                send_to_char("This creature is riding something.  Go find your own horse!\n\r", ch);
                return;
            }

            check = MountEgoCheck(ch, horse);
            room_data* rp = real_roomp(ch->in_room);
            if (check > 5 && (!rp || !IS_SET(rp->room_flags, PEACEFUL))) {
                act("$N snarls and attacks!",
                    FALSE, ch, 0, horse, TO_CHAR);
                act("as $n tries to mount $N, $N attacks $n!",
                    FALSE, ch, 0, horse, TO_NOTVICT);
                WAIT_STATE(ch, PULSE_VIOLENCE);
                hit(horse, ch, TYPE_UNDEFINED);
                return;
            } else if (check > -1) {
                act("$N moves out of the way, and you fall on your butt.",
                    FALSE, ch, 0, horse, TO_CHAR);
                act("As $n tries to mount $N, $N moves out of the way.",
                    FALSE, ch, 0, horse, TO_NOTVICT);
                WAIT_STATE(ch, PULSE_VIOLENCE);
                SET_POS(ch, POSITION_SITTING);
                return;
            }


            if (RideCheck(ch, 50)) {
                act("You hop on $N's back.", FALSE, ch, 0, horse, TO_CHAR);
                act("$n hops on $N's back.", FALSE, ch, 0, horse, TO_NOTVICT);
                act("$n hops on your back!", FALSE, ch, 0, horse, TO_VICT);
                MOUNTED(ch) = horse->Ident();
                RIDDEN(horse) = ch->Ident();
                REMOVE_BIT(ch->affected_by, AFF_SNEAK);
            } else {
                act("You try to ride $N, but fall on your butt.",
                    FALSE, ch, 0, horse, TO_CHAR);
                act("$n tries to ride $N, but falls on $s butt.",
                    FALSE, ch, 0, horse, TO_NOTVICT);
                act("$n tries to ride you, but falls on $s butt.",
                    FALSE, ch, 0, horse, TO_VICT);
                SET_POS(ch, POSITION_SITTING);
                WAIT_STATE(ch, PULSE_VIOLENCE*2);
            }
        } else {
            send_to_char("You can't ride that!\n\r", ch);
            return;
        }
    } else if(!(horse = FindChar(MOUNTED(ch)))) {
        send_to_char("You hop off your hobbyhorse with remarkable agility.\n\r",
                     ch);
    } else if (cmd == 395) {
        act("You dismount from $N.", FALSE, ch, 0, horse, TO_CHAR);
        act("$n dismounts from $N.", FALSE, ch, 0, horse, TO_NOTVICT);
        act("$n dismounts from you", FALSE, ch, 0, horse, TO_VICT);
        Dismount(ch, POSITION_STANDING);
        return;
    }
}

