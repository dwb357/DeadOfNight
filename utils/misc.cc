#include "system.h"

#include <stdio.h>
#include <time.h>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "utils.h"
#include "stdlib.h"
#include "util_mem.h"

#include "libdb.h"

#include <string>

#include <xercesc/util/PlatformUtils.hpp>

std::string	lib_dir;
std::string	player_dir;
std::string	obj_file;
std::string	mob_file;
std::string	wld_file;
std::string	zon_file;
bool		by_file = false;

int db_arg(int opt)
{
    extern char*	optarg;
    
    switch(opt)
    {
    case 'L':	lib_dir = optarg;		break;
    case 'd':	player_dir = optarg;		break;
    case 'f':	by_file = true;			break;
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

    if(inited)
	return;
    
    try
    {
	XMLPlatformUtils::Initialize();
    }
    catch (const XMLException& toCatch)
    {
	char* message = XMLString::transcode(toCatch.getMessage());
	fprintf(stderr, "Error during XML initialization: %s\n", message);
	delete [] message;
	return;
    }
 	
    if(lib_dir == "")
    {
	char*	dir = getenv("DIKULIB");

	lib_dir = dir ? dir : DFLT_DIR;
    }

    db_path(player_dir, lib_dir, PLAYER_DIR);
    db_path(mob_file, lib_dir, MOB_FILE);
    db_path(obj_file, lib_dir, OBJ_FILE);
    db_path(wld_file, lib_dir, WORLD_FILE);
    db_path(zon_file, lib_dir, ZONE_FILE);

    SetPlayerDatabase(player_dir);

    inited = 1;
}

void db_path(std::string& path, 
	     const std::string& dir,
	     const std::string& file)
{
    if(path == "")
    {
	path = dir;
	path += '/';
	path += file;
    }
}

void db_boot_objects(void)
{
    static char objs_in = 0;
    
    if(!objs_in)
    {
	db_init();
        boot_arealist("arealist.xml");
        boot_areas();
	objs_in = 1;
    }
}

void db_boot_mobiles(void)
{
    static char mobs_in = 0;
    
    if(!mobs_in)
    {
	db_init();
        boot_arealist("arealist.xml");
        boot_areas();
	mobs_in = 1;
    }
}

struct char_data* db_load_player(const char* name)
{
    std::string		path(name);
    struct char_data*	ch;
    
    db_boot_objects();

    if(by_file)
	ch = LoadChar(name, path);
    else
	ch = LoadChar(name);

    return ch;
}

PlayerDir* db_open_players(void)
{
    db_boot_objects();

    return OpenPlayers(player_dir.c_str());
}

