/*
 * Copr 1994-5 David W. Berry, All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:36 $
*  $Revision: 1.4.2.1 $
 */
#ifndef __RINGLOG__
#define __RINGLOG__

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
