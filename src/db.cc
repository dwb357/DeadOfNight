/**************************************************************************
*  file: db.c , Database module.                          Part of DIKUMUD *
*  Usage: Loading/Saving chars, booting world, resetting etc.             *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information  *
*
*  $Author: dwb $
*  $Date: 1998/01/21 22:19:39 $
*  $Revision: 1.20 $
***************************************************************************/

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "db.h"
#include "comm.h"
#include "handler.h"
#include "race.h"
#include "opinion.h"
#include "hash.h"
#include "wizlist.h"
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
#include "util_mem.h"
#include "siteban.h"
#include "scripts.h"
#include "CGuild.h"

/**************************************************************************
*  declarations of most of the 'global' variables                         *
************************************************************************ */

struct message_list fight_messages[MAX_MESSAGES]; /* fighting messages   */

char policy[MAX_STRING_LENGTH];		/* the policy			*/
char credits[MAX_STRING_LENGTH];      /* the Credits List                */
char news[MAX_STRING_LENGTH*4];	      /* the news                        */
char motd[MAX_STRING_LENGTH];         /* the messages of today           */
char help[MAX_STRING_LENGTH];         /* the main help page              */
char info[MAX_STRING_LENGTH];         /* the info text                   */
char greeting[MAX_STRING_LENGTH];
time_t motd_time;
FILE     *help_fl;                   /* file for help texts (HELP <kwd>)*/

struct help_index_element *help_index = 0;

int top_of_helpt;                     /* top of help index table         */

int db_stubs = 0;

struct time_info_data time_info;	/* the infomation about the time   */
struct weather_data weather_info;	/* the infomation about the weather */

/* local procedures */
void reset_time(void);

void boot_db(void)
{
    int i;
    
    event_t::init();

    log("Boot db -- BEGIN.");

    log("Resetting the game time:");
    reset_time();

    log("Reading news, credits, help, info, policy and motd.");
    file_to_string(NEWS_FILE, news, sizeof(news));
    file_to_string(POLICY_FILE, policy, sizeof(policy));
    file_to_string(CREDITS_FILE, credits, sizeof(credits));
    file_to_string(MOTD_FILE, motd, sizeof(motd));
    motd_time = file_mtime(MOTD_FILE);
    file_to_string(HELP_PAGE_FILE, help, sizeof(help));
    file_to_string(INFO_FILE, info, sizeof(info));
    file_to_string(GREETING, greeting, sizeof(greeting));

    log("Booting Mobiles.");
    boot_mobiles(MOB_FILE);
	
    log("Booting Objects.");
    boot_objects(OBJ_FILE);
	
    if(!no_pscan)
    {
	log("Booting Players.");
	boot_players(PLAYER_DIR);
    }

    log("Booting Shops.");
    boot_the_shops();
    
    log("Loading Help Table.");
    build_help_index();
	
    log("Loading zone table.");
    boot_zones(ZONE_FILE);

    log("Loading rooms.");
    boot_world(WORLD_FILE);

    log("Loading scripts.");
    boot_scripts(SCRIPT_FILE);
    
    log("Renumbering zone table.");
    renum_zone_table();

    log("Loading fight messages.");
    load_messages();

    log("Loading social messages.");
    boot_social_messages();

    log("Loading pose messages.");
    boot_pose_messages();

    log("Building parse tables.");
    log("   Commands.");
    assign_command_pointers();
    assign_script_cmd_ptrs();

    log("   Spells.");
    assign_spell_pointers();

    log("Booting site bans.");
    boot_bans();
    
    log("Loading songs.");
    boot_songs(SONG_FILE);
    
    log("Load clans.");
    CGuild::InitGuilds();
    
    for (i = 0; i <= top_of_zone_table; i++)
    {
	char	*s;
	int	d,e;
	s = zone_table[i].name;
	d = (i ? (zone_table[i - 1].top + 1) : 0);
	e = zone_table[i].top;
	fprintf(stderr, "Performing boot-time reset of %s (rooms %d-%d).\n",
		s, d, e);
	reset_zone(i, 1);
    }

    log("Boot db -- DONE.");
    check_allocs();
}

void close_world(void)
{
    log("kill boards");
    kill_boards();
    log("kill hero list");
    kill_hero_list();
    log("kill command pointers");
    kill_command_pointers();
    log("kill object command pointers");
    kill_obj_cmd_ptrs();
    log("kill spell pointers");
    kill_spell_pointers();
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
    log("kill rooms");
    purge_rooms();
    log("kill help index");
    delete_help_index();
    log("kill scripts");
    kill_scripts();
    log("kill objects");
    purge_objects();
    log("kill mobiles");
    purge_mobiles();
    log("kill events");
    event_t::kill();
    log("kill guilds");
    CGuild::Kill();
    log("kill songs");
    unload_songs();
    log("kill bans");
    kill_bans();
}

/* reset the time in the game from file */
void reset_time(void)
{
    long beginning_of_time = 650336715;

    time_info = mud_time_passed(time(0), beginning_of_time);

    moontype = (time(0) - beginning_of_time) / SECS_PER_MUD_DAY % 32;

    switch(time_info.hours){
    case 0 :
    case 1 :
    case 2 :
    case 3 :
    case 4 : 
	{
	    weather_info.sunlight = SUN_DARK;
	    break;
	}
    case 5 :
    case 6 :
	{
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
    case 18 :
	{
	    weather_info.sunlight = SUN_LIGHT;
	    break;
	}
    case 19 :
    case 20 :
	{
	    weather_info.sunlight = SUN_SET;
	    break;
	}
    case 21 :
    case 22 :
    case 23 :
	default :
	{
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
void update_time(void)
{
    FILE *f1;
    long current_time;

    return;

    if (!(f1 = fopen(TIME_FILE, "w")))
    {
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
