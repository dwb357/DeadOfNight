#ifndef SIGNALS_H
#define SIGNALS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/03/05 06:56:12 $
*  $Revision: 1.5 $
*/

typedef void Sigfunc(int);

void signal_setup(void);
void panic_save(int signo) __attribute__ ((noreturn));

#endif
