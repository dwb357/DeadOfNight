/*
*  $Author: dwb $
*  $Date: 1996/06/04 06:56:18 $
*  $Revision: 1.6 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <strings.h>

#include "structs.h"
#include "utils.h"
#include "comm.h"
#include "handler.h"
#include "utility.h"
#include "util_num.h"
#include "constants.h"
#include "multiclass.h"
#include "magicutils.h"
#include "periodic.h"
#include "craft.h"
#include "db.h"
#include "spells.h"
#include "act.h"
#include "util_mem.h"
#include "util_str.h"
#include "events.h"
#include "spelltab.h"
#include "timers.h"
#include "spell_proc.h"
#include "spell_util.h"
#include "vnum.h"
#include "skills.h"

struct bardic_song_t
{
    char*		title;
    int			level;
    int			skill;
    dword		flags;
    int			tempo;
    int			instrument;
    int			lineCount;
    char**		lines;
};

struct bardic_event_t
{
    event_t		event;
    bardic_song_t*	song;
    int			line;
    CHARACTER		ident;
};


int			song_count;
bardic_song_t*		songs;


void song_event(bardic_event_t* event, long now);
void sing_song(struct char_data* ch, bardic_event_t* event);


#define GETN(fld) \
{ \
    long tmp; \
    if(!parse_number("song file", #fld, song_count, (const char**) &ptr, &tmp)) \
	break; \
    fld = tmp; \
}

void boot_songs(const char* file)
{
    FILE*	fp;
    int		max_songs = 10;
    char	buf[MAX_STRING_LENGTH];
    char*	ptr;
    char*	lines;
    
    if(!(fp = fopen(file, "r")))
    {
	extern int errno;
	
	print_log("%s: %s", file, strerror(errno));

	songs = 0;
	song_count = 0;
	return;
    }

    CREATE(songs, bardic_song_t, max_songs);
    
    while(fgets(buf, sizeof(buf), fp) != NULL && buf[0] != '$')
    {
	while(song_count >= max_songs)
	{
	    max_songs += 10;
	    RECREATE(songs, bardic_song_t, max_songs);
	}
	
	bardic_song_t*	song = &songs[song_count++];
	
	song->title = fread_string(fp);
	
	ptr = fgets(buf, sizeof(buf), fp);
	
	GETN(song->level);
	GETN(song->skill);
	GETN(song->tempo);
	GETN(song->flags);
	if(IS_SET(song->flags, SONG_INSTRUMENT))
	{
	    GETN(song->instrument);
	}
	else
	    song->instrument = 0;
	
	lines = fread_string(fp);

	/* count # of lines */
	int	c;
	for(c = 0, ptr = lines ; (ptr = strchr(ptr, '\n')) ; c++, ptr++)
	    ;
	
	/* create space for line ptrs */
	song->lineCount = c;
	CREATE(song->lines, char*, c + 1);
	
	/* reparse splitting into individual lines */
	ptr = strtok(lines, "\n");
	c = 0;
	do
	{
	    while(*ptr == '\r')
		ptr++;
	    
	    song->lines[c++] = ptr;
	}
	while((ptr = strtok(NULL, "\n")));
    }

    /* shrink the table down to size */
    if(song_count != max_songs)
	RECREATE(songs, bardic_song_t, song_count);
}

void unload_songs(void)
{
    bardic_song_t*	song = songs;
    
    for(int i = song_count ; i-- >= 0 ; song++)
    {
	FREE(songs->title);
	FREE(songs->lines[0]);
	FREE(songs->lines);
    }
    
    song_count = 0;
    songs = 0;
}

bardic_song_t* find_song(const char* title)
{
    bardic_song_t*	song;
    int			cnt;
    
    for(cnt = song_count, song = songs ; cnt-- > 0 ; song++)
	if(is_abbrev(title, song->title))
	    return song;
    
    return 0;
}


void do_sing(struct char_data *ch, char *argument, int cmd)
{
    char		title[MAX_STRING_LENGTH];
    bardic_song_t*	song;
    bardic_event_t*	event;
    
    if(!ch->skills || !ch->skills[SKILL_SING].learned)
    {
	do_action(ch, argument, 129);
	return;
    }
    
    if(apply_soundproof(ch))
	return;
    
    argument = get_quoted(argument, title);
    if(!*title)
    {
	send_to_char("If sing we must then we must have something to sing\n\r",
		     ch);
	return;
    }

    if(!(song = find_song(title)))
    {
	send_to_char("You babble incoherently\n\r", ch);
	act("$n babbles incoherently.", FALSE, ch, NULL, NULL, TO_ROOM);
	return;
    }

    if(song->level > GET_LEVEL(ch, BARD_LEVEL_IND))
    {
	send_to_char("You don't remember hearing of it.\n\r", ch);
	return;
    }

    if(!ch->skills  || !ch->skills[song->skill].learned)
    {
	send_to_char("You haven't learned it yet.\n\r", ch);
	return;
    }
    
    send_to_char("You sing a bardic tale.\n\r", ch);
    act("$n begins a bardic tale.", FALSE, ch, NULL, NULL, TO_ROOM);

    CREATE(event, bardic_event_t, 1);
    event->ident = ch->myIdent;
    event->song = song;
    event->line = 0;
    
    ch->timers[SING_TIMER] = (event_t*) event;
    
    song_event(event, 0);
}


void song_event(bardic_event_t* event, long now)
{
    bardic_song_t*		song = event->song;
    struct char_data*		ch = FindChar(event->ident);
    const char*			line;
    int				doit = false;
    
    if(!ch)
    {
	FREE(event);
	return;
    }
    
    line = song->lines[event->line];
    if(*line == '*')
    {
	doit++;
	line++;
    }
    
    act("You sing '$T'", FALSE, ch, NULL, (char*) line, TO_CHAR);
    act("$n sings '$T'", FALSE, ch, NULL, (char*) line, TO_ROOM);

    if(doit)
	sing_song(ch, event);

    if(++event->line >= song->lineCount)
    {
	if(IS_SET(song->flags, SONG_REPEAT))
	    event->line = 0;
	else
	{
	    REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
	    REMOVE_BIT(ch->mob_act, ACT_INTERRUPTIBLE);
	    ch->timers[SING_TIMER] = 0;
	    FREE(event);
	    return;
	}
    }

    if(!now)
    {
	char			buf[256];
	
	sprintf(buf, "song: %s %s",
		GET_REAL_NAME(ch),
		song->title);
	event->event.tag = str_dup(buf);
    }
    
    if(IS_SET(song->flags, SONG_CONCENTRATE))
	WAIT_STATE(ch, song->tempo);

    if(IS_SET(song->flags, SONG_INTERRUPTIBLE))
	SET_BIT(ch->mob_act, ACT_INTERRUPTIBLE);

    if(IS_SET(song->flags, SONG_IMMOBILE))
	SET_BIT(ch->mob_act, ACT_IMMOBILE);
    
    event_queue_pulse(&event->event, 
		      next_pulse(song->tempo),
		      (event_func) song_event,
		      event->event.tag);
}

void sing_song(struct char_data* ch, bardic_event_t* event)
{
    bardic_song_t*	song = event->song;
    spell_info*		info = spell_by_number(song->skill);
    int			violent = 0;
    
    if(!info)
	return;
    
    (info->spell_pointer)(GET_MAX_LEVEL(ch),
			  ch,
			  NULL,
			  SPELL_TYPE_SONG,
			  NULL,
			  NULL);
}

void do_songs(struct char_data *ch, char *argument, int cmd)
{
    bardic_song_t*	song;
    int			count;
    
    print_ch(ch, "Lev Title                 Affect\n\r");
    for(count = song_count, song = songs ; count > 0 ; count--, song++)
    {
	print_ch(ch, "%2d  %-20.20s  %s\n\r",
		 song->level, song->title, spell_name(song->skill));
    }
}



/*
 * Utility procs for bardic song affects.  Basically what we do is
 * every time the song activates (periodically for ongoing affects)
 * we update the event.  If the event ever fires, the affect gets
 * removed.
 */
void song_affect_event(AffectTimer* timer, int now)
{
    struct affected_type*	aff = timer->affect;
    
    affect_remove(aff->holder, aff);
}

/*
 * put a bardic affect onto a character.  It'll need to be
 * periodically refreshed or it will expire.
 */
void add_song_affect(struct char_data* bard, struct char_data* victim,
		     int duration, int skill,
		     int loc, int mod, int bits)
{
    struct affected_type*	afp;
    struct affected_type	aff;
    
    // first see if we're just updating an existing affect
    for (afp = victim->affected; afp; afp = afp->next)
	if (afp->type == skill)
	{
	    // that's it, just reschedule expiration
	    event_cancel(afp->timer, 0);
	    event_queue_pulse(afp->timer, 
			      next_pulse(duration),
			      (event_func) song_affect_event,
			      afp->timer->tag);
	    return;
	}

    aff.timer = 0;
    aff.type = skill;
    aff.location = loc;
    aff.modifier = mod;
    aff.bitvector = bits;
    aff.holder = victim;
    aff.caster = bard ? bard->myIdent : 0;

    // unused fields
    aff.save_bonus = 0;
    aff.duration = 0;
    aff.mana_cost = 0;
    
    affect_to_char(victim, &aff, (event_func) song_affect_event);
}




void cast_valor(byte level, struct char_data* ch, char* arg, int type,
		struct char_data* tar_ch, struct obj_data* tar_obj)
{
    do_spell(level, ch, type, SONG_VALOR,
	     tar_ch, tar_obj, spell_valor);
}

void spell_valor(byte level, struct char_data* ch, int type,
		 struct char_data* victim, obj_data* obj)
{
    add_song_affect(ch, victim, 12,
		    SONG_VALOR,
		    APPLY_HITNDAM, (level + 9) / 10, 0);
}



void cast_sugar_plum(byte level, struct char_data* ch, char* arg, int type,
		struct char_data* tar_ch, struct obj_data* tar_obj)
{
    do_spell(level, ch, type, SONG_SUGAR_PLUM,
	     tar_ch, tar_obj, spell_sugar_plum);
}

void spell_sugar_plum(byte level, struct char_data* ch, int type,
		      struct char_data* victim, obj_data* obj)
{
    struct char_data* mob;
    
    if(!CountFollowers(ch, NULL))
	return;
    
    if(!(mob = make_mobile(VNUM_SUGAR_PLUM, VIRTUAL)))
    {
	log("bad mob vnum in sugar plum");
	return;
    }

    char_to_room(mob, ch->in_room);
    
    act("$N suddenly appears in the room.", FALSE, ch, 0, mob, TO_ROOM);
    act("$N suddenly appears in the room.", FALSE, ch, 0, mob, TO_CHAR);

    fix_mob_bits(mob);
    add_follower(mob, ch);

    SET_BIT(mob->affected_by, AFF_CHARM);
    
    victim->exp = 0;
}



