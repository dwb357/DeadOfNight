/*
 * Copr. 1993-8 David W. Berry -- All Rights Reserved
*
*  $Author: sedmonds $
*  $Date: 2002/11/02 18:47:40 $
*  $Revision: 1.28 $
 */

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include "util_mem.h"

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "utils.h"
#include "utility.h"
#include "multiclass.h"
#include "db.h"
#include "recept.h"
#include "util_str.h"
#include "act.h"

#include <list>

/* internal data structures */
class page_t {
public:
    sstring_t		pager;
    sstring_t		pagee;
    sstring_t		message;
};

/* global variables */
typedef list<page_t*, collectable>	pagelist_t;
pagelist_t				gPageList;

/* user interface prototypes */
void help_page(char_data* to);
void list_pages(char_data* to, int byCommand);
void cancel_page(char_data* from, const char* to);
void answer_page(char_data* to, const char* from);
void add_page(char_data* from, const char* to, const char* message);
void all_pages(char_data* from);

/* real work prototypes */
void insert_page(page_t* page);
void remove_page(page_t* page);
page_t* find_page(const sstring_t& pager, const sstring_t& pagee);
page_t* create_page(const sstring_t& pager, const sstring_t& pagee, const char* message);
void delete_page(page_t* page);

void init_pages(void) {}

void kill_pages(void) {
    while(!gPageList.empty()) {
        delete_page(gPageList.back());
        gPageList.pop_back();
    }
}

/* basic command interface, just switch into one of the routines to
   do the real work */
void do_page(COMMAND_ARGS) {
    char who[MAX_STRING_LENGTH];

    if(!IS_PC(ch)) {
        send_to_char("What would a mob care about messages...\n\r", ch);
        return;
    }

    argument = one_argument(argument, who);

    while(argument && isspace(*argument))
        argument++;

    if(!*argument)
        argument = NULL;

    if(!*who || !str_cmp(who, "help"))	/* no argument, tell them what's up */
        help_page(ch);
    else if(!str_cmp(who, "list"))	/* find out who's paging you */
        list_pages(ch, 1);
    else if(!str_cmp(who, "cancel"))	/* cancel a page you made */
        cancel_page(ch, argument);
    else if(!str_cmp(who, "answer"))	/* answer a page to you, really */
        answer_page(ch, argument);		/* really just cancels it */
    else if(!str_cmp(who, "all"))
        all_pages(ch);
    else				/* otherwise it's a new page */
        add_page(ch, who, argument);
}

void help_page(char_data* to) {
    send_to_char("page help - get this message\n\r", to);
    send_to_char("page any <message> - send a message to any god\n\r", to);
    send_to_char("page <god> <message> - send a message to a specific god\n\r",
                 to);
    send_to_char("page cancel <to> - cancel a message you sent\n\r", to);
    if(IS_GOD(to))
        send_to_char("page answer <from> - cancel a message to you\n\r", to);
    send_to_char("  omitting <to> or <from> will cancel the oldest page\n\r",
                 to);
    if(IS_GOD(to))
        send_to_char("page list - show messages waiting for you\n\r", to);
    if(GET_TRUST(to) >= TRUST_IMP)
        send_to_char("page all - show all messages in the system\n\r", to);
}

void cancel_page(char_data* from, const char* to) {
    page_t*	page;
    sstring_t	tok;

    if(to)
        tok = to;

    if(!(page = find_page(real_character(from)->name.lower(), tok.lower()))) {
        send_to_char("No appropriate pages.\n\r", from);
    } else {
        remove_page(page);
        delete_page(page);
    }
}

static int show_a_page(char_data* ch, page_t* page, const sstring_t& name, int found) {
    if(!page->pagee || !name || page->pagee == name) {
        print_ch(ch, "%2d %-20s %s\n\r",
                 found,
                 page->pager.c_str(),
                 page->pagee ? page->pagee.c_str() : "any");
        print_ch(ch, "%s\n\r", page->message.c_str());
        return 1;
    }

    return 0;
}

void list_pages(char_data* to, int byCommand) {
    int found;
    pagelist_t::iterator it;
    sstring_t	name;

    if(to)
        name = to->name.lower();

    if(!IS_GOD(to)) {
        send_to_char("No messages for mortals...\n\r", to);
        return;
    }

    for(found = 0, it = gPageList.begin() ; it != gPageList.end() ; ++it)
        found += show_a_page(to, *it, name, found);

    if(!found && byCommand)
        send_to_char("Nobody loves you!\n\r", to);
}

void answer_page(char_data* to, const char* from) {
    page_t*	page;
    sstring_t	tok;

    if(from)
        tok = from;

    if(!(page = find_page(tok, real_character(to)->name.lower()))) {
        send_to_char("No appropriate pages.\n\r", to);
    } else {
        remove_page(page);
        delete_page(page);
    }
}

void add_page(char_data* from, const char* to, const char* message) {
    int	found;
    char_data* play = 0;
    char_data* tmp_ch;
    descriptor_data* desc;
    char msg[MAX_STRING_LENGTH];
    page_t* page;
    sstring_t	tok;
    sstring_t	sender(real_character(from)->name.lower());

    if(!message)
        message = "no message";

    if(str_cmp(to, "any"))
    {
        tok = to;
	tok.make_lower();
    }

    if(find_page(sender, tok)) {
        send_to_char("You already have a page waiting for that person.\n\r", from);
        return;
    }

    if(!tok) {
        snprintf(msg, sizeof(msg), "Page: %s any %s", sender.c_str(), message);
        WriteToImmort(msg, 0);
    } else {
        /* check for an active player first */
        EACH_DESCRIPTOR(desc) {
            char_data* tmp_char = FindChar(desc->character);
            if((play = tmp_char) && tok == real_character(play)->name)
                break;
            play = 0;
        }
        END;

        /* found an active player, see if they're a god... */
        if(play) {
            if(!IS_GOD(play)) {
                send_to_char("No pages for mortals...\n\r", from);
                return;
            } else {
                print_ch(play, "[Page: %s %s %s]\n\r",
                         sender.c_str(), tok.c_str(), message);
            }
        } else if((tmp_ch = LoadChar(0, to, READ_PLAYER)) != 0) {
            found = IS_GOD(tmp_ch);
            delete tmp_ch;
            if(!found) {
                send_to_char("No pages for mortals\n\r", from);
                return;
            }
        } else {
            /* didn't find an active player, make sure they exist
               at all... */
            send_to_char("No such player\n\r", from);
            return;
        }
    }

    page = create_page(sender, tok, message);
    insert_page(page);

    send_to_char(
        "Your message will be answered in the order it was received\n\r", from);
}

void all_pages(char_data* ch) {
    pagelist_t::iterator it;
    int found;
    sstring_t	name;

    if(GET_TRUST(ch) < TRUST_IMP) {

        send_to_char("Only imps are allowed to be nosy\n\r", ch);
        return;
    }

    for(found = 0, it = gPageList.begin() ; it != gPageList.end() ; ++it)
        found += show_a_page(ch, *it, name, found);

    send_to_char("OK\n\r", ch);
}

void insert_page(page_t* page) {
    gPageList.push_back(page);
}

void remove_page(page_t* page) {
    pagelist_t::iterator it;

    for(it = gPageList.begin() ; it != gPageList.end() ; ++it)
        if(*it == page) {
            gPageList.erase(it);
            break;
        }
}

page_t* find_page(const sstring_t& pager, const sstring_t& pagee) {
    pagelist_t::iterator it;

    for(it = gPageList.begin() ; it != gPageList.end() ; ++it) {
        page_t* page = *it;
        if ((!pager || !page->pager || page->pager == pager) &&
	    (!pagee || !page->pagee || page->pagee == pagee))
            return page;
    }

    return 0;
}

page_t* create_page(const sstring_t& pager, const sstring_t& pagee, const char* message) {
    page_t* page;

    page = new page_t;

    page->pager = pager;
    page->pagee = pagee;

    if(message && *message) {
        char buf[MAX_STRING_LENGTH];
        snprintf(buf, sizeof(buf),  "    %s", message);
        page->message = buf;
    } else
        page->message = "    No Message...";

    return page;
}

void delete_page(page_t* page) {
    delete page;
}
