/*
*  $Author: dwb $
*  $Date: 1998/06/16 18:54:18 $
*  $Revision: 1.13 $
*/

#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "db.h"
#include "find.h"
#include "utility.h"
#include "util_str.h"
#include "multiclass.h"
#include "utils.h"

char_data* find_player_in_world(const char* name)
{
    char_data* tmp_ch = 0;

    if (IS_UID_CHAR(name))
    {
	if ((tmp_ch = FindChar(atoi(name + 2))) && IS_PC(tmp_ch))
	    return tmp_ch;
	return NULL;
    }
    
    EACH_CHARACTER(iter, tmp_ch)
    {
	if(IS_PC(tmp_ch) && !str_cmp(name, GET_REAL_NAME(tmp_ch)))
	    break;
    }
    END_AITER(iter)

    return tmp_ch;
}


/* Search a given list for an object, and return a pointer to that object */
obj_data *get_obj_in_list(char *name, struct obj_data *list)
{
    obj_data *i;
    int j, number;
    char tmpname[MAX_INPUT_LENGTH];
    char *tmp;

    if (IS_UID_OBJ(name))
    {
	OBJECT id = atoi(name + 2);
	
	for (i = list; i; i = i->next_content)
	    if (i->Ident() == id)
		return(i);

	return NULL;	
    }

    strcpy(tmpname,name);
    tmp = tmpname;
  
    if (!(number = get_number(&tmp)))
	return(0);
  
    for (i = list, j = 1; i && (j <= number); i = i->next_content)
	if (isname(tmp, OBJ_NAME(i))) {
	    if (j == number) 
		return(i);
	    j++;
	}
  
    return(0);
}

/*search the entire world for an object, and return a pointer  */
obj_data *get_obj(char *name)
{
    obj_data *i = 0;
    int j = 0, number;
    char tmpname[MAX_INPUT_LENGTH];
    char *tmp;

    if (IS_UID_OBJ(name))
	return FindObject(atoi(name + 2));
    
    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);

    EACH_OBJECT(iter, i)
    {
	if (isname(tmp, OBJ_NAME(i)))
	{
	    if (++j == number)
		break;
	}
    }
    END_AITER(iter);
    
    return i;
}

/* search world for object from the viewpoint of a room */
obj_data  *get_obj_by_room(room_data *room, char *name)
{
    obj_data *obj;

    if ((obj = get_obj_in_list(name, room->contents)))
	return obj;

    return get_obj(name);
}

/* search a room for a char, and return a pointer if found..  */
char_data *get_char_room(char *name, int room)
{
    char_data *i;
    int j, number;
    char tmpname[MAX_STRING_LENGTH];
    char *tmp;

    if (IS_UID_CHAR(name))
    {
	CHARACTER id = atoi(name + 2);
	
	for (i = real_roomp(room)->people; i; i = i->next_in_room)
	    if (i->Ident() == id)
		return i;

	return NULL;
    }
    
    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    for (i = real_roomp(room)->people, j = 1; i && (j <= number);
	 i = i->next_in_room)
	if (isname(tmp, GET_REAL_NAME(i))) {
	    if (j == number)
		return(i);
	    j++;
	}
  
    return(0);
}

/* search all over the world for a char, and return a pointer if found */
char_data *get_char(char *name)
{
    char_data *i = 0;
    int j = 0, number;
    char tmpname[MAX_INPUT_LENGTH];
    char *tmp;

    if (IS_UID_CHAR(name))
	return FindChar(atoi(name + 2));
    
    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    EACH_CHARACTER(iter, i)
    {
	if (isname(tmp, GET_IDENT(i)))
	{
	    if (++j == number)
		break;
	}
    }
    END_AITER(iter);
	
    return i;
}

/* search all over the world for a char num, and return a pointer if found */
char_data *get_char_num(int nr)
{
    char_data *i = 0;
  
    EACH_CHARACTER(iter, i)
    {
	if (i->nr == nr)
	    break;
    }
    END_AITER(iter);
    
    return i;
}

/* search world for room (number) */
room_data *get_room(char *name)
{
    int i;

    if (IS_UID_ROOM(name))
	return real_roomp(atoi(name + 2));

    return real_roomp(atoi(name));
}

/* search all over the world for a char, not wizinvis */
char_data *get_char_not_wizinvis(char *name)
{
    char_data *i = 0;
    int j = 0, number;
    char tmpname[MAX_INPUT_LENGTH];
    char *tmp;

    if (IS_UID_CHAR(name))
    {
	if ((i = FindChar(atoi(name + 2))) || !GET_INVIS_LEV(i))
	    return i;
	return NULL;
    }
    
    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    EACH_CHARACTER(iter, i)
    {
	if (isname(tmp, GET_IDENT(i)) && !GET_INVIS_LEV(i))
	{
	    if (++j == number)
		break;
	}
    }
    END_AITER(iter);
	
    return i;
}

/* search a room for a char, and return a pointer if found..  */
char_data *get_char_room_not_wizinvis(char *name, int room)
{
    char_data *i;
    int j, number;
    char tmpname[MAX_STRING_LENGTH];
    char *tmp;

    if (IS_UID_CHAR(name))
    {
	if ((i = FindChar(atoi(name + 2))) && !GET_INVIS_LEV(i) &&
	    i->in_room == room)
	    return i;
	return NULL;
    }
    
    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    for (i = real_roomp(room)->people, j = 1; i && (j <= number);
	 i = i->next_in_room)
	if (isname(tmp, GET_REAL_NAME(i)) && !GET_INVIS_LEV(i)) {
	    if (j == number)
		return(i);
	    j++;
	}
  
    return(0);
}

/* search world for char from the viewpoint of the room */
char_data *get_char_by_room(room_data *room, char *name)
{
    char_data *ch;
    
    if ((ch = get_char_room_not_wizinvis(name, room->number)))
	return ch;

    return get_char_not_wizinvis(name);
}

/* search world for obj from viewpoint of obj */
obj_data *get_obj_by_obj(obj_data *obj, char *name)
{
    obj_data *i = NULL;
    char_data *ch, *tch;
    int rm;
    
    if (IS_UID_OBJ(name))
	return FindObject(atoi(name + 2));

    if (obj->contains && (i = get_obj_in_list(name, obj->contains)))
	return i;

    else if (obj->in_obj && isname(name, OBJ_NAME(obj->in_obj)))
	return obj->in_obj;

    else if ((ch = obj->equipped_by) && (i = get_obj_equip(ch, name)))
	return i;

    else if (obj->carried_by &&
	     (i = get_obj_in_list(name, obj->carried_by->carrying)))
	return i;
    
    else if (((rm = room_of_object(obj)) != NOWHERE) &&
	     (i = get_obj_in_list(name, real_roomp(rm)->contents)))
	return i;

    return get_obj(name);
}

/* search world for char from the viewpoint of obj */
char_data *get_char_by_obj(obj_data *obj, char *name)
{
    struct char_data *ch;

    if (IS_UID_CHAR(name))
	if ((ch = FindChar(atoi(name + 2))) && !GET_INVIS_LEV(ch))
	    return ch;
    
    else if (obj->carried_by && isname(name, GET_IDENT(obj->carried_by)) &&
	     !GET_INVIS_LEV(obj->carried_by))
	return obj->carried_by;
    
    else if (obj->equipped_by && isname(name, GET_IDENT(obj->equipped_by)) &&
	     !GET_INVIS_LEV(obj->equipped_by))
	return obj->equipped_by;
    
    else
	return get_char_not_wizinvis(name);

    return NULL;
}

/* finds an object in the equipment of ch */
obj_data *get_obj_equip(char_data *ch, char *name)
{
    obj_data *obj;
    int i, j, number;
    char tmpname[MAX_STRING_LENGTH];
    char *tmp;
    
    if (IS_UID_OBJ(name))
    {
	if ((obj = FindObject(atoi(name + 2))) && obj->equipped_by == ch)
	    return obj;
	return NULL;
    }

    strcpy(tmpname, name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    for(i=0, j = 1; i < MAX_WEAR && (j <= number); i++)
	if (ch->equipment[i] && !str_cmp(name, OBJ_NAME(ch->equipment[i])) &&
	    (j++ == number))
	    return ch->equipment[i];

    return NULL;
}

/* ***********************************************************************
   Here follows high-level versions of some earlier routines, ie functionst
   which incorporate the actual player-data.
   *********************************************************************** */
char_data *get_char_room_vis(char_data *ch, char *name)
{
    char_data *i;
    int j, number;
    char tmpname[MAX_INPUT_LENGTH];
    char *tmp;

    if (IS_UID_CHAR(name))
    {
	if ((i = FindChar(atoi(name + 2))) && i->in_room == ch->in_room &&
	    CAN_SEE(ch, i))
	    return i;
	return NULL;
    }
    
    if (!str_cmp(name, "self") || !str_cmp(name, "me"))
      return ch;

    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    for (i = real_roomp(ch->in_room)->people, j = 1; 
	 i && (j <= number); i = i->next_in_room)
	if (isname(tmp, GET_IDENT(i)))
	    if (CAN_SEE(ch, i))	{
		if (j == number) 
		    return(i);
		j++;
	    }
  
    return(0);
}

/* get a character from anywhere in the world, doesn't care much about
   being in the same room... */
char_data *get_char_vis_world(char_data *ch, char *name, int *count)
{
    char_data *i = 0;
    int j, number;
    char tmpname[MAX_STRING_LENGTH];
    char *tmp;

    if (IS_UID_CHAR(name))
    {
	if ((i = FindChar(atoi(name + 2))) && CAN_SEE(ch, i))
	    return i;
	return NULL;
    }
  
    if(!strcmp(name, "me") || !strcmp(name, "self"))
	return ch;

    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    j = count ? *count : 1;

    EACH_CHARACTER(iter, i)
    {
	if (isname(tmp, GET_IDENT(i)))
	    if (CAN_SEE(ch, i))	{
		if (j == number)
		    break;
		j++;
	    }
    }
    END_AITER(iter);
    
    if (count && i) *count = j;
    return i;
}

char_data *get_char_vis(char_data *ch, char *name)
{
    char_data *i;
  
    /* check location */
    if ((i = get_char_room_vis(ch, name)) != 0)
	return(i);
  
    return get_char_vis_world(ch,name, NULL);
}

obj_data *get_obj_in_list_vis(char_data *ch, char *name, obj_data *list)
{
    obj_data *i;
    int j, number;
    char tmpname[MAX_STRING_LENGTH];
    char *tmp;

    if (IS_UID_OBJ(name))
    {
	OBJECT id = atoi(name + 2);
	
	for (i = list; i; i = i->next_content)
	    if(i->Ident() == id && CAN_SEE_OBJ(ch, i))
		return i;

	return NULL;
    }
    
    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    for (i = list, j = 1; i && (j <= number); i = i->next_content)
	if(isname(tmp, OBJ_NAME(i)) && CAN_SEE_OBJ(ch, i))
	{
	    if (j == number)
		return(i);
	    j++;
	}
    return(0);
}

obj_data *get_obj_vis_world(char_data *ch, char *name, int *count)
{
    obj_data *i = 0;
    int j, number;
    char tmpname[MAX_INPUT_LENGTH];
    char *tmp;

    if (IS_UID_OBJ(name))
    {
	if ((i = FindObject(atoi(name + 2))) && CAN_SEE_OBJ(ch, i))
	    return i;
	return NULL;
    }

    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    j = count ? *count : 1;
  
    /* ok.. no luck yet. scan the entire obj list   */
    EACH_OBJECT(iter, i)
    {
	if(CAN_SEE_OBJ(ch, i) && isname(tmp, OBJ_NAME(i)))
	{
	    if (j == number)
		break;
	    j++;
	}
    }
    END_AITER(iter);
    
    if (!i && count)
	*count = j;

    return i;
}

/*search the entire world for an object, and return a pointer  */
obj_data *get_obj_vis(char_data *ch, char *name)
{
    obj_data *i;
  
    /* scan items carried */
    if ((i = get_obj_in_list_vis(ch, name, ch->carrying)) != 0)
	return(i);
  
    /* scan room */
    if ((i = get_obj_in_list_vis(ch, name, real_roomp(ch->in_room)->contents)) != 0)
	return(i);
  
    return get_obj_vis_world(ch, name, NULL);
}

obj_data *get_obj_in_equip_vis(char_data* ch, char* name)
{
    int i, j;
    obj_data* obj;

    if (IS_UID_OBJ(name))
    {
	OBJECT id = atoi(name + 2);
	
	for(i = 0 ; i < MAX_WEAR ; ++i)
	{
	    if((obj = ch->equipment[i]) && obj->Ident() == id &&
	       CAN_SEE_OBJ(ch, obj))
		return obj;
	}
	
	return NULL;
    }
    
    for(i = 0 ; i < MAX_WEAR ; ++i)
    {
	if((obj = ch->equipment[i]) &&
	   isname(name, OBJ_NAME(obj)) &&
	   CAN_SEE_OBJ(ch, obj))
	    return obj;
    }
    return NULL;
}

obj_data *get_obj_vis_accessible(char_data *ch, char *name)
{
    obj_data *i;
    int j, number;
    char tmpname[MAX_INPUT_LENGTH];
    char *tmp;

    if (IS_UID_OBJ(name))
    {
	OBJECT id = atoi(name + 2);
	
	/* scan items carried */
	for (i = ch->carrying; i; i = i->next_content)
	    if (i->Ident() == id && CAN_SEE_OBJ(ch, i))
		return i;

	for (i = real_roomp(ch->in_room)->contents; i;
	     i = i->next_content)
	    if (i->Ident() == id && CAN_SEE_OBJ(ch, i))
		return i;

	return NULL;
    }
    
    strcpy(tmpname,name);
    tmp = tmpname;
    if(!(number = get_number(&tmp)))
	return(0);
  
    /* scan items carried */
    for (i = ch->carrying, j=1; i && j<=number; i = i->next_content)
	if (isname(tmp, OBJ_NAME(i)) && CAN_SEE_OBJ(ch, i))
	    if (j == number)
		return(i);
	    else
		j++;
    for (i = real_roomp(ch->in_room)->contents; i && j<=number;
	 i = i->next_content)
	if (isname(tmp, OBJ_NAME(i)) && CAN_SEE_OBJ(ch, i))
	    if (j==number)
		return(i);
	    else
		j++;
    return 0;
}




/* Generic Find, designed to find any object/character                    */
/* Calling :                                                              */
/*  *arg     is the sting containing the string to be searched for.       */
/*           This string doesn't have to be a single word, the routine    */
/*           extracts the next word itself.                               */
/*  bitv..   All those bits that you want to "search through".            */
/*           Bit found will be result of the function                     */
/*  *ch      This is the person that is trying to "find"                  */
/*  **tar_ch Will be NULL if no character was found, otherwise points     */
/* **tar_obj Will be NULL if no object was found, otherwise points        */
/*                                                                        */
/* The routine returns a pointer to the next word in *arg (just like the  */
/* one_argument routine).                                                 */

int generic_find(char *arg, int bitvector, char_data *ch,
		 char_data **tar_ch, obj_data **tar_obj)
{
    static const char *ignore[] = {
	"the",
	"in",
	"on",
	"at",
	"\n" };
  
    int i;
    char name[256];
    bool found;
  
    found = FALSE;
  
    /* Eliminate spaces and "ignore" words */
    while (*arg && !found)
    {
	for(; *arg == ' '; arg++)
	    ;
    
	for(i=0; (name[i] = *(arg+i)) && (name[i]!=' '); i++)
	    ;
	name[i] = 0;
	arg+=i;
	if (search_block(name, ignore, TRUE) > -1)
	    found = TRUE;
    }
  
    if (!name[0])
	return(0);
  
    if(tar_ch)	*tar_ch  = 0;
    if(tar_obj)	*tar_obj = 0;
  
    if (IS_SET(bitvector, FIND_CHAR_ROOM)) { /* Find person in room */
	if ((*tar_ch = get_char_room_vis(ch, name)) != 0) {
	    return(FIND_CHAR_ROOM);
	}
    }
  
    if (IS_SET(bitvector, FIND_CHAR_WORLD))
    {
	if ((*tar_ch = get_char_vis(ch, name)) != 0) {
	    return(FIND_CHAR_WORLD);
	}
    }
  
    if (IS_SET(bitvector, FIND_OBJ_EQUIP)) {
	if ((*tar_obj = get_obj_equip(ch, name)) != 0)
	    return(FIND_OBJ_EQUIP);
    }
  
    if (IS_SET(bitvector, FIND_OBJ_INV)) {
	if (IS_SET(bitvector, FIND_OBJ_ROOM)) {
	    if ((*tar_obj = get_obj_vis_accessible(ch, name)) != 0) {
		return(FIND_OBJ_INV);
	    }
	} else {
	    if ((*tar_obj = get_obj_in_list_vis(ch, name, ch->carrying)) != 0) {
		return(FIND_OBJ_INV);
	    }
	}
    }
  
    if (IS_SET(bitvector, FIND_OBJ_ROOM)) {
	if ((*tar_obj = get_obj_in_list_vis(ch, name, real_roomp(ch->in_room)->contents)) != 0) {
	    return(FIND_OBJ_ROOM);
	}
    }
  
    if (IS_SET(bitvector, FIND_OBJ_WORLD)) {
	if ((*tar_obj = get_obj_vis(ch, name)) != 0) {
	    return(FIND_OBJ_WORLD);
	}
    }
  
    return(0);
}

int find_exit(char_data* ch, char* arg)
{
    room_data* rp = real_roomp(ch->in_room);
    room_direction_data* exit;

    int dir;

    if(!rp)
	return -1;

    if((dir = search_block(arg, dirs, false)) != -1)
	return dir;

    for(dir = 0 ; dir < 6 ; ++dir)
	if((exit = rp->dir_option[dir]) &&
	   exit->keyword && 
	   isname(arg, exit->keyword))
	    return dir;

    return -1;
}
