#ifndef __ACTOR_H
#define __ACTOR_H

/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:16 $
*  $Revision: 1.9.4.1 $
*/

#include <csetjmp>
#include "structs.h"

struct Actor {
    Actor*		next;
    game_data*		data;
    jmp_buf		jb;
    char*		file;
    int			line;
};

#define	BEGIN_ACTOR(__data)		\
do {					\
    game_data*		failure;	\
    do {				\
	Actor		actor;		\
					\
	actor.next = curr_actor;	\
	curr_actor = &actor;		\
	actor.data = *&__data;		\
	actor.file = __FILE__;		\
	actor.line = __LINE__;		\
					\
	if(!(failure = (game_data*) setjmp(actor.jb)))

#define ACTOR_FAILED			\
	else

#define END_ACTOR			\
    } while(0);				\
					\
    curr_actor = curr_actor->next;	\
					\
    if(failure)				\
	actor_died(failure);		\
} while(0);

void	actor_died(game_data* ch);

extern Actor*	curr_actor;

#endif
