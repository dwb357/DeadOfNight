/*
*  $Author: dwb $
*  $Date: 1996/11/30 06:01:59 $
*  $Revision: 1.3 $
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

void MakeNoise(int room, char *local_snd, char *distant_snd)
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
