/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/05/20 22:20:22 $
*  $Revision: 1.11 $
*/

#include "system.h"
#include "structs.h"
#include "config.h"
#include "actor.h"
#include "utils.h"
#include "utility.h"
#include "ringlog.h"

Actor*	curr_actor = NULL;

void actor_died(game_data* data) {
    Actor*	actor;

    ring_log(0, "actor_died(%lx)", reinterpret_cast<long>(data));

    for(actor = curr_actor ; actor ; actor = actor->next) {
        if(actor->data == data) {
            ring_log(0, " (%lx)", reinterpret_cast<long>(actor->data));
            break;
        } else {
            ring_log(0, " %lx", reinterpret_cast<long>(actor->data));
        }
    }

    ring_log(0, ".\n");

    if(actor)
        longjmp(curr_actor->jb, reinterpret_cast<long>(data));
}





