/*
 * Copr 1994. David W. Berry, All Rights Reserved
 */
#include "config.h"

#include <stdio.h>
#include <time.h>
#include <getopt.h>

#include "structs.h"
#include "db.h"
#include "utils.h"
#include "recept.h"
#include "libdb.h"

void EquipPlayer(char* name);
void Usage(const char* name);
void equip(struct char_data* ch);
void show_equip(struct obj_data* obj, int indent);

bool	show_loader = FALSE;

int main(int argc, char** argv)
{
    int opt;
    extern int optind;
    extern char* optarg;
    
    while((opt = getopt(argc, argv, "l:d:o:fL")) != EOF)
    {
	switch(opt)
	{
	case 'L':
	    show_loader = !show_loader;
	    break;
	    
	default:
	    if(db_arg(opt))
		continue;

	case '?':
	    Usage(argv[0]);
	    break;
	}
    }

    while(optind < argc)
	EquipPlayer(argv[optind++]);
}

void Usage(const char* name)
{
  fprintf(stderr, "usage: %s [-d <directory>] [-f] <name>...\n", name);
  exit(1);
}

void EquipPlayer(char* name)
{
    struct char_data* ch;
    
    if(!(ch = db_load_player(name, READ_PLAYER | READ_OBJECTS)))
	return;

    equip(ch);

    delete ch;
}

void equip(struct char_data* ch)
{
    int		i;

    printf("%s\n", ss_data(ch->name));
    
    for(i = 0 ; i < MAX_WEAR ; ++i)
	show_equip(ch->equipment[i], 0);
    
    show_equip(ch->carrying, 0);
}

void show_equip(struct obj_data* obj, int indent)
{
    static char* spaces =
	"                                                                   ";

    while(obj)
    {
	printf("%.*s%-5d %-40.40s",
	       indent * 2, spaces, obj->item_number, ss_data(obj->name));
	if(show_loader)
	    printf(" %s", ss_data(obj->loader));
	printf("\n");
	show_equip(obj->contains, indent + 1);
	obj = obj->next_content;
    }
}
