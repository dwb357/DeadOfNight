#ifndef SPEC_H
#define SPEC_H

#ifndef OCCUR_H
#include "occur.h"
#endif

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/01/18 15:54:51 $
*  $Revision: 1.52 $
*/

/*  structures */
struct memory {
    short pointer;
    char **names;
    int *status;
    short index;
    short c;
};

char* how_good(int percent);
int affect_status(struct memory *mem, struct char_data* ch,
                  struct char_data* t, int aff_status);
int GuildMaster(struct char_data* ch, int cmd, char* arg,
                int clss, struct char_data* mast);

/* mob special procs */
int banana(struct char_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int blocker(struct char_data* targ, struct char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int liquid_proc(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int cocoon_proc(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int bounty_hunter(struct char_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int fire_elemental(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int water_elemental(struct char_data* targ, struct char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int earth_elemental(struct char_data* targ, struct char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int air_elemental(struct char_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int cityguard(struct char_data* targ, struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int SultanGuard(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int NewThalosMayor(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int MordGuard(struct char_data* targ, struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int StatTeller(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int ThrowerMob(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int temple_labrynth_liar(struct char_data* targ, struct char_data *ch,
                         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int temple_labrynth_sentry(struct char_data* targ, struct char_data *ch,
                           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int NudgeNudge(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int RustMonster(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int tormentor(struct char_data* targ, struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int receptionist(struct char_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int fido(struct char_data* targ, struct char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int janitor(struct char_data* targ, struct char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int mayor(struct char_data* targ, struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int snake(struct char_data* targ, struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int constrictor_snake( struct char_data* targ, struct char_data *ch,
                       OccurType type, int cmd, const void *arg, SpecialProc *sp);
int thief(struct char_data* targ, struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int magic_user(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int magic_user2(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int cleric(struct char_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int ghoul(struct char_data* targ, struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int vampire(struct char_data* targ, struct char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int wraith(struct char_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int shadow(struct char_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int geyser(struct char_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);

int green_slime(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int BreathWeapon(struct char_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int MidgaardCitizen(struct char_data* targ, struct char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int NewThalosMayor(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int citizen(struct char_data* targ, struct char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int SultanGuard(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int replicant(struct char_data* targ,  struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int blink(struct char_data* targ,  struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int RepairGuy(struct char_data* targ,  struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int WeaponGuy(struct char_data* targ,  struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Ringwraith(struct char_data* targ,  struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int jabberwocky(struct char_data* targ,  struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int flame(struct char_data* targ,  struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int jugglernaut(struct char_data* targ,  struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int delivery_elf(struct char_data* targ,  struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int delivery_beast(struct char_data* targ,  struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Keftab(struct char_data* targ,  struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int StormGiant(struct char_data* targ,  struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int CarrionCrawler(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);

int lattimore(struct char_data* targ, struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int coldcaster(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int trapper(struct char_data* targ, struct char_data *ch,
            OccurType type, int cmd, const void *arg, SpecialProc *sp);
int keystone(struct char_data* targ, struct char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int ghostsoldier(struct char_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int troguard(struct char_data* targ, struct char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int shaman(struct char_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int golgar(struct char_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int trogcook(struct char_data* targ, struct char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int web_slinger(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int lone_troll(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int attack_evil(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_pool(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int tyrsis_magician(struct char_data* targ, struct char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int mindflayer(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int firecaster(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int eleccaster(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

int mob_hero_ring(struct char_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int herohunter(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

int possession_mob(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int wild_undead(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int dungeon_master(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int lag_monster(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int sugar_plum(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int punching_bag(struct char_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pawn_owner (char_data* owner, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int caster_for_hire (char_data* owner, char_data *ch,
                     OccurType type, int cmd, const void *arg, SpecialProc *sp);


/* generic smart mobs */
int generic_mage(struct char_data* targ, struct char_data* ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_cleric(struct char_data* targ, struct char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_thief(struct char_data* targ, struct char_data* ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_warrior(struct char_data* targ, struct char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_paladin(struct char_data* targ, struct char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_druid(struct char_data* targ, struct char_data* ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_psi(struct char_data* targ, struct char_data* ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_ranger(struct char_data* targ, struct char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);


int gate_proc(struct char_data* targ, struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int mana_regen(struct char_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int death_knell(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int vampire_mist(struct char_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int retarded_bard(struct char_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* objects */
int nodrop(struct obj_data* targ, struct char_data *ch,
           OccurType type, int cmd, const void *arg, SpecialProc *sp);
int soap(struct obj_data* targ, struct char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_berry(struct obj_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int obj_hero_ring(struct obj_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Fountain(struct obj_data* targ,  struct char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int atm_machine(struct obj_data* targ,  struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int book(struct obj_data* targ,  struct char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int range_gate(struct obj_data* targ,  struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* rooms */
int dump(struct room_data* targ, struct char_data *ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int forge(struct room_data* targ, struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int god_protected(struct room_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int kings_hall(struct room_data* targ, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pet_shops(struct room_data* targ, struct char_data *ch,
              OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pray_for_items(struct room_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int bank (struct room_data* targ, struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int House(struct room_data* targ,  struct char_data *ch,
          OccurType type, int cmd, const void *arg, SpecialProc *sp);
int Donation(struct room_data* targ,  struct char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int pawnshop(struct room_data* targ,  struct char_data* ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int womb(struct room_data* targ,  struct char_data* ch,
         OccurType type, int cmd, const void *arg, SpecialProc *sp);
int room_saver(struct room_data* targ,  struct char_data* ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int kill_shift(struct room_data* rp, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);
int password(struct room_data* rp, struct char_data *ch,
             OccurType type, int cmd, const void *arg, SpecialProc *sp);
int magic_path(struct room_data* rp, struct char_data *ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

/* for scripts */
int script_special(game_data *targ, char_data *ch, OccurType type,
                   int cmd, const void *arg, SpecialProc *spec);

/* utilities */
void give_reimb_items(struct char_data* ch, int level);
void npc_steal(struct char_data *ch,struct char_data *victim);

class base_special_procedure {
protected:
    enum option_type
    {
        opt_bool,
        opt_int,
        opt_str,
        opt_sstr
    };
    struct option_list {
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
