/************************************************************************\
* File: whod.c, WHO Daemon.                          Adapted for DIKUMUD *
* Version: 1.01								 *
* Usage: Set up port to answer external WHO-calls to the MUD             *
* Copyright (c) 1992, d90-jkr@nada.kth.se (Johan Krisar),		 *
*		      robert@diku.dk (Robert Martin-Legene),             *
*                           DikuMud is a copyright (c) of the Diku Group *
*									  *
*  $Author: dwb $							  *
*  $Date: 2003/02/25 06:34:13 $						  *
*  $Revision: 1.25 $							  *
\************************************************************************/

#include "system.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/time.h>
#include <signal.h>
#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <cctype>

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "multiclass.h"
#include "comm.h"
#include "db.h"
#include "util_str.h"
#include "utility.h"
#include "whod.h"
#include "ns.h"
#include "constants.h"
#include "sblock.h"

/************************************************************************\
*                                                                        *
*      Opens a port (the port # above the port # the game itself is	 *
*      being run). On this port people can connect to see who's on.	 *
*	 The player wont have to enter the game to see if it's worth	 *
*      playing at the time, thus saving money.				 *
*									 *
*	 We hope you can use it. If you have problems/questions,	 *
*      ask either of us: d90-jkr@nada.kth.se or robert@diku.dk		 *
*									 *
*									 *
*      Change the following #define-statements to adjust the             *
*      WHOD to your server.                                              */

/* *** The following statement sets the name of the MUD in WHOD      *** */
#define MUDNAME "The Dead of Night"

/* *** The following statement will send a message to the system log *** */
#define LOG(msg) log(msg)

/* *** Time to wait for disconnection (in seconds)                   *** */
#define WHOD_DELAY_TIME 1

/* *** Show linkdead people on the list as well ?  1=yes, 0=no       *** */
#define DISPLAY_LINKDEAD 1

#define WHOD_OPENING 1
#define WHOD_OPEN    2
#define WHOD_DELAY   3
#define WHOD_END     4
#define WHOD_CLOSED  5
#define WHOD_CLOSING 6

enum {
    SHOW_NAME,
    SHOW_CLASS,
    SHOW_LEVEL,
    SHOW_TITLE,
    SHOW_INVIS,
    SHOW_SITE,
    SHOW_WIZLEVEL,
    SHOW_ON
};

static const char* modes[] = {
    "name",
    "class",
    "level",
    "title",
    "wizinvis",
    "site",
    "wizlevel",
    "on",
    "\n"
};


enum {
    MASK_NAME = 1 << SHOW_NAME,
    MASK_CLASS = 1 << SHOW_CLASS,
    MASK_LEVEL = 1 << SHOW_LEVEL,
    MASK_TITLE = 1 << SHOW_TITLE,
    MASK_INVIS = 1 << SHOW_INVIS,
    MASK_SITE = 1 << SHOW_SITE,
    MASK_WIZLEVEL = 1 << SHOW_WIZLEVEL,
    MASK_ON = 1 << SHOW_ON
};

#define WRITE(d,msg) if((write((d),(msg),strlen(msg)))<0){\
                            perror("whod.c - write");}

/* *** Internal variables *** */
static long   disconnect_time;
static int    whod_socket, whod_request;
static int    whod_mode = (MASK_NAME |
			   MASK_LEVEL |
			   MASK_CLASS |
			   MASK_TITLE);
static int    state;
static int    whod_port;

/*       ------ WHOD interface for use inside of the game ------        */

/* Function   : do_whod
 * Parameters : doer, argument string, number of WHOD command (not used)
 * Returns    : --
 * Description: MUD command to set the mode of the WHOD-connection according
 *              to the command string.                                  */
void do_whod (COMMAND_ARGS) 
{
    char buf [256];
    char tmp [MAX_STRING_LENGTH];
    int  bit;

    half_chop(argument, buf, tmp);
    if (!*buf)
    {
        send_to_char("Current WHOD mode:\n\r------------------\n\r", ch);
        snprintbit(whod_mode,modes, buf,sizeof(buf));
        strncat(buf,"\n\r",sizeof(buf));
        send_to_char(buf,ch);
        return;
    }

    if(!str_cmp(buf, "on"))
    {
	if(!IS_SET(whod_mode, MASK_ON))
	{
	    SET_BIT(whod_mode, MASK_ON);
	    send_to_char("WHOD turned on\n\r", ch);
	    print_log("WHOD turned on by %s.",GET_NAME(ch).c_str());
	}
	else
	    send_to_char("WHOD already on\n\r", ch);
    }
    else if(!str_cmp(buf, "off"))
    {
	if(IS_SET(whod_mode, MASK_ON))
	{
	    REMOVE_BIT(whod_mode, MASK_ON);
	    send_to_char("WHOD turned off.\n\r",ch);
	    print_log("WHOD turned off by %s.",GET_NAME(ch).c_str());
	}
	else
	    send_to_char("WHOD already off\n\r", ch);
    }
    else if ((bit = old_search_block(buf,0,strlen(buf),modes,false)) == -1) 
    {
        send_to_char("That mode does not exist.\n\r"
		     "Available modes are:\n\r", ch);
        *buf='\0';
        for (bit = 0; *modes [bit] != '\n'; bit++) {
            strncat(buf,modes[bit],sizeof(buf));
            strncat(buf," ",sizeof(buf));
        }
        strncat(buf,"\n\r",sizeof(buf));
        send_to_char(buf,ch);
    }
    else
    {
	bit--;
	if (IS_SET(whod_mode,1<<bit)) 
	{
	    snprintf(buf, sizeof(buf),
		     "%s will not be shown on WHOD.\n\r", modes[bit]);
	    *buf = toupper(*buf);
	    send_to_char(buf,ch);
	    snprintf(buf, sizeof(buf), 
		     "%s removed from WHOD by %s.",
		     modes[bit],GET_NAME(ch).c_str());
	    *buf = toupper(*buf);
	    LOG(buf);
	    REMOVE_BIT(whod_mode,1<<bit);
	}
	else
	{
	    snprintf(buf, sizeof(buf),
		     "%s will now be shown on WHOD.\n\r", modes[bit]);
	    *buf = toupper(*buf);
	    send_to_char(buf, ch);
	    snprintf(buf, sizeof(buf),
		     "%s added to WHOD by %s.", 
		     modes[bit],GET_NAME(ch).c_str());
	    *buf = toupper(*buf);
	    LOG(buf);
	    SET_BIT(whod_mode,1<<bit);
	}
    }
}



/*          ------ WHO Daemon staring here ------          */

/* Function   : init_whod
 * Parameters : Port #+1 the daemon should be run at
 * Returns    : --
 * Description: Opens the WHOD port and sets the state of WHO-daemon to
  		OPEN							 */
void init_whod(int port) 
{
    whod_port = port + 1;
    LOG("WHOD port opened.");
    whod_socket = init_socket(whod_port);
    state = WHOD_OPEN;
}

/* Function   : close_whod
 * Parameters : --
 * Returns    : --
 * Description: Closes the WHOD port and sets the state of WHO-daemon to
 *              CLOSED.                                                  */
void close_whod (void) {
    if (state != WHOD_CLOSED) {
        state = WHOD_CLOSED ;
        close(whod_socket);
        LOG("WHOD port closed.");
    }
}

/* Function   : whod_loop
 * Parameters : --
 * Returns    : --
 * Description: Serves incoming WHO calls.                              */
void whod_loop(void) 
{
    int	  players = 0, gods = 0;
    socklen_t size;
    fd_set  in;
    long    plyr_class;
    timeval timeout;
    sockaddr_in newaddr;
    char_data *ch;
    char hostname[255];
    string_block sb;

    switch (state) {
        /****************************************************************/
    case WHOD_OPENING:
        whod_socket = init_socket(whod_port);
        LOG("WHOD port opened.");
        state = WHOD_OPEN;
        break;

        /****************************************************************/
    case WHOD_OPEN:
        timeout.tv_sec = 0;
        timeout.tv_usec = 0;

        FD_ZERO(&in);
        FD_SET(whod_socket, &in);

        select(whod_socket + 1, &in, 0, 0, &timeout);

        if (FD_ISSET(whod_socket,&in)) 
	{
            size = sizeof(newaddr);
            if((whod_request = accept(whod_socket, 
				      reinterpret_cast<sockaddr*>(&newaddr),
				      &size)) < 0) 
	    {
                perror("WHOD - Accept");
                return;
            }

            /* find info */
            size = sizeof(newaddr);
            if(getpeername(whod_request,
			   reinterpret_cast<sockaddr*>(&newaddr),
			   &size) < 0)
	    {
                perror("getpeername");
		close(whod_request);
                return;
            }

	    printhost(&newaddr.sin_addr, hostname);

	    print_log("WHO request from %s served.", hostname);

	    sb.printf("\n\r");
	    sb.center("***  Active players on " MUDNAME, 78);
	    sb.printf("\n\r");
	    sb.printf("\n\r");

            EACH_CHARACTER(ch) {
		if(!IS_PC(ch))
		    continue;

		if(!DISPLAY_LINKDEAD && (0 == ch->desc))
		    continue;

		if((GET_TRUST(ch) > 0) &&
		   (ch->invis_level > 0) &&
		   !IS_SET(whod_mode, MASK_INVIS))
		    continue;

		if(IS_SET(whod_mode, MASK_LEVEL | MASK_CLASS))
		{
		    sb.append("[");
		    if(GET_TRUST(ch) > 0)
		    {
			int width = 0;
			if(IS_SET(whod_mode, MASK_CLASS))
			    width += NCLASS;
			if(IS_SET(whod_mode, MASK_CLASS) &&
			   IS_SET(whod_mode, MASK_LEVEL))
			    width += 1;
			if(IS_SET(whod_mode, MASK_LEVEL))
			    width += 3;
			sb.printf("%-*s", width,
				  wizard_titles[GET_TRUST(ch)]);
		    }
		    else
		    {
			if (IS_SET(whod_mode,MASK_CLASS))
			{
			    plyr_class = GET_CLASS(ch);
			    for(int i = 0 ; i < NCLASS ; i++)
			    {
				if(plyr_class & 1)
				    sb.append(pc_class_abbrev[i]);
				else
				    sb.append(' ');
				plyr_class >>= 1;
			    }
			}

			if (IS_SET(whod_mode,MASK_CLASS) &&
			    IS_SET(whod_mode,MASK_LEVEL))
			    sb.append(' ');

			if (IS_SET(whod_mode,MASK_LEVEL))
			    sb.printf("%3d", GET_MAX_LEVEL(ch));
		    }
		    sb.append("] ");
		}

		if(IS_SET(whod_mode, MASK_NAME))
		    sb.append(GET_REAL_NAME(ch));

		if(IS_SET(whod_mode, MASK_NAME) &&
		   IS_SET(whod_mode, MASK_TITLE))
		    sb.append(' ');

		if(IS_SET(whod_mode, MASK_TITLE))
		    sb.append(GET_TITLE(ch));

		sb.append("\n\r");

		if(GET_TRUST(ch) > 0)
		    gods++;
		else
		    players++;
	    } END;

	    sb.append("\n\r");
	    {
		char buf[64];
		snprintf(buf, sizeof(buf), 
			 "Players : %d     Gods : %d",
			 players, gods);
		sb.center(buf, 78);
	    }
	    sb.append("\n\r\n\r");

	    write(whod_request, sb.get_data(), sb.get_size());
	    
	    disconnect_time = time(NULL) + WHOD_DELAY_TIME;

	    state = WHOD_DELAY;
	} else
	    if(!IS_SET(whod_mode, MASK_ON))
		state = WHOD_CLOSING;

        break;

        /*************************************************************************/
    case WHOD_DELAY:
	if (time(NULL) >= disconnect_time)
	    state = WHOD_END;
	break;

	/****************************************************************/
    case WHOD_END:
	close(whod_request);
	if (!IS_SET(whod_mode,MASK_ON))
	    state = WHOD_CLOSING;
	else
	    state = WHOD_OPEN;
	break;

	/****************************************************************/
    case WHOD_CLOSING:
	close_whod();
	state = WHOD_CLOSED ;
	break;

	/****************************************************************/
    case WHOD_CLOSED:
	if (IS_SET(whod_mode,MASK_ON))
	    state = WHOD_OPENING;
	break;

    }
    return;
}

/* *** You might want to use this in your help_file.		     *** */
/* *** It should be placed in the end of the file, so help on WHO is *** */
/* ***  availeble too.						     *** */
/*
WHOD

The who daemon is run a seperate port. The following commands exists:

name    : Toggles peoples name on/off the list (useless)
class   : Toggles peoples level on/off the list
title   : Toggles peoples title on/off the list
wizinvis: Toggles whether or not wizinvis people should be shown on the list
site    : Toggles peoples site names on/off the list
wizlevel: Toggles whether or not to show wizards class and level
on      : Turns the whod on, and thereby opens the port
off     : Turns the whod off, and thereby closes the port

NOTE:     The on/off feature is only made to use, if someone starts polling
	a few times a second or the like, and thereby abusing the net. You
	might then want to shut down the daemon for 15 minutes or so.
#
*/
