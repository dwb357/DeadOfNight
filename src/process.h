#ifndef __PROCESS_H
#define __PROCESS_H

/* ************************************************************************
*  Usage: Contains protos and structs used in handling separate processes *
* Copyright 1996 - David W. Berry - All Rights Reserved
*                                                                         *
*  $Author: smith $
*  $Date: 2002/11/09 05:14:57 $
*  $Revision: 1.10 $
************************************************************************ */

#include <sys/types.h>

class process_t {
public:
    int		fds[3];		/* fd to read, write, error */
    int		valid :
    1;	/* flag, whether or not it's still running */
    int		status;		/* exit status */
    pid_t	pid;		/* pid of sub-process */
    char*	name;		/* name of sub-process */

    void	(*cleanup)(process_t* proc);
    void	(*input)(process_t* proc, char* data, int length);
    void	(*error)(process_t* proc, char* data, int length);

    void*	refcon;		/* arbitrary data for the client */

    process_t*	next;
};

void		cleanup_kiddies(int i);
void		process_handle(void);
process_t*	process_create(void* refcon,
                          void (*cleanup)(process_t*),
                          void (*input)(process_t*, char*, int),
                          void (*error)(process_t*, char*, int),
                          const char* path, ...);
int		process_write(process_t* proc, char* butes, int length);
void		process_close(process_t* proc);

#endif
