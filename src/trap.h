/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:41 $
*  $Revision: 1.3.2.1 $
*/

#ifndef TRAP_H
#define TRAP_H

#define TRAP_EFFECT_TYPE   0
#define TRAP_DAM_TYPE      1
#define TRAP_LEVEL         2
#define TRAP_CHARGES       3

/*
   trap damage types...
*/

#define TRAP_DAM_SLEEP     -3
#define TRAP_DAM_TELEPORT  -2
#define TRAP_DAM_FIRE      SPELL_FIREBALL
#define TRAP_DAM_COLD      SPELL_FROST_BREATH
#define TRAP_DAM_ACID      SPELL_ACID_BLAST
#define TRAP_DAM_ENERGY    SPELL_ELECTROCUTE
#define TRAP_DAM_BLUNT     TYPE_BLUDGEON
#define TRAP_DAM_PIERCE    TYPE_PIERCE
#define TRAP_DAM_SLASH     TYPE_SLASH

#define TRAP_EFF_MOVE      1  /* trigger on movement    */
#define TRAP_EFF_OBJECT    2  /* trigger on get or put  */
#define TRAP_EFF_ROOM      4  /* affect all in froom    */
#define TRAP_EFF_NORTH     8  /*  movement in this dir  */
#define TRAP_EFF_EAST     16
#define TRAP_EFF_SOUTH    32
#define TRAP_EFF_WEST     64
#define TRAP_EFF_UP      128
#define TRAP_EFF_DOWN    256

#define GET_TRAP_LEV(obj) (obj)->value[TRAP_LEVEL]
#define GET_TRAP_EFF(obj) (obj)->value[TRAP_EFFECT_TYPE]
#define GET_TRAP_CHARGES(obj) (obj)->value[TRAP_CHARGES]
#define GET_TRAP_DAM_TYPE(obj) (obj)->value[TRAP_DAM_TYPE]


void do_death_trap(struct char_data* v);
int CheckForMoveTrap(struct char_data *ch, int dir);
int CheckForGetTrap(struct char_data *ch, struct obj_data *i);
int CheckForAnyTrap(struct char_data *ch, struct obj_data *i);
void FindTrapDamage( struct char_data *v, struct obj_data *i);
void TrapDamage(struct char_data *v,int damtype, int amnt, struct obj_data *t);
void TrapDam(struct char_data *v, int damtype, int amnt, struct obj_data *t);
void TrapTeleport(struct char_data *v);
void TrapSleep(struct char_data *v);
void InformMess( struct char_data *v);

#endif
