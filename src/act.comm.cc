/* ************************************************************************
 *  file: act.comm.c , Implementation of commands.         Part of DIKUMUD *
 *  Usage : Communication.                                                 *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/04 12:57:31 $
*  $Revision: 1.32 $
 ************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cctype>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "interp.h"
#include "handler.h"
#include "db.h"
#include "utility.h"
#include "act.h"
#include "multiclass.h"
#include "util_str.h"
#include "find.h"
#include "utils.h"
#include "util_mem.h"

void do_say(COMMAND_ARGS) {
    if (apply_soundproof(ch))
        return;

    while(isspace(*argument))
        argument++;

    if (!*argument)
        send_to_char("Yes, but WHAT do you want to say?\n\r", ch);
    else {
        if (IS_PC(ch)) {
            if(IS_SET(ch->flags, PLR_DEFAULT_ISAY)) 
                do_comm(ch, argument, 462);
            else
                do_comm(ch, argument, 463);
        } else {
            act("$n says '$T'",
                FALSE,ch,0,argument,TO_ROOM);
            if (IS_SET(ch->flags, PLR_ECHO)) {
                act("You say '$T'",
                    FALSE,ch,0,argument,TO_CHAR);
            }
        }
    }
}


void tell_one(char_data *ch, char_data *vict,
              const char *message, int groupflag) {
    char buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
    const char* who;

    if (ch == vict) {
        if(!groupflag)
            send_to_char("You try to tell yourself something.\n\r", ch);
        return;
    } else if (GET_POS(vict) == POSITION_SLEEPING)	{
        if(!groupflag)
            act("$E is asleep, shhh.",FALSE,ch,0,vict,TO_CHAR);
        return;
    } else if (IS_SET(vict->flags, PLR_NOTELL) &&
               ((GET_TRUST(ch) < TRUST_CREATOR) ||
                (GET_TRUST(ch) < GET_TRUST(vict)))) {
        if(!groupflag)
            send_to_char("Sorry, that player is ignoring tells and can't hear you.\n\r",ch);

        return;
    } else if (IS_NPC(vict) && !(vict->desc)) {
        if(!groupflag)
            send_to_char("No-one by that name here..\n\r", ch);
        return;
    } else if (!vict->desc) {
        if(!groupflag)
            send_to_char("They can't hear you, link dead.\n\r", ch);
        return;
    }

    if (check_soundproof(vict)) {
        if(!groupflag)
            send_to_char("They can't hear you.\n\r", ch);
        return;
    }

    if(IS_WRITING(vict)) {
        if(!groupflag)
            send_to_char("That person is writing a message, and can't hear you.\n\r", ch);
        return;
    }

    who = groupflag ? "the group" : "you";

    if(CheckColor(vict)) {
        snprintf(buf, sizeof(buf), "%s%s ", ANSI_RED, GET_NAME(ch).c_str());
        if(IS_SET(ch->mob_act, ACT_POLYSELF)) {
            snprintf(buf2,sizeof(buf2),"(%s) ", 
		     GET_REAL_NAME(ch).c_str());
            strn_cat(buf,buf2, sizeof(buf));
        }
        snprintf(buf2,sizeof(buf2),"%stells %s '%s'%s\n\r",
                 ANSI_GREEN, who, message, ANSI_NORMAL);
        strn_cat(buf,buf2, sizeof(buf));
    } else {
        snprintf(buf,sizeof(buf),"%s ", GET_NAME(ch).c_str());
        if(IS_SET(ch->mob_act, ACT_POLYSELF)) {
            snprintf(buf2,sizeof(buf2),"(%s) ", GET_REAL_NAME(ch).c_str());
            strn_cat(buf,buf2, sizeof(buf));
        }
        snprintf(buf2,sizeof(buf2),"tells %s '%s'\n\r", who, message);
        strn_cat(buf,buf2,sizeof(buf));
    }
    send_to_char(buf, vict);

    if(IS_AFK(vict)) {
        if(!groupflag)
            print_ch(ch, "Your message was delivered, but %s is AFK\n\r",
                     GET_NAME(vict).c_str());
    } else if (IS_SET(ch->flags, PLR_ECHO) && !groupflag) {
        print_ch(ch, "You tell %s '%s'\n\r", GET_NAME(vict).c_str(), message);
    }

    if(IS_SET(ch->flags, PLR_NOTELL)) {
        if(!IS_GOD(ch)) {
            send_to_char("Your NOTELL has been disabled.\n\r", ch);
            REMOVE_BIT(ch->flags, PLR_NOTELL);
        } else
            send_to_char("Your NOTELL is still on.\n\r", ch);
    }
}

void do_tell_group(COMMAND_ARGS) {
    char_data*	leader;

    if(!IS_AFFECTED(ch, AFF_GROUP)) {
        send_to_char("You should try to join a group first.\n\r", ch);
        return;
    }

    while(isspace(*argument))
        argument++;

    if(!*argument) {
        send_to_char("Tell them what?\n\r", ch);
        return;
    }

    act("You tell the group '$T'",
        FALSE, ch, NULL, argument, TO_CHAR);

    leader = FindChar(ch->master);
    if(!leader)
        leader = ch;

    tell_one(ch, leader, argument, 1);

    EACH_FOLLOWER(leader, f)
    if(IS_AFFECTED(f, AFF_GROUP))
        tell_one(ch, f, argument, 1);
    END;
}

void do_tell(COMMAND_ARGS) {
    char_data *vict;
    char name[MAX_STRING_LENGTH], message[MAX_STRING_LENGTH];

    if (apply_soundproof(ch))
        return;

    if(cmd == 189)		// reply
    {
        if(!ch->reply_to) {
            send_to_char("Nobody's bothered you recently.\n\r", ch);
        } else if(!(vict = FindChar(ch->reply_to))) {
            send_to_char("They don't seem to be around any more.\n\r", ch);
            ch->reply_to = 0;
        } else {
            while(isspace(*argument))
                argument++;
            if(!*argument) {
                send_to_char("But what do you want to tell them?\n\r", ch);
                return;
            }

            vict->reply_to = ch->Ident();
            tell_one(ch, vict, argument, 0);
        }
    } else			// tell
    {
        half_chop(argument,name,message);

        if(!*name || !*message) {
            send_to_char("Who do you wish to tell what??\n\r", ch);
        } else if(!strcmp(name, "group")) {
            do_tell_group(ch, message, -1);
        } else if (!(vict = get_char_vis(ch, name))) {
            send_to_char("No-one by that name here..\n\r", ch);
        } else {
            if(ch != vict)
                vict->reply_to = ch->Ident();
            tell_one(ch, vict, message, 0);
        }
    }
}



void do_whisper(COMMAND_ARGS) {
    char_data *vict;
    char name[MAX_STRING_LENGTH], message[MAX_STRING_LENGTH];
    char buf[MAX_STRING_LENGTH],*mess;

    if (apply_soundproof(ch))
        return;

    half_chop(argument,name,message);

    if(!*name || !*message)
        send_to_char("Who do you want to whisper to.. and what??\n\r", ch);
    else if (!(vict = get_char_room_vis(ch, name)))
        send_to_char("No-one by that name here..\n\r", ch);
    else if (vict == ch) {
        act("$n whispers quietly to $mself.",FALSE,ch,0,0,TO_ROOM);
        send_to_char
        ("You can't seem to get your mouth close enough to your ear...\n\r",ch);
    }  else    {
        if (check_soundproof(vict))
            return;

        mess = escape(message);

        snprintf(buf,sizeof(buf),"%s$n%s whispers to you, '%s'%s",
                 UseColor(vict, ANSI_RED),
                 UseColor(vict, ANSI_GREEN),
                 mess,
                 UseColor(vict, ANSI_NORMAL));
        act(buf, FALSE, ch, 0, vict, TO_VICT);

        if(IS_AFK(vict)) {
            print_ch(ch, "Your message was delivered, but %s is AFK\n\r",
                     GET_REAL_NAME(vict).c_str());
        } else if (IS_SET(ch->flags, PLR_ECHO)) {
            print_ch(ch,"You whisper to %s, '%s'\n\r",
                     GET_REAL_NAME(vict).c_str(), mess);
        }
        act("$n whispers something to $N.", FALSE, ch, 0, vict, TO_NOTVICT);
    }
}


void do_ask(COMMAND_ARGS) {
    char_data *vict;
    char name[MAX_STRING_LENGTH], message[MAX_STRING_LENGTH];
    char buf[MAX_STRING_LENGTH],*mess;

    if (apply_soundproof(ch))
        return;

    half_chop(argument,name,message);

    if(!*name || !*message)
        send_to_char("Who do you want to ask something.. and what??\n\r", ch);
    else if (!(vict = get_char_room_vis(ch, name)))
        send_to_char("No-one by that name here..\n\r", ch);
    else if (vict == ch)	{
        act("$n quietly asks $mself a question.",FALSE,ch,0,0,TO_ROOM);
        send_to_char("You think about it for a while...\n\r", ch);
    }  else	{
        if (check_soundproof(vict))
            return;

        mess = escape(message);

        snprintf(buf,sizeof(buf),"%s$n%s asks you '%s'%s",
                 UseColor(vict, ANSI_RED),
                 UseColor(vict, ANSI_GREEN),
                 mess,
                 UseColor(vict, ANSI_NORMAL));
        act(buf, FALSE, ch, 0, vict, TO_VICT);

        if(IS_AFK(vict))
            print_ch(ch, "Your message was delivered, but %s is AFK\n\r",
                     GET_REAL_NAME(vict).c_str());
        else if(IS_SET(ch->flags, PLR_ECHO))
            print_ch(ch,"You ask %s, '%s'\n\r", GET_REAL_NAME(vict).c_str(), mess);

        act("$n asks $N a question.",FALSE,ch,0,vict,TO_NOTVICT);
    }
}



#define MAX_NOTE_LENGTH 1000      /* arbitrary */

void do_write(COMMAND_ARGS) {
    obj_data *paper = 0, *pen = 0;
    char papername[MAX_INPUT_LENGTH], penname[MAX_INPUT_LENGTH];

    argument_interpreter(argument, papername, penname);

    if (!ch->desc)
        return;

    if (!*papername)  /* nothing was delivered */
    {
        send_to_char("write (on) papername (with) penname.\n\r", ch);
        return;
    }

    if (!*penname) {
        send_to_char("write (on) papername (with) penname.\n\r", ch);
        return;
    }
    if (!(paper = get_obj_in_list_vis(ch, papername, ch->carrying)))	{
        print_ch(ch, "You have no %s.\n\r", papername);
        return;
    }
    if (!(pen = get_obj_in_list_vis(ch, penname, ch->carrying)))	{
        print_ch(ch, "You have no %s.\n\r", papername);
        return;
    }

    /* ok.. now let's see what kind of stuff we've found */
    if (pen->type_flag != ITEM_PEN) {
        act("$p is no good for writing with.",FALSE,ch,pen,0,TO_CHAR);
    } else if (paper->type_flag != ITEM_NOTE)    {
        act("You can't write on $p.", FALSE, ch, paper, 0, TO_CHAR);
    } else if (paper->action_description.size()) {
        send_to_char("There's something written on it already.\n\r", ch);
        return;
    } else {
        /* we can write - hooray! */
        send_to_char("Ok.. go ahead and write.. end the note with a @.\n\r", ch);
        act("$n begins to jot down a note.", TRUE, ch, 0,0,TO_ROOM);
        paper->action_description = "";
        descriptor_data* tmp_desc = FindDescriptor(ch->desc);
        if (tmp_desc) {
            tmp_desc->sstr = &paper->action_description;
            tmp_desc->max_str = MAX_NOTE_LENGTH;
        } else 
            print_log("Evil Nasty stuff happening in do_write.");
    }
}

void do_more(COMMAND_ARGS) {
    send_to_char("use \"set continuous\" instead\n\r", ch);
}
