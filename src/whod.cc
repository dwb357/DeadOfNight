/************************************************************************\
* File: whod.c, WHO Daemon.                          Adapted for DIKUMUD *
* Version: 1.01								 *
* Usage: Set up port to answer external WHO-calls to the MUD             *
* Copyright (c) 1992, d90-jkr@nada.kth.se (Johan Krisar),		 *
*		      robert@diku.dk (Robert Martin-Legene),             *
*                           DikuMud is a copyright (c) of the Diku Group *
*									  *
*  $Author: dwb $							  *
*  $Date: 2002/10/15 06:47:09 $						  *
*  $Revision: 1.20.2.1 $							  *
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

void printhostaddr(in_addr* addr, char* buf);
void printhost(in_addr* addr, char* buf);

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
#define MUDNAME "Forgotten Lands"

/* *** The following statement indicates the WHOD default mode       *** */
#define DEFAULT_MODE (SHOW_INVIS | SHOW_NAME | SHOW_LEVEL | SHOW_CLASS | SHOW_ON)

/* *** The following statement tells if a character is WIZ_INVIS     *** */
/* #define IS_INVIS(ch) 0 */

/* *** Specify the lowest wizard level                               *** */
#define WIZ_MIN_LEVEL 51

/* *** Minimum level at which invis matters                          *** */
#define WIZ_MIN_INVIS 51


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

#define SHOW_NAME	1<<0
#define SHOW_CLASS	1<<1
#define SHOW_LEVEL	1<<2
#define SHOW_TITLE	1<<3
#define SHOW_INVIS	1<<4
#define SHOW_SITE	1<<5
#define SHOW_WIZLEVEL	1<<6
#define SHOW_ON		1<<7
#define SHOW_OFF	1<<8

#define WRITE(d,msg) if((write((d),(msg),strlen(msg)))<0){\
                            perror("whod.c - write");}

/* *** Internal variables *** */
static long   disconnect_time;
static int    s;
static int    whod_mode = DEFAULT_MODE;
static int    state;
static int    whod_port;

/*       ------ WHOD interface for use inside of the game ------        */

/* Function   : do_whod
 * Parameters : doer, argument string, number of WHOD command (not used)
 * Returns    : --
 * Description: MUD command to set the mode of the WHOD-connection according
 *              to the command string.                                  */
void do_whod (char_data *ch, const char *arg, int cmd) {
    char buf [256];
    char tmp [MAX_STRING_LENGTH];
    int  bit;

    static const char* modes[] = {
                                     "name",
                                     "class",
                                     "level",
                                     "title",
                                     "wizinvis",
                                     "site",
                                     "wizlevel",
                                     "on",
                                     "off",
                                     "\n"
                                 };

    if(!USE_whod)
        return;

    half_chop(arg, buf, tmp);
    if (!*buf) {
        send_to_char("Current WHOD mode:\n\r------------------\n\r", ch);
        snprintbit((long) whod_mode,modes, buf,sizeof(buf));
        strncat(buf,"\n\r",sizeof(buf));
        send_to_char(buf,ch);
        return;
    }

    if ((bit = old_search_block(buf,0,strlen(buf),modes,FALSE)) == -1) {
        send_to_char("That mode does not exist.\n\rAvailable modes are:\n\r", ch);
        *buf='\0';
        for (bit = 0; *modes [bit] != '\n'; bit++) {
            strncat(buf,modes[bit],sizeof(buf));
            strncat(buf," ",sizeof(buf));
        }
        strncat(buf,"\n\r",sizeof(buf));
        send_to_char(buf,ch);
        return;
    }

    bit--; /* Is bit no + 1 */
    if (SHOW_ON == 1<<bit) {
        if (IS_SET(whod_mode,SHOW_ON))
            send_to_char("WHOD already turned on.\n\r",ch);
        else {
            if (IS_SET(whod_mode,SHOW_OFF)) {
                REMOVE_BIT(whod_mode,SHOW_OFF);
                SET_BIT(whod_mode,SHOW_ON);
                send_to_char("WHOD turned on.\n\r",ch);
                print_log("WHOD turned on by %s.",GET_NAME(ch).c_str());
            }
        }
    } else {
        if (SHOW_OFF == 1<<bit) {
            if (IS_SET(whod_mode,SHOW_OFF))
                send_to_char("WHOD already turned off.\n\r",ch);
            else {
                if (IS_SET(whod_mode,SHOW_ON)) {
                    REMOVE_BIT(whod_mode,SHOW_ON);
                    SET_BIT(whod_mode,SHOW_OFF);
                    send_to_char("WHOD turned off.\n\r",ch);
                    print_log("WHOD turned off by %s.",GET_NAME(ch).c_str());
                }
            }
        } else {
            if (IS_SET(whod_mode,1<<bit)) {
                snprintf(buf, sizeof(buf), "%s will not be shown on WHOD.\n\r", (const char*) modes[bit]);
                *buf = toupper(*buf);
                send_to_char(buf,ch);
                snprintf(buf, sizeof(buf),  "%s removed from WHOD by %s.", modes[bit],GET_NAME(ch).c_str());
                *buf = toupper(*buf);
                LOG(buf);
                REMOVE_BIT(whod_mode,1<<bit);
                return;
            } else {
                snprintf(buf, sizeof(buf), "%s will now be shown on WHOD.\n\r", (const char*) modes[bit]);
                *buf = toupper(*buf);
                send_to_char(buf, ch);
                snprintf(buf, sizeof(buf), "%s added to WHOD by %s.", (const char*) modes[bit],GET_NAME(ch).c_str());
                *buf = toupper(*buf);
                LOG(buf);
                SET_BIT(whod_mode,1<<bit);
                return;
            }
        }
    }

    return;
}



/*          ------ WHO Daemon staring here ------          */

/* Function   : init_whod
 * Parameters : Port #+1 the daemon should be run at
 * Returns    : --
 * Description: Opens the WHOD port and sets the state of WHO-daemon to
  		OPEN							 */
void init_whod(int port) {
    whod_port = port+1;
    LOG("WHOD port opened.");
    s=init_socket(whod_port);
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
        close(s);
        LOG("WHOD port closed.");
    }
}

/* Function   : whod_loop
 * Parameters : --
 * Returns    : --
 * Description: Serves incoming WHO calls.                              */
void whod_loop(void) {
    int	  nfound, players = 0, gods = 0;
    socklen_t size;
    int		i;
    fd_set  in;
    u_long  hostlong;
    long    plyr_class;
    int	    spaces;
     timeval timeout;
     sockaddr_in newaddr;
    char    buf[MAX_STRING_LENGTH], tmp[80], tmpbuf[80];
     char_data *ch;
     hostent *hent;
    char temphost[255], temphostaddr[255];

    static  int newdesc;
    static  char clss[MAX_CLASS] = {'M','C','W','T','P','D','S','R','H'};

    switch (state) {
        /****************************************************************/
    case WHOD_OPENING:
        s = init_socket(whod_port);
        LOG("WHOD port opened.");
        state = WHOD_OPEN;
        break;

        /****************************************************************/
    case WHOD_OPEN:

        timeout.tv_sec = 0;
        timeout.tv_usec = 100;

        FD_ZERO(&in);
        FD_SET(s, &in);

        nfound = select(s+1, &in, 0, 0, &timeout);

        if (FD_ISSET(s,&in)) {
            size = sizeof(newaddr);
            getsockname(s,(sockaddr*) &newaddr,&size);

            if ((newdesc = accept(s,(sockaddr*) &newaddr,&size)) < 0) {
                perror("WHOD - Accept");
                return;
            }

            /* find info */
            if (getpeername(newdesc, (sockaddr*) &newaddr, &size) < 0) {
                perror("getpeername");
                return;
            } else if(SITELOCK) {
                printhost(&newaddr.sin_addr, temphost);
                printhostaddr(&newaddr.sin_addr, temphostaddr);
                for(i = 0 ; i < numberhosts ; i++) {
                    if (wildcmp(hostlist[i],temphost)) {
                        write_to_descriptor(newdesc,"Your site has been banned.\n\r"
                                           );
                        print_slog("Host (%s) denied, under restriction (%s)",
                                   temphost, hostlist[i]);
                        close(newdesc);
                        return;
                    }
                }
            }

            if ((hent = gethostbyaddr((char*) &newaddr.sin_addr,
                                      sizeof(newaddr.sin_addr),AF_INET)))
                print_log("WHO request from %s served.",hent->h_name);
            else {
                hostlong = htonl(newaddr.sin_addr.s_addr);
                print_log("WHO request from %ld.%ld.%ld.%ld served.",
                          (hostlong & 0xff000000) >>24,
                          (hostlong & 0x00ff0000) >>16,
                          (hostlong & 0x0000ff00) >>8,
                          (hostlong & 0x000000ff) >>0);
            }

            snprintf(buf, sizeof(buf), "\n\r***  Active players on %s:\n\r\n\r",MUDNAME);

            EACH_CHARACTER(ch) {
                if ((! IS_NPC(ch)) && (DISPLAY_LINKDEAD || ch->desc)) {
                    if ( (IS_SET(SHOW_INVIS,whod_mode) &&
                            (GET_MAX_LEVEL(ch) < WIZ_MIN_INVIS)) ||
                            (ch->invis_level == 0) ) {
                        tmp[0]='\0';
                        if (IS_SET((SHOW_LEVEL | SHOW_CLASS),whod_mode)) {
                            strncat(buf,"[",sizeof(buf));
                            if (!IS_SET(SHOW_WIZLEVEL,whod_mode) &&
                                    (GET_MAX_LEVEL(ch) >= WIZ_MIN_LEVEL)) {
                                if (IS_SET(SHOW_LEVEL,whod_mode) &&
                                        IS_SET(SHOW_CLASS,whod_mode))
                                    strncat(tmp,"-GOD-",sizeof(buf));
                                else
                                    strncat(tmp,"GOD",sizeof(buf));
                            } else {
                                if (IS_SET(SHOW_CLASS,whod_mode)) {
                                    plyr_class=GET_CLASS(ch);
                                    for(i=0;i<MAX_CLASS;i++) {
                                        if(IS_SET(1<<i,plyr_class)) {
                                            snprintf(tmpbuf,sizeof(tmpbuf),
                                                     "%c",clss[i]);
                                            strncat(tmp,tmpbuf,sizeof(tmp));
                                        }
                                    }
                                }
                                if (IS_SET(SHOW_CLASS,whod_mode) &&
                                        IS_SET(SHOW_LEVEL,whod_mode)) {
                                    strncat(tmp," ",sizeof(tmp));
                                }
                                if (IS_SET(SHOW_LEVEL,whod_mode)) {
                                    snprintf(tmpbuf,sizeof(tmpbuf),
                                             "%2d",GET_MAX_LEVEL(ch));
                                    strncat(tmp,tmpbuf,sizeof(tmp));
                                }
                            }
                            spaces=(8-strlen(tmp))/2;
                            for(i=1;i<(8-spaces-(int)strlen(tmp));i++)
                                strncat(buf," ",sizeof(buf));
                            strncat(buf,tmp,sizeof(buf));
                            for(i=1;i<spaces;i++)
                                strncat(buf," ",sizeof(buf));
                            strncat(buf,"] ",sizeof(buf));
                        }

                        if(IS_SET(SHOW_NAME,whod_mode)) {
                            snprintf(tmp,sizeof(tmp),"%-16s",GET_REAL_NAME(ch).c_str());
                            strncat(buf,tmp,sizeof(buf));
                        }



                        if (IS_SET(SHOW_TITLE,whod_mode)) {
                            strncat(buf," ",sizeof(buf));
                            strncat(buf,GET_TITLE(ch),sizeof(buf));
                        }
                        if (IS_SET(SHOW_SITE,whod_mode)) {
                            descriptor_data* tmp_desc = FindDescriptor(ch->desc);
                            if (tmp_desc)
                                if (tmp_desc->hostname) {
                                    snprintf(tmp,sizeof(tmp),
                                             " [%s]",tmp_desc->hostname.data());
                                } else
                                    snprintf(tmp,sizeof(tmp),
                                             " [ ** Unknown ** ]");
                            else
                                snprintf(tmp,sizeof(tmp)," [ ** Unknown ** ]");
                            strncat(buf,tmp,sizeof(buf));
                        }

                        strncat(buf,"\n\r",sizeof(buf));
                        if (GET_MAX_LEVEL(ch) >= WIZ_MIN_LEVEL)
                            gods++;
                        else
                            players++;
                        WRITE (newdesc, buf);
                        *buf='\0';
                    }
                }
            }
            END;
            snprintf(tmp,sizeof(tmp),
                     "\n\rPlayers : %d     Gods : %d\n\r\n\r",players,gods);
            strncat(buf, tmp,sizeof(buf));

            WRITE(newdesc,buf);

            disconnect_time = time(NULL) + WHOD_DELAY_TIME;

            state = WHOD_DELAY;
        } else
            if (IS_SET(SHOW_OFF,whod_mode))
                state = WHOD_CLOSING;

        break;

        /*************************************************************************/
    case WHOD_DELAY:
        if (time(NULL) >= disconnect_time)
            state = WHOD_END;
        break;

        /****************************************************************/
    case WHOD_END:
        close(newdesc);
        if (IS_SET(whod_mode,SHOW_OFF))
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
        if (IS_SET(whod_mode,SHOW_ON))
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
