/**************************************************************************
*  File: ns.c
*
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  Usage: contains functions ns lookup and ident
*
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:17 $
*  $Revision: 1.25 $
**************************************************************************/

#include "system.h"

#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/socket.h>

#include "structs.h"
#include "config.h"
#include "process.h"
#include "ns.h"
#include "db.h"
#include "utils.h"
#include "comm.h"
#include "utility.h"
#include "util_str.h"
#include "util_mem.h"
#include "siteban.h"
#include "interp.h"

#define IDENT	"../bin/ident"

extern int port;

extern int	name_server_died(process_t* proc);
extern int	name_server_input(process_t* proc, char* buf, int len);
extern int	name_server_error(process_t* proc, char* buf, int len);
extern void	finish_name_server(struct descriptor_data* desc);
extern void	printhost(struct in_addr* addr, char* buf);
extern void	printhostaddr(struct in_addr* addr, char* buf);

extern descriptor_data*	find_ns_desc(process_t* proc);

int name_server_died(process_t* proc) {
    struct descriptor_data *d;

    if (proc->status) {
        print_log("name server %d died(%d)", proc->pid, proc->status);
    }

    if((d = find_ns_desc(proc)) != NULL)
        finish_name_server(d);

    return 0;
}


/*
 * start_name_server(struct descriptor_data* desc, struct sockaddr_in* peer)
 *	start a nameserver request.  Each descriptor gets its own name
 * server.  If the nameserver failed to start, use the information we have
 * and continue on as normal.
 */
bool	start_name_server(
    descriptor_data* desc,
    sockaddr_in* local,
    sockaddr_in* remote
) {
    char	myPort[32];
    char	hisPort[32];
    process_t*	ns_proc;

    sstring_t	localHost(inet_ntoa(local->sin_addr));
    snprintf(myPort, sizeof(myPort),  "%d", ntohs(local->sin_port));

    desc->hostname = inet_ntoa(remote->sin_addr);
    snprintf(hisPort, sizeof(hisPort),  "%d", ntohs(remote->sin_port));

    if ((ns_proc = process_create(NULL,
                                  &name_server_died,
                                  &name_server_input,
                                  &name_server_error,
                                  IDENT,
                                  "ident",
                                  localHost.data(),
                                  myPort,
                                  desc->hostname.data(),
                                  hisPort,
                                  NULL)) == NULL) {
        log("Couldn't launch name server");
        set_connected(desc, CON_GREETING);
    } else {
        desc->ns_proc = ns_proc;
        set_connected(desc, CON_IDENTD);
    }

    return false;
}


void finish_name_server(struct descriptor_data* desc) {
    if(!desc)
        return;

    desc->ns_proc = NULL;

    if(BanCheck(desc, checkConnect)) {
        SEND_TO_Q("Your site has been banned.\n\r", desc);
        set_connected(desc, CON_DISCONNECT);
    } else
        set_connected(desc, CON_GREETING);
}


int name_server_input(process_t* proc, char* buf, int len) {
    struct descriptor_data *d;

    if(buf)
        buf[len - 1] = 0;

    if((d = find_ns_desc(proc)) != NULL) {
        d->hostname = buf;

        finish_name_server(d);
    }
    return 0;
}


int name_server_error(process_t* proc, char* buf, int len) {
    descriptor_data*	d;

    buf[len - 1] = 0;
    print_log("ns_error: %s", buf);

    if((d = find_ns_desc(proc)) != NULL)
        finish_name_server(d);

    return 0;
}

descriptor_data*	find_ns_desc(process_t* proc) {
    descriptor_data*	d;

    EACH_DESCRIPTOR(d) {
        if (d->ns_proc == proc)
            return d;
    }
    END;

    return 0;
}

/* print an internet host address prettily */
void printhost(struct in_addr* addr, char* buf) {
    struct hostent	*h;
    const char	*s;

    h = gethostbyaddr((char*) addr, sizeof(*addr),AF_INET);
    s = (h==NULL) ? 0 : h->h_name;

    strcpy(buf, s ? s : inet_ntoa(*addr));
}

/* print an internet host address prettily */
void printhostaddr(struct in_addr* addr, char* buf) {
    strcpy(buf, inet_ntoa(*addr));
}

