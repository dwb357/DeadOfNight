/*
*  $Author: dwb $
*  $Date: 1996/06/08 16:24:58 $
*  $Revision: 1.5 $
*/

#include "config.h"
#include "structs.h"
#include "actor.h"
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





