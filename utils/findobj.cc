/*
 * Copr 1994. David W. Berry, All Rights Reserved
 */
#include "system.h"

#include <stdio.h>
#include <time.h>
#ifdef HAVE_GETOPT_H
#include <getopt.h>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <ctype.h>
#include <stdlib.h>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "utils.h"
#include "util_str.h"

#include "libdb.h"

int		rnum;
sstring_t	name;
bool		show_long;

void WhereDirectory(void);
void search_object(char_data* ch, const GDLIST& obj);
void search_object(char_data* ch, const obj_data* obj);
void search_player(char_data* ch);
void Usage(const char* name) __attribute__((noreturn));

int main(int argc, char** argv)
{
    int opt;

    while((opt = getopt(argc, argv, DBARGS "l")) != EOF)
    {
	switch(opt)
	{
	case 'l':
	    show_long = !show_long;
	    break;
	default:
	    if(db_arg(opt))
		continue;
	case '?':
	    Usage(argv[0]);
	    break;
	}
    }

    db_boot_objects();
  
    if(isdigit(*argv[optind]))
    {
	if((rnum = real_object(atoi(argv[optind]))) < 0)
	{
	    fprintf(stderr, "No such object: %s\n", argv[optind]);
	    exit(1);
	}
    }
    else
    {
	name = argv[optind];
	name.make_lower();
    }

    WhereDirectory();
}

void Usage(const char* name_in)
{
    fprintf(stderr, "usage: %s [-l <lib_dir>] [-d <directory>] <obj_spec>\n",
	    name_in);
    exit(1);
}

void WhereDirectory(void)
{
    PlayerDir*		dir;
    char_data*	ch;

    if(!(dir = db_open_players()))
	return;

    while(0 != (ch = ReadPlayer(dir)))
    {
	search_player(ch);
	delete ch;
    }

    ClosePlayers(dir);
}

void search_player(char_data* ch)
{
    obj_data*	obj;
    int			i;
  
    search_object(ch, ch->carrying);

    for(i = 0 ; i < MAX_WEAR ; ++i)
    {
	if(0 != (obj = FindObject(ch->equipment[i])))
	    search_object(ch, obj);
    }
}

void search_object(char_data* ch, const GDLIST& obj)
{
    GDLIST::const_iterator	it;

    for(it = obj.begin() ; it != obj.end() ; ++it)
	search_object(ch, FindObject(*it));
}

void search_object(char_data* ch, const obj_data* obj)
{
    if(name ?
       string::npos != obj->name.lower().find(name) :
       obj->item_number == rnum)
    {
	printf("%-20.20s %-5.5ld %s\n",
	       ch->name.c_str(),
	       obj->item_number,
	       obj->name.c_str());

	if(show_long)
	{
	    printf("%s", obj->description.c_str());
	    fflush(stdout);
	}
    }

    search_object(ch, obj->contains);
}
