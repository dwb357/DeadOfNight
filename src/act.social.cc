/* ************************************************************************
*  file: act.social.c , Implementation of commands.       Part of DIKUMUD *
*  Usage : Social commands.                                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/07 13:12:59 $
*  $Revision: 1.27 $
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
#include "ringlog.h"

#include <vector>

typedef	vector<social_messg, collectable>	soc_mess_list_t;
soc_mess_list_t	soc_mess_list;

class pose_type 
{
public:
    pose_type(void) : level(-1) {}
    pose_type(const pose_type& pose) : level(pose.level)
    {
	for(int i = 0 ; i < MAX_CLASS ; ++i)
	{
	    poser_msg[i] = pose.poser_msg[i];
	    room_msg[i] = pose.room_msg[i];
	}
    }
	
    int level;				/* minimum level for poser */
    sstring_t poser_msg[MAX_CLASS];	/* message to poser        */
    sstring_t room_msg[MAX_CLASS];	/* message to room         */
};

typedef	vector<pose_type, collectable>	pose_mess_list_t;
pose_mess_list_t	pose_messages;

void fread_action(FILE *fl, sstring_t& target) 
{
    char buf[MAX_STRING_LENGTH];

    fgets(buf, MAX_STRING_LENGTH, fl);
    if (feof(fl)) {
	log("Fread_action - unexpected EOF.");
	exit(0);
    }

    if (*buf == '#')
	target = "";
    else {
	int len = strlen(buf);

	buf[len - 1] = 0;
	target.assign(buf);
    }
}


void kill_social_messages(void) 
{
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

        social_messg	*mesg = &mess;

        /* read the stuff */
        fscanf(fl, " %d ", &mesg->act_nr);
        if (mesg->act_nr < 0)
            break;
        fscanf(fl, " %d ", &mesg->hide);
        fscanf(fl, " %d \n", &mesg->min_victim_position);

        fread_action(fl, mesg->char_no_arg);
        fread_action(fl, mesg->others_no_arg);

        fread_action(fl, mesg->char_found);

        /* if no char_found, the rest is to be ignored */
        if (mesg->char_found) {
            fread_action(fl, mesg->others_found);
            fread_action(fl, mesg->vict_found);

            fread_action(fl, mesg->not_found);

            fread_action(fl, mesg->char_auto);

            fread_action(fl, mesg->others_auto);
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
    social_messg *action;
    char_data *vict;

    if ((action = find_action(cmd)) == NULL) {
        send_to_char("That action is not supported.\n\r", ch);
        return;
    }

    //FIXME: use osay/isay for players once cmdtable can be looked up by
    //command number; - if wanted. :P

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
            act("$N is not in a proper position for that.",false,ch,0,vict,TO_CHAR);
        } else {
            act(action->char_found, 0, ch, 0, vict, TO_CHAR);

            act(action->others_found, action->hide, ch, 0, vict, TO_NOTVICT);

            act(action->vict_found, action->hide, ch, 0, vict, TO_VICT);
        }
    }
}



void do_insult(COMMAND_ARGS) {
    char targ[MAX_STRING_LENGTH];
    char_data *victim;

    only_argument(argument, targ);

    if(*targ) {
        if(!(victim = get_char_room_vis(ch, targ))) {
            send_to_char("Can't hear you!\n\r", ch);
        } else {
            if(victim != ch) {
                print_ch(ch, "You insult %s.\n\r",GET_NAME(victim).c_str());

                switch(number(0,3)) {
                case 0 : {
                        if (GET_SEX(ch) == SEX_MALE) {
                            if (GET_SEX(victim) == SEX_MALE)
                                act(
                                    "$n accuses you of fighting like a woman!", false,
                                    ch, 0, victim, TO_VICT);
                            else
                                act("$n says that women can't fight.",
                                    false, ch, 0, victim, TO_VICT);
                        } else {	/* Ch == Woman */
                            if (GET_SEX(victim) == SEX_MALE)
                                act("$n accuses you of having the smallest... (brain?)",
                                    false, ch, 0, victim, TO_VICT );
                            else
                                act("$n tells you that you'd loose a beauty contest against a troll.",
                                    false, ch, 0, victim, TO_VICT );
                        }
                    }
                    break;
                case 1 : {
                        act("$n calls your mother a bitch!",
                            false, ch, 0, victim, TO_VICT );
                    }
                    break;
                default : {
                        act("$n tells you to get lost!",false,ch,0,victim,TO_VICT);
                    }
                    break;
                }		/* end switch */

                act("$n insults $N.", true, ch, 0, victim, TO_NOTVICT);
            } else {		/* ch == victim */
                send_to_char("You feel insulted.\n\r", ch);
            }
        }
    } else
        send_to_char("Surely you don't want to insult everybody.\n\r",
                     ch);
}

void kill_pose_messages(void) {
    pose_messages.erase(pose_messages.begin(),pose_messages.end());

}

void boot_pose_messages(void) {
    FILE *fl;

    if (!(fl = fopen(POSEMESS_FILE, "r")))
    {
        perror("boot_pose_messages");
        exit(0);
    }

    while(!feof(fl))
    {
	pose_type	temp;
	char		buf[MAX_STRING_LENGTH];
	char*		ptr;

	if(NULL == fgets(buf, sizeof(buf), fl))
	    break;

	temp.level = strtol(buf, &ptr, 10);
	if(buf == ptr || *ptr != '\n')
	{
	    print_log("poses: syntax error at %s: expected number\n", buf);
	    break;
	}

        for(int clss = 0 ; clss < NCLASS ; clss++) 
	{
	    if(NULL == fgets(buf, sizeof(buf), fl))
	    {
		print_log("poses: early EOF\n");
		break;
	    }
            temp.poser_msg[clss] = buf;

	    if(NULL == fgets(buf, sizeof(buf), fl))
	    {
		print_log("poses: early EOF\n");
		break;
	    }
            temp.room_msg[clss] = buf;
        }

        pose_messages.push_back(temp);
    }

    fclose(fl);
}

void do_pose(COMMAND_ARGS) 
{
    unsigned int max;
    int level;

    level = IS_GOD(ch) ? MAX_LEVEL : GET_MAX_LEVEL(ch);

    if ((level < pose_messages[0].level) || !IS_PC(ch))	
    {
        send_to_char("You can't do that.\n\r", ch);
        return;
    }

    for (max = 0 ;
	 max < pose_messages.size() && pose_messages[max].level < level ;
	 max++)
        ;

    int to_pose = number(0, max - 1);
    
    vector<int> ch_classes;
    for (int i=0;i<NCLASS;i++) 
        if(HasClass(ch,1<<i))
            ch_classes.push_back(i);
    int pose_class = ch_classes[number(0,ch_classes.size() - 1)];

    ring_log(NULL, "pose %d/%d class %d\n", to_pose, max, pose_class);
    ring_log(NULL, "poser %s\n", 
	     pose_messages[to_pose].poser_msg[pose_class].c_str());
    ring_log(NULL, "room %s\n",
	     pose_messages[to_pose].room_msg[pose_class].c_str());

    act(pose_messages[to_pose].poser_msg[pose_class],
	false, ch, 0, 0, TO_CHAR);
    act(pose_messages[to_pose].room_msg[pose_class],
	false, ch, 0, 0, TO_ROOM);
}
