#ifndef FIND_H
#define FIND_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
*  $Author: dwb $
*  $Date: 2002/11/09 06:56:01 $
*  $Revision: 1.16 $
*/


#include "structs.h"

/* objects */
obj_data *get_obj_in_list(const char *name, const GDLIST& list);
obj_data *get_obj_in_list_num(int num, const GDLIST& list);
obj_data *get_obj(const char *name);
obj_data *get_obj_by_room(const room_data *room, const char *name);
obj_data *get_obj_by_obj(const obj_data *obj, const char *name);

/* ******* characters ********* */

char_data *get_char_room(const char *name, int room);
char_data *get_char_num(int nr);
char_data *get_char(const char *name);
char_data *get_char_not_wizinvis(const char *name);
char_data *get_char_room_not_wizinvis(const char *name, int room);
char_data *get_char_by_room(const room_data *room, const char *name);
char_data *get_char_by_obj(const obj_data *obj, const char *name);

/* find if character can see */
typedef bool (*game_test_func)(const char_data*, const game_data* blah);
inline bool true_gt_func(const char_data* in1, const game_data* in2) {
    return true;
}
char_data *get_char_room_vis(char_data *ch, const char *name, game_test_func test = &true_gt_func);
char_data *get_char_vis_world(char_data *ch, const char *name, int *count, game_test_func test = &true_gt_func);
char_data *get_char_vis(char_data *ch, const char *name, game_test_func test = &true_gt_func);
obj_data *get_obj_in_list_vis(const char_data *ch, const char *name, const GDLIST& list, game_test_func test = &true_gt_func);
obj_data *get_obj_vis(const char_data *ch, const char *name, game_test_func test = &true_gt_func);
obj_data *get_obj_vis_world(const char_data *ch, const char *name, int *count, game_test_func test = &true_gt_func);
obj_data *get_obj_in_equip_vis(const char_data* ch, const char* name, game_test_func test = &true_gt_func);
obj_data* get_obj_vis_accessible(const char_data* ch, const char* name, game_test_func test = &true_gt_func);
obj_data *get_obj_equip(const char_data *ch, const char *name, game_test_func test = &true_gt_func);
room_data *get_room_vis_world(const char_data *ch, const char *name,
			      int *count, game_test_func test);

/* players only */
char_data* get_player(char_data* ch, const char* name);
char_data* get_player_vis(char_data* ch, const char* name);

/* rooms */
room_data *get_room(const char *name);

int find_exit(const char_data* ch, const char* name);

/* Generic Find */

int generic_find(const char *arg, int bitvector, char_data *ch, char_data **tar_ch,
                 obj_data **tar_obj);

#define FIND_CHAR_ROOM     1
#define FIND_CHAR_WORLD    2
#define FIND_OBJ_INV       4
#define FIND_OBJ_ROOM      8
#define FIND_OBJ_WORLD    16
#define FIND_OBJ_EQUIP    32

#endif /* FIND_H */
