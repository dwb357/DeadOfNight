#ifndef __EVENTS__
#define __EVENTS__

/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/10 01:29:57 $
*  $Revision: 1.25 $
 */

#include "util_mem.h"
#include <deque>
#include <cstdarg>

#include "values.h"


class event_t {
public:
    // generic constructor/destructor
    event_t(const event_t& src);
    event_t(const char* tag, ...) __attribute__((format (printf,2,3)));
    virtual	~event_t(void);

    // add/remove this event to/from the queue
    virtual void	queue(long when, bool pulse = true);
    virtual void	cancel(void);
    virtual void	kill_me();
    bool        live(bool iLive) {
        return mLive = iLive;
    }

    bool        live(void) {
        return mLive;
    }
    EVENTDATA EventIdent() const{
        return mEventIdent;
    }
    static long currentMax;
    static map<EVENTDATA, event_t*> event_hash;
    static event_t* FindEvent(EVENTDATA in) {
         if (in==0) return NULL;
         map<EVENTDATA, event_t*>::iterator temp = event_hash.find(in);
         if (temp!=event_hash.end())
             return (*temp).second;
         else
             return NULL;
    }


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
        return m_tag.c_str();
    }
    void	tag(const char* fmt, va_list args) __attribute__((format (printf,2,0)));
    void	tag(const char* tag, ...) __attribute__((format (printf,2,3)));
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
    static void	process_all(long when, bool pulse = true);

protected:
    bool	m_abort;	// flag we should go away asap

public:
    typedef deque<EVENTDATA, collectable>	event_queue_t;

private:
    sstring_t		m_tag;	// ascii description of the event
    long		m_when;	// virtual or real time we should fire
    bool		m_pulse;// TRUE = fire in virtual time
    event_queue_t*	m_queue;
    bool		mLive;
    EVENTDATA		mEventIdent;
};

template<class T>
T* FindTypedEvent(EVENTDATA id, T*& eve) {
    event_t* temp = event_t::FindEvent(id);
    eve=dynamic_cast<T*>(temp);
    return eve;
}

int	next_pulse(int delta);

#endif
