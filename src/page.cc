/*
 * Copr. 1993-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/12/15 22:13:44 $
*  $Revision: 1.15 $
 */

#include <stdio.h>
#include <ctype.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include "util_mem.h"

#include "config.h"
#include "structs.h"
#include "comm.h"
#include "utility.h"
#include "multiclass.h"
#include "db.h"
#include "recept.h"
#include "util_str.h"
#include "utils.h"

#include <list>

/* internal data structures */
struct page_t
{
    sstring_t*		pager;
    sstring_t*		pagee;
    char*		message;
};

/* global variables */
typedef list<page_t*, collectable>	pagelist_t;
pagelist_t				gPageList;

/* user interface prototypes */
void help_page(char_data* to);
void list_pages(char_data* to, int byCommand);
void cancel_page(char_data* from, char* to);
void answer_page(char_data* to, char* from);
void add_page(char_data* from, char* to, char* message);
void all_pages(char_data* from);

/* real work prototypes */
void insert_page(page_t* page);
void remove_page(page_t* page);
page_t* find_page(sstring_t* pager, sstring_t* pagee);
page_t* create_page(sstring_t* pager, sstring_t* pagee, char* message);
void delete_page(page_t* page);

void init_pages(void)
{
}

void kill_pages(void)
{
    while(!gPageList.empty())
    {
	delete_page(gPageList.back());
	gPageList.pop_back();
    }
}

/* basic command interface, just switch into one of the routines to
   do the real work */
void do_page(char_data *ch, char *arg, int cmd)
{
    char who[MAX_STRING_LENGTH];

    if(!IS_PC(ch))
    {
      send_to_char("What would a mob care about messages...\n\r", ch);
      return;
    }
    
    arg = one_argument(arg, who);

    while(arg && isspace(*arg))
	arg++;

    if(!*arg)
	arg = NULL;
    
    if(!*who || !str_cmp(who, "help"))	/* no argument, tell them what's up */
	help_page(ch);
    else if(!str_cmp(who, "list"))	/* find out who's paging you */
	list_pages(ch, 1);
    else if(!str_cmp(who, "cancel"))	/* cancel a page you made */
	cancel_page(ch, arg);
    else if(!str_cmp(who, "answer"))	/* answer a page to you, really */
	answer_page(ch, arg);		/* really just cancels it */
    else if(!str_cmp(who, "all"))
	all_pages(ch);
    else				/* otherwise it's a new page */
	add_page(ch, who, arg);
}

void help_page(char_data* to)
{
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

void cancel_page(char_data* from, char* to)
{
    page_t*	page;
    sstring_t*		tok = to ? ss_make(to) : 0;
    
    if(!(page = find_page(real_character(from)->name, tok)))
    {
	send_to_char("No appropriate pages.\n\r", from);
    }
    else
    {
	remove_page(page);
	delete_page(page);
    }

    ss_free(tok);
}

static int show_a_page(char_data* ch, page_t* page, sstring_t* name, int found)
{
    if(!page->pagee || !name || ss_match(page->pagee, name, 1))
    {
	print_ch(ch, "%2d %-20s %s\n\r", found,
		 ss_data(page->pager),
		 page->pagee ? ss_data(page->pagee) : "any");
	print_ch(ch, "%s\n\r", page->message);
	return 1;
    }

    return 0;
}

void list_pages(char_data* to, int byCommand)
{
    int found;
    pagelist_t::iterator it;

    if(!IS_GOD(to))
    {
	send_to_char("No messages for mortals...\n\r", to);
	return;
    }

    for(found = 0, it = gPageList.begin() ; it != gPageList.end() ; ++it)
	found += show_a_page(to, *it, to ? to->name : 0, found);
    
    if(!found && byCommand)
	send_to_char("Nobody loves you!\n\r", to);
}

void answer_page(char_data* to, char* from)
{
    page_t*	page;
    sstring_t*	tok = from ? ss_make(from) : 0;
    
    if(!(page = find_page(tok, real_character(to)->name)))
    {
	send_to_char("No appropriate pages.\n\r", to);
    }
    else
    {
	remove_page(page);
	delete_page(page);
    }

    ss_free(tok);
}

void add_page(char_data* from, char* to, char* message)
{
    int	found;
    char_data* play = 0;
    char_data* tmp_ch;
    descriptor_data* desc;
    char msg[MAX_STRING_LENGTH];
    page_t* page;
    sstring_t*	tok = ss_make(to);
    sstring_t*	sender = real_character(from)->name;

    if(!message)
	message = "no message";
    
    if(find_page(sender, tok))
    {
	send_to_char("You already have a page waiting for that person.\n\r", from);
	goto done;
    }

    if(!str_cmp(to, "any"))
    {
	sprintf(msg, "Page: %s %s %s",
		ss_data(sender),
		ss_data(tok), message);
	WriteToImmort(msg, 0);
	to = 0;
	ss_free(tok);
	tok = 0;
    }
    else
    {
	/* check for an active player first */
	EACH_DESCRIPTOR(desc)
	{
	    if((play = desc->character) && 
	       ss_match(tok, real_character(play)->name, 1))
		break;
	    play = 0;
	}
	END;

	/* found an active player, see if they're a god... */
	if(play)
	{
	    if(!IS_GOD(play))
	    {
		send_to_char("No pages for mortals...\n\r", from);
		goto done;
	    }
	    else
	    {
		print_ch(play, "[Page: %s %s %s]\n\r",
			ss_data(sender), ss_data(tok), message);
	    }
	}
	else if((tmp_ch = LoadChar(0, to, READ_PLAYER)) != 0)
	{
	    found = IS_GOD(tmp_ch);
	    delete tmp_ch;
	    if(!found)
	    {
		send_to_char("No pages for mortals\n\r", from);
		goto done;
	    }
	}
	else
	{
	    /* didn't find an active player, make sure they exist
	       at all... */
	    send_to_char("No such player\n\r", from);
	    goto done;
	}
    }

    page = create_page(sender, tok, message);
    insert_page(page);

    send_to_char(
 "Your message will be answered in the order it was received\n\r", from);

 done:
    ss_free(tok);
}

void all_pages(char_data* ch)
{
    pagelist_t::iterator it;
    int found;
    
    if(GET_TRUST(ch) < TRUST_IMP)
    {

	send_to_char("Only imps are allowed to be nosy\n\r", ch);
	return;
    }

    for(found = 0, it = gPageList.begin() ; it != gPageList.end() ; ++it)
	found += show_a_page(ch, *it, 0, found);

    send_to_char("OK\n\r", ch);
}

void insert_page(page_t* page)
{
    gPageList.push_back(page);
}

void remove_page(page_t* page)
{
    pagelist_t::iterator it;

    for(it = gPageList.begin() ; it != gPageList.end() ; ++it)
	if(*it == page)
	{
	    gPageList.erase(it);
	    break;
	}
}

page_t* find_page(sstring_t* pager, sstring_t* pagee)
{
    pagelist_t::iterator it;

    for(it = gPageList.begin() ; it != gPageList.end() ; ++it)
    {
	page_t* page = *it;
	if ((!pager || !page->pager || ss_match(page->pager, pager, 1)) &&
	    (!pagee || !page->pagee || ss_match(page->pagee, pagee, 1)))
	    return page;
    }

    return 0;
}

page_t* create_page(sstring_t* pager, sstring_t* pagee, char* message)
{
    page_t* page;
    
    CREATE(page, page_t, 1);

    page->pager = ss_share(pager);
    page->pagee = ss_share(pagee);

    if(message && *message)
    {
	char buf[MAX_STRING_LENGTH];
	sprintf(buf, "    %s", message);
	page->message = str_dup(buf);
    }
    else
	page->message = str_dup("    No Message...");

    return page;
}

void delete_page(page_t* page)
{
    if(page->pager)	ss_free(page->pager);
    if(page->pagee)	ss_free(page->pagee);
    if(page->message)	FREE(page->message);
    FREE(page);
}
