#ifndef __EVENTS__
#define __EVENTS__

/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/09 14:23:25 $
*  $Revision: 1.18 $
 */

#include "util_mem.h"
#include <deque>
#include <cstdarg>

#include "values.h"

class event_t {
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
    void	abort(void) {
        m_abort = true;
    }

    // check to see if we've been aborted, if we have let's punt
    virtual void handle(int pulse);

    // actual work routine of the event
    virtual void process(int pulse) = 0;

    // return a string describe the event
    void	describe(char* buf, int max) const;

    // generic accessors
    const char*	tag(void) const            {
        return m_tag;
    }
    void	tag(const char* fmt, va_list args);
    void	tag(const char* tag, ...);
    long	when(void) const	   {
        return m_when;
    }
    bool	pulse(void) const	   {
        return m_pulse;
    }
    bool	queued(void) const	   {
        return m_queue != 0;
    }

    // static functions to initialize the lists, process event queues
    static void	init(void);
    static void	kill(void);
    static void	process_all(long when, bool pulse = TRUE);

protected:
    bool	m_abort;	// flag we should go away asap

public:
    typedef deque<event_t*, collectable>	event_queue_t;

private:
    char*		m_tag;	// ascii description of the event
    long		m_when;	// virtual or real time we should fire
    bool		m_pulse;// TRUE = fire in virtual time
    event_queue_t*	m_queue;
};

int	next_pulse(int delta);

#endif
