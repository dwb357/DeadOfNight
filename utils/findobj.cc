/*
 * Copr 1994. David W. Berry, All Rights Reserved
 */
#include "config.h"

#include <stdio.h>
#include <time.h>
#include <getopt.h>
#include <ctype.h>
#include <stdlib.h>

#include "structs.h"
#include "db.h"
#include "utils.h"
#include "util_str.h"

#include "libdb.h"

int	rnum;
char*	name;

void WhereDirectory(void);
void search_object(struct char_data* ch, struct obj_data* obj);
void search_player(struct char_data* ch);
void Usage(const char* name);

int main(int argc, char** argv)
{
    int opt;
    extern int optind;

    while((opt = getopt(argc, argv, "d:o:l:")) != EOF)
    {
	switch(opt)
	{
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
	name = argv[optind];
  
    WhereDirectory();
}

void Usage(const char* name)
{
    fprintf(stderr, "usage: %s [-l <lib_dir>] [-d <directory>] <obj_spec>\n",
	    name);
    exit(1);
}

void WhereDirectory(void)
{
    PlayerDir*		dir;
    struct char_data*	ch;

    if(!(dir = db_open_players()))
	return;

    while(ch = ReadPlayer(dir, READ_PLAYER|READ_OBJECTS))
    {
	search_player(ch);
	delete ch;
    }

    ClosePlayers(dir);
}

void search_player(struct char_data* ch)
{
    struct obj_data*	obj;
    int			i;
  
    for(obj = ch->carrying ; obj ; obj = obj->next_content)
    {
	search_object(ch, obj);
    }

    for(i = 0 ; i < MAX_WEAR ; ++i)
    {
	if(obj = ch->equipment[i])
	    search_object(ch, obj);
    }
}

void search_object(struct char_data* ch, struct obj_data* obj)
{
    if(name ? isname(name, ss_data(obj->name)) : obj->item_number == rnum)
	printf("%-20.20s %s\n",
	       ss_data(ch->name),
	       ss_data(obj->name));

    for(obj = obj->contains ; obj ; obj = obj->next_content)
	search_object(ch, obj);
}
