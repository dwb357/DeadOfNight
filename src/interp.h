#ifndef INTERPRETER_H
#define INTERPRETER_H

/* ************************************************************************
*  file: Interpreter.h , Command interpreter module.      Part of DIKUMUD *
*  Usage: Procedures interpreting user command                            *
*
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/09 16:38:39 $
*  $Revision: 1.19 $
************************************************************************* */

#include "structs.h"

#include "cmdtab.h"

void command_interpreter(char_data *ch, const char *argument, int expand);
void argument_interpreter(const char *argument, char *first_arg, char *second_arg);
void set_connected(descriptor_data* d, int state);
void nanny(descriptor_data *d, const char *arg);
bool special(char_data* ch, CmdType cmd, const char* arg);
bool parse_name(const char* arg, char* name);

extern int WizLock;
extern int CHAOS;
extern int PAWN_SHOP;
extern int DISASTER;
extern int DISASTERNUM;
extern int START_LEVEL;
extern int START_GOLD;
extern int AUTH_PLAYER;
extern int connected;

#endif

