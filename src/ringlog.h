#ifndef __RINGLOG__
#define __RINGLOG__

/*
 * Copr 1994-5 David W. Berry, All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/10/12 09:32:51 $
*  $Revision: 1.11 $
 */

#ifdef USE_stdlib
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
void		ring_log(ring_log_t* log, const char* fmt, ...) __attribute__((format (printf,2,3)));
void		rl_dump(ring_log_t* log);

#endif
