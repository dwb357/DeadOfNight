/* ************************************************************************
*  file: signals.c , trapping of signals from Unix.       Part of DIKUMUD *
*  Usage : Signal Trapping.                                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/08/23 05:21:12 $
*  $Revision: 1.17.2.1 $
************************************************************************* */

#include "system.h"

#include <signal.h>
#include <cstdio>
#include <sys/time.h>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "utils.h"
#include "utility.h"
#include "signals.h"
#include "process.h"
#include "ringlog.h"
#include "act.h"
#include "db.h"

void shutdown_request(int signo);
void hupsig(int signo);
void logsig(int signo);
void panic_save(int signo);
void checkpointing(int signo);


#ifndef _POSIX_SOURCE
#define signal_intr(signo, func)	signal(signo, func)
#else
Sigfunc *signal_intr(int signo, Sigfunc * func) {
    struct sigaction act, oact;

    act.sa_handler = func;
    sigemptyset(&act.sa_mask);
    act.sa_flags = 0;
#ifdef SA_INTERRUPT

    act.sa_flags |= SA_INTERRUPT;	/* SunOS */
#endif

    if (sigaction(signo, &act, &oact) < 0)
        return SIG_ERR;

    return oact.sa_handler;
}
#endif


void signal_setup(void) {
    signal(SIGUSR2, shutdown_request);

    /* just to be on the safe side: */

    signal(SIGPIPE, SIG_IGN);

    signal_intr(SIGHUP, hupsig);
    signal_intr(SIGINT, hupsig);
    signal_intr(SIGALRM, logsig);
    signal_intr(SIGTERM, hupsig);

    /* borrowed from Sloth */

    signal_intr(SIGABRT,  panic_save);

#ifndef USE_GC
    signal_intr(SIGBUS,   panic_save);
    signal_intr(SIGSEGV,  panic_save);
#endif

    signal_intr(SIGFPE,   panic_save);

    /* borrowed from legend */
    signal_intr(SIGILL,   panic_save);
    signal_intr(SIGTRAP,  panic_save);

#ifdef SIGEMT
    signal_intr(SIGEMT,   panic_save);
#endif

#ifdef SIGSYS
    signal_intr(SIGSYS,   panic_save);
#endif

#ifdef SIGIOT
    signal_intr(SIGIOT,   panic_save);
#endif

    /* set up the deadlock-protection */
#if defined(ITIMER_VIRTUAL) && !defined(HPUX)
    {
        itimerval itime;
        timeval interval;

        interval.tv_sec = 900;
        interval.tv_usec = 0;
        itime.it_interval = interval;
        itime.it_value = interval;
        setitimer(ITIMER_VIRTUAL, &itime, 0);
        signal_intr(SIGVTALRM, checkpointing);
    }
#endif

    // reap dead kiddies
    signal_intr(SIGCHLD, cleanup_kiddies);
}

void checkpointing(int signo) {
    if (!tics) {
        log("CHECKPOINT shutdown: tics not updated");
        abort();
    } else
        tics = 0;
}

void shutdown_request(int signo) {
    log("Received USR2 - shutdown request");
    goaway = 1;
}



/* kick out players etc */
void hupsig(int signo) {
    log("Received SIGHUP, SIGINT, or SIGTERM. Shutting down");

    goaway = 1;
}

void logsig(int signo) {
    log("Signal received. Ignoring.");
}

/* borrowed from Sloth */
void panic_save(int signo) {
    static int interlock = 0;

    descriptor_data *i;
    char_data *c;

    if(interlock++) {
        fprintf(stderr, "interlock already set, looping...\n");
        signal(signo, SIG_DFL);
        kill(getpid(), signo);
        kill(getpid(), SIGKILL);
    }

    rl_dump(0);
    fprintf(stderr, "In panic save...  signo %d\n", signo);

    EACH_DESCRIPTOR(i) {
        char_data* tmp_char;
        if ((i->connected==CON_PLAYING) &&
            (tmp_char=FindChar(i->character)) && (IS_PC(tmp_char))) {
            do_save(tmp_char,"",0);
        }
    }
    END;

    EACH_CHARACTER(c) {
        if((IS_PC(c))&&(!c->desc)) {
            do_save(c,"",0);
        }
    }
    END;

    log("BUG BUG BUG BUG BUG BUG BUG BUG");
    exit(1);
}

void abort(void) {
    panic_save(-1);
}
