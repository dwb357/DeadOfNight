/*
 * Copr 1994-5 David W. Berry, All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:17 $
*  $Revision: 1.5 $
 */
#ifndef __RINGLOG__
#define __RINGLOG__

#include "config.h"
#if USE_stdlib
#include <stdlib.h>
#endif

typedef struct 
{
  size_t        size;
  int		next;
  char*		lines;
} ring_log_t;

void		ring_init(void);
ring_log_t*	ring_create(size_t size);
void		ring_log(ring_log_t* log, const char* fmt, ...);
void		rl_dump(ring_log_t* log);

#endif
