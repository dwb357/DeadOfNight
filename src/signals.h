#ifndef SIGNALS_H
#define SIGNALS_H

/*
*  $Author: egreen $
*  $Date: 1996/05/17 20:34:36 $
*  $Revision: 1.3 $
*/

typedef void Sigfunc(int);

void signal_setup(void);
void panic_save(int signo) __attribute__ ((noreturn));

#endif
