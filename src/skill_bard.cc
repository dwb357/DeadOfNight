/*
*  $Author: egreen $
*  $Date: 1996/05/17 20:34:36 $
*  $Revision: 1.1 $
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

struct bardic_song_t
{
    char*		title;
    int			level;
    int			skill;
    dword		flags;
    int			tempo;
    int			effectiveLine;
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
	GETN(song->flags);
	GETN(song->tempo);
	GETN(song->effectiveLine);
	
	lines = fread_string(fp);

	/* count # of lines */
	int	c;
	for(c = 0, ptr = lines ; (ptr = strchr(ptr, '\n')) ; c++, ptr++)
	    ;
	
	/* create space for line ptrs */
	song->lineCount = c;
	CREATE(songs->lines, char*, c + 1);
	
	/* reparse splitting into individual lines */
	ptr = strtok(lines, "\n");
	c = 0;
	do
	{
	    while(*ptr == '\r')
		ptr++;
	    
	    songs->lines[c++] = ptr;
	}
	while((ptr = strtok(NULL, "\n")));
	
	if(song->effectiveLine > song->lineCount ||
	   song->effectiveLine == 0)
	    song->effectiveLine = song->lineCount;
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
    
    song_event(event, 0);
}


void song_event(bardic_event_t* event, long now)
{
    struct char_data*		ch = FindChar(event->ident);
    
    if(!ch)
    {
	FREE(event);
	return;
    }
    
    act("You sing '$T'", 
	FALSE, ch, NULL, event->song->lines[event->line], TO_CHAR);
    act("$n sings '$T'",
	FALSE, ch, NULL, event->song->lines[event->line], TO_ROOM);

    if(++event->line >= event->song->lineCount)
    {
	sing_song(ch, event);
	FREE(event);
	return;
    }

    if(!now)
    {
	char			buf[256];
	
	sprintf(buf, "song: %s %s",
		GET_REAL_NAME(ch),
		event->song->title);
	event->event.tag = str_dup(buf);
    }
    
    event_queue_pulse(&event->event, 
		      next_pulse(event->song->tempo),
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
