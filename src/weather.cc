/* ************************************************************************
*  file: weather.c , Weather and time module              Part of DIKUMUD *
*  Usage: Performing the clock and the weather				  *
*         Controls earthquakes now too.                                   *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*									  *
*  $Author: smith $							  *
*  $Date: 2002/01/18 15:54:53 $						  *
*  $Revision: 1.31 $							  *
************************************************************************* */

#include "system.h"

#include <cstdio>
#if USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "weather.h"
#include "multiclass.h"
#include "fight.h"
#include "comm.h"
#include "interp.h"
#include "util_mem.h"
#include "utils.h"
#include "utility.h"
#include "periodic.h"
#include "util_num.h"

/* forward declarations */
void another_hour(int mode);
void weather_change(void);
void switch_light(byte why);
static void GetMonth( int month);
void ChangeWeather( int change);

/* what stage is moon in?  (1 - 32) */
#define	MOON_PERIOD	32
#define	FULL_MOON	(MOON_PERIOD / 2)

unsigned char moontype;
int ambient_light = 0;

void weather_and_time(int mode) {
    another_hour(mode);
    if(mode)
        weather_change();
}



void another_hour(int mode) {
    char moon[20], buf[200];
    struct char_data* mob;

    time_info.hours++;

    if (mode) {
        switch (time_info.hours) {
        case 0:
            RaiseUndead();
            break;

        case 3:
            send_to_outdoor("The moon sets behind some distant clouds.\n\r");
            switch_light(MOON_SET);
            GrowPlants(0);
            break;

        case 5 :
            weather_info.sunlight = SUN_RISE;
            send_to_outdoor("The sun rises in the eastern horizon.\n\r");
            SettleUndead();
            break;

        case 8 :
            weather_info.sunlight = SUN_LIGHT;
            switch_light(SUN_LIGHT);
            send_to_outdoor("A new day of adventure has begun.\n\r");
            break;

        case 10 :
            if (number(1,40)>37)
                send_to_all("You feel the earth rumble!\n\r");
            break;

        case 11 :
            /* mob in this case is for chars */
            if((number(1,100) == 50 ) || DISASTER==1) {
                slog("begin Earthquake");
                send_to_all("The earth starts to shake and rumble...\n\r");
                send_to_outdoor("You are hit by falling debris from above!\n\r");
                send_to_indoor("You hear the crash of falling debris!\n\r");
                DISASTER=0;
                DISASTERNUM++;

                EACH_CHARACTER(mob) {
                    if(mob->desc && OUTSIDE(mob)) {
                        if(GET_MAX_LEVEL(mob) <= 3) {
                            send_to_char("God pulls the heavy debris off your body, and heals your wounds!\n\r", mob);
                        } else if(!IS_GOD(mob)) {
                            use_hp(mob, number(10, 45));
                            update_pos(mob);
                            if(GET_POS(mob)==POSITION_DEAD) {
                                /* Colorizes earthquake death messages - Sadis 9/25/01 */
                                //				act( ACT_RED "### $N was just killed in the earthquake!\n\r" ACT_NORMAL, FALSE, mob, NULL, mob, TO_WORLD | ACT_TO_ROOM );
                                /* Spits earthquake deaths to log */
                                //				print_log( "%s (%s) killed by earthquake at %s(%d).", GET_NAME( mob ), GET_NAME( real_character(mob) ), real_roomp( mob->in_room)->name.data(), mob->in_room );
                                DamageEpilog(NULL, mob, DEATH_EARTHQUAKE);
                            }
                        }
                    }
                }
                END;
            }
            break;
        case 12 :
            send_to_outdoor("As the sun peaks, you realize that it is noon.\n\r");
            break;

        case 14 :
            if (number(1,40)<6)
                send_to_all("READ THE NEWS!\n\r");
            break;

        case 18 :
            weather_info.sunlight = SUN_SET;
            send_to_outdoor(
                "The sun slowly disappears behind the Dragon Spine mountains to the west.\n\r");
            break;
        case 20 :
            weather_info.sunlight = SUN_DARK;
            switch_light(SUN_DARK);
            send_to_outdoor("The night has begun, spreading darkness throughout the land.\n\r");
            GrowPlants(0);
            RaiseUndead();
            break;

        case 22 :
            if (moontype < 4) {
                strncpy(moon, "new",sizeof(moon));
            } else if (moontype < 12) {
                strncpy(moon, "waxing",sizeof(moon));
            } else if (moontype < 20) {
                strncpy(moon, "full",sizeof(moon));
            } else  if (moontype < 28) {
                strncpy(moon, "waning",sizeof(moon));
            } else {
                strncpy(moon, "new",sizeof(moon));
            }
            snprintf(buf, sizeof(buf), "The %s moon rises in the eastern horizon.\n\r",moon);
            send_to_outdoor(buf);
            switch_light(MOON_RISE);
            break;
        }
    }

    if (time_info.hours > 23)	/* Changed by HHS due to bug ???*/
    {
        time_info.hours -= 24;
        time_info.day++;
        moontype++;
        if (moontype >= MOON_PERIOD)
            moontype = 0;

        if (time_info.day>34)		{
            time_info.day = 0;
            time_info.month++;
            GetMonth(time_info.month);

            if(time_info.month>16)	       	{
                time_info.month = 0;
                time_info.year++;
            }
        }
    }
}

void weather_change(void) {
    int diff, change;

    if((time_info.month>=9)&&(time_info.month<=16))
        diff=(weather_info.pressure>985 ? -2 : 2);
    else
        diff=(weather_info.pressure>1015? -2 : 2);

    weather_info.change += (dice(1,4)*diff+dice(2,6)-dice(2,6));

    weather_info.change = min(weather_info.change,12);
    weather_info.change = max(weather_info.change,-12);

    weather_info.pressure += weather_info.change;

    weather_info.pressure = min(weather_info.pressure,1040);
    weather_info.pressure = max(weather_info.pressure,960);

    change = 0;

    switch(weather_info.sky) {
    case SKY_CLOUDLESS : {
            if (weather_info.pressure<990)
                change = 1;
            else if (weather_info.pressure<1010)
                if(dice(1,4)==1)
                    change = 1;
            break;
        }
    case SKY_CLOUDY : {
            if (weather_info.pressure<970)
                change = 2;
            else if (weather_info.pressure<990)
                if(dice(1,4)==1)
                    change = 2;
                else
                    change = 0;
            else if (weather_info.pressure>1030)
                if(dice(1,4)==1)
                    change = 3;

            break;
        }
    case SKY_RAINING : {
            if (weather_info.pressure<970)
                if(dice(1,4)==1)
                    change = 4;
                else
                    change = 0;
            else if (weather_info.pressure>1030)
                change = 5;
            else if (weather_info.pressure>1010)
                if(dice(1,4)==1)
                    change = 5;

            break;
        }
    case SKY_LIGHTNING : {
            if (weather_info.pressure>1010)
                change = 6;
            else if (weather_info.pressure>990)
                if(dice(1,4)==1)
                    change = 6;

            break;
        }
    default : {
            change = 0;
            weather_info.sky=SKY_CLOUDLESS;
            break;
        }
    }

    ChangeWeather(change);

}

void ChangeWeather( int change) {
    switch(change) {
    case 1 :
        send_to_outdoor("The sky is getting cloudy.\n\r");
        weather_info.sky=SKY_CLOUDY;
        break;
    case 2 :
        if ((time_info.month > 3) && (time_info.month < 14))
            send_to_outdoor("It starts to rain.\n\r");
        else
            send_to_outdoor("It starts to snow and soon a white blanket covers the earth.\n\r");
        weather_info.sky=SKY_RAINING;
        break;
    case 3 :
        send_to_outdoor("The clouds disappear and the sky becomes empty.\n\r");
        weather_info.sky=SKY_CLOUDLESS;
        break;
    case 4 :
        if ((time_info.month > 3) && (time_info.month < 14))
            send_to_outdoor("You are caught in a ferocious lightning storm.\n\r");
        else
            send_to_outdoor("You feel extremely cold as you are caught in a blizzard.\n\r");
        weather_info.sky=SKY_LIGHTNING;
        break;
    case 5 :
        if ((time_info.month > 3) && (time_info.month < 14))
            send_to_outdoor("The rain has stopped, leaving the ground wet and muddy.\n\r");
        else
            send_to_outdoor("The snow has finally stopped.\n\r");
        weather_info.sky=SKY_CLOUDY;
        break;
    case 6 :
        if ((time_info.month > 3) && (time_info.month < 14))
            send_to_outdoor("The lightning has gone, but it is still raining.\n\r");
        else
            send_to_outdoor("The blizzard is over, but it is still snowing.\n\r");
        weather_info.sky=SKY_RAINING;
        break;
    }
}

static void GetMonth( int month) {
    if (month < 0)
        return;

    if (month <= 1)
        send_to_outdoor(" It is bitterly cold outside\n\r");
    else if (month <=2)
        send_to_outdoor(" It is very cold \n\r");
    else if (month <=4)
        send_to_outdoor(" It is chilly outside \n\r");
    else if (month <= 5)
        send_to_outdoor(" The flowers start to bloom \n\r");
    else if (month <= 11)
        send_to_outdoor(" It is warm and humid. \n\r");
    else if (month <= 12)
        send_to_outdoor(" It starts to get a little windy \n\r");
    else if (month <= 13)
        send_to_outdoor(" The air is getting chilly \n\r");
    else if (month <= 14)
        send_to_outdoor(" The leaves start to change colors. \n\r");
    else if (month <= 15)
        send_to_outdoor(" It starts to get cold \n\r");
    else if (month <= 16)
        send_to_outdoor(" It is bitterly cold outside \n\r");

}


void switch_light(byte why) {
    switch(why) {
    case MOON_SET:
        ambient_light = 0;
        break;
    case SUN_LIGHT:
        ambient_light = 100;
        break;
    case SUN_DARK:
        ambient_light = 0;
        break;
    case MOON_RISE:
        if(moontype <= FULL_MOON)
            ambient_light = 50 * moontype / FULL_MOON;
        else
            ambient_light = 50 * (MOON_PERIOD - moontype) / FULL_MOON;
        break;
    default:
        log("Unknown switch on switch_light.");
        break;
    }
}

