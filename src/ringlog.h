#ifndef __RINGLOG__
#define __RINGLOG__

/*
 * Copr 1994-5 David W. Berry, All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.7 $
 */

#include "config.h"
#if USE_stdlib
#include <cstdlib>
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
