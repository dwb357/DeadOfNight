/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/12/12 13:30:48 $
*  $Revision: 1.26 $
 */

// FIXME:  Unused File.

#include "system.h"

#include "structs.h"
#include "config.h"
#include "db.h"
#include "comm.h"
#include "find.h"
#include "spec.h"
#include "spells.h"
#include "util_str.h"
#include "constants.h"
#include "utility.h"
#include "multiclass.h"
#include "act.h"
#include "util_num.h"
#include "utils.h"
#include "util_mem.h"

#define MAX_DM_OBJ	30
#define MIL		* 1000000
#define K		* 1000

/* special apply values... */
#define APPLY_DOES_SPELL	-1

enum dm_type
{
    dm_void,
    dm_hp,
    dm_mana,
    dm_str,
    dm_int,
    dm_wis,
    dm_dex,
    dm_con,
    dm_imm_hunger,
    dm_imm_thirst,
    DM_MAX_TYPE
};

class dm_obj_info {
public:
    int rnum;
    int mod;
};

class dm_info {
public:
    int		mob_vnum;
    dm_type	type;
    int		affect;
    int		min_affect;
    experience_t exp;
    int		gold;
    const char*	demand;
    int		obj_count;
    dm_obj_info	obj_info[MAX_DM_OBJ];
};

dm_info dm_table[] =
    {
        {
            20,			/* arnold reddenbacker */
            dm_hp, APPLY_HIT, 20,
            2 MIL, 500 K,		/* 2 mil exp, 1 mil gold */
            "$n says 'Give me $p or I'll break your back!'",
            0
        },
        {
            21,			/* high mentat */
            dm_mana, APPLY_MANA, 20,
            2 MIL, 500 K,
            "$n says 'I need $p if I'm to help you.'",
            0
        },
        {
            22,			/* body builder */
            dm_str, APPLY_STR, 2,
            1 MIL, 500 K,
            "$n says '$p can be used to make you stronger!'",
            0
        },
        {
            23,			/* master wizard */
            dm_int, APPLY_INT, 1,
            1 MIL, 500 K,
            "$n says '$p can be used to make you smarter!'",
            0
        },
        {
            24,			/* master cleric */
            dm_wis, APPLY_WIS, 1,
            1 MIL, 500 K,
            "$n says '$p can be used to make you wiser!'",
            0
        },
        {
            25,			/* master juggler */
            dm_dex, APPLY_DEX, 1,
            1 MIL, 500 K,
            "$n says '$p can be used to make you more dextrous!'",
            0
        },
        {
            26,			/* Mule Gibbous */
            dm_con, APPLY_CON, 1,
            1 MIL, 500 K,
            "$n says '$p can be used to make you healthier!'",
            0
        },
        {
            27,			/* Rosey Bear */
            dm_imm_hunger, APPLY_DOES_SPELL, SPELL_H_FEAST,
            1 MIL, 500 K,
            "$n says '$p protects you from hunger.'",
            0
        },
        {
            28,			/* Hareem A'Bull */
            dm_imm_thirst, APPLY_DOES_SPELL, SPELL_H_FEAST,
            1 MIL, 500 K,
            "$n says '$p protects you from thirst.'",
            0
        },
        {
            dm_void
        }
    };

/* note that these multipliers are all / 2, so 5 in this table is * 2.5 */
static int dm_mult[DM_MAX_TYPE][MAX_LEVEL_IND + 1] = {
            { 0, 0, 0, 0, 0, 0, 0, 0, 0 },	/* dm_void */
            { 2, 2, 5, 3, 4, 2, 2, 4, 2 },	/* dm_hp */
            { 5, 5, 2, 2, 3, 4, 5, 3, 5 },	/* dm_mana */
            { 2, 2, 2, 2, 2, 2, 2, 2, 2 },	/* dm_str */
            { 2, 2, 2, 2, 2, 2, 2, 2, 2 },	/* dm_int */
            { 2, 2, 2, 2, 2, 2, 2, 2, 2 },	/* dm_wis */
            { 2, 2, 2, 2, 2, 2, 2, 2, 2 },	/* dm_dex */
            { 2, 2, 2, 2, 2, 2, 2, 2, 2 },	/* dm_con */
            { 2, 2, 2, 2, 2, 2, 2, 2, 2 },	/* dm_imm_hunger */
            { 2, 2, 2, 2, 2, 2, 2, 2, 2 }	/* dm_imm_thirst */
        };

static void dm_do_change(char_data* ch, dm_info* info, int rnum);
static int dm_do_idle(char_data* dm, SpecialProc<char_data>* sp);
static int dm_do_give(char_data* dm,
                      char_data* ch,
                      obj_data* obj,
                      SpecialProc *sp);
static int dm_do_list(char_data* dm, char_data* ch,
                      SpecialProc *sp);
static int dm_scale_buy(char_data* ch, dm_info* info,
                        int rnum, int value);
static void dm_setup_items(dm_info* info);
static int dm_add_item(dm_info* info, int rnum, int mod);
static int dm_pick_item(dm_info* info);

static dm_info* find_dm(char_data* ch);

int dungeon_master(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc<char_data> *sp) {
    if(FIGHTING(targ) || GET_POS(targ) < POSITION_RESTING)
        return false;

    switch(type) {
    case occurReceive:
        return dm_do_give(targ, ch, (obj_data*) arg, sp);

    case occurCommand:
        if(cmd == cmdList)
            return dm_do_list(targ, ch, sp);
        break;

    case occurIdle:
        return dm_do_idle(targ, sp);
    }

    return false;
}

static dm_info* find_dm(char_data* ch) {
    int			vnum;
    dm_info*		info;

    vnum = MobVnum(ch);

    for(info = dm_table ; info->type != dm_void ; info++)
        if(info->mob_vnum == vnum) {
            dm_setup_items(info);

            return info;
        }

    print_log("unknown dungeon_master (%d) in room: %ld",
              vnum, ch->in_room);

    return NULL;
}

static int dm_do_list(char_data* dm, char_data* ch,
                      SpecialProc<char_data>* sp) {
    dm_info*		info;
    char		buf2[256];
    int			i;

    if(GET_TRUST(ch) < TRUST_LORD)
        return false;

    if(!(info = find_dm(dm)))
        return true;

    if(!sp->extra)
        sp->extra = dm_pick_item(info);

    sprinttype(info->affect, apply_types, buf2);

    print_ch(ch, "obj_count:%d  affect:%s  min_affect:%d\n\r",
             info->obj_count, buf2, info->min_affect);

    send_to_char("Idx   Mod  VNum Cnt Lim Name\n\r", ch);

    for(i = 0 ; i < info->obj_count ; ++i) {
        dm_obj_info* obj = &info->obj_info[i];
        index_data* idx = &obj_index[obj->rnum];

        print_ch(ch, "%2d %c %4d %5d %3d %3d %s\n\r",
                 i, obj->rnum == sp->extra ? '*' : ' ',
                 obj->mod, obj->rnum, idx->number, idx->limit,
                 OBJ_NAME((obj_data*) idx->proto));
    }

    return true;
}

static int dm_do_give(char_data* dm,
                      char_data* ch,
                      obj_data* obj,
                      SpecialProc<char_data>* sp) {
    dm_info*		info;

    if(!(info = find_dm(dm))) {
        log("found a dm with no info");
        return false;
    }

    if(!sp->extra)
        sp->extra = dm_pick_item(info);

    if(IS_NPC(ch)) {
        do_say(dm, "Go away mutt!  You bother me.", 0);
        return true;
    }

    if(obj->item_number != sp->extra) {
        do_say(dm, "Thank you, but that's useless to me.", 0);
toss:
        obj_to_room(obj, ch->in_room);
        act("$N drops $p on the floor.",
            true, ch, obj, dm, TO_CHAR + TO_ROOM);
        act("You drop $p on the floor.", true, dm, obj, NULL, TO_CHAR);
        return true;
    }

    if(GET_EXP(ch) < info->exp) {
        do_say(dm,
               "You need to be more experienced before I can help you.",
               0);
        goto toss;
    }

    if(GET_GOLD(ch) < info->gold) {
        do_say(dm,
               "You can't afford my help.",
               0);
        goto toss;
    }

    dm_do_change(ch, info, obj->item_number);

    GET_EXP(ch) -= info->exp;
    GET_GOLD(ch) -= info->gold;

    act("$N waves his hands and $p turns to dust.",
        true, ch, obj, dm, TO_CHAR + TO_ROOM);
    act("You destroy $p in helping $N",
        true, dm, obj, ch, TO_CHAR);

    obj_from_char(obj);
    extract_obj(obj);

    sp->extra = 0;

    return true;
}

static int dm_do_idle(char_data* dm, SpecialProc<char_data>* sp) {
    dm_info*	info;

    if(!(info = find_dm(dm)))
        return false;

    if(!sp->extra)
        sp->extra = dm_pick_item(info);

    if(check_soundproof(dm) || (number(0, 100) > 25))
        return false;

    if(sp->extra <= 0) {
        do_say(dm, "I can't help you right now.", 0);
    } else {
        obj_data* obj = (obj_data*) obj_index[sp->extra].proto;

        act(info->demand, false, dm, obj, NULL, TO_ROOM);
        act(info->demand, false, dm, obj, NULL, TO_CHAR);
    }

    return true;
}

#define INC_STAT(stat, amt)	(stat = min(MAX_STAT, stat + amt))

static void dm_do_change(char_data* ch, dm_info* info, int rnum) {
    int k;

    switch(info->type) {
    case dm_hp:
        k = ch->max_hit;
        k = 1 + 3*(k<200) + 2*(k<300) + (k<400) + (k<500)
            + (k<600) + (k<800) + (k<1000) + (k<1200) + (k<1500);
        ch->max_hit += dm_scale_buy(ch, info, rnum, k);
        break;
    case dm_mana:
        k = ch->max_mana;
        k = 1 + (k<1) + (k<51) + (k<101) + (k<151);
        ch->max_mana += dm_scale_buy(ch, info, rnum, k);
        break;
    case dm_str:
        k = dm_scale_buy(ch, info, rnum, 1);
        INC_STAT(ch->abilities.str, k);
        break;
    case dm_dex:
        k = dm_scale_buy(ch, info, rnum, 1);
        INC_STAT(ch->abilities.dex, k);
        break;
    case dm_int:
        k = dm_scale_buy(ch, info, rnum, 1);
        INC_STAT(ch->abilities.intel, k);
        break;
    case dm_wis:
        k = dm_scale_buy(ch, info, rnum, 1);
        INC_STAT(ch->abilities.wis, k);
        break;
    case dm_con:
        k = dm_scale_buy(ch, info, rnum, 1);
        INC_STAT(ch->abilities.con, k);
        break;
    case dm_imm_hunger:
        ch->conditions[1] = -1;
        break;
    case dm_imm_thirst:
        ch->conditions[2] = -1;
        break;
    default:
        print_log("Unknown dm_type in room %ld: %d",
                  ch->in_room, info->type);
    }
}

static int dm_scale_buy(char_data* ch, dm_info* info,
                        int rnum, int buy) {
    int	mult, idx, bit;

    for(mult = 0xffff, idx = 0, bit = 1 ;
            idx <= MAX_LEVEL_IND ;
            ++idx, bit <<= 1) {
        if(HasClass(ch, bit) && (dm_mult[info->type][idx] < mult))
            mult = dm_mult[info->type][idx];
    }

    if(mult == 0xffff) {
        log("Error in dm_scale_buy, char has no class?");
        return buy;
    }

    for(idx = info->obj_count - 1 ; idx >= 0 ; idx--)
        if(info->obj_info[idx].rnum == rnum) {
            mult *= info->obj_info[idx].mod;
            break;
        }

    if(idx < 0) {
        log("Error in dm_scale_buy, object not in table");
        return buy;
    }

    buy = buy * mult / (2 * info->min_affect);

    return max(buy, 1);
}

static void dm_setup_items(dm_info* info) {
    int			rnum, afc;
    index_data*	obj;
    obj_data*	o;

    if(info->obj_count)
        return;

    for(rnum = 0, obj = obj_index ; rnum <= top_of_objt ; rnum++, obj++) {
        if(!obj->proto)
            continue;

        if(obj->limit == ONCE_PER_REBOOT) {
            if(obj->number < 5)
                continue;
        } else if(obj->limit < 5)
            continue;

        o = (obj_data*) obj->proto;

        if(info->affect == APPLY_DOES_SPELL) {
            switch(o->type_flag) {
            case ITEM_WAND:
            case ITEM_STAFF:
                if((o->value[3] == info->min_affect) &&
                        dm_add_item(info, rnum, 0))
                    return;
                break;
            }
        } else {
            for(afc = 0 ; afc < o->affected.size() ; afc++)
	    {
		obj_affected_type* aff = &o->affected[afc];

                if((aff->location == info->affect) &&
		   (aff->modifier >= info->min_affect) &&
		   dm_add_item(info, rnum, aff->modifier))
                    return;
            }
        }
    }

    if(info->obj_count == 0) {
        info->obj_count = -1;
        print_log("Mob %d has 0 dm_objs", info->mob_vnum);
    }
}

static int dm_add_item(dm_info* info, int rnum, int mod) {
    if(info->obj_count == MAX_DM_OBJ) {
        print_log("Too many dm_objs for mob %d", info->mob_vnum);
        return 1;
    }

    info->obj_info[info->obj_count].mod = mod;
    info->obj_info[info->obj_count++].rnum = rnum;

    return 0;
}

#define BITS_PER_LONG	(sizeof(long) * 8)

static int dm_pick_item(dm_info* info) {
    long*		map;
    int			rnum, start, idx;
    obj_data*	obj;

    if(info->obj_count < 0)
        return -1;

    map = new long[(top_of_objt + BITS_PER_LONG) / BITS_PER_LONG];
    if(!map)
        return info->obj_info[number(0, info->obj_count - 1)].rnum;

    start = number(0, info->obj_count - 1);

#if 1
    EACH_OBJECT(obj) {
        if(obj->item_number >= 0)
            map[obj->item_number / BITS_PER_LONG] |=
                1 << obj->item_number % BITS_PER_LONG;
    } END;

    for(idx = start ; ; ) {
        rnum = info->obj_info[idx].rnum;

        if(map[rnum / BITS_PER_LONG] & (1 << rnum % BITS_PER_LONG)) {
            delete[] map;
            return rnum;
        }

        idx = (idx == info->obj_count - 1) ? 0 : (idx + 1);

        if(idx == start) {
            delete[] map;
            return 0;
        }
    }
#else
    return info->obj_info[start].rnum;
#endif
}
