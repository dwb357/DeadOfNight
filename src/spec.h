#ifndef SPEC_H
#define SPEC_H

#ifndef OCCUR_H
#include "occur.h"
#endif

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/08/23 05:00:19 $
*  $Revision: 1.54.2.2 $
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
int banana(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int blocker(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int liquid_proc(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int cocoon_proc(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int bounty_hunter(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int fire_elemental(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int water_elemental(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int earth_elemental(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int air_elemental(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int cityguard(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int SultanGuard(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int NewThalosMayor(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int MordGuard(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int StatTeller(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int ThrowerMob(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int temple_labrynth_liar(char_data* targ, char_data *ch,
                         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int temple_labrynth_sentry(char_data* targ, char_data *ch,
                           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int NudgeNudge(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int RustMonster(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int tormentor(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int receptionist(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int fido(char_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int janitor(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int mayor(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int snake(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int constrictor_snake( char_data* targ, char_data *ch,
                       OccurType type, int cmd, const void *arg, SpecialProc *sp);
int thief(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int magic_user(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int magic_user2(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int cleric(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int ghoul(char_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int vampire(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int wraith(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int shadow(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int geyser(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);

int green_slime(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int BreathWeapon(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int MidgaardCitizen(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int NewThalosMayor(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int citizen(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int SultanGuard(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int replicant(char_data* targ,  char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int blink(char_data* targ,  char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int RepairGuy(char_data* targ,  char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int WeaponGuy(char_data* targ,  char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Ringwraith(char_data* targ,  char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int jabberwocky(char_data* targ,  char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int flame(char_data* targ,  char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int jugglernaut(char_data* targ,  char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int delivery_elf(char_data* targ,  char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int delivery_beast(char_data* targ,  char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Keftab(char_data* targ,  char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int StormGiant(char_data* targ,  char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int CarrionCrawler(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);

int lattimore(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int coldcaster(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int trapper(char_data* targ, char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int keystone(char_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int ghostsoldier(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int troguard(char_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int shaman(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int golgar(char_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int trogcook(char_data* targ, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int web_slinger(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int lone_troll(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int attack_evil(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_pool(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int tyrsis_magician(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int mindflayer(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int firecaster(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int eleccaster(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

int mob_hero_ring(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int herohunter(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

int possession_mob(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int wild_undead(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int dungeon_master(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int lag_monster(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int sugar_plum(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int punching_bag(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pawn_owner (char_data* owner, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int caster_for_hire (char_data* owner, char_data *ch,
                     OccurType type, int cmd, const void *arg, SpecialProc *sp);


/* generic smart mobs */
int generic_mage(char_data* targ, char_data* ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_cleric(char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_thief(char_data* targ, char_data* ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_warrior(char_data* targ, char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_paladin(char_data* targ, char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_druid(char_data* targ, char_data* ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_psi(char_data* targ, char_data* ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_ranger(char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);


int gate_proc(char_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int mana_regen(char_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int death_knell(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int vampire_mist(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int retarded_bard(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* objects */
int nodrop(obj_data* targ, char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int soap(obj_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_berry(obj_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int obj_hero_ring(obj_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Fountain(obj_data* targ,  char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int atm_machine(obj_data* targ,  char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int book(obj_data* targ,  char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int range_gate(obj_data* targ,  char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* rooms */
int dump(room_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int forge(room_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int god_protected(room_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int kings_hall(room_data* targ, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pet_shops(room_data* targ, char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pray_for_items(room_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int bank (room_data* targ, char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int House(room_data* targ,  char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Donation(room_data* targ,  char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pawnshop(room_data* targ,  char_data* ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int womb(room_data* targ,  char_data* ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int room_saver(room_data* targ,  char_data* ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int kill_shift(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int password(room_data* rp, char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int magic_path(room_data* rp, char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* for scripts */
int script_special(game_data *targ, char_data *ch, OccurType type,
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
int special_glue(T* targ, char_data* ch,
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
