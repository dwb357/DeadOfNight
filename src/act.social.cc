/* ************************************************************************
*  file: act.social.c , Implementation of commands.       Part of DIKUMUD *
*  Usage : Social commands.                                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:16 $
*  $Revision: 1.20 $
************************************************************************* */

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "utility.h"
#include "multiclass.h"
#include "find.h"
#include "util_str.h"
#include "util_mem.h"
#include "utils.h"
#include "cmdtab.h"
#include "util_num.h"
#include "act.h"

#include <vector>

typedef	vector<social_messg, collectable>	soc_mess_list_t;
soc_mess_list_t	soc_mess_list;

struct pose_type {
    int level;			/* minimum level for poser */
    char *poser_msg[MAX_CLASS];		/* message to poser        */
    char *room_msg[MAX_CLASS];		/* message to room         */
}
pose_messages[MAX_MESSAGES];

static int pose_count;


#define fread_action(fl)	__fread_action(fl, __FILE__, __LINE__)
char *__fread_action(FILE *fl, char* file, int line) {
    char buf[MAX_STRING_LENGTH];

    for (;;) {
        fgets(buf, MAX_STRING_LENGTH, fl);
        if (feof(fl)) {
            log("Fread_action - unexpected EOF.");
            exit(0);
        }

        if (*buf == '#')
            return(0);
        else {
            int len = strlen(buf);

            buf[len - 1] = 0;
            return __strdup(buf, file, line);
        }
    }
}


void kill_social_messages(void) {
    soc_mess_list_t::iterator it;

    for(it = soc_mess_list.begin() ; it != soc_mess_list.end() ; ++it) {
        if((*it).char_no_arg)
            FREE((*it).char_no_arg);
        if((*it).others_no_arg)
            FREE((*it).others_no_arg);
        if((*it).char_found)
            FREE((*it).char_found);
        if((*it).others_found)
            FREE((*it).others_found);
        if((*it).vict_found)
            FREE((*it).vict_found);
        if((*it).not_found)
            FREE((*it).not_found);
        if((*it).char_auto)
            FREE((*it).char_auto);
        if((*it).others_auto)
            FREE((*it).others_auto);
    }

    soc_mess_list.erase(soc_mess_list.begin(), soc_mess_list.end());
}


void boot_social_messages(void) {
    FILE *fl;

    if (!(fl = fopen(SOCMESS_FILE, "r"))) {
        perror("boot_social_messages");
        exit(0);
    }

    for (;;) {
        social_messg	mess;
        memset(&mess, 0, sizeof(mess));

        social_messg	*mesg = &mess;

        /* read the stuff */
        fscanf(fl, " %d ", &mesg->act_nr);
        if (mesg->act_nr < 0)
            break;
        fscanf(fl, " %d ", &mesg->hide);
        fscanf(fl, " %d \n", &mesg->min_victim_position);

        mesg->char_no_arg = fread_action(fl);
        mesg->others_no_arg = fread_action(fl);

        mesg->char_found = fread_action(fl);

        /* if no char_found, the rest is to be ignored */
        if (mesg->char_found) {
            mesg->others_found = fread_action(fl);
            mesg->vict_found = fread_action(fl);

            mesg->not_found = fread_action(fl);

            mesg->char_auto = fread_action(fl);

            mesg->others_auto = fread_action(fl);
        }

        soc_mess_list.push_back(mess);
    }
    fclose(fl);
}

social_messg* find_action(int cmd) {
    soc_mess_list_t::iterator it;

    for(it = soc_mess_list.begin() ; it != soc_mess_list.end() ; ++it) {
        if((*it).act_nr == cmd)
            return &(*it);
    }

    return NULL;
}

social_messg* find_action(const char* name) {
    command_info*	cmd = lookup_command(name, false);

    return cmd ? find_action(cmd->index) : 0;
}


void do_action(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    struct social_messg *action;
    struct char_data *vict;

    if ((action = find_action(cmd)) == NULL) {
        send_to_char("That action is not supported.\n\r", ch);
        return;
    }

    if (action->char_found)
        only_argument(argument, buf);
    else
        *buf = '\0';

    if (!*buf) {
        send_to_char(action->char_no_arg, ch);
        send_to_char("\n\r", ch);
        act(action->others_no_arg, action->hide, ch, 0, 0, TO_ROOM);
        return;
    }

    if (!(vict = get_char_room_vis(ch, buf)) ||
            (!IS_NPC(vict) && (GET_INVIS_LEV(vict) > GET_TRUST(ch)))) {
        send_to_char(action->not_found, ch);
        send_to_char("\n\r", ch);
    } else if (vict == ch) {
        send_to_char(action->char_auto, ch);
        send_to_char("\n\r", ch);
        act(action->others_auto, action->hide, ch, 0, 0, TO_ROOM);
    } else {
        if (GET_POS(vict) < action->min_victim_position) {
            act("$N is not in a proper position for that.",FALSE,ch,0,vict,TO_CHAR);
        } else {
            act(action->char_found, 0, ch, 0, vict, TO_CHAR);

            act(action->others_found, action->hide, ch, 0, vict, TO_NOTVICT);

            act(action->vict_found, action->hide, ch, 0, vict, TO_VICT);
        }
    }
}



void do_insult(COMMAND_ARGS) {
    char targ[MAX_STRING_LENGTH];
    struct char_data *victim;

    only_argument(argument, targ);

    if(*targ) {
        if(!(victim = get_char_room_vis(ch, targ))) {
            send_to_char("Can't hear you!\n\r", ch);
        } else {
            if(victim != ch) {
                print_ch(ch, "You insult %s.\n\r",GET_NAME(victim) );

                switch(number(0,3)) {
                case 0 : {
                        if (GET_SEX(ch) == SEX_MALE) {
                            if (GET_SEX(victim) == SEX_MALE)
                                act(
                                    "$n accuses you of fighting like a woman!", FALSE,
                                    ch, 0, victim, TO_VICT);
                            else
                                act("$n says that women can't fight.",
                                    FALSE, ch, 0, victim, TO_VICT);
                        } else {	/* Ch == Woman */
                            if (GET_SEX(victim) == SEX_MALE)
                                act("$n accuses you of having the smallest... (brain?)",
                                    FALSE, ch, 0, victim, TO_VICT );
                            else
                                act("$n tells you that you'd loose a beauty contest against a troll.",
                                    FALSE, ch, 0, victim, TO_VICT );
                        }
                    }
                    break;
                case 1 : {
                        act("$n calls your mother a bitch!",
                            FALSE, ch, 0, victim, TO_VICT );
                    }
                    break;
                default : {
                        act("$n tells you to get lost!",FALSE,ch,0,victim,TO_VICT);
                    }
                    break;
                }		/* end switch */

                act("$n insults $N.", TRUE, ch, 0, victim, TO_NOTVICT);
            } else {		/* ch == victim */
                send_to_char("You feel insulted.\n\r", ch);
            }
        }
    } else
        send_to_char("Surely you don't want to insult everybody.\n\r",
                     ch);
}

void kill_pose_messages(void) {
    int cnt, clss;
    struct pose_type	*msg;

    for(msg = pose_messages, cnt = pose_count ; cnt > 0 ; msg++, --cnt) {
        for(clss = 0 ; clss < 4 ; clss++) {
            if(msg->poser_msg[clss])
                FREE(msg->poser_msg[clss]);
            if(msg->room_msg[clss])
                FREE(msg->room_msg[clss]);
        }
    }
}

void boot_pose_messages(void) {
    FILE *fl;
    int counter;
    int clss;

    if (!(fl = fopen(POSEMESS_FILE, "r"))) {
        perror("boot_pose_messages");
        exit(0);
    }

    for (counter = 0;counter<MAX_MESSAGES;counter++) {
        pose_messages[counter].level=-1;
        fscanf(fl, " %d ", &pose_messages[counter].level);
        if (pose_messages[counter].level < 0)
            break;
        for (clss = 0;clss < NCLASS;clss++) {
            pose_messages[counter].poser_msg[clss] = fread_action(fl);
            pose_messages[counter].room_msg[clss] = fread_action(fl);
        }
    }
    pose_count = counter;

    fclose(fl);
}

void do_pose(COMMAND_ARGS) {
    int to_pose, counter, level;

#ifdef MAX_LEVEL

    level = IS_GOD(ch) ? MAX_LEVEL : GET_MAX_LEVEL(ch);
#else

    level = GET_MAX_LEVEL(ch);
#endif

    if ((level < pose_messages[0].level) || IS_NPC(ch))	{
        send_to_char("You can't do that.\n\r", ch);
        return;
    }

    for (counter = 0; (pose_messages[counter].level < level) &&
            (pose_messages[counter].level > 0); counter++)
        ;
    counter--;

    to_pose = number(0, counter);
    
    vector<int> ch_classes;
    for (int i=0;i<NCLASS;i++) 
        if(HasClass(ch,1<<i))
            ch_classes.push_back(i);
    int pose_num = number(0,ch_classes.size()-1);
    int pose_class = ch_classes[pose_num];
    act(pose_messages[to_pose].poser_msg[pose_class], FALSE, ch, 0, 0, TO_CHAR);
    act(pose_messages[to_pose].room_msg[pose_class], FALSE, ch, 0, 0, TO_ROOM);


}
