/* ************************************************************************
*  File: process.c
*
* Copyright 1997 - David W. Berry - All Rights Reserved
*
*  Usage: Contains routines to handle separate processes
*
*  $Author: smith $
*  $Date: 2002/11/09 05:14:56 $
*  $Revision: 1.22 $
************************************************************************ */

#include "system.h"

#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <fcntl.h>
#include <cstdarg>
#include <arpa/inet.h>
#include <netinet/in.h>
#ifdef HAVE_SIGNAL_H
#include <signal.h>
#else
#include <sys/signal.h>
#endif
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif

#include <sys/types.h>
#include <sys/socket.h>

#include "structs.h"
#include "config.h"
#include "process.h"
#include "utils.h"
#include "utility.h"
#include "util_mem.h"
#include "util_str.h"

process_t*	process_list = 0;

extern int avail_descs;

char**		build_argv(va_list args);
void		destroy_argv(char** argv);

void		cleanup_kiddies(int i) {
    pid_t 	pid;
    int 	status;
    process_t*	proc;

    signal(SIGCHLD, cleanup_kiddies);

    while((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        for(proc = process_list ; proc ; proc = proc->next) {
            if(proc->pid == pid) {
                proc->status = status;
                proc->valid = 0;
                break;
            }
        }
    }
}

void		process_handle(void) {
    process_t**		proc_ptr;
    process_t*		proc;
    int			len;
    int			i;

    for(proc_ptr = &process_list ; (proc = *proc_ptr) != NULL ; ) {
        for(i = 0 ; i <= 2 ; i += 2) {
            char buf[256];

            while((len = read(proc->fds[i], buf, sizeof(buf) - 1)) > 0) {
                buf[len] = 0;
                if(i == 0)
                    (*proc->input)(proc, buf, len);
                else
                    (*proc->error)(proc, buf, len);
            }

            if(len < 0 && errno != EAGAIN)
                proc->valid = 0;
        }

        if(!proc->valid) {
            if(proc->cleanup)
                (*proc->cleanup)(proc);
            *proc_ptr = proc->next;
            proc->next = 0;
            process_close(proc);
        } else
            proc_ptr = &proc->next;
    }
}

process_t*	process_create(void* refcon,
                          void (*cleanup)(process_t*),
                          void (*input)(process_t*, char*, int),
                          void (*error)(process_t*, char*, int),
                          const char* path, ...) {
    process_t*	proc;
    int		ifds[2];
    int		ofds[2];
    int		efds[2];
    va_list	args;
    char**	argv;

    if(socketpair(PF_UNIX, SOCK_STREAM, 0, ifds) < 0) {
        perror("process_create:socketpair 1");
        return NULL;
    }

    if(socketpair(PF_UNIX, SOCK_STREAM, 0, ofds) < 0) {
        perror("process_create:socketpair 2");
        close(ifds[0]);
        close(ifds[1]);
        return NULL;
    }

    if(socketpair(PF_UNIX, SOCK_STREAM, 0, efds) < 0) {
        perror("process_create:socketpair 2");
        close(ifds[0]);
        close(ifds[1]);
        close(ofds[0]);
        close(ofds[1]);
        return NULL;
    }

    /* it's important this happens before we do this before the fork
       to prevent a possible race condition with SIGCHLD */
    proc = new process_t;
    proc->cleanup = cleanup;
    proc->input = input;
    proc->error = error;
    proc->name = str_dup(path);
    proc->valid = 1;
    proc->fds[0] = -1;
    proc->fds[1] = -1;
    proc->fds[2] = -1;
    proc->refcon = refcon;

    proc->next = process_list;
    process_list = proc;

    if((proc->pid = fork()) < 0) {
        perror("process_create:fork");
        close(ifds[0]);
        close(ifds[1]);
        close(ofds[0]);
        close(ofds[1]);
        close(efds[0]);
        close(efds[1]);

        return NULL;
    }

    if(proc->pid == 0) {				/* child process */
        int		i;

        va_start(args, path);
        argv = build_argv(args);
        va_end(args);

        /* close stdio */
        close(0);
        close(1);
        close(2);

        /* move the pipe into stdio */
        if ((dup2(ifds[0], 0) < 0) ||
                (dup2(ofds[0], 1) < 0) ||
                (dup2(efds[0], 2) < 0)) {
            perror("process_create: dup2");
            exit(1);
        }

        /* close all the extra fd's and sockets */
        for(i = 3 ; i < avail_descs ; ++i)
            close(i);

        /* launch the ident process */
        execv(path, argv);
        perror(path);
        exit(1);
    } else {
        proc->fds[0] = ofds[1];
        proc->fds[1] = ifds[1];
        proc->fds[2] = efds[1];

        /* close child's descriptors */
        close(ofds[0]);
        close(ifds[0]);
        close(efds[0]);

        fcntl(proc->fds[0], F_SETFL, FNDELAY);
        fcntl(proc->fds[2], F_SETFL, FNDELAY);
    }

    return proc;
}


int process_write(process_t* proc, char* bytes, int length) {
    return write(proc->fds[1], bytes, length);
}


void process_close(process_t* proc) {
    int i;

    for (i = 0; i < 3; i++)
        if (proc->fds[i] != -1)
            close(proc->fds[i]);

    if (proc->name)
        delete[] proc->name;

    delete proc;
}

char** build_argv(va_list args) {
    int		argc;
    char**	argv;
    char**	ptr2;
    char*	temp;
    va_list	ptr;

    for(ptr = args, argc = 0 ; va_arg(ptr,char*);  argc++)
        ;

    argv = new char*[argc + 1];

    for(ptr2 = argv ; (temp=va_arg(args, char*)) ; ptr2++)
        *ptr2 = str_dup(temp);
    *ptr2 = 0;

    return argv;
}

void destroy_argv(char** argv) {
    char**	ptr;

    for(ptr = argv ; *ptr ; ptr++)
        delete[] *ptr;
    delete[] argv;
}
