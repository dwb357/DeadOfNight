/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/10/14 05:04:10 $
*  $Revision: 1.76.4.1 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif

#include "structs.h"
#include "config.h"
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
#include "sblock.h"
#include "fight.h"
#include "skill_sorter.h"
#include "opinion.h"
#include "newsaves.h"
#include "find.h"
#include "occur.h"
#include "interp.h"


// all the meaningless empty skills of bards.  Songs come later, but
// this gets the various skills into the registry so they can be
// taught, etc.  Most of these eventually have separate commands to
// activate them.  Those that do probably need to have logic and
// pre_call methods added at some point.
#define BARD_SKILL(name, skill, targets, level) \
REGISTER_SKILL(name, skill, targets, 0, 0, 0, 0, 0, 0, 0, 0, 0, level)
//BARD_SKILL(sing, SKILL_SING, 0, 1);
BARD_SKILL(play, SKILL_PLAY, 0, 1);
BARD_SKILL(tune, SKILL_TUNE, 0, 1);
// BARD_SKILL(juggle, SKILL_JUGGLE, 0, 23);
BARD_SKILL(swindle, SKILL_SWINDLE, 0, 35);
//added to spell_list (riddle)
//BARD_SKILL(riddle, SKILL_RIDDLE, 0, 23);
BARD_SKILL(lore, SKILL_LORE, 0, 37);
BARD_SKILL(instrument, SKILL_INSTRUMENT, 0, 19);
//added to spell_list (taunt)
//BARD_SKILL(taunt, SKILL_TAUNT, 0, 53);
// BARD_SKILL(harmony, SKILL_HARMONY, 0, 19);
//added to spell_list (dance)
//BARD_SKILL(dance, SKILL_DANCE, 0, 57);
//BARD_SKILL(return, SKILL_RETURN, 0, 25);
BARD_SKILL(acappella, SKILL_ACAPPELLA, 0, 31);


// prototypes
bool has_instrument(char_data* ch, int instrument);
obj_data* find_instrument(char_data* ch, int instrument);


// the base class for all songs.  Has some extra info over spells in
// that it records the lyrics, tempo, etc.
class SongInfo : public spell_info {
public:
    // basic initializer.  Make sure we're flagged as a song,
    // otherwise just pass-along our arguments.  The really useful
    // fields get filled in later by "boot"
    SongInfo(const char* iName,
             int iNumber,
             int iMana,
             int iFlags,
             byte* iLevels)
            : spell_info(iName, iNumber, 1, iMana,
                         WHILE_SITTING | whFighting,
                         (iFlags | TAR_SONG) & ~TAR_SKILL,
                 iLevels) {
        title = "";
        flags = 0;
        tempo = 0;
        instrument = 0;
    }
    
    ~SongInfo() {
        while (!lines.empty()) {
            lines.pop_back();
        }
    }
    
    // basic interface for the sing command.  Once we've found the
    // song we wind up in sing(...) for further processing.  This
    // allows individual songs to add conditions.
    virtual void	sing(char_data* bard, const char* args);

    // see if any special requirements of the song are met.
    virtual bool	presing(char_data* bard);

    // we've reached a point in the song where the song should
    // actually take affect, see if we've done it right and take
    // affect on somebody
    virtual bool	affect(char_data* ch);

    // see if we can restart a song that has reached it's end
    virtual bool	reset(char_data* ch);

    // read in the lyrics and other bits of trivia from the data
    // file.  Not sure how truly useful this is, songs are initialized
    // in a strange mixture of dynamic from files and static from
    // code, but oh well...
    static void		boot(const char* file);
    static void		unboot(const char* file);

    // locate a song.  These differ from the LocateBy... methods in
    // that they verify that it really is a song we're dealing with
    static SongInfo*	find(const char* name);
    static SongInfo*	find(int num);

    // how much mana to dock them, this may vary by singer, so it's a
    // v-func
    virtual int		UsesMana(char_data* ch) {
        return min_usesmana;
    }

    sstring_t		title;			// a little bit nicer name
    dword		flags;			// any applicable flags
    int			tempo;			// how fast it'll be sung
    int			instrument;		// instrument required
    int			duration;		// how long affect lasts
    vector<sstring_t, collectable>	lines;	// the actual song itself
}
;


// this is the periodic event that really does the work of having the
// bard sing a song, line-by-line over time
class bardic_event_t : public event_t {
public:
    // standard initialization type stuff, including copying flags
    // into the mob_act flags if necessary.
    bardic_event_t(char_data* singer, SongInfo* song, int line);

    // destructor, mostly just make sure we haven't left the poor
    // sucker unable to do anything else.
    ~bardic_event_t(void);

    // real periodic effort in singing.  Find the line to utter, utter
    // it, and if it's an affecting line, ask the song to do the right
    // thing.
    void process(int now);

protected:
    SongInfo*		m_song;
    unsigned		m_line;
    GAMEDATA		m_singer;
};


// Utility procs for bardic song affects.  Basically what we do is
// every time the song activates (periodically for ongoing affects) we
// update the event.  If the event ever fires, the affect gets
// removed.
class song_affect : public affected_type {
public:
    // all the normal initialization fun and games
    song_affect(char_data* bard, char_data* victim,
                dword duration, int skill, va_list args);
    song_affect(char_data* bard, char_data* victim,
                dword duration, int skill, ...);

    // oops, it timed out so we gotta nuke the affect
    virtual void	process(int now);

    // refresh by requeueing us an appropriate period of time later
    virtual void	requeue(void);
};


#define GETN(fld) \
{ \
    long tmp; \
    if(!parse_number("song file", #fld, vnum, (const char**) &ptr, &tmp)) \
	break; \
    fld = tmp; \
}

void SongInfo::boot(const char* file) {
    FILE*	fp;
    char	buf[MAX_STRING_LENGTH];
    int		vnum = -1;

    if(!(fp = fopen(file, "r"))) {
        print_log("%s: %s", file, strerror(errno));
        return;
    }

    while(fgets(buf, sizeof(buf), fp) != NULL && buf[0] != '$') {
retry:
        if(buf[0] != '#')
            log_expect(file, vnum, "#", buf);

        char* ptr = buf + 1;
        GETN(vnum);

        SongInfo*	song = find(vnum);

        if(!song) {
            print_log("Unknown song #%d", vnum);

            while(fgets(buf, sizeof(buf), fp) != NULL &&
                    buf[0] != '$' &&
                    buf[0] != '#')
                ;

            if(buf[0] == '#')
                goto retry;

            break;
        }

        if(song->title)
            print_log("Song reinited: %d", vnum);

        song->title.fread(fp);

        ptr = fgets(buf, sizeof(buf), fp);
        GETN(song->tempo);
        GETN(song->duration);
        GETN(song->flags);
        if(IS_SET(song->flags, SONG_INSTRUMENT)) {
            GETN(song->instrument);
        } else
            song->instrument = 0;

        char* lines = fread_string(fp);

        ptr = strtok(lines, "\n");
        do {
            while(*ptr == '\r')
                ptr++;

            song->lines.push_back(ptr);
        } while((ptr = strtok(NULL, "\n")));

        /* eliminate any trailing blank lines */
        while(!song->lines.empty() && !(song->lines.back())) {
            song->lines.pop_back();
        }

        delete[] lines;
    }
}

//FIXME: - talk about a cludge! :P
void SongInfo::unboot(const char* file) {
    FILE*	fp;
    char	buf[MAX_STRING_LENGTH];
    int		vnum = -1;

    //opening files in order to know what to erase - whatever next!
    if(!(fp = fopen(file, "r"))) {
        print_log("%s: %s", file, strerror(errno));
        return;
    }

    // did i mention cludge yet?
    while(fgets(buf, sizeof(buf), fp) != NULL && buf[0] != '$') {
retry:
        if(buf[0] != '#')
            log_expect(file, vnum, "#", buf);

        char* ptr = buf + 1;
        GETN(vnum);

        // get the info!
        SongInfo*	song = find(vnum);

        if(!song) {
            print_log("Unknown song #%d", vnum);

            while(fgets(buf, sizeof(buf), fp) != NULL &&
                    buf[0] != '$' &&
                    buf[0] != '#')
                ;

            if(buf[0] == '#')
                goto retry;

            break;
        }

        // move along - nothing to see here.
        char* lines = fread_string(fp);
        delete[] lines;

        // hope this works! :)
        song->title = "";

        // move along - nothing to see here.
        ptr = fgets(buf, sizeof(buf), fp);
        GETN(song->tempo);
        GETN(song->duration);
        GETN(song->flags);
        if(IS_SET(song->flags, SONG_INSTRUMENT)) {
            GETN(song->instrument);
        } else
            song->instrument = 0;

        // move along - nothing to see here.
        lines = fread_string(fp);
        delete[] lines;
        
        /* free the memory we came to free */
        while(!song->lines.empty()) {
            song->lines.pop_back();
        }

    }
}

void SongInfo::sing(char_data* ch, const char* args) {
    // can't sing in silence
    if(apply_soundproof(ch))
        return;

    // make sure we're sufficient level to sing it
    if(min_level[BARD_LEVEL_IND] > GET_LEVEL(ch, BARD_LEVEL_IND)) {
        send_to_char("You can't remember the words.\n\r", ch);
        return;
    }

    // make sure we've learned it at least a little
    if(ch->skills.empty()  || !ch->skills[skill].learned) {
        send_to_char("You haven't learned it yet.\n\r", ch);
        return;
    }

    // violent action in peaceful room?
    if(IS_SET(targets, TAR_VIOLENT) &&
            check_peaceful(ch, "Impolite actions are banned here.\n\r")) {
        return;
    }

    // already singing?
    if(ch->timers[SING_TIMER]) {
        send_to_char("One at a time, Elvis!\n\r", ch);
        return;
    }

    // appropriate position?
    if(!IS_SET(minimum_position, 1 << GET_POS(ch))) {
        switch(GET_POS(ch)) {
        case POSITION_SLEEPING :
            send_to_char("You dream of being a great bard.\n\r", ch);
            break;
        case POSITION_RESTING :
            send_to_char("You can't concentrate enough while resting.\n\r",ch);
            break;
        case POSITION_SITTING :
            send_to_char("You can't do this sitting!\n\r", ch);
            break;
        default:
            send_to_char("It seems like you're in pretty bad shape!\n\r",ch);
            break;
        }
        return;
    }

    if(MOUNTED(ch) && !IS_SET(minimum_position, whMounted)) {
        send_to_char("You can't concentrate aboard this beast.\n\r",
                     ch);
        return;
    }

    if(FIGHTING(ch) && !IS_SET(minimum_position, whFighting)) {
        send_to_char("You're a little busy right now.\n\r", ch);
        return;
    }

    // if it needs an instrument they must have either the instrument
    // or acappella skill
    if(IS_SET(flags, SONG_INSTRUMENT) &&
            !has_instrument(ch, instrument)) {
        if(!can_do(ch, SKILL_ACAPPELLA, true)) {
            send_to_char(
                "Hey Elvis, you don't have the right instrument!\n\r", ch);
            return;
        } else
            send_to_char(
                "You do the best you can with no accompaniment.\n\r", ch);
    }

    // finally check any song-specific requirements
    if(!presing(ch))
        return;

    // copy appropriate flags from song to our affects
    if(IS_SET(flags, SONG_INTERRUPTIBLE))
        SET_BIT(ch->mob_act, ACT_INTER);
    if(IS_SET(flags, SONG_IMMOBILE))
        SET_BIT(ch->mob_act, ACT_IMMOBILE);
    if(IS_SET(flags, SONG_CONCENTRATE))
        SET_BIT(ch->mob_act, ACT_CONCEN);

    // tell the room ALL about it
    send_to_char("You sing a bardic tale.\n\r", ch);
    act("$n begins a bardic tale.", FALSE, ch, NULL, NULL, TO_ROOM);

    // finally, if it's an aggressive song, warn the zone
    if(targets & TAR_VIOLENT)
        act("Bardic tunes fill the air.", FALSE, ch, NULL, NULL, ACT_TO_ZONE);

    // create the periodic event which will actually do the singing.
    // Note that unlike normal events, we fire songs off with a
    // process so that they immediately sing the first line
    bardic_event_t* event = new bardic_event_t(ch, this, 0);
    event->process(0);
}

bool SongInfo::presing(char_data* ch) {
    return true;
}

bool SongInfo::affect(char_data* ch) {
    int chance = 0;
    int alt = 0;
    int roll = 0;

    if(!(flags & SONG_INSTRUMENT)) {
        // song takes no accompaniment, success is song ability
        // modified by singing ability
        chance = (ch->skills[SKILL_SING].learned *
                  ch->skills[skill].learned *
                  100);
    } else if(has_instrument(ch, instrument)) {
        // they have an appropriate instrument, success is song
        // ability modified by singing and instrument
        chance = (ch->skills[SKILL_SING].learned *
                  ch->skills[skill].learned *
                  ch->skills[SKILL_PLAY].learned);
        alt = SKILL_PLAY;
    } else if(can_do(ch, SKILL_ACAPPELLA, true, false)) {
        // they don't have the right instrument, but they've
        // figured out how to sing acappella, success is song
        // ability modified by singing and acappella, halved
        chance = (ch->skills[SKILL_SING].learned *
                  ch->skills[skill].learned *
                  ch->skills[SKILL_ACAPPELLA].learned);
        alt = SKILL_ACAPPELLA;
        chance /= 2;
    }

    if((roll = number(0, 1000000)) >= chance) {
        obj_data*	object;

        send_to_char("You flub your lines!\n\r", ch);

        // see if they break it
        if((object = find_instrument(ch, instrument)) != NULL) {
            chance += (1000000 - chance) * 90 / 100;
            if(roll >= chance) {
                if(object->value[1] > 1) {
                    send_to_char("You damage your instrument.\n\r", ch);
                    object->value[1]--;
                } else {
                    send_to_char("You break your instrument.\n\r", ch);
                    MakeScrap(ch, object, 0);
                }
            }
        }


        // if they had no chance then they can't improve didly
        if(chance == 0)
            return false;

        // give them a chance to improve one of the skills, but
        // they can't improve both from one attempt
        (void) (
            LearnFromMistake(ch, SKILL_SING, false) ||
            LearnFromMistake(ch, skill, false) ||
            !alt ||
            LearnFromMistake(ch, alt, false)
        );

        return false;
    }

    cast(GET_MAX_LEVEL(ch), ch, NULL, SPELL_TYPE_SONG, NULL);

    return true;
}

bool SongInfo::reset(char_data* ch) {
    return (flags & SONG_REPEAT) != 0;
}

// glue routine so that SongInfo is a completely local class
void boot_songs(const char* file) {
    SongInfo::boot(file);
}

// doesn't do anything for now, conceptually should go through and
// unload all the string info
// indeed it should - so it shall... :)
void unload_songs(const char* file) {
    SongInfo::unboot(file);
}

SongInfo* SongInfo::find(const char* name) {
    SongInfo*	song = (SongInfo*) spell_info::SpellByName(name, NULL);

    return (song && song->type() == SPELL_TYPE_SONG) ? song : 0;
}

SongInfo* SongInfo::find(int num) {
    SongInfo*	song = (SongInfo*) spell_info::SpellByNumber(num);

    return (song && song->type() == SPELL_TYPE_SONG) ? song : 0;
}


bardic_event_t::bardic_event_t(char_data* singer, SongInfo* song, int line)
        : event_t("sing: %s %s", GET_NAME(singer), (const char*) song->title) {
    m_song = song;
    m_line = line;
    m_singer = singer->Ident();

    singer->timers[SING_TIMER] = this->EventIdent();	// only one song at a time!

    if(IS_SET(song->flags, SONG_INTERRUPTIBLE))
        SET_BIT(singer->mob_act, ACT_INTER);

    if(IS_SET(song->flags, SONG_IMMOBILE))
        SET_BIT(singer->mob_act, ACT_IMMOBILE);
}


// destructor, mostly just make sure we haven't left the poor
// sucker unable to do anything else.
bardic_event_t::~bardic_event_t(void) {
    char_data*	ch = FindChar(m_singer);

    if(ch) {
        REMOVE_BIT(ch->mob_act, ACT_IMMOBILE);
        REMOVE_BIT(ch->mob_act, ACT_INTER);
        REMOVE_BIT(ch->mob_act, ACT_CONCEN);
        ch->timers[SING_TIMER] = 0;
        OccurToMob(ch, NULL, occurTimeOut, 0, NULL);
    }
}


// real periodic effort in singing.  Find the line to utter, utter it,
// and if it's an affecting line, ask the song to do the right thing.
void bardic_event_t::process(int now) {
    char_data*	ch = FindChar(m_singer);
    int			doit = false;
    const char*		line;

    if(!ch)				// singer disappeared
    {					// we better do likewise
        delete this;
        return;
    }
    room_data* room = real_roomp( ch->in_room );

    // Sadis
    // SILENCE squashes active songs
    if( room ) {
        if( IS_SET( room->room_flags, SILENCE ) ) {
            act("You try to sing, but nothing comes out.", FALSE, ch, NULL, NULL, TO_CHAR);
            act("$n mouthes the words to a song.", FALSE, ch, NULL, NULL, TO_ROOM);
            delete this;
            return;
        }
    }
    // Minimum position of our song should probably be enforced while singing
    // in addition to when we try to sing.
    // appropriate position?
    if(!IS_SET(m_song->minimum_position, 1 << GET_POS(ch))) {
        switch(GET_POS(ch)) {
        case POSITION_SLEEPING :
            send_to_char("You dream of being a great bard.\n\r", ch);
            delete this;
            return;
            break;
        case POSITION_RESTING :
            send_to_char("You can't concentrate enough while resting.\n\r",ch);
            delete this;
            return;
            break;
        case POSITION_SITTING :
            send_to_char("You can't do this sitting!\n\r", ch);
            delete this;
            return;
            break;
        default:
            send_to_char("It seems like you're in pretty bad shape!\n\r",ch);
            delete this;
            return;
            break;
        }
        return;
    }

    if(MOUNTED(ch) && !IS_SET(m_song->minimum_position, whMounted)) {
        send_to_char("You can't concentrate aboard this beast.\n\r",
                     ch);
        delete this;
        return;
    }


    // violent action in peaceful room?  if so, should probably quit
    if(IS_SET(m_song->targets, TAR_VIOLENT) &&
            check_peaceful(ch, "Impolite actions are banned here.\n\r")) {
        delete this;
        return;
    }

    unhide(ch);				// can't perform AND hide...

    // charge mana on the first line of each song
    if(m_line == 0) {
        int	needed = m_song->UsesMana(ch);

        if(GET_MANA(ch) < needed) {
            print_ch(ch, "You don't have enough mana.\n\r");
            delete this;
            return;
        }

        use_mana(ch, needed);
    }

    // bards become visible when singing 3rd line
    if(m_line >= 2)
        appear(ch);

    line = m_song->lines[m_line];	// find the right line
    if(*line == '*')			// check for affecting line
    {
        doit++;
        line++;
    }

    // sing it baby!
    if(*line) {
        act("You sing '$T'", FALSE, ch, NULL, (char*) line, TO_CHAR);
        act("$n sings '$T'", FALSE, ch, NULL, (char*) line, TO_ROOM);
    }

    // take the affect if it's supposed to happen now, if they've
    // blown singing it bail
    if(doit && !m_song->affect(ch)) {
        delete this;
        return;
    }

    // see if it's all sung
    if(++m_line >= m_song->lines.size()) {
        // repeating song, set to play it over again from the
        // start.  Probably should be a way to start a chorus in
        // the middle, but oh well.
        if(m_song->reset(ch))
            m_line = 0;
        else {
            // non-repeating, we're all done for now
            delete this;
            return;
        }
    }

    // if song takes concentration mark them busy so they can't do
    // anything else until the next line is ready.  Note that this
    // could make repeating concentration songs very bad?  Make
    // sure they can at least abort at some point.
    if(IS_SET(m_song->flags, SONG_CONCENTRATE))
        WAIT_STATE(ch, m_song->tempo);

    // requeue to sing the next line
    queue(next_pulse(m_song->tempo), TRUE);
}



song_affect::song_affect(char_data* bard, char_data* victim,
                         dword duration, int skill, ...)
        : affected_type(victim, bard, SPELL_TYPE_SONG, skill,
                duration, 0, APPLY_LAST) {
    tag("song: %s v(%s) b(%s)",
        spell_name(skill), GET_NAME(victim), GET_NAME(bard));

    va_list	args;
    va_start(args, skill);
    set_affects(args);
    va_end(args);
}

song_affect::song_affect(char_data* bard, char_data* victim,
                         dword duration, int skill, va_list args)
        : affected_type(victim, bard, SPELL_TYPE_SONG, skill,
                duration, 0, args) {
    tag("song: %s v(%s) b(%s)",
        spell_name(skill), GET_NAME(victim), GET_NAME(bard));
}

// oops, it timed out so we gotta nuke the affect
void song_affect::process(int now) {
    expire();
}


// refresh by requeueing us an appropriate period of time later
void song_affect::requeue(void) {
    event_t::cancel();			// NOTE: bypass wearoff
    queue(next_pulse(duration()), TRUE);
}


// create or update a song affect on a victim.  If the song is already
// affecting the victim we just refresh it, otherwise we create a new
// one and add it on.
void add_song_affect(char_data* bard, char_data* victim,
                     int duration, int song, ...) {
    list<affected_type*>::iterator	afp;
    va_list			args;

    // first see if we're just updating an existing affect
    for (afp = victim->affected.begin(); afp!= victim->affected.end(); afp++)
        if ((*afp)->type() == song) {
            // that's it, just reschedule expiration
            (*afp)->requeue();

            return;
        }

    va_start(args, song);
    song_affect* e = new song_affect(bard, victim, duration, song, args);
    va_end(args);

    e->requeue();
}


//
// Determine if the bard is holding an appropriate instrument for the
// given song.
//
bool is_instrument(obj_data* obj, int instrument) {
    // does it exist and is it an instrument?
    if(!obj || obj->type_flag != ITEM_INSTRUMENT)
        return false;

    return (instrument == 0 ||			// any instrument will do
            instrument == ObjVnum(obj) ||	// specific instrument
            instrument == obj->value[0]);	// instrument class
}

bool has_instrument(char_data* ch, int instrument) {
    return (is_instrument(FindObject(ch->equipment[WEAR_ONHAND]), instrument) ||
            is_instrument(FindObject(ch->equipment[WEAR_OFFHAND]), instrument));
}

obj_data* find_instrument(char_data* ch, int instrument) {
    if(is_instrument(FindObject(ch->equipment[WEAR_ONHAND]), instrument))
        return FindObject(ch->equipment[WEAR_ONHAND]);

    if(is_instrument(FindObject(ch->equipment[WEAR_OFFHAND]), instrument))
        return FindObject(ch->equipment[WEAR_OFFHAND]);

    return NULL;
}


//
// song implementations begin here, most of them are pretty straight-
// forward since the majority of the work is done generically by the
// various functions and events above.
//
#define REGISTER_SONG(name, level) \
byte SPELL_CLASS(name)::levels[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, level};\
static SPELL_CLASS(name) name##_register;


class SPELL_CLASS(sugar_plum) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(sugar_plum)(void)
            : SongInfo("sugar plum",  SONG_SUGAR_PLUM, 20, TAR_SONG, levels) {}

    virtual void cast(SPELL_CLASS_CAST_ARGS) {
        char_data* mob;

        if(!CountFollowers(ch, NULL))
            return;

        if(!(mob = make_mobile(VNUM_SUGAR_PLUM, VIRTUAL))) {
            log("bad mob vnum in sugar plum");
            return;
        }

        char_to_room(mob, ch->in_room);

        act("$N suddenly appears in the room.", FALSE, ch, 0, mob, TO_ROOM);
        act("$N suddenly appears in the room.", FALSE, ch, 0, mob, TO_CHAR);

        MakeCharmed(ch, mob, level, SONG_SUGAR_PLUM, -4, TRUE);

        mob->exp = 0;
    }

    int logic (char_data* ch, char_data *vict ) {
        if( !IS_DARK( ch->in_room ) )
            return (0);

        if( IS_AFFECTED(ch, AFF_INFRAVISION ) ||
                IS_AFFECTED( ch, AFF_GREAT_SIGHT ) ||
                IS_AFFECTED( ch, AFF_TRUE_SIGHT ) )
            return (0);

        if( ch->timers[SING_TIMER] )
            return (0);

        if( !has_instrument( ch, 0) )
            return (1);

        return (2);
    }

    void pre_call (char_data* ch, char_data *vict ) {
        sing( ch, NULL );
    }

};
REGISTER_SONG(sugar_plum, 3);


class SPELL_CLASS(lumberjack) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(lumberjack)(void)
            : SongInfo("lumberjack",  SONG_LUMBERJACK, 5,
               TAR_SONG | TAR_AREA | TAR_VIOLENT, levels) {}

    virtual void spell(SPELL_ARGS) {
        if (target && typeid(*target)==typeid(char_data)) {
             char_data* tar_ch = (char_data*) target;
             add_song_affect(ch, tar_ch, duration, skill,
                            APPLY_DEX, -(level + 9) / 10, 0,
                            APPLY_SPEED, -1, 0,
                            APPLY_LAST);
        }
    }
};
REGISTER_SONG(lumberjack, 45);


class SPELL_CLASS(hiho) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(hiho)(void)
            : SongInfo("hi ho",  SONG_HIHO, 25, TAR_AREA, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        int dam = 5 * max(1, level);

        if(GET_MOVE(victim) < GET_MAX_MOVE(victim)) {
            send_to_char("You feel refreshed.\n\r", victim);
#if 0
            // this is really spammy perhaps, let's leave it out for now
            act("$n feels refreshed.",TRUE, victim, 0, 0, TO_ROOM);
#endif

            use_move(victim, -dam);
        } else if (!IS_PC(ch) && (victim == ch)) {
            //if mob is singing hi ho and is at full movement
            //wait a pulse, then stop singing
            WAIT_STATE(ch, 1 );
            command_interpreter( ch, "abort", 1 );
        }

    }

    int logic (char_data* ch, char_data *vict ) {
        // already singing, don't even try to sing more
        if( ch->timers[SING_TIMER] )
            return (0);
        // if we're already full, don't sing
        if( GET_MOVE(ch) >= (GET_MAX_MOVE(ch)*10)/11 )
            return (0);
        // if we're using an instrument, YAY
        if( has_instrument( ch, 0 ) )
            return (2);
        // if we have acapella, that'll do too.. but we don't like it!
        if( can_do(ch, SKILL_ACAPPELLA, true) )
            return (1);
        // no instrument, no acapella.. tough luck for us
        return (0);
    }

    void pre_call (char_data* ch, char_data *vict ) {
        // this is our choice, sing it
        sing( ch, NULL );
    }

};
REGISTER_SONG(hiho, 17);


class SPELL_CLASS(sandman) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(sandman)(void)
            : SongInfo("sandman",  SONG_SANDMAN, 15,
               TAR_AREA | TAR_VIOLENT, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        if (GET_POS(victim)<=POSITION_SLEEPING)
            return;

        if(NewSkillSave(ch, victim, skill, 0, IMM_SLEEP))
            return;

        MakeAffect(ch, victim, type, SONG_SANDMAN, min(5, level), 0,
                   APPLY_NONE, 0, AFF_SLEEP,
                   APPLY_LAST);

        send_to_char("The lullaby puts you to sleep.\n\r", victim);
        act("$n lets out a big yawn and goes to sleep.",
            TRUE,victim,0,0,TO_ROOM);
        SET_POS(victim, POSITION_SLEEPING);

        if(victim->fighting == ch->Ident())
            stop_fighting(ch);

        stop_fighting(victim);
    }
};
REGISTER_SONG(sandman, 9);


class SPELL_CLASS(brain_damage) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(brain_damage)(void)
            : SongInfo("brain damage",  SONG_BRAIN_DAMAGE, 50,
               TAR_AREA | TAR_VIOLENT, levels) {
        // can't do this if you're already fighting
        minimum_position &= ~whFighting;
    }

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        if(affected_by_spell(victim, SONG_BRAIN_DAMAGE))
            return;

        int hp = GET_HIT(victim);		// see if damaged
        GAMEDATA id = victim->Ident();		// in case they croak

        damage(ch, victim, dice(level, 15), SONG_BRAIN_DAMAGE, NULL);

        // if they still exist and they took some damage stupid 'em up
        // for awhile.
        if(FindChar(id) == victim && hp != GET_HIT(victim) && victim->live()) {
            MakeAffect(ch, victim, type, SONG_BRAIN_DAMAGE, 3, 0,
                       APPLY_INT, -(level + 9) / 10, 0,
                       APPLY_LAST);
        }
    }
};
REGISTER_SONG(brain_damage, 67);

bool can_attack(char_data* ch, char_data* victim) {
    return ((victim != ch) &&
            (victim->master != ch->Ident()) &&
            !IS_SET(victim->flags, PLR_NOHASSLE) &&
            !IS_SET(victim->mob_act, ACT_LIQUID) &&
            !sneak_test(ch, victim) &&
            !in_group(ch, victim) &&
            CAN_SEE(ch, victim));
}

char_data*	RandomOpponent(char_data* ch, char_data* cont) {
    int		points;
    room_data*	rp = real_roomp(ch->in_room);

    if(FIGHTING(ch))
        return FindChar(FIGHTING(ch));

    if(!rp)
        return NULL;

    points = 0;
    CHAR_IN_GDLIST(victim, rp->people)
    if(!can_attack(ch, victim) ||
            victim == cont ||
            in_group(victim, cont))
        continue;

    // this guy would work
    points++;

    // this guy's annoying he gets an extra chance
    if(IS_SET(victim->mob_act, ACT_ANNOYING))
        points++;

    // this guy's not paying attention
    if(!AWAKE(victim))
        points++;
    END;

    points = number(0, points);
    CHAR_IN_GDLIST(victim, rp->people)
    if(!can_attack(ch, victim) ||
            victim == cont ||
            in_group(victim, cont))
        continue;

    // this guy would work
    points--;

    // this guy's annoying he gets an extra chance
    if(IS_SET(victim->mob_act, ACT_ANNOYING))
        points--;

    // this guy's not paying attention
    if(!AWAKE(victim))
        points--;

    if(points <= 0)
        return victim;
    END;

    return NULL;
}

class SPELL_CLASS(erik_the_awful) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(erik_the_awful)(void)
            : SongInfo("erik the awful",  SONG_ERIK, 50, TAR_AREA, levels) {}

    virtual void spell(SPELL_ARGS) {
        char_data*	opp;
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;

        if(ch == victim || IS_AFFECTED(ch, AFF_BERSERK))
            return;

        if(GET_MOVE(victim) < 10) {
            send_to_char("You're just too beat.\n\r", victim);
            return;
        }

        use_move(victim, 10);
        SET_BIT(victim->affected_by, AFF_BERSERK);

        if(!FIGHTING(victim) && (opp = RandomOpponent(victim, ch))) {
            act("Suddenly enraged you pounce on $N.",
                FALSE, victim, NULL, opp, TO_CHAR);
            act("$N's eyes fill with rage as they attack you.",
                FALSE, opp, NULL, victim, TO_CHAR);
            act("$n's eyes fill with rage as they attack $N.",
                FALSE, victim, NULL, opp, TO_ROOM);

            player_attack(ch, victim);
            // PATTACK BUG
            StartFight(victim, opp, false, false);
        }
    }
};
REGISTER_SONG(erik_the_awful, 29);

class judas_affect : public song_affect {
public:
    judas_affect(char_data* bard, char_data* victim, int duration) :
    song_affect(bard, victim, duration, SONG_JUDAS, APPLY_LAST) {}

    virtual void do_expire(void) {
        char_data*	victim = dynamic_cast<char_data*>(holder());
        char_data*	bard = dynamic_cast<char_data*>(caster());
        if (!victim || !bard)
            return;

        stop_fighting(victim);

        if(victim->in_room == bard->in_room) {
            do_say(victim, "You foul, lying scum!  You'll die for that!", 0);
            player_attack(bard, victim);
            StartFight(victim, bard, false, false);
        } else {
            do_say(victim, "I'll kill that lying scum!", 0);
            AddHated(victim, bard);
        }
    }
};

class SPELL_CLASS(judas) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(judas)(void)
            : SongInfo("judas",  SONG_JUDAS, 10, TAR_AREA | TAR_VIOLENT, levels) {}

    virtual void spell(SPELL_ARGS) {
        char_data* opp;
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;

        // give mob a saving throw
        if(NewSkillSave(ch, victim, SONG_JUDAS, 0, IMM_SONIC))
            return;

        // remove any old judas affects
        affect_from_char(victim, SONG_JUDAS);

        // give them a judas affect, net result is this thing could
        // wear off and get the bard killed
        (new judas_affect(ch, victim, duration))->requeue();

        // if they're already fighting or can't find anybody else to
        // harass just ignore it
        if(FIGHTING(victim) || ((opp = RandomOpponent(victim, ch))) == NULL)
            return;

        // start the fight immediately
        player_attack(ch, victim);
        // PATTACK BUG
        StartFight(victim, opp, false, false);
    }
};
REGISTER_SONG(judas, 49);

class SPELL_CLASS(drink) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(drink)(void)
            : SongInfo("drink",  SONG_DRINK, 40, TAR_AREA, levels) {}

    virtual void cast(SPELL_CLASS_CAST_ARGS) {
        act("$n passes out food and wine and there's a party!",
            TRUE, ch, NULL, NULL, TO_ROOM);
        send_to_char("You get everybody drunk!\n\r", ch);

        SongInfo::cast(level, ch, arg, type, target);
    }

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        send_to_char(
            "You drink, you get drunk, you fall down.  No problem.\n\r", victim);

        victim->conditions[FULL] = 24;
        victim->conditions[THIRST] = 24;
        victim->conditions[DRUNK] = 8;

        // bard doesn't get as drunk
        victim->conditions[DRUNK] /= 2;

        // burp
        if(number(1, 6) == 1)
            do_action(victim, "", 106);

        // puke
        if(number(1, 6) == 1) {
            do_action(victim, "", 30);
            for(int i = 0 ; i < 3 ; ++i)
                victim->conditions[i] /= 2;
        }
    }
};
REGISTER_SONG(drink, 65);


class SPELL_CLASS(home) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(home)(void)
            : SongInfo("home",  SONG_HOME, 40, TAR_AREA, levels) {}

    void sing(char_data* ch, const char* args) {
        SongInfo::sing(ch, args);
    }

    virtual void spell(SPELL_ARGS) {
        if(real_roomp(GET_HOME(ch)) == NULL)
            GET_HOME(ch) = ROOM_RECALL;
        int		room = GET_HOME(ch);
        room_data*	rp = real_roomp(room);
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;

        if(!rp) {
            print_log("fubar in home_class, no room %d", room);
            return;
        }

        if((IS_SET(rp->room_flags, IMMORT_RM) &&
                !IS_GOD(victim)) ||
                (IS_SET(rp->room_flags, GOD_RM) &&
                 GET_TRUST(victim) < TRUST_LORD) ||
                !(rp = real_roomp(victim->in_room)) ||
                IS_SET(rp->room_flags, NO_RECALL)) {
            send_to_char("An unknown force keeps you where you are.\n\r",
                         victim);
            return;
        }

        if(MOUNTED(victim)) {
            send_to_char("Better get off this beast first.\n\r", victim);
            return;
        }

        if(RIDDEN(victim)) {
            send_to_char("Better lose the deadweight first.\n\r", victim);
            return;
        }

        act("$n disappears in a puff of smoke!",
            TRUE, victim, 0, 0, TO_ROOM);
        char_from_room(victim);
        char_to_room(victim, room);
        act("$n suddenly appears in a puff of smoke!",
            TRUE, victim, 0, 0, TO_ROOM);

        do_look(victim, "",15);
    }
};
REGISTER_SONG(home, 59);


class SPELL_CLASS(masquerade) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(masquerade)(void)
            : SongInfo("masquerade",  SONG_MASQUERADE, 15, TAR_SELF_ONLY, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        if(IS_NEUTRAL(victim))
            add_song_affect(ch, victim, duration, skill,
                            APPLY_NONE, 0, AFF_MASQUERADE,
                            APPLY_LAST);
    }
};
REGISTER_SONG(masquerade, 27);

class SPELL_CLASS(angel) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(angel)(void)
            : SongInfo("angel",  SONG_ANGEL, 0, TAR_AREA, levels) {}

    virtual int UsesMana(char_data* ch) {
        return heal(ch);
    }

    virtual void cast(SPELL_CLASS_CAST_ARGS) {
        act("The soothing tunes of $n seem to be healing wounds.",
            FALSE, ch, NULL, NULL, TO_ROOM);
        send_to_char("You heal their wounds!\n\r", ch);

        SongInfo::cast(level, ch, arg, type, target);
    }

    virtual void spell(SPELL_ARGS) {
        int	hp = heal(ch);
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;

        if(IsUndead(victim))
            hp /= 2;

        if(GET_HIT(victim) < GET_MAX_HIT(victim)) {
            if(victim == ch)
                act("The soothing tunes heal your wounds.",
                    FALSE, ch, 0, victim, TO_VICT);
            else
                act("The soothing tunes of $n heal your wounds.",
                    FALSE, ch, 0, victim, TO_VICT);

            use_hp(victim, -hp);
            update_pos(victim);
        } else if(!IS_PC(ch) && (victim == ch)) {
            //if mob is singing angel and is fully healed
            //wait a pulse, then stop singing
            WAIT_STATE(ch, 1 );
            command_interpreter( ch, "abort", 1 );
        }
    }

    virtual int heal(char_data* ch) {
        return 10 + (GET_LEVEL(ch, BARD_LEVEL_IND)
                     - levels[BARD_LEVEL_IND]) / 2;
    }

    int logic (char_data* ch, char_data *vict ) {
        // already singing, don't even try to sing more
        if( ch->timers[SING_TIMER] )
            return (0);
        // if we're already full, don't sing
        if( GET_HIT(ch) >= (GET_MAX_HIT(ch)*10)/11 )
            return (0);
        // if we're using an instrument, YAY
        if( has_instrument( ch, 0 ) )
            return (2);
        // if we have acapella, that'll do too, but we don't like it!
        if( can_do(ch, SKILL_ACAPPELLA, true) )
            return (1);
        // no instrument, no acapella.. tough luck for us
        return (0);
    }

    void pre_call (char_data* ch, char_data *vict ) {
        // this is our choice, sing it
        sing( ch, NULL );
    }

};
REGISTER_SONG(angel, 13);


class SPELL_CLASS(silence) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(silence)(void)
            : SongInfo("silence",  SONG_SILENCE, 40,
               TAR_AREA | TAR_VIOLENT, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        add_song_affect(ch, victim, duration, skill,
                        APPLY_NONE, 0, AFF_SILENCE,
                        APPLY_LAST);

        // start the fight immediately
        player_attack(ch, victim);
        StartFight(victim, ch, false, false);
    }
};
REGISTER_SONG(silence, 61);


class SPELL_CLASS(wabbit) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(wabbit)(void)
            : SongInfo("wabbit",  SONG_WABBIT, 10,
               TAR_AREA | TAR_VIOLENT, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        damage(ch, victim, dice(level, 7), SONG_BRAIN_DAMAGE, NULL);
    }
};
REGISTER_SONG(wabbit, 7);


class SPELL_CLASS(off_to_war) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(off_to_war)(void)
            : SongInfo("off to war", SONG_WAR, 10, TAR_AREA, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        send_to_char("A glow of power briefly surrounds you.\n\r", victim);
        add_song_affect(ch,
                        victim,
                        PULSE_PER_MUD_HOUR * (GET_MAX_LEVEL(ch) + 4) / 5,
                        skill,
                        APPLY_AC, -10 - level, 0,
                        APPLY_HITNDAM, (level + 9) / 10, 0,
                        APPLY_LAST);
    }

    int logic (char_data* ch, char_data *vict ) {
        // already singing, don't even try to sing more
        if( ch->timers[SING_TIMER] )
            return (0);
        // already have the affect, no point in spam
        if( affected_by_spell( ch, SONG_WAR ) )
            return (0);
        // if we're using a percussion instrument, YAY
        if( has_instrument( ch, INSTRUMENT_PERCUSSION ) )
            return (3);
        // if we have acapella, that'll do too
        if( can_do(ch, SKILL_ACAPPELLA, true) )
            return (3);
        // no instrument, no acapella.. tough luck for us
        return (0);
    }

    void pre_call (char_data* ch, char_data *vict ) {
        // this is our choice, sing it
        sing( ch, NULL );
    }

};
REGISTER_SONG(off_to_war, 1);


class SPELL_CLASS(banshee) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(banshee)(void)
            : SongInfo("wail of the banshee",
               SONG_BANSHEE, 15, TAR_AREA | TAR_VIOLENT, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        spell_fear(level, ch, type, victim);
    }
};
REGISTER_SONG(banshee, 5);


class SPELL_CLASS(life) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(life)(void)
            : SongInfo("life", SONG_LIFE, 20,
               TAR_SELF_ONLY | TAR_DEFAULT_SELF, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        add_song_affect(ch,
                        victim,
                        PULSE_PER_MUD_HOUR * (GET_MAX_LEVEL(ch) + 4) / 5,
                        skill,
                        APPLY_NONE, 0, AFF_SENSE_LIFE,
                        APPLY_LAST);
    }
};
REGISTER_SONG(life, 51);


class SPELL_CLASS(gift) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(gift)(void)
            : SongInfo("gift", SONG_BLESS, 30, TAR_AREA, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        add_song_affect(ch, victim,
                        PULSE_PER_MUD_HOUR * (GET_MAX_LEVEL(ch) + 4) / 5,
                        skill,
                        APPLY_SAVE_ALL, -(max(1, level/10)), 0,
                        APPLY_LAST);
    }

    int logic (char_data* ch, char_data *vict ) {
        // already singing, don't even try to sing more
        if( ch->timers[SING_TIMER] )
            return (0);
        // already have the affect, no point in spam
        if( affected_by_spell( ch, SONG_BLESS ) )
            return (0);
        // if we're using a percussion instrument, YAY
        if( has_instrument( ch, INSTRUMENT_STRING ) )
            return (3);
        // if we have acapella, that'll do, but we'd probably rather
        // do something else
        if( can_do(ch, SKILL_ACAPPELLA, true) )
            return (1);
        // no instrument, no acapella.. tough luck for us
        return (0);
    }

    void pre_call (char_data* ch, char_data *vict ) {
        sing( ch, NULL );
    }

};
REGISTER_SONG(gift, 25);


class dancing_affect : public song_affect {
public:
    dancing_affect(char_data* bard, char_data* victim, int duration) :
            song_affect(bard, victim, duration, SONG_DANCING,
                        APPLY_NONE, 0, AFF_DANCING,
                APPLY_LAST) {}

    ~dancing_affect(void) {}

    virtual void do_expire(void) {
        char_data*	victim = dynamic_cast<char_data*>(holder());
        char_data*	bard = dynamic_cast<char_data*>(caster());
        if (!victim || !bard)
            return;
          
        stop_fighting(victim);

        if(victim->in_room == bard->in_room) {
            do_say(victim, "You foul, lying scum!  You'll die for that!", 0);
            player_attack(bard, victim);
            StartFight(victim, bard, false, false);
        } else {
            do_say(victim, "I'll moiderize the bum!", 0);
            AddHated(victim, bard);
        }
    }
};

class SPELL_CLASS(dancing) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(dancing)(void)
            : SongInfo("dancing", SONG_DANCING, 10,
               TAR_AREA + TAR_VIOLENT, levels) {}

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        // give mob a saving throw
        if(NewSkillSave(ch, victim, SONG_DANCING, 0, IMM_SONIC))
            return;

        if(!IS_AFFECTED(victim, AFF_DANCING)) {
            act("$N begins to dance to your merry tune.",
                FALSE, ch, NULL, victim, TO_CHAR);
            act("$N begins to dance to $n's merry tune.",
                FALSE, ch, NULL, victim, TO_ROOM);
            act("You begin to dance to $n's merry tune.",
                FALSE, ch, NULL, victim, TO_VICT);
        }

        if(FIGHTING(victim))
            stop_fighting(victim);

        if(FIGHTING(ch))
            stop_fighting(ch);

        use_move(victim, GET_LEVEL(ch, BARD_LEVEL_IND));

        list<affected_type*>::iterator	afp;

        // first see if we're just updating an existing affect
        for (afp = victim->affected.begin(); afp != victim->affected.end(); afp++)
            if ((*afp)->type() == SONG_DANCING) {
                // that's it, just reschedule expiration
                (*afp)->requeue();

                return;
            }

        (new dancing_affect(ch, victim, duration))->requeue();
    }
};
REGISTER_SONG(dancing, 39);

class SPELL_CLASS(witch) : public SongInfo {
    static byte levels[NCLASS];

public:
    SPELL_CLASS(witch)(void)
            : SongInfo("witch", SONG_MANA, 0, TAR_AREA, levels) {}

    virtual bool presing(char_data* ch) {
        return reset(ch);
    }

    virtual bool reset(char_data* ch) {
        if(GET_MOVE(ch) < 10) {
            send_to_char("You're to exhausted to continue.\n\r", ch);
            return false;
        }

        obj_data* mistletoe = get_obj_in_list_num(OBJ_MISTLETOE, ch->carrying);

        if(!mistletoe) {
            send_to_char("You're all out of mistletoe.\n\r", ch);
            return false;
        }

        obj_from_char(mistletoe);
        extract_obj(mistletoe);

        act("$n mixes a concoction of mistletoe and passes it around.",
            FALSE, ch, NULL, NULL, TO_ROOM);
        act("You mix a concoction of mistletoe and pass it around.",
            FALSE, ch, NULL, NULL, TO_CHAR);

        return true;
    }

    virtual void cast(SPELL_CLASS_CAST_ARGS) {
        if(GET_MOVE(ch) < 10) {
            act("$n collapses from exhaustion.",
                FALSE, ch, NULL, NULL, TO_ROOM);
            act("You collapse from exhaustion.",
                FALSE, ch, NULL, NULL, TO_CHAR);
        } else
            SongInfo::cast(level, ch, arg, type, target);
    }

    virtual void spell(SPELL_ARGS) {
        assert(target && typeid(*target)==typeid(char_data));
        char_data* victim = (char_data*) target;
        int	mana;
        mana = (GET_LEVEL(ch, BARD_LEVEL_IND) -
                levels[BARD_LEVEL_IND]) / 10 + 10;

        if(GET_MOVE(victim) < 10) {
            act("$n collapses from exhaustion.",
                FALSE, victim, NULL, NULL, TO_ROOM);
            act("You collapse from exhaustion.",
                FALSE, victim, NULL, NULL, TO_CHAR);
            SET_POS(victim, POSITION_SITTING);
        } else {
            use_mana(victim, -mana);
            use_move(victim, 5);
        }
    }
};
REGISTER_SONG(witch, 75);

class instrument : public craft_event {
    static craft_stage	stages[];

public:
    instrument(char_data* player, dword result)	: craft_event(player, stages) {
        mResult = result;
    }

    void complete(bool success) {
        obj_data*	obj;
        char_data*	ch = player();

        if(!ch)
            return;

        if(success) {
            /* build the final result */
            if(!(obj = make_object(mResult, VIRTUAL))) {
                log("Serious screwup in craft_instrument.");
                return;
            }

            obj_to_char(obj, ch);
        } else
            LearnFromMistake(ch, SKILL_INSTRUMENT, false);
    }

private:
    dword	mResult;
};

craft_stage	instrument::stages[] =
    {
        {
            PULSE_VIOLENCE * 2,	SKILL_INSTRUMENT,	15,

            "You look for a nicely patterned piece of wood.\n\r",
            "$n begins looking carefully at the surrounding trees.",

            "You can't seem to find anything to suit your needs.\n\r",
            "$n grunts and places $s hands on $s hips in exasperation.",

            "You find an nice branch and begin crafting your instrument.\n\r",
            "$n picks a long, slender branch and begins crafting $s instrument.",

            TRUE
        },
        {
            PULSE_VIOLENCE,		SKILL_INSTRUMENT,	15,

            "You begin carving your instrument...\n\r",
            "$n begins carving the wood...",

            "You slip and damage the wood.\n\r",
            "$n slips, damages the wood, and throws the pieces to the ground.",

            "You are pleased with your results.\n\r",
            "$n seems pleased with the results.",

            TRUE
        },
        {
            0,			0,			0
        }
    };

void craft_instrument(char_data *ch, const craft_types_t* details) {
    if (!can_do(ch, SKILL_INSTRUMENT, FALSE))
        return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) {
        send_to_char("You must be in the woods to craft an instrument\n\r",
                     ch);
        return;
    }

    // drag out the actual construction
    (new instrument(ch, details->object))->process(0);
}

// user interface to the "sing <song>" command
void do_sing(COMMAND_ARGS) {
    char		title[MAX_STRING_LENGTH];
    SongInfo*		song;

    // can they actually sing?
    if(ch->skills.empty() || !ch->skills[SKILL_SING].learned || !IsHumanoid(ch)) {
        // if not fall back to the old emote
        do_action(ch, argument, 129);
        return;
    }
    //charmies lose ability to sing
    if (IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char("Sorry, you can't pull your thoughts together.\n\r", ch);
        return;
    }

    // find out what to sing
    argument = get_quoted(argument, title);
    if(!*title) {
        send_to_char("If sing we must then we must have something to sing.\n\r",
                     ch);
        return;
    }

    // locate the song itself
    if(!(song = SongInfo::find(title)) || !song->title) {
        send_to_char("You babble incoherently\n\r", ch);
        act("$n babbles incoherently.",
            FALSE, ch, NULL, NULL, TO_ROOM);
        return;
    }

    song->sing(ch, argument);
}


// list out the songs known to the system, probably should skip the
// ones that haven't been initialized, but we don't for now
void do_songs(COMMAND_ARGS) {
    string_block sb;
    sorted_skills	skills(BARD_LEVEL_IND,
                         GET_LEVEL(ch, BARD_LEVEL_IND),
                         false);

    sb.printf("Level Name            Title\n\r");

    while(!skills.empty()) {
        SongInfo*	song = (SongInfo*) skills.top();
        skills.pop();

        if(song->type() == SPELL_TYPE_SONG && song->title)
            sb.printf(" %3d  %-15s %s\n\r",
                      song->min_level[BARD_LEVEL_IND],
                      (const char*) song->name,
                      (const char*) song->title);
    }

    sb.page_string(ch);
}


void do_lore(COMMAND_ARGS) {
    obj_data*	obj;

    if(!can_do(ch, SKILL_LORE, false))
        return;

    if(NULL == (obj = get_obj_vis_accessible(ch, argument))) {
        send_to_char("I can't find it!\n\r", ch);
    } else if(number(1, 100) >= GET_SKILL(ch, SKILL_LORE)) {
        send_to_char("You remember nothing significant.\n\r", ch);
        LearnFromMistake(ch, SKILL_LORE, false);
        WAIT_STATE(ch, PULSE_VIOLENCE);
    } else {
        identify(ch, obj);
        WAIT_STATE(ch, PULSE_VIOLENCE * 2);
    }
}

void do_tune(COMMAND_ARGS) {
    obj_data*	obj;

    if(!can_do(ch, SKILL_TUNE, false))
        return;

    if(NULL == (obj = get_obj_vis_accessible(ch, argument)))
        send_to_char("I can't find it!\n\r", ch);
    else if(obj->value[1] == obj->value[2])
        send_to_char("It seems to be fine already.\n\r", ch);
    else if(number(1, 100) >= GET_SKILL(ch, SKILL_TUNE)) {
        send_to_char("You can't seem to get it right.\n\r", ch);
        LearnFromMistake(ch, SKILL_TUNE, false);
        WAIT_STATE(ch, PULSE_VIOLENCE);
    } else {
        act("$n retunes $p.", false, ch, obj, NULL, TO_ROOM);
        act("You retune $p.", false, ch, obj, NULL, TO_CHAR);
        obj->value[1] = obj->value[2];
        WAIT_STATE(ch, PULSE_VIOLENCE * 2);
    }
}

class swindle_event : public event_t {
public:
    swindle_event(char_data* ch) : event_t("swindler: %s", GET_NAME(ch)) {
        mIdent = ch->Ident();
        SET_BIT(ch->mob_act, ACT_SWINDLER);
        ch->timers[SWINDLE_TIMER] = this->EventIdent();
    }

    ~swindle_event(void) {
        char_data*	ch = FindChar(mIdent);

        if(ch) {
            REMOVE_BIT(ch->mob_act, ACT_SWINDLER);
            ch->timers[SWINDLE_TIMER] = 0;
        }
    }

    virtual void process(int pulse) {
        delete this;
    }

private:
    GAMEDATA mIdent;
};


void MakeSwindler(char_data* ch, char_data* victim) {
    char buf[MAX_STRING_LENGTH];

    if(victim) {
        snprintf(buf, sizeof(buf),
                 "%s is a lying, swindling, thief!", GET_NAME(ch));
        do_shout(victim, buf, 0);

        if(!check_peaceful(ch, NULL)) {
            player_attack(ch, victim);
            StartFight(victim, ch, TRUE, TRUE);
        }
    }

    if(!ch->timers[SWINDLE_TIMER])
        new swindle_event(ch);
    event_t* temp;
    if (FindTypedEvent(ch->timers[SWINDLE_TIMER],temp))
        temp->queue(next_pulse(PULSE_PER_MUD_HOUR * 24),
                                     true);
}


void do_swindle(COMMAND_ARGS) {
    obj_data*	obj;
    char_data*	victim;
    int		amount;
    int		chance;
    int		cost;
    char	name[MAX_STRING_LENGTH];

    // is the skill available?
    if(!can_do(ch, SKILL_SWINDLE, false))
        return;

    // what to sell
    argument = one_argument(argument, name);
    if(!name[0] || NULL == (obj = get_obj_vis_accessible(ch, name))) {
        send_to_char("Sell what?\n\r", ch);
        return;
    }

    // who to sell it to
    argument = one_argument(argument, name);
    if(!name[0] || NULL == (victim = get_char_room_vis(ch, name))) {
        send_to_char("Swindle who?\n\r", ch);
        return;
    }

    // make sure not swindling themselves
    if(victim == ch) {
        send_to_char("Swindle somebody else, it works better that way.\n\r", ch);
        return;
    }

    // can't swindle pc's
    if(IS_PC(victim)) {
        act("$e looks much to smart to fall for your stupid tricks.\n\r",
            false, ch, NULL, victim, TO_CHAR);
        return;
    }

    cost = max(obj->cost, 1);

    // amount to sell it for
    argument = one_argument(argument, name);
    if(0 == (amount = atoi(argument)))
        amount = cost;

    // if this is a peace room, flag them as a swindler and punt.
    // Cheaters never prosper!
    if(check_peaceful(ch, NULL)) {
        MakeSwindler(ch, victim);
        return;
    }

    // if they aren't awake, they can't be swindled
    if(GET_POS(victim) <= POSITION_SLEEPING) {
        send_to_char("They aren't paying enough attention.\n\r", ch);
        return;
    }

    // basic chance of selling is skill
    chance = GET_SKILL(ch, SKILL_SWINDLE);

    // modify by intelligence difference
    chance += 5 * (GET_INT(ch) - GET_INT(victim));

    // modify by greed factor
    chance -= amount * 25 / cost;

    // modify by how much of the victim's money it takes
    chance -= amount * 25 / max(GET_GOLD(victim), 1);

    // delay them a bit
    WAIT_STATE(ch, PULSE_VIOLENCE);

    // see if they succeed
    if(number(1, 100) > chance) {
        MakeSwindler(ch, victim);
        LearnFromMistake(ch, SKILL_SWINDLE, false);
        return;
    }

    // see if the victim has enough cash
    if(amount > GET_GOLD(victim)) {
        do_say(victim, "I can't afford it, even at such a bargain.\n\r", 0);
        return;
    }

    // transfer the object
    if(give_object(ch, obj, victim, false)) {
        // transfer the gold
        ch->gold += amount;
        victim->gold -= amount;
    }

    // delay them a bit
    WAIT_STATE(ch, PULSE_VIOLENCE * 2);
}

void do_taunt(COMMAND_ARGS) {
    char_data*	victim;
    char	name[MAX_STRING_LENGTH];

    if(!can_do(ch, SKILL_TAUNT, true)) {
        do_action(ch, argument, 296);
        return;
    }

    argument = one_argument(argument, name);
    if(!name[0]) {
        send_to_char("Taunt who?\n\r", ch);
    } else if(check_peaceful(ch, "This is a peaceful place.\n\r"))
        ;
    else if(NULL == (victim = get_char_room_vis(ch, name)))
        send_to_char("You can't find them.\n\r", ch);
    else if(victim == ch)
        send_to_char("You taunt yourself, how amusing.\n\r", ch);
    else if( affected_by_spell(victim, SKILL_TAUNT) )
        send_to_char("They seem pretty angry already.\n\r", ch );
    else if(victim->attackers >= 5)
        send_to_char("There isn't room there.\n\r", ch);
    else if(GET_MANA(ch) < 15 || GET_MOVE(ch) < 5)
        send_to_char("You don't have the energy.\n\r", ch);
    else if(NewSkillSave(ch, victim, SKILL_TAUNT, 0, IMM_SONIC)) {
        act("$E laughs at your efforts.",
            FALSE, ch, NULL, victim, TO_CHAR);
        act("You laugh at $n's efforts to taunt you.",
            FALSE, ch, NULL, victim, TO_VICT);
        act("$N laughs at $n's efforts to taunt $M.",
            FALSE, ch, NULL, victim, TO_ROOM);

        LearnFromMistake(ch, SKILL_TAUNT, false);

        use_mana(ch, 7);
        use_move(ch, 2);
    } else {
        act("You taunt $N into a violent rage.",
            FALSE, ch, NULL, victim, TO_CHAR);
        act("$n laughs at you and calls you names.",
            FALSE, ch, NULL, victim, TO_VICT);
        act("$n taunts $N into a violent rage.",
            FALSE, ch, NULL, victim, TO_ROOM);

        MakeAffect(ch, victim, SPELL_TYPE_SONG, SKILL_TAUNT, 1, 0,
                   APPLY_HITNDAM, -(GET_LEVEL(ch, BARD_LEVEL_IND) + 9) / 10, 0,
                   APPLY_AC, -GET_LEVEL(ch, BARD_LEVEL_IND), 0,
                   APPLY_LAST);

        AddHated(victim, ch);

        if(victim->fighting)
            stop_fighting(victim);

        player_attack(ch, victim);

        StartFight(victim, ch, TRUE, TRUE);

        use_mana(ch, 15);
        use_move(ch, 5);
    }
}


void do_riddle(COMMAND_ARGS) {
    char_data*	victim;
    char	name[MAX_STRING_LENGTH];

    if(!can_do(ch, SKILL_RIDDLE, false))
        return;

    argument = one_argument(argument, name);
    if(!name[0]) {
        send_to_char("Ask who a riddle?\n\r", ch);
    } else if(check_peaceful(ch, "This is a peaceful place.\n\r"))
        ;
    else if(NULL == (victim = get_char_room_vis(ch, name))) {
        send_to_char("You can't find them.\n\r", ch);
    } else if(victim == ch)
        send_to_char("You ask yourself a riddle, how amusing.\n\r", ch);
    else if(IsUndead(victim) ||
            NewSkillSave(ch, victim, SKILL_RIDDLE,
                         GET_INT(victim) - GET_INT(ch), IMM_SONIC) ) {
        act("$E laughs at your feeble riddle.",
            FALSE, ch, NULL, victim, TO_CHAR);
        act("You laugh at $n's feeble riddle.",
            FALSE, ch, NULL, victim, TO_VICT);
        act("$N laughs at $n's feeble riddle.",
            FALSE, ch, NULL, victim, TO_ROOM);

        LearnFromMistake(ch, SKILL_RIDDLE, false);

        WAIT_STATE(ch, PULSE_VIOLENCE);
    } else {
        act("$N stops to ponder your riddle.",
            FALSE, ch, NULL, victim, TO_CHAR);
        act("You stop to ponder $n's riddle.",
            FALSE, ch, NULL, victim, TO_VICT);
        act("$N stops to ponder $n's riddle.",
            FALSE, ch, NULL, victim, TO_ROOM);

        if(victim->fighting)
            stop_fighting(victim);

        int delay = number(PULSE_VIOLENCE / 2, PULSE_VIOLENCE * 2);
        delay += GET_INT(ch) - GET_INT(victim);
        // real fix for mud crasher...
        delay = max(delay,1);

        WAIT_STATE(victim, delay);
        WAIT_STATE(ch, PULSE_VIOLENCE / 2);
    }
}
