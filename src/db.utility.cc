/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/09 16:38:38 $
*  $Revision: 1.44 $
*/

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "db.h"
#include "utility.h"
#include "comm.h"
#include "multiclass.h"
#include "util_mem.h"
#include "utils.h"
#include "constants.h"
#include "util_str.h"

#ifdef USE_GC
#include "gc.h"
#endif

/* read and allocate space for a '~'-terminated string from a given file */
char *__fread_string(FILE *fl, const char* file, int line) {
    char buf[MAX_STRING_LENGTH], tmp[MAX_STRING_LENGTH];
    char *rslt;
    register char *point;
    bool flag;

    bzero(buf, sizeof(buf));
    flag=false;

    do	{
        if (!fgets(tmp, MAX_STRING_LENGTH, fl))		{
            perror("fread_str");
            log("File read error.");
            return NULL;
        }

        if (strlen(tmp) + strlen(buf) + 1 > MAX_STRING_LENGTH) {
            log("fread_string: string too large (db.c)");
            exit(0);
        } else
            strncat(buf, tmp, sizeof(buf));
        int buflen = strlen(buf);

        for (point = buf + buflen - 2; point >= buf && isspace(*point); point--);

        if ((point >= buf) && (flag = (*point == '~')))
            if ((buflen>=3) && (*(buf + buflen - 3) == '\n')) {
                *(buf + buflen - 2) = '\r';
                *(buf + buflen - 1) = '\0';
            } else
                *(buf + buflen -2) = '\0';
        else {
            *(buf + buflen + 1) = '\0';
            *(buf + buflen) = '\r';
        }
    } while (!flag);

    /* do the allocate boogie  */

    if (strlen(buf) > 0)    {
        rslt = __strdup(buf, file, line);
    }  else
        rslt = NULL;
    return rslt;
}


/* log a syntax error while reading a mob/object */
void log_syntax(const char* file, int ident,
                const char* message, const char* found) {
    char* ptr;

    print_log("Syntax Error at Identifier: %d in File: %s", ident, file);
    if((ptr = strchr(found, '\n')) != 0)
        *ptr = 0;
    print_log("%s: at text \"%s\"", message, found);
}

/* log a syntax error cause we didn't see what we expected */
void log_expect(const char* file, int ident,
                const char* expect, const char* found) {
    char buf[512];

    snprintf(buf, sizeof(buf), "Expected %s", expect);
    log_syntax(file, ident, buf, found);
}

/* read a number from a buffer and complain if we don't get one */
bool parse_number(const char* file, const char* field, int ident,
                 const char** ptr, long* num) {
    char*	next;

    while(isspace(**ptr))
        (*ptr)++;
    if(**ptr == '-')
        *num = strtol(*ptr, &next, 10);
    else
        *num = strtoul(*ptr, &next, 10);
    if(*ptr == next) {
        log_expect(file, ident, field, *ptr);
        return false;
    }

    *ptr = next;

    return true;
}

/* parse a die specifier (of the form %dD%d+%d) */
bool parse_dice(const char* file, int ident,
               const char** ptr,
               long* cnt, long* size, long* mod) {
    if(!parse_number(file, "die count", ident, ptr, cnt))
        return false;
    if((**ptr != 'D') && (**ptr != 'd')) {
        log_expect(file, ident, "d", *ptr);
        return false;
    }
    (*ptr)++;

    if(!parse_number(file, "die size", ident, ptr, size))
        return false;
    if(isspace(**ptr) || (**ptr == '\n') || !**ptr)
        *mod = 0;
    else if((**ptr != '+') && (**ptr != '-')) {
        log_expect(file, ident, "+/-", (*ptr) - 1);
        return false;
    } else if(!parse_number(file, "die mod", ident, ptr, mod))
        return false;

    if(*size <= 0)
        print_log("%s: %d: die size == 0", file, ident);

    if(*cnt <= 0)
        print_log("%s: %d: die count == 0", file, ident);

    return true;
}

bool IsLevelOk(char_data* ch, obj_data* obj, bool quiet)
{
    if(GET_MAX_LEVEL(ch) < GetObjectLevel(obj))
    {
        if(!quiet)
            act("You feel far too puny to use $p.",
                false, ch, obj, 0, TO_CHAR);
        return false;
    }

    return true;
}

int default_ac(const char_data* ch) {
    return 200;
}

bool can_wear_pos(obj_data* obj,int pos) {
    switch(pos) {
    case WEAR_FINGER_R:
    case WEAR_FINGER_L:
        return CAN_WEAR(obj,ITEM_WEAR_FINGER);
    case WEAR_NECK_1:
    case WEAR_NECK_2:
        return CAN_WEAR(obj,ITEM_WEAR_NECK);
    case WEAR_BODY:
        return CAN_WEAR(obj,ITEM_WEAR_BODY);
    case WEAR_HEAD:
        return CAN_WEAR(obj,ITEM_WEAR_HEAD);
    case WEAR_LEGS:
        return CAN_WEAR(obj,ITEM_WEAR_LEGS);
    case WEAR_FEET:
        return CAN_WEAR(obj,ITEM_WEAR_FEET);
    case WEAR_HANDS:
        return CAN_WEAR(obj,ITEM_WEAR_HANDS);
    case WEAR_ARMS:
        return CAN_WEAR(obj,ITEM_WEAR_ARMS);
    case WEAR_BACK:
        return CAN_WEAR(obj,ITEM_WEAR_BACK);
    case WEAR_ABOUT:
        return CAN_WEAR(obj,ITEM_WEAR_ABOUT);
    case WEAR_WAIST:
        return CAN_WEAR(obj,ITEM_WEAR_WAIST);
    case WEAR_WRIST_R:
    case WEAR_WRIST_L:
        return CAN_WEAR(obj,ITEM_WEAR_WRIST);
    case WEAR_ONHAND:
        return CAN_WEAR(obj,ITEM_WEAR_ONHAND);
    case WEAR_OFFHAND:
        return CAN_WEAR(obj,ITEM_WEAR_OFFHAND);
    case WEAR_EAR_R:
    case WEAR_EAR_L:
        return CAN_WEAR(obj,ITEM_WEAR_EAR);
    case WEAR_EYES:
        return CAN_WEAR(obj,ITEM_WEAR_EYE);
    case WEAR_HOVER:
        return CAN_WEAR(obj,ITEM_WEAR_HOVER);
    default:
        return false;
    }
}
