/*
 * Copr. 1994-2002 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/04 12:57:31 $
*  $Revision: 1.119 $
*/

#include "system.h"

#include <cctype>
#include <cstdio>
#include <arpa/telnet.h>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#ifdef HAVE_TIME_H
#include <time.h>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "interp.h"
#include "db.h"
#include "race.h"
#include "board.h"
#include "act.h"
#include "utility.h"
#include "cmdtab.h"
#include "multiclass.h"
#include "handler.h"
#include "page.h"
#include "recept.h"
#include "util_str.h"
#include "util_num.h"
#include "fight.h"
#include "spells.h"
#include "ringlog.h"
#include "periodic.h"
#include "actor.h"
#include "util_mem.h"
#include "util_num.h"
#include "utils.h"
#include "vnum.h"
#include "timers.h"
#include "CAliases.h"
#include "textfiles.h"
#include "siteban.h"
#include "mobact.h"
#include "opinion.h"
#include "CGuild.h"
#include "security.h"

inline int STATE(descriptor_data* d) {
    return d->connected;
}

#define	MAX_NAME_LEN	15

/* forward declarations */
bool do_huh(char_data *ch, char *arg);
void enter_game(descriptor_data* d, int to_room);
void nanny_name(descriptor_data* d, const char* arg);
void nanny_password(descriptor_data* d, const char* arg);
void nanny_confirm(descriptor_data* d, const char* arg);
void nanny_auth(descriptor_data* d, const char* arg);
void nanny_motd(descriptor_data* d, const char* arg);
void nanny_imotd(descriptor_data* d, const char* arg);

int show_motd(descriptor_data* d);
int show_imotd(descriptor_data* d);
void request_auth(descriptor_data* d);
bool check_reconnect(descriptor_data* d);
void reconnect(descriptor_data* d, char_data* ch);
void create_player(char_data* ch);

#ifdef __cplusplus
extern "C" {
#endif
#ifndef HAVE_TIME_H
   long time(long*);
#endif
    char* crypt(const char*, const char*);
#ifdef __cplusplus
};
#endif

char echo_on[]  = {IAC, WONT, TELOPT_ECHO, '\r', '\n', '\0'};
char echo_off[] = {IAC, WILL, TELOPT_ECHO, '\0'};
int WizLock;
int plr_tick_count=0;
int connected = 0;
int CHAOS = 0;
int PAWN_SHOP = 0;
int DISASTER = 0;
int DISASTERNUM = 0;

char* AUTH_MESSAGE =
    "--------------->>>>>>>>>>>>>>>>>>>ATTENTION<<<<<<<<<<<<<<<<<----------------\n\r\n\r"

    "New Players must wait! for an Immortal to authorize their entrance into\n\r"
    "the MUD\n\r\n\r"

    "By pressing the return key you are paging any available Immortal that you\n\r"
    "wish to enter the game. If you get no response then either your name is\n\r"
    "inappropiate or no Immortal is currently available. Please try again since\n\r"
    "we value you as a player and look forward to seeing you again!\n\r\n\r"

    "PLEASE BE PATIENT AND ALLOW AN IMMORTAL TO REVIEW YOUR CASE AND AUTHORIZE YOU!\n\r\n\r";

void hide_test(char_data *ch, int cmd) {
    /* for now legal commands include tell/gtell, can be removed later */
    static int legal[]={8 /*exits*/, 15 /*look*/, 16 /*score*/, 19 /*tell*/,
                        20 /*inventory*/, 38 /*help*/, 39 /*who*/,
                        54 /*news*/, 55 /*equipment*/, 62 /*weather*/,
                        65 /*last*/, 69 /*save*/, 76 /*time*/,
                        80, 81, 82, /*idea, bug, typo*/ 152, /* sneak */
                        153 /*hide*/, 156 /* steal */,
                        164 /* practise */, 168 /*info*/, 170 /*practice*/,
                        174 /*levels*/, 186 /*ooc*/, 189 /*reply*/,
                        193 /*set*/, 200 /*wizlist*/,
                        201 /*consider*/, 212 /*credits*/,
                        215 /*deafen*/, 234 /*whozone*/,
                        236 /*attribute*/, 237 /*world*/, 238 /*allspells*/,
                        247 /*chpwd*/, 253 /*leeches*/,
                        259 /*spells*/, 320 /*commands*/, 323 /*gtell*/,
                        324 /*alias*/, 325 /*unalias*/, 335 /*cls*/,
                        348 /*flags*/, 351 /*helptopics*/,
                        400 /*motd*/, 404 /*page*/, 417 /*channels*/,
                        406 /*policy*/, 428 /* herolist */,
                        441 /* aclan */, 442 /*clans*/,
                        447 /*palm*/, 448 /*place*/,
                        449 /*spy*/ , 450 /*trail*/,
                        461 /* legendlist */,
			302 /* keywords */,
			74 /* stat */,
                        0};
    static int sneak_legal[] = {1,2,3,4,5,6, /*directions*/
                        7, /*enter*/
                        103, /*leave*/
                        0};


    if (!IS_AFFECTED(ch, AFF_HIDE)
	|| affected_by_spell(ch, SKILL_CHAMELEON)
	|| affected_by_spell(ch, SKILL_CAMOUFLAGE))
        return;
        
    /* special case for inside do_move */
    if (IS_AFFECTED(ch, AFF_SNEAK) && (cmd == 0))
        return; 
        
    /* special sneak protected command list */
    if (IS_AFFECTED(ch, AFF_SNEAK))
        for (const int* ptr = sneak_legal ; *ptr ; ++ptr)
            if(*ptr == cmd &&
	       (!IS_PC(ch) ||
		IS_IMMORTAL(ch) ? true : number(1,101) <= GET_SKILL(ch, SKILL_SNEAK)))
                return;

    for(const int* ptr = legal ; *ptr ; ++ptr)
        if(*ptr == cmd)
            return;

    unhide(ch);
}

void command_interpreter(char_data *ch, char *argument, int expand) {
    command_info* cmd;
    char* input;
    char* arg;
    char expanded[MAX_INPUT_LENGTH];
    char command[MAX_INPUT_LENGTH];
    char died[MAX_INPUT_LENGTH + 60];
    int real_level;

    if(ch->board)
        ch->board->done();

    if(ch->freeze) {
        send_to_char("You can't do anything, you are frozen from head to toe!\n\r",ch);
        return;
    }
    char_data* mount;
    if ((mount = FindChar(MOUNTED(ch)))) {
        if (ch->in_room != mount->in_room)
            Dismount(ch, POSITION_STANDING);
    }

    /* Find first non blank */
    while(isspace(*argument))
        argument++;

    if(*argument == 0)		// check null command
        return;

    if(expand && !ch->aliases.empty())
        input = ch->aliases.Expand(argument, expanded, sizeof(expanded));
    else
        input = argument;

    /* Find length of first word, special case ' for say here so that first
       word of ' doesn't get lowercased */
    if(*input == '\'') {
        if (IS_SET(ch->flags, PLR_DEFAULT_ISAY))
            strncpy(command, "isay",sizeof(command));
        else
            strncpy(command, "say",sizeof(command));
        arg = input + 1;
    } else {
        char* ptr;

        for(arg = input, ptr = command ; *arg && !isspace(*arg) ; arg++)
            *ptr++ = LOWER(*arg);
        *ptr = 0;
    }

    ring_log(0, "%s: %s\n", GET_NAME(ch).c_str(), argument);

    snprintf(died, sizeof(died), "actor: %s: died in action: %s\n",
             GET_NAME(ch).c_str(), input);

    BEGIN_ACTOR(ch) 
        {
            if((cmd = lookup_command(command, 0)) == 0) {
                do_huh(ch, input);
                continue;
            }

            if(IS_AFK(ch)) {
                do_afk(ch, "", 420);
                if(cmd->index == 420)
                    continue;
            }

            real_level = GetRealLevel(ch);

            if((!IS_GOD(ch) && (real_level < cmd->minimum_level)) ||
                    (cmd->godcmd && !IS_SET(ch->god_cmds, cmd->godcmd))) {  
                send_to_char("Arglebargle, glop-glyf!?!\n\r", ch);
            } else if(ch->timers[CRAFT_TIMER] &&
                      (IS_SET(ch->mob_act, ACT_CONCEN) ?
                       !IS_SET(cmd->minimum_position, whActing) :
                       !IS_SET(cmd->minimum_position, whBusy))) {
                send_to_char("One thing at a time kimosabe.\n\r", ch);
            } else if(!IS_SET(cmd->minimum_position, 1 << GET_POS(ch))) {
                switch(GET_POS(ch)) {
                case POSITION_DEAD:
                    send_to_char("Lie still; you are DEAD!!! :-( \n\r", ch);
                    break;
                case POSITION_INCAP:
                case POSITION_MORTALLYW:
                    send_to_char(
                        "You are in a pretty bad shape, unable to do anything!\n\r", ch);
                    break;

                case POSITION_STUNNED:
                    if (IS_AFFECTED(ch, AFF_PARALYSIS))
                        send_to_char(
                            "You are paralyzed, you can't do much of anything!\n\r", ch);
                    else
                       send_to_char(
                            "All you can do right now, is think about the stars!\n\r", ch);
                    break;
                case POSITION_SLEEPING:
                    send_to_char("In your dreams, or what?\n\r", ch);
                    break;
                case POSITION_RESTING:
                    send_to_char("Nah... You feel too relaxed to do that..\n\r", ch);
                    break;
                case POSITION_SITTING:
                    send_to_char("Maybe you should get on your feet first?\n\r",ch);
                    break;
                case POSITION_STANDING:
                    send_to_char("You can't do that right now.\n\r", ch);
                    break;
                }
            } else if(MOUNTED(ch) && !IS_SET(cmd->minimum_position, whMounted)) {
                send_to_char("You can't do that aboard this beast.\n\r", ch);
            } else if(FIGHTING(ch) && !IS_SET(cmd->minimum_position, whFighting)) {
                send_to_char("You're a little busy right now.\n\r", ch);
            } else if(cmd->command_pointer == 0) {
                send_to_char("Sorry, but that command has yet to be implemented...\n\r",
                             ch);
            } else if(cmd->index <= 6 || no_specials || !special(ch, cmd->index, arg)) {
                /* never log directions or chpwd command */
                if(cmd->index > 6 && cmd->index != 247) {
                    if (IS_SET(ch->flags, PLR_LOGALL)) {
                        print_slog("%s:%s %s (logall)",
                                   GET_REAL_NAME(ch).c_str(), command, arg);
                    } else if(IS_GOD(ch) && (GET_TRUST(ch)>=LOW_LOG_ALL)&&
                              (GET_TRUST(ch)<=HIGH_LOG_ALL)) {
                        print_slog("%s:%s %s (std log)",
                                   GET_REAL_NAME(ch).c_str(), command, arg);
                    }
                }

                hide_test(ch, cmd->index);

                WAIT_STATE(ch, 1);		// default wait for 1 tick...

                (*cmd->command_pointer)(ch, arg, cmd->index);
            }
        }
    ACTOR_FAILED
        {
            ring_log(0, died);
        }
    END_ACTOR;
}

void argument_interpreter(const char *argument,char *first_arg,char *second_arg ) {
    char* arg;

    do {
        /* Find first non blank */
        while(isspace(*argument))
            argument++;

        /* Find length of first word */
        for(arg = first_arg ;
                *argument && !isspace(*argument) ;
                arg++, argument++)
            *arg = LOWER(*argument);
        *arg = '\0';
    } while( fill_word(first_arg));

    do {
        /* Find first non blank */
        while(isspace(*argument))
            argument++;

        /* Find length of first word */
        for(arg = second_arg ;
                *argument && !isspace(*argument) ;
                arg++, argument++)
            *arg = LOWER(*argument);
        *arg = '\0';
    } while( fill_word(second_arg));
}


int special(char_data *ch, int cmd, char *arg) {
    return OccurToPresent(ch, occurCommand, cmd, arg);
}

bool do_huh(char_data* ch, char* command) {
    if(!OccurToPresent(ch, occurHuh, 0, command)) {
        send_to_char("Pardon? \n\r", ch);
        return false;
    }

    return true;
}

/* *************************************************************************
 *  Stuff for controlling the non-playing sockets (get name, pwd etc)       *
 ************************************************************************* */
bool parse_name(const char *arg, char *name) {
    int i;

    /* skip whitespaces */
    for (; isspace(*arg); arg++)
        ;

    for(i = 0 ; *arg ; i++) {
        if(!isalpha(*arg) || i >= MAX_NAME_LEN)
            return 1;
        *name++ = *arg++;
    }

    *name = 0;

    if (!i)
        return true;

    return false;
}


/* returns true if name is the name of a mob */

class con_state {
public:
    int echo;
    const char* mesg;
}
con_states[] =
    {
        { 1, (const char*) 0},					// CON_PLAYING
        { 1, "Name: "},				// CON_NAME
        { 0, "Password: "},				// CON_PASSWORD
        { 0, "New Character, Verify Password: "},	// CON_CONFIRM
        { 1, AUTH_MESSAGE },			// CON_AUTH
        { 1, "Type Enter to Continue:"},		// CON_MOTD
        { 1, "Type Enter to Continue:"},		// CON_IMOTD
        { 1, "Site Authorization, please wait:" },	// CON_IDENTD
        { 1, (const char*) 0 },				// CON_RECONNECT
        { 1, (const char*) 0 }					// CON_GREETING
    };

void set_connected(descriptor_data* d, int state) {
    switch(state) {
    case CON_GREETING:
        greeting.send(d);
        state = CON_NAME;
        break;

    case CON_AUTH:
        if(BanCheck(d, checkCreate)) {
            SEND_TO_Q("Your site has been banned.\n\r", d);
            state = CON_DISCONNECT;
        } else if((AUTH_PLAYER == 0 || player_count <= 0)) {
            char_data* tmp_char = FindChar(d->character);
            if (tmp_char)
                create_player(tmp_char);
            else 
                print_log("silly stuff in set_connected CON_AUTH");
            return;
        } else {
            d->auth_state = NEWBIE_CHANCES;
            request_auth(d);
        }
        break;

    case CON_MOTD:
        if((state = show_motd(d)) != CON_IMOTD)
            break;

    case CON_IMOTD:
        state = show_imotd(d);
        break;

    }

    if(state >= 0 && state <= CON_GREETING) {
        con_state*	s = con_states + state;

        SEND_TO_Q(s->echo ? echo_on : echo_off, d);
        if(s->mesg)
            SEND_TO_Q(s->mesg, d);
    }
    char_data* tmp_char = FindChar(d->character);
    switch(state) {
    case CON_PLAYING:
        if (tmp_char) 
            enter_game(d, tmp_char->hometown);
        else
            print_log("silly stuff in CON_PLAYING in set_connected");
        break;

    case CON_NAME:
        if(tmp_char) {
            if(tmp_char->password.length())
                tmp_char->password = "";

            delete tmp_char;
            d->character = 0;
        }
        break;

    case CON_RECONNECT:
        state = CON_PLAYING;
        break;
    }

    d->connected = state;
}

/* deal with newcomers and other non-playing sockets */
void nanny(descriptor_data *d, const char *arg) {
    char_data* tmp_char = FindChar(d->character);
    ring_log(0, "nanny: name=%s: state=%d: %s\n",
             tmp_char ? GET_NAME(tmp_char).c_str() : "unnamed",
             STATE(d), STATE(d) == CON_PASSWORD ? ">>SECRET<<" : arg);

    switch (STATE(d)) {
    case CON_DISCONNECT:
        close_socket(d);
        break;

    case CON_PLAYING:
        log("Nanny called while CON_PLAYING");
        break;

    case CON_NAME:
        nanny_name(d, arg);
        break;
    case CON_PASSWORD:
        nanny_password(d, arg);
        break;
    case CON_CONFIRM:
        nanny_confirm(d, arg);
        break;
    case CON_AUTH:
        nanny_auth(d, arg);
        break;
    case CON_MOTD:
        nanny_motd(d, arg);
        break;
    case CON_IMOTD:
        nanny_imotd(d, arg);
        break;

    default:
        log("Nanny: illegal state of con'ness");
        break;
    }
}

void nanny_name(descriptor_data* d, const char* arg) {
    char	name[MAX_NAME_LEN + 1];

    if(!*arg)
        set_connected(d, CON_NAME);
    else if(parse_name(arg, name)) {
        SEND_TO_Q("Illegal name, please try another.\n\r", d);
        set_connected(d, CON_NAME);
    } else {
        char_data* tmp_char = FindChar(d->character);
        if(!tmp_char) {
            tmp_char = new char_data;
            d->character = tmp_char->Ident();
            set_descriptor(tmp_char, d);
        }
        if(LoadChar(tmp_char, name, READ_FIRST))
            tmp_char->desc = d->Ident();
        else {
            /* new character */
            if (!legal_name(name)) {
                SEND_TO_Q("Illegal name, please try another.\n\r", d);
                set_connected(d, CON_NAME);
                return;
            }
            name[0] = toupper(name[0]);
            tmp_char->name = name;
            tmp_char->short_descr = tmp_char->name;
        }

        set_connected(d, CON_PASSWORD);
    }
}

void nanny_password(descriptor_data* d, const char* arg) {
    char_data* tmp_char = FindChar(d->character);
    if (!*arg)
        set_connected(d, CON_DISCONNECT);
    else if(tmp_char && !tmp_char->password) {   // new character
        if(AUTH_PLAYER == -1 || WizLock) {
            SEND_TO_Q(
                "\n\rNew characters are not being allowed at this time.\n\r", d);
            set_connected(d, CON_DISCONNECT);
        } else {
            tmp_char->password = arg;
            set_connected(d, CON_CONFIRM);
        }
    } else if(tmp_char && strcmp(tmp_char->password, crypt(arg, tmp_char->password))) {				// password mismatch
        track_bad_password(d, arg);
    } else if(tmp_char && GET_TRUST(tmp_char) < WizLock) {
        SEND_TO_Q("\n\rThe game is locked.  Please try again later.\n\r", d);
        set_connected(d, CON_DISCONNECT);
    } else if(BanCheck(d, checkLogin)) {
        SEND_TO_Q("Your site has been banned.\n\r", d);
        set_connected(d, CON_DISCONNECT);
    } else {
        if(!check_reconnect(d))
            set_connected(d, CON_MOTD);
    }
}

void nanny_motd(descriptor_data* d, const char* arg) {
    set_connected(d, CON_IMOTD);
}

void nanny_imotd(descriptor_data* d, const char* arg) {
    set_connected(d, CON_PLAYING);
}

void nanny_confirm(descriptor_data* d, const char* arg) {
    char_data* tmp_char = FindChar(d->character);
    if(strcmp(tmp_char->password, arg))
        set_connected(d, CON_NAME);
    else
        set_connected(d, CON_AUTH);
}

void nanny_auth(descriptor_data* d, const char* arg) {
    char_data* tmp_char = FindChar(d->character);
    if(tmp_char && d->auth_state == NEWBIE_START)
        create_player(tmp_char);
    else if(--d->auth_state <= NEWBIE_AXE)
        close_socket(d);
    else
        request_auth(d);
}

void request_auth(descriptor_data* d) {
    char	buf[256];

    snprintf(buf, sizeof(buf),
             "You have %d chances remaining\n\r", d->auth_state);
    SEND_TO_Q(buf, d);

    char_data* tmp_char = FindChar(d->character);
    snprintf(buf, sizeof(buf),
             "[%s awaits authorization]\n\r", tmp_char ? GET_NAME(tmp_char).c_str(): "<NULL>");
    WriteToImmort(buf, 0);
}

bool check_reconnect(descriptor_data* d) {
    char_data* tmp_char = FindChar(d->character);
    if (!tmp_char) {
        print_log("bad stuff in check_reconnect");
        return false;
    }
    const char*	conn = GET_REAL_NAME(tmp_char);
    char_data*	ch = 0;

    EACH_CHARACTER(ch) 
        {
            descriptor_data* tmp_desc = FindDescriptor(ch->desc);
            if(tmp_desc != d &&
                    ch != tmp_char &&
                    IS_PC(ch) &&
                    !str_cmp(conn, GET_REAL_NAME(ch))) {
                reconnect(d, ch);
                return true;
            }
        }
    END;

    return false;
}

void reconnect(descriptor_data* d, char_data* ch) {
    char	buf[MAX_STRING_LENGTH];
    bool	overtake = false;

    while(ch&&FindChar(ch->curr))
        ch = FindChar(ch->curr);
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if(tmp_desc) {				// nuke old descriptor
        tmp_desc->character = 0;

        close_socket(tmp_desc);

        overtake = true;
    }

    delete FindChar(d->character);
    set_descriptor(ch, d);
    d->character = ch->Ident();

    ch->timer = 0;

    if(!IS_IMMORTAL(ch))
        ch->invis_level = 0;

    SEND_TO_Q("Reconnecting.\n\r", d);
    check_hostname(d);

    if(ch->was_in_room != NOWHERE) {
        char_from_room(ch);
        char_to_room(ch, ch->was_in_room);
        ch->was_in_room = NOWHERE;
    }

    act(overtake ?
        "$n shudders and screams in agony as $s mind is taken over." :
        "$n has reconnected.",
        TRUE, ch, 0, 0, TO_ROOM);

    snprintf(buf, sizeof(buf),
             "%s(%s) has reconnected.",
             GET_REAL_NAME(ch).c_str(), d->hostname.c_str());
    slog(buf);
    WriteToImmort(buf, ch->invis_level);

    if(IS_IMMORTAL(ch))
        list_pages(ch, 0);

    connected++;

    set_connected(d, CON_RECONNECT);

    char_data* target;

    // if they lost link while fighting give them a chance
    // to finish what they started.
    if(ch->was_fighting &&
            (target = FindChar(ch->was_fighting)) &&
            !target->fighting) {
        if(target->in_room == ch->in_room) {			// mob's in same room, attack the loser
            act("$n says, 'I've been looking for you!'",
                FALSE, target, NULL, NULL, TO_ROOM);
            act("You say, 'I've been looking for you!'",
                FALSE, target, NULL, NULL, TO_CHAR);
            do_attack(target, ch);
        } else {			// mob's elsewhere, track him down
            AddHated(target, ch);
            SetHunting(target, ch);
        }
    }

    ch->was_fighting = 0;
}

void create_player(char_data* ch) {
    char*	pwd = crypt(ch->password, GET_NAME(ch));
    char_data*	tch = 0;
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if (!tmp_desc) {
        print_log("bad stuff happening in create_player");
        return;
    }

    // do one last check for player dupping before entering the game
    // We can't just use the check reconnect, because the passwds might
    // be different (different people creating same char at same time)
    EACH_CHARACTER(tch) 
        {
            if(tch->desc != ch->desc &&
                    tch != ch &&
                    IS_PC(tch) &&
                    !str_cmp(GET_REAL_NAME(ch), GET_REAL_NAME(tch))) {
                // Theres a double!  Start over
                SEND_TO_Q("Someone just stole your name!  Try again.\n\rName: ",
                          tmp_desc);
                set_connected(tmp_desc, CON_NAME);
                return;
            }
        }
    END;

    print_log("%s(%s) New Character",
              ch->name.c_str(), tmp_desc->hostname.c_str());

    ch->password = pwd;

    tmp_desc->prompt_timer = 1;

    char_to_world(ch);
    char_to_room(ch, ROOM_WOMB);

    set_connected(tmp_desc, CON_RECONNECT);

    do_look(ch, "", 0);
}

int show_motd(descriptor_data* d) {
    char_data* tmp_char = FindChar(d->character);
    if(tmp_char&& tmp_char->motd < motd_time) {
        tmp_char->motd = motd_time;
        motd.send(d);
        return CON_MOTD;
    }

    return CON_IMOTD;
}

int show_imotd(descriptor_data* d) {
    char_data* tmp_char = FindChar(d->character);
    if(tmp_char && GET_TRUST(tmp_char) && (tmp_char->imotd < imotd_time)) {
        tmp_char->imotd = imotd_time;
        imotd.send(d);
        return CON_IMOTD;
    }

    return CON_PLAYING;
}

void enter_game(descriptor_data* d, int to_room) {
    int time_off;
    char_data* ch = FindChar(d->character);

    print_see_log(ch, "%s(%s) connected",
		  ch->name.c_str(), d->hostname.c_str());
    print_see_log(ch, "Loading %s's equipment", ch->name.c_str());

    connected++;

    ch->desc = d->Ident();

    check_hostname(d);

    if(ch->guild>0 && !CGuild::FindGuild(ch->guild))
        print_see_log(ch, "%s has illegal guild: %d",
                      GET_IDENT(ch).c_str(), ch->guild);

    if(ChargeRent(ch))
        /* if they run out of rent, just load the aliases */
        LoadChar(ch, GET_IDENT(ch), READ_ALIASES);
    else
        /* otherwise we load everything else in the file */
        LoadChar(ch, GET_IDENT(ch), READ_SECOND);

    /* if we crashed or shutdown while they were link dead, the invis
       level will have been saved as WizInvis, fix it here */
    if(ch->invis_level && !IS_GOD(ch))
        ch->invis_level = 0;
    else if(ch->invis_level > GET_TRUST(ch))
        ch->invis_level = GET_TRUST(ch);

    /* if been gone more than 24 hours kill all the affects */
    time_off = time(0) - ch->logon;
    if(time_off >= (24 *60 * 60))
        affect_remove_all(ch);

    /* if they rented out heal them for the time they've been gone */
    time_off /= SECS_PER_MUD_HOUR;
    if((ch->in_room > 0) && (time_off > 0)) {
        int gain, limit, gained = 0;

        time_off *= 2;		/* double normal healing rate */

        SET_POS(ch, POSITION_SLEEPING);

        gain = mana_gain(ch) * time_off + GET_MANA(ch);
        limit = mana_limit(ch);
        if(GET_MANA(ch) != limit) {
	    ch->mana = min(limit, gain);
            gained = 1;
        }

        gain = hit_gain(ch) * time_off + GET_HIT(ch);
        limit = hit_limit(ch);
        if(GET_HIT(ch) != limit) {
            ch->hit = min(limit, gain);
            gained = 1;
        }

        gain = move_gain(ch) * time_off + GET_MOVE(ch);
        limit = move_limit(ch);
        if(GET_MOVE(ch) != limit) {
            ch->move = min(limit, gain);
            gained = 1;
        }

        SET_POS(ch, POSITION_STANDING);

        if(gained) {
            send_to_char("You recovered while you rested.\n\r", ch);
        }
    }

    /* save to make sure everything's still consistent */
    SaveChar(NULL, ch, AUTO_RENT, TRUE);

    char_to_world(ch);

    ch->in_room = NOWHERE;

    if((to_room == NOWHERE) ||
            (to_room == AUTO_RENT) ||
            (to_room == 0) ||
            (to_room == ROOM_STORAGE) ||
            !real_roomp(to_room))
        to_room = IS_GOD(ch) ? ROOM_IMMORT_HOME : ROOM_RECALL;

    char_to_room(ch, to_room);

    if(GET_HIT(ch) < 1) {
        ch->hit = 1;
        update_pos(ch);
    }

    REMOVE_BIT(ch->mob_act, ACT_PATTACK);
    REMOVE_BIT(ch->delete_flag, HOUSED);

    act("$n has entered the game.",
        TRUE, ch, 0, 0, TO_ROOM);
    do_look(ch, "",15);
    if(IS_GOD(ch))
        list_pages(ch, 0);
    d->prompt_timer = 1;

    // start up periodic actions
    start_eating(ch);
}
