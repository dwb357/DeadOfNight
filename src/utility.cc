/* ************************************************************************
*  file: utility.c, Utility module.                       Part of DIKUMUD *
*  Usage: Utility procedures                                              *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*  Copyright (C) 1994-2002 - David W. Berry - All Rights Reserved
*									  *
*  $Author: smith $							  *
*  $Date: 2002/11/10 09:59:31 $						  *
*  $Revision: 1.200 $							  *
************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cassert>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#include <sys/stat.h>
#include <cstdarg>
#include <fstream>
#include <cerrno>

#include "structs.h"
#include "config.h"
#include "spells.h"
#include "race.h"
#include "db.h"
#include "opinion.h"
#include "comm.h"
#include "area.h"
#include "multiclass.h"
#include "handler.h"
#include "fight.h"
#include "constants.h"
#include "act.h"
#include "trap.h"
#include "mobact.h"
#include "sound.h"
#include "magicutils.h"
#include "recept.h"
#include "spell_proc.h"
#include "spelltab.h"
#include "channels.h"
#include "util_str.h"
#include "track.h"
#include "hero.h"
#include "legend.h"
#include "utils.h"
#include "util_mem.h"
#include "utility.h"
#include "timers.h"
#include "periodic.h"
#include "weather.h"
#include "sblock.h"
#include "util_num.h"
#include "act.h"
#include "craft.h"
#include "smart_mobs.h"
#include "spec.h"

/* forward declarations */
obj_data* ObjectInTree(obj_data* obj, int obj_num);

int GetItemClassRestrictions(obj_data *obj) {
    return obj->rest_flags & CLASS_MASK;
}

/* The following function is used for Implementor security. -Rob */
int SecurityCheck(char *arg, char *site) {
    char buf[MAX_STRING_LENGTH], buf2[MAX_STRING_LENGTH];
    FILE *f1;

    snprintf(buf, sizeof(buf),  "security/%s", arg);
    if(!(f1 = fopen(buf, "rt"))) {
        print_log("Unable to open security file for: %s",arg);
        return -1;
    }

    fgets(buf2, 250, f1);
    fclose(f1);

    if (!*buf2) {
        print_log("Security file for %s is empty.", arg);
        return -1 ;
    }

    if(buf2[strlen(buf2) -1] == '\n')
        buf2[strlen(buf2) -1] = '\0';

    if(strstr(site, buf2)) {
        return 1;
    }
    print_log("Site %s & %s don't match for %s. Booting.",site,buf2,arg);

    return 0;
}

void ShifterTargetReaction (char_data *ch, char_data *targ) {
    bool shifted;

    if (targ == NULL || ch == NULL) {
        log("ShifterTargetReaction function passed a NULL pointer.");
        return;
    }

    if (IS_SET(ch->mob_act, ACT_SHIFTER))
        shifted = true;
    else
        shifted = false;

    /* Different reactions if the shift has happened or not, lets do it
       all in here rather then in do_shift  */

    act("$N peers at you queerly for a moment...",
        true,ch,0,targ,TO_CHAR);
    act("$N peers at $n queerly for a moment...",
        true,ch,0,targ,TO_ROOM);

    /* The super brilliant or wise know EXACTLY what is going on */
    if ((GET_INT(targ) > 18) ||
            (GET_WIS(targ) > 18) ||
            (GET_MAX_LEVEL(targ) > GET_MAX_LEVEL(ch))) {
        do_shout(targ,
                 "You vile lycanthropic freaks must be purged from the earth!",
                 0);
        // safe - never called on targ=PC
        StartFight(targ, ch, false, true);
        AddHatred(ch, OP_CLASS, CLASS_SHIFTER);
        AddHated(targ, ch);
    } else if (shifted) {
        if (GET_INT(targ) < 7) {
            act("$N's eyes suddenly widen in terror, and they panic for their lives!",true,ch,0,targ,TO_CHAR);
            act("$N's eyes suddenly widen in terror, and they panic for their lives!",true,ch,0,targ,TO_ROOM);
            do_flee(targ,"",-1);
            AddFeared(targ, ch);
        } else if (GET_INT(targ) < 13) {
            do_action(targ,"",115);
            act("$N's eyes open in shock, and their jaw drops to the floor!",true,ch,0,targ,TO_NOTVICT);
        } else {
            do_action(targ,"",272);
            act("$N roars in rage and attacks $n!",true,ch,0,targ,TO_ROOM);
            act("$N roars in rage at your act and attacks you!",true,ch,0,targ,TO_CHAR);
            // safe - never called on targ=PC
            StartFight(targ, ch, false, true);
            AddHatred(ch, OP_CLASS, CLASS_SHIFTER);
            AddHated(targ, ch);
        }
    } else {
        if (GET_INT(targ) < 7) {
            do_action(targ,"",288);
            act("$N says 'Why for you touch me?'",true,ch,0,targ,TO_NOTVICT);
        } else if (GET_INT(targ) < 13) {
            act("$N says 'Hey chief, hands off!', and slaps $n!",true,ch,0,targ,TO_NOTVICT);
            use_hp(ch, number(1, 3));
        } else {
            if (number(1,2) == 1) {
                act("$N says 'You jackass! What the hell are you trying to do?'",true,ch,0,targ,TO_NOTVICT);
                // safe - never called on targ=PC
                StartFight(targ, ch, false, true);
                AddHatred(ch, OP_CLASS, CLASS_SHIFTER);
                AddHated(targ, ch);
            } else
                act("$N says '$n, get your hands off me or you are a dead man.'",true,ch,0,targ,TO_NOTVICT);
        }
    }
}

void CountInvBits(char_data *ch, int flag, int fail, int *count) {
    *count = 0;

    OBJ_IN_GDLIST(o, ch->carrying) {
        if(IS_SET(o->extra_flags, flag))
            *count += 1;
    } END;

    if(*count > fail)
        *count = fail;
}

void CountEqBits(char_data *ch, int flag, int fail, int *count) {
    int pos;
    obj_data* item;

    *count = 0;

    for(pos = 1; pos < MAX_WEAR; pos++) {
        if((item=FindObject(ch->equipment[pos])) && IS_SET(item->extra_flags, flag))
            *count +=1;
    }

    if(*count > fail)
        *count = fail;
}

void CountChBits(char_data *ch, int flag, int fail, int *count) {
    int n;

    n = 0;
    CountEqBits(ch, flag, fail, count);
    n = *count;
    CountInvBits(ch, flag, fail, count);
    n += *count;

    *count = n;
    if(*count > fail)
        *count = fail;

}

/* Switched to general affects checker 7-11-94. For spell affect checking,
   like camouflage, chameleon, etc., call DoesDisruptSpellAffect. For any
   other affects, like sneak, hide, etc., call DoesDisruptAffect */

int ScanAffects(char_data *ch, obj_data *o) {
    int count;

    count = 0;
    DoesDisruptSpellAff(ch,o,ITEM_HUM,SKILL_CAMOUFLAGE,CAMO_NOISE_LIMIT,&count);
    DoesDisruptSpellAff(ch,o,ITEM_GLOW,SKILL_CAMOUFLAGE,CAMO_GLOW_LIMIT,&count);
    DoesDisruptSpellAff(ch,o,ITEM_HUM,SKILL_CHAMELEON,CHAM_NOISE_LIMIT,&count);
    DoesDisruptSpellAff(ch,o,ITEM_GLOW,SKILL_CHAMELEON,CHAM_GLOW_LIMIT,&count);
    DoesDisruptAffect(ch,o,&count);
    if(count > 0)
        return true;
    else
        return false;
}

void DoesDisruptAffect(char_data *ch, obj_data *obj, int *count) {
    int num =0;

    if(IS_AFFECTED(ch, AFF_SNEAK) && (IS_OBJ_STAT(obj, ITEM_HUM))) {
        CountChBits(ch, ITEM_HUM, SNEAK_NOISE_LIMIT, &num);
        if(num +1 > SNEAK_NOISE_LIMIT) {
            REMOVE_BIT(ch->affected_by, AFF_SNEAK);
            *count +=1;
        }
    }
    num =0;

    /* Special check has to be made for skills that set the hide bit, else we
       will end up removing hide before we should. */
    if((!affected_by_spell(ch, SKILL_CAMOUFLAGE) && !affected_by_spell(ch,SKILL_CHAMELEON)) && IS_AFFECTED(ch, AFF_HIDE) && (IS_OBJ_STAT(obj, ITEM_HUM))) {
        CountChBits(ch, ITEM_HUM, HIDE_NOISE_LIMIT, &num);
        if(num +1 > HIDE_NOISE_LIMIT) {
            REMOVE_BIT(ch->affected_by, AFF_HIDE);
            *count +=1;
        }
    }
}

void DoesDisruptSpellAff(char_data *ch, obj_data *obj, int flag, int skillnum, int limit, int *count) {
    int num =0;

    if(affected_by_spell(ch, skillnum) && (IS_OBJ_STAT(obj, flag))) {
        CountChBits(ch, flag, limit, &num);
        if(num+1 > limit) {
            affect_from_char(ch, skillnum);
            *count +=1;
        }
    }
}

bool CountFollowers(char_data *ch, char_data* victim) {
    int count = 0;
    int	levels = 0;

    EACH_FOLLOWER(ch, k) {
        count++;

        if (IS_AFFECTED(k, AFF_CHARM) &&
                affected_by_spell(k, SPELL_CHARM)) {
            levels += GET_MAX_LEVEL(k);
        }
    } END

    /* limit charmed followers to 6*level */
    if((levels + (victim ? GET_MAX_LEVEL(victim) : 1)) >
            (6 * GET_MAX_LEVEL(ch))) {
        if (!levels)
            act("$N's mind is much too powerful for you to control.",
                true, ch, 0, victim, TO_CHAR);
        else
            act("Your mind is taxed too much already controlling other minds.",
                true, ch, 0, victim, TO_CHAR);
        return false;
    }

    EACH_FOLLOWER(ch, k) {
        count++;
    } END

    if(count > 49) {
        send_to_char("You cannot possibly control more followers.\n\r", ch);
        return false;
    }

    return true;
}

/* The following function relates to the learning of skills by use -Rob */

bool LearnFromMistake(char_data *ch, int sknum, bool silent) {
    int		max = SkillCap(ch, sknum);

    if (ch->skills.empty())
        return false;

    if (!IS_PC(ch))
        return false;

    if (GET_SKILL(ch, sknum) >= max || GET_SKILL(ch, sknum) == 0)
        return false;

    if (number(1, 101) <= (GET_SKILL(ch, sknum)
                           + LearnModifier(ch, sknum)))
        return false;

    if (!silent)
        send_to_char("You suddenly feel more insightful.\n\r",ch);

    ADD_SKILL(ch, sknum, GET_RACE(ch) == RACE_HUMAN ? 2 : 1);

    if (GET_SKILL(ch, sknum) >= max) {
	SET_SKILL(ch, sknum, max);
        if(!silent)
            send_to_char("You feel that you are learned in this area!\n\r",
                         ch);
    }

    return true;
}


void GrowPlants(int nothing) {
    obj_data *obj;
    class {
    public:
        int plant, room, chance;
    }
    *plant,
    plants[] =
        {
            { OBJ_REAGENT_CL,	3755,	40 },	/* ginseng */
            { OBJ_REAGENT_CS,	1299,	40 },	/* goosefoot */
            { OBJ_REAGENT_CB,	3466,	40 },	/* hellebore  */
            { OBJ_REAGENT_STR,	2651,	40 },	/* mistletoe */
            { OBJ_REAGENT_REFR,	3261,	40 },	/* cockscomb  */
            { OBJ_REAGENT_CC,	2055,	30 },	/* camphor */
            { OBJ_REAGENT_HEAL,	31231,	20 },	/* juniper */
            { OBJ_REAGENT_CP,	3124,	20 },	/* jewel weed */

            { 0,	0,	0 }
        };

    for(plant = plants ; plant->plant ; plant++) {
        if(number(1, 100) <= plant->chance) {
            if(!real_roomp(plant->room)) {
                print_log("growing plant(%d) in non-existent room: %d",
                          plant->plant, plant->room);
                continue;
            }
            if(!(obj = make_object(plant->plant, VIRTUAL))) {
                print_log("trying to grown non-existent plant: %d",
                          plant->plant);
                continue;
            }
            obj_to_room(obj, plant->room);
            print_room(plant->room ,"All of a sudden, %s sprouts up!\n\r",
                       OBJ_SHORT(obj).c_str());
        }
    }

    if(number(1, 100) < 30) {
        int num = number(10793, 10841);

        if(real_roomp(num)) {
            obj_data*	obj2 = make_object(VNUM_FORGE_ORE, VIRTUAL);

            if(!obj2)
                print_log("can't make ore: %d", VNUM_FORGE_ORE);
            else
                obj_to_room(obj2, num);
        }
    }
}

int CheckMeditating(char_data *s) {
    int div = 2;

    if(!IS_AFFECTED(s, AFF_MEDITATE))
        return 0;

    if((GET_POS(s)!=POSITION_RESTING) && (GET_POS(s)!=POSITION_SITTING))
        return 0;

    if (s->skills.empty())
        return 0;

    if (GET_SKILL(s, SKILL_MEDITATE) &&
	GET_SKILL(s, SKILL_MEDITATE) < number(1,101))
        div = 3;

    return GET_MAX_LEVEL(s)/div;
}

int MountEgoCheck(char_data *ch, char_data *horse) {
    int ride_ego, drag_ego, align, check;

    if (GET_RACE(horse) == RACE_DRAGON) {
        if (!ch->skills.empty()) {
            drag_ego = GET_MAX_LEVEL(horse)*2;
            if (IS_SET(horse->mob_act, ACT_AGGRESSIVE) ||
                    IS_SET(horse->mob_act, ACT_META_AGG)) {
                drag_ego += GET_MAX_LEVEL(horse);
            }
            ride_ego = GET_SKILL(ch, SKILL_RIDE)/10 +
                       GET_MAX_LEVEL(ch)/2;
            ride_ego += ((GET_INT(ch) + GET_WIS(ch))/2);
            align = GET_ALIGNMENT(ch) - GET_ALIGNMENT(horse);
            if (align < 0)
                align = -align;
            align/=100;
            align -= 5;
            drag_ego += align;
            if (GET_HIT(horse) > 0)
                drag_ego -= GET_MAX_HIT(horse)/GET_HIT(horse);
            else
                drag_ego = 0;
            if (GET_HIT(ch) > 0)
                ride_ego -= GET_MAX_HIT(ch)/GET_HIT(ch);
            else
                ride_ego = 0;

            check = drag_ego+number(1,10)-(ride_ego+number(1,10));
            return check;

        } else {
            return -GET_MAX_LEVEL(horse);
        }
    } else {
        if (ch->skills.empty())
            return -GET_MAX_LEVEL(horse);

        drag_ego = GET_MAX_LEVEL(horse);

        if (drag_ego > 15)
            drag_ego *= 2;

        ride_ego = GET_SKILL(ch, SKILL_RIDE)/10 +
                   GET_MAX_LEVEL(ch);

        ride_ego += (GET_INT(ch) + GET_WIS(ch));
        check = drag_ego+number(1,5)-(ride_ego+number(1,10));
        return check;
    }
}

bool RideCheck(char_data *ch, int mod) {
    if (!ch->skills.empty()) {
        if (number(1, 101) > GET_SKILL(ch, SKILL_RIDE)+mod) {
            LearnFromMistake(ch, SKILL_RIDE, 0);
            return false;
        }
        return true;
    } else {
        return false;
    }
}

void FallOffMount(char_data *ch, char_data *h) {
    act("$n loses control and falls off of $N", false, ch, 0, h, TO_NOTVICT);
    act("$n loses control and falls off of you", false, ch, 0, h, TO_VICT);
    act("You lose control and fall off of $N", false, ch, 0, h, TO_CHAR);
}


bool CheckColor(char_data *s) {
    return IS_SET(s->flags, PLR_COLOR);
}

bool CAN_SEE_OBJ(const char_data *ch, const obj_data *obj) {
    if (IS_IMMORTAL(ch))
        return true;

    if (IS_AFFECTED(ch, AFF_BLIND))
        return false;

    if (IS_AFFECTED(ch, AFF_GREAT_SIGHT) ||
            IS_AFFECTED(ch, AFF_TRUE_SIGHT))
        return true;

    if (IS_SET(obj->extra_flags, ITEM_INVISIBLE) &&
            !IS_AFFECTED(ch, AFF_DETECT_INVISIBLE))
        return false;

    if(IS_SET(obj->extra_flags, ITEM_GLOW) ||
            (GET_ITEM_TYPE(obj) == ITEM_LIGHT && obj->value[3] > 0))
        return true;

    if (!IS_LIGHT(ch->in_room))
        return false;

    return true;
}

bool CAN_SEE(const char_data *s, const char_data *o) {
    if(s == o)
        return true;

    if(GET_INVIS_LEV(o) > GET_TRUST(s))		/* multiple */
        return false;				/* levels of invis */

    if (IS_IMMORTAL(s))
        return true;

    if (!o || s->in_room < 0 || o->in_room < 0)
        return false;

    if (IS_AFFECTED(s, AFF_BLIND))
        return false;

    if(IsUndead(s) && IS_AFFECTED(o, AFF_HOLY_VEIL))
        return false;

    if(IS_SET(o->mob_act, ACT_LURKER))		// mortals can't see lurkers
        return false;

    if (IS_AFFECTED(s, AFF_GREAT_SIGHT))
        return true;

    if (IS_AFFECTED(o, AFF_HIDE))
        return false;

    if (IS_AFFECTED(s, AFF_TRUE_SIGHT))
        return true;

    if (IS_AFFECTED(o, AFF_INVISIBLE) && !IS_AFFECTED(s, AFF_DETECT_INVISIBLE))
        return false;

    if(IS_AFFECTED(o, AFF_MASQUERADE) && IS_NPC(s))
        return false;

    if(IS_AFFECTED(s, AFF_INFRAVISION))
        return true;

    if (IS_DARK(s->in_room) || IS_DARK(o->in_room))
        return false;

    return true;
}


bool exit_ok(room_direction_data *exit, room_data **rpp) {
    room_data* rp = NULL;

    if (exit)
        rp = real_roomp(exit->to_room);

    if(rpp)
        *rpp = rp;

    return rp != NULL;
}

bool CAN_GO(room_data* rp, int door) {
    room_direction_data*	exit = 0;

    return rp && (exit = EXIT(rp, door)) &&
           real_roomp(exit->to_room) && !IS_SET(exit->exit_info, EX_CLOSED);
}

bool CAN_GO_HUMAN(room_data* rp, int door) {
    room_direction_data*	exit = 0;

    return rp && (exit = EXIT(rp, door)) &&
           real_roomp(exit->to_room) && !IS_SET(exit->exit_info, EX_LOCKED);
}

bool WeaponImmune(char_data *ch) {
    return (IS_SET(ch->immune, IMM_NONMAG) ||
	    IS_SET(ch->immune, IMM_PLUS1) ||
	    IS_SET(ch->immune, IMM_PLUS2) ||
	    IS_SET(ch->immune, IMM_PLUS3) ||
	    IS_SET(ch->immune, IMM_PLUS4));
}

bool IsImmune(char_data *ch, int bit) {
    return IS_SET(ch->immune, bit);
}

bool IsResist(char_data *ch, int bit) {
    // only resistant if NOT immune
    return IS_SET(ch->resist, bit) && !IS_SET(ch->immune, bit);
}

bool IsSusc(char_data *ch, int bit) {
    return IS_SET(ch->susc, bit);
}

void WriteToImmort(const char *str, int level) {
    char buf[500];
    descriptor_data *i;

    if (str)
        snprintf(buf, sizeof(buf), "[%s]\n\r",str);
    EACH_DESCRIPTOR(i) {
        char_data* tmp_char = FindChar(i->character);
        if ((i->connected == CON_PLAYING) && tmp_char && (IS_GOD(tmp_char)) &&
                (GET_TRUST(tmp_char) >= level) &&
                (!IS_SET(tmp_char->channels, COM_LOG)))
            write_to_q(buf, &i->output);
    } END
}

static	char	print_buffer[MAX_STRING_LENGTH];

int print_log(const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    log(print_buffer);

    return len;
}

int print_see_log(char_data* ch, const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    WriteToImmort(print_buffer, ch->invis_level);
    slog(print_buffer);

    return len;
}

int print_slog(const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    slog(print_buffer);

    return len;
}

int print_ch(char_data* ch, const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    send_to_char(print_buffer, ch);

    return len;
}

int print_room(int room, const char* fmt, ...) {
    va_list	args;
    int		len;

    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);

    send_to_room(print_buffer, room);

    return len;
}

/* writes a string to the log */
void log(const char *str) {
    char buf[500];
    descriptor_data *i;

    slog(str);

    if(!descriptor_list.empty()) {
        snprintf(buf, sizeof(buf), "[%s]\n\r",str);

        EACH_DESCRIPTOR(i) {
            char_data* tmp_char = FindChar(i->character);
            if (i->connected == CON_PLAYING &&
                    tmp_char &&
                    IS_GOD(tmp_char) &&
                    (!IS_SET(tmp_char->channels, COM_LOG)))
                write_to_q(buf, &i->output);
	} END
    }
}

void slog(const char *str) {
    time_t ct;
    tm *tm;

    ct = time(0);
    tm = localtime(&ct);
    fprintf(stderr, "%02d%02d.%02d%02d :: %s\n",
            tm->tm_mon + 1, tm->tm_mday, tm->tm_hour, tm->tm_min, str);
}

/* Calculate the REAL time passed over the last t2-t1 centuries (secs) */
time_info_data real_time_passed(time_t t2, time_t t1) {
    long secs;
    time_info_data now;

    secs = (long) (t2 - t1);

    now.hours = (secs/SECS_PER_REAL_HOUR) % 24;	/* 0..23 hours */
    secs -= SECS_PER_REAL_HOUR*now.hours;

    now.day = (secs/SECS_PER_REAL_DAY);	/* 0..34 days  */
    secs -= SECS_PER_REAL_DAY*now.day;

    now.month = -1;
    now.year  = -1;

    return now;
}

/* Calculate the MUD time passed over the last t2-t1 centuries (secs) */
time_info_data mud_time_passed(time_t t2, time_t t1) {
    long secs;
    time_info_data now;

    secs = (long) (t2 - t1);

    now.hours = (secs/SECS_PER_MUD_HOUR) % 24; /* 0..23 hours */
    secs -= SECS_PER_MUD_HOUR*now.hours;

    now.day = (secs/SECS_PER_MUD_DAY) % 35; /* 0..34 days  */
    secs -= SECS_PER_MUD_DAY*now.day;

    now.month = (secs/SECS_PER_MUD_MONTH) % 17; /* 0..16 months */
    secs -= SECS_PER_MUD_MONTH*now.month;

    now.year = (secs/SECS_PER_MUD_YEAR); /* 0..XX? years */

    return now;
}

time_info_data age(const char_data *ch) {
    time_info_data player_age;

    player_age = mud_time_passed(time(0),ch->birth);

    player_age.year += 17;	/* All players start at 17 */

    return player_age;
}

bool in_group (char_data *ch1, char_data *ch2) {
    /*
      three possibilities ->
      1.  char is char2's master
      2.  char2 is char's master
      3.  char and char2 follow same.
     
     
      otherwise not true.
     
      */
    if (ch1 == ch2)
        return true;

    if ((!ch1) || (!ch2))
        return false;

    if ((!ch1->master) && (!ch2->master))
        return false;

    if (ch2->master && IS_AFFECTED(ch2, AFF_GROUP) && (ch1->Ident() == ch2->master))
        return true;

    if (ch1->master && IS_AFFECTED(ch1, AFF_GROUP) && (ch2->Ident() == ch1->master))
        return true;

    if (ch2->master && ch1->master
            && IS_AFFECTED(ch1, AFF_GROUP)
            && (ch1->master == ch2->master))
        return true;

    if (MOUNTED(ch1) == ch2->Ident() || RIDDEN(ch1) == ch2->Ident())
        return true;

    return false;

}


/*
  more new procedures
*/

bool access_check(char_data* ch, char* file) {
    if((GET_TRUST(ch) < TRUST_LORD) && index(file, '/')) {
        print_ch(ch, "Illegal file name: %s\n\r", file);
        return true;
    }

    return false;
}

void RoomSave(char_data *ch, int start, int end, const char *fname) {
    char temp[2048], buf[80];
    int rstart, rend, i, j, x;
    size_t k;
    vector<extra_descr_data>::iterator exptr;
    FILE *fp;
    room_data	*rp;
    room_direction_data	*rdd;

    snprintf(buf, sizeof(buf),  "world/%s", fname ? fname : GET_IDENT(ch).c_str());

    if ((fp = fopen(buf,"w")) == NULL) {
        send_to_char("Can't write to disk now..try later \n\r",ch);
        return;
    }

    rstart = start;
    rend = end;

    if (rstart <= -1 || rend <= -1) {
        send_to_char("I don't know those room #s.  make sure they are all\n\r",ch);
        send_to_char("contiguous.\n\r",ch);
        fclose(fp);
        return;
    }

    send_to_char("Saving\n\r",ch);

    for (i=rstart;i<=rend;i++) {
        rp = real_roomp(i);
        if (rp==NULL)
            continue;

        /*
           strip ^Ms from description
           */
        x = 0;

        if (!rp->description)
            rp->description = str_dup("Empty");

        for (k = 0; k <= strlen(rp->description); k++) {
            if (rp->description[k] != 13)
                temp[x++] = rp->description[k];
        }
        temp[x] = '\0';

        fprintf(fp,"#%ld\n%s~\n%s~\n",rp->number,rp->name.c_str(),temp);

        if (!rp->tele_targ) {
            fprintf(fp,"%d %ld %d",rp->zone, rp->room_flags, rp->sector_type);
        } else {
            if (!IS_SET(TELE_COUNT, rp->tele_mask)) {
                fprintf(fp, "%d %ld -1 %d %d %ld %d", rp->zone, rp->room_flags,
                        rp->tele_time, rp->tele_targ,
                        rp->tele_mask, rp->sector_type);
            } else {
                fprintf(fp, "%d %ld -1 %d %d %ld %d %d", rp->zone, rp->room_flags,
                        rp->tele_time, rp->tele_targ,
                        rp->tele_mask, rp->tele_cnt, rp->sector_type);
            }
        }
        if ((rp->sector_type == SECT_WATER_NOSWIM) ||
                (rp->sector_type == SECT_UNDERWATER)) {
            fprintf(fp," %d %d",rp->river_speed,rp->river_dir);
        }

        if (rp->room_flags & TUNNEL) {
            fprintf(fp, " %d ", (int)rp->moblim);
        }

        fprintf(fp,"\n");

        for (j=0;j<6;j++) {
            rdd = rp->dir_option[j];
            if (rdd) {
                fprintf(fp,"D%d\n",j);

                if (rdd->general_description) {
                    if (strlen(rdd->general_description) > 0)
                        x = 0;

                    for (k = 0; k <= strlen(rdd->general_description); k++) {
                        if (rdd->general_description[k] != 13)
                            temp[x++] = rdd->general_description[k];
                    }
                    temp[x] = '\0';

                    fprintf(fp,"%s~\n", temp);
                } else {
                    fprintf(fp,"~\n");
                }

                if (rdd->keyword) {
                    if (strlen(rdd->keyword)>0)
                        fprintf(fp, "%s~\n",rdd->keyword.c_str());
                } else {
                    fprintf(fp, "~\n");
                }

                fprintf(fp, "%lud %ld %ld\n",
                        rdd->exit_info & ~EX_CLOSED,
			rdd->key,
			rdd->to_room);
            }
        }

        /*
           extra descriptions..
           */

        for (exptr = rp->ex_descriptions.begin() ;
                exptr != rp->ex_descriptions.end() ;
                exptr++) {
            const char*	desc = 0;
            x = 0;

            for(desc = (*exptr).description.c_str() ; *desc ; desc++)
                if(*desc != '\r')
                    temp[x++] = *desc;
            temp[x] = '\0';

            fprintf(fp,"E\n%s~\n%s~\n", (*exptr).keyword.c_str(), temp);
        }

        fprintf(fp,"S\n");
    }

    fclose(fp);
    send_to_char("\n\rDone\n\r",ch);
}


void RoomLoad(char_data *ch, int start, int end, const char *fname) {
    FILE *fp;
    bool found = false;
    int x;
    long vnum;
    char buf[256], *ptr;
    room_data *rp, *dummy;

    snprintf(buf, sizeof(buf),  "world/%s", fname ? fname : GET_IDENT(ch).c_str());

    if ((fp = fopen(buf,"r")) == NULL) {
        send_to_char("You don't appear to have an area...\n\r",ch);
        return;
    }

    send_to_char("Searching and loading rooms\n\r",ch);

    while ((!found) && ((x = feof(fp)) != true)) {

        if(!(ptr = fgets(buf, sizeof(buf), fp)))
            break;

        if(*ptr == '#') {
            ptr++;
            if(!parse_number(buf, "vnum", vnum, (const char**) &ptr, &vnum)) {
                log("while looking for next room");
                continue;
            }

            if ((vnum >= start) && (vnum <= end)) {
                if (vnum == end)
                    found = true;

                if ((rp=real_roomp(vnum)) == 0) { /* empty room */
                    rp = new room_data;
                    room_enter(vnum, rp);
                    send_to_char("+",ch);
                } else {
                    if (!rp->people.empty()) {
                        act("$n reaches down and scrambles reality.",
                            false, ch, NULL, FindChar(rp->people.back()),
                            ACT_TO_CHAR | TO_ROOM);
                    }
                    cleanout_room(rp);
                    send_to_char("-",ch);
                }

                rp->number = vnum;
                load_one_room(fp, rp);

            } else {
                send_to_char(".",ch);
                /*  read w/out loading */
                dummy = new room_data;
                dummy->number = vnum;
                load_one_room(fp, dummy);
                delete dummy;
            }
        } else if(!strncmp(ptr, "$~", 2))
            break;
        else {
            if((ptr = strchr(buf, '\n')) != 0)
                *ptr = 0;
            print_ch(ch, "after #%ld, skipping: \"%s\"\n\r", vnum, buf);
        }
    }
    fclose(fp);

    if (!found) {
        send_to_char("\n\rThe room number(s) that you specified could not all be found.\n\r",ch);
    } else {
        send_to_char("\n\rDone.\n\r",ch);
    }

}

bool IsHumanoid(char_data *ch) {
    /* these are all very arbitrary */

    switch(GET_RACE(ch)) {
    case RACE_HUMAN:
    case RACE_ELF:
    case RACE_DWARF:
    case RACE_HOBBIT:
    case RACE_GNOME:
    case RACE_LYCANTH:
    case RACE_HALFELF:
    case RACE_HALFORC:
    case RACE_OGRE:
    case RACE_GIANT:
    case RACE_TROLL:
    case RACE_ORC:
    case RACE_GOBLIN:
    case RACE_UNDEAD:
    case RACE_UNDERWORLD:
    case RACE_HEAVEN:
    case RACE_DROW:
    case RACE_ENFAN:
    case RACE_MINOTAUR:
    case RACE_CYCLOPS:
    case RACE_MINDFLAYER:
    case RACE_SKEXIE:
    case RACE_TROGLODYTE:
    case RACE_GNOLL:
    case RACE_QUICKLING:
    case RACE_HALFBREED:
    case RACE_KOBOLD:
    case RACE_GITHYANKI:
    case RACE_HALFOGRE:
    case RACE_VAMPIRE:
        return true;
        break;

    default:
        return false;
        break;
    }

}

bool IsAnimal(char_data *ch) {

    switch(GET_RACE(ch)) {
    case RACE_REPTILE:
    case RACE_INSECT:
    case RACE_AVIAN:
    case RACE_MARINE:
    case RACE_AMPHIBIAN:
    case RACE_CARNIVORE:
    case RACE_HERBIVORE:
    case RACE_OMNIVORE:
    case RACE_RODENT:
        return true;
        break;
    default:
        return false;
        break;
    }

}

bool IsLarge(char_data *ch) {
    if(IsGiantish(ch))
        return true;

    switch(GET_RACE(ch)) {
    case RACE_OGRE:
    case RACE_TROLL:
        return true;
        break;
    default:
        return false;
        break;
    }
}

bool IsGiantish(char_data *ch) {

    switch(GET_RACE(ch)) {
    case RACE_GIANT:
    case RACE_DRAGON:
    case RACE_PATRYN:
    case RACE_TYTAN:
    case RACE_CYCLOPS:
    case RACE_HEAVEN:
        return true;
        break;
    default:
        return false;
        break;
    }

}

bool IsUndead(const char_data *ch) {

    switch(GET_RACE(ch)) {
    case RACE_GHOST:
    case RACE_UNDEAD:
    case RACE_VAMPIRE:
        return true;
        break;
    default:
	return IsVampire(ch);
        break;
    }

}

bool IsOoze(char_data *ch) {
    switch (GET_RACE(ch)) {
    case RACE_SLIME:
        return true;
        break;
    default:
        return false;
        break;
    }

}

bool IsLycanthrope(char_data *ch) {
    switch (GET_RACE(ch)) {
    case RACE_LYCANTH:
        return true;
        break;
    default:
        return false;
        break;
    }

}

bool IsDiabolic(char_data *ch) {

    switch(GET_RACE(ch)) {
    case RACE_PLANAR:
    case RACE_UNDERWORLD:
        return true;
        break;
    default:
        return false;
        break;
    }

}

bool IsReptile(char_data *ch) {
    switch(GET_RACE(ch)) {
    case RACE_AMPHIBIAN:
    case RACE_REPTILE:
    case RACE_DRAGON:
        return true;
        break;
    default:
        return false;
        break;
    }
}

// you're vampiric if any of your forms is...
bool IsVampire(const char_data* ch) {
    while(ch) {
        if(GET_RACE(ch) == RACE_VAMPIRE)
            return true;
        ch = FindChar(ch->orig);
    }

    return false;
}

bool HasHands(char_data *ch) {
    if (IsHumanoid(ch))
        return true;
    if (IsLycanthrope(ch))
        return true;
    if (IsDiabolic(ch))
        return true;
    // IsUndead is not used, since this is the one case where vampire form
    // is relevant.  All other cases should include vampires alternate forms.
    switch(GET_RACE(ch)) {
    case RACE_GOLEM:
    case RACE_GHOST:
    case RACE_UNDEAD:
    case RACE_VAMPIRE:
        return true;
        break;
    default:
        return false;
        break;
    }
    return false;
}

bool IsPerson(char_data *ch) {

    switch(GET_RACE(ch)) {
    case RACE_HUMAN:
    case RACE_ELF:
    case RACE_DWARF:
    case RACE_HOBBIT:
    case RACE_GNOME:
    case RACE_LYCANTH:
    case RACE_HALFELF:
    case RACE_HALFORC:
    case RACE_OGRE:
    case RACE_TROLL:
    case RACE_DRAGON:
    case RACE_HALFOGRE:
        return true;
        break;

    default:
        return false;
        break;

    }

}


bool IsFeathered(char_data *ch) {
    switch(GET_RACE(ch)) {
    case RACE_SKEXIE:
    case RACE_AVIAN:
        return true;
        break;
    default:
        return false;
        break;
    }
}

bool IsExtraPlanar(char_data *ch) {
    switch(GET_RACE(ch)) {
    case RACE_PLANAR:
    case RACE_UNDERWORLD:
    case RACE_HEAVEN:
    case RACE_ELEMENTAL:
        return true;
        break;
    default:
        return false;
        break;
    }
}

/* These modifications are designed to make mobs and players more realistic
   with respect to their races. - Rob */

bool IsRacialEnviro(char_data *ch, room_data *from_here,
                   room_data *to_here, int sect) {

    switch(sect) {
    case SECT_HILLS:
    case SECT_MOUNTAIN:
        if(GET_RACE(ch) == RACE_DWARF && from_here->sector_type == sect
                && to_here->sector_type == sect)
            return true;
    case SECT_FOREST:
        if((GET_RACE(ch) == RACE_ELF || GET_RACE(ch) == RACE_HALFELF) &&
                from_here->sector_type == sect && to_here->sector_type == sect)
            return true;
    default:
        return false;
    }
    return false;
}

bool IsEncumbered(char_data *ch, int *encamt) {

    if(IS_CARRYING_W(ch) > CAN_CARRY_W(ch)) {
        *encamt = IS_CARRYING_W(ch) / CAN_CARRY_W(ch);
        return true;
    } else
        return false;
}

void SetHunting(char_data *ch, char_data *tch) {
    int dist;
    int align;

    if(NOTRACK)
        return;

    if(ch->hunt_info)		/* if already hunting, ignore */
        return;

    dist = GET_ALIGNMENT(tch) - GET_ALIGNMENT(ch);
    if (Hates(ch, tch))
        dist *=2;
    if(dist < 0)
        dist = -dist;
    if(dist < 50)
        dist = 50;

    ClearHunt(ch);

    ch->hunt_info =
        path_to_char(ch->in_room, tch, dist, HUNT_THRU_DOORS | HUNT_GLOBAL);

    ch->persist =  GET_MAX_LEVEL(ch);
    align = GET_ALIGNMENT(ch);
    if(align < 0)
        align = -align;
    if(align)
        ch->persist += ch->persist * 1000 / align;

    if (ch->hunt_info && IS_GOD(tch)) {
        print_ch(tch, ">>%s is hunting you from %s\n\r",
                 GET_NAME(ch).c_str(),
                 real_roomp(ch->in_room)->name.c_str());
    }

    queue_mobile_activity(ch);
}


void CallForGuard(char_data *ch, char_data *vict,
                  int lev, int area) {
    int type1, type2;

    if(!vict)
        return;

    switch(area) {
    case MIDGAARD:
        type1 = real_mobile(3060);
        type2 = real_mobile(3069);
        break;
    case NEWTHALOS:
        type1 = real_mobile(3661);
        type2 = real_mobile(3682);
        break;
    case TROGCAVES:
        type1 = real_mobile(21114);
        type2 = real_mobile(21118);
        break;
    case OUTPOST:
        type1 = real_mobile(21138);
        type2 = real_mobile(21139);
        break;
    default:
        type1 = real_mobile(3060);
        type2 = real_mobile(3069);
        break;
    }

    CHAR_IN_ZONE(ch->in_room, i) {
        if (!IS_PC(i) &&
                (i != ch) &&
                !i->fighting &&
                !i->hunt_info &&
                !i->master &&
                number(1, 6) == 1) {
            if (i->nr == type1)
                SetHunting(i, vict);
            else if (i->nr == type2)
                SetHunting(i, vict);
        }
    } END_CIZ;
}

bool StandUp (char_data *ch) {
    if(GET_POS(ch) == POSITION_SITTING ||
            GET_POS(ch) == POSITION_RESTING ||
            GET_POS(ch) == POSITION_SLEEPING) {
        if (ch->hit > (ch->max_hit / 2))
            act("$n quickly stands up.", 1, ch,0,0,TO_ROOM);
        else if (ch->hit > (ch->max_hit / 6))
            act("$n slowly stands up.", 1, ch,0,0,TO_ROOM);
        else
            act("$n gets to $s feet very slowly.", 1, ch,0,0,TO_ROOM);
        send_to_char("You climb to your feet.\n\r", ch);
        SET_POS(ch, POSITION_STANDING);
        return true;
    } else if(GET_POS(ch) == POSITION_STUNNED &&
              !IS_AFFECTED(ch, AFF_PARALYSIS)) {
        act("$n clears his head.", 1, ch, 0, 0, TO_ROOM);
        send_to_char("You clear your head.\n\r", ch);
        return true;
    }

    return false;
}


void FighterMove(char_data *ch) {
    int num;
    char_data* vict = FindChar(ch->fighting);

    if (ch->skills.empty())
        SpaceForSkills(ch);
    num = number(1,4);
    if (num == 2) {
        if (!GET_SKILL(ch, SKILL_BASH))
            SET_SKILL(ch, SKILL_BASH, 10 + GET_MAX_LEVEL(ch)*4);
        do_bash(ch, GET_NAME(vict), 0);
    } else if (num == 1) {
        if ((!IS_SET(ch->mob_act,ACT_WIMPY)) ||
                (number(1,15)==5)) {
            if (!GET_SKILL(ch, SKILL_BERSERK))
                SET_SKILL(ch, SKILL_BERSERK, 10 + GET_MAX_LEVEL(ch)*4);
            do_berserk(ch, "", 0);
        }
    } else if (num == 3) {
        if (ch->equipment[WEAR_ONHAND]) {
            if (!GET_SKILL(ch, SKILL_DISARM))
                SET_SKILL(ch, SKILL_DISARM, 10 + GET_MAX_LEVEL(ch)*4);
            do_disarm(ch, GET_NAME(vict), 0);
        } else {
            if (!GET_SKILL(ch, SKILL_DISARM))
                SET_SKILL(ch, SKILL_DISARM, 60 + GET_MAX_LEVEL(ch)*4);
            do_disarm(ch, GET_NAME(vict), 0);
        }
    } else {
        if (!GET_SKILL(ch, SKILL_KICK))
            SET_SKILL(ch, SKILL_KICK, 10 + GET_MAX_LEVEL(ch)*4);
        do_kick(ch, GET_NAME(vict), 0);
    }
}


void DevelopHatred(char_data *ch, char_data *v) {
    int diff, patience, var;

    if (Hates(ch, v))
        return;

    if (ch == v)
        return;

    diff = GET_ALIGNMENT(ch) - GET_ALIGNMENT(v);
    if(diff < 0)
        diff = -diff;

    diff /= 20;

    if (GET_MAX_HIT(ch)) {
        patience = (int) (100 * ((double) GET_HIT(ch) /
                                 (double) GET_MAX_HIT(ch)));
    } else {
        patience = 10;
    }

    var = number(1,40) - 20;

    if (patience+var < diff)
        AddHated(ch, v);

}

obj_data* HasObject(char_data *ch, int obj_num)
{
    obj_data* obj;

    /*
    equipment too
     */
    for(int j = 1 ; j < MAX_WEAR ; ++j)
       if(0 != (obj = ObjectInTree(FindObject(ch->equipment[j]), obj_num)))
           return obj;

    /* carrying */
    OBJ_IN_GDLIST(i, ch->carrying) {
        if(0 != (obj = ObjectInTree(i, obj_num)))
            break;
    } END;

    return obj;
}

obj_data* ObjectInTree(obj_data* parent, int obj_vnum)
{
    obj_data* obj = 0;

    if(0 == parent)
        return NULL;

    if(ObjVnum(parent) == obj_vnum)
        return parent;

    if(ITEM_TYPE(parent) == ITEM_CONTAINER)
    {
        OBJ_IN_GDLIST(it, parent->contains) {
            if(0 != (obj = ObjectInTree(it, obj_vnum)))
                break;
        } END;
    }

    return obj;
}

char_data *char_holding(obj_data *obj) {
    char_data* carrier;
    obj_data* container;
    if(obj->in_room != NOWHERE)
        return NULL;
    else if ((carrier=FindChar(obj->carried_by)))
        return carrier;
    else if ((carrier=FindChar(obj->equipped_by)))
        return carrier;
    else if ((container=FindObject(obj->in_obj)))
        return char_holding(container);
    else
        return NULL;
}

void RestoreChar(char_data *ch) {

    ch->mana = GET_MAX_MANA(ch);
    ch->hit = GET_MAX_HIT(ch);
    ch->move = GET_MAX_MOVE(ch);
    update_regens(ch, updateAll);
    if (!IS_GOD(ch)) {
        if (GET_COND(ch,THIRST) != -1)
            SET_COND(ch,THIRST, 24);
        if (GET_COND(ch,FULL) != -1)
            SET_COND(ch,FULL,24);
    } else {
        SET_COND(ch,THIRST,-1);
        SET_COND(ch,FULL,-1);
    }

}

bool CheckForBlockedMove(char_data *ch, int cmd,
                        char *arg, int room, int dir, int clss) {

    char buf[256], buf2[256];

    if (cmd>6 || cmd<1)
        return false;

    strncpy(buf,  "The guard humiliates you, and block your way.\n\r",sizeof(buf));
    strncpy(buf2, "The guard humiliates $n, and blocks $s way.",sizeof(buf2));

    if ((IS_NPC(ch) && (IS_POLICE(ch))) || (GET_TRUST(ch) >= TRUST_DEMIGOD) ||
            (IS_AFFECTED(ch, AFF_SNEAK)))
        return false;

    if ((ch->in_room == room) && (cmd == dir+1)) {
        if (!HasClass(ch,clss))  {
            act(buf2, false, ch, 0, 0, TO_ROOM);
            send_to_char(buf, ch);
            return true;
        }
    }
    return false;

}

/*
**  Apply soundproof is for ch making noise
*/
bool apply_soundproof(char_data *ch) {
    room_data *rp;

    if (IS_AFFECTED(ch, AFF_SILENCE)) {
        send_to_char("You are silenced, you can't make a sound!\n\r", ch);
        return true;
    }

    rp = real_roomp(ch->in_room);

    if (!rp)
        return false;

    if (IS_SET(rp->room_flags, SILENCE)) {
        send_to_char("You are in a silence zone, you can't make a sound!\n\r",ch);
        return true;   /* for shouts, emotes, etc */
    }
    return false;

}

bool check_nomagic(char_data* ch, bool noisy) {
    room_data* rp;

    if(IS_IMMORTAL(ch))
        return false;

    if(!(rp = real_roomp(ch->in_room)))
        return false;

    if(IS_SET(rp->room_flags, NO_MAGIC)) {
        if(noisy)
            send_to_room("The magic fades away.\n\r", ch->in_room);
        return true;
    }

    return false;
}

/*
**  check_soundproof is for others making noise
*/
bool check_soundproof(char_data *ch) {
    room_data *rp;

    if (IS_AFFECTED(ch, AFF_SILENCE)) {
        return true;
    }

    rp = real_roomp(ch->in_room);

    if (!rp)
        return false;

    if (IS_SET(rp->room_flags, SILENCE)) {
        return true;   /* for shouts, emotes, etc */
    }
    return false;
}

/*
  returns, extracts, switches etc.. anyone.
*/
void NailThisSucker(char_data *ch) {

    char_data *pers;

    death_cry(ch);

    if (IS_SET(ch->mob_act, ACT_POLYSELF)) {
        /*
         *   take char from storage, to room    
         */
        pers = pop_character(ch);

        char_from_room(pers);
        char_to_room(pers, ch->in_room);
        SwitchStuff(ch, pers);
        extract_char(ch);
        ch = pers;
    }
    extract_char(ch);
}



int get_average_level(char_data* ch) {
    int c, l, i;

    for(i = c = l = 0 ; i <= MAX_LEVEL_IND ; ++i) {
        if(GET_LEVEL(ch, i)) {
            c++;
            l += GET_LEVEL(ch, i);
        }
    }

    return c ? (l / c) : 0;
}


/*** perform align test to see if char can wear this item ***/
/*** the reason for putting this in a seperate routine instead of   ***/
/*** inside MobScavenge() is so that spec_procs such as the janitor ***/
/*** and my trolls :) can make use of it as well. i will submit     ***/
/*** updated versions of their spec_procs right away. ***/

bool can_wear_test(char_data *ch, obj_data *obj) {
    if(IS_IMMORTAL(ch))
        return true;

    if((IS_SET(obj->rest_flags, REST_ANTI_EVIL) && IS_EVIL(ch)) ||
            (IS_SET(obj->rest_flags, REST_ANTI_GOOD) && IS_GOOD(ch)) ||
            (IS_SET(obj->rest_flags, REST_ANTI_NEUTRAL) && IS_NEUTRAL(ch)) ||
            (IS_SET(obj->rest_flags, REST_ANTI_MEN) && (ch->sex == SEX_MALE)) ||
            (IS_SET(obj->rest_flags, REST_ANTI_WOMEN) && (ch->sex == SEX_FEMALE)) ||
            ((GET_RACE(ch) == RACE_VAMPIRE) &&
             (IS_SET(obj->rest_flags, REST_ANTI_EVIL) ||
              IS_SET(obj->extra_flags, ITEM_BLESS))))
        return false;

    return true;
}

void push_character(char_data* ch, char_data* new_ch) {
    char_data* god;
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if(tmp_desc) {
        tmp_desc->character = new_ch->Ident();
        descriptor_data* god_desc;   
        if((god = FindChar(tmp_desc->snoop.snoop_by)) != 0 && (god_desc = FindDescriptor(god->desc)))
            god_desc->snoop.snooping = new_ch->Ident();

        if(tmp_desc->snoop.snooping)
            tmp_desc->snoop.snooping = new_ch->Ident();
    }

    new_ch->desc = ch->desc;
    ch->desc = 0;

    new_ch->orig = ch->Ident();
    ch->curr = new_ch->Ident();

    // move the new character to the front of the list (it's probably
    // in the mob portion of the list right now
    character_list.erase(new_ch);
    character_list.push_front(new_ch);
}

char_data* pop_character(char_data* ch) {
    char_data* new_ch;
    char_data* god;

    if((new_ch = FindChar(ch->orig)) != 0) {
        descriptor_data* tmp_desc = FindDescriptor(ch->desc);
        if(tmp_desc) {
            descriptor_data* god_desc;
            if((god = FindChar(tmp_desc->snoop.snoop_by)) != 0 && (god_desc = FindDescriptor(god->desc)))
                god_desc->snoop.snooping = new_ch->Ident();

            if(tmp_desc->snoop.snooping)
                tmp_desc->snoop.snooping = new_ch->Ident();

            tmp_desc->character = new_ch->Ident();
        }

        new_ch->desc = ch->desc;
        ch->desc = 0;

        ch->orig = 0;
        new_ch->curr = 0;
    }

    return new_ch;
}

/* drop everything a character has in a room.  Typically because they
   quit or dt'd... */
void StuffToRoom(char_data* ch, int in_room) {
    obj_data*	obj;
    int			i;

    for(i = 1 ; i < MAX_WEAR ; ++i) {
        if(ch->equipment[i])
            obj_to_room(unequip_char(ch, i), in_room);
    }

    while(!ch->carrying.empty()) {
        obj = FindObject(ch->carrying.back());
        if (obj) {
            obj_from_char(obj);
            obj_to_room(obj, in_room);
        } else {
            print_log("Bad stuff happening in StuffToRoom with character inventory");
            ch->carrying.pop_back();
        }
    }
}

char* escape(const char* str) {
    static char buf[512];
    char* dst, *end = buf + sizeof(buf) - 2;

    for(dst = buf ; *str && (dst < end) ; str++, dst++) {
        if(*str == '$')
            *dst++ = '$';
        *dst = *str;
    }

    *dst = 0;

    return buf;
}

void ObjFromCorpse(obj_data *c) {
    obj_data *obj;

    // only dump things in the room if it's a pc's corpse
    if(!c->char_vnum) {
        while(!c->contains.empty()) {
            obj = FindObject(c->contains.back());
            if (obj) {
                obj_from_obj(obj);

                char_data* carrier;
                obj_data* container;
                if ((container=FindObject(c->in_obj)))
                    obj_to_obj(obj, container);
                else if ((carrier=FindChar(c->carried_by)))
                    obj_to_room(obj, carrier->in_room);
                else if (c->in_room != NOWHERE)
                    obj_to_room(obj, c->in_room);
            } else {
                print_log("really bad stuff going on with obj_from_corpse");
                c->contains.pop_back();
            }
        }
    }

    extract_obj(c);
}

void gain_exp(char_data *ch, experience_t gain, bool quiet) {
    int i;
    room_data* rp = real_roomp(ch->in_room);

    // no pain, no gain
    if(!rp || IS_SET(rp->room_flags, NO_DEATH)) {
        if(!quiet)
            send_to_char("No pain, no gain!\n\r", ch);
        return;
    }

    if (!IS_IMMORTAL(ch)) {
        if (gain >= 0) {
            if (IS_PC(ch) && (GET_MAX_LEVEL(ch) <= 10))
                gain *= 2;

            gain = min(MaxExpPerKill(ch), gain);

	    experience_t exp = GET_EXP(ch);
            experience_t next = exp + gain;

            if(IS_PC(ch)) {
		bool maxxed = false;

                if(!quiet)
                    print_ch(ch, "You get your share of %ld experience.\n\r",
                             gain);

                for (i = 0; i <= MAX_LEVEL_IND; i++) {
                    int level = GET_LEVEL(ch, i) + 1;
                    experience_t need = (EXP_TO_LEVEL(ch, level) +
					 EXP_TO_LEVEL(ch, level + 1));

                    if (level > 1 && (next > need)) {
			maxxed = true;
                        next = need - 1;
                    }
                }

                if(maxxed) {
                    if(!quiet)
                        send_to_char(
                            "You must go gain before you can gain any more experience.\n\r", ch);
                } else {
                    for(i = 0 ; i <= MAX_LEVEL_IND ; ++i) {
                        int level = GET_LEVEL(ch, i) + 1;

                        if(level > 1 &&
                                (exp < EXP_TO_LEVEL(ch, level)) &&
                                (next >= EXP_TO_LEVEL(ch, level))) {
                            send_to_char(
                                "You have received enough exp to level.\n\r", ch);
                            break;
                        }
                    }
                }
            }

            GET_EXP(ch) = next;
        } else if (gain < 0) {
            GET_EXP(ch) += gain;
            if (GET_EXP(ch) < 0)
                GET_EXP(ch) = 0;
        }
    }

    if(IS_PC(ch)) {
        add_char_to_hero_list(ch);
        equip_align_update(ch);
    }

    if(IS_AFFECTED(ch, AFF_MASQUERADE) && !IS_NEUTRAL(ch))
        bit_affect_from_char(ch, AFF_MASQUERADE);
}

bool check_convict(char_data* ch, char_data* keeper) {
    if(IS_SET(ch->flags, PLR_PKILLER)) {
        if(keeper) {
            act("You look pointedly between $N and a poster on the wall.",
                true, keeper, NULL, ch, TO_CHAR);
            act("$n looks pointedly between you and a poster on the wall.",
                true, keeper, NULL, ch, TO_VICT);
            act("$n looks pointedly between $N and a poster on the wall.",
                true, keeper, NULL, ch, TO_NOTVICT);
        }

        if(number(1, 100) < 10)
            launch_hunter(GET_MAX_LEVEL(ch));

        return true;
    }

    return false;
}

void launch_hunter(int level) {
    class hunter_info {
    public:
        int		level;
        int		vnum;
    };
    static hunter_info hunters[] =
        {
            { 10,		MOB_FIRST_HUNTER + 0 },
            { 20,		MOB_FIRST_HUNTER + 1 },
            { 30,		MOB_FIRST_HUNTER + 2 },
            { 40,		MOB_FIRST_HUNTER + 3 },
            { 50,		MOB_FIRST_HUNTER + 4 },
            { 60,		MOB_FIRST_HUNTER + 5 },
            { 70,		MOB_FIRST_HUNTER + 6 },
            { 80,		MOB_FIRST_HUNTER + 7 },
            { 90,		MOB_FIRST_HUNTER + 8 },
            { 100,		MOB_FIRST_HUNTER + 9 },
            { 0,		0 }
        };
    hunter_info* hunter;
    room_data* rp;
    char_data* mob;

    for(hunter = hunters ; hunter->level && hunter->level < level ; hunter++)
        ;

    if(!hunter->level)
        return;

    if((rp = real_roomp(GUARD_HALL)) == NULL) {
        log("No guard hall for bounty hunters");
        return;
    }

    if((mob = make_mobile(hunter->vnum, VIRTUAL)) == NULL) {
        print_log("Problem loading bounty hunter: %d", hunter->vnum);
        return;
    }

    char_to_room(mob, GUARD_HALL);
    act("You hear a soft 'pop!'", false, mob, NULL, NULL, TO_ROOM);

    print_log("Launching bounty hunter %d", hunter->vnum);
}

experience_t total_exp(int level) {
    int		i;
    experience_t exp;

    for(i = 1, exp = 0 ; i <= level ; ++i)
        exp += EXP_TO_LEVEL(NULL, i);

    return exp;
}

int MultiScale(char_data* ch) {
    return 1;
}

int LearnModifier(const char_data *ch, int skillno) {
    int		i;
    spell_info*	info;
    int		mod = 100;
    int		race = GET_RACE(real_character(ch));

    if(!(info = spell_by_number(skillno)))
        return 0;

    /* find the most appropriate class */
    for(i = 0 ; i < NCLASS ; ++i) {
        if(info->min_level[i] > 0 &&
                (GET_HIGH_LEVEL(ch, i) >= info->min_level[i]) &&
                race_info[race].class_mod[i] < mod) {
            mod = race_info[race].class_mod[i];
        }
    }

    /* multi's don't do anything as well as singles :) */
    mod += 10 * (HowManyClasses(ch) - 1);

    return mod;
}

int SkillCap(char_data* ch, int sknum) {
    spell_info*	info = spell_by_number(sknum);
    int		cap = IS_SET(info->targets, TAR_SKILL) ? MaxSkill : MaxSpell;

    cap -= LearnModifier(ch, sknum);

    cap = max(cap, 0);

    switch(GET_RACE(ch)) {
    case RACE_ELF:
        if(sknum == SKILL_ARCHERY && HasClass(ch, CLASS_RANGER))
            cap = max(10, cap);
        break;
    case RACE_DWARF:
        if(sknum == SKILL_FORGE && HasClass(ch, CLASS_WARRIOR))
            cap = max(10, cap);
        break;
    case RACE_HOBBIT:
        if(sknum == SKILL_THROW && HasClass(ch, CLASS_THIEF))
            cap = max(10, cap);
        break;
    case RACE_HALFORC:
        if(sknum == SKILL_BACKSTAB && HasClass(ch, CLASS_THIEF))
            cap = max(20, cap);
        break;
    }

    return cap;
}

experience_t EXP_TO_LEVEL(char_data* ch, int level) {
    static experience_t*	cache = 0;
    static experience_t		max_cache = 0;

    if(max_cache == 0) {
        int	max = 128;

        cache = new experience_t[max];

        while(max_cache < max) {
            cache[max_cache] = (max_cache * max_cache *
                                (-75 + max_cache * (100 + max_cache)));
            max_cache++;
        }
    }

    if(level >= max_cache)
        return (level * level *
                (-75 + level * (100 + level))) * MultiScale(ch);

    return cache[level] * MultiScale(ch);
}


bool travel_check(char_data* ch, char_data* vict) {
    room_data* rp;

    if( !CAN_SEE( ch, vict ) || GET_TRUST( ch ) < GET_TRUST( vict ) )
        return false;

    if(!(rp = real_roomp(ch->in_room)) ||
            IS_SET(rp->room_flags, NO_TRAVEL_OUT))
        return false;

    if(ch->in_room == vict->in_room)
	return false;

    if(!(rp = real_roomp(vict->in_room)) ||
            IS_SET(rp->room_flags, NO_TRAVEL_IN) ||
            (IS_SET(rp->room_flags, IMMORT_RM) &&
             !IS_GOD(ch)) ||
            (IS_SET(rp->room_flags, TUNNEL) &&
             (MobCountInRoom(rp)>rp->moblim)) ||
            (IS_SET(ch->mob_act, ACT_HUGE) &&
             IS_SET(rp->room_flags, INDOORS)))
        return false;

    return true;
}

bool track_to_room(char_data* ch, int room_nr,
                  int depth, int flags) {
    if(ch->hunt_info) {
        if(ch->hunt_info->dest == room_nr)
            return false;
        path_kill(ch->hunt_info);
    }

    ch->hunt_info = path_to_room(ch->in_room, room_nr, depth, flags);
    ch->persist = depth;

    return true;
}

bool track_to_char(char_data* ch, char_data* vict,
                  int depth, int flags) {
    if(ch->hunt_info) {
        if(ch->hunt_info->victim == vict->Ident())
            return false;
        path_kill(ch->hunt_info);
    }

    ch->hunt_info = path_to_char(ch->in_room, vict, depth, flags);
    ch->persist = depth;

    return true;
}

int GetRealLevel(char_data* ch) {
    return GET_MAX_LEVEL(real_character(ch));
}

time_t file_mtime(const char* fname) {
    struct stat         sbuf;

    if(stat(fname, &sbuf))
        return 0;

    return sbuf.st_mtime;
}

bool is_light(room_data* rp) {
    int		amb = 0;

    if(!IS_SET(rp->room_flags, INDOORS)) {
        amb = ambient_light;
        if(rp->sector_type == SECT_FOREST ||
                rp->sector_type == SECT_UNDERWATER)
            amb /= 2;
    }

    return (rp->light + amb) > 0;
}

bool indoors(char_data* ch) {
    room_data* rp = real_roomp(ch->in_room);

    return (!rp ||
            IS_SET(rp->room_flags, INDOORS) ||
            rp->sector_type == SECT_INSIDE ||
            rp->sector_type == SECT_UNDERWATER);
}

void WAIT_STATE(char_data* ch, int cycle) {
    assert(cycle > 0);

    // if we're connected, don't decrease wait state, make
    //	sure we move it further out if anything
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if(tmp_desc) {
        if(cycle < tmp_desc->wait)
            cycle = tmp_desc->wait;
        else
            tmp_desc->wait = cycle;
    }

    // if we're in combat, just reschedule the combat proc at
    //	the appropriate time
    if(ch->timers[COMBAT_TIMER]) {
        int	next = next_combat(ch);

        // allow for long commands
        if(next < cycle)
            next = cycle;

        // fix up the command wait state if combat will happen
        //  later than command
        else if(tmp_desc && next > cycle)
            tmp_desc->wait = next;

        // if queued already, unqueue it
        event_t* temp;
        FindTypedEvent(ch->timers[COMBAT_TIMER], temp);
        if(temp && temp->queued())
            temp->cancel();

        // requeue it at an appropriate time
        if (temp)
            temp->queue(next_pulse(next));
    }
}

bool IS_POLICE(char_data* ch) {
    switch(MobVnum(ch)) {
    case 3060:
    case 3069:
    case 3067:
        return true;
    }

    return false;
}

void update_hostname(descriptor_data* desc) {
    char_data*	ch;
    char_data* tmp_ch = FindChar(desc->character);
    if(!tmp_ch || !(ch = real_character(tmp_ch)))
        return;

    ch->hostname = desc->hostname;
}

void check_hostname(descriptor_data* d) {
    char_data* tmp_ch = FindChar(d->character);
    if(tmp_ch && tmp_ch->hostname != d->hostname) {
        if(tmp_ch->hostname)
            print_ch(tmp_ch, "\n\rLast connected from: %s\n\r",
                     tmp_ch->hostname.c_str());

        update_hostname(d);
    }
}

bool wilderness(char_data *ch) {
    room_data* rp = real_roomp(ch->in_room);

    if(!rp)
        return false;

    switch (rp->sector_type) {
    case SECT_FIELD:
    case SECT_FOREST:
    case SECT_HILLS:
    case SECT_MOUNTAIN:
    case SECT_DESERT:
        return true;
    default:
        return false;
    }
}

bool underwater(char_data *ch) {
    room_data* rp = real_roomp(ch->in_room);

    if(!rp)
        return false;

    switch (rp->sector_type) {
    case SECT_UNDERWATER:
        return true;
    default:
        return false;
    }
}

void ClearHunt (char_data *ch) {
    if(ch->hunt_info) {
        path_kill(ch->hunt_info);
        ch->hunt_info = 0;
    }
}

string_block wizlist;

void boot_players(const char* dir) {
    /* generate index table for the player file */
#define GODS_PER_LEVEL 5
    static struct wiz_info {
        const char* title;
        int number;
        sstring_t members[GODS_PER_LEVEL];
    }
    wizards[] =
        {
            {	"Immortal" 	},
            {	"Creator" 	},
            {	"Saint" 	},
            {	"Demi-God" 	},
            {	"Lesser God" 	},
            {	"God" 		},
            {	"Greater God" 	},
            {	"Lord" 		},
            {	"Implementor" 	},
            {	"Supreme Taco" 	},
            {	(const char*) 0		}
        };

    char_data* ch;
    PlayerDir* pd;
    wiz_info* ptr;
    char buf[256];
    int i, max;
    int count_by_version[PLAYER_VERSION + 1];
    extern long file_version;

    for(i = 0 ; i <= PLAYER_VERSION ; ++i)
        count_by_version[i] = 0;

    if(!(pd = OpenPlayers(dir))) {
        perror(dir);
        exit(1);
    }

    while((ch = ReadPlayer(pd, READ_ALL | READ_DO_COUNT)) != 0) {
        player_count++;
        count_by_version[file_version]++;

        if(IS_GOD(ch)) {
            ptr = wizards + GET_TRUST(ch);

            if(ptr->number >= GODS_PER_LEVEL)
                print_log("Too many gods at level %d", GET_TRUST(ch));
            else {
                char* line;
                int len = strlen(GET_NAME(ch)) + strlen(GET_TITLE(ch)) + 4;

                line = new char[len];

#ifndef USE_GC
                mm_perm(line, 1);
#endif

                snprintf(line, len, "%s %s\n\r", GET_NAME(ch).c_str(), GET_TITLE(ch).c_str());
                ptr->members[ptr->number++] = line;
                delete[] line;
            }
        } else {
            add_char_to_hero_list(ch);
            add_char_to_legend_list(ch);
        }
        extract_char(ch);
        purge_deleted();
    }

    ClosePlayers(pd);

    for(i = 0 ; i < PLAYER_VERSION + 1 ; ++i)
        if(count_by_version[i]) {
            print_log("Version %d player files: %d",
                      i, count_by_version[i]);
        }

    for(ptr = &wizards[MAX_TRUST] ; ptr >= wizards ; ptr--) {
        if(ptr->number > 0) {
            wizlist.append("\n\r");

            snprintf(buf, sizeof(buf),  "%s%s (%d) [%d]\n\r",
                     (const char*) ptr->title, (ptr->number > 1) ? "s" : "",
                     (int) (ptr - wizards), ptr->number);
            wizlist.center(buf, 78);

            for(i = 0 ; i < ptr->number ; ++i)
                wizlist.center(ptr->members[i], 78);
        }
    }

    wizlist.append("\n\r");

    max = 0;
    for(i = 0; i <= 9; i++)
        max += wizards[i].number;

    snprintf(buf, sizeof(buf),  "Total Immortals: %d\n\r", max);
    wizlist.center(buf, 78);

    wizlist.append("\n\r");
}

int GetDamage(obj_data *w, char_data *ch) {
    int ave;
    char_data*	victim = FindChar(ch->fighting);

    /*
       return the average damage of the weapon, with plusses.
       */

    switch(w->type_flag) {
    case ITEM_WEAPON:
    case ITEM_MISSILE:
        ave = (int) (((double) w->value[2]/2.0 + 0.5) *
                     (double) w->value[1]);
        break;

    case ITEM_FIREWEAPON:
        ave = w->value[2];
        break;

    default:
        ave = 0;
    }

    ave += GetDamBonus(w);

    /*
       check for immunity:
       */
    if (victim) {
        ave = PreProcDam(victim, ITEM_TYPE(w), ave);
        ave = WeaponCheck(ch, victim, ITEM_TYPE(w), ave, w);
    }
    return ave;
}

int GetDamBonus(obj_data *w) {
    int tot=0;

    /* return the damage bonus from a weapon */
    for(unsigned int j=0; j<w->affected.size(); j++) {
        if (w->affected[j].location == APPLY_DAMROLL ||
                w->affected[j].location == APPLY_HITNDAM) {
            tot += w->affected[j].modifier;
        }
    }
    return tot;
}

int GetHandDamage(char_data *ch) {
    int num, size, ave;
    char_data*	victim = FindChar(ch->fighting);

    /*
       return the hand damage of the weapon, with plusses.
       dam += dice(ch->damnodice, ch->damsizedice);
      
       */

    num  = ch->damnodice;
    size = ch->damsizedice;

    ave = (int) (((double) size/2.0 + 0.5) * (double) num);

    /*
       check for immunity:
       */
    if (victim) {
        ave = PreProcDam(victim, TYPE_HIT, ave);
        ave = WeaponCheck(ch, victim, TYPE_HIT, ave, NULL);
    }
    return ave;
}

int GetArmor(obj_data* armor, char_data* ch) {
    int	ac = 0;

    if(IS_SET(armor->wear_flags, ITEM_WEAR_BODY))
        ac = 3 * armor->value[0];
    else if(IS_SET(armor->wear_flags, ITEM_WEAR_HEAD))
        ac = 2 * armor->value[0];
    else if(IS_SET(armor->wear_flags, ITEM_WEAR_LEGS))
        ac = 2 * armor->value[0];
    else if(IS_SET(armor->wear_flags, ITEM_WEAR_FEET))
        ac = armor->value[0];
    else if(IS_SET(armor->wear_flags, ITEM_WEAR_HANDS))
        ac = armor->value[0];
    else if(IS_SET(armor->wear_flags, ITEM_WEAR_ARMS))
        ac = armor->value[0];
    else if(IS_SET(armor->wear_flags, ITEM_WEAR_OFFHAND))
        ac = armor->value[0];

    for(unsigned int j = 0 ; j < armor->affected.size() ; j++) {
        if (armor->affected[j].location == APPLY_AC)
            ac -= armor->affected[j].modifier;
    }

    return ac;
}

void appear(char_data *ch) {
    if(IS_AFFECTED(ch, AFF_INVISIBLE)) {
        bit_affect_from_char(ch, AFF_INVISIBLE);
        send_to_char("You fade into sight.\n\r", ch);
        act("$n fades into sight.", true, ch, NULL, 0, TO_ROOM);
    }
}

void unmeditate(char_data* ch) {
    if(IS_AFFECTED(ch, AFF_MEDITATE)) {
        bit_affect_from_char(ch, AFF_MEDITATE);
        send_to_char("You enter a more conscious state.\n\r", ch);
    }
}

void unsneak(char_data* ch) {
    if(IS_AFFECTED(ch, AFF_SNEAK)) {
        bit_affect_from_char(ch, AFF_SNEAK);
        send_to_char("You stop sneaking around.\n\r", ch);
    }
}

void unhide(char_data* ch) {
    if(IS_AFFECTED(ch, AFF_HIDE)) {
        bit_affect_from_char(ch, AFF_HIDE);

        act("Your actions reveal you from hiding.",
            true,ch,0,0,TO_CHAR);
        act("You notice $n as they step from the shadows.",
            true,ch,0,0,TO_ROOM);
    }
}

char_data* FindAnnoy(char_data* ch) {
    int count;
    room_data* rp;
    char_data* tar = 0;

    /* if we aren't in a room, obviously no other victims */
    if(!(rp = real_roomp(ch->in_room)))
        return NULL;

    /* if we're the only one in the room, don't bother */
    if(rp->mob_count <= 1)
        return NULL;

    /* if we're blind, don't bother */
    if(IS_AFFECTED(ch, AFF_BLIND))
        return NULL;

    /* if we don't have special vision and rooms dark, punt */
    if(!IS_AFFECTED(ch, AFF_TRUE_SIGHT | AFF_GREAT_SIGHT | AFF_INFRAVISION)
            && is_dark(rp))
        return NULL;

    /* count possibilities */
    count = 0;
    CHAR_IN_GDLIST(tar2, rp->people) {
        if(ch != tar2 && CAN_SEE(ch, tar2) && !IS_NPC(tar2) && !IS_IMMORTAL(tar2))
            count++;
    } END;

    // if we can't find any, just punt
    if(!count)
        return NULL;

    // pick a random target
    count = number(1, count);

    CHAR_IN_GDLIST(tmp, rp->people) {
        if(ch != tmp && CAN_SEE(ch, tmp) && !IS_NPC(tmp) && !IS_IMMORTAL(tmp)) {
            tar=tmp;
            if(count-- >= 0)
                break;
        }
    } END;

    return tar;
}

bool IsCorpse(obj_data* obj) {
    return (obj->type_flag == ITEM_CONTAINER &&
            obj->value[3] != 0 &&
            isname("corpse", OBJ_NAME(obj)));
}

bool is_mobname(const char *name) {
    return mob_index.lookup(name) != -1;
}

#define BLACKLIST		"blacklist"

class string_sort {
public:
    string_sort(void) {}
    ;

    bool operator()(const char* a, const char* b) const {
        return strcmp(a, b) < 0;
    }
};

class blacklist_t : public map<sstring_t, time_t,
    string_sort, collectable> {
public:
    typedef map<sstring_t, time_t>::iterator iterator;

    blacklist_t(void) {}
    ;
    ~blacklist_t(void) {
        Erase();
    }

    void Load(const char* file);
    void Save(const char* file);

    void Add(const char* name, long deadline);
    void Remove(const char* name);
    void Erase(void);
};

blacklist_t		blacklist;

void MakeIllegalName(const char* name, int days) {
    if(days)
        blacklist.Add(lower(name), time(0) + days * 24 * 60 * 60);
    else
        blacklist.Add(lower(name), 0);
    blacklist.Save(BLACKLIST);
}

void KillIllegalName(const char* name) {
    blacklist.Remove(lower(name));
    blacklist.Save(BLACKLIST);
}

void LoadIllegalNames(void) {
    blacklist.Load(BLACKLIST);
}
void UnLoadIllegalNames(void) {
    blacklist.Erase();
}

bool legal_name(const char* name) {
    if(is_mobname(name))
        return false;

    blacklist_t::iterator	it = blacklist.find(lower(name));

    return it == blacklist.end();
}

void blacklist_t::Load(const char* file) {
    ifstream	stream(file, ios::in);
    long	now = time(0);

    if(!stream.is_open()) {
        print_log("Can't open file: %s: %s", file, strerror(errno));
        return;
    }

    do {
        char	name[256];
        long	deadline;

        stream >> name >> deadline;
        if(stream.eof())
            break;

        if(!deadline || now < deadline)
            Add(name, deadline);
    } while(1);
}

void blacklist_t::Save(const char* file) {
    ofstream	stream(file, ios::out);

    if(!stream.is_open()) {
        print_log("Can't open file: %s: %s", file, strerror(errno));
        return;
    }

    for(iterator it = begin() ; it != end() ; ++it)
        stream << (const char*) (*it).first << "\t" << (*it).second << endl;
}

void blacklist_t::Add(const char* name, long deadline) {
    (*this)[name] = deadline;
}

void blacklist_t::Remove(const char* name) {
    iterator it = find(lower(name));

    if(it != end()) {
        erase(it);
    }
}

void blacklist_t::Erase(void) {
    while(!empty()) {
        iterator	it = begin();
        erase(it);
    }
}

void do_blacklist(COMMAND_ARGS) {
    char	com[MAX_STRING_LENGTH];

    argument = one_argument(argument, com);
    if(!*com) {
        string_block	sb;
        blacklist_t::iterator it;
        int		col = 0;

        for(it = blacklist.begin() ; it != blacklist.end() ; ++it) {
            if((*it).second) {
                tm*	tm = localtime(&(*it).second);

                sb.printf("%2d/%02d/%2d %-15.15s ",
                          tm->tm_mon + 1, tm->tm_mday, tm->tm_year % 100,
                          (const char*) (*it).first);
            } else
                sb.printf(" Forever %-15.15s ", (const char*)(*it).first);

            if(++col == 3) {
                sb.printf("\n\r");
                col = 0;
            }
        }

        if(col != 0)
            sb.printf("\n\r");

        sb.page_string(ch);
    } else if(GET_TRUST(ch) < 5) {
        send_to_char("Not yet shorty.\n\r", ch);
    } else {
        char	buf[MAX_STRING_LENGTH];
        int	duration = DEFAULT_BLACKLIST;

        one_argument(argument, buf);
        if(*buf)
            duration = atoi(buf);

        if(duration == -1)
            KillIllegalName(com);
        else
            MakeIllegalName(com, duration);
    }
}

void ConditionMessages(char_data* ch) {
    if(IS_NPC(ch) || IS_IMMORTAL(ch))
        return;

    if (GET_COND(ch,DRUNK)>10)
        send_to_char("You are intoxicated.\n\r", ch);

    if(IsVampire(ch)) {
        if(IsThirsty(ch))
            send_to_char("You thirst for blood...\n\r", ch);
    } else {
        if(IsThirsty(ch))
            send_to_char("You are thirsty...\n\r", ch);

        if(IsHungry(ch))
            send_to_char("You are hungry...\n\r", ch);
    }
}

int get_raw_con(char_data* ch)
{
    /* in order to get their RAW con we remove all affects first */
    enable_affects(ch, false);

    int con = GET_CON(ch);

    /* reenable affects and equipment */
    enable_affects(ch, true);

    return con;
}

/* Gain maximum in various points */
void advance_level(char_data *ch, int clss) {
    int add_hp;
    int level = GET_LEVEL(ch, clss) + 1;

    if(level > GET_HIGH_LEVEL(ch, clss))
    {
        add_hp = con_app[GET_CON(ch)].hitp;

        switch(clss) {

        case MAGE_LEVEL_IND:
        case PSI_LEVEL_IND: {
                if (level < 50)
                    add_hp += number(1, 8);
                else
                    add_hp += 2;
            }
            break;

        case CLERIC_LEVEL_IND:
        case DRUID_LEVEL_IND: {
                if (level < 50)
                    add_hp += number(1, 12);
                else
                    add_hp += 3;
            }
            break;

        case THIEF_LEVEL_IND:
        case BARD_LEVEL_IND: {
                if (level < 50)
                    add_hp += number(1, 16);
                else
                    add_hp += 4;
            }
            break;

        case PALADIN_LEVEL_IND :
        case RANGER_LEVEL_IND :
        case SHIFTER_LEVEL_IND : {
                if(level < 50)
                    add_hp += number(1, 20);
                else
                    add_hp += 5;
            }
            break;

        case WARRIOR_LEVEL_IND : {
                if (level < 50)
                    add_hp += number(1, 24);
                else
                    add_hp += 6;
            }
            break;
        }

        int cnt = HowManyClasses(ch);
        add_hp = (add_hp + cnt / 2) / cnt;

        if(get_raw_con(ch) >= 3)
            /* always gain hps if at least 3 real con (ie., never took
               advantage of the res below con 3 bug */
            ch->max_hit += max(1, add_hp);
        else {
            add_hp -= con_app[GET_CON(ch)].hitp;
            add_hp += con_app[get_raw_con(ch)].hitp;

            /* if they've taken advantage of the res with con below 3
               bug then let 'em lose hps, but log why */
            if(add_hp <= 0) {
                print_log("%s con(%d) losing %d hps at level",
                          GET_REAL_NAME(ch).c_str(), get_raw_con(ch), add_hp);

                /* let them know why */
                send_to_char("Your health is rapidly failing you.\n\r", ch);

                /* repair their con a little bit so it's not a
                   permanent thing */
                ch->abilities.con += 1;
            }

            ch->max_hit += add_hp;
        }

        if (ch->spells_to_learn < 240)
            ch->spells_to_learn += max(2, wis_app[GET_WIS(ch)].bonus);
    }

    SET_LEVEL(ch, clss, level);

    SetClassAttribs(ch);

    add_char_to_hero_list(ch);

    update_speed(ch);
}

void StartLevels(char_data *ch) {
    int i;

    for(i = 0 ; i <= MAX_LEVEL_IND ; ++i)
        if(IS_SET(ch->clss, 1 << i))
            advance_level(ch, i);
}


void SET_POS(char_data* ch, int pos) {
    ch->position = pos;

    if(pos < POSITION_RESTING)
        abort_craft(ch);
}

vector<dword> death_rooms;

void count_spirit(obj_data* obj) {
    if(obj->type_flag == ITEM_CONTAINER &&
            obj->value[3] &&
            !strncmp(obj->name, "corpse ", 7) &&
            obj->char_vnum) {
        int		rm = room_of_object(obj);
        room_data*	rp = real_roomp(rm);
        vector<mob_death>::iterator md;

        if(rp &&
                !IS_SET(rp->room_flags, SACRED) &&
                !IS_SET(rp->room_flags, PEACEFUL) &&
                !IS_SET(rp->room_flags, CIVILIZED)) {
            if(rp->deaths.size() == 0)
                death_rooms.push_back(rm);

            for(md = rp->deaths.begin() ; md != rp->deaths.end() ; ++md)
                if((*md).mob == obj->char_vnum)
                    break;

            if(md == rp->deaths.end())
                rp->deaths.push_back(mob_death(obj->char_vnum));
            else
                (*md).count++;
        }
    }
}

#define	UNDEAD_SCALE	3 / 4

void	CreateUndead(int room, int vnum)
{
    char_data*	mob = make_mobile(vnum, VIRTUAL);

    if(!mob) {
        print_log("Problem creating mob vnum %d for CreateUndead", vnum);
        return;
    }

    char_data*	zombie = make_mobile(MOB_UNDEAD, VIRTUAL);
    if(!zombie) {
        print_log("Can't make zombies!");
        extract_char(mob);
        return;
    }

    if((zombie->mult_att = mob->mult_att - 1) < 1)
        zombie->mult_att = 1;

    // fix up the strings
    zombie->short_descr = "the corpse of ";
    zombie->short_descr += mob->short_descr;

    zombie->long_descr = zombie->short_descr.capitalize();
    zombie->long_descr += " is here, slowly animating\n\r";

    zombie->name = mob->name;
    zombie->name.replace(0, 0, "corpse zombie ");

    // now tone 'em down a bit
    for(int i = 0 ; i < MAX_LEVEL_IND ; ++i)
    {
	if(mob->level[i])
	    zombie->level[i] = max(mob->level[i] * UNDEAD_SCALE, 1);
    }
    SET_MAX_LEVEL(zombie);
    SET_MOB_LEVEL(zombie);

    // level based racial stats.
    SetRacialAttribs(zombie);

    zombie->armor = (mob->armor - 200) * UNDEAD_SCALE + 200;
    zombie->hitroll = mob->hitroll * UNDEAD_SCALE;
    zombie->damroll = mob->damroll * UNDEAD_SCALE;
    if((zombie->damnodice = mob->damnodice * UNDEAD_SCALE) < 1)
        zombie->damnodice = 1;
    if((zombie->damsizedice = mob->damsizedice * UNDEAD_SCALE) < 1)
        zombie->damsizedice = 1;

    if((zombie->max_hit = mob->max_hit * UNDEAD_SCALE) < 1)
        zombie->max_hit = 1;
    zombie->hit = GET_MAX_HIT(mob);

    ComputeExp(zombie);
    zombie->gold = 0;

    zombie->alignment = min(mob->alignment, MAX_EVIL + 1);

    char_lurk_room(zombie, room);

    extract_char(mob);
}

void	RaiseUndead(void) {
    int		chance;
    int		corpses = 0, raised = 0;
    char_data*	mob;

    if(moontype <= 16)
        chance = 5 + 2 * moontype;
    else
        chance = 5 + 2 * (32 - moontype);

    vector<dword>::iterator rn;

    print_log("Creating undead in %d rooms", (int) death_rooms.size());

    for(rn = death_rooms.begin() ; rn != death_rooms.end() ; rn++) {
        room_data*	rp = real_roomp(*rn);

        if(rp) {
            if(!IS_SET(rp->room_flags, SACRED) &&
                    !IS_SET(rp->room_flags, CIVILIZED)) {
                vector<mob_death>::iterator	md;

                for(md = rp->deaths.begin() ; md != rp->deaths.end() ; md++) {
                    for(int j = 0 ; j < (*md).count ; ++j) {
                        if(number(1, 100) < chance) {
                            CreateUndead(*rn, (*md).mob);
                            raised++;
                        }
                    }
                    corpses += (*md).count;
                }
            }

            rp->deaths.erase(rp->deaths.begin(), rp->deaths.end());
        }
    }

    if(corpses == 0)
        print_log("Created 0 zombies from 0 deaths (0%%/%d%%)", chance);
    else
        print_log("Created %d zombies from %d deaths (%d%%/%d%%)",
                  raised, corpses, raised * 100 / corpses, chance);

    death_rooms.erase(death_rooms.begin(), death_rooms.end());

    raised = 0;

    EACH_CHARACTER(mob) {
        if(IS_SET(mob->mob_act, ACT_LURKER)) {
            int	room = mob->in_room;

            char_from_room(mob);
            char_to_room(mob, room);
            act("With a fearsome groan $n emerges from the ground.\n",
                false, mob, NULL, NULL, TO_ROOM);
            raised++;
        }
    } END

    print_log("%d zombies raised from the earth", raised);
}

void	SettleUndead(void) {
    int retreated = 0;
    char_data* mob;

    EACH_CHARACTER(mob) {
        if(MobVnum(mob) == MOB_UNDEAD) {
            int room = mob->in_room;

            act("With a mind-numbing shriek $n sinks into the ground.",
                false, mob, NULL, NULL, ACT_TO_ROOM);
            char_from_room(mob);
            char_lurk_room(mob, room);
            retreated++;
        }
    } END

    print_log("%d zombies retreated to the earth", retreated);
}

bool IsPhysicalDamage(int type) {
    return ((type >= FIRST_WEAPON_DAMAGE && type <= LAST_WEAPON_DAMAGE) ||
            type == SKILL_BASH ||
            type == SKILL_BACKSTAB ||
            type == SKILL_CIRCLE ||
            type == SKILL_KICK ||
            type == SKILL_BIND
           );
}

bool	can_carry_gold(char_data* ch, char_data* giver, int gold, bool verbose) {
    if(!HARD_CARRY_LIMIT)
        gold = 0;

    if((GET_TRUST(ch) <= TRUST_SAINT) && (GET_GOLD(ch) + gold > CARRY_GOLD)) {
        if(verbose) {
            send_to_char(
                "You can not possibly carry any more coins!  Visit a bank.\n\r",
                ch);

            if((ch != giver) && (0 != giver))
                print_ch(giver,
                         "%s can not possibly carry any more coins!\n\r",
                         GET_NAME(ch).c_str());
        }

        return false;
    }

    return true;
}

experience_t MaxExpPerKill(char_data*)
{
    return 300000l;
}


sstring_t ClassTitles(char_data *ch)
{
    int i;
    sstring_t	buf;

    for(i = 0 ; i <= MAX_LEVEL_IND ; i++)
    {
        if (GET_LEVEL(ch, i))
	{
	    if(buf.size())
		buf += '/';
	    buf += pc_class_types[i];
        }
    }

    return buf;
}

void randomize_mob(char_data* mob)
{
    /* randomize attributes 10% so everything isn't the same */
    int random = number(90, 110);

    // a few mobs shouldn't have their levels tweaked, probably should
    // add a flag for this or something
    if(!MobHasProc(mob, mage_guildmasters) &&
       !MobHasProc(mob, cleric_guildmasters) &&
       !MobHasProc(mob, thief_guildmasters) &&
       !MobHasProc(mob, warrior_guildmasters) &&
       !MobHasProc(mob, paladin_guildmasters) &&
       !MobHasProc(mob, druid_guildmasters) &&
       !MobHasProc(mob, psi_guildmasters) &&
       !MobHasProc(mob, ranger_guildmasters) &&
       !MobHasProc(mob, shifter_guildmasters) &&
       !MobHasProc(mob, bard_guildmasters) &&
       !MobHasProc(mob, bounty_hunter) &&
       !MobHasProc(mob, RepairGuy) &&
       !MobHasProc(mob, WeaponGuy))
    {
	SET_LEVEL(mob, WARRIOR_LEVEL_IND,
		  bound(1,
			GET_LEVEL(mob, WARRIOR_LEVEL_IND) * random / 100,
			MAX_LEVEL));

	SetRacialAttribs(mob);
	SetAttributes(mob);
    }

    mob->max_hit = max(mob->max_hit * random / 100, 1);
    mob->hit = mob->max_hit;

    mob->gold = mob->gold * random / 100;

    mob->armor -= 10 * random / 100;
    mob->hitroll = mob->hitroll * random / 100;
    mob->damroll = mob->damroll * random / 100;
    ComputeExp(mob);
}

bool IsColdBlooded(const char_data *ch) {
  switch(GET_RACE(ch)) {
    case RACE_REPTILE:
    case RACE_MARINE:
    case RACE_AMPHIBIAN:
    case RACE_DRAGON:
    case RACE_SERPENT:
      return true;
    default:
      return false;
  }
}


bool IsBadBlooded(const char_data *ch) {
  switch(GET_RACE(ch)) {
    case RACE_INSECT:
    case RACE_FLORA:
    case RACE_SLIME:
    case RACE_TREANT:
      return true;
    default:
      return false;
  }
}

bool IsBloodless(const char_data *ch) {
  switch(GET_RACE(ch)) {
    case RACE_ELEMENTAL:
    case RACE_PLANAR:
    case RACE_UNDEAD:
    case RACE_UNDERWORLD:
    case RACE_HEAVEN:
    case RACE_GHOST:
    case RACE_GOLEM:
    case RACE_GARGOYLE:
    case RACE_GITHYANKI:
	return true;
	break;
    default:
      return false;
  }
}

bool IsBleedable(const char_data *ch) {
  if( IsVampire(ch) ) return false;

  switch(GET_RACE(ch)) {
    case RACE_HUMAN:
    case RACE_ELF:
    case RACE_DWARF:
    case RACE_HOBBIT:
    case RACE_GNOME:
    case RACE_LYCANTH:
    case RACE_HALFELF:
    case RACE_HALFORC:
    case RACE_AVIAN:
    case RACE_AMPHIBIAN:
    case RACE_CARNIVORE:
    case RACE_HERBIVORE:
    case RACE_OMNIVORE:
    case RACE_OGRE:
    case RACE_GIANT:
    case RACE_TROLL:
    case RACE_ORC:
    case RACE_GOBLIN:
    case RACE_DRAGON:
    case RACE_DROW:
    case RACE_ENFAN:
    case RACE_MINOTAUR:
    case RACE_CYCLOPS:
    case RACE_MINDFLAYER:
    case RACE_SKEXIE:
    case RACE_TROGLODYTE:
    case RACE_GNOLL:
    case RACE_QUICKLING:
    case RACE_PATRYN:
    case RACE_SARTAN:
    case RACE_TYTAN:
    case RACE_HALFBREED:
    case RACE_KOBOLD:
    case RACE_RODENT:
    case RACE_HUMAAN:
    case RACE_VAMPIRE:
    case RACE_HALFOGRE:
  	return true;
 	break;
    default:
	return false;
	break;
    }
}
