#ifndef STATE_H
#define STATE_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:18 $
*  $Revision: 1.9 $
*/

#include "structs.h"

extern char last_known_state[MAX_STRING_LENGTH];

inline const char* STATE_NAME(descriptor_data* p) {
    if (!p)
        return "unnamed";
    char_data* tmp_char = FindChar(p->character);
    if (tmp_char && tmp_char->name.size())
        return GET_IDENT(tmp_char);
    return "unnamed";
}

#define STATE0(s)		strncpy(last_known_state, s, sizeof(last_known_state))
#define STATE1(s, p)		snprintf(last_known_state, sizeof(last_known_state), s, p)
#define STATE2(s,p1,p2)		snprintf(last_known_state, sizeof(last_known_state), s, p1, p2)
#define STATE3(s,p1,p2,p3)	snprintf(last_known_state, sizeof(last_known_state), s, p1, p2,p3)

#endif /* STATE_H */
