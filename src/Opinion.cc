/*
  Opinions about things 
*
*  $Author: dwb $
*  $Date: 1996/11/30 06:01:58 $
*  $Revision: 1.6 $
*/

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "race.h"
#include "opinion.h"
#include "db.h"
#include "multiclass.h"
#include "comm.h"
#include "utility.h"
#include "util_mem.h"
#include "utils.h"

void FreeHates( struct char_data *ch)
{
    struct char_list *k, *n;

    for (k=ch->hates.clist; k; k = n) {
	n = k->next;
	if(k)
	{
	    FREE(k);
	}
    }
    ch->hates.clist = 0;
}


void FreeFears( struct char_data *ch)
{
    struct char_list *k, *n;

    for (k=ch->fears.clist; k; k = n) {
	n = k->next;
	if(k)
	    FREE(k);
    }
    ch->fears.clist = 0;
}


int RemHated( struct char_data *ch, struct char_data *pud) 
{
    struct char_list *oldpud, **t;

    if (pud)
    {
	for(t = &ch->hates.clist ; *t ; t = &(*t)->next)
	{
	    oldpud = *t;
	    if (oldpud->who == pud->Ident())
		break;
	}

	if(*t)
	{
	    *t = oldpud->next;
	    FREE(oldpud);
	}
    } 

    if (!ch->hates.clist)
	REMOVE_BIT(ch->hatefield, HATE_CHAR);

    if (!ch->hatefield)
	REMOVE_BIT(ch->mob_act, ACT_HATEFUL);

    return( (pud) ? TRUE : FALSE);
}

int AddHated( struct char_data *ch, struct char_data *pud) 
{
    struct char_list *newpud;

    if (ch == pud)
	return(FALSE);

    if(Hates(ch, pud))
	return FALSE;
  
    if (pud)
    {
        CREATE(newpud, struct char_list, 1);
        newpud->who = pud->Ident();
        newpud->next = ch->hates.clist;
        ch->hates.clist = newpud;
	SET_BIT(ch->mob_act, ACT_HATEFUL);
	SET_BIT(ch->hatefield, HATE_CHAR);
	if (IS_IMMORTAL(pud)) 
	    send_to_char("---Someone hates you.\n\r",pud);
    } 

    return( (pud) ? TRUE : FALSE );
}

void AddHatred( struct char_data *ch, int parm_type, int parm)
{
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

void RemHatred( struct char_data *ch, unsigned short bitv)
{
    REMOVE_BIT(ch->hatefield, bitv);
    if (!ch->hatefield)
	REMOVE_BIT(ch->mob_act, ACT_HATEFUL);
}


int Hates( struct char_data *ch, struct char_data *v)
{
    struct char_list *i;

    if (IS_AFFECTED(ch, AFF_PARALYSIS) || ch == v)
	return(FALSE);

    if (IS_SET(ch->hatefield, HATE_CHAR))
    {
	for (i = ch->hates.clist; i; i = i->next)
	{
	    if (i->who == v->Ident())
		return(TRUE);
	}
    }

    if (IS_SET(ch->hatefield, HATE_RACE) &&
	ch->hates.race != -1 &&
	ch->hates.race == GET_RACE(v))
	return(TRUE);

    if (IS_SET(ch->hatefield, HATE_SEX) &&
	ch->hates.sex == GET_SEX(v))
	return(TRUE);

    if (IS_SET(ch->hatefield, HATE_GOOD) &&
	ch->hates.good < GET_ALIGNMENT(v))
	return(TRUE);

    if (IS_SET(ch->hatefield, HATE_EVIL) &&
	ch->hates.evil > GET_ALIGNMENT(v))
	return(TRUE);

    if (IS_SET(ch->hatefield, HATE_CLASS) &&
	HasClass(v, ch->hates.clss))
	return(TRUE);

    if (IS_SET(ch->hatefield, HATE_VNUM) &&
	ch->hates.vnum == virt_mobile(v->nr))
	return(TRUE);

    return(FALSE);
}

int Fears( struct char_data *ch, struct char_data *v)
{
    struct char_list *i;

    if (IS_AFFECTED(ch, AFF_PARALYSIS) || !IS_SET(ch->mob_act, ACT_AFRAID))
	return(FALSE);

    if (IS_SET(ch->fearfield, FEAR_CHAR))
    {
	for (i = ch->fears.clist; i; i = i->next)
	{
	    if(i->who == v->Ident())
		return TRUE;
	}
    }

    if (IS_SET(ch->fearfield, FEAR_RACE) &&
	ch->fears.race != -1 &&
	ch->fears.race == GET_RACE(v))
	return(TRUE);

    if (IS_SET(ch->fearfield, FEAR_SEX) &&
	ch->fears.sex == GET_SEX(v))
	return(TRUE);

    if (IS_SET(ch->fearfield, FEAR_GOOD) &&
	ch->fears.good < GET_ALIGNMENT(v))
	return(TRUE);

    if (IS_SET(ch->fearfield, FEAR_EVIL) &&
	ch->fears.evil > GET_ALIGNMENT(v))
	return(TRUE);

    if (IS_SET(ch->fearfield, FEAR_CLASS) &&
	HasClass(v, ch->hates.clss))
	return(TRUE);

    if (IS_SET(ch->fearfield, FEAR_VNUM) &&
	ch->fears.vnum == virt_mobile(v->nr))
	return(TRUE);

    return(FALSE);
}

int RemFeared( struct char_data *ch, struct char_data *pud) 
{
    struct char_list *oldpud, **t;

    if (pud)
    {
	for(t = &ch->fears.clist ; *t ; t = &(*t)->next)
	{
	    oldpud = *t;
	    if (oldpud->who)
	    {
		if (oldpud->who == pud->Ident())
		    break;
	    }
	}

	if(*t)
	{
	    *t = oldpud->next;
	    FREE(oldpud);
	}
    } 

    if (!ch->fears.clist)
	REMOVE_BIT(ch->fearfield, FEAR_CHAR);

    if (!ch->fearfield)
	REMOVE_BIT(ch->mob_act, ACT_AFRAID);

    return( (pud) ? TRUE : FALSE);
}

int AddFeared( struct char_data *ch, struct char_data *pud) 
{
    struct char_list *newpud;

    if (pud)
    {
        CREATE(newpud, struct char_list, 1);
        newpud->who = pud->Ident();
        newpud->next = ch->fears.clist;
        ch->fears.clist = newpud;

	SET_BIT(ch->mob_act, ACT_AFRAID);
	SET_BIT(ch->fearfield, FEAR_CHAR);

	if (IS_IMMORTAL(pud)) 
	    send_to_char("---Someone fears you.(as well they should)\n\r",pud);
    } 

    return( (pud) ? TRUE : FALSE);
}


void AddFears( struct char_data *ch, int parm_type, int parm)
{
    switch(parm_type)
    {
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


struct char_data *FindAHatee( struct char_data *ch) 
{
    struct char_data *tmp_ch;

    if (ch->in_room < 0)
	return(0);

    for (tmp_ch=real_roomp(ch->in_room)->people; tmp_ch; 
	 tmp_ch = tmp_ch->next_in_room)
    {
	if (Hates(ch, tmp_ch) && CAN_SEE(ch, tmp_ch))
	    return(tmp_ch);
    }
    return(0);
}

struct char_data *FindAFearee( struct char_data *ch) 
{
   struct char_data *tmp_ch;

   if (ch->in_room < 0)
     return(0);

   for (tmp_ch=real_roomp(ch->in_room)->people; tmp_ch; 
        tmp_ch = tmp_ch->next_in_room)
   {
       if (Fears(ch, tmp_ch) && (CAN_SEE(ch, tmp_ch)))
       {
	   return(tmp_ch);
       }
   }

   return(0);
}
