/*
 * Copyright 1997 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:16 $
*  $Revision: 1.40 $
*/
#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "db.h"
#include "utility.h"
#include "multiclass.h"
#include "smart_mobs.h"
#include "utils.h"
#include "spec.h"
#include "act.h"
#include "CGuild.h"
#include "util_str.h"
#include "constants.h"

class block_proc {
public:
    block_proc(char*& options,
               const char* to_vict =
                   "$n steps forward and refuses to let you pass.",
               const char* to_room =
                   "$n steps forward and refuses to let $N pass.",
               const char* to_char =
                   "You step forward and bar $N's passage."
              ) {
        char dir[32];

        options = one_argument(options, dir);

        if(isdigit(dir[0]))
            m_direction = atoi(dir);
        else {
            int i;

            for(i = 0 ; i < 6 ; ++i)
                if(is_abbrev(dir, dirs[i]))
                    break;

            if(i < 6)
                m_direction = i;
            else
                print_log("blocker: unknown direction: %s", dir);
        }

        m_vict = to_vict;
        m_room = to_room;
        m_char = to_char;

        m_inroom = 0;
    };

    virtual bool handle_occur(struct char_data *targ, struct char_data* ch,
                              OccurType type, int cmd, const void *arg,
                              SpecialProc *sp) {
        switch(type) {
        case occurCommand:
            return do_command(targ, ch, type, cmd, arg, sp);

        case occurEnter:
            return do_enter(targ, ch, type, cmd, arg, sp);
        }
        return false;
    }

    virtual bool do_command(struct char_data *targ, struct char_data* ch,
                            OccurType type, int cmd, const void *arg,
                            SpecialProc *sp) {
        /* this is an intercepted command,
           let's first see if it's a direction */
        if (cmd-- > 6)
            return false;

        if(cmd != m_direction)
            return false;

        /* not in the right room, then I don't work */
        if(m_inroom != targ->in_room)
            return false;

        /* if i'm fighting, asleep, or can't see them, then i can't block */
        if (!AWAKE(targ) || targ->fighting || !CAN_SEE(targ, ch) ||
                IS_IMMORTAL(ch) || targ==ch)
            return false;

        if(test(targ, ch)) {
            fail(targ, ch);
            return true;
        } else
            return false;
    }

    virtual bool do_enter(char_data* targ, char_data* ch,
                          OccurType type, int cmd, const void* arg,
                          SpecialProc* sp) {
        if(ch == NULL && !m_inroom)
            m_inroom = targ->in_room;
        return false;
    }

    virtual bool	test(char_data* c, char_data* v) {
        return true;
    }

    virtual void	fail(char_data* c, char_data* v) {
        act(m_vict, FALSE, c, 0, v, TO_VICT);
        act(m_room, FALSE, c, 0, v, TO_ROOM);
        act(m_char, TRUE,  c, 0, v, TO_CHAR);
    }

protected:
    int		m_inroom;
    int		m_direction;
    const char*	m_vict;
    const char*	m_room;
    const char*	m_char;
};

class guild_blocker : public block_proc {
public:
    guild_blocker(char*& args)
            : block_proc(args) {
        char clss[80];

        args = one_argument(args, clss);

        if(isdigit(clss[0]))
            m_class = atoi(clss);
        else {
            int i;

            for(i = 0 ; i <= MAX_LEVEL_IND ; ++i)
                if(is_abbrev(clss, pc_class_types[i]))
                    break;

            if(i <= MAX_LEVEL_IND)
                m_class = 1 << i;
            else
                print_log("blocker: unknown class: %s", clss);
        }
    }

    bool test(struct char_data *c, struct char_data *v) {
        return !HasClass(v, m_class);
    }

protected:
    dword m_class;
};

class builder_blocker : public block_proc {
public:
    builder_blocker(char*& args)
            : block_proc(args,
                         "$n tells you 'You're not on the guest list.'",
                         "$n says '$N, you're not on the guest list.'",
                 "You check and $N isn't on your guest list.") {}

    bool test(struct char_data *c, struct char_data *v) {
        return !IS_SET(v->flags, PLR_BUILDER);
    }

protected:
    dword m_class;
};

class clan_blocker : public block_proc {
public:
    clan_blocker(char*& args)
            : block_proc(args) {
        char clan[80];
        CGuild* guild = 0;

        args = one_argument(args, clan);

        if(isdigit(clan[0]))
            m_clan = atoi(clan);
        else if((guild = CGuild::FindGuild(clan)) != 0)
            m_clan = guild->Number();
        else
            print_log("blocker: unknown clan: %s", clan);
    }

    bool test(char_data* c, char_data* v) {
        return v->guild != m_clan;
    }

protected:
    int m_clan;
};

class alignment_blocker : public block_proc {
public:
    alignment_blocker(char*& args)
            : block_proc(args) {
        while(isspace(*args))
            args++;

        m_relate = *args++;
        m_align = strtol(args, &args, 10);
    }

    bool test(char_data* c, char_data* v) {
        switch(m_relate) {
        case '<':
            return GET_ALIGNMENT(v) >= m_align;
        case '>':
            return GET_ALIGNMENT(v) <= m_align;
        case '=':
            return GET_ALIGNMENT(v) != m_align;
        }
        return true;
    }

protected:
    int m_align;
    char m_relate;
};

class level_blocker : public block_proc {
public:
    level_blocker(char*& args)
            : block_proc(args) {
        while(isspace(*args))
            args++;

        m_relate = *args++;
        m_level = strtol(args, &args, 10);
    }

    bool test(char_data* c, char_data* v) {
        switch(m_relate) {
        case '<':
            return GET_MAX_LEVEL(v) >= m_level;
        case '>':
            return GET_MAX_LEVEL(v) <= m_level;
        case '=':
            return GET_MAX_LEVEL(v) != m_level;
        }
        return true;
    }

protected:
    int m_level;
    char m_relate;
};

class sisyphus_blocker : public level_blocker {
public:
    sisyphus_blocker(char*& args)
            : level_blocker(args) {}

    bool test(char_data* c, char_data* v) {
        return (MobVnum(v) == 1124) ? false : level_blocker::test(c, v);
    }

    void fail(char_data* c, char_data* v) {
        if(!MOUNTED(v)) {
            act("$n grabs you and easily tosses you onto the street.",
                FALSE,c,0,v,TO_VICT);
            act("$n grabs $N roughly and throws $M onto the street.",
                FALSE,c,0,v,TO_ROOM);
            act("You grab $N and throw him onto the street.",
                FALSE,c,0,v,TO_CHAR);
            SET_POS(v, POSITION_SITTING);
        } else {
            act("$n grabs you off your mount and easily tosses you onto the street.",
                FALSE,c,0,v,TO_VICT);
            act("$n grabs $N roughly off $S mount and throws $M onto the street.",
                FALSE,c,0,v,TO_ROOM);
            act("You grab $N off his mount and throw him onto the street.",
                FALSE,c,0,v,TO_CHAR);
            Dismount(v, POSITION_SITTING);
        }
    }
};

class abyss_blocker : public block_proc {
public:
    abyss_blocker(char*& args)
            : block_proc(args,
                         "$n snarls angrily and bars your passage.",
                         "$n snarls angrily and bars $N's passage.",
                 "You snarl angrily and bar $N's passage.") {}
}
;

class camelot_blocker : public block_proc {
public:
    camelot_blocker(char*& args)
            : block_proc(args,
                         "$n says 'I'm not dead yet!'",
                         "$n says 'I'm not dead yet!'",
                 "You say 'I'm not dead yet!'") {}
}
;

int blocker(struct char_data *targ, struct char_data* ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp) {
    block_proc*	proc = (block_proc*) sp->extra;

    if(proc)
        return proc->handle_occur(targ, ch, type, cmd, arg, sp);
    else if(type == occurInit) {
        char* args = (char*) arg;
        char name[80];

        args = one_argument(args, name);

        if(!strcmp(name, "guild"))
            sp->extra = (dword) new guild_blocker(args);
        else if(!strcmp(name, "clan"))
            sp->extra = (dword) new clan_blocker(args);
        else if(!strcmp(name, "level"))
            sp->extra = (dword) new level_blocker(args);
        else if(!strcmp(name, "sisyphus"))
            sp->extra = (dword) new sisyphus_blocker(args);
        else if(!strcmp(name, "abyss"))
            sp->extra = (dword) new abyss_blocker(args);
        else if(!strcmp(name, "blackknight"))
            sp->extra = (dword) new camelot_blocker(args);
        else if(!strcmp(name, "builder"))
            sp->extra = (dword) new builder_blocker(args);
        else if(!strcmp(name, "alignment"))
            sp->extra = (dword) new alignment_blocker(args);
        else if(!strcmp(name, "all"))
            sp->extra = (dword) new block_proc(args);
        else
            print_log("blocker: unknown type: %s", name);
    }

    return false;
}

