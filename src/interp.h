#ifndef INTERPRETER_H
#define INTERPRETER_H

/* ************************************************************************
*  file: Interpreter.h , Command interpreter module.      Part of DIKUMUD *
*  Usage: Procedures interpreting user command                            *
*
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2000/07/30 22:55:41 $
*  $Revision: 1.13 $
************************************************************************* */

#include "structs.h"

void command_interpreter(struct char_data *ch, char *argument, int expand);
void argument_interpreter(const char *argument, char *first_arg, char *second_arg);
void set_connected(descriptor_data* d, int state);
void nanny(struct descriptor_data *d, const char *arg);
int special(struct char_data *ch, int cmd, char *arg);
int parse_name(const char* arg, char* name);

extern int WizLock;
extern int MAX_EXP_REIMB;
extern int CHAOS;
extern int PAWN_SHOP;
extern int DISASTER;
extern int DISASTERNUM;
extern int START_LEVEL;
extern int START_GOLD;
extern int AUTH_PLAYER;
extern int connected;

#endif

