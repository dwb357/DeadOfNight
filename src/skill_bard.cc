/*
*  $Author: dwb $
*  $Date: 1996/05/09 08:09:09 $
*  $Revision: 1.1 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <strings.h>

#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "handler.h"
#include "utility.h"
#include "util_num.h"
#include "constants.h"
#include "multiclass.h"
#include "magicutils.h"
#include "periodic.h"
#include "craft.h"
#include "db.h"
#include "spells.h"
#include "act.h"

void do_sing(struct char_data *ch, char *argument, int cmd)
{
    if(!ch->skills || !ch->skills[SKILL_SING].learned)
    {
	do_action(ch, argument, 129);
	return;
    }
    
    send_to_char("You sing a bardic tale.\n\r", ch);
    act("$n sings a bardic tale.", 
	FALSE, ch, NULL, NULL, TO_ROOM);
}

