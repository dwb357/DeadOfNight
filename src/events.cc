/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/09 16:38:38 $
*  $Revision: 1.43 $
 */

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#include <cstdarg>

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "events.h"
#include "comm.h"
#include "utility.h"
#include "util_str.h"
#include "ringlog.h"
#include "util_mem.h"
#include "find.h"
#include "sblock.h"
#include "act.h"

/* global variables */
static event_t::event_queue_t*	real_events;
static event_t::event_queue_t*	pulse_events;
static int			pulse_hash;

game_list<event_t*>		delete_event_list;
long event_t::currentMax = 1;
map<EVENTDATA, event_t*> event_t::event_hash;

/* external static routines */
void event_t::init(void) {
    pulse_hash = PULSE_PER_MUD_HOUR * 4;

    real_events = new event_queue_t;
    pulse_events = new event_queue_t[pulse_hash];
}

void event_t::kill(void) {
    delete[] pulse_events;
    delete   real_events;
}

event_t::event_t(const char* t, ...) {
    va_list	args;

    event_hash.insert(pair<long,event_t*>(currentMax,this));
    mEventIdent=currentMax;
    currentMax++;
    mLive = true;

    m_when = 0;
    m_pulse = true;
    m_queue = 0;
    m_tag = "";
    m_abort = false;

    va_start(args, t);
    tag(t, args);
    va_end(args);
}

event_t::event_t(const event_t& src) {
    event_hash.insert(pair<long,event_t*>(currentMax,this));
    mEventIdent=currentMax;
    currentMax++;
    mLive = true;

    m_when = src.m_when;
    m_pulse = src.m_pulse;
    m_queue = 0;
    m_abort=src.m_abort;
   
    m_tag = src.m_tag;
}

event_t::~event_t(void) {
    cancel();
    event_hash.erase(mEventIdent);
    if (!mLive)
        delete_event_list.erase(this);
}

void event_t::kill_me() {
    if (mLive) {
        mLive=false;
        delete_event_list.push_back(this);
    }
}

void event_t::process_all(long when, bool pulse_in) {
    event_queue_t*	list;
    char buf[256];

    if(pulse_in)
        list = &pulse_events[when % pulse_hash];
    else
        list = real_events;

    while(!list->empty()) {
        event_t*	event;
        FindTypedEvent(*list->begin(), event);

        if(!event) {
            log("Freed event still in queue.");
            list->pop_front();
            continue;
        }

        if(event->m_when > when)
            break;

        event->describe(buf,sizeof(buf));
        ring_log(NULL,"processing event - %s\n",buf);

        list->pop_front();
        event->m_queue = 0;
        event->handle(when);

        ring_log(NULL,"processed event - %s\n", buf);
    }
}

void event_t::handle(int pulse_in) {
    if(m_abort)
        delete this;
    else
        process(pulse_in);
}

void event_t::queue(long when_in, bool pulse_in) {
    cancel();

    event_queue_t*	list;

    if(m_abort) {
        pulse_in = true;
        when_in = next_pulse(1);
    }

    if(pulse_in)
        list = &pulse_events[when_in % pulse_hash];
    else
        list = real_events;

    event_queue_t::iterator i;
    event_t* temp;
    if(list->end() == list->begin())
        list->push_back(EventIdent());
    else if(FindTypedEvent(list->end()[-1],temp) && temp && temp->m_when <= when_in)
        list->push_back(EventIdent());
    else {
        for(i = list->begin() ; i != list->end() ; ++i) {
            FindTypedEvent(*i,temp);
            if(temp && temp->m_when > when_in)
                break;
        }
        list->insert(i, this->EventIdent());
    }

    m_queue = list;
    m_pulse = pulse_in;
    m_when = when_in;
}

void event_t::cancel(void) {
    if(m_queue) {
        event_queue_t::iterator it = find(m_queue->begin(),
                                          m_queue->end(),
                                          this->EventIdent());

        if(it != m_queue->end())
            m_queue->erase(it);

        m_queue = 0;
    }
}

void event_t::describe(char* buf, int max) const {
    snprintf(buf, max, "%08lx %10.10ld %s",
             reinterpret_cast<long>(this), m_when,
	     m_tag ? m_tag.c_str() : "no tag");
}

void event_t::tag(const char* fmt, ...) {
    va_list	args;

    va_start(args, fmt);
    tag(fmt, args);
    va_end(args);
}

void event_t::tag(const char* fmt, va_list args) {
    char	buf[128];

    vsnprintf(buf, sizeof(buf), fmt, args);

    m_tag = buf;
}

void do_events(COMMAND_ARGS) {
    int i;
    char	type[256];
    char	mask[256];
    char	line[256];
    int		mask_len;
    string_block sb;

    argument = one_argument(argument, type);
    argument = one_argument(argument, mask);
    mask_len = strlen(mask);

    if(is_abbrev(type, "pulse")) {
        print_ch(ch, "Pulse Events: (%d)\n\r", pulse);

        for(i = 0 ; i < pulse_hash ; ++i) {
            event_t::event_queue_t* list = &pulse_events[i];
            event_t::event_queue_t::iterator it;
            for(it = list->begin() ; it != list->end() ; it++) {
                event_t*	ev;
                FindTypedEvent(*it,ev);
                if(ev && !strncmp(ev->tag(), mask, mask_len)) {
                    ev->describe(line, sizeof(line));
                    sb.append(line);
		    sb.append("\n\r");
                }
            }
        }

        sb.page_string(ch);
    } else if(is_abbrev(type, "real")) {
        event_t::event_queue_t::iterator it;

        print_ch(ch, "Real Events:\n\r");

        for(it = real_events->begin() ; it < real_events->end() ; it++) {
            event_t*	ev;
            FindTypedEvent(*it,ev);
            if(ev && !strncmp(ev->tag(), mask, mask_len)) {
                ev->describe(line, sizeof(line));
                sb.append(line);
		sb.append("\n\r");
            }
        }

        sb.page_string(ch);
    } else if(is_abbrev(type, "mob")) {
        char_data*	mob;

        if((mob = get_char_vis(ch, mask)) == NULL) {
            send_to_char("can't find 'em\n\r", ch);
            return;
        }

        print_ch(ch, "Events on %s (now=%d)\n\r", GET_NAME(mob).c_str(), pulse);

        for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i) {
            event_t*	event;

            if((event = FindTypedEvent(mob->timers[i],event)) != NULL) {
                event->describe(line, sizeof(line));
                sb.append(line);
		sb.append("\n\r");
            }
        }

        sb.page_string(ch);
    } else
        send_to_char("events pulse [mask]\n\r", ch);
}

int next_pulse(int delta) {
    while(delta < 0)
        delta += PULSE_PER_MUD_HOUR;

    return pulse + delta;
}
