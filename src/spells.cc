/**************************************************************************
*  file: newspells.c , Implementation of spells.          Forbidden Lands *
*  Usage : The actual effect of magic.                    (DIKUMUD)       *
*
*  $Author: dwb $
*  $Date: 1997/12/19 20:50:35 $
*  $Revision: 1.33 $
************************************************************************* */

#include "config.h"

#include <stdio.h>

#include "structs.h"
#include "comm.h"
#include "db.h"
#include "interp.h"
#include "spells.h"
#include "handler.h"
#include "spell_proc.h"
#include "spell_util.h"
#include "multiclass.h"
#include "act.h"
#include "constants.h"
#include "find.h"
#include "spelltab.h"
#include "utility.h"
#include "util_str.h"
#include "magicutils.h"
#include "utils.h"
#include "vnum.h"
#include "fight.h"

struct PolyType {
  char *name;
  int  level;
  int  number;
};

const struct PolyType PolyList[] = {
  {"hawk", 8, MOB_FIRST_POLY},	
  {"enfan", 10, MOB_FIRST_POLY + 1},	
  {"ogre", 15, MOB_FIRST_POLY + 2},	
  {"salamander", 20, MOB_FIRST_POLY + 3},
  {"minotaur", 25, MOB_FIRST_POLY + 4},		
  {"troglodyte", 30, MOB_FIRST_POLY + 5},	
  {"troll", 35, MOB_FIRST_POLY + 6},		
  {"drow", 40, MOB_FIRST_POLY + 7},		
  {"golem", 45, MOB_FIRST_POLY + 8},		
  {"mindflayer", 50, MOB_FIRST_POLY + 9},	
  {0, 0, 0},
};

void do_spell(byte level, struct char_data* ch,
              int type, int spell_no,
              struct char_data *victim, struct obj_data *obj,
              void (*proc)(byte level, struct char_data* ch, int type,
                           struct char_data* victim,
                           struct obj_data* obj))
{
    struct spell_info* spell;

    if(!(spell = spell_by_number(spell_no)))
    {
	print_log("Illegal spell #%d in do_spell", spell_no);
	return;
    }
    
    switch(type) {

    case SPELL_TYPE_SPELL :	/* affect the target */
    case SPELL_TYPE_SCROLL:	/* or */
    case SPELL_TYPE_WAND  :	/* affect caster if no target */
	if (victim || obj)
	    ;
	else if(!obj)
	    victim = ch;
	break;

    case SPELL_TYPE_POTION:	/* affect the quaffer */
	victim = ch;
	obj = 0;
	break;

    case SPELL_TYPE_STAFF:	/* area affect */
    do_staff:
	if(IS_SET(spell->targets, TAR_AREA))
	    (*proc)(level, ch, type, victim, obj);
	else if(type == SPELL_TYPE_SONG &&
		IS_SET(spell->targets, TAR_SELF_ONLY))
	    (*proc)(level, ch, type, ch, obj);
	else if(IS_SET(spell->targets, TAR_VIOLENT))
	    do_area_attack(level, ch, proc, type);
	else
	    do_area_spell(level, ch, proc, type);
	return;

    case SPELL_TYPE_SONG:
	if(!IS_SET(spell->targets, TAR_SONG))
	    goto do_staff;
	else if(IS_SET(spell->targets, TAR_AREA))
	{
	    if(IS_SET(spell->targets, TAR_VIOLENT))
		do_area_attack(level, ch, proc, type);
	    else
		do_area_spell(level, ch, proc, type);
	}
	else
	    (*proc)(level, ch, type, ch, obj);
	return;

    default:
	print_log("Screw-up in do_spell : spell=%d, type=%d",
		  spell_no, type);
	return;
    }
    
    if(IS_SET(spell->targets, TAR_VIOLENT) &&
       !IS_SET(spell->targets, TAR_AREA) &&
       (ch != victim) &&
       victim &&
       !StartFight(ch, victim, 1))
	return;
    
    (*proc)(level, ch, type, victim, obj);
}

/**************/
/*** spells ***/
/**************/

void cast_dispel_magic(byte level, struct char_data *ch, char *arg, int type,
		       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_DISPEL_MAGIC,
		    tar_ch, tar_obj, spell_dispel_magic);
}

void cast_light(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_LIGHT,
                    tar_ch, tar_obj, spell_light);
}

void cast_moonbeam(byte level, struct char_data *ch, char *arg, int type,
                   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_MOONBEAM,
                    tar_ch, tar_obj, spell_moonbeam);
}

void cast_create_food(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CREATE_FOOD,
                    tar_ch, tar_obj, spell_create_food);
}

void cast_goodberry(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_GOODBERRY,
                    tar_ch, tar_obj, spell_goodberry);
}

void cast_create_water(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CREATE_WATER,
                    tar_ch, tar_obj, spell_create_water);
}

void cast_succor(byte level, struct char_data *ch, char *arg, int type,
                 struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SUCCOR,
                    tar_ch, tar_obj, spell_succor);
}

void cast_knowledge(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_KNOWLEDGE,
                    tar_ch, tar_obj, spell_knowledge);
}

void cast_knock(byte level, struct char_data *ch, char *arg, int type,
		struct char_data *tar_ch, struct obj_data *tar_obj)
{
    int door, other_room;
    struct room_direction_data *back;
    struct obj_data *obj;
    const char* error;
    
    switch(type) {
    case SPELL_TYPE_SPELL:
    case SPELL_TYPE_SCROLL:
    case SPELL_TYPE_WAND: {

	if((error = find_container(ch, arg, &obj, &door)) != NULL)
	    send_to_char(error, ch);
	else if(obj)
	{
	    if (obj->type_flag != ITEM_CONTAINER) {
                print_ch(ch,"%s is not a container.\n\r ",OBJ_NAME(obj));
	    } else if (!IS_SET(obj->value[1], CONT_CLOSED)) {
                print_ch(ch, "Silly! %s isn't even closed!\n\r ",
			OBJ_NAME(obj));
	    } else if (obj->value[2] < 0) {
                print_ch(ch,"%s doesn't have a lock...\n\r",OBJ_NAME(obj));
	    } else if (!IS_SET(obj->value[1], CONT_LOCKED)) {
                print_ch(ch,"Hehe.. %s wasn't even locked.\n\r",OBJ_NAME(obj));
	    } else if (IS_SET(obj->value[1], CONT_PICKPROOF)) {
                print_ch(ch,"%s resists your magic.\n\r",OBJ_NAME(obj));
	    } else {
		REMOVE_BIT(obj->value[1], CONT_LOCKED);
		send_to_char("<Click>\n\r", ch);
		act("$n magically opens $p", FALSE, ch, obj, 0, TO_ROOM);
	    }
	    return;
	}
	else if(door >= 0)
	{
	    struct room_direction_data* exit =
		EXIT(real_roomp(ch->in_room), door);
	    if (!IS_SET(exit->exit_info, EX_ISDOOR))
	       	send_to_char("That's absurd.\n\r", ch);
	    else if (!IS_SET(exit->exit_info, EX_CLOSED))
		send_to_char("You realize that the door is already open.\n\r", ch);
	    else if (exit->key < 0)
		send_to_char("You can't seem to spot any lock to pick.\n\r", ch);
	    else if (!IS_SET(exit->exit_info, EX_LOCKED))
	       	send_to_char("Oh.. it wasn't locked at all.\n\r", ch);
	    else if (IS_SET(exit->exit_info, EX_PICKPROOF))
		send_to_char("You seem to be unable to knock this...\n\r", ch);
	    else {
		REMOVE_BIT(exit->exit_info, EX_LOCKED);
		if (exit->keyword)
		    act("$n magically opens the lock of the $F.", 0, ch, 0,
			exit->keyword, TO_ROOM);
		else
		    act("$n magically opens the lock.", TRUE, ch, 0, 0, TO_ROOM);
		send_to_char("The lock quickly yields to your skills.\n\r", ch);
		if ((other_room = exit->to_room) != NOWHERE)
		    if ((back = real_roomp(other_room)->dir_option[rev_dir[door]]) != 0)
			if (back->to_room == ch->in_room)
			    REMOVE_BIT(back->exit_info, EX_LOCKED);
	    }
	}
    }
	break;
    default:
	log("serious error in Knock.");
	break;
    }
}

void cast_clone(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CLONE,
                    tar_ch, tar_obj, spell_clone);
}

void cast_creation(byte level, struct char_data *ch, char *arg, int type,
                   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    char buffer[MAX_STRING_LENGTH];
    int obj;
    struct obj_data *o;

    one_argument(arg,buffer);

    if (!str_cmp(buffer, "sword")) {
        obj = LONG_SWORD;
    } else if (!str_cmp(buffer, "shield")) {
        obj=SHIELD;
    } else if (!str_cmp(buffer, "bag")) {
        obj=BAG;
    } else if (!str_cmp(buffer, "barrel")) {
        obj=WATER_BARREL;
    } else if (!str_cmp(buffer, "food")) {
        obj=MUSHROOM;
    } else {
        send_to_char("That is beyond your powers to create.\n\r", ch);
        return;
    }

    if (!(o=make_object(obj, VIRTUAL))) {
       log ("screwup in minor create spell.");
       send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
       return;
    }

    spell_creation(level, ch, type,0, o);
}

void cast_infravision(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_INFRAVISION,
                    tar_ch, tar_obj, spell_infravision);
}

void cast_invisibility(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_INVISIBLE,
                    tar_ch, tar_obj, spell_invisibility);
}

void cast_holy_veil(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_HOLY_VEIL,
                    tar_ch, tar_obj, spell_holy_veil);
}

void cast_detect_invisibility(byte level, struct char_data *ch, char *arg,
                              int type, struct char_data *tar_ch,
                              struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_DETECT_INVISIBLE,
                    tar_ch, tar_obj, spell_detect_invisibility);
}

void cast_sense_life(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SENSE_LIFE,
                    tar_ch, tar_obj, spell_sense_life);
}

void cast_true_seeing(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_TRUE_SIGHT,
                    tar_ch, tar_obj, spell_true_seeing);
}

void cast_sense_aura(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SENSE_AURA,
                    tar_ch, tar_obj, spell_sense_aura);
}

void cast_detect_poison(byte level, struct char_data *ch, char *arg, int type,
                        struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_DETECT_POISON,
                    tar_ch, tar_obj, spell_detect_poison);
}

void cast_identify(byte level, struct char_data *ch, char *arg, int type,
                   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_IDENTIFY,
                    tar_ch, tar_obj, spell_identify);
}

void cast_mana(byte level, struct char_data *ch, char *arg, int type,
               struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_MANA,
                    tar_ch, tar_obj, spell_mana);
}

void cast_armor(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_ARMOR,
                    tar_ch, tar_obj, spell_armor);
}

void cast_fireshield(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_FIRESHIELD,
                    tar_ch, tar_obj, spell_fireshield);
}

void cast_sanctuary(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SANCTUARY,
                    tar_ch, tar_obj, spell_sanctuary);
}

void cast_stone_skin(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_STONE_SKIN,
                    tar_ch, tar_obj, spell_stone_skin);
}

void cast_petrify(byte level, struct char_data *ch, char *arg, int type,
                  struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_PETRIFY,
                    tar_ch, tar_obj, spell_petrify);
}

void cast_shield(byte level, struct char_data *ch, char *arg, int type,
                 struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SHIELD,
                    tar_ch, tar_obj, spell_shield);
}

void cast_fear(byte level, struct char_data *ch, char *arg, int type,
               struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_FEAR,
                    tar_ch, tar_obj, spell_fear);
}

void cast_turn(byte level, struct char_data *ch, char *arg, int type,
               struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_TURN,
                    tar_ch, tar_obj, spell_turn);
}

void cast_flying(byte level, struct char_data *ch, char *arg, int type,
                 struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_FLY,
                    tar_ch, tar_obj, spell_flying);
}

void cast_windwalk(byte level, struct char_data *ch, char *arg, int type,
                   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_WINDWALK,
                    tar_ch, tar_obj, spell_windwalk);
}

void cast_water_breath(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_WATER_BREATH,
                    tar_ch, tar_obj, spell_water_breath);
}

void cast_bless(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_BLESS,
                    tar_ch, tar_obj, spell_bless);
}

void cast_strength(byte level, struct char_data *ch, char *arg, int type,
                   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_STRENGTH,
                    tar_ch, tar_obj, spell_strength);
}

void cast_cure_blind(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CURE_BLIND,
                    tar_ch, tar_obj, spell_cure_blind);
}

void cast_remove_curse(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_REMOVE_CURSE,
                    tar_ch, tar_obj, spell_remove_curse);
}

void cast_remove_poison(byte level, struct char_data *ch, char *arg, int type,
                        struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_REMOVE_POISON,
                    tar_ch, tar_obj, spell_remove_poison);
}

void cast_remove_paralysis(byte level, struct char_data *ch, char *arg, int type,
                           struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_REMOVE_PARALYSIS,
                    tar_ch, tar_obj, spell_remove_paralysis);
}

void cast_resurrection(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_RESURRECTION,
                    tar_ch, tar_obj, spell_resurrection);
}

void cast_refresh(byte level, struct char_data *ch, char *arg, int type,
                  struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_REFRESH,
                    tar_ch, tar_obj, spell_refresh);
}

void cast_minor_track(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    if (type==SPELL_TYPE_POTION)
      tar_ch=ch;
    spell_track (level, ch, type, tar_ch, 0);
}

void cast_major_track(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    if (type==SPELL_TYPE_POTION)
      tar_ch=ch;
    spell_track (level, ch, type, tar_ch, 1);
}

void cast_calm(byte level, struct char_data *ch, char *arg, int type,
               struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CALM,
                    tar_ch, tar_obj, spell_calm);
}

int FindPoly(const struct PolyType* list, const char* name, int level)
{
    int x, index;

    if(*name)
    {
	for(x = 0 ; list[x].name ; ++x)
	    if(isname(name, list[x].name) &&
	       list[x].level <= level)
		break;

	if (!list[x].name)
	{
	    return 0;
	}

	return list[x].number;
    }
    else
    {
	for(x = 0, index = 0 ; list[x].name ; ++x)
	    if(list[x].level <= level)
		index = x;
	    else
		break;

	return list[index].number;
    }
}

void cast_poly_self(byte level, struct char_data *ch, char *arg, int type,
		    struct char_data *tar_ch, struct obj_data *tar_obj)
{
  char buffer[40];
  int vnum;
  struct char_data *mob;

  one_argument(arg,buffer);

  if (IS_NPC(ch)) {
    send_to_char("You don't really want to do that.\n\r",ch);
    return;
  }
  
  if (type!=SPELL_TYPE_SPELL) {
    log("illegal call to polymorph");
    return;
  }

  if(!(vnum = FindPoly(PolyList, buffer, GET_MAX_LEVEL(ch))))
  {
    send_to_char("Could not find anything like that.\n\r", ch);
    return;
  }

  if (!(mob=make_mobile(vnum, VIRTUAL))) {
    log ("screwup in polymorph spell.");
    send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
    return;
  }

  spell_poly_self(level, ch, type, mob, 0, SPELL_POLY_SELF);
}

void cast_tree(byte level, struct char_data *ch, char *arg, int type,
               struct char_data *tar_ch, struct obj_data *tar_obj)
{
    struct char_data *mob;
    int i, hits;

    if (IS_NPC(ch)) {
	send_to_char("You don't really want to do that.\n\r",ch);
	return;
    }
  
    if (!wilderness(ch)) {
	send_to_char("You must be in the wilderness to become one of nature's creations.\n\r",ch);
	return;
    }

    if (type!=SPELL_TYPE_SPELL) {
	log("illegal call to tree");
	return;
    }

    if (!(mob=make_mobile(MOB_TREE_POLY, VIRTUAL))) {
	log ("screwup in tree spell.");
	send_to_char("This spell is experiencing technical difficulty.\n\r", ch);
	return;
    }

    /* give 'em appropriate hit pts. */
    mob->max_hit = dice(MIN(GET_MAX_LEVEL(ch), 25), 8) + GET_MAX_LEVEL(ch) * 4;

    spell_poly_self(level, ch, type, mob, 0, SPELL_TREE);

    /* this has to be done >after< the poly because poly resets it to 200 */
    mob->hit = GET_MAX_HIT(mob);
    mob->abilities.str = MIN(25, 10 + GET_MAX_LEVEL(ch) / 5);
    mob->mult_att = MIN(5, MAX(1, (GET_MAX_LEVEL(ch)/12)+1));
    mob->damnodice = MIN(5, (GET_MAX_LEVEL(ch) / 10) + 1);
    mob->damsizedice = MIN(6, (GET_MAX_LEVEL(ch) / 10) + 2);
    mob->hitroll = MIN(50, GET_MAX_LEVEL(ch)) + number(0, 4);
    mob->damroll = MIN(50, GET_MAX_LEVEL(ch)) + number(0, 4);
    mob->armor = MAX(-200, 200 - (GET_MAX_LEVEL(ch) * 6));
}

void cast_heroes_feast(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_H_FEAST,
                    tar_ch, tar_obj, spell_heroes_feast);
}

void cast_mount(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_MOUNT,
                    tar_ch, tar_obj, spell_mount);
}

void cast_locate_object(byte level, struct char_data *ch, char *arg, int type,
                        struct char_data *tar_ch, struct obj_data *tar_obj)
{
    spell_locate_object(level, ch, type, 0, (char*) tar_obj);
}

void cast_enchant_weapon(byte level, struct char_data *ch, char *arg, int type,
                         struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_ENCHANT_WEAPON,
                    tar_ch, tar_obj, spell_enchant_weapon);
}

void cast_blindness(byte level, struct char_data *ch, char *arg, int type,
		    struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_BLINDNESS,
	     tar_ch, tar_obj, spell_blindness);
}

void cast_sunray(byte level, struct char_data *ch, char *arg, int type,
		 struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SUNRAY,
	     tar_ch, tar_obj, spell_sunray);
}

void cast_paralyze(byte level, struct char_data *ch, char *arg, int type,
		   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_PARALYSIS,
	     tar_ch, tar_obj, spell_paralyze);
}

void cast_curse(byte level, struct char_data *ch, char *arg, int type,
		struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CURSE,
	     tar_ch, tar_obj, spell_curse);
}

void cast_faerie_fire(byte level, struct char_data *ch, char *arg, int type,
		      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_FAERIE_FIRE,
	     tar_ch, tar_obj, spell_faerie_fire);
}

void cast_faerie_fog(byte level, struct char_data *ch, char *arg, int type,
		     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_FAERIE_FOG,
	     tar_ch, tar_obj, spell_faerie_fog);
}

void cast_weakness(byte level, struct char_data *ch, char *arg, int type,
		   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_WEAKNESS,
	     tar_ch, tar_obj, spell_weakness);
}

void cast_web(byte level, struct char_data *ch, char *arg, int type,
	      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_WEB,
	     tar_ch, tar_obj, spell_web);
}

void cast_sleep(byte level, struct char_data *ch, char *arg, int type,
		struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SLEEP,
	     tar_ch, tar_obj, spell_sleep);
}

void cast_cure_light(byte level, struct char_data *ch, char *arg, int type,
		     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CURE_LIGHT,
	     tar_ch, tar_obj, spell_cure_light);
}

void cast_cure_serious(byte level, struct char_data *ch, char *arg, int type,
		       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CURE_SERIOUS,
	     tar_ch, tar_obj, spell_cure_serious);
}

void cast_cure_critic(byte level, struct char_data *ch, char *arg, int type,
		        struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CURE_CRITIC,
	     tar_ch, tar_obj, spell_cure_critic);
}

void cast_heal(byte level, struct char_data *ch, char *arg, int type,
	       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_HEAL,
	     tar_ch, tar_obj, spell_heal);
}

void cast_regen(byte level, struct char_data *ch, char *arg, int type,
                  struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_REGEN, tar_ch, tar_obj, spell_regen);
}

void cast_empathic_heal(byte level, struct char_data *ch, char *arg, int type,
		        struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_EMPATHIC_HEAL,
	     tar_ch, tar_obj, spell_empathic_heal);
}

void cast_astral_walk(byte level, struct char_data *ch, char *arg, int type,
		      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    if(!tar_ch) {
      send_to_char("Who do you wish to astral walk to?\n\r",ch);
      return;
    }

    spell_astral_walk(level, ch, type, tar_ch, 0);
}

void cast_word_of_recall(byte level, struct char_data *ch, char *arg, int type,
		         struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_WORD_OF_RECALL,
	     tar_ch, tar_obj, spell_word_of_recall);
}

void cast_nature_walk(byte level, struct char_data *ch, char *arg, int type,
		      struct char_data *tar_ch, struct obj_data *tar_obj)
{
    if(!tar_ch) {
      send_to_char("Who do you wish to nature walk to?\n\r",ch);
      return;
    }

    spell_nature_walk(level, ch, type, tar_ch, 0);
}

void cast_teleport(byte level, struct char_data *ch, char *arg, int type,
                   struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_TELEPORT,
             tar_ch, tar_obj, spell_teleport);
}

void cast_summon(byte level, struct char_data *ch, char *arg, int type,
                 struct char_data *tar_ch, struct obj_data *tar_obj)
{
    if (type!=SPELL_TYPE_SPELL) {
      log("screwup in summon");
      return;
    }

    spell_summon(level, ch, type, tar_ch, tar_obj);
}

const struct PolyType monsum_list[] = 
{
    { "goblin",		5, MOB_FIRST_MONSUM },
    { "orc",		10, MOB_FIRST_MONSUM + 1 },
    { "kobold",		15, MOB_FIRST_MONSUM + 2 },
    { "bugbear",	20, MOB_FIRST_MONSUM + 3 },
    { "cockatrice",	25, MOB_FIRST_MONSUM + 4 },
    { "griffon",	30, MOB_FIRST_MONSUM + 5 },
    { "behir",		50, MOB_FIRST_MONSUM + 6 },
    { 0 }
};

void cast_monsum(byte level, struct char_data *ch, char *arg, int type,
                 struct char_data *tar_ch, struct obj_data *tar_obj)
{
    struct char_data *mob;
    int vnum;
    char buffer[40];

    if(!CountFollowers(ch, NULL))
	return;

    if(summon_check(ch))
	return;

    one_argument(arg, buffer);

    if(!(vnum = FindPoly(monsum_list, buffer, GET_MAX_LEVEL(ch))))
    {
	send_to_char("Could not find anything like that.\n\r", ch);
	return;
    }

    if(!(mob = make_mobile(vnum, VIRTUAL)))
    {
	log("bad mob vnum in monsum");
	return;
    }
   
    if (IS_SET(mob->mob_act, ACT_HUGE) && 
        IS_SET(real_roomp(ch->in_room)->room_flags, INDOORS)) {
        send_to_char("You attempt to summon a creature but this area is too small for it to fit!\n\r", ch);
        extract_char(mob);
        return;
    }

    spell_monsum(GET_MAX_LEVEL(ch), ch, type, mob, 0);
}

const struct PolyType ansum_list[] = 
{
    { "fox",		5,  MOB_FIRST_ANSUM + 0 },
    { "owl",		10, MOB_FIRST_ANSUM + 1 },
    { "stag",		15, MOB_FIRST_ANSUM + 2 },
    { "cougar",		20, MOB_FIRST_ANSUM + 3 },
    { "grizzly",	25, MOB_FIRST_ANSUM + 4 },
    { "treant",		30, MOB_FIRST_ANSUM + 5 },
    { "giant",		50, MOB_FIRST_ANSUM + 6 },
    { 0 }
};

void cast_ansum(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    struct char_data *mob;
    int vnum;
    char buffer[40];
    struct room_data* rp;
    
    if(!CountFollowers(ch, NULL))
	return;

    rp=real_roomp(ch->in_room);
    switch (rp->sector_type) {
    case SECT_FIELD:
    case SECT_FOREST:
    case SECT_HILLS:
    case SECT_MOUNTAIN:
	break;
    default:
	send_to_char ("You must be in the wilderness to summon your animals friends.\n\r",ch);
	return;
    }

    if(summon_check(ch))
	return;

    one_argument(arg, buffer);

    if(!(vnum = FindPoly(ansum_list, buffer, GET_MAX_LEVEL(ch))))
    {
	send_to_char("Could not find anything like that.\n\r", ch);
	return;
    }

    if(!(mob = make_mobile(vnum, VIRTUAL)))
    {
	log("bad mob vnum in ansum");
	return;
    }
   
    if (IS_SET(mob->mob_act, ACT_HUGE) && 
        IS_SET(real_roomp(ch->in_room)->room_flags, INDOORS)) {
        send_to_char("You attempt to summon a creature but this area is too small for it to fit!\n\r", ch);
        extract_char(mob);
        return;
    }
 
    spell_ansum(GET_MAX_LEVEL(ch), ch, type, mob, 0);
}

void cast_animate_dead(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_ANIMATE_DEAD,
             tar_ch, tar_obj, spell_animate_dead);
}

void cast_possession(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_POSSESSION,
             tar_ch, tar_obj, spell_possession);
}

void cast_conjure_elemental(byte level, struct char_data *ch, char *arg,
                           int type, struct char_data *tar_ch,
                           struct obj_data *tar_obj)
{
    char buffer[40];
    int mob, obj;
    struct obj_data *sac;
    struct char_data *el;

    one_argument(arg,buffer);

    if (!str_cmp(buffer, "fire")) {
      mob = FIRE_ELEMENTAL;
      obj = RED_STONE;
    } else if (!str_cmp(buffer, "water")) {
      mob = WATER_ELEMENTAL;
      obj = PALE_BLUE_STONE;
    } else if (!str_cmp(buffer, "air")) {
      mob = AIR_ELEMENTAL;
      obj = CLEAR_STONE;
    } else if (!str_cmp(buffer, "earth")) {
      mob = EARTH_ELEMENTAL;
      obj = GREY_STONE;
    } else {
      send_to_char("There are no elementals of that type available.\n\r", ch);
      return;
    }
    if (!ch->equipment[WEAR_OFFHAND]) {
      send_to_char("You must be holding the correct elemental stone.\n\r",ch);
      return;
    }

    sac = unequip_char(ch, WEAR_OFFHAND);
    if (sac) {
      obj_to_char(sac, ch);
      if (ObjVnum(sac) != obj) {
        send_to_char("You must have the correct elemental stone to do this.\n\r",ch);
        return;
      }

    if(summon_check(ch))
	return;

      el = make_mobile(mob, VIRTUAL);
      if (!el) {
        send_to_char("There are no elementals of that type available.\n\r",ch);
        return;
      }
    } else {
      send_to_char("You must be holding the correct elemental stone..\n\r",ch);
      return;
    }

    spell_conjure_elemental(level, ch, type, el, sac);
}

void cast_golem(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_GOLEM,
             tar_ch, tar_obj, spell_golem);
}

void cast_charm(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_CHARM,
             tar_ch, tar_obj, spell_charm);
}

void cast_shocking_grasp(byte level, struct char_data *ch, char *arg, int type,
                         struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_SHOCKING_GRASP,
             victim, tar_obj, spell_shocking_grasp);
}

void cast_electrocute(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ELECTROCUTE,
             victim, tar_obj, spell_electrocute);
}

void cast_electric_fire(byte level, struct char_data *ch, char *arg, int type,
                        struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ELECTRIC_FIRE,
                    victim, tar_obj, spell_electric_fire);
}

void cast_chain_electrocution(byte level, struct char_data *ch, char *arg,
                        int type,
                        struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_CHAIN_ELECTROCUTION,
                    victim, tar_obj, spell_chain_electrocution);
}

void cast_burning_hands(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_BURNING_HANDS,
                    victim, tar_obj, spell_burning_hands);
}

void cast_fire_wind(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_FIRE_WIND,
                    victim, tar_obj, spell_fire_wind);
}

void cast_flamestrike(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_FLAMESTRIKE,
                    victim, tar_obj, spell_flamestrike);
}

void cast_fireball(byte level, struct char_data *ch, char *arg, int type,
                   struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_FIREBALL,
                    victim, tar_obj, spell_fireball);
}

void cast_lava_storm(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_LAVA_STORM,
                    victim, tar_obj, spell_lava_storm);
}

void cast_chill_touch(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_CHILL_TOUCH,
                    victim, tar_obj, spell_chill_touch);
}

void cast_frost_cloud(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_FROST_CLOUD,
                    victim, tar_obj, spell_frost_cloud);
}

void cast_ice_storm(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ICE_STORM,
                    victim, tar_obj, spell_ice_storm);
}

void cast_harmful_touch(byte level, struct char_data *ch, char *arg, int type,
                        struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_HARMFUL_TOUCH,
                    victim, tar_obj, spell_harmful_touch);
}

void cast_decay(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_WITHER,
                    victim, tar_obj, spell_decay);
}

void cast_rupture(byte level, struct char_data *ch, char *arg, int type,
                  struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_RUPTURE,
                    victim, tar_obj, spell_rupture);
}

void cast_implode(byte level, struct char_data *ch, char *arg, int type,
                  struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_IMPLODE,
                    victim, tar_obj, spell_implode);
}

void cast_disintegrate(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_DISINTEGRATE,
                    victim, tar_obj, spell_disintegrate);
}

void cast_acid_blast(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ACID_BLAST,
                    victim, tar_obj, spell_acid_blast);
}

void cast_acid_rain(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ACID_RAIN,
                    victim, tar_obj, spell_acid_rain);
}

void cast_energy_drain(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ENERGY_DRAIN,
                    victim, tar_obj, spell_energy_drain);
}

void cast_vampyric_touch(byte level, struct char_data *ch, char *arg, int type,
                         struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_VAMPYRIC_TOUCH,
                    victim, tar_obj, spell_vampyric_touch);
}

void cast_poison(byte level, struct char_data *ch, char *arg, int type,
                 struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_POISON,
                    victim, tar_obj, spell_poison);
}

void cast_poison_gas(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_POISON_GAS,
                    victim, tar_obj, spell_poison_gas);
}

void cast_wind_storm(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_WIND_STORM,
                    victim, tar_obj, spell_wind_storm);
}

void cast_geyser(byte level, struct char_data *ch, char *arg, int type,
                 struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_GEYSER,
                    victim, tar_obj, spell_geyser);
}

void cast_earthquake(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_EARTHQUAKE,
                    victim, tar_obj, spell_earthquake);
}


void cast_call_lightning(byte level, struct char_data *ch, char *arg, int type,
                         struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_CALL_LIGHTNING,
                    victim, tar_obj, spell_call_lightning);
}


void cast_thorn(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_THORN,
                    victim, tar_obj, spell_thorn);
}

void cast_vine(byte level, struct char_data *ch, char *arg, int type,
               struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_VINE,
                    victim, tar_obj, spell_vine);
}

void cast_creep(byte level, struct char_data *ch, char *arg, int type,
                struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_CREEPING_DOOM,
                    victim, tar_obj, spell_creep);
}

void cast_control_weather(byte level,struct char_data *ch, char *arg, int type,
                          struct char_data *tar_ch, struct obj_data *tar_obj)
{
    char buffer[MAX_STRING_LENGTH];

    switch (type) {
    case SPELL_TYPE_SPELL:

        one_argument(arg,buffer);

        if (str_cmp("better",buffer) && str_cmp("worse",buffer))
        {
            send_to_char("Do you want it to get better or worse?\n\r",ch);
            return;
        }
        if (!OUTSIDE(ch)) {
            send_to_char("You need to be outside.\n\r",ch);
	    return;
        }

        if(!str_cmp("better",buffer)) {
            if (weather_info.sky == SKY_CLOUDLESS)
                return;
            if (weather_info.sky == SKY_CLOUDY) {
                send_to_outdoor("The clouds disappear.\n\r");
                weather_info.sky=SKY_CLOUDLESS;
            }
            if (weather_info.sky == SKY_RAINING) {
                if ((time_info.month>3)&&(time_info.month < 14))
                    send_to_outdoor("The rain has stopped.\n\r");
                else
                    send_to_outdoor("The snow has stopped. \n\r");
                weather_info.sky=SKY_CLOUDY;
            }
            if (weather_info.sky == SKY_LIGHTNING) {
                if ((time_info.month>3)&&(time_info.month<14))
                    send_to_outdoor("The lightning has gone, but it is still raining.\n\r");
                else
                    send_to_outdoor("The blizzard is over, but it is still snowing.\n\r");
                weather_info.sky=SKY_RAINING;
            }
            return;
        } else {
            if (weather_info.sky == SKY_CLOUDLESS) {
                send_to_outdoor("The sky is getting cloudy.\n\r");
                weather_info.sky=SKY_CLOUDY;
                return;
            }
            if (weather_info.sky == SKY_CLOUDY) {
                if ((time_info.month > 3) && (time_info.month < 14))
                    send_to_outdoor("It starts to rain.\n\r");
                else
                    send_to_outdoor("It starts to snow. \n\r");
                weather_info.sky=SKY_RAINING;
            }
            if (weather_info.sky == SKY_RAINING) {
                if ((time_info.month>3)&&(time_info.month < 14))
                    send_to_outdoor("You are caught in lightning storm.\n\r");
                else
                    send_to_outdoor("You are caught in a blizzard. \n\r");
                weather_info.sky=SKY_LIGHTNING;
            }
            if (weather_info.sky == SKY_LIGHTNING) {
                return;
            }

            return;
        }
        break;

    default:
        log("Serious screw-up in control weather!");
        break;
    }
}

void cast_fly_group(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_FLY_GROUP,
                    victim, tar_obj, spell_fly_group);
}

void cast_armor_group(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ARMOR_GROUP,
                    victim, tar_obj, spell_armor_group);
}

void cast_invis_group(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_INVIS_GROUP,
                    victim, tar_obj, spell_invis_group);
}

void cast_dinvis_group(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_DINVIS_GROUP,
                    victim, tar_obj, spell_dinvis_group);
}

void cast_true_seeing_group(byte level, struct char_data *ch, char *arg, int type,
                            struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_TRUE_SEEING_GROUP,
                    victim, tar_obj, spell_true_seeing_group);
}

void cast_cure_light_group(byte level, struct char_data *ch, char *arg,
                    int type,
                    struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_CURE_LIGHT_GROUP,
                    victim, tar_obj, spell_cure_light_group);
}

void cast_waterbreath_group(byte level, struct char_data *ch, char *arg,
                    int type,
                    struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_WATERBREATH_GROUP,
                    victim, tar_obj, spell_waterbreath_group);
}

void cast_recall_group(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_RECALL_GROUP,
                    victim, tar_obj, spell_recall_group);
}

void cast_fire_breath(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_FIRE_BREATH,
                    victim, tar_obj, spell_fire_breath);
}

void cast_frost_breath(byte level, struct char_data *ch, char *arg, int type,
                       struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_FROST_BREATH,
                    victim, tar_obj, spell_frost_breath);
}

void cast_acid_breath(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_ACID_BREATH,
                    victim, tar_obj, spell_acid_breath);
}

void cast_poison_gas_breath(byte level, struct char_data *ch, char *arg,
                      int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_POISON_GAS_BREATH,
                    victim, tar_obj, spell_poison_gas_breath);
}

void cast_lightning_breath(byte level, struct char_data *ch, char *arg,
                      int type,
                      struct char_data *victim, struct obj_data *tar_obj )
{
    do_spell(level, ch, type, SPELL_LIGHTNING_BREATH,
                    victim, tar_obj, spell_lightning_breath);
}

void cast_ward_fire(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
   do_spell(level, ch, type, SPELL_WARD_FIRE,
            tar_ch, tar_obj, spell_ward_fire);
}

void cast_ward_cold(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
   do_spell(level, ch, type, SPELL_WARD_COLD,
            tar_ch, tar_obj, spell_ward_cold);
}

void cast_ward_elec(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
   do_spell(level, ch, type, SPELL_WARD_ELEC,
            tar_ch, tar_obj, spell_ward_elec);
}

void cast_ward_energy(byte level, struct char_data *ch, char *arg, int type,
                      struct char_data *tar_ch, struct obj_data *tar_obj)
{
   do_spell(level, ch, type, SPELL_WARD_ENERGY,
            tar_ch, tar_obj, spell_ward_energy);
}

void cast_ward_acid(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
   do_spell(level, ch, type, SPELL_WARD_ACID,
            tar_ch, tar_obj, spell_ward_acid);
}

void cast_stone_fist(byte level, struct char_data *ch, char *arg, int type,
                     struct char_data *tar_ch, struct obj_data *tar_obj)
{
  do_spell(level, ch, type, SPELL_STONE_FIST,
           tar_ch, tar_obj, spell_stone_fist);
}

void cast_haste(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_HASTE, tar_ch, tar_obj, spell_haste);
}

void cast_slow(byte level, struct char_data *ch, char *arg, int type,
                    struct char_data *tar_ch, struct obj_data *tar_obj)
{
    do_spell(level, ch, type, SPELL_SLOW, tar_ch, tar_obj, spell_slow);
}

