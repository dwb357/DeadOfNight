/* ************************************************************************
*  file: act.obj2.c , Implementation of commands.         Part of DIKUMUD *
*  Usage : Commands mainly using objects.                                 *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: sedmonds $
*  $Date: 2003/04/05 17:09:31 $
*  $Revision: 1.86 $
************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cassert>
#include <cctype>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "interp.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "act.h"
#include "utility.h"
#include "constants.h"
#include "multiclass.h"
#include "spelltab.h"
#include "find.h"
#include "periodic.h"
#include "util_str.h"
#include "race.h"
#include "utils.h"
#include "magicutils.h"
#include "fight.h"
#include "util_num.h"

/* forward declarations */
bool remove_equip(char_data* ch, int index, int verbose);
bool wear_object(char_data* ch, obj_data* obj, int pos);


void name_from_drinkcon(obj_data *obj) {
    const char*	name = OBJ_NAME(obj);
    char*	ptr;

    if((ptr = strstr(name, drinknames[obj->value[2]])) != NULL) {
        char		buf[256];

        strncpy(buf, name, ptr - name);
        buf[ptr - name] = 0;

        ptr += strlen(drinknames[obj->value[2]]);
        while(isspace(*ptr))
            ptr++;

        strncat(buf, ptr,sizeof(buf));

        obj->name = buf;
    }
}



void name_to_drinkcon(obj_data *obj)
{
    sstring_t buf(drinknames[obj->value[2]]);

    buf += ' ';
    buf += OBJ_NAME(obj);

    obj->name = buf;
}



void do_drink(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    obj_data *temp;
    dword amount;


    only_argument(argument,buf);

    if(!(temp = get_obj_vis_accessible(ch,buf)))	{
        act("You can't find it!",false,ch,0,0,TO_CHAR);
        return;
    }

    if (temp->type_flag!=ITEM_DRINKCON)	{
        act("You can't drink from that!",false,ch,0,0,TO_CHAR);
        return;
    }

    if((GET_COND(ch,DRUNK)>15)&&(GET_COND(ch,THIRST)>0)) {
        /* The pig is drunk */
        act("You're just sloshed.", false, ch, 0, 0, TO_CHAR);
        act("$n looks really drunk.", true, ch, 0, 0, TO_ROOM);
        return;
    }

    if((GET_COND(ch,FULL)>20)&&(GET_COND(ch,THIRST)>0)) /* Stomach full */
    {
        act("Your stomach can't contain anymore!",false,ch,0,0,TO_CHAR);
        return;
    }

    if (temp->type_flag==ITEM_DRINKCON) {
        if (temp->value[1]>0)  /* Not empty */
        {
            act("$n drinks $T from $p.",
                true, ch, temp, (const void*) drinknames[temp->value[2]], TO_ROOM);
            print_ch(ch,"You drink the %s.\n\r", (const char*) drinknames[temp->value[2]]);

            if (drink_aff[temp->value[2]][DRUNK] > 0 )
                amount = (25-GET_COND(ch,THIRST))/
                         drink_aff[temp->value[2]][DRUNK];
            else
                amount = number(3,10);

            amount = min(amount,temp->value[1]);

            /* Subtract weight if not a never-emptying container */
            if (!IS_SET(temp->value[3],DRINK_PERM)) {
                weight_change_object(temp, -amount);
                temp->value[1]-= amount;
            }

            gain_condition(ch,DRUNK,(int)((int)drink_aff
                                          [temp->value[2]][DRUNK]*amount)/4
                          );

            if(GET_COND(ch, FULL) != -1 && !IsVampire(ch))
                gain_condition(ch,FULL,(int)((int)drink_aff
                                             [temp->value[2]][FULL]*amount)/4);

            if(GET_COND(ch, THIRST) != -1 && !IsVampire(ch))
                gain_condition(ch,THIRST,(int)((int)drink_aff
                                               [temp->value[2]][THIRST]*amount)
                               /4);

            if(GET_COND(ch,DRUNK)>10)
                send_to_char("You feel drunk.\n\r", ch);

            if(GET_COND(ch,THIRST)>20)
                send_to_char("You do not feel thirsty.\n\r", ch);

            if(GET_COND(ch,FULL)>20)
                send_to_char("You are full.\n\r", ch);

            /* The shit was poisoned ! */
            if(IS_SET(temp->value[3],DRINK_POISON) && !IS_AFFECTED(ch,AFF_POISON)) {
                act("Oops, it tasted rather strange ?!!?",false,ch,0,0,TO_CHAR);
                act("$n chokes and utters some strange sounds.",
                    true,ch,0,0,TO_ROOM);

                MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                           SPELL_POISON, amount * 3, 0,
                           APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
            }

            /* empty the container, and no longer poison. */
            if(!temp->value[1]) {  /* The last bit */
                name_from_drinkcon(temp);
                temp->value[2]=0;
                temp->value[3]=0;
            }

#ifdef PURGE_EMPTY_DRINKCON
            if (temp->value[1] < 1) {  /* its empty */
                if (temp->value[0] < 20) {
                    extract_obj(temp);  /* get rid of it */
                }
            }
#endif
            return;

        }
        act("It's empty already.",false,ch,0,0,TO_CHAR);

        return;

    }

}



void do_eat(COMMAND_ARGS) {
    unsigned int j;
    obj_data *temp;
    char buf[MAX_STRING_LENGTH];

    one_argument(argument,buf);

    if(!(temp = get_obj_in_list_vis(ch,buf,ch->carrying)))	{
        send_to_char("You can't find it!\n\r", ch);
        return;
    }

    if((temp->type_flag != ITEM_FOOD) &&
            (GET_TRUST(ch) < TRUST_DEMIGOD))	{
        send_to_char("Your stomach refuses to eat that!?!\n\r", ch);
        return;
    }

    if(GET_COND(ch,FULL)>20)	/* Stomach full */
    {
        send_to_char("You are too full to eat more!\n\r", ch);
        return;
    }

    act("$n eats $p.",true,ch,temp,0,TO_ROOM);
    act("You eat $p.",false,ch,temp,0,TO_CHAR);

    if(GET_COND(ch, FULL) != -1 && !IsVampire(ch))
        gain_condition(ch,FULL,temp->value[0]);

    if(GET_COND(ch,FULL)>20)
        send_to_char("You are full.\n\r", ch);

    for(j = 0 ; j < temp->affected.size() ; ++j)
        if (temp->affected[j].location == APPLY_EAT_SPELL) {
            spell_info *spell;

            if(!(spell = spell_by_number(temp->affected[j].modifier))) {
                print_log("Illegal EAT_SPELL: %ld on %s",
                          temp->affected[j].modifier, OBJ_NAME(temp).c_str());
            } else {
                /* hit 'em with the spell */
                spell->cast(6, ch, "", SPELL_TYPE_POTION, ch);
            }
        }


    if(temp->value[3] && !IS_IMMORTAL(ch)) {
        send_to_char("That tasted rather strange!\n\r", ch);
        act("$n coughs and utters some strange sounds.",
            false,ch,0,0,TO_ROOM);

        MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                   SPELL_POISON, temp->value[0] * 2, 0,
                   APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
    }

    extract_obj(temp);
}


void do_pour(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    obj_data *from_obj;
    obj_data *to_obj;
    int temp;

    argument_interpreter(argument, arg1, arg2);

    if(!*arg1)			/* No arguments */
    {
        send_to_char("What do you want to pour from?\n\r", ch);
        return;
    }

    if(!(from_obj = get_obj_in_list_vis(ch,arg1,ch->carrying)))	{
        send_to_char("You can't find it!\n\r", ch);
        return;
    }

    if(from_obj->type_flag!=ITEM_DRINKCON)	{
        send_to_char("You can't pour from that!\n\r", ch);
        return;
    }

    if(from_obj->value[1]==0)	{
        send_to_char("It's empty.\n\r", ch);
        return;
    }

    if(!*arg2)	{
        send_to_char("Where do you want it? Out or in what?\n\r", ch);
        return;
    }

    if(!str_cmp(arg2,"out")) {
        if (IS_SET(from_obj->value[3], DRINK_PERM)) {
            act("$n makes a small flood using $p.", true, ch,from_obj,0,TO_ROOM);
            act("You try to empty $p, but just make a big puddle.", false,ch,from_obj,0,TO_CHAR);
            return;
        }
        act("$n empties $p", true, ch,from_obj,0,TO_ROOM);
        act("You empty $p.", false, ch,from_obj,0,TO_CHAR);

        weight_change_object(from_obj, -from_obj->value[1]);

        from_obj->value[1]=0;
        from_obj->value[2]=0;
        from_obj->value[3]=0;

        return;
    }

    if(!(to_obj = get_obj_in_list_vis(ch,arg2,ch->carrying)))  {
        send_to_char("You can't find it!\n\r", ch);
        return;
    }

    if(to_obj->type_flag!=ITEM_DRINKCON)	{
        send_to_char("You can't pour anything into that.\n\r", ch);
        return;
    }

    if((to_obj->value[1]!=0)&&
            (to_obj->value[2]!=from_obj->value[2])) {
        send_to_char("There is already another liquid in it!\n\r", ch);
        return;
    }

    if(!(to_obj->value[1]<to_obj->value[0]))	{
        send_to_char("There is no room for more.\n\r", ch);
        return;
    }
   
    if (IS_SET(to_obj->value[3], DRINK_PERM)) {
        send_to_char("No way your going to fill that.\n\r", ch);
        return;
    }

    if(to_obj == from_obj) {
        send_to_char("You juggle it a bit.\n\r", ch);
        return;
    }

    print_ch(ch,"You pour the %s into the %s.\n\r",
             (const char*) drinknames[from_obj->value[2]],arg2);

    /* New alias */
    if (to_obj->value[1]==0) {
        name_from_drinkcon(to_obj);
        to_obj->value[2] = from_obj->value[2];
        name_to_drinkcon(to_obj);
    }

    /* First same type liq. */
    to_obj->value[2]=from_obj->value[2];

    /*
      the newer, improveder way of doing this...
      */
    if (IS_SET(from_obj->value[3], DRINK_PERM)) {
        weight_change_object(to_obj, to_obj->value[0] - to_obj->value[1]);
        to_obj->value[1]=to_obj->value[0];
    } else {
        temp = to_obj->value[0] - to_obj->value[1];
        temp = min(temp,from_obj->value[1]);
        weight_change_object(to_obj, temp);
        weight_change_object(from_obj, -temp);
        from_obj->value[1]-=temp;
        to_obj->value[1]+=temp;
    }

    if (IS_SET(from_obj->value[3], DRINK_POISON))
        SET_BIT(to_obj->value[3], DRINK_POISON);

    return;
}

void do_sip(COMMAND_ARGS) {
    char targ[MAX_STRING_LENGTH];
    obj_data *temp;

    one_argument(argument,targ);

    if(!(temp = get_obj_in_list_vis(ch,targ,ch->carrying))) {
        act("You can't find it!",false,ch,0,0,TO_CHAR);
        return;
    }

    if(temp->type_flag!=ITEM_DRINKCON) {
        act("You can't sip from that!",false,ch,0,0,TO_CHAR);
        return;
    }

    if(GET_COND(ch,DRUNK)>10) /* The pig is drunk ! */
    {
        act("You simply fail to reach your mouth!",false,ch,0,0,TO_CHAR);
        act("$n tries to sip, but fails!",true,ch,0,0,TO_ROOM);
        return;
    }

    if(!temp->value[1])  /* Empty */
    {
        act("But there is nothing in it?",false,ch,0,0,TO_CHAR);
        return;
    }

    act("$n sips from the $o",true,ch,temp,0,TO_ROOM);
    print_ch(ch,"It tastes like %s.\n\r", (const char*) drinknames[temp->value[2]]);

    gain_condition(ch,DRUNK,(int)(drink_aff[temp->value[2]][DRUNK]/4));

    if (GET_COND(ch,FULL) != -1)
        gain_condition(ch,FULL,(int)(drink_aff[temp->value[2]][FULL]/4));

    if (GET_COND(ch,THIRST) != -1)
        gain_condition(ch,THIRST,(int)(drink_aff[temp->value[2]][THIRST]/4));

    if(!IS_SET(temp->value[3],DRINK_PERM))
        weight_change_object(temp, -1);  /* Subtract one unit, unless permanent */

    if(GET_COND(ch,DRUNK)>10)
        act("You feel drunk.",false,ch,0,0,TO_CHAR);

    if(GET_COND(ch,THIRST)>20)
        act("You do not feel thirsty.",false,ch,0,0,TO_CHAR);

    if(GET_COND(ch,FULL)>20)
        act("You are full.",false,ch,0,0,TO_CHAR);

    if(IS_SET(temp->value[3],DRINK_POISON)
            && !IS_AFFECTED(ch,AFF_POISON)) /* The shit was poisoned ! */
    {
        act("But it also had a strange taste!",false,ch,0,0,TO_CHAR);

        MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                   SPELL_POISON, 3, 0,
                   APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
    }

    if(!IS_SET(temp->value[3],DRINK_PERM))
        temp->value[1]--;

    if(!temp->value[1])  /* The last bit */
    {
        name_from_drinkcon(temp);
        temp->value[2]=0;
        temp->value[3]=0;
    }

    return;

}


void do_taste(COMMAND_ARGS) {
    char targ[MAX_INPUT_LENGTH];
    obj_data *temp;

    one_argument(argument,targ);

    if(!(temp = get_obj_in_list_vis(ch,targ,ch->carrying))) {
        act("You can't find it!",false,ch,0,0,TO_CHAR);
        return;
    }

    if(temp->type_flag==ITEM_DRINKCON) {
        do_sip(ch, argument, cmd_fake);
        return;
    }

    if(!(temp->type_flag==ITEM_FOOD)) {
        act("Taste that?!? Your stomach refuses!",false,ch,0,0,TO_CHAR);
        return;
    }

    act("$n tastes the $o", false, ch, temp, 0, TO_ROOM);
    act("You taste the $o", false, ch, temp, 0, TO_CHAR);

    if (GET_COND(ch,FULL) != -1)
        gain_condition(ch,FULL,1);

    if(GET_COND(ch,FULL)>20)
        act("You are full.",false,ch,0,0,TO_CHAR);

    if(temp->value[3]&&!IS_AFFECTED(ch,AFF_POISON)) /* The shit was poisoned ! */
    {
        act("Oops, that did not taste good at all!",false,ch,0,0,TO_CHAR);

        MakeAffect(NULL, ch, SPELL_TYPE_POTION,
                   SPELL_POISON, 2, 0,
                   APPLY_NONE, 0, AFF_POISON, APPLY_LAST);
    }

    temp->value[0]--;

    if(!temp->value[0]) { /* Nothing left */
        act("There is nothing left now.",false,ch,0,0,TO_CHAR);
        extract_obj(temp);
    }

    return;

}



/* functions related to wear */

void perform_wear(char_data *ch, obj_data *obj_object,
                  int keyword) {
    switch(keyword) {
    case WEAR_FINGER_R:
    case WEAR_FINGER_L:
        act("$n wears $p on $s finger.", true, ch, obj_object,0,TO_ROOM);
        act("You wear $p on your finger.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_NECK_1:
    case WEAR_NECK_2:
        act("$n wears $p around $s neck.", true, ch, obj_object,0,TO_ROOM);
        act("You wear $p around your neck.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_BODY:
        act("$n wears $p on $s body.", true, ch, obj_object,0,TO_ROOM);
        act("You wear $p on your body.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_HEAD:
        act("$n wears $p on $s head.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p on your head.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_LEGS:
        act("$n wears $p on $s legs.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p on your legs.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_FEET:
        act("$n wears $p on $s feet.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p on your feet.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_HANDS:
        act("$n wears $p on $s hands.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p on your hands.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_ARMS:
        act("$n wears $p on $s arms.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p on your arms.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_ABOUT:
        act("$n wears $p about $s body.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p about your body.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_WAIST:
        act("$n wears $p about $s waist.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p about your waist.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_WRIST_R:
    case WEAR_WRIST_L:
        act("$n wears $p around $s wrist.",true, ch, obj_object,0,TO_ROOM);
        act("You wear $p about your wrist.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_ONHAND:
        if(IS_WEAPON(obj_object)) {
            act("$n wields $p.", true, ch, obj_object, 0, TO_ROOM);
            act("You wield $p.", true, ch, obj_object, 0, TO_CHAR);
        } else {
            act("$n holds $p.",true, ch, obj_object,0,TO_ROOM);
            act("You hold $p.", true, ch, obj_object, 0, TO_CHAR);
        }
        break;
    case WEAR_OFFHAND:
        if(IS_WEAPON(obj_object) &&
                !ch->skills.empty() && GET_SKILL(ch, SKILL_DUAL_WIELD)) {
            act("$n wields $p offhand.", true, ch, obj_object, 0, TO_ROOM);
            act("You wield $p offhand.", true, ch, obj_object, 0, TO_CHAR);
        } else {
            act("$n holds $p.",true, ch, obj_object,0,TO_ROOM);
            act("You hold $p.", true, ch, obj_object, 0, TO_CHAR);
        }
        break;
    case WEAR_BACK:
        act("$n wears $p on $s back.", true, ch, obj_object, 0, TO_ROOM);
        act("You wear $p on your back.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_EAR_R:
    case WEAR_EAR_L:
        act("$n wears $p in $s ear.", true, ch, obj_object, 0, TO_ROOM);
        act("You wear $p in your ear.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_EYES:
        act("$n wears $p over $s eyes.", true, ch, obj_object, 0, TO_ROOM);
        act("You wear $p over your eyes.", true, ch, obj_object, 0, TO_CHAR);
        break;
    case WEAR_HOVER:
        act("$n releases $p to float about $s head.",
            true, ch, obj_object, 0, TO_ROOM);
        act("You release $p to float about your head.",
            false, ch, obj_object, 0, TO_CHAR);
        break;
    }
}


bool IsRestricted(int Mask, int Class) {
    return !(((Mask & Class) ^ Class) & CLASS_MASK);
}

bool StrCanWield(obj_data* obj, char_data* ch, bool onhand) {
    int weight = GET_OBJ_WEIGHT(obj);

    if(!onhand && obj->type_flag == ITEM_WEAPON)
        weight *= 2;

    return weight <= str_app[GET_STR(ch)].wield_w;
}

void wear(char_data *ch, obj_data *obj_object, int keyword) {
    int BitMask;
    obj_data* tmp_obj;

    if (FindChar(obj_object->carried_by)!=ch) {
        print_log("Attempting to wear item not carried - bad!");
        return;
    }

    if((ObjVnum(obj_object) == 2278) && IS_AFFECTED(ch, AFF_CHARM)) {
        do_say(ch, "I've heard of these bedamned things", cmd_fake);
        bit_affect_from_char(ch, AFF_CHARM);
        if(ch->master)
            StartFight(ch, FindChar(ch->master), false, true);
        return;
    }

    if (!IS_IMMORTAL(ch) & IS_PC(ch)) {
        BitMask = GetItemClassRestrictions(obj_object);

        // ONLY_CLASS changes the meaning of the !CLASS flags.  If
        // ONLY_CLASS is given then the wearer must have only classes
        // specified by the !CLASS flags.
        if(IS_SET(obj_object->rest_flags, REST_ONLY_CLASS) ?
                ((BitMask & ch->clss) != ch->clss) :
                (IsRestricted(BitMask, ch->clss))) {
            send_to_char("You are forbidden to do that.\n\r", ch);
            return;
        }
    }

    // check alignment restrictions
    if((IS_SET(obj_object->rest_flags, REST_ANTI_EVIL) && IS_EVIL(ch)) ||
            (IS_SET(obj_object->rest_flags, REST_ANTI_NEUTRAL) && IS_NEUTRAL(ch)) ||
            (IS_SET(obj_object->rest_flags, REST_ANTI_GOOD) && IS_GOOD(ch))) {
        send_to_char("Your morality won't let you use that.\n\r", ch);
        return;
    }

    if (!IsHumanoid(ch) && !IS_IMMORTAL(ch)) {
        if (!HasHands(ch) && (keyword != WEAR_HOVER)) {
            send_to_char("You can't wear things!\n\r",ch);
            return;
        }
    }

    if((IS_SET(obj_object->rest_flags, REST_ANTI_MEN) &&
            ch->sex == SEX_MALE) ||
            (IS_SET(obj_object->rest_flags, REST_ANTI_WOMEN) &&
             ch->sex == SEX_FEMALE)) {
        send_to_char("That doesn't quite fit your form.\n\r", ch);
        return;
    }

    if(IsVampire(ch) &&
            (IS_SET(obj_object->rest_flags, REST_ANTI_EVIL) ||
             IS_SET(obj_object->extra_flags, ITEM_BLESS))) {
        send_to_char("That seems incredibly unwise.\n\r", ch);
        return;
    }

    if(!IsLevelOk(ch, obj_object, false))
        return;

    if (affected_by_spell(ch, SKILL_FORM) && shifter_form_test(keyword)) {
        send_to_char("You can't use that while your arms and hands are weapons.\n\r", ch);
        return;
    }

    if (affected_by_spell(ch, SKILL_PLATE) && shifter_plate_test(keyword)) {
        send_to_char("You can't use that while your skin is armor plating.\n\r", ch);
        return;
    }

    switch(keyword) {

    case WEAR_FINGER_R:
    case WEAR_FINGER_L:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_FINGER))
            send_to_char("You can't wear that on your finger.\n\r", ch);
        else if(!ch->equipment[keyword])
            wear_object(ch, obj_object, keyword);
        else if(keyword == WEAR_FINGER_R && !ch->equipment[WEAR_FINGER_L])
            wear_object(ch, obj_object, WEAR_FINGER_L);
        else
            send_to_char("You already wear something on both fingers.\n\r", ch);
        break;

    case WEAR_NECK_1:
    case WEAR_NECK_2:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_NECK))
            send_to_char("You can't wear that around your neck.\n\r", ch);
        else if(!ch->equipment[keyword])
            wear_object(ch, obj_object, keyword);
        else if(keyword == WEAR_NECK_1 && !ch->equipment[WEAR_NECK_2])
            wear_object(ch, obj_object, WEAR_NECK_2);
        else
            send_to_char("You can't wear any more around your neck.\n\r", ch);
        break;

    case WEAR_BODY:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_BODY))
            send_to_char("You can't wear that on your body.\n\r", ch);
        else if (ch->equipment[WEAR_BODY])
            send_to_char("You already wear something on your body.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_HEAD:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_HEAD))
            send_to_char("You can't wear that on your head.\n\r", ch);
        else if (ch->equipment[WEAR_HEAD])
            send_to_char("You already wear something on your head.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_LEGS:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_LEGS))
            send_to_char("You can't wear that on your legs.\n\r", ch);
        else if (ch->equipment[WEAR_LEGS])
            send_to_char("You already wear something on your legs.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_FEET:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_FEET))
            send_to_char("You can't wear that on your feet.\n\r", ch);
        else if (ch->equipment[WEAR_FEET])
            send_to_char("You already wear something on your feet.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_HANDS:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_HANDS))
            send_to_char("You can't wear that on your hands.\n\r", ch);
        else if (ch->equipment[WEAR_HANDS])
            send_to_char("You already wear something on your hands.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_ARMS:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_ARMS))
            send_to_char("You can't wear that on your arms.\n\r", ch);
        else if (ch->equipment[WEAR_ARMS])
            send_to_char("You already wear something on your arms.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_ABOUT:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_ABOUT))
            send_to_char("You can't wear that about your body.\n\r", ch);
        else if (ch->equipment[WEAR_ABOUT])
            send_to_char("You already wear something about your body.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_WAIST:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_WAIST))
            send_to_char("You can't wear that about your waist.\n\r", ch);
        else if (ch->equipment[WEAR_WAIST])
            send_to_char("You already wear something about your waist.\n\r",
                         ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_WRIST_R:
    case WEAR_WRIST_L:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_WRIST))
            send_to_char("You can't wear that around your wrist.\n\r", ch);
        else if(!ch->equipment[keyword])
            wear_object(ch, obj_object, keyword);
        else if(keyword == WEAR_WRIST_R && !ch->equipment[WEAR_WRIST_L])
            wear_object(ch, obj_object, WEAR_WRIST_L);
        else
            send_to_char("Lo it was decreed, only 2 wrists per person.\n\r",
                         ch);
        break;

    case WEAR_ONHAND:
        if(!CAN_WEAR(obj_object, ITEM_WEAR_ONHAND))
            send_to_char("You can't hold that.\n\r", ch);
        else if (ch->equipment[WEAR_ONHAND])
            send_to_char("You are already wielding something.\n\r", ch);
        else if(!StrCanWield(obj_object, ch, true))
            send_to_char("It is too heavy for you to use.\n\r",ch);
        else if(IS_SET(obj_object->extra_flags, ITEM_TWO_HANDED) &&
                (ch->equipment[WEAR_OFFHAND] != 0 ||
		 ch->equipment[WEAR_ONHAND] != 0))
            send_to_char("You must have both hands free to use this.\n\r", ch);
        else if ((tmp_obj=FindObject(ch->equipment[WEAR_OFFHAND])) &&
                 IS_SET(tmp_obj->extra_flags, ITEM_TWO_HANDED))
            send_to_char("You don't have a free hand.\n\r", ch);
        } else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_OFFHAND:
        if(!CAN_WEAR(obj_object, ITEM_WEAR_OFFHAND))
            send_to_char("You can't hold this.\n\r", ch);
        else if (ch->equipment[WEAR_OFFHAND])
            send_to_char("You are already holding something.\n\r", ch);
        else if ((tmp_obj=FindObject(ch->equipment[WEAR_ONHAND])) &&
                 IS_SET(tmp_obj->extra_flags, ITEM_TWO_HANDED))
            send_to_char("You don't have a free hand.\n\r", ch);
        else if(IS_SET(obj_object->extra_flags, ITEM_TWO_HANDED) &&
                (ch->equipment[WEAR_OFFHAND] != 0 ||
		 ch->equipment[WEAR_ONHAND] != 0))
            send_to_char("You don't have a free hand.\n\r", ch);
        else if(!StrCanWield(obj_object, ch, false))
            send_to_char("It is too heavy for you to use.\n\r",ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_BACK:
        if(!CAN_WEAR(obj_object, ITEM_WEAR_BACK))
            send_to_char("You can't wear that on your back.\n\r", ch);
        else if(ch->equipment[WEAR_BACK])
            send_to_char("You already wear something on your back.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_EAR_R:
    case WEAR_EAR_L:
        if (!CAN_WEAR(obj_object,ITEM_WEAR_EAR))
            send_to_char("You can't wear that on your ear.\n\r", ch);
        else if(!ch->equipment[keyword])
            wear_object(ch, obj_object, keyword);
        else if(keyword == WEAR_EAR_R && !ch->equipment[WEAR_EAR_L])
            wear_object(ch, obj_object, WEAR_EAR_L);
        else
            send_to_char("You can't wear any more on your ears.\n\r", ch);
        break;

    case WEAR_EYES:
        if(!CAN_WEAR(obj_object, ITEM_WEAR_EYE))
            send_to_char("You can't wear that over your eyes.\n\r", ch);
        else if(ch->equipment[WEAR_EYES])
            send_to_char("You already wear something over your eyes.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case WEAR_HOVER:
        if(!CAN_WEAR(obj_object, ITEM_WEAR_HOVER))
            send_to_char("It'd just fall to the ground.\n\r", ch);
        else if(ch->equipment[WEAR_HOVER])
            send_to_char("You already have something hovering.\n\r", ch);
        else
            wear_object(ch, obj_object, keyword);
        break;

    case -1:
        print_ch(ch,"Wear %s where?.\n\r", OBJ_SHORT(obj_object).c_str());
        break;

    case -2:
        print_ch(ch,"You can't wear %s.\n\r", OBJ_SHORT(obj_object).c_str());
        break;

    default:
        log("Unknown type called in wear.");
        break;
    }
}


void do_wear(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH];
    char arg2[MAX_INPUT_LENGTH];
    obj_data *obj_object;
    int keyword;

    static const char* keywords[] = {
	"",			// was light, unused now
	"finger", "finger",
	"neck", "neck",
	"body",
	"head",
	"legs",
	"feet",
	"hands",
	"arms",
	"back",
	"about",
	"waist",
	"wrist", "wrist",
	"onhand",
	"offhand",
	"",			// loaded, can't "wear" there though
	"ear", "ear",
	"eyes",
	"hover",
	"\n"
    };

    argument_interpreter(argument, arg1, arg2);
    if (!*arg1)
        send_to_char("Wear what?\n\r", ch);
    else if (!strcmp(arg1,"all")) {
        GAMEDATA backup = ch->Ident();
        OBJ_IN_GDLIST(obj_object2, ch->carrying) {
            keyword = -2;

            if (CAN_WEAR(obj_object2,ITEM_WEAR_FINGER))
                keyword = WEAR_FINGER_R;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_NECK))
                keyword = WEAR_NECK_1;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_WRIST))
                keyword = WEAR_WRIST_R;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_WAIST))
                keyword = WEAR_WAIST;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_ARMS))
                keyword = WEAR_ARMS;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_HANDS))
                keyword = WEAR_HANDS;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_FEET))
                keyword = WEAR_FEET;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_LEGS))
                keyword = WEAR_LEGS;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_ABOUT))
                keyword = WEAR_ABOUT;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_HEAD))
                keyword = WEAR_HEAD;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_BODY))
                keyword = WEAR_BODY;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_ONHAND))
                keyword = WEAR_ONHAND;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_OFFHAND))
                keyword = WEAR_OFFHAND;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_BACK))
                keyword = WEAR_BACK;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_EAR))
                keyword = WEAR_EAR_R;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_EYE))
                keyword = WEAR_EYES;
            if (CAN_WEAR(obj_object2,ITEM_WEAR_HOVER))
                keyword = WEAR_HOVER;

            if (keyword != -2) {
                print_ch(ch,"%s :", OBJ_SHORT(obj_object2).c_str());
                wear(ch, obj_object2, keyword);
                if (FindLiveChar(backup)==NULL) {
                    print_log("Someone died in the middle of wear all - eek!");
                    return;
                }
            }
        } END;
    } else if((obj_object = get_obj_in_list_vis(ch, arg1, ch->carrying)) == NULL) {
        print_ch(ch, "You do not seem to have the '%s'.\n\r",arg1);
    } else if (*arg2) {
        keyword = search_block(arg2, keywords, false);/* Partial Match */
        if (keyword == -1) {
            print_ch(ch, "%s is an unknown body location.\n\r", arg2);
        } else {
            print_ch(ch, "%s :", OBJ_SHORT(obj_object).c_str());
            wear(ch, obj_object, keyword);
        }
    } else {
        keyword = -2;
        if (CAN_WEAR(obj_object,ITEM_WEAR_FINGER))
            keyword = WEAR_FINGER_R;
        if (CAN_WEAR(obj_object,ITEM_WEAR_NECK))
            keyword = WEAR_NECK_1;
        if (CAN_WEAR(obj_object,ITEM_WEAR_WRIST))
            keyword = WEAR_WRIST_R;
        if (CAN_WEAR(obj_object,ITEM_WEAR_WAIST))
            keyword = WEAR_WAIST;
        if (CAN_WEAR(obj_object,ITEM_WEAR_ARMS))
            keyword = WEAR_ARMS;
        if (CAN_WEAR(obj_object,ITEM_WEAR_HANDS))
            keyword = WEAR_HANDS;
        if (CAN_WEAR(obj_object,ITEM_WEAR_FEET))
            keyword = WEAR_FEET;
        if (CAN_WEAR(obj_object,ITEM_WEAR_LEGS))
            keyword = WEAR_LEGS;
        if (CAN_WEAR(obj_object,ITEM_WEAR_ABOUT))
            keyword = WEAR_ABOUT;
        if (CAN_WEAR(obj_object,ITEM_WEAR_HEAD))
            keyword = WEAR_HEAD;
        if (CAN_WEAR(obj_object,ITEM_WEAR_BODY))
            keyword = WEAR_BODY;
        if (CAN_WEAR(obj_object,ITEM_WEAR_ONHAND))
            keyword = WEAR_ONHAND;
        if (CAN_WEAR(obj_object,ITEM_WEAR_OFFHAND))
            keyword = WEAR_OFFHAND;
        if (CAN_WEAR(obj_object,ITEM_WEAR_BACK))
            keyword = WEAR_BACK;
        if (CAN_WEAR(obj_object,ITEM_WEAR_EAR))
            keyword = WEAR_EAR_R;
        if (CAN_WEAR(obj_object,ITEM_WEAR_EYE))
            keyword = WEAR_EYES;
        if (CAN_WEAR(obj_object,ITEM_WEAR_HOVER))
            keyword = WEAR_HOVER;

        print_ch(ch,"%s :", OBJ_SHORT(obj_object).c_str());
        wear(ch, obj_object, keyword);
    }
    WAIT_STATE(ch, 12);
}


void do_wield(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH];
    obj_data *obj_object = 0;

    only_argument(argument, arg1);

    if (!*arg1 ||
            (obj_object = get_obj_in_list_vis(ch, arg1, ch->carrying)) == NULL)
        send_to_char("Wield what?\n\r", ch);
    else
        wear(ch, obj_object, WEAR_ONHAND);

    WAIT_STATE(ch, 12);
}

void do_quick_draw(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH];
    obj_data* obj;

    one_argument(argument, arg1);

    if(!*arg1) {
        send_to_char("Quick draw what?\n\r", ch);
    } else if((obj = get_obj_in_list_vis(ch, arg1, ch->carrying)) == NULL) {
        act("You don't seem to have the $T.",
            false, ch, NULL, arg1, TO_CHAR);
    } else if(obj->type_flag != ITEM_WEAPON &&
              obj->type_flag != ITEM_FIREWEAPON) {
        act("You can't wield $o.", false, ch, obj, NULL, TO_CHAR);
    } else if((number(1,101) > (GET_DEX(ch) *
                                GET_SKILL(ch, SKILL_QUICK_DRAW) /
                                MAX_STAT))) {
        remove_equip(ch, WEAR_ONHAND, true);
        send_to_char("You fumble the attempt to change weapons.\n\r", ch);
        act("$n fumbles an attempt to quickly change weapons.",
            true, ch, NULL, NULL, TO_ROOM);
        LearnFromMistake(ch, SKILL_QUICK_DRAW, false);
    } else {
        remove_equip(ch, WEAR_ONHAND, true);
        if(!ch->equipment[WEAR_ONHAND])
            wear(ch, obj, WEAR_ONHAND);
    }
}

void do_grab(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH];
    obj_data *obj_object;

    only_argument(argument, arg1);
    if (*arg1) {
        obj_object = get_obj_in_list(arg1, ch->carrying);
        if (obj_object) {
            wear(ch, obj_object, WEAR_OFFHAND);
            return;
        }
    }
    send_to_char("Hold what?\n\r", ch);
}


void do_remove(COMMAND_ARGS) {
    char arg1[MAX_INPUT_LENGTH],*T,*P;
    int j;

    one_argument(argument, arg1);

    if(!*arg1) {
        send_to_char("Remove what?\n\r", ch);
        return;
    }

    if (!strcmp(arg1,"all")) {
        for (j=1;j<MAX_WEAR;j++)
            if(ch->equipment[j])
                remove_equip(ch, j, false);
        act("$n stops using $s equipment.",true,ch,NULL,0,TO_ROOM);
    } else if (isdigit(arg1[0])) {
        T = arg1;

        while (isdigit(*T) && (*T != '\0')) {
            if((P = strchr(T, ',')) != 0) {
                *P++ = '\0';
            } else
                P = T + strlen(T);

            j = atoi(T);
            if(j<1 || j>=MAX_WEAR || !ch->equipment[j]) {
                print_ch(ch, "You aren't wearing %s\n\r", T);
            } else
                remove_equip(ch, j, true);

            T = P;
        }
    } else if(!get_object_in_equip_vis(ch, arg1, ch->equipment, &j)) {
        print_ch(ch, "You aren't wearing %s\n\r", arg1);
    } else {
        remove_equip(ch, j, true);
    }
}

bool remove_equip(char_data* ch, int index, int verbose) {
    obj_data* obj_object;
    obj_data* missile;

    missile = (index == WEAR_ONHAND) ? FindObject(ch->equipment[LOADED]) : 0;

    if(!(obj_object = FindObject(ch->equipment[index])))
        return false;

    if (IS_OBJ_STAT(obj_object,ITEM_NODROP) && !IS_IMMORTAL(ch)) {
        send_to_char("You can't let go of it, it must be CURSED!\n\r", ch);
        return false;
    }

    if(missile && IS_OBJ_STAT(missile, ITEM_NODROP) && !IS_IMMORTAL(ch)) {
        send_to_char("The missile is CURSED!  You can't let go of either.\n\r",
                     ch);
        return false;
    }

    if ((CAN_CARRY_N(ch) - (missile ? 1 : 0)) <= IS_CARRYING_N(ch)) {
        send_to_char("You can't carry that many items.\n\r", ch);
        return false;
    }

    obj_to_char(unequip_char(ch, index), ch);

    if(verbose) {
        act("You stop using $p.",false,ch,obj_object,0,TO_CHAR);
        act("$n stops using $p.",true,ch,obj_object,0,TO_ROOM);
    }

    if(missile)
        remove_equip(ch, LOADED, false);

    return true;
}

bool wear_object(char_data* ch, obj_data* obj, int pos) {
    if(ch->equipment[pos])
        return false;

    perform_wear(ch, obj, pos);

    obj_from_char(obj);

    equip_char(ch, obj, pos);

    return true;
}

void do_empty(COMMAND_ARGS) {
    char	buf[MAX_INPUT_LENGTH];
    obj_data*	container;

    only_argument(argument, buf);

    if(!(container = get_obj_vis_accessible(ch, buf))) {
        send_to_char("You can't find it anywhere.\n\r", ch);
    } else if(container->type_flag == ITEM_DRINKCON) {
        if (IS_SET(container->value[3], DRINK_PERM)) {
            act("$n makes a small flood using $p.", true, ch,container,0,TO_ROOM);
            act("You try to empty $p, but just make a big puddle.", false,ch,container,0,TO_CHAR);
            return;
        }
        act("$n empties $p", true, ch, container, 0, TO_ROOM);
        act("You empty $p.", false, ch, container, 0, TO_CHAR);

        weight_change_object(container, -container->value[1]);

        container->value[1] = 0;
        container->value[2] = 0;
        container->value[3] = 0;
    } else if(container->type_flag == ITEM_CONTAINER) {
        if (IS_SET(container->value[1], CONT_CLOSED)) {
            send_to_char("You can't empty that, its closed.\n\r", ch);
            return;
        }
                  
        act("$n empties $p", true, ch, container, 0, TO_ROOM);
        act("You empty $p.", false, ch, container, 0, TO_CHAR);

        while(!container->contains.empty()) {
            obj_data*	item = FindObject(container->contains.back());
            if (item) {
                obj_from_obj(item);
                obj_to_room(item, ch->in_room);
            } else {
                print_log("Bad stuff happening with container contents in do_empty");
                container->contains.pop_back();
            }
        }
/* autosave since objects go to ground */
	ch->set_modified();
    } else
        send_to_char("You can't figure out how to empty that.\n\r", ch);
}
