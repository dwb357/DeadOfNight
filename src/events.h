/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1997/09/30 01:33:56 $
*  $Revision: 1.6 $
 */

#ifndef __EVENTS__
#define __EVENTS__

#include "util_mem.h"
#define Allocator debug_allocator
#include <deque>
#include <stdarg.h>

class event_t : public mem_debug
{
public:
    // generic constructor/destructor
    event_t(const char* tag, ...);
    virtual	~event_t(void);

    // add/remove this event to/from the queue
    void	queue(long when, bool pulse = TRUE);
    void	cancel(void);

    // actual work routine of the event
    virtual void process(int pulse) = 0;

    // return a string describe the event
    void	describe(char* buf, int max) const;

    // generic accessors
    const char*	tag(void) const            { return m_tag; }
    void	tag(const char* fmt, va_list args);
    void	tag(const char* tag, ...);
    long	when(void) const	   { return m_when; }
    bool	pulse(void) const	   { return m_pulse; }
    bool	queued(void) const	   { return m_queue != 0; }

    // static functions to initialize the lists, process event queues
    static void	init(void);
    static void	kill(void);
    static void	process_all(long when, bool pulse = TRUE);

private:
    char*	m_tag;		// ascii description of the event
    long	m_when;		// virtual or real time we should fire
    bool	m_pulse;	// TRUE = fire in virtual time
    deque<event_t*>* m_queue;	// currently in the queue?
};

int	next_pulse(int delta);

#endif
