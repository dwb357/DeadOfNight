/*
 * Copr. 1994-2002 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/03/02 20:46:30 $
*  $Revision: 1.112 $
 */

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cassert>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "comm.h"
#include "handler.h"
#include "race.h"
#include "opinion.h"
#include "utility.h"
#include "fight.h"
#include "act.h"
#include "occur.h"
#include "spec.h"
#include "cmdtab.h"
#include "spelltab.h"
#include "modify.h"
#include "recept.h"
#include "weather.h"
#include "spell_util.h"
#include "multiclass.h"
#include "constants.h"
#include "board.h"
#include "util_mem.h"
#include "utils.h"
#include "timers.h"
#include "util_str.h"
#include "spells.h"
#include "track.h"
#include "CAliases.h"
#include "util_num.h"

#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMElement.hpp>
#include <xercesc/dom/DOMText.hpp>

#include "XMLUtils.h"

#define PROMPT_DELAY		3

/* globals */
index_table<char_data*> mob_index;
long mob_count = 0;
long unique_mob = 0;
FILE *mob_f;			/* file containing mob prototypes  */

/*
**  distributed monster stuff
*/

/* forward declarations */
char_data* read_mobile(int nr);
char_data* parse_mobile(FILE* fp, int nr);
void clone_opinion(Opinion* op);

int next_mobile_activity(char_data* mob);

char_data*      FindChar(GAMEDATA id) {
    return dynamic_cast<char_data*>(game_data::FindGame(id));
}

char_data*      FindLiveChar(GAMEDATA id) {
    char_data* tmp_ch = FindChar(id);
    if (tmp_ch && tmp_ch->live()) 
         return tmp_ch;
    return NULL;
}

void boot_mobiles(const char* file) {
    if (!(mob_f = fopen(file, "r"))) {
        perror(file);
        exit(0);
    }

    unique_mob = mob_index.generate(mob_f, "mobile");
}

/* create a new mobile */
char_data* make_mobile(int nr, int type) {
    int rl;
    char_data* mob;

    if (type == VIRTUAL) {
        if ((rl = real_mobile(nr)) < 0)	{
            print_log("Mobile (V) %d does not exist in database.", nr);
            return NULL;
        }
    } else
        rl = nr;

    if((rl < 0) || (rl >= static_cast<int>(mob_index.size())))
        return NULL;

    if(!mob_index[rl].proto)
        mob_index[rl].proto = read_mobile(rl);

    if(mob_index[rl].proto)
        mob = new char_data(mob_index[rl].proto);
    else
        mob = 0;

    if(!mob)
	return 0;

    if(mob)
        char_to_world(mob);

    return mob;
}

/* read a mobile from MOB_FILE */
char_data *read_mobile(int nr) {
    fseek(mob_f, mob_index[nr].pos, 0);
    return parse_mobile(mob_f, nr);
}
#define GETN(fld) \
{ \
    long tmp; \
    if(!parse_number("mob file", #fld, virt, &ptr, &tmp)) \
	return 0; \
    fld = tmp; \
}

#define GETDICE(cnt, size, mod) \
{ \
    long tmp, tmp2, tmp3; \
    if(!parse_dice("mob file", virt, const_cast<const char**>(&ptr), \
		   &tmp, &tmp2, &tmp3)) \
        return 0; \
    cnt = tmp; \
    size = tmp2; \
    mod = tmp3; \
}

/* read a mobile from a file, starting where we're pointing right now */
char_data* parse_mobile(FILE* mob_f_in, int nr) {
    int i;
    char_data *mob;
    char buf[256];
    const char* ptr;
    char letter;
    int lev;
    int cnt, size, mod;
    int virt;

    virt = virt_mobile(nr);

    fseek(mob_f_in, mob_index[nr].pos, 0);

    mob = new char_data();

    /***** String data *** */

    mob->name.fread(mob_f_in);
    mob->short_descr.fread(mob_f_in);
    mob->long_descr.fread(mob_f_in);
    mob->description.fread(mob_f_in);
    mob->title = "";

    /* *** Numeric data *** */

    mob->mult_att = 1;

    ptr = fgets(buf, sizeof(buf), mob_f_in);
    GETN(mob->mob_act);

    REMOVE_BIT(mob->mob_act, ACT_IDLE);	// this will be set per special procs
    REMOVE_BIT(mob->mob_act, ACT_LURKER); // make sure this is only set if true

    mob->flags = PLR_ECHO;
    SET_BIT(mob->mob_act, ACT_ISNPC);

    GETN(mob->affected_by);
    mob->i_affected_by = mob->affected_by;

    GETN(mob->alignment);

    mob->clss = CLASS_WARRIOR;

    while(isspace(*ptr))
        ptr++;
    letter = *ptr++;

    if (letter == 'S') {

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        /* The new easy monsters */

        GETN(lev);
        SET_LEVEL(mob, WARRIOR_LEVEL_IND, lev);

        SetAttributes(mob);

        GETN(mob->hitroll);
        mob->hitroll = 20 - mob->hitroll;
        GETN(mob->armor);
        mob->armor = 10 * mob->armor;

        GETDICE(cnt, size, mod);
        mob->max_hit = dice(cnt, size) + mod;
        mob->hit = mob->max_hit;

        GETDICE(mob->damnodice,
                mob->damsizedice,
                mob->damroll);
	mob->i_damsizedice = mob->damsizedice;

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        mob->max_mana = 0;
        mob->mana = GET_MAX_MANA(mob);

        mob->max_move = 150;
        mob->move = GET_MAX_MOVE(mob);

        GETN(mob->gold);
        if(mob->gold == -1) {
            GETN(mob->gold);
            GETN(GET_EXP(mob));
            GETN(GET_RACE(mob));
        } else {
            GETN(GET_EXP(mob));
        }

        ptr = fgets(buf, sizeof(buf), mob_f_in);
        GETN(mob->position);
        if(mob->position > POSITION_STANDING)
            mob->position = POSITION_STANDING;
        GETN(mob->default_pos);
        if(mob->default_pos > POSITION_STANDING)
            mob->default_pos = POSITION_STANDING;
        GETN(mob->sex);
        if (mob->sex < 3) {
            mob->resist = 0;
            mob->immune = 0;
            mob->susc = 0;
        } else if (mob->sex < 6) {
            mob->sex -= 3;
            if(!*ptr || *ptr == '\n')
                ptr = fgets(buf, sizeof(buf), mob_f_in);
            GETN(mob->resist);
            GETN(mob->immune);
            GETN(mob->susc);
        } else {
            mob->sex = 0;
            mob->resist = 0;
            mob->immune = 0;
            mob->susc = 0;
        }
	mob->i_resist = mob->resist;
	mob->i_immune = mob->immune;
	mob->i_susc = mob->susc;

        mob->clss = 0;

        mob->birth = time(0);
        mob->played	= 0;
        mob->logon  = time(0);
        mob->weight = 200;
        mob->height = 198;

        mob->binding=0;
        mob->binded_by=0;

        for (i = 0; i < 3; i++)
            SET_COND(mob, i, -1);

        for (i = 0; i < 5; i++)
            mob->apply_saving_throw[i] = max(50-GET_LEVEL(mob, WARRIOR_LEVEL_IND), 2);

    } else if ((letter == 'A') || (letter == 'N') || (letter == 'B') ||
               (letter == 'L')) {

        if ((letter == 'A') || (letter == 'B') || (letter == 'L')) {
            GETN(mob->mult_att);
            mob->mult_att++;
        }

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        /* The new easy monsters */

        GETN(lev);
        SET_LEVEL(mob, WARRIOR_LEVEL_IND, lev);
        /* lets give these guys some random stats to make things interesting */
        if(lev<10) {
            mob->abilities.str  = number(9,13);
            mob->abilities.intel  = number(9,13);
            mob->abilities.wis  = number(9,13);
            mob->abilities.dex  = number(9,13);
            mob->abilities.con  = number(9,13);
        } else if(lev<20) {
            mob->abilities.str  = number(11,15);
            mob->abilities.intel  = number(11,15);
            mob->abilities.wis  = number(11,15);
            mob->abilities.dex  = number(11,15);
            mob->abilities.con  = number(11,15);
        } else if(lev<30) {
            mob->abilities.str  = number(11,21);
            mob->abilities.intel  = number(11,21);
            mob->abilities.wis  = number(11,21);
            mob->abilities.dex  = number(11,21);
            mob->abilities.con  = number(11,21);
        } else if(lev<40) {
            mob->abilities.str  = number(11,23);
            mob->abilities.intel  = number(11,23);
            mob->abilities.wis  = number(11,23);
            mob->abilities.dex  = number(11,23);
            mob->abilities.con  = number(11,23);
        } else if(lev<100) {
            mob->abilities.str    = number(20,30);
            mob->abilities.intel  = number(20,30);
            mob->abilities.wis  = number(20,30);
            mob->abilities.dex  = number(20,30);
            mob->abilities.con  = number(20,30);
        } else {
            mob->abilities.str    = 30;
            mob->abilities.intel  = 30;
            mob->abilities.wis  = 30;
            mob->abilities.dex  = 30;
            mob->abilities.con  = 30;
        }

        GETN(mob->hitroll);
        mob->hitroll = 20 - mob->hitroll;

        GETN(mob->armor);
        mob->armor = 10 * mob->armor;

        GETN(cnt);

        /* allow for a variant that mulac's been using.  Normally we
           don't allow a die specfier here, just a simple number... */
        if((*ptr == 'd') || (*ptr == 'D')) {
            ptr++;
            GETN(size);
            if(*ptr != ' ') {
                if((*ptr != '+') && (*ptr != '-')) {
                    log_expect("mob file", virt, "+/-", ptr);
                    return NULL;
                }
                GETN(mod);
            } else
                mod = 0;
            mob->max_hit = dice(cnt, size) + mod;
        } else
            mob->max_hit = cnt;

        mob->hit = mob->max_hit;

        GETDICE(mob->damnodice,
                mob->damsizedice,
                mob->damroll);
	mob->i_damsizedice = mob->damsizedice;

        mob->max_mana = 0;
        mob->mana = GET_MAX_MANA(mob);

        mob->max_move = 150;
        mob->move = GET_MAX_MOVE(mob);

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        GETN(mob->gold);

        if (mob->gold == -1) {
            GETN(mob->gold);
            GETN(mod);		// ignore old exp mods field
            GETN(GET_RACE(mob));
        } else {
            GETN(mod);		// ignore old exp mods field
        }

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        GETN(mob->position);
        if(mob->position > POSITION_STANDING)
            mob->position = POSITION_STANDING;
        GETN(mob->default_pos);
        if(mob->default_pos > POSITION_STANDING)
            mob->default_pos = POSITION_STANDING;

        GETN(mob->sex);
        if (mob->sex < 3) {
            mob->resist = 0;
            mob->immune = 0;
            mob->susc = 0;
        } else if (mob->sex < 6) {
            mob->sex -= 3;
            if(!*ptr || *ptr == '\n')
                ptr = fgets(buf, sizeof(buf), mob_f_in);
            GETN(mob->resist);
            GETN(mob->immune);
            GETN(mob->susc);
        } else {
            mob->sex = 0;
            mob->resist = 0;
            mob->immune = 0;
            mob->susc = 0;
        }

	mob->i_resist = mob->resist;
	mob->i_immune = mob->immune;
	mob->i_susc = mob->susc;

#if 0
        if (!IS_SET(mob->mob_act, ACT_HUGE) && IsGiantish(mob))
            SET_BIT(mob->mob_act, ACT_HUGE);
#endif

        /*
         *   read in the sound string for a mobile
         */
        if (letter == 'L') {
            mob->sounds.fread(mob_f_in);
            mob->distant_snds.fread(mob_f_in);
        }

        mob->clss = 0;

        mob->birth = time(0);
        mob->played	= 0;
        mob->logon  = time(0);
        mob->weight = 200;
        mob->height = 198;

        for (i = 0; i < 3; i++)
            SET_COND(mob, i, -1);

        for (i = 0; i < 5; i++)
            mob->apply_saving_throw[i] = max(50-GET_LEVEL(mob, WARRIOR_LEVEL_IND), 2);

    } else {			/* The old monsters are down below here */

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        GETN(mob->abilities.str);
        GETN(mob->abilities.intel);
        GETN(mob->abilities.wis);
        GETN(mob->abilities.dex);
        GETN(mob->abilities.con);

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        GETN(cnt);
        GETN(size);
        mob->max_hit = dice(cnt, size);
        mob->hit = mob->max_hit;

        GETN(mob->armor);
        mob->armor *= 10;

        GETN(mob->max_mana);
        mob->mana = GET_MAX_MANA(mob);

        GETN(mob->max_move);
        mob->move = GET_MAX_MOVE(mob);

        GETN(mob->gold);

        GETN(GET_EXP(mob));

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        GETN(mob->position);
        if(mob->position > POSITION_STANDING)
            mob->position = POSITION_STANDING;
        GETN(mob->default_pos);
        if(mob->default_pos > POSITION_STANDING)
            mob->default_pos = POSITION_STANDING;

        GETN(mob->sex);

        GETN(mob->clss);
        mob->clss = 0;

        GETN(lev);
	SET_LEVEL(mob, WARRIOR_LEVEL_IND, lev);

        GETN(cnt);
        mob->birth = time(0);
        mob->played	= 0;
        mob->logon  = time(0);

        GETN(mob->weight);
        GETN(mob->height);

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        for (i = 0; i < 3; i++) {
	    int value;
	    GETN(value);
            SET_COND(mob, i, value);
        }

        ptr = fgets(buf, sizeof(buf), mob_f_in);

        for (i = 0; i < 5; i++) {
            GETN(mob->apply_saving_throw[i]);
        }

        /* Set the damage as some standard 1d4 */
        mob->damroll = 0;
        mob->damnodice = 1;
        mob->damsizedice = 6;
	mob->i_damsizedice = mob->damsizedice;

        /* Calculate THAC0 as a formular of Level */
        mob->hitroll = max(1, GET_LEVEL(mob,WARRIOR_LEVEL_IND)-3);
    }

    for (i = 0 ; i < MAX_WEAR; i++) /* Initialisering Ok */
        mob->equipment[i] = 0;

    mob->nr = nr;

    mob->desc = 0;

    if (!IS_SET(mob->mob_act, ACT_ISNPC))
        SET_BIT(mob->mob_act, ACT_ISNPC);

    // meta-agg implies aggressive
    if(IS_SET(mob->mob_act, ACT_META_AGG))
	SET_BIT(mob->mob_act, ACT_AGGRESSIVE);

#if 0
    if (!IS_SET(mob->mob_act, ACT_HUGE) && IsGiantish(mob))
        SET_BIT(mob->mob_act, ACT_HUGE);
#endif

    /* insert in list */

    if (mob->gold > GET_LEVEL(mob, WARRIOR_LEVEL_IND)*1500) {
        print_log("%s has gold > level * 1500 (%ld)", GET_NAME(mob).c_str(),
                  mob->gold);
    }

    /* make sure max level is recorded correctly */
    SET_MAX_LEVEL(mob);
    SET_MOB_LEVEL(mob);

    // Level Dependence so moved here;
    SetRacialAttribs(mob);

#ifdef BYTE_COUNT
    fprintf(stderr,"Mobile [%d]: byte count: %d\n", mob_index[nr].virt, bc);
#endif

    ComputeExp(mob);

    while((ptr = fgets(buf, sizeof(buf), mob_f_in)) &&
            (*ptr != '#') && (*ptr != '$')) {
        switch(*ptr) {
        case 'P':
            fgets(buf, sizeof(buf), mob_f_in);
            if((ptr = strrchr(buf, '\n')) != 0)
                * const_cast<char*>(ptr) = 0;
            if(!AddMobProc(mob, buf))
                print_log("mob %d has unknown proc: %s", virt, buf);
            break;

        case 'G':
            GETN(mob->guild);
            break;

        case 'S':
            mob->sounds.fread(mob_f_in);
            break;

        case 'F':
            mob->distant_snds.fread(mob_f_in);
            break;

        default:
            log_syntax("mob file", virt, "Expected 'P'", ptr);
            break;
        }
    }

    return mob;
}

/* returns the real number of the monster with given virtual number */
int real_mobile(int virt) {
    return mob_index.vtor(virt);
}

int virt_mobile(int real) {
    return mob_index.rtov(real);
}

int MobVnum(const char_data *c) {
    if (IS_NPC(c)) {
        return virt_mobile(c->nr);
    }
    return 0;
}


int CountBitsSet(unsigned long val) {
    int		set;
    long	bit;

    for(set = 0, bit = 1 ; val ; bit <<= 1)
        if(val & bit) {
            val ^= bit;
            set++;
        }

    return set;
}

void ComputeExp(char_data* mob) {
    double		base = EXP_TO_LEVEL(NULL, GET_MAX_LEVEL(mob));
    int			bonus;

    // base exp is 5% of exp for level
    base /= 20.;

    // give a 2% bonus for each resist, 4% per immune
    // deduct 2% for each susc
    bonus = (CountBitsSet(mob->resist) +
             2 * CountBitsSet(mob->immune) -
             CountBitsSet(mob->susc));
    base *= (1.0 + static_cast<double>(bonus) * .02);

    // set mob exp to appropriate value
    GET_EXP(mob) = static_cast<experience_t>(base);
}


void char_data::clear(void) {
    int i;

    in_room = NOWHERE;
    in_room_saved = NOWHERE;
    board = NULL;

    resist = 0;
    immune = 0;
    susc = 0;

    i_resist = 0;
    i_immune = 0;
    i_susc = 0;

    nr = -1;
    mult_att = 0;

    race = 0;

    hatefield = 0;
    fearfield = 0;

    persist = 0;
    old_room = NOWHERE;

    name = "";
    short_descr = "";
    long_descr = "";
    description = "";
    title = "";
    sounds = "";
    distant_snds = "";
    password = "";
    hostname = "";

    for(i = 0; i < MAX_CLASS; i++)
        level[i] = 0;
    for(i = 0; i < MAX_CLASS; i++)
        high_level[i] = 0;
    max_level = 0;
    trust = 0;

    file_version = 0;
    sex = 0;
    attackers = 0;
    invis_level = 0;

    delete_flag = 0;
    clss = 0;
    weight = 0;
    height = 0;

    hometown = 0;
    birth = 0;
    logon = 0;
    played = 0;
    motd = 0;

    memset(&abilities, 0, sizeof(char_ability_data));

    flee = 0;

    mana = 0;
    max_mana = 0;
    regen_mana = 0;

    hit = 0;
    max_hit = 0;
    regen_hit = 0;

    move = 0;
    max_move = 0;
    regen_move = 0;

    armor = default_ac(this);
    hitroll = 0;
    damroll = 0;

    parry = 0;

    gold = 0;
    bankgold = 0;
    exp = 0;

    position = POSITION_STANDING;
    default_pos = POSITION_STANDING;
    spells_to_learn = 0;
    carry_items = 0;
    damnodice = 1;
    damsizedice = 1;
    i_damsizedice = 1;
    last_direction = 0;

    for(i = 0; i < 3; i++)
        conditions[i] = 0;

    carry_weight = 0;
    timer = 0;
    was_in_room = NOWHERE;
    attack_type = TYPE_HIT;
    alignment = 0;
    c_alignment = 0;

    fighting = 0;
    was_fighting = 0;
    hunting = 0;

    binding = 0;
    binded_by = 0;
    ridden_by = 0;
    mounted_on = 0;

    god_cmds = 0;

    affected_by = 0;
    i_affected_by = 0;

    mob_act = 0;
    flags = 0;

    for(i = 0; i < 5; i++)
        apply_saving_throw[i] = 0;

    prompt_delay = PROMPT_DELAY;
    prompt = "";

    hostname = "";

    for(i = 0; i < MAX_WEAR; i++)
        equipment[i] = 0;

    carrying.clear();

    desc = 0;
    orig = 0;
    curr = 0;

    master = 0;
    ordered_by = 0;

    rent_cost = 0;

    freeze = 0;

    channels = 0;

    memset(&res_info, 0, sizeof(res_info));

    for(i = 0; i < MAX_CHAR_TIMERS; i++)
        timers[i] = 0;

    hunt_info = NULL;

    other_gate = 0;

    reply_to = 0;

    specials.erase(specials.begin(),specials.end());
}


char_data::char_data(bool stack_in) : game_data(stack_in) {
    clear();
}


char_data::char_data(char_data *ch, bool stack_in)
    : game_data(stack_in)
{
    clear();
    CopyFields(ch);
}

void char_data::CopyFields(char_data* ch)
{
    int i;

    // undo the affects of any spells the holder has
    enable_affects(ch, false);

    resist = ch->resist;
    immune = ch->immune;
    susc = ch->susc;

    i_resist = ch->i_resist;
    i_immune = ch->i_immune;
    i_susc = ch->i_susc;

    nr = ch->nr;
    mult_att = ch->mult_att;

    race = ch->race;

    hatefield = ch->hatefield;
    fearfield = ch->fearfield;

    hates = ch->hates;
    fears = ch->fears;

    name = ch->name;
    short_descr = ch->short_descr;
    long_descr = ch->long_descr;
    description = ch->description;
    title = ch->title;
    sounds = ch->sounds;
    distant_snds = ch->distant_snds;

    hostname = ch->hostname;
    password = ch->password;

    for(i = 0; i < MAX_CLASS; i++)
        level[i] = ch->level[i];
    for(i = 0; i < MAX_CLASS; i++)
        high_level[i] = ch->high_level[i];
    SET_MAX_LEVEL(this);
    SET_MOB_LEVEL(this);

    trust = ch->trust;

    file_version = ch->file_version;
    sex = ch->sex;
    invis_level = ch->invis_level;

    delete_flag = ch->delete_flag;
    clss = ch->clss;
    weight = ch->weight;
    height = ch->height;

    hometown = ch->hometown;
    birth = ch->birth;
    logon = ch->logon;
    played = ch->played;
    motd = ch->motd;

    abilities = ch->abilities;

    flee = ch->flee;

    mana = ch->mana;
    max_mana = ch->max_mana;
    regen_mana = ch->regen_mana;

    hit = ch->hit;
    max_hit = ch->max_hit;
    regen_hit = ch->regen_hit;

    move = ch->move;
    max_move = ch->max_move;
    regen_move = ch->regen_move;

    armor = ch->armor;
    hitroll = ch->hitroll;
    damroll = ch->damroll;

    parry = ch->parry;

    gold = ch->gold;
    bankgold = ch->bankgold;
    exp = ch->exp;

    position = POSITION_STANDING;
    default_pos = POSITION_STANDING;
    spells_to_learn = ch->spells_to_learn;

    damnodice = ch->damnodice;
    damsizedice = ch->damsizedice;
    i_damsizedice = ch->damsizedice;

    for(i = 0; i < 3; i++)
        conditions[i] = ch->conditions[i];

    attack_type = ch->attack_type;
    alignment = ch->alignment;
    c_alignment = ch->c_alignment;

    god_cmds = ch->god_cmds;

    affected_by = ch->affected_by;
    i_affected_by = ch->i_affected_by;

    mob_act = ch->mob_act;
    flags = ch->flags;

    for(i = 0; i < 5; i++)
        apply_saving_throw[i] = ch->apply_saving_throw[i];

    prompt_delay = ch->prompt_delay;
    prompt = ch->prompt;

    if(!ch->skills.empty())
	skills = ch->skills;

    freeze = ch->freeze;

    channels = ch->channels;

    res_info = ch->res_info;

    std::vector<SpecialProc<char_data> >::const_iterator it;

    for(it = ch->specials.begin() ; it != ch->specials.end() ; ++it)
    {
	specials.push_back(*it);
	
	SpecialProc<char_data>* n = &specials.back();

	if(n->interest & interestClone)
            (n->proc)(this, NULL, occurClone, cmd_fake, NULL, n);
    }

    enable_affects(ch, true);
}


char_data::~char_data(void) {
    obj_data* obj;
    int i;

    assert(!RIDDEN(this) &&
           !MOUNTED(this) &&
           !master);

    FreeHates(this);
    FreeFears(this);

    followers.clear();

    while(!carrying.empty())
        if ((obj=FindObject(carrying.back())))
            extract_obj(obj);
        else {
            print_log("Bad things happening with mobile inventory in char_data::~char_data");
            carrying.pop_back();
        }

    for(i = 1 ; i < MAX_WEAR ; ++i)
        if((obj = FindObject(equipment[i])) != 0)
            extract_obj(obj);

    /* kill the tracking information */
    if(hunt_info)
        path_kill(hunt_info);

    /* make sure we don't leave events dangling around */
    for(i = 0 ; i < MAX_CHAR_TIMERS ; ++i)
        if(timers[i]) {
            event_t* temp = FindTypedEvent(timers[i],temp);
            if (temp)
                delete temp;
            timers[i] = 0;
        }

    /* free up memory */
    if(!specials.empty())
        OccurToMob(this, NULL, occurFree, cmd_fake, NULL);

    specials.erase(specials.begin(),specials.end());
}

void SetAttributes(char_data* mob) {
    int lev = GetMaxLevel(mob);

    /* lets give these guys some random stats to make things interesting */
    if(lev<10) {
        mob->abilities.str  = number(9,13);
        mob->abilities.intel  = number(9,13);
        mob->abilities.wis  = number(9,13);
        mob->abilities.dex  = number(9,13);
        mob->abilities.con  = number(9,13);
    } else if(lev<20) {
        mob->abilities.str  = number(11,15);
        mob->abilities.intel  = number(11,15);
        mob->abilities.wis  = number(11,15);
        mob->abilities.dex  = number(11,15);
        mob->abilities.con  = number(11,15);
    } else if(lev<30) {
        mob->abilities.str  = number(11,21);
        mob->abilities.intel  = number(11,21);
        mob->abilities.wis  = number(11,21);
        mob->abilities.dex  = number(11,21);
        mob->abilities.con  = number(11,21);
    } else if(lev<40) {
        mob->abilities.str  = number(11,23);
        mob->abilities.intel  = number(11,23);
        mob->abilities.wis  = number(11,23);
        mob->abilities.dex  = number(11,23);
        mob->abilities.con  = number(11,23);
    } else if(lev<100) {
        mob->abilities.str    = number(20,30);
        mob->abilities.intel  = number(20,30);
        mob->abilities.wis  = number(20,30);
        mob->abilities.dex  = number(20,30);
        mob->abilities.con  = number(20,30);
    } else {
        mob->abilities.str    = 30;
        mob->abilities.intel  = 30;
        mob->abilities.wis  = 30;
        mob->abilities.dex  = 30;
        mob->abilities.con  = 30;
    }
}

static XMLTranscode	gPlayerName("player");
static XMLTranscode	gMobileName("mobile");
static XMLTranscode	gClassName("class");
static XMLTranscode	gResInfoName("resinfo");
static XMLTranscode	gSkillName("skill");
static XMLTranscode	gWornName("worn");
static XMLTranscode	gLF("\n");

char_data::char_data(DOMElement* node)
{
    clear();

    nr = getIntAttribute(node, "vnum", -1);

    if(-1 != nr)
    {
	char_data*	mob = make_mobile(nr, VIRTUAL);
	if(NULL != mob)
	    CopyFields(mob);
	extract_char(mob);
    }

    setFromAttribute(name, node, "name");
    setFromAttribute(mob_act, node, "acts");
    setFromAttribute(flags, node, "flags");
    setFromAttribute(sex, node, "sex");
    setFromAttribute(abilities.str, node, "str");
    setFromAttribute(abilities.intel, node, "int");
    setFromAttribute(abilities.wis, node, "wis");
    setFromAttribute(abilities.dex, node, "dex");
    setFromAttribute(abilities.con, node, "con");
    setFromAttribute(mana, node, "mana");
    setFromAttribute(max_mana, node, "mmana");
    setFromAttribute(hit, node, "hits");
    setFromAttribute(max_hit, node, "mhits");
    setFromAttribute(move, node, "move");
    setFromAttribute(max_move, node, "mmove");
    setFromAttribute(armor, node, "armor");
    setFromAttribute(hitroll, node, "tohit");
    setFromAttribute(damroll, node, "todam");
    setFromAttribute(race, node, "race");
    setFromAttribute(alignment, node, "align");
    setFromAttribute(level[WARRIOR_LEVEL_IND], node, "level");
    setFromAttribute(mult_att, node, "speed");
    setFromAttribute(immune, node, "immune");
    setFromAttribute(resist, node, "resist");
    setFromAttribute(susc, node, "susc");
    setFromAttribute(attack_type, node, "damtype");
    setFromAttribute(position, node, "position");
    setFromAttribute(default_pos, node, "defpos");
    setFromAttribute(played, node, "played");
    setFromAttribute(logon, node, "logon");
    setFromAttribute(birth, node, "birth");
    setFromAttribute(hometown, node, "home");
    setFromAttribute(weight, node, "weight");
    setFromAttribute(height, node, "height");
    setFromAttribute(clss, node, "class");
    setFromAttribute(trust, node, "trust");
    setFromAttribute(flee, node, "flee");
    setFromAttribute(bankgold, node, "bank");
    setFromAttribute(exp, node, "exp");
    setFromAttribute(spells_to_learn, node, "prac");
    setFromAttribute(god_cmds, node, "godcmds");
    setFromAttribute(invis_level, node, "invis");
    setFromAttribute(delete_flag, node, "delete");
    setFromAttribute(channels, node, "chans");
    setFromAttribute(hostname, node, "host");
    setFromAttribute(motd, node, "motd");
    setFromAttribute(imotd, node, "imotd");
    setFromAttribute(prompt_delay, node, "promptdelay");
    setFromAttribute(guild, node, "guild");
    setFromAttribute(guild_level, node, "glevel");
    setFromAttribute(conditions[FULL], node, "hunger");
    setFromAttribute(conditions[THIRST], node, "thirst");
    setFromAttribute(conditions[DRUNK], node, "drunk");
    setFromAttribute(rent_cost, node, "rent");
    setFromAttribute(gold, node, "gold");

    for(DOMNode* c = node->getFirstChild() ; c ; c = c->getNextSibling())
    {
	sstring_t	name(c->getNodeName());
	DOMElement*	e = dynamic_cast<DOMElement*>(c);

	if(name == "short")
	    setFromElement(short_descr, e);
	else if(name == "description")
	    setFromElement(description, e);
	else if(name == "long")
	    setFromElement(long_descr, e);
	else if(name == "password")
	    setFromElement(password, e);
	else if(name == "title")
	    setFromElement(title, e);
	else if(name == "notes")
	    setFromElement(notes, e);
	else if(name == "class")
	{
	    int	i = getIntAttribute(e, "index", -1);
	    int l = getIntAttribute(e, "level", -1);
	    int m = getIntAttribute(e, "max", l);

	    if(i >= 0 && l > 0)
	    {
		level[i] = l;
		high_level[i] = max(level[i], m);
	    }
	}
	else if(name == "resinfo")
	{
	    res_info.clss = getIntAttribute(e, "class", -1);
	    res_info.level = getIntAttribute(e, "level", -1);
	    res_info.exp = getIntAttribute(e, "exp", -1);
	    res_info.valid = (res_info.clss > 0 &&
			      res_info.level > 0 &&
			      res_info.exp > 0);
	}
	else if(name == "skill")
	{
	    if(0 == skills.size())
		SpaceForSkills(this);

	    int	i = getIntAttribute(e, "index", -1);
	    int l = getIntAttribute(e, "learned", -1);

	    if(i > 0 && l > 0)
	    {
		if(i >= static_cast<int>(skills.size()))
		    skills.resize(i + 1);
		skills[i] = l;
	    }
	}
	else if(name == "worn")
	{
	    int slot = getIntAttribute(e, "where", -1);

	    if(slot > 0 && slot < MAX_WEAR)
	    {
		DOMElement* o =
		    dynamic_cast<DOMElement*>(getNamedChild(c, "object"));
		obj_data* obj = (NULL != o) ? new obj_data(o) : 0;

		if(obj)
		{
		    obj_to_world(obj, true);
		    raw_equip(this, obj, slot);
		}
	    }
	}
	else if(name == "object")
	{
	    obj_data* obj = (NULL != e) ? new obj_data(e) : 0;

	    if(obj)
	    {
		obj_to_world(obj, true);
		obj_to_char(obj, this);
	    }
	}
	else if(name == "aliases")
	{
	    aliases = e;
	}
    }

// settting room without a char_to_room call isnt a valid idea - Smith.
// however since we need the info, put it in a different variable for
// good luck.
    setFromAttribute(in_room_saved, node, "room"); 

    SET_MAX_LEVEL(this);
    SET_MOB_LEVEL(this);

    SetClassAttribs(this);
    SetRacialAttribs(this);

    update_speed(this);
}

DOMElement* char_data::buildDOM(DOMDocument* doc)
{
    DOMElement*		element = doc->createElement(IS_PC(this) ?
						     gPlayerName :
						     gMobileName);
    char_data*		rch = real_character(this);

    // turn off all the affects
    enable_affects(rch, false);

    // formatting
    element->appendChild(doc->createTextNode(gLF));

    // universal attributes
    setAttribute(doc, element, "name", rch->name);
    setAttribute(doc, element, "acts", rch->mob_act);
    setAttribute(doc, element, "sex", rch->sex);
    setAttribute(doc, element, "str", rch->abilities.str);
    setAttribute(doc, element, "int", rch->abilities.intel);
    setAttribute(doc, element, "wis", rch->abilities.wis);
    setAttribute(doc, element, "dex", rch->abilities.dex);
    setAttribute(doc, element, "con", rch->abilities.con);
    setAttribute(doc, element, "mana", rch->mana);
    setAttribute(doc, element, "mmana", rch->max_mana);
    setAttribute(doc, element, "hits", rch->hit);
    setAttribute(doc, element, "mhits", rch->max_hit);
    setAttribute(doc, element, "move", rch->move);
    setAttribute(doc, element, "mmove", rch->max_move);
    setAttribute(doc, element, "armor", rch->armor);
    setAttribute(doc, element, "tohit", rch->hitroll);
    setAttribute(doc, element, "todam", rch->damroll);
    setAttribute(doc, element, "race", rch->race);
    setAttribute(doc, element, "gold", rch->gold);
    setAttribute(doc, element, "align", rch->alignment);

    addTextElement(doc, element, "short", rch->short_descr);
    addTextElement(doc, element, "description", rch->description);

    if(IS_NPC(rch))
    {				// mob-only attributes
	setAttribute(doc, element, "vnum", rch->nr);
	setAttribute(doc, element, "level", rch->level[WARRIOR_LEVEL_IND]);
	setAttribute(doc, element, "speed", rch->mult_att);
	setAttribute(doc, element, "immune", rch->immune);
	setAttribute(doc, element, "resist", rch->resist);
	setAttribute(doc, element, "susc", rch->susc);
	setAttribute(doc, element, "damtype", rch->attack_type);
	setAttribute(doc, element, "position", rch->position);
	setAttribute(doc, element, "defpos", rch->default_pos);

	addTextElement(doc, element, "long", rch->long_descr);
    }
    else
    {				// player-only attributes
	time_t	now = time(0);

	setAttribute(doc, element, "played", rch->played + now - rch->logon);
	setAttribute(doc, element, "logon", now);
	setAttribute(doc, element, "birth", rch->birth);
	setAttribute(doc, element, "home", rch->hometown);
	setAttribute(doc, element, "room", rch->in_room);
	setAttribute(doc, element, "weight", rch->weight);
	setAttribute(doc, element, "height", rch->height);
	setAttribute(doc, element, "class", rch->clss);
	setAttribute(doc, element, "trust", rch->trust);
	setAttribute(doc, element, "flee", rch->flee);
	setAttribute(doc, element, "bank", rch->bankgold);
	setAttribute(doc, element, "exp", rch->exp);
	setAttribute(doc, element, "prac", rch->spells_to_learn);
	setAttribute(doc, element, "godcmds", rch->god_cmds);
	setAttribute(doc, element, "invis", rch->invis_level);
	setAttribute(doc, element, "flags", rch->flags);
	setAttribute(doc, element, "delete", rch->delete_flag);
	setAttribute(doc, element, "chans", rch->channels);
	setAttribute(doc, element, "host", rch->hostname);
	setAttribute(doc, element, "motd", rch->motd);
	setAttribute(doc, element, "imotd", rch->imotd);
	setAttribute(doc, element, "promptdelay", rch->prompt_delay);
	setAttribute(doc, element, "guild", rch->guild);
	setAttribute(doc, element, "glevel", rch->guild_level);
	setAttribute(doc, element, "hunger", rch->conditions[FULL]);
	setAttribute(doc, element, "thirst", rch->conditions[THIRST]);
	setAttribute(doc, element, "drunk", rch->conditions[DRUNK]);
	setAttribute(doc, element, "rent", rch->rent_cost);

	addTextElement(doc, element, "password", rch->password);
	addTextElement(doc, element, "title", rch->title);

	for(int i = 0 ; i < MAX_LEVEL_IND ; ++i)
	{
	    if(rch->level[i] > 0)
	    {
		DOMElement*	cElt = doc->createElement(gClassName);

		setAttribute(doc, cElt, "index", i);
		setAttribute(doc, cElt, "level", rch->level[i]);
		if(rch->level[i] != rch->high_level[i])
		    setAttribute(doc, cElt, "max", rch->high_level[i]);

		element->appendChild(cElt);
		element->appendChild(doc->createTextNode(gLF));
	    }
	}

	if(res_info.valid)
	{
	    DOMElement* riElt = doc->createElement(gResInfoName);

	    setAttribute(doc, riElt, "class", rch->res_info.clss);
	    setAttribute(doc, riElt, "level", rch->res_info.level);
	    setAttribute(doc, riElt, "exp", rch->res_info.exp);
	    
	    element->appendChild(riElt);
	    element->appendChild(doc->createTextNode(gLF));
	}

	if(!aliases.empty())
	{
	    DOMElement* elt = aliases.buildDOM(doc);

	    element->appendChild(elt);
	    element->appendChild(doc->createTextNode(gLF));
	}

	addTextElement(doc, element, "notes", rch->notes);

	for(unsigned int i = 0 ; i < skills.size() ; ++i)
	{
	    if(skills[i])
	    {
		DOMElement* sElt = doc->createElement(gSkillName);

		setAttribute(doc, sElt, "index", i);
		setAttribute(doc, sElt, "learned", skills[i]);

		element->appendChild(sElt);
		element->appendChild(doc->createTextNode(gLF));
	    }
	}
    }

    // turn affects back on
    enable_affects(rch, true);

    for(int i = 0 ; i < MAX_WEAR ; ++i)
    {
	obj_data*	obj = FindObject(equipment[i]);
	if(NULL != obj)
	{
	    DOMElement*	eElt = obj->buildDOM(doc);
	    if(NULL != eElt)
	    {
		DOMElement*	wElt = doc->createElement(gWornName);
		
		setAttribute(doc, wElt, "where", i);
		wElt->appendChild(doc->createTextNode(gLF));
		wElt->appendChild(eElt);
		wElt->appendChild(doc->createTextNode(gLF));

		element->appendChild(wElt);
		element->appendChild(doc->createTextNode(gLF));
	    }
	}
    }

    OBJ_IN_GDLIST(obj, carrying) {
	DOMElement*		oElt = obj->buildDOM(doc);
	if(NULL != oElt)
	{
	    element->appendChild(oElt);
	    element->appendChild(doc->createTextNode(gLF));
	}
    } END;

    return element;
}

#define kMaxSave	1
#define kSaveDelay	(5 * PULSE_PER_REAL_SEC * 60)

class SaveRequest
{
public:
    SaveRequest(GAMEDATA cId)
    {
	ident = cId;
	when = pulse + kSaveDelay;
    }
    SaveRequest(const SaveRequest& src)
    {
	ident = src.ident;
	when = src.when;
    }
    ~SaveRequest(void)
    {
    }

    SaveRequest& operator=(const SaveRequest& src)
    {
	ident = src.ident;
	when = src.when;
	return *this;
    }

    bool Ready(void) const
    {
	return pulse >= when;
    }

    GAMEDATA Ident(void) const
    {
	return ident;
    }

    bool operator==(GAMEDATA id) const
    {
	return ident == id;
    }

    void Process(void);

private:
    GAMEDATA ident;
    long when;
};

std::list<SaveRequest>		gSaveList;

void SaveRequest::Process(void)
{
    char_data*	ch = FindChar(ident);

    if(NULL != ch)
    {
	OfferChar(ch, CRASH_RENT);
	SaveChar(ch, CRASH_RENT);

	send_to_char("Saved.\n\r", ch);
    }

    std::list<SaveRequest>::iterator it;

    while((it = find(gSaveList.begin(), gSaveList.end(), ident))
	  != gSaveList.end())
	gSaveList.erase(it);
}

bool char_data::is_modified(void) const
{
    return modified;
}

void char_data::set_modified(void)
{
    if(!IS_PC(this))
	return;

    modified = true;

    if(find(gSaveList.begin(), gSaveList.end(), Ident()) == gSaveList.end())
	gSaveList.push_back(SaveRequest(Ident()));
}

void char_data::clr_modified(void)
{
    modified = false;

    std::list<SaveRequest>::iterator it;

    while((it = find(gSaveList.begin(), gSaveList.end(), Ident()))
	  != gSaveList.end())
	gSaveList.erase(it);
}

void char_data::save_modified(void)
{
    int			saved = 0;

    while(!gSaveList.empty())
    {
	SaveRequest	req(gSaveList.front());

	if(!req.Ready())
	    break;

	req.Process();

	if(saved >= kMaxSave)
	    break;
    }
}
