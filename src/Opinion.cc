/*
  Opinions about things 
  * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/26 09:55:01 $
*  $Revision: 1.14.2.1 $
*/

#include "config.h"

#include <cstdio>
#include <cctype>
#include <time.h>
#if USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
#include "race.h"
#include "opinion.h"
#include "db.h"
#include "multiclass.h"
#include "comm.h"
#include "utility.h"
#include "utils.h"
#include "util_mem.h"

#include <algorithm>

void char_data::FreeHates() {
    hates.clist.erase(hates.clist.begin(), hates.clist.end());
}

void char_data::FreeFears() {
    fears.clist.erase(fears.clist.begin(), fears.clist.end());
}


int char_data::RemHated(char_data *pud) {
    if (pud)
    {
	vector<CHARACTER, ptrfree>::iterator	it = find(hates.clist.begin(),
						  hates.clist.end(),
						  pud->Ident());

	if(it != hates.clist.end())
	    hates.clist.erase(it);
    } 

    if (hates.clist.empty())
	REMOVE_BIT(hatefield, HATE_CHAR);

    if (!hatefield)
	REMOVE_BIT(mob_act, ACT_HATEFUL);

    return (pud) ? TRUE : FALSE;
}

int char_data::RemFeared(char_data *pud) {
    if (pud)
    {
	vector<CHARACTER, ptrfree>::iterator	it = find(fears.clist.begin(),
						  fears.clist.end(),
						  pud->Ident());

	if(it != fears.clist.end())
	    fears.clist.erase(it);
    } 

    if (fears.clist.empty())
	REMOVE_BIT(fearfield, FEAR_CHAR);

    if (!hatefield)
	REMOVE_BIT(mob_act, ACT_AFRAID);

    return (pud) ? TRUE : FALSE;
}


int char_data::AddHated(char_data *pud) {
    if(!pud || this == pud)
	return FALSE;

    if(Hates(pud))
	return FALSE;
  
    hates.clist.push_back(pud->Ident());

    SET_BIT(mob_act, ACT_HATEFUL);
    SET_BIT(hatefield, HATE_CHAR);
    if (IS_IMMORTAL(pud)) 
	print_ch(pud, "---%s hates you.\n\r", GET_NAME(this));

    return TRUE;
}

int char_data::AddFeared(char_data *pud) {
    if(!pud || pud == this)
	return FALSE;

    fears.clist.push_back(pud->Ident());

    SET_BIT(mob_act, ACT_AFRAID);
    SET_BIT(fearfield, FEAR_CHAR);

    if (IS_IMMORTAL(pud)) 
	print_ch(pud, "---%s fears you, as well they should\n\r", 
		 GET_NAME(this));

    return TRUE;
}




void char_data::AddHatred(int parm_type, int parm) {
    switch(parm_type) {
    case OP_SEX :
	SET_BIT(hatefield, HATE_SEX);
	hates.sex = parm;
	break;
    case OP_RACE:
	SET_BIT(hatefield, HATE_RACE);
	hates.race = parm;
	break;
    case OP_GOOD:
	SET_BIT(hatefield, HATE_GOOD);
	hates.good = parm;
	break;
    case OP_EVIL:
	SET_BIT(hatefield, HATE_EVIL);
	hates.evil = parm;
	break;
    case OP_CLASS:
	SET_BIT(hatefield, HATE_CLASS);
	hates.clss = parm;
	break;
    case OP_VNUM:
	SET_BIT(hatefield, HATE_VNUM);
	hates.vnum = parm;
	break;
    }
    SET_BIT(mob_act, ACT_HATEFUL);
}

void char_data::AddFears(int parm_type, int parm) {
    switch(parm_type)
    {
    case OP_SEX :
	SET_BIT(fearfield, FEAR_SEX);
	fears.sex = parm;
	break;
    case OP_RACE:
	SET_BIT(fearfield, FEAR_RACE);
	fears.race = parm;
	break;
    case OP_GOOD:
	SET_BIT(fearfield, FEAR_GOOD);
	fears.good = parm;
	break;
    case OP_EVIL:
	SET_BIT(fearfield, FEAR_EVIL);
	fears.evil = parm;
	break;
    case OP_CLASS:
	SET_BIT(fearfield, FEAR_CLASS);
	fears.clss = parm;
	break;
    case OP_VNUM:
	SET_BIT(fearfield, FEAR_VNUM);
	fears.vnum = parm;
	break;
    }
    SET_BIT(mob_act, ACT_AFRAID);
}


void char_data::RemHatred(unsigned short bitv) {
    REMOVE_BIT(hatefield, bitv);
    if (!hatefield)
	REMOVE_BIT(mob_act, ACT_HATEFUL);
}


int char_data::Hates(char_data *v) {
    if (IS_AFFECTED(this, AFF_PARALYSIS) || this == v)
	return FALSE;

    if (IS_SET(hatefield, HATE_CHAR))
    {
	if(find(hates.clist.begin(), hates.clist.end(), v->Ident())
	   != hates.clist.end())
	    return TRUE;
    }

    if (IS_SET(hatefield, HATE_RACE) &&
	hates.race != -1 &&
	hates.race == GET_RACE(v))
	return TRUE;

    if (IS_SET(hatefield, HATE_SEX) &&
	hates.sex == GET_SEX(v))
	return TRUE;

    if (IS_SET(hatefield, HATE_GOOD) &&
	hates.good < GET_ALIGNMENT(v))
	return TRUE;

    if (IS_SET(hatefield, HATE_EVIL) &&
	hates.evil > GET_ALIGNMENT(v))
	return TRUE;

    if (IS_SET(hatefield, HATE_CLASS) &&
	HasClass(v, hates.clss))
	return TRUE;

    if (IS_SET(hatefield, HATE_VNUM) &&
	hates.vnum == virt_mobile(v->nr))
	return TRUE;

    return FALSE;
}

int char_data::Fears(char_data *v) {
    if (IS_AFFECTED(this, AFF_PARALYSIS) || !IS_SET(mob_act, ACT_AFRAID))
	return FALSE;

    if (IS_SET(fearfield, FEAR_CHAR))
    {
	if(find(fears.clist.begin(), fears.clist.end(), v->Ident())
	   != fears.clist.end())
	    return TRUE;
    }

    if (IS_SET(fearfield, FEAR_RACE) &&
	fears.race != -1 &&
	fears.race == GET_RACE(v))
	return TRUE;

    if (IS_SET(fearfield, FEAR_SEX) &&
	fears.sex == GET_SEX(v))
	return TRUE;

    if (IS_SET(fearfield, FEAR_GOOD) &&
	fears.good < GET_ALIGNMENT(v))
	return TRUE;

    if (IS_SET(fearfield, FEAR_EVIL) &&
	fears.evil > GET_ALIGNMENT(v))
	return TRUE;

    if (IS_SET(fearfield, FEAR_CLASS) &&
	HasClass(v, fears.clss))
	return TRUE;

    if (IS_SET(fearfield, FEAR_VNUM) &&
	fears.vnum == virt_mobile(v->nr))
	return TRUE;

    return FALSE;
}


char_data* char_data::FindAHatee()  {
    if (in_room < 0)
	return 0;

    CHAR_IN_CHARLIST(tmp_ch, real_roomp(in_room)->people)
	if (Hates(tmp_ch) && CAN_SEE(this, tmp_ch))
	    return tmp_ch;
    END;

    return 0;
}

char_data *char_data::FindAFearee() {
   if (in_room < 0)
     return 0;

   CHAR_IN_CHARLIST(tmp_ch, real_roomp(in_room)->people)
       if (Fears(tmp_ch) && (CAN_SEE(this, tmp_ch)))
       {
	   return tmp_ch;
       }
   END;

   return 0;
}
