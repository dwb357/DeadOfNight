#ifndef __RINGLOG__
#define __RINGLOG__

/*
 * Copr 1994-5 David W. Berry, All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/20 22:20:26 $
*  $Revision: 1.10 $
 */

#if USE_stdlib
#include <cstdlib>
#endif

class ring_log_t {
public:
    size_t        size;
    int		next;
    char*		lines;
};

void		ring_init(void);
ring_log_t*	ring_create(size_t size);
void		ring_log(ring_log_t* log, const char* fmt, ...);
void		rl_dump(ring_log_t* log);

#endif
