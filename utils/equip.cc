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

#include "structs.h"
#include "config.h"
#include "db.h"
#include "utils.h"
#include "recept.h"
#include "libdb.h"

void EquipAllPlayers(void);
void EquipPlayer(char* name);
void Usage(const char* name);
void equip(char_data* ch);
void show_equip(char_data* ch, const GDLIST& obj, int indent);
void show_equip(char_data* ch, const obj_data* obj, int indent);

bool		show_loader = false;
sstring_t	find_loader;
bool		loader_found = true;

int main(int argc, char** argv)
{
    int opt;
    extern int optind;
    extern char* optarg;
    
    while((opt = getopt(argc, argv, "l:d:o:fLF:")) != EOF)
    {
	switch(opt)
	{
	case 'L':
	    show_loader = !show_loader;
	    break;
	    
	case 'F':
	    find_loader = optarg;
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
    
    if(optind < argc)
	while(optind < argc)
	    EquipPlayer(argv[optind++]);
    else if(find_loader)
	EquipAllPlayers();
    else
	Usage(argv[0]);
}

void Usage(const char* name)
{
  fprintf(stderr, "usage: %s [-d <directory>] [-f] <name>...\n", name);
  exit(1);
}

void EquipAllPlayers(void)
{
    PlayerDir*		dir;
    char_data*	ch;
    
    if(!(dir = db_open_players()))
	return;
    
    while(0 != (ch = ReadPlayer(dir, READ_PLAYER | READ_OBJECTS)))
    {
	equip(ch);
	delete ch;
    }
    
    ClosePlayers(dir);
}

void EquipPlayer(char* name)
{
    char_data* ch;
    
    if(!(ch = db_load_player(name, READ_PLAYER | READ_OBJECTS)))
	return;

    equip(ch);

    delete ch;
}

void equip(char_data* ch)
{
    int		i;
    
    if(!find_loader)
    {
	loader_found = true;
	printf("%s\n", ch->name.c_str());
    }	    
    else
	loader_found = false;
    
    for(i = 0 ; i < MAX_WEAR ; ++i)
	show_equip(ch, FindObject(ch->equipment[i]), 0);
    
    show_equip(ch, ch->carrying, 0);
}

void show_equip(char_data* ch, const GDLIST& obj, int indent)
{
    GDLIST::const_iterator	it;

    for(it = obj.begin() ; it != obj.end() ; ++it)
	show_equip(ch, FindObject(*it), indent);
}

void show_equip(char_data* ch, const obj_data* obj, int indent)
{
    static const char* spaces =
	"                                                                   ";

    if(!obj)
	return;

    if(!find_loader || find_loader == obj->loader)
    {
	if(!loader_found)
	{
	    printf("%s:\n", ch->name.c_str());
	    loader_found = true;
	}
	    
	printf("%.*s%-5ld %-40.40s",
	       indent * 2, spaces, obj->item_number, obj->name.c_str());

	if(show_loader)
	    printf(" %s", obj->loader.c_str());

	printf("\n");
    }
    show_equip(ch, obj->contains, indent + 1);
}
