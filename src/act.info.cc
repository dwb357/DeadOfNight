/*************************************************************************
 *  file: act.informative.c , Implementation of commands.  Part of DIKUMUD *
 *  Usage : Informative commands.                                          *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
 ***************************************************************************/

#include "system.h"

#include <cstdio>
#include <cctype>
#ifdef HAVE_TIME_H
#include <time.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "handler.h"
#include "interp.h"
#include "db.h"
#include "spells.h"
#include "race.h"
#include "trap.h"
#include "utility.h"
#include "multiclass.h"
#include "act.h"
#include "constants.h"
#include "modify.h"
#include "skills.h"
#include "fight.h"
#include "cmdtab.h"
#include "spelltab.h"
#include "spell_util.h"
#include "util_str.h"
#include "find.h"
#include "sblock.h"
#include "hero.h"
#include "legend.h"
#include "track.h"
#include "recept.h"
#include "magicutils.h"
#include "utils.h"
#include <sys/time.h>
#include "weather.h"
#include "CGuild.h"
#include "util_num.h"

/* external functions we shouldn't have to declare... */
#ifdef __cplusplus
extern "C" {
#endif
    int strcasecmp(const char*, const char*);
#ifdef __cplusplus
}
#endif

/* intern functions */
void show_obj_to_char(obj_data *object, char_data *ch, int mode);


/* used for shapeshifter form skill */
int shifter_form_test(int position) {
    static int test[] =
        {
            WEAR_HANDS, WEAR_FINGER_R, WEAR_FINGER_L, WEAR_WRIST_R, WEAR_WRIST_L,
            WEAR_ONHAND, LOADED, WEAR_OFFHAND, -1
        };
    int i=0;

    while (test[i]>=0) {
        if (position==test[i])
            return (TRUE);
        i++;
    }

    return (FALSE);
}

int shifter_plate_test(int position) {
    static int test[] =
        {
            WEAR_BODY, WEAR_LEGS, WEAR_ARMS, -1
        };
    int i=0;

    while (test[i]>=0) {
        if (position==test[i])
            return (TRUE);
        i++;
    }

    return (FALSE);
}

void show_form(char_data *looker, char_data *lookee) {
    print_ch(looker, "[%2d] %s", WEAR_ONHAND, (const char*) where[WEAR_ONHAND]);
    switch(lookee->attack_type) {
    case TYPE_PIERCE:
        send_to_char("two huge formed lances\n\r", looker);
        break;
    case TYPE_WHIP:
        send_to_char("a pair of nasty barbed whips\n\r", looker);
        break;
    case TYPE_CLEAVE:
        send_to_char("two wicked looking battle axes\n\r", looker);
        break;
    case TYPE_SLASH:
        send_to_char("two slender formed blades\n\r", looker);
        break;
    case TYPE_CLAW:
        send_to_char("enormous razorsharp formed claws\n\r", looker);
        break;
    default:
        send_to_char("large formed hammers\n\r", looker);
        break;
    }
}

void show_equiped(char_data *looker, char_data *lookee) {
    int i, found;

    found=FALSE;
    for (i=1; i<MAX_WEAR; i++) {
        obj_data* item;
        if (i==WEAR_ONHAND && affected_by_spell(lookee, SKILL_FORM)) {
            found=TRUE;
            show_form(looker, lookee);
        } else if (shifter_plate_test(i) && affected_by_spell(lookee, SKILL_PLATE)) {
            found=TRUE;
            print_ch(looker, "[%2d] %sformed armor plating\n\r", i, (const char*) where[i]);
        } else if ((item=FindObject(lookee->equipment[i])) &&
                   ((lookee == looker) ||
                    (CAN_SEE_OBJ(looker, item)))) {
            found=TRUE;
            if (i==WEAR_OFFHAND) {
                if(item->type_flag == ITEM_WEAPON &&
                        !lookee->skills.empty() &&
                        lookee->skills[SKILL_DUAL_WIELD].learned > 0)
                    print_ch(looker, "[%2d] <wielded offhand>  ", i);
                else
                    print_ch(looker, "[%2d] <held offhand>     ", i);
            } else if(i == WEAR_ONHAND) {
                if(item->type_flag == ITEM_WEAPON)
                    print_ch(looker, "[%2d] <wielded>          ", i);
                else
                    print_ch(looker, "[%2d] <held onhand>      ", i);
            } else
                print_ch(looker, "[%2d] %s", i, (const char*) where[i]);

            if (CAN_SEE_OBJ(looker, item)) {
                show_obj_to_char(item, looker,1);
            } else
                send_to_char("Something\n\r",looker);
        }
    }
    if (!found)
        send_to_char("Nothing\n\r", looker);
}

obj_data *get_object_in_equip_vis(char_data *ch,
                                  const char *arg, GAMEDATA equipment[], int *j) {
    obj_data* item;
    for ((*j) = 1; (*j) < MAX_WEAR ; (*j)++)
        if ((item=FindObject(equipment[(*j)])))
            if (CAN_SEE_OBJ(ch,item))
                if (isname(arg, OBJ_NAME(item)))
                    return item;

    return (0);
}

sstring_t find_ex_description(char* word, const vector<extra_descr_data>& list) {
    vector<extra_descr_data>::const_iterator it;

    for(it = list.begin() ; it != list.end() ; ++it)
        if (isname(word, (*it).keyword))
            return (*it).description;

    return gEmptyString;
}


void show_obj_to_char(obj_data *object, char_data *ch, int mode) {
    string_block	sb;

    if ((mode == 0) && OBJ_DESC(object))
        sb.append(OBJ_DESC(object));
    else if (OBJ_SHORT(object) && ((mode == 1) || (mode == 2) ||
                                   (mode==3) || (mode == 4)))
        sb.append(OBJ_SHORT(object));
    else if (mode == 5) {
        if (object->type_flag == ITEM_NOTE) {
            if (OBJ_ACTION(object)) {
                sb.append("There is something written upon it:\n\r\n\r");
                sb.append(OBJ_ACTION(object));
            } else
                sb.append("It's blank.");
        } else if((object->type_flag != ITEM_DRINKCON))
            sb.append("You see nothing special..");
        else		/* ITEM_TYPE == ITEM_DRINKCON */
            sb.append("It looks like a drink container.");
    }

    sb.truncate("\n\r");

    if (mode != 3) {
        if (IS_OBJ_STAT(object,ITEM_INVISIBLE))
            sb.append(" (invisible)");

        if(IS_AFFECTED(ch, AFF_SENSE_AURA)) {
            if (IS_SET(object->rest_flags, REST_ANTI_GOOD))
                sb.append(" (dark aura)");
            if (IS_SET(object->rest_flags, REST_ANTI_EVIL))
                sb.append(" (light aura)");
            if (IS_OBJ_STAT(object,ITEM_MAGIC))
                sb.append(" (blue aura)");
        }

        if (IS_OBJ_STAT(object,ITEM_GLOW))
            sb.append(" (glowing)");

        if (IS_OBJ_STAT(object,ITEM_HUM))
            sb.append(" (humming)");

        if (object->type_flag == ITEM_ARMOR) {
            if (object->value[0] < (object->value[1] / 4))
                sb.append( " (falling apart)");
            else if (object->value[0] < (object->value[1] / 3))
                sb.append( " (repair needed)");
            else if (object->value[0] < (object->value[1] / 2))
                sb.append( " (fair condition)");
            else if  (object->value[0] < object->value[1])
                sb.append( " (good condition)");
            else
                sb.append( " (excellent condition)");
        }
        // Weapon Damage status - Smith
        else if ((object->type_flag == ITEM_WEAPON) &&
                 (!IS_SET(object->extra_flags, ITEM_PLAYER_MADE)) ) {
            int rl = object->item_number;
            // assume its already loaded, if not assume we dont want to
            // know - Smith
            if((rl >=0) && (rl < (int) obj_index.size()) &&
                    obj_index[rl].proto) {
                int oldvalue = obj_index[rl].proto->value[2];
                if (object->value[2] < (oldvalue / 4))
                    sb.append( " (falling apart)");
                else if (object->value[2] < (oldvalue / 3))
                    sb.append( " (repair needed)");
                else if (object->value[2] < (oldvalue / 2))
                    sb.append( " (fair condition)");
                else if  (object->value[2] < oldvalue)
                    sb.append( " (good condition)");
                else
                    sb.append( " (excellent condition)");
            }
        } else if (object->type_flag == ITEM_INSTRUMENT) {
            if (object->value[1] < (object->value[2] / 4))
                sb.append( " (about to fall apart)");
            else if (object->value[1] < (object->value[2] / 3))
                sb.append( " (in need of tuning)");
            else if (object->value[1] < (object->value[2] / 2))
                sb.append( " (tuned)");
            else if  (object->value[1] < object->value[2])
                sb.append( " (well tuned)");
            else
                sb.append( " (excellent condition)");
        }
    }

    sb.append( "\n\r");
    sb.page_string(ch);
}

void show_mult_obj_to_char(obj_data *object, char_data *ch,
                           int mode, int num) {
    string_block	sb;

    if ((mode == 0) && OBJ_DESC(object))
        sb.append(OBJ_DESC(object));
    else if (OBJ_SHORT(object) && ((mode == 1) || (mode == 2) ||
                                   (mode==3) || (mode == 4)))
        sb.append(OBJ_SHORT(object));
    else if (mode == 5) {
        if (object->type_flag == ITEM_NOTE) {
            if (OBJ_ACTION(object)) {
                sb.append( "There is something written upon it:\n\r\n\r");
                sb.append( OBJ_ACTION(object));
                sb.page_string(ch);
                sb.empty();
            }  else
                act("It's blank.", FALSE, ch,0,0,TO_CHAR);
            return;
        } else if((object->type_flag != ITEM_DRINKCON)) {
            sb.append("You see nothing special..");
        }  else  {		/* ITEM_TYPE == ITEM_DRINKCON */
            sb.append( "It looks like a drink container.");
        }
    }

    sb.truncate("\n\r");

    if (mode != 3) {
        if (IS_OBJ_STAT(object,ITEM_INVISIBLE))
            sb.append(" (invisible)");
        if(IS_AFFECTED(ch, AFF_SENSE_AURA)) {
            if (IS_SET(object->rest_flags, REST_ANTI_GOOD))
                sb.append(" (dark aura)");
            if (IS_SET(object->rest_flags, REST_ANTI_EVIL))
                sb.append(" (light aura)");
            if (IS_OBJ_STAT(object,ITEM_MAGIC))
                sb.append(" (blue aura)");
        }
        if (IS_OBJ_STAT(object,ITEM_GLOW))
            sb.append(" (glowing)");
        if (IS_OBJ_STAT(object,ITEM_HUM))
            sb.append(" (humming)");
    }

    if (num>1)
        sb.printf("[%d]", num);

    sb.append("\n\r");
    sb.page_string(ch);
}

void list_obj_in_room(GDLIST& list, char_data *ch) {
    obj_data  *cond_ptr[50];
    int Inventory_Num = 1, num;
    int k, cond_top, cond_tot[50], found=FALSE;

    cond_top = 0;

    OBJ_IN_GDLIST(i, list)
    if (CAN_SEE_OBJ(ch, i)) {
        if (cond_top< 50) {
            found = FALSE;
            for (k=0;(k<cond_top&& !found);k++) {
                if (cond_top>0) {
                    if ((i->item_number == cond_ptr[k]->item_number) &&
                            (OBJ_DESC(i) && OBJ_DESC(cond_ptr[k]) &&
                             !strcmp(OBJ_DESC(i),OBJ_DESC(cond_ptr[k])))) {
                        cond_tot[k] += 1;
                        found=TRUE;
                    }
                }
            }
            if (!found) {
                cond_ptr[cond_top] = i;
                cond_tot[cond_top] = 1;
                cond_top+=1;
            }
        } else {
            if ((ITEM_TYPE(i) == ITEM_TRAP) || (GET_TRAP_CHARGES(i) > 0)) {
                num = number(1,100);
                if (!ch->skills.empty() && num < ch->skills[SKILL_SEARCH].learned/10)
                    show_obj_to_char(i,ch,0);
            } else {
                show_obj_to_char(i,ch,0);
            }
        }
    }
    END;

    if (cond_top) {
        for (k=0; k<cond_top; k++) {
            if ((ITEM_TYPE(cond_ptr[k]) == ITEM_TRAP) &&
                    (GET_TRAP_CHARGES(cond_ptr[k]) > 0)) {
                num = number(1,100);
                if (!ch->skills.empty() && num < ch->skills[SKILL_SEARCH].learned/10)
                    if (cond_tot[k] > 1) {
                        print_ch(ch, "[%2d] ",Inventory_Num++);
                        show_mult_obj_to_char(cond_ptr[k],ch,0,cond_tot[k]);
                    } else {
                        show_obj_to_char(cond_ptr[k],ch,0);
                    }
            } else {
                if (cond_tot[k] > 1) {
                    print_ch(ch, "[%2d] ",Inventory_Num++);
                    show_mult_obj_to_char(cond_ptr[k],ch,0,cond_tot[k]);
                } else {
                    show_obj_to_char(cond_ptr[k],ch,0);
                }
            }
        }
    }
}

void list_obj_in_heap(GDLIST& list, char_data *ch) {
    obj_data *cond_ptr[50];
    int k, cond_top, cond_tot[50], found=FALSE;
    int Num_Inventory = 1;
    cond_top = 0;
    OBJ_IN_GDLIST(i, list)
    if (CAN_SEE_OBJ(ch, i)) {
        if (cond_top< 50) {
            found = FALSE;
            for (k=0;(k<cond_top&& !found);k++) {
                if (cond_top>0) {
                    if ((i->item_number == cond_ptr[k]->item_number) &&
                            (OBJ_SHORT(i) && OBJ_SHORT(cond_ptr[k]) &&
                             (!strcmp(OBJ_SHORT(i),OBJ_SHORT(cond_ptr[k]))))) {
                        cond_tot[k] += 1;
                        found=TRUE;
                    }
                }
            }
            if (!found) {
                cond_ptr[cond_top] = i;
                cond_tot[cond_top] = 1;
                cond_top+=1;
            }
        } else {
            show_obj_to_char(i,ch,2);
        }
    }
    END;

    if (cond_top) {
        for (k=0; k<cond_top; k++) {
            print_ch(ch, "[%2d] ",Num_Inventory++);
            if (cond_tot[k] > 1) {
                Num_Inventory += cond_tot[k] - 1;
                show_mult_obj_to_char(cond_ptr[k],ch,2,cond_tot[k]);
            } else {
                show_obj_to_char(cond_ptr[k],ch,2);
            }
        }
    } else
        send_to_char("Nothing\n\r", ch);
}
void show_char_to_char(char_data *i,
                       char_data *ch,
                       int mode,
                       int num) {
    char buffer[MAX_STRING_LENGTH], buf[80];
    int found = FALSE, percent;

    if (mode == 0) {
        if(!CAN_SEE(ch, i)) {
            if(IS_AFFECTED(ch, AFF_SENSE_LIFE) && !GET_INVIS_LEV(i)) {
                if(num > 1)
                    send_to_char("You sense hidden life forms.\n\r", ch);
                else
                    send_to_char("You sense a hidden life form.\n\r", ch);
            }
            return;
        }

        if(!PERL(i) || GET_POS(i) != i->default_pos) {
            if (!IS_NPC(i)) {
                strncpy(buffer, GET_NAME(i), sizeof(buffer));
                strncat(buffer, " ", sizeof(buffer));
                if (GET_TITLE(i)) /* strcat barfs on NULL */
                    strncat(buffer, GET_TITLE(i), sizeof(buffer));
            } else {
                strncpy(buffer, GET_NAME(i),sizeof(buffer));
                *buffer = toupper(*buffer);
            }

            switch(GET_POS(i)) {
            case POSITION_STUNNED:
                strncat(buffer," is lying here, stunned.",sizeof(buffer));
                break;
            case POSITION_INCAP:
                strncat(buffer," is lying here, incapacitated.",sizeof(buffer));
                break;
            case POSITION_MORTALLYW:
                strncat(buffer," is lying here, mortally wounded.",sizeof(buffer));
                break;
            case POSITION_DEAD:
                strncat(buffer," is lying here, almost dead.",sizeof(buffer));
                break;
            case POSITION_STANDING:
                if(IS_AFFECTED(i, AFF_FLYING))
                    strncat(buffer," is hovering here.",sizeof(buffer));
                else
                    strncat(buffer," is standing here.",sizeof(buffer));
                break;
            case POSITION_SITTING:
                if(IS_AFFECTED(i, AFF_FLYING))
                    strncat(buffer," is hovering here in an invisible chair.",sizeof(buffer));
                else
                    strncat(buffer," is sitting here.",sizeof(buffer));
                break;
            case POSITION_RESTING:
                if(IS_AFFECTED(i, AFF_FLYING))
                    strncat(buffer," is hovering here, resting.",sizeof(buffer));
                else
                    strncat(buffer," is resting here.",sizeof(buffer));
                break;
            case POSITION_SLEEPING:
                if(IS_AFFECTED(i, AFF_FLYING))
                    strncat(buffer," is hovering here, sleeping.",sizeof(buffer));
                else
                    strncat(buffer," is sleeping here.",sizeof(buffer));
                break;
            default:
                strncat(buffer," is floating here.",sizeof(buffer));
                break;
            }

            if (num > 1) {
                char	tmp[32];

                snprintf(tmp, sizeof(tmp), " [%d]", num);
                strncat(buffer, tmp,sizeof(buffer));
            }
        } else {			/* npc with long */
            char*	ptr;

            strncpy(buffer, i->long_descr,sizeof(buffer));

            for(ptr = buffer + strlen(buffer) - 1 ; ptr > buffer ; --ptr)
                if(*ptr != '\r' && *ptr != '\n' && *ptr != ' ')
                    break;
            *++ptr = 0;

            if(num > 1)
                snprintf(ptr,sizeof(buffer)-(ptr-buffer), " [%d]", num);
        }

        if(IS_AFFECTED(ch, AFF_SENSE_AURA)) {
            if(IS_EVIL(i))
                strncat(buffer," (dark aura)",sizeof(buffer));
            else if(IS_GOOD(i))
                strncat(buffer," (light aura)",sizeof(buffer));
        }
        if ( IS_AFFECTED(i,AFF_INVISIBLE))
            strncat(buffer," (invisible)",sizeof(buffer));
        if ( IS_SET(i->mob_act, ACT_POLYSELF))
            strncat(buffer," (polymorphed)",sizeof(buffer));
        if ((!(i->desc)) && (!IS_NPC(i)))
            strncat(buffer," (linkdead)",sizeof(buffer));
        if ( IS_AFFECTED(i,AFF_HIDE))
            strncat(buffer," (hidden)",sizeof(buffer));
        if ( IS_AFFECTED(i,AFF_CHARM))
            strncat(buffer," (charmed)",sizeof(buffer));
        if ( i->invis_level > 0 && IS_IMMORTAL(ch)) {
            snprintf(buf, sizeof(buf), " (I: %d)", i->invis_level);
            strncat(buffer, buf,sizeof(buffer));
        }
        if(IS_AFK(i))
            strncat(buffer, " (AFK)",sizeof(buffer));
        if(IS_WRITING(i))
            strncat(buffer, " (WRITING)",sizeof(buffer));
        strncat(buffer, "\n\r",sizeof(buffer));
        send_to_char(buffer, ch);

        if (IS_SET(i->mob_act, ACT_IT))
            act("$n is IT!", FALSE, i, 0, ch, TO_VICT);
        if (IS_AFFECTED(i,AFF_SANCTUARY))
            act("     $n glows with a bright light.",
                FALSE, i, 0, ch, TO_VICT);
        if (affected_by_spell(i, SPELL_FIRESHIELD) ||
                IS_AFFECTED(i,AFF_FIRESHIELD))
            act("     $n is shrouded in flame.", FALSE, i, 0, ch, TO_VICT);
        if (IS_AFFECTED(i, AFF_ILLUSION))
            act("     $n flickers in and out of existence.",
                FALSE,i,0,ch,TO_VICT);
        if (affected_by_spell(i, SPELL_WEB))
            act("     $n is struggling in a mass of sticky webbing!",
                FALSE,i,0,ch,TO_VICT);

    } else if (mode == 1)		/* Show a character to another */
    {
        if(!CAN_SEE(ch, i)) {
            send_to_char("You do not see that here.\n\r", ch);
            return;
        }

        if (i->description)
            send_to_char(i->description, ch);
        else {
            act("You see nothing special about $m.", FALSE, i, 0, ch, TO_VICT);
        }

        char_data* tmp;
        if ((tmp = FindChar(MOUNTED(i)))) {
            snprintf(buffer,sizeof(buffer),
                     "$n is mounted on %s.", PERS(tmp, ch));
            act(buffer, FALSE, i, 0, ch, TO_VICT);
        }
        if ((tmp = FindChar(RIDDEN(i)))) {
            snprintf(buffer,sizeof(buffer),
                     "$n is ridden by %s.", PERS(tmp, ch));
            act(buffer, FALSE, i, 0, ch, TO_VICT);
        }


        if (GET_MAX_HIT(i) > 0)
            percent = (100*GET_HIT(i))/GET_MAX_HIT(i);
        else
            percent = -1;	/* How could MAX_HIT be < 1?? */

        strncpy(buffer, PERS(i, ch),sizeof(buffer));

        if (percent >= 100)
            strncat(buffer, " is in top form.\n\r",sizeof(buffer));
        else if (percent >= 75)
            strncat(buffer, " is barely scratched.\n\r",sizeof(buffer));
        else if (percent >= 50)
            strncat(buffer, " is weakening.\n\r",sizeof(buffer));
        else if (percent >= 40)
            strncat(buffer, " is wounded.\n\r",sizeof(buffer));
        else if (percent >= 30)
            strncat(buffer, " looks seriously injured.\n\r",sizeof(buffer));
        else if (percent >= 25)
            strncat(buffer, " looks very bad.\n\r",sizeof(buffer));
        else if (percent >= 0)
            strncat(buffer, " is in awful condition.\n\r",sizeof(buffer));
        else
            strncat(buffer, " is about to be welcomed to DIKU!!\n\r",sizeof(buffer));

        send_to_char(buffer, ch);

        if(i == ch)
            send_to_char("You are using:\n\r", ch);
        else
            act("$n is using:", FALSE, i, 0, ch, TO_VICT);
        show_equiped(ch, i);
        if (IS_IMMORTAL(ch)) {
            send_to_char("Inventory:\n\r",ch);
            // Nicer inventory viewing for Imms - Smith
            list_obj_in_heap(i->carrying,ch);
        } else if (can_do(ch, SKILL_STEAL, true) && (ch != i)) {
            found = FALSE;
            send_to_char
            ("\n\rYou attempt to peek at the inventory:\n\r", ch);
            OBJ_IN_GDLIST(obj, i->carrying)
            if (CAN_SEE_OBJ(ch, obj) &&
                    (number(0,GET_MAX_LEVEL(i)) < GET_MAX_LEVEL(ch))) {
                show_obj_to_char(obj, ch, 1);
                found = TRUE;
            }
            END;

            if (!found)
                send_to_char("You can't see anything.\n\r", ch);
        }
    } else if (mode == 2) {

        /* Lists inventory */
        act("$n is carrying:", FALSE, i, 0, ch, TO_VICT);
        list_obj_in_heap(i->carrying,ch);
    }
}


void list_char_in_room(GDLIST& list, char_data *ch) {
    char_data *cond_ptr[50];
    int k, cond_top, cond_tot[50], found=FALSE;

    cond_top = 0;

    CHAR_IN_GDLIST(i, list)
    if (ch!=i && !RIDDEN(i) &&
            (CAN_SEE(ch, i) ||
             (IS_AFFECTED(i, AFF_HIDE) && IS_AFFECTED(ch, AFF_SENSE_LIFE)))) {
        if ((cond_top< 50) && !MOUNTED(i) && !IS_PC(i)) {
            found = FALSE;
            for (k=0;(k<cond_top&& !found);k++) {
                if (i->nr == cond_ptr[k]->nr &&
                        (GET_POS(i) == GET_POS(cond_ptr[k])) &&
                        (i->affected_by==cond_ptr[k]->affected_by) &&
                        (i->fighting == cond_ptr[k]->fighting) &&
                        !strcmp(GET_NAME(i), GET_NAME(cond_ptr[k]))) {
                    cond_tot[k] += 1;
                    found=TRUE;
                }
            }
            if (!found) {
                cond_ptr[cond_top] = i;
                cond_tot[cond_top] = 1;
                cond_top+=1;
            }
        } else {
            show_char_to_char(i,ch,0,1);
        }
    }
    END;

    if (cond_top) {
        for (k=0; k<cond_top; k++) {
            if (cond_tot[k] > 1) {
                show_char_to_char(cond_ptr[k],ch,0,cond_tot[k]);
            } else {
                show_char_to_char(cond_ptr[k],ch,0,1);
            }
        }
    }
}


void list_char_to_char(char_list& list, char_data *ch, int) {
    char_data *i;

    CHAR_IN_LIST(i, list)
    if(ch != i)
        show_char_to_char(i, ch, 0, 1);
    END;
}




int can_see_linear(char_data *ch, char_data *targ, int *rng, int *dr) {
    int i, rm, max_range = 6, range = 0;

    for (i=0;i<6;i++) {
        rm = ch->in_room;
        range = 0;
        while (range<max_range) {
            range++;
            if (clearpath(ch, rm,i)) {
                rm = real_roomp(rm)->dir_option[i]->to_room;
                CHAR_IN_GDLIST(spud, real_roomp(rm)->people)
                if ((spud==targ)&&(CAN_SEE(ch,spud))) {
                    *rng = range;
                    *dr = i;
                    return i;
                }
                END;
            }
        }
    }
    return -1;
}

char_data *get_char_linear(char_data *ch, const char *arg,
                           int *rf, int *df)
/* Returns direction if can see, -1 if not */ {
    int i, rm, max_range = 6, range = 0, n, n_sofar = 0;

    if (!(n = get_number(&arg)))
        return NULL;

    /* This routine counts folks in your room */
    rm = ch->in_room;
    i = 0;
    range = 0;
    CHAR_IN_GDLIST(spud, real_roomp(rm)->people)
    if ((isname(arg, GET_IDENT(spud)))&&(CAN_SEE(ch,spud))) {
        n_sofar++;
        if (n_sofar==n) {
            *rf = range;
            *df = i;
            return spud;
        }
    }
    END;

    for (i=0;i<6;i++) {
        rm = ch->in_room;
        range = 0;
        while (range<max_range) {
            range++;
            if (clearpath(ch, rm,i)) {
                rm = real_roomp(rm)->dir_option[i]->to_room;
                CHAR_IN_GDLIST(spud, real_roomp(rm)->people)
                if ((isname(arg, GET_IDENT(spud)))&&(CAN_SEE(ch,spud))) {
                    n_sofar++;
                    if (n_sofar==n) {
                        *rf = range;
                        *df = i;
                        return spud;
                    }
                }
                END;
            } else {
                range = max_range+1;
            }
        }
    }
    return NULL;
}

void do_scan(COMMAND_ARGS) {
booted=false;
    static sstring_t rng_desc[] = {
                           "right here",
                           "immediately",
                           "nearby",
                           "a ways",
                           "a ways",
                           "far",
                           "far",
                           "very far",
                           "over yonder"};
booted=true;

    char arg1[MAX_STRING_LENGTH], arg2[MAX_STRING_LENGTH];
    int sd, smin, smax, swt, i, max_range = 6, range, rm, nfnd;

    argument_interpreter(argument,arg1,arg2);
    sd = search_block(arg1, dirs, FALSE);
    if (sd==-1) {
        smin = 0;
        smax = 5;
        swt = 3;
        act("$n peers intently all around.", FALSE, ch, 0, 0, TO_ROOM);
        send_to_char("You peer intently all around, and see :\n\r", ch);
    } else {
        smin = sd;
        smax = sd;
        swt = 1;
        act("$n peers intently $T.",
            FALSE, ch, 0, (const void*) dir_desc[sd], TO_ROOM);
        print_ch(ch, "You peer intently %s, and see :\n\r", (const char*) dir_desc[sd]);
    }

    nfnd = 0;
    /* Check in room first */
    CHAR_IN_GDLIST(spud, real_roomp(ch->in_room)->people)
    if (spud!=ch && CAN_SEE(ch, spud)) {
        print_ch(ch, "%30s : right here\n\r", GET_NAME(spud));
        nfnd++;
    }
    END;

    for (i=smin;i<=smax;i++) {
        rm = ch->in_room;
        range = 0;
        while (range<max_range) {
            range++;
            if (clearpath(ch, rm,i)) {
                rm = real_roomp(rm)->dir_option[i]->to_room;
                CHAR_IN_GDLIST(spud, real_roomp(rm)->people)
                if (spud!=ch && CAN_SEE(ch, spud)) {
                    print_ch(ch,"%30s : %s %s\n\r",
                             GET_NAME(spud), (const char*) rng_desc[range], (const char*) dir_desc[i]);
                    nfnd++;
                }
                END;
            } else {
                range = max_range + 1;
            }
        }
    }
    if (nfnd==0)
        send_to_char("Absolutely no-one anywhere\n\r",ch);
    WAIT_STATE(ch,swt);
}

void do_farlook(COMMAND_ARGS) {
    char_data *targ;
    char arg1[MAX_STRING_LENGTH];
booted=false;
    static sstring_t rng_desc[] = {
                           "Immediately",
                           "Immediately",
                           "Nearby",
                           "A ways",
                           "A ways",
                           "Far",
                           "Far",
                           "Very far",
                           "Farther then a breadbox"};
booted=true;

    int rng, dr;

    only_argument(argument,arg1);
    if (!(*arg1)) {
        send_to_char("Who is it you wish to look for?\n\r", ch);
        return;
    }
    targ = get_char_linear(ch,arg1,&rng,&dr);
    if (!targ)
        send_to_char("You peer around, but can't find anyone of that description.\n\r",ch);
    else if(rng == 0)
        print_ch(ch, "%s is here in the room with you.\n\r",
                 GET_NAME(targ));
    else
        print_ch(ch, "%s %s, you spot %s.\n\r",
                 (const char*) rng_desc[rng], (const char*)dir_desc[dr],GET_NAME(targ));
}

void do_look(COMMAND_ARGS) {
    char arg1[MAX_STRING_LENGTH];
    char arg2[MAX_STRING_LENGTH];
    char buf[256];
    int keyword_no;
    int j, bits, temp;
    room_data *rp;
    obj_data *tmp_object, *found_object;
    char_data *tmp_char;
    room_direction_data	*exitdata;
    sstring_t desc;

    if (!ch->desc)
        return;

    rp = real_roomp(ch->in_room);

    if (GET_POS(ch) < POSITION_SLEEPING)
        send_to_char("You can't see anything but stars!\n\r", ch);
    else if (GET_POS(ch) == POSITION_SLEEPING)
        send_to_char("You can't see anything, you're sleeping!\n\r", ch);
    else if ( IS_AFFECTED(ch, AFF_BLIND) )
        send_to_char("You can't see a damn thing, you're blinded!\n\r", ch);
    else if (IS_DARK(ch->in_room) && !IS_IMMORTAL(ch) &&
             !IS_AFFECTED(ch, AFF_GREAT_SIGHT)
             && !IS_AFFECTED(ch, AFF_TRUE_SIGHT)) {
        send_to_char("It is very dark in here...\n\r", ch);
        if (IS_AFFECTED(ch, AFF_INFRAVISION)) {
            list_char_in_room(rp->people, ch);
        }
    } else {
        only_argument(argument, arg1);

        if(!strn_cmp(arg1, "at ", 3)) {
            only_argument(argument+3, arg2);
            keyword_no = 7;
        } else if(!strn_cmp(arg1, "in ", 3)) {
            only_argument(argument+3, arg2);
            keyword_no = 6;
        } else if(!str_cmp(arg1, "room"))
            keyword_no = 9;
        else if(!*arg1)
            keyword_no = 8;
        else if((keyword_no = find_exit(ch, arg1)) >= 0)
            ;
        else {
            keyword_no = 7;
            only_argument(argument, arg2);
        }

        tmp_object = 0;
        tmp_char	 = 0;

        switch(keyword_no) {
        case 0:			/* look <exit> */
        case 1:
        case 2:
        case 3:
        case 4:
        case 5: {
                exitdata = EXIT(rp, keyword_no);
                if (IS_IMMORTAL(ch) || IS_AFFECTED(ch, AFF_GREAT_SIGHT)) {
                    print_ch(ch, "You look %swards.\n\r", (const char*) dirs[keyword_no]);
                    if (!exitdata || !exitdata->to_room) {
                        send_to_char("You see nothing special.",ch);
                    } else if(!(rp = real_roomp(exitdata->to_room))) {
                        send_to_char("You see swirling chaos.\n\r", ch);
                        print_slog("Character is in room %ld with FAULTY exits!",
                                   ch->in_room);
                    } else
                        look_room(ch, rp);
                } else if (exitdata) {
                    if (exitdata->general_description) {
                        send_to_char(exitdata->general_description, ch);
                        send_to_char("\n\r", ch);
                    } else
                        send_to_char("You see nothing special.\n\r", ch);

                    if (IS_SET(exitdata->exit_info, EX_CLOSED) &&
                            (exitdata->keyword)) {
                        if (!IS_SET(exitdata->exit_info, EX_SECRET))
                            print_ch(ch, "The %s is closed.\n\r",
                                     exitdata->keyword.data());
                    } else if(IS_SET(exitdata->exit_info, EX_ISDOOR) &&
                              exitdata->keyword)
                        print_ch(ch, "The %s is open.\n\r",
                                 exitdata->keyword.data());
                } else
                    send_to_char("You see nothing special.\n\r", ch);
            }
            break;

            /* look 'in'	*/
        case 6: {
                if (*arg2) {
                    /* Item carried */
                    bits = generic_find(arg2, FIND_OBJ_INV | FIND_OBJ_ROOM |
                                        FIND_OBJ_EQUIP, ch, &tmp_char, &tmp_object);

                    if (bits) {		/* Found something */
                        if (GET_ITEM_TYPE(tmp_object)== ITEM_DRINKCON) 	{
                            if (tmp_object->value[1] <= 0) {
                                act("It is empty.", FALSE, ch, 0, 0, TO_CHAR);
                            } else {
                                temp=max(min(((tmp_object->value[1]*3)/tmp_object->value[0]),3),0);
                                print_ch(ch,"It's %sfull of a %s liquid.\n\r",
                                         (const char*) fullness[temp], (const char*) color_liquid[tmp_object->value[2]]);
                            }
                        } else if (GET_ITEM_TYPE(tmp_object) == ITEM_CONTAINER) {
                            if (!IS_SET(tmp_object->value[1],CONT_CLOSED)) {
                                send_to_char(OBJ_NAME(tmp_object), ch);
                                switch (bits) {
                                case FIND_OBJ_INV :
                                    send_to_char(" (carried) : \n\r", ch);
                                    break;
                                case FIND_OBJ_ROOM :
                                    send_to_char(" (here) : \n\r", ch);
                                    break;
                                case FIND_OBJ_EQUIP :
                                    send_to_char(" (used) : \n\r", ch);
                                    break;
                                }
                                list_obj_in_heap(tmp_object->contains, ch);
                            } else
                                send_to_char("It is closed.\n\r", ch);
                        } else {
                            send_to_char("That is not a container.\n\r", ch);
                        }
                    } else {		/* wrong argument */
                        send_to_char("You do not see that item here.\n\r", ch);
                    }
                } else {			/* no argument */
                    send_to_char("Look in what?!\n\r", ch);
                }
            }
            break;

            /* look 'at'	*/
        case 7 : {
                if (*arg2) {
                    bits = generic_find(arg2, FIND_OBJ_INV | FIND_OBJ_ROOM |
                                        FIND_OBJ_EQUIP | FIND_CHAR_ROOM,
                                        ch, &tmp_char, &found_object);
                    if (tmp_char) {
                        show_char_to_char(tmp_char, ch, 1, 1);
                        if (ch != tmp_char) {
                            bool show = true;

                            if(cmd == 449 && can_do(ch, SKILL_SPY, true)) {
                                if(number(1, 100) < ch->skills[SKILL_SPY].learned)
                                    show = false;
                                else if(ch != tmp_char)
                                    LearnFromMistake(ch, SKILL_SPY, true);
                            }

                            if(show) {
                                act("$n looks at you.",
                                    TRUE, ch, 0, tmp_char, TO_VICT);
                                act("$n looks at $N.",
                                    TRUE, ch, 0, tmp_char, TO_NOTVICT);
                            }
                        }
                        return;
                    }
                    /*
                       Search for Extra Descriptions in room and items 
                    */

                    /* Extra description in room?? */
                    desc = find_ex_description(arg2, rp->ex_descriptions);
                    if (desc != gEmptyString) {
                        descriptor_data* tmp_desc = FindDescriptor(ch->desc);
                        if (tmp_desc)
                            page_string(tmp_desc, desc, 1);
                        else
                            print_log("funky stuff happening in look at ex_desc for room");
                        return;
                    }

                    /* extra descriptions in items */

                    /* Equipment Used */
                    obj_data* item;
                    for (j = 1; j< MAX_WEAR ; j++) {
                        if ((item=FindObject(ch->equipment[j])) && CAN_SEE_OBJ(ch,item)) {
                            desc = find_ex_description(arg2,
                                                       item->ex_descriptions);
                            if (desc != gEmptyString) {
                                descriptor_data* tmp_desc = FindDescriptor(ch->desc);
                                if (tmp_desc)
                                    page_string(tmp_desc, desc, 1);
                                else
                                    print_log("funky stuff happening in look at ex_desc in eq");
                                return;
                            }
                        }
                    }

                    /* In inventory */
                    {
                        OBJ_IN_GDLIST(obj, ch->carrying)
                        if (CAN_SEE_OBJ(ch, obj)) {
                            desc = find_ex_description(arg2,
                                                       obj->ex_descriptions);
                            if (desc != gEmptyString) {
                                descriptor_data* tmp_desc = FindDescriptor(ch->desc);
                                if (tmp_desc)
                                    page_string(tmp_desc, desc, 1);
                                else
                                    print_log("funky stuff happening in look at ex_desc in inv");
                                return;
                            }
                        }
                        END;

                    }

                    /* Object In room */
                    {
                        OBJ_IN_GDLIST(obj,rp->contents)
                        if (CAN_SEE_OBJ(ch, obj)) {
                            desc = find_ex_description(arg2,
                                                       obj->ex_descriptions);
                            if (desc != gEmptyString) {
                                descriptor_data* tmp_desc = FindDescriptor(ch->desc);
                                if (tmp_desc)
                                    page_string(tmp_desc, desc, 1);
                                else
                                    print_log("funky stuff happening in look at ex_desc on obj in room");
                                return;
                            }
                        }
                        END;
                    }

                    /* wrong argument */
                    if (bits) {		/* If an object was found */
                        show_obj_to_char(found_object, ch, 5);
                        /* Find hum, glow etc */
                    } else {
                        send_to_char("You do not see that here.\n\r", ch);
                    }
                } else {
                    /* no argument */
                    send_to_char("Look at what?\n\r", ch);
                }
            }
            break;

            /* look ''		*/
        case 8 : {
                look_room(ch, rp);
            }
            break;

            /* wrong arg	*/
        case -1 :
            send_to_char("Sorry, I didn't understand that!\n\r", ch);
            break;

            /* look 'room' */
        case 9 : {

                send_to_char(rp->name, ch);
                if (IS_IMMORTAL(ch)) {
                    print_ch(ch, " [%d] ", rp->number); /* rm #'s */
                    snprintbit((long) rp->room_flags, room_bits, buf,sizeof(buf));
                    send_to_char(buf, ch);
                }
                send_to_char("\n\r", ch);
                send_to_char(rp->description, ch);

                list_obj_in_room(rp->contents, ch);
                list_char_in_room(rp->people, ch);

            }
            break;
        }
    }
}

void look_room(char_data* ch, room_data* rp) {
    char buf[256];
    int door, numberofexits = 0;
    room_direction_data	*exitdata;

    send_to_char(rp->name, ch);
    if (IS_IMMORTAL(ch)) {
        print_ch(ch, " [%d]\n\r", rp->number); /* rm #'s */
        print_ch(ch, "Sector: %s\n\r", (const char*) sector_types[rp->sector_type]);
        send_to_char("Roomflags: ",ch);
        snprintbit((long) rp->room_flags, room_bits, buf, sizeof(buf));
        send_to_char(buf, ch);
    }
    send_to_char("\n\r", ch);
    if (!IS_SET(ch->flags, PLR_BRIEF))
        send_to_char(rp->description, ch);

    if(IS_SET(ch->flags, PLR_AUTOEXIT)) {
        *buf = '\0';
        for (door = 0; door <= 5; door++) {
            exitdata = EXIT(rp,door);
            if (exitdata) {
                if (exitdata->to_room != NOWHERE &&
                        (!IS_SET(exitdata->exit_info, EX_SECRET) ||
                         !IS_SET(exitdata->exit_info, EX_CLOSED))) {
                    if(numberofexits++ == 0)
                        print_ch(ch, "%sExits:", UseColor(ch, ANSI_ORANGE));

                    print_ch(ch, "  %s%s",
                             (const char*) dirs[door],
                             IS_SET(exitdata->exit_info, EX_CLOSED)
                             ? " (closed)" : "");
                }
            }
        }
        send_to_char("\n\r", ch);
        if (numberofexits>0) {
            if (CheckColor(ch))
                send_to_char(ANSI_NORMAL,ch);
        } else {
            if (CheckColor(ch)) {
                send_to_char(ANSI_RED,ch);
                send_to_char("Exits: none!\n\r",ch);
                send_to_char(ANSI_NORMAL,ch);
            } else
                send_to_char("Exits: none!\n\r",ch);
        }
    }

    list_obj_in_room(rp->contents, ch);
    list_char_in_room(rp->people, ch);
}




void do_read(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];

    /* This is just for now - To be changed later.! */
    snprintf(buf,sizeof(buf),"at %s",argument);
    do_look(ch,buf,15);
}



void do_examine(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH];
    int bits;
    char_data *tmp_char;
    obj_data *tmp_object;

    while(*argument == ' ')
        argument++;

    if(!*argument) {
        do_look(ch, "room", 15);
        return;
    }

    snprintf(buf,sizeof(buf),"at %s",argument);
    do_look(ch,buf,15);

    one_argument(argument, name);

    if (!*name) {
        send_to_char("Examine what?\n\r", ch);
        return;
    }

    bits = generic_find(name, FIND_OBJ_INV | FIND_OBJ_ROOM |
                        FIND_OBJ_EQUIP, ch, &tmp_char, &tmp_object);

    if (tmp_object) {
        if ((GET_ITEM_TYPE(tmp_object)==ITEM_DRINKCON) ||
                (GET_ITEM_TYPE(tmp_object)==ITEM_CONTAINER)) {
            send_to_char("When you look inside, you see:\n\r", ch);
            snprintf(buf,sizeof(buf),"in %s",argument);
            do_look(ch,buf,15);
        }
    }
}



void do_exits(COMMAND_ARGS) {
    int door;
    char buf[1000];
    room_direction_data	*exitdata;
    room_data*		rp = real_roomp(ch->in_room);
    room_data*		to;

    *buf = '\0';

    // make sure they've got some minimal amount of vision here
    if((IS_DARK(ch->in_room) && !(IS_AFFECTED(ch, AFF_GREAT_SIGHT) ||
                                  IS_AFFECTED(ch, AFF_TRUE_SIGHT) ||
                                  IS_IMMORTAL(ch))) ||
            IS_AFFECTED(ch, AFF_BLIND)) {
        send_to_char("You can't see a thing right now.\n\r", ch);
        return;
    }

    for (door = 0; door <= 5; door++) {
        exitdata = EXIT(rp,door);
        if (exitdata) {
            if (!(to = real_roomp(exitdata->to_room))) {
                print_log("Character is in room %ld with FAULTY exits.",
                          ch->in_room);
                /* don't print unless immortal */
                if (IS_GOD(ch)) {
                    int len = strlen(buf);
                    snprintf(buf + len, sizeof(buf) - len,
                             "%s - swirling chaos of #%ld\n\r",
                             (const char*) dirs[door], exitdata->to_room);
                }
            } else if (exitdata->to_room != NOWHERE) {
                if (!IS_IMMORTAL(ch)) {
                    if ((IS_SET(exitdata->exit_info, EX_SECRET) &&
                            !IS_SET(exitdata->exit_info, EX_CLOSED)) ||
                            !IS_SET(exitdata->exit_info, EX_SECRET)) {
                        if (IS_SET(exitdata->exit_info, EX_CLOSED)) {
                            int len = strlen(buf);
                            snprintf(buf + len, sizeof(buf) - len,
                                     "%s - A closed door", (const char*) dirs[door]);
                        } else {
                            int len = strlen(buf);
                            if (IS_DARK(exitdata->to_room) &&
                                    !IS_AFFECTED(ch, AFF_GREAT_SIGHT) &&
                                    !IS_AFFECTED(ch, AFF_TRUE_SIGHT))
                                snprintf(buf + len, sizeof(buf) - len,
                                         "%s - Too dark to tell", (const char*) dirs[door]);
                            else
                                snprintf(buf + len, sizeof(buf) - len,
                                         "%s - %s", (const char*) dirs[door],
                                         to->name.data());
                            if(IS_SET(exitdata->exit_info, EX_ISDOOR))
                                strncat(buf, " (door)",sizeof(buf));
                        }
                        strncat(buf, "\n\r",sizeof(buf));
                    }
                } else if (IS_IMMORTAL(ch)) {
                    int len = strlen(buf);
                    snprintf(buf + len, sizeof(buf) - len,
                             "%s - %s [%ld]", (const char*) dirs[door],
                             to->name.data(), exitdata->to_room);
                    if (IS_SET(exitdata->exit_info, EX_CLOSED))
                        strncat(buf, " (closed)",sizeof(buf));
                    if (IS_SET(exitdata->exit_info, EX_SECRET))
                        strncat(buf, " (secret)",sizeof(buf));
                    strncat(buf, "\n\r",sizeof(buf));
                }
            }
        }
    }

    send_to_char("Obvious exits:\n\r", ch);

    if (*buf)
        send_to_char(buf, ch);
    else
        send_to_char("None.\n\r", ch);
}


void do_score(COMMAND_ARGS) {
    int i;
    bool show;

    if(IS_SET(ch->mob_act, ACT_IT)) {
        print_ch(ch, "%sYou are IT!%s  Tag someone!\n\r",
                 UseColor(ch, ANSI_VIOLET), UseColor(ch, ANSI_NORMAL));
    }

    print_ch(ch, "You are %d years old.%s\n\r",
             GET_AGE(ch),
             ((age(ch).month == 0 && age(ch).day == 0) ?
              " It's your birthday today." : ""));

    ConditionMessages(ch);

    print_ch(ch,
             "You have %d(%d) hit, %d(%d) mana and %d(%d) movement.\n\r",
             GET_HIT(ch),GET_MAX_HIT(ch),
             GET_MANA(ch),GET_MAX_MANA(ch),
             GET_MOVE(ch),GET_MAX_MOVE(ch));

    print_ch(ch, "Your alignment (-1000 : +1000): %d.\n\r", GET_ALIGNMENT(ch));
#if 0

    if(GET_CHOSEN_ALIGNMENT(ch) > 350)
        send_to_char("You have chosen to be a minion of goodness.\n\r", ch);
    else if (GET_CHOSEN_ALIGNMENT(ch) < -350)
        send_to_char("You have chosen to be a minion of evil.\n\r", ch);
    else
        send_to_char("You have chosen to be a minion of neutrality.\n\r", ch);
#endif

    print_ch(ch, "You have scored %ld exp, and have %ld gold coins.\n\r",
             GET_EXP(ch),GET_GOLD(ch));

    if(!IS_NPC(ch) || !IS_SET(ch->mob_act, ACT_POLYSELF)) {
        print_ch(ch, "You are a member of the %s race.\n\r",
                 (const char*) race_info[GET_RACE(ch)].name);
    }

    send_to_char("Levels:  ", ch);
    if(GET_LEVEL(ch,MAGE_LEVEL_IND)>0)
        print_ch(ch, "Ma:%2d ",GET_LEVEL(ch,MAGE_LEVEL_IND));
    if(GET_LEVEL(ch,CLERIC_LEVEL_IND)>0)
        print_ch(ch, "Cl:%2d ",GET_LEVEL(ch,CLERIC_LEVEL_IND));
    if(GET_LEVEL(ch,WARRIOR_LEVEL_IND)>0)
        print_ch(ch, "Wa:%2d ",GET_LEVEL(ch,WARRIOR_LEVEL_IND));
    if(GET_LEVEL(ch,THIEF_LEVEL_IND)>0)
        print_ch(ch, "Th:%2d ",GET_LEVEL(ch,THIEF_LEVEL_IND));
    if(GET_LEVEL(ch,PALADIN_LEVEL_IND)>0)
        print_ch(ch, "Pa:%2d ",GET_LEVEL(ch,PALADIN_LEVEL_IND));
    if(GET_LEVEL(ch,DRUID_LEVEL_IND)>0)
        print_ch(ch, "Dr:%2d ",GET_LEVEL(ch,DRUID_LEVEL_IND));
    if(GET_LEVEL(ch,PSI_LEVEL_IND)>0)
        print_ch(ch, "Ps:%2d ",GET_LEVEL(ch,PSI_LEVEL_IND));
    if(GET_LEVEL(ch,RANGER_LEVEL_IND)>0)
        print_ch(ch, "Ra:%2d ",GET_LEVEL(ch,RANGER_LEVEL_IND));
    if(GET_LEVEL(ch,SHIFTER_LEVEL_IND)>0)
        print_ch(ch, "Sh:%2d ",GET_LEVEL(ch,SHIFTER_LEVEL_IND));
    if(GET_LEVEL(ch,BARD_LEVEL_IND)>0)
        print_ch(ch, "Ba:%2d ",GET_LEVEL(ch,BARD_LEVEL_IND));
    send_to_char("\n\r",ch);

    for(i = 0, show = false ; i < MAX_LEVEL_IND ; ++i) {
        if(GET_HIGH_LEVEL(ch, i) > GET_LEVEL(ch, i)) {
            show = true;
            break;
        }
    }

    if(show) {
        send_to_char("Maxes:   ", ch);
        if(GET_LEVEL(ch,MAGE_LEVEL_IND)>0)
            print_ch(ch, "Ma:%2d ",GET_HIGH_LEVEL(ch,MAGE_LEVEL_IND));
        if(GET_LEVEL(ch,CLERIC_LEVEL_IND)>0)
            print_ch(ch, "Cl:%2d ",GET_HIGH_LEVEL(ch,CLERIC_LEVEL_IND));
        if(GET_LEVEL(ch,WARRIOR_LEVEL_IND)>0)
            print_ch(ch, "Wa:%2d ",GET_HIGH_LEVEL(ch,WARRIOR_LEVEL_IND));
        if(GET_LEVEL(ch,THIEF_LEVEL_IND)>0)
            print_ch(ch, "Th:%2d ",GET_HIGH_LEVEL(ch,THIEF_LEVEL_IND));
        if(GET_LEVEL(ch,PALADIN_LEVEL_IND)>0)
            print_ch(ch, "Pa:%2d ",GET_HIGH_LEVEL(ch,PALADIN_LEVEL_IND));
        if(GET_LEVEL(ch,DRUID_LEVEL_IND)>0)
            print_ch(ch, "Dr:%2d ",GET_HIGH_LEVEL(ch,DRUID_LEVEL_IND));
        if(GET_LEVEL(ch,PSI_LEVEL_IND)>0)
            print_ch(ch, "Ps:%2d ",GET_HIGH_LEVEL(ch,PSI_LEVEL_IND));
        if(GET_LEVEL(ch,RANGER_LEVEL_IND)>0)
            print_ch(ch, "Ra:%2d ",GET_HIGH_LEVEL(ch,RANGER_LEVEL_IND));
        if(GET_LEVEL(ch,SHIFTER_LEVEL_IND)>0)
            print_ch(ch, "Sh:%2d ",GET_HIGH_LEVEL(ch,SHIFTER_LEVEL_IND));
        if(GET_LEVEL(ch,BARD_LEVEL_IND)>0)
            print_ch(ch, "Ba:%2d ",GET_HIGH_LEVEL(ch,BARD_LEVEL_IND));
        send_to_char("\n\r",ch);
    }

    if(GET_TRUST(ch) == 0) {
        send_to_char("Experience points till next level:  ", ch);

#define SHOW_EXP_TO_LEVEL(name, idx) \
	if(GET_LEVEL(ch,idx)>0) \
	    { \
		  print_ch(ch, #name ":%ld  ", \
			   EXP_TO_LEVEL(ch, GET_LEVEL(ch, idx) + 1) - GET_EXP(ch)); \
											}

        SHOW_EXP_TO_LEVEL(Ma, MAGE_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Cl, CLERIC_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Wa, WARRIOR_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Th, THIEF_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Pa, PALADIN_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Dr, DRUID_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Ps, PSI_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Ra, RANGER_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Sh, SHIFTER_LEVEL_IND);
        SHOW_EXP_TO_LEVEL(Ba, BARD_LEVEL_IND);
#undef SHOW_EXP_TO_LEVEL

        send_to_char("\n\r", ch);
    }

#if 0
    playing_time = real_time_passed((time(0)-ch->logon) +
                                    ch->played, 0);
    print_ch(ch,"You have been playing for %d days and %d hours.\n\r",
             playing_time.day,
             playing_time.hours);
#endif

    switch(GET_POS(ch)) {
    case POSITION_DEAD :
        send_to_char("You are DEAD!\n\r", ch);
        break;
    case POSITION_MORTALLYW :
        send_to_char("You are mortally wounded!, you should seek help!\n\r", ch);
        break;
    case POSITION_INCAP :
        send_to_char("You are incapacitated, slowly fading away\n\r", ch);
        break;
    case POSITION_STUNNED :
        send_to_char("You are stunned! You can't move\n\r", ch);
        break;
    case POSITION_SLEEPING :
        send_to_char("You are sleeping.\n\r",ch);
        break;
    case POSITION_RESTING  :
        send_to_char("You are resting.\n\r",ch);
        break;
    case POSITION_SITTING  :
        send_to_char("You are sitting.\n\r",ch);
        break;
    case POSITION_STANDING :
        send_to_char("You are standing.\n\r",ch);
        break;
    }

}


void do_time(COMMAND_ARGS) {
    char *suf;
    int weekday, day;

    weekday = ((35*time_info.month)+time_info.day+1) % 7;

    print_ch(ch, "It is %d o'clock %s, on %s\n\r",
             ((time_info.hours % 12 == 0) ? 12 : ((time_info.hours) % 12)),
             ((time_info.hours >= 12) ? "pm" : "am"),
             (const char*) weekdays[weekday]);

    day = time_info.day + 1;	/* day in [1..35] */

    if (day == 1)
        suf = "st";
    else if (day == 2)
        suf = "nd";
    else if (day == 3)
        suf = "rd";
    else if (day < 20)
        suf = "th";
    else if ((day % 10) == 1)
        suf = "st";
    else if ((day % 10) == 2)
        suf = "nd";
    else if ((day % 10) == 3)
        suf = "rd";
    else
        suf = "th";

    print_ch(ch, "The %d%s Day of the %s, Year %d.\n\r",
             day, suf, (const char*) month_name[time_info.month], time_info.year);

    if(IS_IMMORTAL(ch))
        print_ch(ch, "Tonight should show %s (%d)\n\r",
                 (const char*) moon_stages[moontype], moontype);
    else
        print_ch(ch, "Tonight should show %s\n\r", (const char*) moon_stages[moontype]);
}


void do_weather(COMMAND_ARGS) {
    static char* sky_look[4]= {
                                  "cloudless",
                                  "cloudy",
                                  "rainy",
                                  "lit by flashes of lightning"};

    if (OUTSIDE(ch) && !underwater(ch)) {
        print_ch(ch,
                 "The sky is %s and %s.\n\r",
                 sky_look[weather_info.sky],
                 (weather_info.change >=0 ?
                  "you feel a warm wind from south" :
                  "your foot tells you bad weather is due"));
    } else if(underwater(ch))
        send_to_char(
            "You have no way of telling what the weather is like on the surface!\n\r", ch);
    else
        send_to_char(
            "You have no feeling about the weather at all in here.\n\r", ch);
}


void do_wizhelp(COMMAND_ARGS) {
    string_block sb;
    int no;
    command_info* c;
    char_data *vict;
    const char *name = NULL;

    if (IS_NPC(ch))
        return;

    name = skip_spaces(argument);

    if (name && *name && (GET_TRUST(ch) >= TRUST_IMP)) {
        if ((vict = get_char_vis_world(ch, name, NULL)) == NULL) {
            send_to_char("There is no one here by that name.\n\r", ch);
            return;
        }

        if (GET_TRUST(vict) > GET_TRUST(ch)) {
            send_to_char("Sorry, you can't do that.\n\r", ch);
            return;
        }
    } else
        vict = ch;

    sb.printf("The following privileged commands are available to %s:\n\r",
              (ch == vict) ? "you" : GET_IDENT(vict));

    for(no = 1, c = cmd_list ; c->name ; c++)
        if (c->godcmd && IS_SET(vict->god_cmds, c->godcmd)) {
            sb.printf("%-10s", (const char*) c->name);
            if (!(no++ % 7))
                sb.append("\n\r");
        }
    sb.append("\n\r");
    sb.page_string(ch);
}


int name_match(const char *match, const char *name) {
    size_t i;
    for(i=0;i<strlen(match);i++) {
        if(LOWER(match[i])!=LOWER(name[i]))
            return 0;
    }
    return 1;
}

/* new who list with god commands  -DWB
 * this is now used for who, whozone, and immwho,
 * means immwho is really obsolete now, because who takes all the
 * same arguments for gods */
void do_who(COMMAND_ARGS) {
    string_block sb;
    int count, gods, idle, mort, levels, title, hits;
    int stats, dead, classes, zone, lcount, listed, live;
    int rname, flags, wanted;
    char match[MAX_STRING_LENGTH];
    char_data* person;
    char_data* player;
    room_data* roomp;
    int godmort, godwho;

    /* defaults */
    godmort = FALSE;		/* one of g/o specified */
    gods = TRUE;
    mort = TRUE;
    levels = FALSE;
    title = FALSE;
    hits = FALSE;
    stats = FALSE;
    dead = FALSE;
    live = TRUE;
    zone = FALSE;
    idle = FALSE;
    rname = FALSE;
    flags = FALSE;
    classes = 0;
    godwho = FALSE;
    wanted = FALSE;
    count = 0;
    lcount = 0;
    listed = 0;

    /* if this is a god, deal with "-" arguments */
    while(isspace(*argument))
        argument++;

    if(IS_GOD(ch) && (*argument == '-')) {
        godwho = TRUE;
        while(*++argument && !isspace(*argument)) {
            switch(*argument) {
            case 'i':
                idle = TRUE;
                break;
            case 'l':
                levels = TRUE;
                break;
            case 't':
                title = TRUE;
                break;
            case 'h':
                hits = TRUE;
                break;
            case 's':
                stats = TRUE;
                break;
            case 'd':
                dead = TRUE;
                live = FALSE;
                break;
            case 'z':
                zone = TRUE;
                break;
            case 'r':
                rname = TRUE;
                break;
            case 'a':
                dead = TRUE;
                live = TRUE;
                break;
            case 'f':
                flags = TRUE;
                break;
            case 'g':
            case 'o':
                if(!godmort) {
                    godmort = TRUE;
                    gods = FALSE;
                    mort = FALSE;
                }
                if(*argument == 'g')
                    gods = TRUE;
                else
                    mort = TRUE;
                break;
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
            case '8':
            case '9':
                classes |= 1 << (*argument - '0');
                break;
            case 'w':
                wanted = TRUE;
                break;
            default:
                send_to_char("[-]i=idle l=levels t=title h=hit/mana/move s=stats\n\r",ch);
                send_to_char("[-]r=real names\n\r", ch);
                send_to_char("[-]d=linkdead g=God o=Mort a=dead&active\n\r",
                             ch);
                send_to_char("[-][0]Ma [1]Cl [2]Wa [3]Th [4]Pa [5]Dr [6]Ps [7]Ra [8]Sh [9]Ba\n\r", ch);
                send_to_char("--------\n\r", ch);
                return;
            }
        }
    }

    /*  check for an arg */
    only_argument(argument, match);
    if(!strcmp(match, "god") || !strcmp(match, "gods")) {
        mort = FALSE;
        match[0] = 0;
    } else if(!strcmp(match, "wanted")) {
        wanted = TRUE;
        match[0] = 0;
    }

    if((cmd == 234) || zone) {
        roomp = real_roomp(ch->in_room);
        zone = !roomp ? 0 : roomp->zone;
    } else
        zone = -1;

    if(godwho)
        sb.append("Players [God Version -? for help]\n\r---------\n\r");
    else if(cmd == 234)
        sb.append("Players\n\r---------\n\r");
    else
        sb.append("Clan Players\n\r"
                  "---- ---------\n\r");

    EACH_CHARACTER(person) {
        /* skip mobs or players behind polies */
        if(!IS_PC(person) || (person->in_room == 3))
            continue;

        if(zone > -1) {
            roomp = real_roomp(person->in_room);
            if(!roomp || (roomp->zone != zone))
                continue;
        }

        /* can they be seen */
        if(!CAN_SEE(ch, person))
            continue;

        count++;

        /* see if they pass any link dead tests */
        if(!person->desc) {
            lcount++;
            if(!dead)
                continue;
        } else if(!live)
            continue;

        /* apply the filters */
        if(IS_GOD(person)) {
            if(!gods)
                continue;
        } else if(!mort)
            continue;

        if(classes && !(classes & person->clss))
            continue;

        /* find the real person here... */
        player = real_character(person);

        if(match[0] && !name_match(match, GET_REAL_NAME(player)))
            continue;

        if(wanted &&
                !(person->flags & (PLR_PKILLER|PLR_LOSER|PLR_THIEF)))
            continue;

        listed++;

        /* gonna display them, figure out how */
        if(cmd == 234) {
            const char* name;
            char namebuf[256];

            if(IS_NPC(person)) {
                snprintf(namebuf, sizeof(namebuf), "%s (%s)",
                         GET_NAME(person), GET_NAME(player));
                name = namebuf;
            } else
                name = GET_NAME(person);

            roomp = real_roomp(person->in_room);
            if(IS_GOD(ch))
                sb.printf("%-32s - %s [%ld]\n\r",
                          name,
                          roomp ? roomp->name.data() : "god only knows",
                          person->in_room);
            else
                sb.printf("%-40s - %s\n\r",
                          name,
                          roomp ? roomp->name.data() : "god only knows");
        } else if(!godwho) {
            char buf[MAX_STRING_LENGTH];

            CGuild* guild = CGuild::FindGuild(player);

            snprintf(buf, sizeof(buf), "%-4.4s %s %s",
                     IS_GOD(player) ? "IMM" : (
                         guild ? guild->Abbrev().data() : ""
                     ),
                     GET_NAME(player),
                     player->title.data());

            if(strlen(buf) > 70)
                strncpy(buf + 67, "...",sizeof(buf)-67);

            if(IS_GOD(ch) && person->invis_level > 0) {
                char invis[32];
                snprintf(invis, sizeof(invis), 	" (I:%d)", person->invis_level);
                strncat(buf, invis,sizeof(buf));
            }

            if(IS_GOD(ch) || wanted) {
                if(IS_SET(person->flags, PLR_LOSER))
                    strncat(buf, " (OPEN)",sizeof(buf));
                if(IS_SET(person->flags, PLR_PKILLER))
                    strncat(buf, " (KILLER)",sizeof(buf));
                if(IS_SET(person->flags, PLR_THIEF))
                    strncat(buf, " (THIEF)",sizeof(buf));
            }

            if(IS_AFK(player))
                strncat(buf, " (AFK)",sizeof(buf));
            if(IS_WRITING(player))
                strncat(buf, " (WRITING)",sizeof(buf));
            if(IS_SET(player->mob_act, ACT_IT))
                strncat(buf, " (IT)",sizeof(buf));

            if(strlen(buf) > 76)
                buf[76] = 0;

            strncat(buf, "\n\r",sizeof(buf));
            sb.append(buf);
        } else {
            if(rname)
                sb.printf("%-14s ", GET_REAL_NAME(person));
            else
                sb.printf("%-14s ", GET_NAME(player));

            if(idle)
                sb.printf("Idle: %3d ", person->timer);

            if(levels)
                sb.printf("Level:[%3d/%3d/%3d/%3d/%3d/%3d/%3d/%3d/%3d/%3d] ",
                          person->level[0],person->level[1],
                          person->level[2],person->level[3],
                          person->level[4],person->level[5],
                          person->level[6],person->level[7],
                          person->level[8],person->level[9]);

            if(hits)
                sb.printf("Hit:[%3d] Mana:[%3d] Move:[%3d] ",
                          GET_HIT(person),GET_MANA(person),GET_MOVE(person));

            if(stats)
                sb.printf("[S:%2d I:%2d W:%2d C:%2d D:%2d] ",
                          GET_STR(person),GET_INT(person),GET_WIS(person),
                          GET_CON(person),GET_DEX(person));

            if(title)
                sb.printf(" %s", player->title.data());

            if(flags) {
                if(player->invis_level > 0)
                    sb.printf("(I: %d) ", player->invis_level);

                if(IS_AFK(player))
                    sb.append("(AFK) ");
                if(IS_WRITING(player))
                    sb.append("(WRITING) ");
            }

            sb.append("\n\r");
        }
    }
    END;

    if(!godwho)
        sb.printf("\n\rTotal visible %s: %d\n\r\n\r",
                  mort ? "players" : "heroes", listed);
    else if(listed == 0)
        sb.printf("\n\rTotal players / Link dead [%d/%d] (%2.0f%%)\n\r",
                  count,lcount,
                  count ? ((double)lcount / (double)count) * 100. : 0.);
    else
        sb.printf("\n\rTotal players / Link dead [%d/%d] (%2.0f%%) Number Listed: %d\n\r",
                  count,lcount,
                  count ? ((double)lcount / (double)count) * 100. : 0.,listed);

    sb.page_string(ch);
}

class user_info {
public:
    int		socket;
    int		connected;
    sstring_t	name;
    sstring_t	host;
};

int users_by_host(const void* a, const void* b) {
    return ((const user_info*) a)->host.compare(((const user_info*) b)->host);
}

int users_by_socket(user_info* a, user_info* b) {
    return a->socket - b->socket;
}

int users_by_name(user_info* a, user_info* b) {
    return str_cmp(a->name, b->name);
}

void do_users(COMMAND_ARGS) {
    char buf[MAX_STRING_LENGTH];
    const char* name;
    int arg_len;
    descriptor_data *d;
    user_info	infos[256];
    user_info*	info;

    if(!ch->desc)
        return;

    strncpy(buf, "Connections:\n\r------------\n\r",sizeof(buf));

    argument = skip_spaces(argument);

    arg_len = strlen(argument);

    info = infos;

    EACH_DESCRIPTOR(d) {
        info->socket = d->descriptor;
        info->connected = d->connected;
        char_data* tmp_char = FindChar(d->character);
        if ((tmp_char) && GET_REAL_NAME(tmp_char)) {
            name = GET_REAL_NAME(tmp_char);

            /* check name start  and visibility */
            if((arg_len &&
                    strn_cmp(argument, name, arg_len)) ||
                    (tmp_char->invis_level > GET_TRUST(ch)))
                continue;

            info->name = name;
        } else if(*argument)	/* specified a name pattern, but no name */
            continue;
        else
            info->name = "[UNKNOWN]";

        if (d->hostname)
            info->host = d->hostname;
        else
            info->host = "[UNKNOWN]";

        info++;
    }
    END;

    qsort(infos, info - infos, sizeof(*info), users_by_host);

    info->name = NULL;

    string_block	sb;

    for(info = infos ; info->name ; info++)
        sb.printf("[%2d] %2d %-16s : %s\n\r",
                  info->socket, info->connected,
                  info->name.data(), info->host.data());

    sb.page_string(ch);
}



void do_inventory(COMMAND_ARGS) {
    send_to_char("You are carrying:\n\r", ch);
    list_obj_in_heap(ch->carrying, ch);
}

void do_equipment(COMMAND_ARGS) {
    send_to_char("You are using:\n\r", ch);
    show_equiped(ch, ch);
}

static int which_number_mobile(char_data *ch, char_data *mob) {
    char_data	*i = 0;
    const char *name;
    int	number = 0;

    name = GET_REAL_NAME(mob);
    EACH_CHARACTER(i) {
        if (isname(name, GET_REAL_NAME(i)) && i->in_room != NOWHERE) {
            number++;
            if (i==mob)
                break;
        }
    }
    END;

    return i ? number : 0;
}

char *numbered_person(char_data *ch,
                      char_data *person,
                      char* buf,
                      int max) {
    if (IS_NPC(person) && IS_GOD(ch)) {
        snprintf(buf, max, "%d.%s", which_number_mobile(ch, person),
                 GET_REAL_NAME(person));
    } else {
        strncpy(buf, PERS(person, ch),max);
    }
    return buf;
}

static void do_where_person(char_data *ch, char_data *person, string_block *sb) {
    if( IS_SET(ch->flags, PLR_UID_WHERE))
        sb->printf("{#c%-7d} - ", person->Ident());
    sb->printf("%-23s- %s ", PERS(person, ch),
               (person->in_room > -1 ? real_roomp(person->in_room)->name.data() : "Nowhere"));

    if (IS_GOD(ch))
        sb->printf("[%ld]", person->in_room);

    sb->append("\n\r");
}

static void do_where_object(char_data *ch, obj_data *obj, int recurse,
                            string_block *sb) {
    char_data* carrier;
    obj_data* container;
    char buf[MAX_STRING_LENGTH];
    if( IS_SET(ch->flags, PLR_UID_WHERE))
        sb->printf("{#o%-7d} - ", obj->Ident());
    if (obj->in_room != NOWHERE) { /* object in a room */
        sb->printf("%-30s- %s [%d]",
                   OBJ_SHORT(obj),
                   real_roomp(obj->in_room)->name.data(),
                   obj->in_room);
    } else if ((carrier=FindChar(obj->carried_by)) != NULL) { /* object carried by monster */
        sb->printf("%-30s- carried by %s",
                   OBJ_SHORT(obj),
                   numbered_person(ch, carrier, buf, sizeof(buf)));
    } else if ((carrier=FindChar(obj->equipped_by)) != NULL) { /* object equipped by monster */
        sb->printf("%-30s- equipped by %s",
                   OBJ_SHORT(obj),
                   numbered_person(ch, carrier, buf, sizeof(buf)));
    } else if ((container=FindObject(obj->in_obj))) { /* object in object */
        sb->printf("%-30s- in %s",
                   OBJ_SHORT(obj),
                   OBJ_SHORT(container));
    } else {
        sb->printf("%-30s- god doesn't even know where...", OBJ_SHORT(obj));
    }
    sb->append("\n\r");

    if (recurse) {
        if (obj->in_room != NOWHERE)
            return;
        else if ((carrier=FindChar(obj->carried_by)) != NULL)
            do_where_person(ch, carrier, sb);
        else if ((carrier=FindChar(obj->equipped_by)) != NULL)
            do_where_person(ch, carrier, sb);
        else if ((container=FindObject(obj->in_obj)) != NULL)
            do_where_object(ch, container, TRUE, sb);
    }
}

void do_where(COMMAND_ARGS) {
    char name[MAX_STRING_LENGTH];
    const char *nameonly;
    register char_data *i;
    register obj_data *k;
    descriptor_data *d;
    int	number, count, vnum;
    string_block sb;

    only_argument(argument, name);

    if (!*name) {
        if (!IS_GOD(ch)) {
            send_to_char("Only gods can perform this action!\n\r", ch);
        } else 	{
            sb.append("Players:\n\r--------\n\r");

            EACH_DESCRIPTOR(d) {
                char_data* tmp_char = FindChar(d->character);
                if ((tmp_char) && (d->connected == CON_PLAYING) &&
                        (tmp_char->in_room != NOWHERE)) {
                    if (tmp_char->orig) /* If switched */
                    {
                        if( IS_SET(ch->flags, PLR_UID_WHERE))
                            sb.printf("{#c%-7d} - ", tmp_char->Ident() );
                        sb.printf("%-20s - %s [%ld] In body of %s.\n\r",
                                  GET_REAL_NAME(tmp_char),
                                  real_roomp(tmp_char->in_room)->name.data(),
                                  tmp_char->in_room,
                                  GET_IDENT(tmp_char));
                    } else if (GET_TRUST(ch) >= tmp_char->invis_level) {
                        if( IS_SET(ch->flags, PLR_UID_WHERE))
                            sb.printf("{#c%-7d} - ", tmp_char->Ident() );
                        sb.printf("%-20s - %s [%ld]\n\r",
                                  GET_REAL_NAME(tmp_char),
                                  real_roomp(tmp_char->in_room)->name.data(),
                                  tmp_char->in_room);
                    }
                }
            }
            END;
            sb.page_string(ch);
        }
    } else {
        vnum = count = number = 0;

        nameonly = name;
        if (isdigit(*name)) {
            if(strchr(name, '.')) {
                count = number = get_number(&nameonly);
            } else
                vnum = atoi(name);
        }

        if(!vnum) {
            EACH_CHARACTER(i) {
                if (isname(nameonly, GET_IDENT(i)) && CAN_SEE(ch, i)) {
                    if ((i->in_room != NOWHERE) &&
                            (IS_GOD(ch) ||
                             (real_roomp(i->in_room)->zone ==
                              real_roomp(ch->in_room)->zone))) {
                        if (number==0 || (--count) == 0) {
                            if (number==0)
                                sb.printf("[%2d] ", ++count);

                            do_where_person(ch, i, &sb);
                            if (number!=0)
                                break;
                        }
                        if (!IS_GOD(ch))
                            break;
                    }
                }
            }
            END;

            if (IS_GOD(ch)) {
                EACH_OBJECT(k) {
                    if (isname(nameonly, OBJ_NAME(k)) && CAN_SEE_OBJ(ch, k)) {
                        if (number==0 || (--count)==0) {
                            if (number==0)
                                sb.printf("[%2d] ", ++count);

                            do_where_object(ch, k, number!=0, &sb);
                            if (number!=0)
                                break;
                        }
                    }
                }
                END;
            }
        } else if(GET_TRUST(ch) >= TRUST_LORD) {
            int rnum = real_object(vnum);

            EACH_OBJECT(k) {
                if(k->item_number == rnum)
                    do_where_object(ch, k, 0, &sb);
            }
            END;
        }

        if (sb.is_empty())
            send_to_char("Couldn't find any such thing.\n\r", ch);
        else
            sb.page_string(ch);
    }
}




void do_levels(COMMAND_ARGS) {
    char 		buf[200];
    string_block	sb;
    int			scale;

    if (!IS_PC(ch)) {
        send_to_char("You ain't nothin' but a hound-dog.\n\r", ch);
        return;
    }

    int	start = 0;
    int total = 0;
    int end = 50;

    argument = one_argument(argument, buf);
    if(*buf) {
        start = atoi(buf);
        argument = one_argument(argument, buf);
        if(*buf)
            end = atoi(buf);
        else
            end = start + 10;
    } else if(GET_MAX_LEVEL(ch) > 40) {
        start = GET_MAX_LEVEL(ch);
        end = start + 20;
    }

    if(start < 0 || end < 0) {
        send_to_char("level start end\n\r", ch);
        return;
    }

    if(start > 200)
        start = 200;
    if(end > 200)
        end = 200;

    scale = GET_TRUST(ch) ? 1 : MultiScale(ch);

    while(start++ < end) {
        int	need = EXP_TO_LEVEL(NULL, start) * scale;

        total += need;
        if(GET_TRUST(ch))
            sb.printf("[%2d] %9d %9d\n\r",
                      start, need, total);
        else
            sb.printf("[%2d] %9d\n\r", start, need);
    }

    sb.page_string(ch);
}



void do_consider(COMMAND_ARGS) {
    char_data *victim;
    char name[MAX_STRING_LENGTH];
    int diff, w_typem, w_typec;
    int damc=0;
    int damm=0;
    int i=0;
    obj_data *wieldedc;
    obj_data *wieldedm;

    only_argument(argument, name);

    if (!(victim = get_char_room_vis(ch, name))) {
        send_to_char("Consider killing who?\n\r", ch);
        return;
    }

    if (victim == ch) {
        send_to_char("Easy! Very easy indeed!\n\r", ch);
        return;
    }

    if (IS_PC(victim)) {
        send_to_char("Would you like to borrow a cross and a shovel?\n\r", ch);
        return;
    }

    diff = GET_MAX_LEVEL(victim) - GET_MAX_LEVEL(ch);

    send_to_char("Level comparison:  ",ch);
    if (diff <= -10)
        send_to_char("Too easy to be believed.\n\r", ch);
    else if (diff <= -5)
        send_to_char("Not a problem.\n\r", ch);
    else if (diff <= -3)
        send_to_char("Rather easy.\n\r",ch);
    else if (diff <= -2)
        send_to_char("Easy.\n\r", ch);
    else if (diff <= -1)
        send_to_char("Fairly easy.\n\r", ch);
    else if (diff == 0)
        send_to_char("The perfect match!\n\r", ch);
    else if (diff <= 1)
        send_to_char("You would need some luck!\n\r", ch);
    else if (diff <= 2)
        send_to_char("You would need a lot of luck!\n\r", ch);
    else if (diff <= 3)
        send_to_char("You would need a lot of luck and great equipment!\n\r", ch);
    else if (diff <= 5)
        send_to_char("Do you feel lucky, punk?\n\r", ch);
    else if (diff <= 10)
        send_to_char("Are you crazy?  Is that your problem?\n\r", ch);
    else if (diff <= 100)
        send_to_char("You ARE mad!\n\r", ch);
    else
        send_to_char("You're certifiably INSANE!!\n\r", ch);

    diff = GET_HIT(victim) - GET_HIT(ch);

    if (diff <= -200)
        send_to_char("This mobile does not have near as many hitpoints as you do.\n\r", ch);
    else if (diff <= -150)
        send_to_char("This mobile has very little hitpoints in comparison to you.\n\r", ch);
    else if (diff <= -100)
        send_to_char("This mobile's hitpoints are much lower than yours.\n\r",ch);
    else if (diff <= -50)
        send_to_char("This mobile's hitpoints could use a boost to compare to yours.\n\r", ch);
    else if (diff <= -25)
        send_to_char("This mobile has lower hitpoints than you do, but is catching up.\n\r", ch);
    else if (diff <= 0)
        send_to_char("This mobile has almost as many or the same amount of hitpoints as you do.\n\r", ch);
    else if (diff <= 15)
        send_to_char("This mobile has slightly greater hitpoints than you do.\n\r", ch);
    else if (diff <= 35)
        send_to_char("This mobile has a little more hitpoints than you do.\n\r", ch);
    else if (diff <= 75)
        send_to_char("This mobile has quite a few more hitpoints than you do.\n\r", ch);
    else if (diff <= 115)
        send_to_char("This mobile has many more hitpoints than you do.\n\r", ch);
    else if (diff <= 155)
        send_to_char("This mobile has many more hitpoints than you do!\n\r", ch);
    else if (diff > 155)
        send_to_char("As far as hit points go, this mobile blows you away!\n\r", ch);

    for (i=0; i<10; i++) {
        w_typem = GetWeaponType(victim, &wieldedm);
        damm += GetWeaponDam(victim, ch, wieldedm,w_typem);
        w_typec = GetWeaponType(ch, &wieldedc);
        damc += GetWeaponDam(ch, victim, wieldedc,w_typec);
    }
    damm /= i;
    damc /= i;

    diff=damm-damc;


    if (diff <= -25)
        send_to_char("This mobile's average damage is MUCH less than yours.\n\r", ch);
    else if (diff <= -20)
        send_to_char("This mobile's average damage is a lot less than yours.\n\r", ch);
    else if (diff <= -15)
        send_to_char("This mobile's average damage is quite a bit less than yours!\n\r",ch);
    else if (diff <= -10)
        send_to_char("This mobile's average damage is not as much as yours.\n\r", ch);
    else if (diff <= -5)
        send_to_char("This mobile's average damage is catching up to yours.\n\r", ch);
    else if (diff <= 0)
        send_to_char("This mobile's average damage is the same, or almost the same, as yours.\n\r", ch);
    else if (diff <= 5)
        send_to_char("This mobile's average damage is slightly greater than yours.\n\r", ch);
    else if (diff <= 10)
        send_to_char("This mobile's average damage is a little bit greater than yours.\n\r", ch);
    else if (diff <= 15)
        send_to_char("This mobile's average damage is greater than yours!\n\r", ch);
    else if (diff <= 20)
        send_to_char("This mobile's average damage is much greater than yours!\n\r", ch);
    else if (diff <= 25)
        send_to_char("This mobile's average damage kicks your butt!\n\r", ch);
    else if (diff > 25)
        send_to_char("This mobile's average damage blows you away!\n\r", ch);

    if(!victim->specials.empty())
        send_to_char("This mobile has special powers, and you might proceed with caution.\n\r", ch);


}

void write_spell_list(void) {
    FILE* fp;

    if(!(fp = fopen("slist", "w"))) {
        print_log("%s: Can't create %s", strerror(errno), "Skill/Spell/Song List file: slist");
        return;
    }

    int i;
    spell_info::iterator it;

    for(i = 1, it = spell_info::begin() ; it != spell_info::end() ; ++it,
            ++i) {
        spell_info*     spell = *it;

        if(spell)
            fprintf(fp,
                    "%-2.2s %3d %-25s %2d %2d %2d %2d %2d %2d %2d %2d %2d %2d\n",
                    spell->stype(), spell->skill, (const char*) spell->name,
                    spell->min_level[MAGE_LEVEL_IND],
                    spell->min_level[CLERIC_LEVEL_IND],
                    spell->min_level[WARRIOR_LEVEL_IND],
                    spell->min_level[THIEF_LEVEL_IND],
                    spell->min_level[PALADIN_LEVEL_IND],
                    spell->min_level[DRUID_LEVEL_IND],
                    spell->min_level[PSI_LEVEL_IND],
                    spell->min_level[RANGER_LEVEL_IND],
                    spell->min_level[SHIFTER_LEVEL_IND],
                    spell->min_level[BARD_LEVEL_IND]);
    }
    fflush(fp);
}

void do_spells(COMMAND_ARGS) {
    int i;
    string_block sb;
    spell_info::iterator it;
    // Bard column added - Smith
    sb.printf("     # %-25s  M  C  W  T Pa  D Ps  R  H  B\n\r", "Name");

    for(i = 1, it = spell_info::begin() ; it != spell_info::end() ; ++it, ++i) {
        spell_info*	spell = *it;

        if(spell)
            sb.printf(
                "%-2.2s %3d %-25s %2d %2d %2d %2d %2d %2d %2d %2d %2d %2d\n\r",
                spell->stype(), spell->skill, (const char*) spell->name,
                spell->min_level[MAGE_LEVEL_IND],
                spell->min_level[CLERIC_LEVEL_IND],
                spell->min_level[WARRIOR_LEVEL_IND],
                spell->min_level[THIEF_LEVEL_IND],
                spell->min_level[PALADIN_LEVEL_IND],
                spell->min_level[DRUID_LEVEL_IND],
                spell->min_level[PSI_LEVEL_IND],
                spell->min_level[RANGER_LEVEL_IND],
                spell->min_level[SHIFTER_LEVEL_IND],
                spell->min_level[BARD_LEVEL_IND]);
    }

    sb.page_string(ch);
}

void do_world(COMMAND_ARGS) {
    time_t ct, ot;
    char *tmstr, *otmstr;
    tm* tm;
    char* tz;

    ot = Uptime;
    otmstr = asctime(tm = localtime(&ot));
#if defined(HAVE_TM_ZONE)

    tz = tm->tm_zone;
#elif defined(HAVE_TZNAME)

    tz = tzname[tm->tm_isdst];
#else

    tz = TM_ZONE;
#endif

    *(otmstr + strlen(otmstr) - 1) = '\0';
    print_ch(ch, "Start time was: %s (%s)\n\r", otmstr, tz);

    ct = time(0);
    tmstr = asctime(tm = localtime(&ct));
    *(tmstr + strlen(tmstr) - 1) = '\0';
    print_ch(ch, "Current time is: %s (%s)\n\r", tmstr, tz);

#if HASH

    print_ch(ch, "Total number of rooms in world: %d\n\r", room_db.klistlen);
#else

    print_ch(ch, "Total number of rooms in world: %ld\n\r", room_count);
#endif

    print_ch(ch, "Total number of zones in world: %d\n\r\n\r",
             zone_table.size());
    print_ch(ch, "Total number of distinct mobiles in world: %d\n\r",
             unique_mob);
    print_ch(ch, "Total number of distinct objects in world: %d\n\r",
             unique_obj);

    print_ch(ch, "Total number of registered players: %d\n\r", player_count);

    print_ch(ch,  "Total number of monsters in game: %ld\n\r", mob_count);
    print_ch(ch,  "Total number of objects in game: %ld\n\r", obj_count);

    if (IS_GOD(ch)) {
        print_ch(ch, "Amount of gold earned at the Pawn Shop: %d\n\r",
                 PAWN_SHOP);
        print_ch(ch, "Chaos variables: %s\n\r", CHAOS ? "ON" : "OFF");
        print_ch(ch, "Maximum exp command limit: %d\n\r", MAX_EXP_REIMB);
    }

    if (GET_TRUST(ch) >= TRUST_LORD) {
        print_ch(ch, "Perform disaster: %d  How many executed: %d\n\r",
                 DISASTER, DISASTERNUM);
        print_ch(ch, "Amount of gold given at womb: %d\n\r", START_GOLD);
        print_ch(ch, "Amount of levels given at womb: %d\n\r", START_LEVEL);
    }
}

void do_attribute(COMMAND_ARGS) {
    char buf[MAX_STRING_LENGTH];
    list<affected_type*>::iterator aff;

    print_ch(ch, "You are %d years and %d months\n\r",
             GET_AGE(ch), age(ch).month);
    print_ch(ch, "You stand %d cms and you weigh %d lbs.\n\r",
             ch->height, ch->weight);

    print_ch(ch, "You are carrying %d lbs of equipment.  ", IS_CARRYING_W(ch));

    if((GET_MAX_LEVEL(ch) <= 2) && !IS_GOD(ch))
        return;

    print_ch(ch, "Your alignment is %d (-1000 to 1000).\n\r",
             GET_ALIGNMENT(ch));

    if((GET_MAX_LEVEL(ch) <= 5) && !IS_GOD(ch))
        return;

    print_ch(ch,"Your armor is %d (-200 to 200).\n\r", GET_AC(ch));

    if((GET_MAX_LEVEL(ch) <= 8) && !IS_GOD(ch))
        return;

    print_ch(ch, "You can carry a maximum of %d lbs.\n\r", CAN_CARRY_W(ch));

    print_ch(ch,"You have %d STR, %d INT, %d WIS, %d DEX, %d CON.\n\r",
             GET_STR(ch), GET_INT(ch), GET_WIS(ch), GET_DEX(ch), GET_CON(ch));

    if((GET_MAX_LEVEL(ch) <= 11) && !IS_GOD(ch))
        return;

    print_ch(ch,
             "Your bare hand damage is %dd%d."
             "  Your maximum weapon weight is: %d pounds.\n\r",
             ch->damnodice, ch->damsizedice,
             str_app[GET_STR(ch)].wield_w);
    print_ch(ch, "Your hitroll and damroll are %d and %d respectively (including strength).\n\r\n\r",
             GET_HITROLL(ch)+str_app[GET_STR(ch)].tohit,
             GET_DAMROLL(ch)+str_app[GET_STR(ch)].todam);

    if((GET_MAX_LEVEL(ch) <= 14) && !IS_GOD(ch))
        return;

    print_ch(ch,"Apply to saving throws:  [%d against paralyzation]    [%d against rod]\n\r",
             ch->apply_saving_throw[0],
             ch->apply_saving_throw[1]);
    print_ch(ch,"-----------------------  [%d against petrification]   [%d against breath]\n\r",
             ch->apply_saving_throw[2],
             ch->apply_saving_throw[3]);
    print_ch(ch,"                         [%d against spell]\n\r\n\r",
             ch->apply_saving_throw[4]);

    if (!ch->affected.empty()) {
        send_to_char("\n\rAffecting Spells/Skills:\n\r------------------------\n\r", ch);
        for(aff = ch->affected.begin(); aff!= ch->affected.end(); aff++) {
            spell_info*	spell = spell_by_number((*aff)->type());

            print_ch(ch, "%-5.5s : '%s'\n\r",
                     spell ? spell->stype() : "Unknown",
                     spell_name((*aff)->type()));
        }
    }

    if (ch->affected_by) {
        send_to_char("\n\rAffects Summary:\n\r----------------\n\r", ch);
        snprintbit(ch->affected_by & ~(AFF_SNEAK | AFF_HIDE),affected_bits,buf,sizeof(buf));
        strncat(buf,"\n\r",sizeof(buf));
        send_to_char(buf, ch);
    }

    if((GET_MAX_LEVEL(ch) <= 19) && !IS_GOD(ch))
        return;

    /* immunities */
    send_to_char("\n\rYou are immune to:  ",ch);
    snprintbit(ch->immune, immunity_names, buf,sizeof(buf));
    strncat(buf,".\n\r",sizeof(buf));
    send_to_char(buf,ch);
    /* resistances */
    send_to_char("You are resistant to:  ",ch);
    snprintbit(ch->resist, immunity_names, buf,sizeof(buf));
    strncat(buf,".\n\r",sizeof(buf));
    send_to_char(buf,ch);
    /* Susceptible */
    send_to_char("You are susceptible to:  ",ch);
    snprintbit(ch->susc, immunity_names, buf,sizeof(buf));
    strncat(buf,".\n\r",sizeof(buf));
    send_to_char(buf,ch);
}

/* change a character's "short name"  the one that appears
   whenever they do anything */
void do_name(COMMAND_ARGS) {
    send_to_char("The name command has been replaced by \"set name\"\n\r",
                 ch);
}

void do_last(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    char_data* target;
    int	loaded;

    while((argument = one_argument(argument, name)) && *name) {
        loaded = 0;

        if(!(target = get_player(ch, name))) {
            if(!(target = LoadChar(NULL, name, READ_PLAYER))) {
                print_ch(ch, "%s: No Such Player\n\r", name);
                continue;
            }
            loaded = 1;
        }

        if(target == ch)
            print_ch(ch, "Have a little too much to drink last night?\n\r");
        else if(IS_GOD(target) && (GET_TRUST(ch) < target->invis_level))
            print_ch(ch, "Leave %s their privacy\n\r", GET_NAME(target));
        else if(target->desc) {
            if(CAN_SEE(ch, target))
                print_ch(ch, "%s is around right now.\n\r", GET_NAME(target));
            else
                print_ch(ch, "You seem to have seen %s around recently\n\r",
                         GET_NAME(target));
        } else if(!loaded)
            print_ch(ch, "%s is link dead\n\r", GET_NAME(target));
        else {
            print_ch(ch, "%s was last seen %s\r",
                     GET_NAME(target), ctime(&target->logon));
            if(IS_GOD(ch))
                print_ch(ch, " from %s\n\r", target->hostname.data());
        }

        if(loaded)
            delete target;
    }
}

void do_terrain (COMMAND_ARGS) {
    char buf[MAX_STRING_LENGTH];

    if (OUTSIDE(ch))
        strncpy(buf, "The terrain of this outdoor area is ",sizeof(buf));
    else
        strncpy(buf, "The terrain of this indoor area is ",sizeof(buf));


    switch (real_roomp(ch->in_room)->sector_type) {
    case SECT_INSIDE:
        strncat(buf, "inside",sizeof(buf));
        break;
    case SECT_CITY:
        strncat(buf, "city",sizeof(buf));
        break;
    case SECT_FIELD:
        strncat(buf, "field",sizeof(buf));
        break;
    case SECT_FOREST:
        strncat(buf, "forest",sizeof(buf));
        break;
    case SECT_HILLS:
        strncat(buf, "hills",sizeof(buf));
        break;
    case SECT_MOUNTAIN:
        strncat(buf, "mountain",sizeof(buf));
        break;
    case SECT_WATER_SWIM:
        strncat(buf, "water",sizeof(buf));
        break;
    case SECT_WATER_NOSWIM:
        strncat(buf, "river",sizeof(buf));
        break;
    case SECT_AIR:
        strncat(buf, "air",sizeof(buf));
        break;
    case SECT_UNDERWATER:
        strncat(buf, "underwater",sizeof(buf));
        break;
    case SECT_DESERT:
        strncat(buf, "desert",sizeof(buf));
        break;
    default:
        print_log("Illegal sector type in room %ld", ch->in_room);
        strncpy(buf, "Ack! Please report this room to a god, it's undefined",sizeof(buf));
        break;
    }
    strncat(buf, ".\n\r",sizeof(buf));
    send_to_char(buf, ch);
}


void do_diagnose(COMMAND_ARGS) {
    char_data *vict;
    char buffer[150];
    int percent;

    while(*argument == ' ')
        argument++;

    if(!*argument)
        vict = FindChar(ch->fighting);
    else
        vict = get_char_room_vis(ch, argument);

    if(vict) {
        if (GET_MAX_HIT(vict) > 0)
            percent = (100*GET_HIT(vict))/GET_MAX_HIT(vict);
        else
            percent = -1;	/* How could MAX_HIT be < 1?? */

        strncpy(buffer, PERS(vict, ch),sizeof(buffer));

        if (percent >= 100)
            strncat(buffer, " is in top form.\n\r",sizeof(buffer));
        else if (percent >= 75)
            strncat(buffer, " is barely scratched.\n\r",sizeof(buffer));
        else if (percent >= 50)
            strncat(buffer, " is weakening.\n\r",sizeof(buffer));
        else if (percent >= 40)
            strncat(buffer, " is wounded.\n\r",sizeof(buffer));
        else if (percent >= 30)
            strncat(buffer, " looks seriously injured.\n\r",sizeof(buffer));
        else if (percent >= 25)
            strncat(buffer, " looks very bad.\n\r",sizeof(buffer));
        else if (percent >= 0)
            strncat(buffer, " is in awful condition.\n\r",sizeof(buffer));
        else
            strncat(buffer, " is about to be welcomed to DIKU!!\n\r",sizeof(buffer));

        (void) CAP(buffer);
        send_to_char(buffer, ch);
    } else
        send_to_char("Who would you like to diagnose?\n\r", ch);
}

void delete_player(const char* name, char_data* ch) {
    char	path[256];
    char*	n = lower(name);

    snprintf(path, sizeof(path), "players.d/%c/%s", *n, n);
    if(unlink(path) && (errno != ENOENT)) {
        print_log("%s: %s", path, sys_errlist[errno]);
    }

    print_log("%s has been deleted", path);
    print_log("%s has been deleted", name);

    // blacklist the name
    MakeIllegalName(name);

    if(ch) {
        act("$n disappears in a slimy puff of smoke.",
            true, ch, NULL, NULL, TO_ROOM);
        send_to_char("You have been deleted.\n\r", ch);

        remove_char_from_legend_list(ch);
        remove_char_from_hero_list(ch);
        extract_char(ch);
    }
}

void do_delete(COMMAND_ARGS) {
    char_data*	target;

    if (IS_NPC(ch) || !ch->desc) {
        send_to_char("You pretend the world disappears.\n\r", ch);
        act("$n pretends the world disappears.",
            true, ch, NULL, NULL, TO_ROOM);
        return;
    }

    while(isspace(*argument))
        argument++;

    if(!*argument) {
        send_to_char("To delete yourself you must use \"delete yes\"\n\r", ch);
        return;
    } else if(!strcmp(argument, "yes")) {
        if(IS_AFFECTED(ch, AFF_CHARM))
            send_to_char("Suicide is no way to live.\n\r", ch);
        else
            delete_player(GET_IDENT(ch), ch);
    } else if(GET_TRUST(ch) < TRUST_IMP) {
        send_to_char("To delete yourself you must use \"delete yes\"\n\r", ch);
        return;
    } else if((target = get_player(ch, argument)) != 0)
        delete_player(argument, target);
    else
        delete_player(argument, NULL);
}

void do_keywords(COMMAND_ARGS) {
    room_data*	rp = real_roomp(ch->in_room);

    if(!rp->contents.empty()) {
        print_ch(ch, "Objects:\n\r");
        OBJ_IN_GDLIST(obj, rp->contents)
        if(CAN_SEE_OBJ(ch, obj))
            print_ch(ch, "%s -- %s", OBJ_NAME(obj), OBJ_DESC(obj));
        END;

        if(!rp->people.empty())
            print_ch(ch, "\n\r");
    }

    if(!rp->people.empty()) {
        print_ch(ch, "Mobiles:\n\r");
        CHAR_IN_GDLIST(targ, rp->people)
        if((ch != targ) && CAN_SEE(ch, targ))
            print_ch(ch, "%s -- %s\n\r", GET_IDENT(targ), GET_NAME(targ));
        END;
    }
}
