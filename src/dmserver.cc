/*
 * Copyright 1995-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/08 05:46:42 $
*  $Revision: 1.9 $
*/

#include "system.h"

#include <sys/types.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <signal.h>
#ifdef HAVE_TIME_H
#include <time.h>
#endif

#include <netinet/in.h>
#include <netdb.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <cctype>
#ifdef HAVE_GETOPT_H
#include <getopt.h>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "interp.h"
#include "db.h"
#include "utility.h"
#include "signals.h"
#include "whod.h"
#include "page.h"
#include "events.h"
#include "modify.h"
#include "editor.h"
#include "weather.h"
#include "spell_util.h"
#include "modify.h"
#include "periodic.h"
#include "mobact.h"
#include "actor.h"
#include "util_mem.h"
#include "utils.h"
#include "util_time.h"
#include "util_str.h"
#include "ringlog.h"
#include "process.h"
#include "state.h"

#include <xercesc/util/PlatformUtils.hpp>
#include <xercesc/util/XMLString.hpp>

static void game_loop(int s);
static int run_the_game(int port);

#ifdef USE_GC
#include "gc.h"
#endif

/* local globals */
extern int maxdesc, avail_descs;
int port;

#define MAX_BUSY	6
time_record	busy_times[MAX_BUSY];
int			busy_count = MAX_BUSY;

/* *********************************************************************
*  main game loop and related stuff				       *
********************************************************************* */

#define OPT_USEC (1000000 / PULSE_PER_REAL_SEC)

int main (int argc, char **argv) {
    int opt;
    char *dir;

#ifdef RLIMIT_NOFILE
    rlimit rl;
    int res;
#endif

#ifdef USE_GC
    GC_enable_incremental();
#endif

    ring_init();

    srand(time(0));

    port = DFLT_PORT;
    dir = DFLT_DIR;

    /*
     *  this block sets the max # of connections.  
     *  i had to make it optional, because RLIMIT_NOFILE is not defined on my
     *  test-site (sigh)
     */

#ifdef RLIMIT_NOFILE

    res = getrlimit(RLIMIT_NOFILE, &rl);

    if(rl.rlim_cur < MAX_OPEN_FILES) {
        print_log("Setting file-limit from %ld to %d (%ld).",
                  rl.rlim_cur, MAX_OPEN_FILES, rl.rlim_max);

        rl.rlim_cur = MAX_OPEN_FILES;
        res = setrlimit(RLIMIT_NOFILE, &rl);
    }
#endif

    /* !! Change if more needed !! */
#ifdef HAVE_getdtablesize
    avail_descs = getdtablesize() - 2;
#else
    avail_descs = 127;
#endif

    WizLock = 0;
    CHAOS = 0;

    while((opt = getopt(argc, argv, "lwxd:sf")) != EOF) {
        switch(opt) {
        case 'l':
            lawful = true;
            log("Lawful mode selected.");
            break;
        case 'w':
            WizLock = 1;
            log("WizLock engaged");
            break;
        case 'x':
            CHAOS = 1;
            log("CHAOS engaged");
            break;
        case 'd':
            dir = optarg;
            break;
        case 's':
            no_specials = 1;
            log("Suppressing assignment of special routines.");
            break;
        case 'f':
            no_pscan = 1;
            log("Suppressing player scan.");
            break;
        case 'a':
            if(!is_abbrev(optarg, "yes"))
                AUTH_PLAYER = 0;
            else if(!is_abbrev(optarg, "no"))
                AUTH_PLAYER = -1;
            else if(!is_abbrev(optarg, "ask"))
                AUTH_PLAYER = 1;
            else {
                log("Usage: -a[yes|no|ask]");
            }
            break;
        default:
            print_log("Unknown option -%s in argument string.", optarg);
            break;
        }
    }

    if(argv[optind]) {
        if (!isdigit(*argv[optind])) {
            fprintf(stderr, "Usage: %s [-l] [-s] [-d pathname] [-w] [-x] [ port # ]\n",
                    argv[0]);
            exit(0);
        } else if ((port = atoi(argv[optind])) <= 1024) {
            printf("Illegal port #\n");
            exit(0);
        }
    }

    Uptime = time(0);

    print_log("Running game on port %d.", port);

    if (chdir(dir) < 0)	{
        perror(dir);
        exit(0);
    }

    print_log("Using %s as data directory.", dir);

    try
    {
	XMLPlatformUtils::Initialize();
    }
    catch (const XMLException& toCatch) 
    {
	char* message = XMLString::transcode(toCatch.getMessage());
	print_log("Error during XML initialization: %s\n", message);
	delete [] message;
	return 1;
    }
 	
#ifdef HAVE_srand
    srand(time(0));
#else
    srandom(time(0));
#endif

    return run_the_game(port);
}

/* Init sockets, run game, and cleanup sockets */
int run_the_game(int port) {
    extern void start_java(void);
    extern void kill_java(void);

    int s;

#ifdef JAVA

    start_java();
#endif

    log("Signal trapping.");
    signal_setup();

    log("Opening mother connection.");
    s = init_socket(port);

    boot_db();

    if(USE_whod)
        init_whod(port);

    init_pages();

    log("Entering game loop.");

#if defined(HAVE_sbrk) && defined(HAVE_end)
    {
        extern int end;
        print_log("Final sbrk = %lx, size = %lx",
                  (long) sbrk(0), (long) sbrk(0) - (long) &end);
    }
#endif

    game_loop(s);

    close_sockets(s);
    if(USE_whod)
        close_whod();

#ifndef USE_GC
    if(CHECK_MEMORY_LEAKS) {
        log("kill descriptors");
        while(!descriptor_list.empty()) {
            descriptor_data* d = descriptor_list.back();
            descriptor_list.pop_back();
            delete d;
        }

        log("kill pages");
        kill_pages();

        close_world();

        log("remaining allocations");
        dump_allocs(stderr);

#ifdef JAVA
        kill_java();
#endif
    }
#endif

    if (goaway < 0) {
        log("Rebooting.");
        return 52;
    }

    log("Normal termination of game.");
    return 0;
}

/* Accept new connects, relay commands, and call 'heartbeat-functs' */

void game_loop(int s) {
    fd_set input_set, output_set, exc_set;
    timeval next_time, now, timeout, opt_time;
    char comm[MAX_INPUT_LENGTH];
    int mask;
    void (*f)(char_data *, char *);
    descriptor_data* point;
    int cnt;

    opt_time.tv_usec = OPT_USEC; /* Init time values */
    opt_time.tv_sec = 0;

    gettimeofday(&now, (struct timezone *) 0);
    next_time = timeadd(now, opt_time);

    tr_reset(busy_times + 0, "Commands:");
    tr_reset(busy_times + 1, "Prompts:");
    tr_reset(busy_times + 2, "Weather:");
    tr_reset(busy_times + 3, "Events:");
    tr_reset(busy_times + 4, "Update:");
    tr_reset(busy_times + 5, "Busy Time:");

    maxdesc = s;

    mask = sigmask(SIGUSR1) | sigmask(SIGUSR2) | sigmask(SIGINT) |
           sigmask(SIGPIPE) | sigmask(SIGALRM) | sigmask(SIGTERM) |
           sigmask(SIGURG)	/*| sigmask(SIGXCPU)*/ | sigmask(SIGHUP);

    /* Main loop */
    while (!goaway)  {
        ring_log(0, "top of event loop\n");

        if(curr_actor) {
            print_log("%s: %d: left curr_actor set",
                      curr_actor->file, curr_actor->line);
            curr_actor = 0;
        }

        /* Check what's happening out there */
        FD_ZERO(&input_set);
        FD_ZERO(&output_set);
        FD_ZERO(&exc_set);
        FD_SET(s, &input_set);
        EACH_DESCRIPTOR(point) 
            {
                FD_SET(point->descriptor, &input_set);
                FD_SET(point->descriptor, &exc_set);
                if(!point->output.empty())
                    FD_SET(point->descriptor, &output_set);
            }
        END;

        gettimeofday(&now, (struct timezone *) 0);

        /* don't wait beyond next pulse time */
        timeout = timediff(next_time, now);

        /* Daemon for WHO calls */
        if(USE_whod) {
            ring_log(0, "whod_loop\n");
            whod_loop();
        }

        ring_log(0, "select timeout = %d.%06d\n",
                 timeout.tv_sec, timeout.tv_usec);
        cnt = select(maxdesc + 1, &input_set, &output_set, &exc_set, &timeout);
        ring_log(0, "select found %d\n", cnt);

        /* Respond to whatever might be happening */
        if(cnt > 0) {
            /* New connection? */
            ring_log(0, "checking new connection\n");
            if (FD_ISSET(s, &input_set)) {
                if (new_descriptor(s) < 0)
                    perror("New connection");
                FD_CLR(s, &input_set);
            }

            /* kick out the freaky folks */
            ring_log(0, "checking link dead\n");
            EACH_DESCRIPTOR(point) 
                {
                    if (FD_ISSET(point->descriptor, &exc_set)) {
                        ring_log(0, "dumping descriptor: %s\n", STATE_NAME(point));
                        FD_CLR(point->descriptor, &exc_set);
                        FD_CLR(point->descriptor, &input_set);
                        FD_CLR(point->descriptor, &output_set);
                        close_socket(point);
                    }
                }
            END;

            ring_log(0, "checking input\n");
            EACH_DESCRIPTOR(point) 
                {
                    if (FD_ISSET(point->descriptor, &input_set)) {
                        FD_CLR(point->descriptor, &input_set);
                        ring_log(0, "getting input from: %s\n", STATE_NAME(point));
                        if (process_input(point) < 0) {
                            ring_log(0, "dumping descriptor: %s\n",
                                     STATE_NAME(point));
                            FD_CLR(point->descriptor, &exc_set);
                            FD_CLR(point->descriptor, &output_set);
                            close_socket(point);
                        }
                    }
                }
            END;

            ring_log(0, "process output\n");
            EACH_DESCRIPTOR(point) 
                {
                    if (FD_ISSET(point->descriptor, &output_set)) {
                        FD_CLR(point->descriptor, &output_set);
                        if(!point->output.empty()) {
                            char_data* tmp_char;
                            if (process_output(point) < 0) {
                                FD_CLR(point->descriptor, &exc_set);
                                FD_CLR(point->descriptor, &input_set);
                                close_socket(point);
                            } else if((tmp_char=FindChar(point->character)))
                                point->prompt_timer =
                                    tmp_char->prompt_delay;
                        } else if(point->connected == CON_DISCONNECT)
                            close_socket(point);
                    }
                }
            END;

            {
                for(int i = 0 ; i < maxdesc + 1 ; ++i) {
                    if(FD_ISSET(i, &exc_set))
                        ring_log(0, "exc_desc not handled: %d\n", i);
                    if(FD_ISSET(i, &input_set))
                        ring_log(0, "input_desc not handled: %d\n", i);
                    if(FD_ISSET(i, &output_set))
                        ring_log(0, "output_desc not handled: %d\n", i);
                }
            }

        }

        /* if not time for next pulse yet, go back for more */
        gettimeofday(&now, NULL);
        if(timercmp(&next_time, &now, >))
            continue;

        process_handle();

        /* figure out next time to do pulses, should probably really
           be next_time = timeadd(next_time, opt_time), but this will
           be more efficient if the server gets really bogged */
        next_time = timeadd(now, opt_time);

        tr_start(busy_times + 5);

        /* increment pulse counter so it matches for commands and
           events */
        pulse++;

        /* process_commands; */
        ring_log(0, "processing commands\n");
        tr_start(busy_times + 0);
        EACH_DESCRIPTOR(point) 
            {
                if(point->connected == CON_IDENTD)
                    continue;

                ring_log(0, "check line from %s\n", STATE_NAME(point));
                if(((--point->wait <= 0) &&
                        get_from_q(&point->input, comm, sizeof(comm))) ||
                        (point->connected < 0)) {
                    char_data* tmp_char = FindChar(point->character);
                    if (tmp_char && point->connected == CON_PLAYING &&
                            tmp_char->was_in_room != NOWHERE) {

                        if (tmp_char->in_room != NOWHERE)
                            char_from_room(tmp_char);
                        char_to_room(tmp_char, tmp_char->was_in_room);
                        tmp_char->was_in_room = NOWHERE;
                        act("$n has returned.", TRUE, tmp_char, 0, 0, TO_ROOM);
                    }

                    point->wait = 1;
                    if (tmp_char) {
                        tmp_char->timer = 0;
                        point->prompt_timer = tmp_char->prompt_delay;
                    } else
                        point->prompt_timer = 3;

                    if (point->sstr) {
                        ring_log(0, "add input: %s: \"%s\"\n", STATE_NAME(point), comm);
                        string_add(point, comm);
                    } else if (point->connected == CON_PLAYING) {
                        if (point->showstr_point) {
                            ring_log(0, "show_string: %s: %s\n", STATE_NAME(point), comm);
                            show_string(point, comm);
                        } else if(tmp_char&&(f = point->input_fun) != 0) {
                            ring_log(0, "input func: %s: %s\n", STATE_NAME(point), comm);
                            point->input_fun = NULL;
                            f(tmp_char, comm);
                        } else if (tmp_char){
                            char_data*	ch = (0 != point) ?
                                FindChar(point->character) : 0;
                            const char*	name = (0 != ch && 0 != ch->name.size()) ?
                                GET_IDENT(ch) : "<unnamed>";
                            int	room = (0 != ch) ? ch->in_room : -1;

                            ring_log(0, "do command: %s (room#%d): %s\n",
                                name, room, comm);

                            command_interpreter(tmp_char, comm, 1);
                        }
                    } else {
                        ring_log(0, "nanny(%d): %s: %s\n", point->connected,
                                 STATE_NAME(point), comm);
                        nanny(point, comm);
                    }
                }
            }
        END;
        tr_end(busy_times + 0);

        ring_log(0, "present prompts\n");
        /* give the people some prompts  */
        tr_start(busy_times + 1);
        EACH_DESCRIPTOR(point) 
            {
                if(point->prompt_timer < 0)
                    continue;
                if(point->prompt_timer-- == 0) {
                    if ((point->sstr) && !point->showstr_point)
                        editor_prompt(point);
                    else if (point->connected == CON_PLAYING) {
                        if (point->showstr_point)
                            write_to_descriptor(point->descriptor,
                                                "*** Press return to continue / Any other key to exit ***");
                        else
                            player_prompt(point);
                    }
                }
            }
        END;
        tr_end(busy_times + 1);

        /* handle heartbeat stuff */
        /* Note: pulse now changes every 1/4 sec  */

        if((pulse % PULSE_PER_MUD_HOUR) == 0) {
            ring_log(0, "weather_and_time\n");
            tr_start(busy_times + 2);
            weather_and_time(1);
            tr_end(busy_times + 2);

            if ( time_info.hours == 1 ) {
                ring_log(0, "update_time\n");
                update_time();
            }
        }

        tr_start(busy_times + 3);
        ring_log(0, "event_pulse\n");
        event_t::process_all(pulse, TRUE);
        ring_log(0, "event_real\n");
        event_t::process_all(time(0), FALSE);
        tr_end(busy_times + 3);

        ring_log(0, "zone_update\n");
        if (!(pulse % PULSE_ZONE))  {
            tr_start(busy_times + 4);
            zone_update();
            tr_end(busy_times + 4);
        }

        tics++;			/* tics since last checkpoint signal */

        tr_end(busy_times + 5);

        ring_log(0, "purge_deleted\n");
        // kill everything in the delete list
        purge_deleted();

#ifdef USE_GC

        GC_collect_a_little();
#endif

    }
    ring_log(0, "bottom of loop\n");
}
