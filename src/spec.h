#ifndef SPEC_H
#define SPEC_H

#ifndef OCCUR_H
#include "occur.h"
#endif

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/10/12 09:32:51 $
*  $Revision: 1.55 $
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
int GuildMaster(char_data* ch, int cmd, char* arg,
                int clss, char_data* mast);

/* mob special procs */
bool banana(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool blocker(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool liquid_proc(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool cocoon_proc(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool bounty_hunter(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool fire_elemental(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool water_elemental(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool earth_elemental(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool air_elemental(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool cityguard(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool SultanGuard(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool NewThalosMayor(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool MordGuard(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool StatTeller(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool ThrowerMob(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool temple_labrynth_liar(char_data* targ, char_data *ch,
                         OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool temple_labrynth_sentry(char_data* targ, char_data *ch,
                           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool NudgeNudge(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool RustMonster(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool tormentor(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool receptionist(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool fido(char_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool janitor(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool mayor(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool snake(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool constrictor_snake( char_data* targ, char_data *ch,
                       OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool thief(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool magic_user(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool magic_user2(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool cleric(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool ghoul(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool vampire(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool wraith(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool shadow(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool geyser(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);

bool green_slime(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool BreathWeapon(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool MidgaardCitizen(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool NewThalosMayor(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool citizen(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool SultanGuard(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool replicant(char_data* targ,  char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool blink(char_data* targ,  char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool RepairGuy(char_data* targ,  char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool WeaponGuy(char_data* targ,  char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool Ringwraith(char_data* targ,  char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool jabberwocky(char_data* targ,  char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool flame(char_data* targ,  char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool jugglernaut(char_data* targ,  char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool delivery_elf(char_data* targ,  char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool delivery_beast(char_data* targ,  char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool Keftab(char_data* targ,  char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool StormGiant(char_data* targ,  char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool CarrionCrawler(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);

bool lattimore(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool coldcaster(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool trapper(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool keystone(char_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool ghostsoldier(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool troguard(char_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool shaman(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool golgar(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool trogcook(char_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool web_slinger(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool lone_troll(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool attack_evil(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool astral_pool(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool tyrsis_magician(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool mindflayer(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool firecaster(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool eleccaster(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

bool mob_hero_ring(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool herohunter(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

bool possession_mob(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool wild_undead(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool dungeon_master(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool lag_monster(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool sugar_plum(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool punching_bag(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool pawn_owner (char_data* owner, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool caster_for_hire (char_data* owner, char_data *ch,
                     OccurType type, int cmd, const void *arg, SpecialProc *sp);


/* generic smart mobs */
bool generic_mage(char_data* targ, char_data* ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool generic_cleric(char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool generic_thief(char_data* targ, char_data* ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool generic_warrior(char_data* targ, char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool generic_paladin(char_data* targ, char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool generic_druid(char_data* targ, char_data* ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool generic_psi(char_data* targ, char_data* ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool generic_ranger(char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);


bool gate_proc(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool mana_regen(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool death_knell(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool vampire_mist(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool retarded_bard(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* objects */
bool nodrop(obj_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool soap(obj_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool astral_berry(obj_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool obj_hero_ring(obj_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool Fountain(obj_data* targ,  char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool atm_machine(obj_data* targ,  char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool book(obj_data* targ,  char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool range_gate(obj_data* targ,  char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* rooms */
bool dump(room_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool forge(room_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool god_protected(room_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool kings_hall(room_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool pet_shops(room_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool pray_for_items(room_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool bank (room_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool House(room_data* targ,  char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool Donation(room_data* targ,  char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool pawnshop(room_data* targ,  char_data* ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool womb(room_data* targ,  char_data* ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool room_saver(room_data* targ,  char_data* ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool kill_shift(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool password(room_data* rp, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool magic_path(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* for scripts */
bool script_special(game_data *targ, char_data *ch, OccurType type,
                   int cmd, const void *arg, SpecialProc *spec);

/* utilities */
void give_reimb_items(char_data* ch, int level);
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
        char*		mOption;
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
    { (int base_special_procedure::*) & variable },	\
    { (int) default }					\
}

#define BSP_BOOL(option, variable, default)		\
{							\
    option,						\
    base_special_procedure::opt_bool,			\
    { (int base_special_procedure::*) & variable },	\
    { (int) default }					\
}

#define BSP_STR(option, variable, default)		\
{							\
    option,						\
    base_special_procedure::opt_str,			\
    { (int base_special_procedure::*) & variable },	\
    { (int) default }					\
}
#define BSP_SSTR(option, variable, default)		\
{							\
    option,						\
    base_special_procedure::opt_sstr,			\
    { (int base_special_procedure::*) & variable },	\
    { (int) default }					\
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
                              OccurType type, int cmd, const void* arg,
                              SpecialProc* sp) {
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
#undef HANDLER

        }

        return false;
    }

#define HANDLER(event)				\
virtual bool event(T* targ, char_data* ch,	\
		   int cmd, const void* arg,	\
		   SpecialProc* sp)		\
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
#undef HANDLER

};

template <class T, class N>
bool special_glue(T* targ, char_data* ch,
                 OccurType type, int cmd,
                 const void* arg, SpecialProc* sp,
                 N* dummy) {
    N* obj = (N*) sp->extra;
    const char* args = (char*) arg;

    switch(type) {
    case occurInit:
        sp->extra = (dword) new N(targ, args);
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
