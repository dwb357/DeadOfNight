#include "config.h"
#include <stdio.h>
#include <time.h>
#include "structs.h"
#include "db.h"
#include "utils.h"
#include "stdlib.h"
#include "util_mem.h"

#include "libdb.h"

char*	lib_dir = NULL;
char*	player_dir = NULL;
char*	obj_file = NULL;
char*	mob_file = NULL;
char*	wld_file = NULL;
char*	zon_file = NULL;
char	by_file = 0;

int db_arg(int opt)
{
    extern char*	optarg;
    
    switch(opt)
    {
    case 'l':	lib_dir = optarg;		break;
    case 'd':	player_dir = optarg;		break;
    case 'f':	by_file = 1;			break;
    case 'o':	obj_file = optarg;		break;
    case 'm':	mob_file = optarg;		break;
    case 'w':	wld_file = optarg;		break;
    case 'z':	zon_file = optarg;		break;
    default:
	return 0;
    }

    return 1;
}

void db_init(void)
{
    static char inited = 0;
    char	buf[256];

    if(inited)
	return;
    
    if(!lib_dir)
    {
	if(!(lib_dir = getenv("DIKULIB")))
	    lib_dir = DFLT_DIR;
    }

    db_path(&player_dir, lib_dir, PLAYER_DIR);
    db_path(&mob_file, lib_dir, MOB_FILE);
    db_path(&obj_file, lib_dir, OBJ_FILE);
    db_path(&wld_file, lib_dir, WORLD_FILE);
    db_path(&zon_file, lib_dir, ZONE_FILE);

    inited = 1;
}

void db_path(char** path, const char* dir, const char* file)
{
    char buf[256];
    
    if(!*path)
    {
	sprintf(buf, "%s/%s", dir, file);
	*path = (char*) calloc(sizeof(char), strlen(buf) + 1);
	strcpy(*path, buf);
    }
}

void db_boot_objects(void)
{
    static char objs_in = 0;
    
    if(!objs_in)
    {
	db_init();
	boot_objects(obj_file);
	objs_in = 1;
    }
}

void db_boot_mobiles(void)
{
    static char mobs_in = 0;
    
    if(!mobs_in)
    {
	db_init();
	boot_mobiles(mob_file);
	mobs_in = 1;
    }
}

struct char_data* db_load_player(const char* name, int parts)
{
    char		path[256];
    FILE		*fp;
    struct char_data*	ch;
    
    db_init();
    
    if(parts & READ_OBJECTS)
	db_boot_objects();

    if(!by_file)
    {
	sprintf(path, "%s/%c/%s", player_dir, name[0], name);
	name = path;
    }

    if(!(fp = fopen(name, "r")))
    {
	perror(name);
	return NULL;
    }

    ch = new char_data;
    clear_aliases(ch);
    SpaceForSkills(ch);

    if(read_player(ch, fp, parts))
    {
	fprintf(stderr, "Error reading %s\n", name);
	fclose(fp);
	delete ch;
	return NULL;
    }
    
    return ch;
}

PlayerDir* db_open_players(void)
{
    db_init();
    return OpenPlayers(player_dir);
}

