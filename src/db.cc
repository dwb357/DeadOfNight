/**************************************************************************
*  file: db.c , Database module.                          Part of DIKUMUD *
*  Usage: Loading/Saving chars, booting world, resetting etc.             *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information  *
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/04/21 17:13:42 $
*  $Revision: 1.58 $
***************************************************************************/

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "db.h"
#include "comm.h"
#include "handler.h"
#include "race.h"
#include "opinion.h"
#include "utility.h"
#include "fight.h"
#include "act.h"
#include "occur.h"
#include "spec.h"
#include "cmdtab.h"
#include "spelltab.h"
#include "modify.h"
#include "recept.h"
#include "weather.h"
#include "spell_util.h"
#include "multiclass.h"
#include "constants.h"
#include "board.h"
#include "util_str.h"
#include "shop.h"
#include "hero.h"
#include "legend.h"
#include "util_mem.h"
#include "siteban.h"
#include "CGuild.h"
#include "textfiles.h"
#include "util_num.h"
#include "page.h"
#include "help.h"

/**************************************************************************
*  declarations of most of the 'global' variables                         *
************************************************************************ */

message_list fight_messages[MAX_MESSAGES]; /* fighting messages   */

int db_stubs = 0;

time_info_data time_info;	/* the infomation about the time   */
weather_data weather_info;	/* the infomation about the weather */

/* local procedures */
void reset_time(void);
void write_spell_list(void);

class create_to_all_rooms : public RoomIterator
{
public:
    create_to_all_rooms()
    {
    }

    bool operator()(room_data* rp)
    {
         OccurToRoom(rp, 0, occurCreate, cmd_fake, NULL);
         return false;
    }

};

class count_objs : public ObjectIterator
{
public:
    count_objs()
    {
    }

    bool operator()(obj_data* obj)
    {
         unique_obj++;
         return false;
    }

};

class count_mobs : public MobileIterator
{
public:
    count_mobs()
    {
    }

    bool operator()(char_data* mob)
    {
         unique_mob++;
         return false;
    }

};

void boot_db(void) {
    event_t::init();

    log("Boot db -- BEGIN.");

    log("Resetting the game time:");
    reset_time();

    log("Reading info files:");
    boot_text_files();

    log("Building parse tables.");
    log("   Commands.");
    assign_command_pointers();

    log("Load clans.");
    CGuild::InitGuilds();

    log("Booting Area List.");
    boot_arealist(AREA_LIST_FILE);

    log("Initing area data structures");
    mob_index.resize(WORLD_SIZE);
    obj_index.resize(WORLD_SIZE);
    init_world();

    log("Booting Areas.");
    boot_areas();

    log("Verifying Areas");
    verify_areas();
    
    log("Notifying room procs");
    create_to_all_rooms create_iterator;
    create_iterator.iterate();
    
    log("Setting unique counts");
    count_objs obj_counter;
    obj_counter.iterate();
    count_mobs mob_counter;
    mob_counter.iterate();
    

    if(!no_pscan) {
        log("Booting Players.");
        boot_players(PLAYER_DIR);
    }

    log("Loading Help Table.");
    build_help_index();

    log("Loading XML Help Table.");
    help_data::InitHelp();

    log("Renumbering zone table.");
    renum_zone_table();

    log("Loading fight messages.");
    load_messages();

    log("Loading social messages.");
    boot_social_messages();

    log("Loading pose messages.");
    boot_pose_messages();

    log("Booting site bans.");
    boot_bans();

    log("Loading songs.");
    boot_songs(SONG_FILE);

    for (size_t i = 0; i < zone_table.size(); i++) {
        const char	*s;
        int	d,e;
        s = zone_table[i].name;
        d = (i ? (zone_table[i - 1].top + 1) : 0);
        e = zone_table[i].top;
        fprintf(stderr, "Performing boot-time reset of %s (rooms %d-%d).\n",
                s, d, e);
        reset_zone(i);
    }

    log("Loading illegal names.");
    LoadIllegalNames();

    log("Boot db -- DONE.");

    write_spell_list();
    log("Write spell list -- DONE." );
    check_allocs();
}

void close_world(void) {
    log("kill boards");
    kill_boards();
    log("kill hero list");
    kill_hero_list();
    log("kill legend list");
    kill_legend_list();
    log("kill command pointers");
    kill_command_pointers();
    log("kill shops");
    kill_shops();
    log("kill pose messages");
    kill_pose_messages();
    log("kill social messages");
    kill_social_messages();
    log("kill fight messages");
    kill_messages();
    log("kill zones");
    kill_zones();
    log("kill mobiles - before rooms for speed");
    purge_mobiles();
    log("kill rooms");
    purge_rooms();
    log("kill help index");
    delete_help_index();
    log("kill objects");
    purge_objects();

    // kill everything in the delete list
    log("kill deleted");
    purge_deleted();

    log("kill events");
    event_t::kill();
    log("kill guilds");
    CGuild::Kill();
    log("kill songs");
    unload_songs(SONG_FILE); // this is a wierd one.
    log("kill illegal names.");
    UnLoadIllegalNames();
    log("kill bans");
    kill_bans();
    log("kill text files");
    kill_text_files();
}

/* reset the time in the game from file */
void reset_time(void) {
    long beginning_of_time = 650336715;

    time_info = mud_time_passed(time(0), beginning_of_time);

    moontype = (time(0) - beginning_of_time) / SECS_PER_MUD_DAY % 32;

    switch(time_info.hours) {
    case 0 :
    case 1 :
    case 2 :
    case 3 :
    case 4 : {
            weather_info.sunlight = SUN_DARK;
            break;
        }
    case 5 :
    case 6 : {
            weather_info.sunlight = SUN_RISE;
            break;
        }
    case 7 :
    case 8 :
    case 9 :
    case 10 :
    case 11 :
    case 12 :
    case 13 :
    case 14 :
    case 15 :
    case 16 :
    case 17 :
    case 18 : {
            weather_info.sunlight = SUN_LIGHT;
            break;
        }
    case 19 :
    case 20 : {
            weather_info.sunlight = SUN_SET;
            break;
        }
    case 21 :
    case 22 :
    case 23 :
    default : {
            weather_info.sunlight = SUN_DARK;
            break;
        }
    }

    print_log("   Current Gametime: %dH %dD %dM %dY.",
              time_info.hours, time_info.day,
              time_info.month, time_info.year);

    weather_info.pressure = 960;
    if ((time_info.month>=7)&&(time_info.month<=12))
        weather_info.pressure += dice(1,50);
    else
        weather_info.pressure += dice(1,80);

    weather_info.change = 0;

    if (weather_info.pressure<=980) {
        if ((time_info.month>=3) && (time_info.month<=14))
            weather_info.sky = SKY_LIGHTNING;
        else
            weather_info.sky = SKY_LIGHTNING;
    } else if (weather_info.pressure<=1000) {
        if ((time_info.month>=3) && (time_info.month<=14))
            weather_info.sky = SKY_RAINING;
        else
            weather_info.sky = SKY_RAINING;
    } else if (weather_info.pressure<=1020) {
        weather_info.sky = SKY_CLOUDY;
    } else {
        weather_info.sky = SKY_CLOUDLESS;
    }
}

/* update the time file */
void update_time(void) {
    FILE *f1;
    long current_time;

    return;

    if (!(f1 = fopen(TIME_FILE, "w"))) {
        perror("update time");
        exit(0);
    }

    current_time = time(0);
    log("Time update.");

    fprintf(f1, "#\n");

    fprintf(f1, "%ld\n", current_time);
    fprintf(f1, "%d\n", time_info.hours);
    fprintf(f1, "%d\n", time_info.day);
    fprintf(f1, "%d\n", time_info.month);
    fprintf(f1, "%d\n", time_info.year);

    fclose(f1);
}

void purge_deleted(void) {
    while(!delete_list.empty()) {
        game_data*	foo = delete_list.front();
        delete_list.pop_front();

        foo->live(true);

        delete foo;
    }
    while(!delete_event_list.empty()) {
        event_t*	foo = delete_event_list.front();
        delete_event_list.pop_front();

        foo->live(true);

        delete foo;
    }
}

