#ifndef SPEC_H
#define SPEC_H

#ifndef OCCUR_H
#include "occur.h"
#endif

#include "cmdtab.h"

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/12/12 13:30:48 $
*  $Revision: 1.58 $
*/

#ifdef LATTIMORE
/*  structures */
//FIXME: this struct needs more work.
class memory {
public:
    short pointer;
    char **names;
    int *status;
    short index;
    short c;
};
int affect_status(memory *mem, char_data* ch,
                  char_data* t, int aff_status);
#endif

char* how_good(int percent);

/* mob special procs */
bool banana(SPEC_MOB_ARGS);
bool blocker(SPEC_MOB_ARGS);
bool liquid_proc(SPEC_MOB_ARGS);
bool cocoon_proc(SPEC_MOB_ARGS);
bool bounty_hunter(SPEC_MOB_ARGS);
bool fire_elemental(SPEC_MOB_ARGS);
bool water_elemental(SPEC_MOB_ARGS);
bool earth_elemental(SPEC_MOB_ARGS);
bool air_elemental(SPEC_MOB_ARGS);
bool cityguard(SPEC_MOB_ARGS);
bool SultanGuard(SPEC_MOB_ARGS);
bool NewThalosMayor(SPEC_MOB_ARGS);
bool MordGuard(SPEC_MOB_ARGS);
bool StatTeller(SPEC_MOB_ARGS);
bool ThrowerMob(SPEC_MOB_ARGS);
bool temple_labrynth_liar(SPEC_MOB_ARGS);
bool temple_labrynth_sentry(SPEC_MOB_ARGS);
bool NudgeNudge(SPEC_MOB_ARGS);
bool RustMonster(SPEC_MOB_ARGS);
bool tormentor(SPEC_MOB_ARGS);
bool receptionist(SPEC_MOB_ARGS);
bool fido(SPEC_MOB_ARGS);
bool janitor(SPEC_MOB_ARGS);
bool mayor(SPEC_MOB_ARGS);
bool snake(SPEC_MOB_ARGS);
bool constrictor_snake( SPEC_MOB_ARGS);
bool thief(SPEC_MOB_ARGS);
bool magic_user(SPEC_MOB_ARGS);
bool magic_user2(SPEC_MOB_ARGS);
bool cleric(SPEC_MOB_ARGS);
bool ghoul(SPEC_MOB_ARGS);
bool vampire(SPEC_MOB_ARGS);
bool wraith(SPEC_MOB_ARGS);
bool shadow(SPEC_MOB_ARGS);
bool geyser(SPEC_MOB_ARGS);

bool green_slime(SPEC_MOB_ARGS);
bool BreathWeapon(SPEC_MOB_ARGS);
bool MidgaardCitizen(SPEC_MOB_ARGS);
bool citizen(SPEC_MOB_ARGS);
bool replicant(SPEC_MOB_ARGS);
bool blink(SPEC_MOB_ARGS);
bool RepairGuy(SPEC_MOB_ARGS);
bool WeaponGuy(SPEC_MOB_ARGS);
bool Ringwraith(SPEC_MOB_ARGS);
bool jabberwocky(SPEC_MOB_ARGS);
bool flame(SPEC_MOB_ARGS);
bool jugglernaut(SPEC_MOB_ARGS);
bool delivery_elf(SPEC_MOB_ARGS);
bool delivery_beast(SPEC_MOB_ARGS);
bool Keftab(SPEC_MOB_ARGS);
bool StormGiant(SPEC_MOB_ARGS);
bool CarrionCrawler(SPEC_MOB_ARGS);

bool lattimore(SPEC_MOB_ARGS);
bool coldcaster(SPEC_MOB_ARGS);
bool trapper(SPEC_MOB_ARGS);
bool keystone(SPEC_MOB_ARGS);
bool ghostsoldier(SPEC_MOB_ARGS);
bool troguard(SPEC_MOB_ARGS);
bool shaman(SPEC_MOB_ARGS);
bool golgar(SPEC_MOB_ARGS);
bool trogcook(SPEC_MOB_ARGS);
bool web_slinger(SPEC_MOB_ARGS);
bool lone_troll(SPEC_MOB_ARGS);
bool attack_evil(SPEC_MOB_ARGS);
bool astral_pool(SPEC_MOB_ARGS);
bool tyrsis_magician(SPEC_MOB_ARGS);
bool mindflayer(SPEC_MOB_ARGS);
bool firecaster(SPEC_MOB_ARGS);
bool eleccaster(SPEC_MOB_ARGS);

bool mob_hero_ring(SPEC_MOB_ARGS);
bool herohunter(SPEC_MOB_ARGS);

bool possession_mob(SPEC_MOB_ARGS);
bool wild_undead(SPEC_MOB_ARGS);
bool dungeon_master(SPEC_MOB_ARGS);
bool lag_monster(SPEC_MOB_ARGS);
bool sugar_plum(SPEC_MOB_ARGS);
bool punching_bag(SPEC_MOB_ARGS);
bool pawn_owner (SPEC_MOB_ARGS);
bool caster_for_hire (SPEC_MOB_ARGS);


/* generic smart mobs */
bool generic_mage(SPEC_MOB_ARGS);
bool generic_cleric(SPEC_MOB_ARGS);
bool generic_thief(SPEC_MOB_ARGS);
bool generic_warrior(SPEC_MOB_ARGS);
bool generic_paladin(SPEC_MOB_ARGS);
bool generic_druid(SPEC_MOB_ARGS);
bool generic_psi(SPEC_MOB_ARGS);
bool generic_ranger(SPEC_MOB_ARGS);
bool generic_bard(SPEC_MOB_ARGS);

bool gate_proc(SPEC_MOB_ARGS);
bool mana_regen(SPEC_MOB_ARGS);
bool death_knell(SPEC_MOB_ARGS);
bool vampire_mist(SPEC_MOB_ARGS);
bool retarded_bard(SPEC_MOB_ARGS);


/* objects */
bool nodrop(SPEC_OBJ_ARGS);
bool soap(SPEC_OBJ_ARGS);
bool astral_berry(SPEC_OBJ_ARGS);
bool obj_hero_ring(SPEC_OBJ_ARGS);
bool Fountain(SPEC_OBJ_ARGS);
bool atm_machine(SPEC_OBJ_ARGS);
bool book(SPEC_OBJ_ARGS);
bool range_gate(SPEC_OBJ_ARGS);


/* rooms */
bool dump(SPEC_ROOM_ARGS);
bool forge(SPEC_ROOM_ARGS);
bool god_protected(SPEC_ROOM_ARGS);
bool kings_hall(SPEC_ROOM_ARGS);
bool pet_shops(SPEC_ROOM_ARGS);
bool pray_for_items(SPEC_ROOM_ARGS);
bool bank (SPEC_ROOM_ARGS);
bool House(SPEC_ROOM_ARGS);
bool Donation(SPEC_ROOM_ARGS);
bool pawnshop(SPEC_ROOM_ARGS);
bool womb(SPEC_ROOM_ARGS);
bool room_saver(SPEC_ROOM_ARGS);
bool kill_shift(SPEC_ROOM_ARGS);
bool password(SPEC_ROOM_ARGS);
bool magic_path(SPEC_ROOM_ARGS);

/* for scripts */
bool script_special(game_data *targ, char_data *ch, OccurType type,
		    CmdType cmd, const void *arg, SpecialProc<game_data>* spec);

/* utilities */
void npc_steal(char_data *ch,char_data *victim);

class base_special_procedure {
protected:
    enum option_type
    {
        opt_bool,
        opt_int,
        opt_str,
        opt_sstr
    };
    class option_list {
    public:
        const char*		mOption;
        option_type	mType;
        union
        {
            int		base_special_procedure::*mInt;
            bool	base_special_procedure::*mBool;
            char*	base_special_procedure::*mStr;
            sstring_t	base_special_procedure::*mSStr;
        }		mVar;
        union
        {
            int		mInt;
            bool	mBool;
            char*	mStr;
        }		mDef;
        const char**	mCases;
    };

#define BSP_INT(option, variable, default)		\
{							\
    option,						\
    base_special_procedure::opt_int,			\
    { reinterpret_cast<int base_special_procedure::*>(&variable) },	\
    { static_cast<int>(default) }					\
}

#define BSP_BOOL(option, variable, default)		\
{							\
    option,						\
    base_special_procedure::opt_bool,			\
    { reinterpret_cast<int base_special_procedure::*>(&variable) },	\
    { static_cast<int>(default) }					\
}

#define BSP_STR(option, variable, default)		\
{							\
    option,						\
    base_special_procedure::opt_str,			\
    { reinterpret_cast<int base_special_procedure::*>(&variable) },	\
    { reinterpret_cast<int>(default) }					\
}

#define BSP_SSTR(option, variable, default)		\
{							\
    option,						\
    base_special_procedure::opt_sstr,			\
    { reinterpret_cast<int base_special_procedure::*>(&variable) },	\
    { reinterpret_cast<int>(default) }					\
}

public:
    base_special_procedure() {
        mCount = 1;
    }
    virtual ~base_special_procedure() {}

    virtual void ref(void) {
        mCount++;
    }

    virtual void deref(void) {
        if(--mCount <= 0)
            delete this;
    }

protected:
    bool parse_options(const char*& option, option_list* options);
    void set_defaults(option_list* options);
    void kill_options(option_list* options);
    bool parse_option(const char* option, option_list* options);
    bool parse_bool(const char* opt, const char* arg, option_list* opt);
    bool parse_int(const char* opt, const char* arg, option_list* opt);
    bool parse_str(const char* opt, const char* arg, option_list* opt);
    bool parse_sstr(const char* opt, const char* arg, option_list* opt);
    option_list* find_option(const char* option, option_list* options);

private:
    int		mCount;
};

template <class T>
class special_procedure : public base_special_procedure {
protected:
    T*		mData;

public:
    special_procedure(T* data) : base_special_procedure() {
        mData = data;
    }

    virtual ~special_procedure(void) {}

    virtual bool handle_occur(T* targ, char_data* ch,
                              OccurType type, CmdType cmd, const void* arg,
                              SpecialProc<T>* sp) {
        switch(type) {
#define HANDLER(event)				\
	case occur##event:	return event(targ, ch, cmd, arg, sp)
            HANDLER(Command);
            HANDLER(Create);
            HANDLER(Delete);
            HANDLER(Huh);
            HANDLER(Init);
            HANDLER(Free);
            HANDLER(Clone);

            HANDLER(Enter);
            HANDLER(Left);
            HANDLER(HaveLeft);
            HANDLER(Dropped);
            HANDLER(Picked);

            HANDLER(Idle);
            HANDLER(Combat);
            HANDLER(Death);
            HANDLER(Kill);
            HANDLER(Receive);
            HANDLER(Pay);
            HANDLER(Fume);
            HANDLER(Abandon);
            HANDLER(Damage);
            HANDLER(TimeOut);

            HANDLER(Give);
            HANDLER(Steal);
            HANDLER(Drop);
            HANDLER(BindAction);
#undef HANDLER

        }

        return false;
    }

#define SPEC_CLASS_MOB_ARGS char_data* targ, char_data* ch, CmdType cmd, const void* arg, SpecialProc<char_data>* sp
#define SPEC_CLASS_OBJ_ARGS obj_data* targ, char_data* ch, CmdType cmd, const void* arg, SpecialProc<obj_data>* sp
#define SPEC_CLASS_ROOM_ARGS room_data* targ, char_data* ch, CmdType cmd, const void* arg, SpecialProc<room_data>* sp

#define HANDLER(event)				\
virtual bool event(T* targ, char_data* ch,	\
		   CmdType cmd, const void* arg,	\
		   SpecialProc<T>* sp)		\
{						\
    return false;				\
}

    HANDLER(Command);
    HANDLER(Create);
    HANDLER(Delete);
    HANDLER(Huh);
    HANDLER(Init);
    HANDLER(Free);
    HANDLER(Clone);

    HANDLER(Enter);
    HANDLER(Left);
    HANDLER(HaveLeft);
    HANDLER(Dropped);
    HANDLER(Picked);

    HANDLER(Idle);
    HANDLER(Combat);
    HANDLER(Death);
    HANDLER(Kill);
    HANDLER(Receive);
    HANDLER(Pay);
    HANDLER(Fume);
    HANDLER(Abandon);
    HANDLER(Damage);
    HANDLER(TimeOut);

    HANDLER(Give);
    HANDLER(Steal);
    HANDLER(Drop);
    HANDLER(BindAction);
#undef HANDLER

};

template <class T, class N>
bool special_glue(T* targ, char_data* ch,
                 OccurType type, CmdType cmd,
                 const void* arg, SpecialProc<T>* sp,
                 N* dummy) {
    N* obj = reinterpret_cast<N*>(sp->extra);
    const char* args = reinterpret_cast<const char*>(arg);

    switch(type) {
    case occurInit:
        sp->extra = reinterpret_cast<dword>(new N(targ, args));
        break;

    case occurFree:
        obj->deref();
        break;

    case occurClone:
        obj->ref();
        break;

    default:
        if(obj)
            return obj->handle_occur(targ, ch, type, cmd, arg, sp);
    }

    return false;
}

#endif
