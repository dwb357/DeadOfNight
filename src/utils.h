#ifndef __UTILS_H__
#define __UTILS_H__

/* ************************************************************************
*  file: utils.h, Utility module.                         Part of DIKUMUD *
*  Usage: Utility macros                                                  *
*
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/11/09 07:01:23 $
*  $Revision: 1.53 $
************************************************************************* */

#include "constants.h"
#include "db.h"

bool CAN_SEE(const char_data *s, const char_data *o);
bool CAN_SEE_OBJ(const char_data *ch, const obj_data *obj);

#define LOWER(c) (((c)>='A'  && (c) <= 'Z') ? ((c)+('a'-'A')) : (c))

#define UPPER(c) (((c)>='a'  && (c) <= 'z') ? ((c)+('A'-'a')) : (c) )

#define ISNEWL(ch) ((ch) == '\n' || (ch) == '\r')

#define IS_WEAPON(o) ((o)->type_flag == ITEM_WEAPON)

#define IF_STR(st) ((st) ? (st) : "\0")

#define CAP(st)  (*(st) = UPPER(*(st)), st)

#define IS_SET(flag,bit)  ((flag) & (bit))

inline bool IS_WRITING(const char_data* ch) {
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    return tmp_desc && tmp_desc->sstr;
}

#define IS_AFK(ch) (IS_SET(ch->flags, PLR_AFK))

#define SWITCH(a,b) { (a) ^= (b); \
                      (b) ^= (a); \
                      (a) ^= (b); }

#define IS_AFFECTED(ch,skill) ( IS_SET((ch)->affected_by, (skill)) )

bool is_light(room_data* rp);
#define is_dark(rp)		!is_light(rp)

#define IS_LIGHT(room)		is_light(real_roomp(room))

#define IS_DARK(room)		!is_light(real_roomp(room))

#define SET_BIT(var,bit)  ((var) = (var) | (bit))

#define REMOVE_BIT(var,bit)  ((var) = (var) & ~(bit) )

#define RM_FLAGS(i)  ((real_roomp(i))?real_roomp(i)->room_flags:0)

inline void SET_MAX_LEVEL(char_data* ch, int l = -1) {
    if(l <= 0)
    {
	for(int i = 0 ; i < MAX_LEVEL_IND ; ++i)
	    if(ch->level[i] > l)
		l = ch->level[i];
    }

    ch->max_level = l;
}

inline void SET_MOB_LEVEL(char_data* ch, int l = -1) {
    if(l <= 0)
        l = ch->max_level;
    ch->mob_level = l;
}

inline void SET_LEVEL(char_data* ch, int index, int level)
{
    ch->level[index] = level;
   
    if(level > ch->max_level)
	ch->max_level = level;
    else
	SET_MAX_LEVEL(ch);

    if(level > ch->mob_level)
	ch->mob_level = level;
    else
	SET_MOB_LEVEL(ch);

    if(ch->level[index] > ch->high_level[index])
	ch->high_level[index] = ch->level[index];
}

inline int GET_LEVEL(const char_data* ch, int index)
{
    return ch->level[index];
}

inline int GET_HIGH_LEVEL(const char_data* ch, int index)
{
    return ch->high_level[index];
}

inline int GET_MAX_LEVEL(const char_data* ch)
{
    return ch->max_level;
}

inline int GET_MOB_LEVEL(const char_data* ch)
{
    if(IS_AFFECTED(ch, AFF_CHARM))
        return ch->mob_level / 2;
    else
        return ch->mob_level;
}

#define GET_CLASS_TITLE(ch, class, lev)   ((ch)->sex ?  \
   (((ch)->sex == 1) ? titles[(class)][(lev)].title_m : \
    titles[(class)][(lev)].title_f) : titles[(class)][(lev)].title_m)

#define GET_REQ(i) (i<2  ? "Awful" :(i<4  ? "Bad"     :(i<7  ? "Poor"      :\
(i<10 ? "Average" :(i<14 ? "Fair"    :(i<20 ? "Good"    :(i<24 ? "Very good" :\
        "Superb" )))))))

#define HSHR(ch) ((ch)->sex ?					\
	(((ch)->sex == 1) ? "his" : "her") : "its")

#define HSSH(ch) ((ch)->sex ?					\
	(((ch)->sex == 1) ? "he" : "she") : "it")

#define HMHR(ch) ((ch)->sex ? 					\
	(((ch)->sex == 1) ? "him" : "her") : "it")

#define ANA(obj) (strchr("aeiouyAEIOUY", *OBJ_NAME(obj)) ? "An" : "A")

#define SANA(obj) (strchr("aeiouyAEIOUY", *OBJ_NAME(obj)) ? "an" : "a")

#define IS_NPC(ch)  (IS_SET((ch)->mob_act, ACT_ISNPC))

#define IS_MOB(ch)  (IS_SET((ch)->mob_act, ACT_ISNPC) && ((ch)->nr >-1))

inline int GET_POS(const char_data* ch) {
    return ch->position;
}
extern void SET_POS(char_data* ch, int position);

inline int GET_COND(char_data* ch, int index)
{
    if(index < 0 || index > 3)
	return 0;
    else
	return ch->conditions[index];
}

inline void SET_COND(char_data* ch, int index, int value)
{
    if(index < 0 || index > 3)
	;
    else
	ch->conditions[index] = value;
}

#define GET_IDENT(ch)	((ch)->name.lower())

#define GET_REAL_NAME(ch) (real_character(ch)->name)

#define GET_NAME(ch)    ((ch)->short_descr)

#define GET_TITLE(ch)   ((ch)->title)

#define GET_CLASS(ch)   ((ch)->clss)

#define GET_HOME(ch)	((ch)->hometown)

#define GET_AGE(ch)     (age(ch).year)

#define GET_RACE(ch)     ((ch)->race)

#define AWAKE(ch) (GET_POS(ch) > POSITION_SLEEPING && \
		   !IS_AFFECTED(ch, AFF_PARALYSIS) )

#define IS_PC(ch) (!IS_NPC((ch)) || IS_SET((ch)->mob_act, ACT_POLYSELF))

#define IS_GOD(ch)	(IS_PC(ch) && (ch)->god_cmds)

#define DO_INLINES(type)					\
    inline type min(type a, type b) { return a < b ? a : b; }	\
    inline type max(type a, type b) { return a > b ? a : b; }

DO_INLINES(byte)
DO_INLINES(ubyte)
DO_INLINES(word)
DO_INLINES(uword)
DO_INLINES(dword)
DO_INLINES(udword)

#undef DO_INLINES

template <class T>
inline T bound(T lo, T val, T hi) {
    return (lo > val ? lo : (hi < val ? hi : val));
}

#define STAT_BOUND(ch, st)						\
	bound(race_info[GET_RACE(ch)].stat_min.st,			\
	      (ch)->abilities.st,					\
	      race_info[GET_RACE(ch)].stat_max.st)

#define GET_STR(ch)     (IS_GOD(ch) ? 30 : STAT_BOUND(ch, str))

#define GET_DEX(ch)     (IS_GOD(ch) ? 30 : STAT_BOUND(ch, dex))

#define GET_INT(ch)     (IS_GOD(ch) ? 30 : STAT_BOUND(ch, intel))

#define GET_WIS(ch)     (IS_GOD(ch) ? 30 : STAT_BOUND(ch, wis))

#define GET_CON(ch)     (IS_GOD(ch) ? 30 : STAT_BOUND(ch, con))

inline int GET_RAW_AC(char_data* ch) {
    return (ch->armor
            + (AWAKE(ch) ? dex_app[GET_DEX(ch)].defensive : 0)
            + ((GET_POS(ch) != POSITION_STANDING) ? 40 : 0));
}

inline int GET_AC(char_data* ch) {
    return bound(-200, GET_RAW_AC(ch), 200);
}

inline int GET_ARMOR(char_data* ch) {
    return ch->armor;
}

#define GET_MAX_HIT(ch) hit_limit(ch)

#define GET_HIT(ch)     bound((word) -10, (ch)->hit, GET_MAX_HIT(ch))

#define GET_FLEE(ch)	((ch)->flee ? (ch)->flee : (GET_MAX_HIT(ch) / 5))

#define GET_MAX_MOVE(ch) move_limit(ch)

#define GET_MOVE(ch)    bound((word) 0, (ch)->move, GET_MAX_MOVE(ch))

#define GET_MAX_MANA(ch) mana_limit(ch)

#define GET_MANA(ch)    bound((word) 0, (ch)->mana, GET_MAX_MANA(ch))

#define GET_GOLD(ch)    ((ch)->gold)

#define GET_BANK(ch)    ((ch)->bankgold)

#define GET_EXP(ch)     ((ch)->exp)

#define GET_HEIGHT(ch)  ((ch)->height)

#define GET_WEIGHT(ch)  ((ch)->weight)

#define GET_SEX(ch)     ((ch)->sex)

#define GET_RACE_NAME(ch) ((const char*) race_info[GET_RACE(ch)].name)

#define GET_HITROLL(ch) ((ch)->hitroll)

inline int GET_DAMROLL(char_data* ch) {
    return IS_PC(ch) ? min(65, ch->damroll) : ch->damroll;
}

#define GET_INVIS_LEV(ch)	((ch)->invis_level)

#define GET_TRUST(ch)	(IS_GOD(ch) ? (ch)->trust : 0)

void WAIT_STATE(char_data* ch, int cycle);

/* Object And Carry related macros */

#define GET_ITEM_TYPE(obj) ((obj)->type_flag)

#define CAN_WEAR(obj, part) (IS_SET((obj)->wear_flags,part))

#define GET_OBJ_WEIGHT(obj) ((obj)->weight + (obj)->cont_weight)

#define CAN_CARRY_W(ch) (str_app[GET_STR(ch)].carry_w)

#define CAN_CARRY_N(ch) (5+GET_DEX(ch)/2+GET_MAX_LEVEL(ch)/2)

#define IS_CARRYING_W(ch) ((ch)->carry_weight)

#define IS_CARRYING_N(ch) ((ch)->carry_items)

#define CAN_CARRY_OBJ(ch,obj)  \
   (((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(obj)) <= CAN_CARRY_W(ch)) &&   \
    ((IS_CARRYING_N(ch) + 1) <= CAN_CARRY_N(ch)))

#define CAN_GET_OBJ(ch, obj)   \
   (CAN_WEAR((obj), ITEM_TAKE) && CAN_CARRY_OBJ((ch),(obj)) &&          \
    CAN_SEE_OBJ((ch),(obj)))

#define IS_OBJ_STAT(obj,stat) (IS_SET((obj)->extra_flags,stat))



/* char name/short_desc(for mobs) or someone?  */

#define PERS(ch, vict)	(CAN_SEE((vict), (ch)) ? \
                         ((ch)->short_descr) : sstring_t("someone"))

#define PERL(ch)     	((ch)->long_descr)

#define OBJ_NAME(obj)	((obj)->name)
#define OBJ_DESC(obj)	((obj)->description)
#define OBJ_SHORT(obj)	((obj)->short_description)
#define OBJ_ACTION(obj)	((obj)->action_description)

#define OBJS(obj, vict)	(CAN_SEE_OBJ((vict), (obj)) ? \
                         OBJ_SHORT(obj) : "something")

#define OBJN(obj, vict) (CAN_SEE_OBJ((vict), (obj)) ? \
			 OBJ_NAME(obj) : "something")

#define OUTSIDE(ch) (!IS_SET(real_roomp((ch)->in_room)->room_flags,INDOORS))

#define IS_IMMORTAL(ch)	(IS_PC(ch) ? IS_GOD(ch) : \
                         IS_SET((ch)->mob_act, ACT_IMMORTAL))

inline bool CanHurt(char_data* ch, char_data* vict) {
    if(!IS_IMMORTAL(vict))
        return true;

    if(IS_IMMORTAL(vict) && !IS_IMMORTAL(ch))
        return false;

    return GET_TRUST(ch) && GET_TRUST(ch) >= GET_TRUST(vict);
}

bool IS_POLICE(char_data* ch);

#define IS_CORPSE(obj) (GET_ITEM_TYPE((obj))==ITEM_CONTAINER && \
			(obj)->value[3] && \
			isname("corpse", OBJ_NAME(obj)))

#define EXIT(rp, door)  ((rp)->dir_option[door])

bool exit_ok(room_direction_data *, room_data **);
bool CAN_GO(room_data* rp, int door);
bool CAN_GO_HUMAN(room_data* rp, int door);

#define GET_ALIGNMENT(ch) ((ch)->alignment)
#define GET_CHOSEN_ALIGNMENT(ch)  ((ch)->c_alignment)

#define MAX_EVIL	(-350)
#define MIN_GOOD	(350)
#define IS_GOOD(ch)	(GET_ALIGNMENT(ch) >= MIN_GOOD)
#define IS_EVIL(ch)	(GET_ALIGNMENT(ch) <= MAX_EVIL)
#define IS_NEUTRAL(ch)	(!IS_GOOD(ch) && !IS_EVIL(ch))

#define ITEM_TYPE(obj)  ((int)(obj)->type_flag)

#define MOUNTED(ch) ((ch)->mounted_on)
#define RIDDEN(ch) ((ch)->ridden_by)

#define FIGHTING(ch)	((ch)->fighting != 0)

extern experience_t EXP_TO_LEVEL(char_data* ch, int level);

#define IS_UID_CHAR(str)	((str)[0] == '#' && (str)[1] == 'c')
#define IS_UID_ROOM(str)	((str)[0] == '#' && (str)[1] == 'r')
#define IS_UID_OBJ(str)		((str)[0] == '#' && (str)[1] == 'o')

#include "regen.h"

inline int GET_SKILL(char_data* ch, int skill_no)
{
    if(skill_no < 0 || skill_no >= (int) ch->skills.size())
        return IS_PC(ch) ? 0 : GET_MAX_LEVEL(ch);

    return ch->skills[skill_no].learned;
}

inline bool IS_RECOGNIZED(char_data* ch, int skill_no)
{
    if(skill_no < 0 || skill_no >= (int) ch->skills.size())
	return !IS_PC(ch);

    return ch->skills[skill_no].recognize;
}

inline void SET_SKILL(char_data* ch, int skill_no, int skill, bool recog)
{
    if(skill_no < 0 || skill_no >= (int) ch->skills.size())
	return;

    ch->skills[skill_no].learned = skill;
    ch->skills[skill_no].recognize = recog;
}

inline void SET_SKILL(char_data* ch, int skill_no, int skill)
{
    if(skill_no < 0 || skill_no >= (int) ch->skills.size())
	return;

    ch->skills[skill_no].learned = skill;
}

inline void ADD_SKILL(char_data* ch, int skill_no, int amt)
{
    if(skill_no < 0 || skill_no >= (int) ch->skills.size())
	return;

    ch->skills[skill_no].learned += amt;
}

bool has_instrument(char_data* ch, int instrument);

#endif



