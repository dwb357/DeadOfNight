#ifndef BLOCK_H
#define BLOCK_H

#ifndef OCCUR_H
#include "occur.h"
#endif

/*
*  $Author: dwb $
*  $Date: 1997/06/24 00:48:04 $
*  $Revision: 1.5.6.1 $
*/

typedef int (*block_proc)(struct char_data *c, struct char_data *v);
typedef int (*spec_proc)(struct char_data *ch, int cmd, char *arg);

struct block_data {
  int mob_vnum;          /* the vnum of the blocking mob */
  int room;              /* the room where the mob does his blocking */
  int blocked_direction; /* the direction the mob is blocknig */
  block_proc b_proc;     /* the blocking proc that says who can pass and who can't */
};

#endif

