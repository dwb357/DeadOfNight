#ifndef SIGNALS_H
#define SIGNALS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1998/12/12 23:39:47 $
*  $Revision: 1.4 $
*/

typedef void Sigfunc(int);

void signal_setup(void);
void panic_save(int signo) __attribute__ ((noreturn));

#endif
