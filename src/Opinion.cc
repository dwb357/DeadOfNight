/*
  } Opinions about things
  * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/07 13:12:57 $
*  $Revision: 1.21 $
*/

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "race.h"
#include "opinion.h"
#include "db.h"
#include "multiclass.h"
#include "comm.h"
#include "utility.h"
#include "utils.h"
#include "util_mem.h"

#include <algorithm>

void FreeHates(char_data *ch) {
    ch->hates.clist.erase(ch->hates.clist.begin(), ch->hates.clist.end());
}

void FreeFears(char_data *ch) {
    ch->fears.clist.erase(ch->fears.clist.begin(), ch->fears.clist.end());
}


bool RemHated(char_data *ch, char_data *pud) {
    if (pud) {
        vector<GAMEDATA, ptrfree>::iterator	it = find(ch->hates.clist.begin(),
                ch->hates.clist.end(),
                pud->Ident());

        if(it != ch->hates.clist.end())
            ch->hates.clist.erase(it);
    }

    if (ch->hates.clist.empty())
        REMOVE_BIT(ch->hatefield, HATE_CHAR);

    if (!ch->hatefield)
        REMOVE_BIT(ch->mob_act, ACT_HATEFUL);

    return (pud != NULL);
}

bool RemFeared(char_data *ch, char_data *pud) {
    if (pud) {
        vector<GAMEDATA, ptrfree>::iterator	it = find(ch->fears.clist.begin(),
                ch->fears.clist.end(),
                pud->Ident());

        if(it != ch->fears.clist.end())
            ch->fears.clist.erase(it);
    }

    if (ch->fears.clist.empty())
        REMOVE_BIT(ch->fearfield, FEAR_CHAR);

    if (!ch->hatefield)
        REMOVE_BIT(ch->mob_act, ACT_AFRAID);

    return (pud != NULL);
}


bool AddHated(char_data *ch, char_data *pud) {
    if(!pud || !ch || ch == pud)
        return false;

    if(Hates(ch, pud))
        return false;

    ch->hates.clist.push_back(pud->Ident());

    SET_BIT(ch->mob_act, ACT_HATEFUL);
    SET_BIT(ch->hatefield, HATE_CHAR);
    if (IS_IMMORTAL(pud))
        print_ch(pud, "---%s hates you.\n\r", GET_NAME(ch).c_str());

    return true;
}

bool AddFeared(char_data *ch, char_data *pud) {
    if(!pud || pud == ch)
        return false;

    ch->fears.clist.push_back(pud->Ident());

    SET_BIT(ch->mob_act, ACT_AFRAID);
    SET_BIT(ch->fearfield, FEAR_CHAR);

    if (IS_IMMORTAL(pud))
        print_ch(pud, "---%s fears you, as well they should\n\r",
                 GET_NAME(ch).c_str());

    return true;
}




void AddHatred(char_data *ch, int parm_type, int parm) {
    switch(parm_type) {
    case OP_SEX :
        SET_BIT(ch->hatefield, HATE_SEX);
        ch->hates.sex = parm;
        break;
    case OP_RACE:
        SET_BIT(ch->hatefield, HATE_RACE);
        ch->hates.race = parm;
        break;
    case OP_GOOD:
        SET_BIT(ch->hatefield, HATE_GOOD);
        ch->hates.good = parm;
        break;
    case OP_EVIL:
        SET_BIT(ch->hatefield, HATE_EVIL);
        ch->hates.evil = parm;
        break;
    case OP_CLASS:
        SET_BIT(ch->hatefield, HATE_CLASS);
        ch->hates.clss = parm;
        break;
    case OP_VNUM:
        SET_BIT(ch->hatefield, HATE_VNUM);
        ch->hates.vnum = parm;
        break;
    }
    SET_BIT(ch->mob_act, ACT_HATEFUL);
}

void AddFears(char_data *ch, int parm_type, int parm) {
    switch(parm_type) {
    case OP_SEX :
        SET_BIT(ch->fearfield, FEAR_SEX);
        ch->fears.sex = parm;
        break;
    case OP_RACE:
        SET_BIT(ch->fearfield, FEAR_RACE);
        ch->fears.race = parm;
        break;
    case OP_GOOD:
        SET_BIT(ch->fearfield, FEAR_GOOD);
        ch->fears.good = parm;
        break;
    case OP_EVIL:
        SET_BIT(ch->fearfield, FEAR_EVIL);
        ch->fears.evil = parm;
        break;
    case OP_CLASS:
        SET_BIT(ch->fearfield, FEAR_CLASS);
        ch->fears.clss = parm;
        break;
    case OP_VNUM:
        SET_BIT(ch->fearfield, FEAR_VNUM);
        ch->fears.vnum = parm;
        break;
    }
    SET_BIT(ch->mob_act, ACT_AFRAID);
}


void RemHatred(char_data *ch, unsigned short bitv) {
    REMOVE_BIT(ch->hatefield, bitv);
    if (!ch->hatefield)
        REMOVE_BIT(ch->mob_act, ACT_HATEFUL);
}


bool Hates(char_data *ch, char_data *v) {
    if (IS_AFFECTED(ch, AFF_PARALYSIS) || ch == v)
        return false;

    if (IS_SET(ch->hatefield, HATE_CHAR)) {
        if(find(ch->hates.clist.begin(), ch->hates.clist.end(), v->Ident())
                != ch->hates.clist.end())
            return true;
    }

    if (IS_SET(ch->hatefield, HATE_RACE) &&
            ch->hates.race != -1 &&
            ch->hates.race == GET_RACE(v))
        return true;

    if (IS_SET(ch->hatefield, HATE_SEX) &&
            ch->hates.sex == GET_SEX(v))
        return true;

    if (IS_SET(ch->hatefield, HATE_GOOD) &&
            ch->hates.good < GET_ALIGNMENT(v))
        return true;

    if (IS_SET(ch->hatefield, HATE_EVIL) &&
            ch->hates.evil > GET_ALIGNMENT(v))
        return true;

    if (IS_SET(ch->hatefield, HATE_CLASS) &&
            HasClass(v, ch->hates.clss))
        return true;

    if (IS_SET(ch->hatefield, HATE_VNUM) &&
            ch->hates.vnum == virt_mobile(v->nr))
        return true;

    return false;
}

bool Fears(char_data *ch, char_data *v) {
    if (IS_AFFECTED(ch, AFF_PARALYSIS) || !IS_SET(ch->mob_act, ACT_AFRAID))
        return false;

    if (IS_SET(ch->fearfield, FEAR_CHAR)) {
        if(find(ch->fears.clist.begin(), ch->fears.clist.end(), v->Ident())
                != ch->fears.clist.end())
            return true;
    }

    if (IS_SET(ch->fearfield, FEAR_RACE) &&
            ch->fears.race != -1 &&
            ch->fears.race == GET_RACE(v))
        return true;

    if (IS_SET(ch->fearfield, FEAR_SEX) &&
            ch->fears.sex == GET_SEX(v))
        return true;

    if (IS_SET(ch->fearfield, FEAR_GOOD) &&
            ch->fears.good < GET_ALIGNMENT(v))
        return true;

    if (IS_SET(ch->fearfield, FEAR_EVIL) &&
            ch->fears.evil > GET_ALIGNMENT(v))
        return true;

    if (IS_SET(ch->fearfield, FEAR_CLASS) &&
            HasClass(v, ch->fears.clss))
        return true;

    if (IS_SET(ch->fearfield, FEAR_VNUM) &&
            ch->fears.vnum == virt_mobile(v->nr))
        return true;

    return false;
}


char_data *FindAHatee(char_data *ch) {
    if (ch->in_room < 0)
        return NULL;

    CHAR_IN_GDLIST(tmp_ch, real_roomp(ch->in_room)->people) {
        if (Hates(ch, tmp_ch) && CAN_SEE(ch, tmp_ch))
            return tmp_ch;
    } END;

    return NULL;
}

char_data *FindAFearee(char_data *ch) {
    if (ch->in_room < 0)
        return NULL;

    CHAR_IN_GDLIST(tmp_ch, real_roomp(ch->in_room)->people) {
        if (Fears(ch, tmp_ch) && (CAN_SEE(ch, tmp_ch))) {
            return tmp_ch;
        }
    } END;

    return NULL;
}
