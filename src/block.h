#ifndef BLOCK_H
#define BLOCK_H

/*
*  $Author: thrytis $
*  $Date: 1995/04/29 08:09:09 $
*  $Revision: 2.30 $
*/

typedef int (*block_proc)(struct char_data *c, struct char_data *v);
typedef int (*spec_proc)(struct char_data *ch, int cmd, char *arg);

struct block_data {
  int mob_vnum;          /* the vnum of the blocking mob */
  int room;              /* the room where the mob does his blocking */
  int blocked_direction; /* the direction the mob is blocknig */
  block_proc b_proc;     /* the blocking proc that says who can pass and who can't */
  spec_proc sp_proc;     /* the spec proc the mob does when not blocking */
};

#endif

