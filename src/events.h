/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/08/15 06:08:24 $
*  $Revision: 1.8 $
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
    event_t(const event_t& src);
    event_t(const char* tag, ...);
    virtual	~event_t(void);

    // add/remove this event to/from the queue
    virtual void	queue(long when, bool pulse = TRUE);
    virtual void	cancel(void);

    // abort this event, this routine may wind up getting called while
    // the event is active...
    void	abort(void) { m_abort = true; }

    // check to see if we've been aborted, if we have let's punt
    virtual void handle(int pulse);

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

protected:
    bool	m_abort;	// flag we should go away asap

private:
    char*	m_tag;		// ascii description of the event
    long	m_when;		// virtual or real time we should fire
    bool	m_pulse;	// TRUE = fire in virtual time
    deque<event_t*>* m_queue;	// currently in the queue?
};

int	next_pulse(int delta);

#endif
