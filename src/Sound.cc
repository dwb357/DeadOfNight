/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2001/12/26 09:55:01 $
*  $Revision: 1.7.2.1 $
*/

/*
 **  create sounds on objects
 */

#include "config.h"

#include <cstdio>

#include "structs.h"
#include "handler.h"
#include "db.h"
#include "comm.h"
#include "utility.h"
#include "utils.h"

void MakeNoise(int room, const char *local_snd, const char *distant_snd)
{
    int door;
    room_data *rp, *orp = 0;
    
    rp = real_roomp(room);
    
    if (rp) {
	CHAR_IN_CHARLIST(ch, rp->people)
	    if (!IS_NPC(ch) &&
		!IS_AFFECTED(ch, AFF_SILENCE) &&
		(GET_POS(ch) > POSITION_SLEEPING)) {
		send_to_char(local_snd, ch);
	    }
	END;

	for (door = 0; door <= 5; door++) {
	    if (rp->dir_option[door] &&
		(orp = real_roomp(rp->dir_option[door]->to_room)) ) {
		CHAR_IN_CHARLIST(ch, orp->people)
		    if (IS_PC(ch) && !IS_AFFECTED(ch, AFF_SILENCE) &&
			(GET_POS(ch) > POSITION_SLEEPING)) {
			send_to_char(distant_snd, ch);
		    }
		END;
	    }
	}
    }
}
