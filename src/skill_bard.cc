/*
*  $Author: dwb $
*  $Date: 1998/06/20 02:23:43 $
*  $Revision: 1.16 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_errno
#include <errno.h>
#endif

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
#include "cmdtab.h"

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

void sing_song(struct char_data* ch, bardic_song_t* song);

class bardic_event_t : public event_t
{
public:
    bardic_event_t(char_data* singer, bardic_song_t* song, int line)
	: event_t("song: %s %s", GET_NAME(singer), song->title)
    {
	m_song = song;
	m_line = line;
	m_singer = singer->Ident();

	singer->timers[SING_TIMER] = this;

	if(IS_SET(song->flags, SONG_INTERRUPTIBLE))
	    SET_BIT(singer->mob_act, ACT_INTERRUPTIBLE);

	if(IS_SET(song->flags, SONG_IMMOBILE))
	    SET_BIT(singer->mob_act, ACT_IMMOBILE);
    
    }
    ~bardic_event_t(void)
    {
	char_data*	ch = FindChar(m_singer);

	if(ch)
	{
	    REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
	    REMOVE_BIT(ch->mob_act, ACT_INTERRUPTIBLE);
	    ch->timers[SING_TIMER] = 0;
	}
    }

    void process(int now)
    {
	bardic_song_t*		song = m_song;
	struct char_data*	ch = FindChar(m_singer);
	int			doit = false;
	char*			line;

	if(!ch)
	{
	    delete this;
	    return;
	}
    
	line = song->lines[m_line];
	if(*line == '*')
	{
	    doit++;
	    line++;
	}
    
	act("You sing '$T'", FALSE, ch, NULL, (char*) line, TO_CHAR);
	act("$n sings '$T'", FALSE, ch, NULL, (char*) line, TO_ROOM);

	if(doit)
	    sing_song(ch, song);

	if(++m_line >= song->lineCount)
	{
	    if(IS_SET(song->flags, SONG_REPEAT))
		m_line = 0;
	    else
	    {
		delete this;
		return;
	    }
	}

	if(IS_SET(song->flags, SONG_CONCENTRATE))
	    WAIT_STATE(ch, song->tempo);

	queue(next_pulse(song->tempo), TRUE);
    }

protected:
    bardic_song_t*	m_song;
    int			m_line;
    CHARACTER		m_singer;
};


int			song_count;
bardic_song_t*		songs;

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
    
    for(int i = song_count ; i > 0 ; i--, song++)
    {
	FREE(song->title);
	FREE(song->lines[0]);
	FREE(song->lines);
    }
    
    FREE(songs);

    song_count = 0;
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

    event = new bardic_event_t(ch, song, 0);
    event->process(0);
}


void sing_song(struct char_data* ch, bardic_song_t* song)
{
    spell_info*		info = spell_by_number(song->skill);
    int			violent = 0;
    
    if(!info)
	return;
    
    info->cast(GET_MAX_LEVEL(ch),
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
class song_affect_event : public affected_type
{
public:
    song_affect_event(struct char_data* bard, struct char_data* victim,
		     int duration, int skill,
		     int loc, int mod, FLAGS bits)
	: affected_type(victim, bard, SPELL_TYPE_SONG, skill, 0, 0,
			loc, mod, bits, APPLY_LAST)
    {
    }

    void	process(int now)
    {
	expire();
    }

    void	requeue(void)
    {
	queue(next_pulse(duration()), TRUE);
    }
};

/*
 * put a bardic affect onto a character.  It'll need to be
 * periodically refreshed or it will expire.
 */
void add_song_affect(struct char_data* bard, struct char_data* victim,
		     int duration, int skill,
		     int loc, int mod, int bits)
{
    struct affected_type*	afp;
    song_affect_event*		e;

    // first see if we're just updating an existing affect
    for (afp = victim->affected; afp; afp = afp->next())
	if (afp->type() == skill)
	{
	    // that's it, just reschedule expiration
	    afp->cancel();
	    afp->requeue();
	    return;
	}

    e = new song_affect_event(bard, victim, duration, skill, loc, mod, bits);
    e->requeue();
}


class SPELL_CLASS(valor) : public SongInfo
{
    static byte levels[NCLASS];

 public:
    SPELL_CLASS(valor)(void)
	: SongInfo("valor", SONG_VALOR, 12, 2,
		    WHILE_STANDING, TAR_AREA, levels) {
    }

    void spell(byte level, struct char_data* ch, int type,
	       struct char_data* victim, obj_data* obj)	{
	add_song_affect(ch, victim, 12,
			SONG_VALOR,
			APPLY_HITNDAM, (level + 9) / 10, 0);
    }
};
REGISTER_SPELL(valor, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);


class SPELL_CLASS(sugar_plum) : public SongInfo
{
    static byte levels[NCLASS];

 public:
    SPELL_CLASS(sugar_plum)(void)
	: SongInfo("sugar plum",  SONG_SUGAR_PLUM, 12, 2,
		   WHILE_STANDING, TAR_SONG, levels) {
    }

    void cast(byte level, struct char_data* ch, int type,
	       struct char_data* victim, obj_data* obj)	{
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
	add_follower(mob, ch, false);

	SET_BIT(mob->affected_by, AFF_CHARM);
    
	victim->exp = 0;
    }
};
REGISTER_SPELL(sugar_plum, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);


#if 0
static byte play_instrument_levels[NCLASS] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_play_instrument(
	 "play instrument", SKILL_PLAY, 0, 0,
	0,
	TAR_SKILL,
	NULL, NULL, NULL,
	play_instrument_levels
);

static byte tune_instrument_levels[NCLASS] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_tune_instrument(
	 "tune instrument", SKILL_TUNE, 0, 0,
	0,
	TAR_SKILL,
	NULL, NULL, NULL,
	tune_instrument_levels
);

static byte craft_instrument_levels[NCLASS] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_craft_instrument(
	 "craft instrument", SKILL_INSTRUMENT, 0, 0,
	0,
	TAR_SKILL,
	NULL, NULL, NULL,
	craft_instrument_levels
);

static byte impromptu_levels[NCLASS] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_impromptu(
	 "impromptu", SKILL_IMPROMPTU, 0, 0,
	0,
	TAR_SKILL,
	NULL, NULL, NULL,
	impromptu_levels
);

static byte lore_levels[NCLASS] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_lore(
	 "lore", SKILL_LORE, 0, 0,
	0,
	TAR_SKILL,
	NULL, NULL, NULL,
	lore_levels
);

static byte riddle_levels[NCLASS] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_riddle(
	 "riddle", SKILL_RIDDLE, 0, 0,
	0,
	TAR_SKILL,
	NULL, NULL, NULL,
	riddle_levels
);

static byte taunt_levels[NCLASS] = {  0, 0, 0, 0, 0, 0, 0, 0, 0, 0  };
static GlueSpell_t register_taunt(
	 "taunt", SKILL_TAUNT, 0, 0,
	0,
	TAR_SKILL,
	NULL, NULL, NULL,
	taunt_levels
);

#endif
