/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:26 $
*  $Revision: 1.5.2.1 $
*/

/*
 **  create sounds on objects
 */

#include "config.h"

#include <stdio.h>

#include "structs.h"
#include "handler.h"
#include "db.h"
#include "comm.h"
#include "utility.h"
#include "utils.h"

void MakeNoise(int room, const char *local_snd, const char *distant_snd)
{
    int door;
    struct char_data *ch;
    struct room_data *rp, *orp = 0;
    
    rp = real_roomp(room);
    
    if (rp) {
	CHAR_IN_LIST(ch, rp->people)
	    if (!IS_NPC(ch) &&
		!IS_AFFECTED(ch, AFF_SILENCE) &&
		(GET_POS(ch) > POSITION_SLEEPING)) {
		send_to_char(local_snd, ch);
	    }
	END;

	for (door = 0; door <= 5; door++) {
	    if (rp->dir_option[door] &&
		(orp = real_roomp(rp->dir_option[door]->to_room)) ) {
		CHAR_IN_LIST(ch, orp->people)
		    if (IS_PC(ch) && !IS_AFFECTED(ch, AFF_SILENCE) &&
			(GET_POS(ch) > POSITION_SLEEPING)) {
			send_to_char(distant_snd, ch);
		    }
		END;
	    }
	}
    }
}
