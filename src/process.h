/* ************************************************************************
*  File: process.c                               Part of Death's Gate MUD *
*                                                                         *
*  Usage: Contains protos and structs used in handling separate processes *
*                                                                         *
*  $Author: dwb $
*  $Date: 1996/05/01 06:17:48 $
*  $Revision: 1.2 $
************************************************************************ */

#ifndef __PROCESS_H
#define __PROCESS_H

#ifndef __cplusplus
typedef struct process_t	process_t;
#endif

struct process_t
{
    int		fds[3];		/* fd to read, write, error */
    int		valid : 1;	/* flag, whether or not it's still running */
    int		status;		/* exit status */
    pid_t	pid;		/* pid of sub-process */
    char*	name;		/* name of sub-process */

    int		(*cleanup)(process_t* proc);
    int		(*input)(process_t* proc, char* data, int length);
    int		(*error)(process_t* proc, char* data, int length);
    
    void*	refcon;		/* arbitrary data for the client */
    
    process_t*	next;
};
    
void		cleanup_kiddies(int i);
void		process_handle(void);
process_t*	process_create(void* refcon,
			       int (*cleanup)(process_t*),
			       int (*input)(process_t*, char*, int),
			       int (*error)(process_t*, char*, int),
			       char* path, ...);
int		process_write(process_t* proc, char* butes, int length);
void		process_close(process_t* proc);

#endif
