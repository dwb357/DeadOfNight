#ifndef STATE_H
#define STATE_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.7 $
*/

#include "structs.h"

extern char last_known_state[MAX_STRING_LENGTH];
#define STATE_NAME(p)	(((p)->character && (p)->character->name) \
			 ? GET_IDENT(p->character) : "unnamed")
#define STATE0(s)		strncpy(last_known_state, s, sizeof(last_known_state))
#define STATE1(s, p)		snprintf(last_known_state, sizeof(last_known_state), s, p)
#define STATE2(s,p1,p2)		snprintf(last_known_state, sizeof(last_known_state), s, p1, p2)
#define STATE3(s,p1,p2,p3)	snprintf(last_known_state, sizeof(last_known_state), s, p1, p2,p3)

#endif /* STATE_H */
