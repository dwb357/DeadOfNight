/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*  $Author: dwb $
*  $Date: 1999/03/05 06:56:07 $
*  $Revision: 1.7 $
*/

/* objects */
obj_data *get_obj_in_list(char *name, obj_list& list);
obj_data *get_obj_in_list_num(int num, obj_list& list);
obj_data *get_obj(char *name);
obj_data *get_obj_by_room(room_data *room, char *name);
obj_data *get_obj_by_obj(obj_data *obj, char *name);

/* ******* characters ********* */

char_data *get_char_room(char *name, int room);
char_data *get_char_num(int nr);
char_data *get_char(char *name);
char_data *get_char_not_wizinvis(char *name);
char_data *get_char_room_not_wizinvis(char *name, int room);
char_data *get_char_by_room(room_data *room, char *name);
char_data *get_char_by_obj(obj_data *obj, char *name);

/* find if character can see */
char_data *get_char_room_vis(char_data *ch, char *name);
char_data *get_char_vis_world(char_data *ch, char *name, int *count);
char_data *get_char_vis(char_data *ch, char *name);
obj_data *get_obj_in_list_vis(char_data *ch, char *name, obj_list& list);
obj_data *get_obj_vis(char_data *ch, char *name);
obj_data *get_obj_vis_world(char_data *ch, char *name, int *count);
obj_data *get_obj_in_equip_vis(char_data* ch, char* name);
obj_data* get_obj_vis_accessible(char_data* ch, char* name);
obj_data *get_obj_equip(char_data *ch, char *name);

/* players only */
char_data* get_player(char_data* ch, const char* name);
char_data* get_player_vis(char_data* ch, const char* name);

/* rooms */
room_data *get_room(char *name);

int find_exit(char_data* ch, char* name);

/* Generic Find */

int generic_find(char *arg, int bitvector, char_data *ch, char_data **tar_ch,
		 obj_data **tar_obj);

#define FIND_CHAR_ROOM     1
#define FIND_CHAR_WORLD    2
#define FIND_OBJ_INV       4
#define FIND_OBJ_ROOM      8
#define FIND_OBJ_WORLD    16
#define FIND_OBJ_EQUIP    32

