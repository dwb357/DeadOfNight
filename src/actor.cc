/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:28 $
*  $Revision: 1.8.2.1 $
*/

#include "config.h"
#include "structs.h"
#include "actor.h"
#include "utils.h"
#include "utility.h"
#include "ringlog.h"

Actor*	curr_actor = NULL;

void actor_died(game_data* data)
{
    Actor*	actor;
    
    ring_log(0, "actor_died(%lx)", (long) data);
    
    for(actor = curr_actor ; actor ; actor = actor->next)
    {
	if(actor->data == data)
	{
	    ring_log(0, " (%lx)", (long) actor->data);
	    break;
	}
	else
	{
	    ring_log(0, " %lx", (long) actor->data);
	}
    }

    ring_log(0, ".\n");
    
    if(actor)
	longjmp(curr_actor->jb, (long) data);
}





