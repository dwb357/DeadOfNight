#ifndef __ACTOR_H
#define __ACTOR_H

/*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
*/

#include <setjmp.h>

struct Actor
{
    Actor*		next;
    game_data*		data;
    jmp_buf		jb;
    char*		file;
    int			line;
};
    
#define	BEGIN_ACTOR(__data)		\
do {					\
    Actor		actor;		\
    game_data*		failure;	\
					\
    actor.next = curr_actor;		\
    curr_actor = &actor;		\
    actor.data = *&__data;		\
    actor.file = __FILE__;		\
    actor.line = __LINE__;		\
					\
    if(!(failure = (game_data*) setjmp(actor.jb)))

#define ACTOR_FAILED			\
    else

#define END_ACTOR			\
    curr_actor = actor.next;		\
					\
    if(failure)				\
	actor_died(failure);		\
} while(0);

void	actor_died(struct game_data* ch);

extern Actor*	curr_actor;

#endif
