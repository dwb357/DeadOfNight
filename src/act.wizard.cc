/*************************************************************************
*  file: actwiz.c , Implementation of commands.           Part of DIKUMUD *
*  Usage : Wizard Commands.                                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998-9 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:45 $
*  $Revision: 1.184 $
************************************************************************* */

#include "config.h"
#include "structs.h"

#include <cstdio>
#include <cctype>
#if USE_stdlib
#include <cstdlib>
#endif
#if USE_unistd
#include <unistd.h>
#endif
#include <sys/time.h>
#include <malloc.h>

#include "comm.h"
#include "interp.h"
#include "cmdtab.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "heap.h"
#include "race.h"
#include "multiclass.h"
#include "constants.h"
#include "utility.h"
#include "act.h"
#include "modify.h"
#include "fight.h"
#include "spelltab.h"
#include "board.h"
#include "magicutils.h"
#include "spec.h"
#include "recept.h"
#include "util_str.h"
#include "find.h"
#include "sblock.h"
#include "periodic.h"
#include "spell_util.h"
#include "hero.h"
#include "util_mem.h"
#include "utils.h"
#include "util_time.h"
#include "util_num.h"
#include "weather.h"
#include "vnum.h"
#include "process.h"
#include "actor.h"
#include "shop.h"
#include "find.h"
#include "textfiles.h"
#include "opinion.h"

#ifdef __cplusplus
extern "C" {
#endif

    char* crypt(const char*, const char*);

#ifdef AUX

    FILE* popen(const char*, const char*);
#endif

#ifdef __cplusplus
};
#endif

/* forward declarations */
void CreateOneRoom(dword loc_nr);


void stop_all_followers(char_data *ch) {
    register char_data *i;

    EACH_CHARACTER(i) {
        if (i->master==ch->Ident())
            stop_follower(i, false);
    }
    END;
}

void trans_affects(char_data *from, char_data *to) {
    affected_type *af;

    while((af = from->affected) != NULL) {
        // form and stone fist should not persist across poly/tree/shift etc.
        //	if( af->type() == SKILL_FORM || af->type() == SPELL_STONE_FIST )
        //	  af->expire();
        //	else
        af->transfer(to, from);
    }
}

void do_reimburse(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    char_data *victim;
    int level;

    argument = one_argument(argument, name);

    if (*name) {
        if (!(victim = get_char_room_vis(ch, name))) {
            send_to_char("That player is not here.\n\r", ch);
            return;
        }
    } else {
        send_to_char("Reimburse who?\n\r", ch);
        return;
    }

    if (IS_NPC(victim)) {
        send_to_char("You can't reimburse an NPC.\n\r", ch);
        return;
    }

    level = GET_MAX_LEVEL(victim);

    give_reimb_items(victim, level);

    send_to_char("The gods take pity and reequip you.\n\r", victim);
    if(ch)
        send_to_char("You reequip them.\n\r", ch);

    do_save(victim, "", 69);
}

void give_reimb_items(char_data* ch, int level) {
    obj_data* obj;
    struct {
        int item, level;
    }
    *reimb,
    reimbs[] =
        {
            { OBJ_REIMB_SHIELD,	0 },	/* shield */
            { OBJ_REIMB_DAGGER,	0 },	/* dagger */
            { OBJ_REIMB_LIGHT,	0 },	/* light */
            { OBJ_REIMB_GLOVES,	0 },	/* gloves */
            { OBJ_REIMB_RING,	0 },	/* ring */
            { OBJ_REIMB_RING,	6 },	/* ring */
            { OBJ_REIMB_CROWN,	6 },	/* crown */
            { OBJ_REIMB_BOOTS,	6 },	/* boots */
            { OBJ_REIMB_ARMOR,	15 },	/* armor */
            { OBJ_REIMB_SLEEVES,	15 },	/* sleeves */
            { OBJ_REIMB_CLOAK,	15 },	/* cloak */
            { OBJ_REIMB_CLOAK,	25 },	/* cloak */
            { OBJ_REIMB_BELT,	25 },	/* belt */
            { OBJ_REIMB_TUNIC,	25 },	/* tunic */
            { OBJ_REIMB_LEGGINGS,	40 },	/* leggings */
            { OBJ_REIMB_BRACELET, 	40 },	/* bracelet */
            { OBJ_REIMB_BRACELET, 	40 },	/* bracelet */
            { OBJ_REIMB_THROW,	40 },	/* throw dagger */
            { OBJ_REIMB_CRYSTAL,	40 },	/* crystal */
            { -1,	-1 }	/* end of list marker */
        };

    for(reimb = reimbs ; reimb->level > -1 && reimb->level <= level ; reimb++)
        if((obj = make_object(reimb->item, VIRTUAL)) != 0)
            obj_to_char(obj, ch);
}

void do_auth(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    char buf[256];
    int done=FALSE;
    descriptor_data *d;
    int flag = -1;

    if (IS_NPC(ch))
        return;

    /* parse the argument */
    /* get char name */
    argument = one_argument(argument, name);

    while(*argument == ' ')
        argument++;

    if(!name[0]) {
        send_to_char("authorize <name> <yes|no|message>\n\r", ch);
        send_to_char("authorize list\n\r", ch);
        if(GET_TRUST(ch) >= TRUST_GOD)
            send_to_char("authorize all <yes|no|ask>\n\r", ch);
        return;
    } else if((GET_TRUST(ch) >= TRUST_GOD) && !strcmp(name, "all")) {
        one_argument(argument, name);

        if(is_abbrev(name, "yes")) {
            act("$n has authorized all new chars.",
                FALSE, ch, 0, 0, TO_LOG);
            AUTH_PLAYER = 0;
            flag = NEWBIE_START;
        } else if(is_abbrev(name, "no")) {
            act("$n has denied all new chars.",
                FALSE, ch, 0, 0, TO_LOG);
            AUTH_PLAYER = -1;
            flag = NEWBIE_AXE;
        } else if(is_abbrev(name, "ask")) {
            act("$n has turned on new character authorization.",
                FALSE, ch, 0, 0, TO_LOG);
            AUTH_PLAYER = 1;
            return;
        } else {
            send_to_char("usage: auth all <yes|no|ask>\n\r", ch);
            return;
        }
        name[0] = 0;
    } else if(is_abbrev(name, "list")) {
        name[0] = 0;
        flag = -2;
    } else if(is_abbrev(argument, "yes")) {
        flag = NEWBIE_START;
    } else if(is_abbrev(argument, "no")) {
        flag = NEWBIE_AXE;
    }

    /*
      search through descriptor list for player name
      */
    done = 0;

    EACH_DESCRIPTOR(d) {
        if((d->character) && d->character->name &&
                d->connected == CON_AUTH) {
            if(!name[0] || !str_cmp(GET_IDENT(d->character), name)) {
                done++;

                if(flag == -2) {
                    print_ch(ch, "%-20s: %s\n\r",
                             GET_REAL_NAME(d->character),
                             d->hostname.data());
                } else if(flag == -1) {
                    SEND_TO_Q(argument, d);
                    SEND_TO_Q("\n\r", d);
                    snprintf(buf, sizeof(buf), "do_auth: $n sent $N '%s'",
                             argument);
                    act(buf, TRUE, ch, 0, d->character, TO_LOG);
                } else if(flag == NEWBIE_START) {
                    d->auth_state = NEWBIE_START;
                    SEND_TO_Q("You have been accepted.  Press enter\n\r", d);
                    act("do_auth: $n allowed $N",
                        TRUE, ch, 0, d->character, TO_LOG);
                } else if(flag == NEWBIE_AXE) {
                    SEND_TO_Q("You have been denied.  Press enter\n\r", d);
                    d->auth_state = NEWBIE_AXE;
                    act("do_auth: $n denied $N",
                        TRUE, ch, 0, d->character, TO_LOG);
                }

                if(name[0])
                    break;
            }
        }
    }
    END;


    /*
      if not found, return error
      */
    if(!done)
        send_to_char("That player was not found.\n\r", ch);
}

void do_passwd(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH], npasswd[MAX_INPUT_LENGTH];
    char_data* player;
    char* ptr;

    /*
     *  sets the specified user's password.
     */
    if(IS_NPC(ch))
        return;

    /*
     *  get user's name:
     */
    half_chop(argument, name, npasswd);

    if(!*name && !*npasswd) {
        send_to_char("usage: chpwd [<name>] <passwd>\n\r", ch);
        return;
    }

    if(*npasswd) {
        if(GET_TRUST(ch) < TRUST_IMP) {
            send_to_char("try \"chpwd <passwd>\"\n\r", ch);
            return;
        }

        /*
        * see if they're in the game
        */
        if((player = get_player(NULL, name)) != 0) {
            send_to_char("They're in the game.  Chomp them first...\n\r", ch);
            return;
        }

        /*
        *   Look up character
        */
        if(!(player = LoadChar(0, name, READ_ALL))) {
            send_to_char("No such player\n\r", ch);
            return;
        }

        /*
        * Check if the guy should be doing this
        */
        if(GET_TRUST(ch) <= GET_TRUST(player)) {
            send_to_char("You can't do that!\n\r", ch);
            return;
        }
    } else if(IS_AFFECTED(ch, AFF_CHARM)) {
        send_to_char("You should wait till your in your right mind.\n\r", ch);
        return;
    } else {
        strncpy(npasswd, name,sizeof(npasswd));
        player = ch;
    }

    /*
     *  encrypt new password.
     */
    if((ptr = index(npasswd, ' ')) != NULL)
        *ptr = '\0';
    if (!*npasswd || strlen(npasswd) > 10) {
        send_to_char("Illegal password\n\r", ch);
        return;
    }

    player->password = crypt(npasswd, GET_NAME(ch));

    if(player != ch) {
        /*
        *   save char to file
        */
        SaveChar(NULL, player, player->in_room, 0);

        /*
        * and delete them from memory
        */
        delete player;
    }

    send_to_char("Changed\n\r", ch);
}

void do_instazone(COMMAND_ARGS) {
    char com, c, buf[80];
    int i, start_room, end_room, j, arg1, arg2, arg3;
    room_data *room;
    FILE *fp;


    if (IS_NPC(ch))
        return;

    /*
     *   read in parameters (room #s)
     */
    start_room = -1;
    end_room = -1;
    sscanf(argument, "%d%c%d", &start_room, &c, &end_room);

    if ((start_room == -1) || (end_room == -1)) {
        send_to_char("Instazone <start_room> <end_room>\n\r", ch);
        return;
    }

    fp = (FILE *)MakeZoneFile(ch);

    if (!fp) {
        send_to_char("Couldn't make file.. try again later\n\r", ch);
        return;
    }

    for (i = start_room; i<=end_room; i++) {
        room = real_roomp(i);
        if (room) {
            /*
             *  first write out monsters
             */
            CHAR_IN_CHARLIST(p, room->people)
            if (IS_NPC(p)) {
                com = 'M';
                arg1 = MobVnum(p);
                arg2 = mob_index[p->nr].number;
                arg3 = i;
                Zwrite(fp, com, 0, arg1, arg2, arg3, GET_NAME(p));
                for (j = 1; j<MAX_WEAR; j++) {
                    obj_data* item;
                    if ((item=FindObject(p->equipment[j]))) {
                        if (item->item_number >= 0) {
                            com = 'E';
                            arg1 = ObjVnum(item);
                            arg2 = obj_index[item->item_number].number;
                            arg3 = j;
                            strncpy(buf, OBJ_SHORT(item),sizeof(buf));
                            Zwrite(fp, com,1,arg1, arg2, arg3,
                                   buf);
                            RecZwriteObj(fp, item);
                        }
                    }
                }
                OBJ_IN_OBJLIST(o, p->carrying)
                if (o->item_number >= 0) {
                    com = 'G';
                    arg1 = ObjVnum(o);
                    arg2 = obj_index[o->item_number].number;
                    arg3 = 0;
                    Zwrite(fp, com, 1, arg1, arg2, arg3, OBJ_SHORT(o));
                    RecZwriteObj(fp, o);
                }
                END;
            }
            END;

            /*
             *  write out objects in rooms
             */
            OBJ_IN_OBJLIST(o, room->contents)
            if (o->item_number >= 0) {
                com = 'O';
                arg1 = ObjVnum(o);
                arg2 = obj_index[o->item_number].number;
                arg3 = i;
                Zwrite(fp, com, 0, arg1, arg2, arg3, OBJ_SHORT(o));
                RecZwriteObj(fp, o);
            }
            END;

            /*
             *  lastly.. doors
             */

            for (j = 0; j < 6; j++) {
                /*
                 *  if there is an door type exit, write it.
                 */
                if (room->dir_option[j]) {  /* is a door */
                    if (room->dir_option[j]->exit_info) {
                        com = 'D';
                        arg1 = i ;
                        arg2 = j;
                        arg3 = 0;
                        if (IS_SET(room->dir_option[j]->exit_info, EX_CLOSED)) {
                            arg3 = 1;
                        }
                        if (IS_SET(room->dir_option[j]->exit_info, EX_LOCKED)) {
                            arg3 = 2;
                        }
                        Zwrite(fp, com, 0, arg1, arg2, arg3, room->name);
                    }
                }
            }
        }
    }
    fclose(fp);

}


void do_highfive(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    char_data *tch;

    if(!argument) {
        send_to_char("Who do you wish to high five?\n\r", ch);
        return;
    }

    only_argument(argument, buf);

    if ((tch = get_char_room_vis(ch,buf)) == 0) {
        send_to_char("I don't see anyone here like that.\n\r", ch);
        return;
    }

    if(ch == tch) {
        if(IS_GOD(ch))
            act("Time stops as the world laughs at $n for highfiving $mself.",
                FALSE, ch, 0, tch, TO_WORLD_NOTVICT);
        else
            act("$n high fives $mself.", TRUE, ch, 0, tch, TO_ROOM);
        act("You high five yourself.", FALSE, ch, 0, tch, TO_CHAR);
    } else if (IS_GOD(tch) && IS_GOD(ch)) {
        act("Time stops for a moment as $n and $N high five.",
            FALSE, ch, 0, tch, TO_WORLD_NOTVICT);
        act("Time stops for a moment as you high five $N.",
            FALSE, ch, 0, tch, TO_CHAR);
        act("Time stops for a moment as $n high fives you.",
            FALSE, ch, 0, tch, TO_VICT);
    } else {
        act("$n gives you a high five.", TRUE, ch, 0, tch, TO_VICT);
        act("You give a hearty high five to $N.", TRUE, ch, 0, tch, TO_CHAR);
        act("$n and $N do a high five.", TRUE, ch, 0, tch, TO_NOTVICT);
    }
}

void do_rload(COMMAND_ARGS) {
    char i, fname[MAX_INPUT_LENGTH];
    int start= -1, end = -2;

    if (IS_NPC(ch))
        return;

    for (i = 0; *(argument + i) == ' '; i++)
        ;
    if (!*(argument + i)) {
        send_to_char("Load? Fine!  Load we must, But what?\n\r", ch);
        return;
    }

    if (sscanf(argument,"%d %d %s", &start, &end, fname) < 3)
        strncpy(fname, GET_IDENT(ch),sizeof(fname));

    if ((start <= end) && (start != -1) && (end != -2)) {
        RoomLoad(ch,start,end,fname);
    }
}


void do_rsave(COMMAND_ARGS) {
    char i, buf[256], fname[MAX_INPUT_LENGTH];
    int start= -1, end = -2;

    if (IS_NPC(ch))
        return;
    if (!IS_GOD(ch))
        return;

    for (i = 0; *(argument + i) == ' '; i++)
        ;
    if (!*(argument + i)) {
        send_to_char("Save? Fine!  Save we must, But what?\n\r", ch);
        return;
    }
    if (sscanf(argument,"%d %d %s", &start, &end, fname) < 3)
        strncpy(fname, GET_IDENT(ch),sizeof(fname));

    if(strchr(fname, '/')) {
        send_to_char("Sorry, the file name can not have a '/' in it.\n\r", ch);
        return;
    }

    if ((start <= end) && (start != -1) && (end != -2)) {
        snprintf(buf,sizeof(buf),"mv world/%s world/%s.bak", fname, fname);
        system(buf);
        RoomSave(ch,start,end, fname);
    }
}


void do_emote(COMMAND_ARGS) {
    char buf[MAX_STRING_LENGTH];

    /* if (IS_NPC(ch) && (cmd != 0))
       return; */

    if (apply_soundproof(ch)) {
        return;
    }


    while(isspace(*argument))
        argument++;

    if(!*argument)
        send_to_char("Yes.. But what?\n\r", ch);
    else {
        snprintf(buf,sizeof(buf),"~#c%ld %s", ch->Ident(), escape(argument));
        sub_write(buf, ch, FALSE, TO_ROOM);
        if(IS_SET(ch->flags, PLR_ECHO)) {
            snprintf(buf, sizeof(buf), "%s %s", GET_NAME(ch), escape(argument));
            sub_write(buf, ch, FALSE, TO_CHAR);
        } else
            send_to_char("Ok.\n\r", ch);
    }
}



void do_echo(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH + 3];

    while(isspace(*argument))
        argument++;

    if(!*argument || !IS_GOD(ch)) {
        send_to_char("use \"set echo\" instead\n\r", ch);
    } else {
        snprintf(buf,sizeof(buf),"%s\n\r", argument);
        if(!IS_SET(ch->flags, PLR_ECHO))
            send_to_room_except(buf, ch->in_room, ch);
        else
            send_to_room(buf,ch->in_room);
        send_to_char("Ok.\n\r", ch);
    }
}

void do_system(COMMAND_ARGS) {
    char buf[256];

    if (IS_NPC(ch))
        return;

    while(isspace(*argument))
        argument++;

    if(!*argument)
        send_to_char("That must be a mistake...\n\r", ch);
    else	{
        snprintf(buf,sizeof(buf),"\n\r%s\n\r", argument);
        send_to_all_regardless(buf);
    }
}



void do_trans(COMMAND_ARGS) {
    descriptor_data *i;
    char_data *victim;
    char buf[MAX_INPUT_LENGTH];
    dword target;

    if (IS_NPC(ch))
        return;

    only_argument(argument,buf);

    if (!*buf)
        send_to_char("Who do you wish to transfer?\n\r",ch);
    else if (str_cmp("all", buf)) {
        if (!(victim = get_char_vis_world(ch,buf, NULL)) ||
                (!IS_NPC(victim) && !CAN_SEE(ch,victim)))
            send_to_char("No-one by that name around.\n\r",ch);
        else if (GET_TRUST(ch) < GET_TRUST(victim))
            send_to_char("You failed.\n\r",ch);
        else {
            act("$n disappears with a loud bang!",
                FALSE, victim, 0, 0, TO_ROOM);
            target = ch->in_room;
            char_from_room(victim);
            char_to_room(victim,target);
            act("$n arrives with a blinding flash of green light.",
                FALSE, victim, 0, 0, TO_ROOM);
            act("$n has transferred you!",FALSE,ch,0,victim,TO_VICT);
            do_look(victim,"",15);
            send_to_char("Ok.\n\r",ch);
        }
    } else			/* Trans All */ {
        EACH_DESCRIPTOR(i) {
            if (i->character != ch && i->connected == CON_PLAYING) {
                victim = i->character;
                act("$n disappears with a loud bang!", FALSE, victim, 0, 0, TO_ROOM);
                target = ch->in_room;
                char_from_room(victim);
                char_to_room(victim,target);
                act("$n arrives with a blinding flash of green light.", FALSE, victim, 0, 0, TO_ROOM);
                act("$n has transferred you!",FALSE,ch,0,victim,TO_VICT);
                do_look(victim,"",15);
            }
        }
        END;

        send_to_char("Ok.\n\r",ch);
    }
}




void do_at(COMMAND_ARGS) {
    char command[MAX_INPUT_LENGTH], loc_str[MAX_INPUT_LENGTH];
    int loc_nr, location, original_loc;
    char_data *target_mob;
    obj_data *target_obj;

    if (IS_NPC(ch))
        return;

    half_chop(argument, loc_str, command);
    if (!*loc_str) {
        send_to_char("You must supply a room number or a name.\n\r", ch);
        return;
    }

    if (isdigit(*loc_str) && !strchr(loc_str, '.')) {
        loc_nr = atoi(loc_str);
        if (NULL==real_roomp(loc_nr)) {
            send_to_char("No room exists with that number.\n\r", ch);
            return;
        }
        location = loc_nr;
    } else if ((target_mob = get_char_vis(ch, loc_str)) != 0) {
        if (IS_NPC(target_mob))
            location = target_mob->in_room;
        else if (!CAN_SEE(ch,target_mob)) {
            send_to_char("No such creature or object around.\n\r", ch);
            return;
        } else
            location = target_mob->in_room;
    } else if ((target_obj=get_obj_vis_world(ch, loc_str, NULL)) != 0)
        if (target_obj->in_room != NOWHERE)
            location = target_obj->in_room;
        else {
            send_to_char("The object is not available.\n\r", ch);
            return;
        }
    else {
        send_to_char("No such creature or object around.\n\r", ch);
        return;
    }

    /* check for peeking */
    if (IS_SET(real_roomp(location)->room_flags, GOD_RM) &&
            (GET_TRUST(ch) < TRUST_LORD)) {
        send_to_char(
            "If they wanted you nosing around it wouldn't be GOD_ROOM, now would it?\n\r",
            ch);
        return;
    }

    if(!real_roomp(location)) {
        print_log("at %d: room doesn't exist", location);
        return;
    }

    /* a location has been found. */
    original_loc = ch->in_room;
    char_from_room(ch);
    char_to_room(ch, location);

    command_interpreter(ch, command, 0);

    /* check if the guy's still there */
    CHAR_IN_CHARLIST(target_mob, real_roomp(location)->people)
    if (ch == target_mob) {
        char_from_room(ch);
        char_to_room(ch, original_loc);
        break;
    }
    END;
}


void do_goto(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    int loc_nr, location;
    char_data *target_mob;
    obj_data *target_obj;
    room_data* rp;
    bool new_room = FALSE;

    if (IS_NPC(ch))
        return;

    if (!IS_GOD(ch)) {
        send_to_char("There's no place like home...there's no place like home!\n\r", ch);
        return;
    }

    only_argument(argument, buf);
    if (!*buf)	{
        send_to_char("You must supply a room number or a name or type goto home.\n\r", ch);
        return;
    }

    if (isdigit(*buf) && !strchr(buf, '.')) {
        loc_nr = atoi(buf);
        if (NULL==real_roomp(loc_nr)) {
            if (GET_TRUST(ch) < TRUST_CREATOR || loc_nr < 0) {
                send_to_char("No room exists with that number.\n\r", ch);
                return;
            } else {
#if HASH
#else
                if (loc_nr < WORLD_SIZE) {
#endif
                send_to_char("You form order out of chaos.\n\r", ch);
                CreateOneRoom(loc_nr);
                // the room we're going to is new
                new_room = TRUE;
#if HASH
#else

            } else {
                send_to_char("Sorry, that room # is too large.\n\r", ch);
                return;
            }
#endif

            }
        }
        /* a location has been found. */
        location = loc_nr;
    } else if (is_abbrev(buf,"home")) {
        location = GET_HOME(ch);
        if(!location)
            location = GET_HOME(ch) = ROOM_IMMORT_HOME;
        if(!real_roomp(location)) {
            send_to_char("Better create your home first bozo...\n\r", ch);
            return;
        }
    } else if ((target_mob = get_char_vis_world(ch, buf, NULL)) != 0) {
        location = target_mob->in_room;
    } else if ((target_obj = get_obj_vis_world(ch, buf, NULL)) != 0) {
        if (target_obj->in_room != NOWHERE)
            location = target_obj->in_room;
        else {
            send_to_char("The object is not available.\n\r", ch);
            send_to_char("Try where #.object to nail its room number.\n\r", ch);
            return;
        }
    } else {
        send_to_char("No such creature or object around.\n\r", ch);
        return;
    }

    if (!(rp = real_roomp(location))) {
        print_log("goto %d: room doesn't exist", location);
        return;
    }

    // if the room we're going to is a new room, make it an immortal room
    if (new_room)
        SET_BIT(rp->room_flags, IMMORT_RM);

    if (IS_SET(rp->room_flags, IMMORT_RM) &&
            (!IS_GOD(ch))) {
        send_to_char("Who do you think you are, an Immortal?\n\r", ch);
        return;
    }
    if (IS_SET(rp->room_flags, GOD_RM) &&
            (GET_TRUST(ch) < TRUST_IMP)) {
        send_to_char("Who do you think you are, an Implementor?\n\r", ch);
        return;
    }

    if(IS_SET(ch->flags, PLR_STEALTH)) {
        CHAR_IN_CHARLIST(v, real_roomp(ch->in_room)->people)
        if((ch != v) && !is_stealthy(v, ch)) {
            act("$n steps into the shadows.", FALSE, ch, 0, v, TO_VICT);
        }
        END;
    } else {
        act("$n steps into the shadows.", FALSE, ch, 0, 0, TO_ROOM);
    }

    if (ch->fighting)
        stop_fighting(ch);

    if(MOUNTED(ch))
        Dismount(ch, POSITION_STANDING);

    if(RIDDEN(ch))
        ThrowRider(ch, POSITION_STANDING);

    char_from_room(ch);
    char_to_room(ch, location);

    if(IS_SET(ch->flags, PLR_STEALTH)) {
        CHAR_IN_CHARLIST(v, real_roomp(ch->in_room)->people)
        if((ch != v) && !is_stealthy(v, ch)) {
            act("$n slowly fades into existence.", TRUE, ch, 0,v,TO_VICT);
        }
        END;
    } else {
        act("$n slowly fades into existence.", TRUE, ch, 0, 0, TO_ROOM);
    }

    do_look(ch, "",15);
}



void do_stat(COMMAND_ARGS) {
    affected_type *aff;
    obj_affected_type *at;
    char arg1[MAX_STRING_LENGTH];
    char buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
    char buf3[MAX_STRING_LENGTH];
    room_data *rm=0;
    char_data *k=0;
    obj_data  *j=0;
    char_data* tch;
    int i, virt;
    int i2, count;
    bool found;
    string_block	sb;

    only_argument(argument, arg1);

    count = 0;

    /* no argument */
    if (!*arg1) {
        send_to_char("Stats on who or what?\n\r",ch);
    } else if (!str_cmp("zone", arg1)) {
        rm = real_roomp(ch->in_room);
        zone_data* zone;
        if (rm->zone<0||rm->zone>=(int) zone_table.size()) {
            sb.append("You're somewhere funky, here is a less interesting place.\n\r");
            zone=&zone_table[0];
        } else
            zone=&zone_table[rm->zone];
        sb.append(zone->name);
        sb.append("\n\r");
        vector<reset_com, ptrfree>::iterator comm;
        for(comm = zone->cmd.begin(); comm != zone->cmd.end(); ++comm) {
            sb.printf("%c %d %d %d %d \n\r",
                      (*comm).command, (*comm).if_flag,
                      (*comm).arg1, (*comm).arg2, (*comm).arg3);
        }
    } else if (!str_cmp("room", arg1)) {
        /* stats on room */
        rm = real_roomp(ch->in_room);
        sb.printf("Room name: %s, Of zone: %d. V-Number: %ld, In room: %ld\n\r",
                  rm->name.data(), rm->zone, rm->number, ch->in_room);

        sb.append("Sector type: ");
        snprinttype(rm->sector_type,sector_types,buf,sizeof(buf));
        sb.append(buf);

        if(rm->specials) {
            for(SpecialProc* sp = rm->specials ; sp ; sp = sp->next) {
                sb.append("\n\rSpecial Proc: ");
                sb.append(sp->name);
            }
        } else
            sb.append("\n\rNo Special Proc");

        sb.append("\n\rRoom flags: ");
        snprintbit((unsigned long) rm->room_flags,room_bits,buf,sizeof(buf));
        sb.printf("  light: %d", rm->light);
        if(!IS_SET(rm->room_flags, INDOORS))
            sb.printf("+%d\n\r", ambient_light);
        else
            sb.append("\n\r");

        if (rm->tele_time > 0) {
            sb.printf("Ttime: %d  Ttarg: %d  Ttype: ",
                      rm->tele_time, rm->tele_targ);
            snprintbit(rm->tele_mask, tel_types, buf,sizeof(buf));
            sb.append(buf);
            sb.printf("  Tcnt: %d\n\r", rm->tele_cnt);
        }

        if(IS_SET(rm->room_flags, TUNNEL))
            sb.printf("MobLimit: %d\n\r", rm->moblim);

        sb.append("Description:\n\r");
        sb.append(rm->description);

        sb.append("Extra description keywords(s): ");
        if(rm->ex_descriptions.size()) {
            sb.append("\n\r");

            vector<extra_descr_data>::const_iterator desc;
            for(desc = rm->ex_descriptions.begin() ;
                    desc != rm->ex_descriptions.end() ;
                    desc++) {
                sb.append((*desc).keyword);
                sb.append("\n\r");
            }
            sb.append("\n\r");
        } else {
            sb.append("None\n\r");
        }

        sb.append("\n\r------- Chars present -------\n\r");
        CHAR_IN_CHARLIST(k, rm->people)
        if(CAN_SEE(ch, k)) {
            sb.append(GET_NAME(k));
            if(IS_NPC(k)) {
                if(IS_SET(k->mob_act, ACT_POLYSELF))
                    sb.printf(" (%s) (PC)\n\r",
                              GET_NAME(real_character(k)));
                else
                    sb.append("(MOB)\n\r");
            } else
                sb.append("(PC)\n\r");
        }
        END;

        if(!rm->lurkers.empty()) {
            sb.append("\n\r------- Lurkers present -------\n\r");
            CHAR_IN_CHARLIST(k, rm->lurkers)
            sb.append(GET_NAME(k));
            if(IS_NPC(k)) {
                if(IS_SET(k->mob_act, ACT_POLYSELF))
                    sb.printf(" (%s) (PC)\n\r",
                              GET_NAME(real_character(k)));
                else
                    sb.append("(MOB)\n\r");
            } else
                sb.append("(PC)\n\r");
            END;
        }

        if(rm->deaths.size()) {
            vector<mob_death>::iterator md;

            sb.append("\n\r------ Spirits Present ------\n\r");
            for(md = rm->deaths.begin() ; md != rm->deaths.end() ; ++md) {
                const char*	name = mob_index[real_mobile((*md).mob)].name;

                sb.printf("%2d - %5ld - %s\n\r", (*md).count, (*md).mob, name);
            }
        }

        sb.append("\n\r--------- Contents ----------\n\r");
        OBJ_IN_OBJLIST(j, rm->contents)
        sb.append(OBJ_NAME(j));
        sb.append("\n\r");
        END;

        sb.append("\n\r------- Exits defined -------\n\r");
        for (i = 0; i <= 5; i++) {
            if (rm->dir_option[i]) {
                sb.append("Direction ");
                sb.append(dirs[i]);
                sb.append("  Keyword:  ");
                if(rm->dir_option[i]->keyword)
                    sb.append(rm->dir_option[i]->keyword);
                else
                    sb.append("<NONE>");
                sb.append("\n\rDescription:\n\r");
                if(rm->dir_option[i]->general_description)
                    sb.append(rm->dir_option[i]->general_description);
                else
                    sb.append("UNDEFINED\n\r");
                snprintbit((unsigned long) rm->dir_option[i]->exit_info,
                          exit_bits,buf2,sizeof(buf2));
                sb.printf(
                    "Exit flag: %s \n\rKey no: %ld\n\rTo room (R-Number): %ld\n\r",
                    buf2, rm->dir_option[i]->key,
                    rm->dir_option[i]->to_room);
            }
        }
    } else if ((k = get_char_vis_world(ch, arg1, &count)) != 0) {
        /* mobile in world */
        snprinttype(k->sex, sex_types, buf,sizeof(buf));
        sb.append(buf);

        sb.printf(" %s - Name: '%s' [R-Number%d], In room [%ld]",
                  (!IS_NPC(k) ? "PC" : (!IS_MOB(k) ? "NPC" : "MOB")),
                  GET_NAME(k), k->nr, k->in_room);

        if(IS_SET(k->delete_flag, DELETE))
            sb.append(" DELETE");
        if(IS_SET(k->delete_flag, PROTECT))
            sb.append(" PROTECTED");
        if(IS_SET(k->delete_flag, HOUSED))
            sb.append(" HOUSED");

        sb.append("\n\r");

        sb.printf("Unique ID: #c%ld\n\r", k->Ident());

        if (!IS_MOB(k))
            sb.printf("File version: %d", k->file_version);

        sb.append("\n\rShort description: ");
        sb.append(k->short_descr.length() ? k->short_descr.data() : "None");
        sb.append("\n\r");

        sb.append("Title: ");
        sb.append(k->title.length() ? k->title.data() : "None");
        sb.append("\n\r");

        sb.append("Long description: ");
        sb.append((k->long_descr.length() ? k->long_descr.data() : "None"));
        sb.append("\n\r");

        sb.append("Description:\n\r");
        sb.append((k->description.length() ? k->description.data() : "None"));
        sb.append("\n\r");

        sb.append("Local sounds: ");
        sb.append(k->sounds.length() ? k->sounds.data() : "None");
        sb.append("\n\r");

        sb.append("Distant sounds: ");
        sb.append((k->distant_snds.length() ? k->distant_snds.data() : "None"));
        sb.append("\n\r");

        sb.append("Class: ");
        snprintbit(k->clss,pc_class_types, buf,sizeof(buf));
        sb.append(buf);

        sb.printf("\n\rLevel [M:%2d C:%2d W:%2d T:%2d P:%2d D:%2d S:%2d R:%2d H:%2d B:%2d]",
                  k->level[0], k->level[1],
                  k->level[2], k->level[3],
                  k->level[4], k->level[5],
                  k->level[6], k->level[7],
                  k->level[8], k->level[9]);

        sb.printf("\n\rMax   [M:%2d C:%2d W:%2d T:%2d P:%2d D:%2d S:%2d R:%2d H:%2d B:%2d]\n\r",
                  k->high_level[0], k->high_level[1],
                  k->high_level[2], k->high_level[3],
                  k->high_level[4], k->high_level[5],
                  k->high_level[6], k->high_level[7],
                  k->high_level[8], k->high_level[9]);

        sb.printf("\n\rAlign[%d]  Chosen Align[%d]  Practices[%d]\n\r",
                  GET_ALIGNMENT(k),
                  GET_CHOSEN_ALIGNMENT(k), k->spells_to_learn);

        sb.printf("Birth:  %s\r", ctime(&k->birth));
        sb.printf("Logon:  %s\r", ctime(&k->logon));
#if 0
#define SECSPERMIN	60
#define SECSPERHOUR	(60 * SECSPERMIN)
#define	SECSPERDAY	(24 * SECSPERHOUR)

        if(k->played > SECSPERDAY)
            sb.printf("Played: %d days, %d:%02d hours\n\r",
                      k->played / SECSPERDAY,
                      k->played % SECSPERDAY / SECSPERHOUR,
                      k->played % SECSPERHOUR / SECSPERMIN);
        else
            sb.printf("Played: %d days, %d:%02d hours\n\r",
                      k->played / SECSPERDAY,
                      k->played % SECSPERDAY / SECSPERHOUR,
                      k->played % SECSPERHOUR / SECSPERMIN);
#endif

        sb.printf("Age: %d Years,  %d Months,  %d Days,  %d Hours\n\r",
                  age(k).year, age(k).month, age(k).day, age(k).hours);

        sb.printf("Height [%d]cm  Weight [%d]pounds \n\r",
                  GET_HEIGHT(k), GET_WEIGHT(k));

        sb.printf("Str:[%d]  Int:[%d]  Wis:[%d]  Dex:[%d]  Con:[%d]\n\r",
                  GET_STR(k),
                  GET_INT(k),
                  GET_WIS(k),
                  GET_DEX(k),
                  GET_CON(k) );

        sb.printf("Mana: %d/%d+%d  Hit: %d/%d+%d  Move: %d/%d+%d\n\r",
                  GET_MANA(k),mana_limit(k),mana_gain(k),
                  GET_HIT(k),hit_limit(k),hit_gain(k),
                  GET_MOVE(k),move_limit(k),move_gain(k) );

        sb.printf("AC:[%d(%d)]  Coins: [%ld]  Exp: [%ld]",
                  GET_AC(k), GET_RAW_AC(k),
                  GET_GOLD(k),
                  GET_EXP(k) );
        if(IS_PC(k))
            sb.printf("  Bank: [%ld]", GET_BANK(k));

        sb.printf("\n\rHitroll:[%d]  Damroll:[%d]  Str:[%d/%d]\n\r",
                  k->hitroll + str_app[GET_STR(k)].tohit,
                  k->damroll + str_app[GET_STR(k)].todam,
                  str_app[GET_STR(k)].tohit,
                  str_app[GET_STR(k)].todam );

        sb.append("Default position: ");
        snprinttype((k->default_pos),position_types,buf,sizeof(buf));
        sb.append(buf);
        sb.append("  Position: ");
        snprinttype(GET_POS(k),position_types,buf,sizeof(buf));
        sb.append(buf);
        sb.append("  Fighting: ");
        if(!k->fighting)
            sb.append("Nobody");
        else if(!(tch = FindChar(k->fighting)))
            sb.append("Absent");
        else
            sb.append(GET_NAME(tch));
        sb.append("\n\r");

        if (k->desc) {
            sb.append("Connected: ");
            snprinttype(k->desc->connected,connected_types,buf2,sizeof(buf2));
            sb.append(buf2);

            sb.append("  From: ");
            sb.append("Connected from: ");
            if(k->desc->hostname)
                sb.append(k->desc->hostname);
            else
                sb.append("nowhere!!");
            sb.append("\n\r");
        }

        sb.append("NPC flags: ");
        snprintbit(k->mob_act,action_bits,buf2,sizeof(buf2));
        sb.append(buf2);

        sb.append("\n\rPC flags: ");
        if(GET_TRUST(ch) < TRUST_LORD)
            snprintbit(k->flags & ~PLR_LOGALL, player_bits, buf2,sizeof(buf2));
        else
            snprintbit(k->flags,player_bits,buf2,sizeof(buf2));
        sb.append(buf2);

        sb.printf("\n\rTimer [%d]\n\r", k->timer);

        if (IS_MOB(k)) {
            if(k->specials) {
                for(SpecialProc* sp = k->specials ; sp ; sp = sp->next) {
                    sb.append("Special Proc: ");
                    sb.append(sp->name);
                    sb.append("\n\r");
                }
            } else
                sb.append("No Special Proc\n\r");
        }

        sb.append("Damage:  BHD: ");
        sb.printf("%dd%d", k->damnodice, k->damsizedice);

        {
            obj_data* eq;

            if((eq = FindObject(k->equipment[WEAR_ONHAND])) != NULL &&
                    eq->type_flag == ITEM_WEAPON) {
                sb.printf("  Weapon: %s for %ldd%ld ",
                          attack_hit_text[eq->value[3]].plural,
                          eq->value[1], eq->value[2]);
            }

            if((eq = FindObject(k->equipment[WEAR_OFFHAND])) &&
                    eq->type_flag == ITEM_WEAPON &&
                    k->skills && k->skills[SKILL_DUAL_WIELD].learned > 0) {
                sb.printf("  Offhand: %s for %ldd%ld ",
                          attack_hit_text[eq->value[3]].plural,
                          eq->value[1], eq->value[2]);
            }
        }

        sb.printf("  SPD: %d\n\r", k->mult_att);

        sb.printf("Carried weight: %d   Carried items: %d\n\r",
                  IS_CARRYING_W(k),
                  IS_CARRYING_N(k) );

        sb.printf("Items in inventory: %d  ", k->carrying.size());

        for(i=1,i2=0;i<MAX_WEAR;i++)
            if (k->equipment[i])
                i2++;
        sb.printf("Items in equipment: %d\n\r", i2);

        sb.printf("Apply saving throws: [%d] [%d] [%d] [%d] [%d]\n\r",
                  k->apply_saving_throw[0],
                  k->apply_saving_throw[1],
                  k->apply_saving_throw[2],
                  k->apply_saving_throw[3],
                  k->apply_saving_throw[4]);

        if(IS_PC(k))
            sb.printf("Thirst: %d, Hunger: %d, Drunk: %d\n\r",
                      k->conditions[THIRST],
                      k->conditions[FULL],
                      k->conditions[DRUNK]);

        {
            char_data* leader = FindChar(k->master);
            sb.printf("Master is '%s'\n\r",
                      (leader ? GET_NAME(leader) : "NOBODY"));
            sb.append("Followers are:");
            EACH_FOLLOWER(k, fol)
            if(CAN_SEE(k, fol)) {
                sb.append("\n\r    ");
                sb.append(GET_NAME(fol));
            }
            END
        }

        /* immunities */
        sb.append("\n\r\n\rImmune to: ");
        snprintbit(k->immune, immunity_names, buf,sizeof(buf));
        sb.append(buf);

        /* resistances */
        sb.append("\n\rResistant to: ");
        snprintbit(k->resist, immunity_names, buf,sizeof(buf));
        sb.append(buf);

        /* Susceptible */
        sb.append("\n\rSusceptible to: ");
        snprintbit(k->susc, immunity_names, buf,sizeof(buf));
        sb.append(buf);

        /*  race, action pointer */
        sb.append("\n\rRace: ");
        sb.append(GET_RACE_NAME(k));

        /* Showing the bitvector */
        sb.append("\n\rAffected by: ");
        snprintbit(k->affected_by,affected_bits,buf,sizeof(buf));
        sb.append(buf);
        sb.append("\n\r");

        /* Routine to show what spells a char is affected by */
        if (k->affected) {
            sb.append(
                "\n\rAffecting Spells/Skills:\n\r------------------------\n\r");
            for(aff = k->affected; aff; aff = aff->next()) {
                spell_info*	spell = spell_by_number(aff->type());

                sb.printf("%5.5s: '%s'\n\r",
                          spell ? spell->stype() : "spell?",
                          spell_name(aff->type()));

                if(aff->mana_cost()) {
                    char_data* caster = aff->caster();
                    sb.printf("     Mana: %d  Caster: %s\n\r",
                              aff->mana_cost(),
                              caster ? GET_NAME(caster) : "disconnected...");
                } else if(aff->caster()) {
                    char_data* caster = aff->caster();
                    sb.printf("     Caster: %s\n\r",
                              caster ? GET_NAME(caster) : "disconnected...");
                }
                if(aff->duration()) {
                    if(spell && spell->type() == SPELL_TYPE_SONG) {
                        sb.printf("     Expires in %ld pulses\n\r",
                                  aff->when() - pulse);
                    } else {
                        sb.printf("     Expires in %ld hours\n\r",
                                  aff->duration());
                    }

                }
                for(i = 0 ; i < aff->count() ; ++i) {
                    switch(aff->location(i)) {
                    case APPLY_NONE:
                        break;

                    case APPLY_RESIST:
                    case APPLY_SUSC:
                    case APPLY_IMMUNE:
                        snprintbit(aff->modifier(i), immunity_names, buf2,sizeof(buf2));
                        sb.printf("     %s to %s\n\r",
                                  apply_types[(int) aff->location(i)], buf2);
                        break;

                    default:
                        sb.printf("     Modifies %s by %ld points\n\r",
                                  apply_types[aff->location(i)], aff->modifier(i));
                        break;
                    }
                    if(aff->bitvector(i)) {
                        sb.append("     Bits Set: ");
                        snprintbit(aff->bitvector(i),affected_bits,buf,sizeof(buf));
                        sb.append(buf);
                        sb.append("\n\r");
                    }
                }
            }
        }
    } else if ((j = get_obj_vis_world(ch, arg1, &count)) != 0) {
        virt = ObjVnum(j);
        sb.printf(
            "Object name: [%s], R-number: [%ld], V-number: [%d] Item type: ",
            OBJ_NAME(j), j->item_number, virt);
        snprinttype(GET_ITEM_TYPE(j),item_types,buf2,sizeof(buf2));
        sb.append(buf2);
        sb.append("\n\r");

        sb.printf("Unique ID: #o%ld\n\r", j->Ident());

        sb.printf("Short description: %s\n\rLong description:\n\r%s\n\r",
                  (OBJ_SHORT(j) ? OBJ_SHORT(j) : "None"),
                  (OBJ_DESC(j) ? OBJ_DESC(j) : "None") );

        if(GET_TRUST(ch) >= TRUST_IMP)
            sb.printf("Loader: %s\n\r", j->loader.data());

        if(j->ex_descriptions.size()) {
            sb.append("Extra description keyword(s):\n\r----------\n\r");
            vector<extra_descr_data>::const_iterator desc;
            for(desc = j->ex_descriptions.begin() ;
                    desc != j->ex_descriptions.end() ;
                    desc++) {
                sb.append((*desc).keyword);
                sb.append("\n\r");
            }
            sb.append("----------\n\r");
        } else {
            strncpy(buf,"Extra description keyword(s): None\n\r",sizeof(buf));
            sb.append(buf);
        }

        sb.append("Can be worn on: ");
        snprintbit(j->wear_flags,wear_bits,buf,sizeof(buf));
        sb.append(buf);
        sb.append("\n\r");

        sb.append("Extra flags: ");
        snprintbit(j->extra_flags,extra_bits,buf,sizeof(buf));
        sb.append(buf);

        sb.printf("\n\rLevel: %d  ", j->level);

        sb.append("Restrs: ");
        snprintbit(j->rest_flags, rest_bits, buf,sizeof(buf));
        sb.append(buf);
        sb.append("\n\r");

        sb.printf(
            "Weight: %ld, Value: %ld, Cost/day: %ld, Timer: %ld, CWeight: %ld\n\r",
            j->weight,j->cost,
            j->cost_per_day,  j->timer,
            j->cont_weight);

        if(room_of_object(j) != NOWHERE)
            sb.printf("In room: %d", room_of_object(j));
        else
            sb.append("In room: NOWHERE");

        char_data* carrier;
        obj_data* container;
        if((carrier=FindChar(j->carried_by)))
            sb.printf("  Carried by: %s", GET_NAME(carrier));

        else if((carrier=FindChar(j->equipped_by)))
            sb.printf("  Equipped by: %s", GET_NAME(carrier));

        else if((container=FindObject(j->in_obj)))
            sb.printf("  In object: %s", fname(OBJ_NAME(container)));

        else
            sb.append("  On floor");

        sb.append("\n\r");

        switch (j->type_flag) {
        case ITEM_LIGHT:
            sb.printf(
                "Colour: [%ld]\n\rType: [%ld]\n\rHours: [%ld]\n\rIntensity: [%ld]\n\r",
                j->value[0],
                j->value[1],
                j->value[2],
                j->value[3]);
            break;
        case ITEM_SCROLL:
        case ITEM_POTION:
            sb.printf("Level: %ld  Spells: %s, %s, %s",
                      j->value[0],
                      j->value[1] > 1
                      ? spell_name(j->value[1]) : "none",
                      j->value[2] > 1
                      ? spell_name(j->value[2]) : "none",
                      j->value[3] > 1
                      ? spell_name(j->value[3]) : "none");
            break;
        case ITEM_WAND:
        case ITEM_STAFF:
            sb.printf("Level: %ld\n\rSpell: %s\n\rCharges: %ld/%ld",
                      j->value[0],
                      spell_name(j->value[3]),
                      j->value[2],
                      j->value[1]);
            break;
        case ITEM_WEAPON :
            sb.printf("Damage: %s for %ldd%ld ",
                      attack_hit_text[j->value[3]].plural,
                      j->value[1], j->value[2]);
            break;
        case ITEM_FIREWEAPON:
            sb.printf("Strength to draw: %ld\n\rMax range/Todam: %ld\n\rType: %ld",
                      j->value[0],
                      j->value[2],
                      j->value[3]);
            break;
        case ITEM_MISSILE:
            sb.printf("Percentage chance of breaking: %ld\n\rDamage: %ldD%ld\n\rType: %ld",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]);
            break;
        case ITEM_ARMOR :
            sb.printf("AC-apply: [%ld]\n\rFull Strength: [%ld]",
                      j->value[0],
                      j->value[1]);

            break;
        case ITEM_TRAP :
            sb.printf("effect flags: %ld, att type: %ld, damage level: %ld, charges: %ld",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]);
            break;
        case ITEM_CONTAINER :
            sb.printf("Max-contains: %ld\n\rLocktype: %ld\n\rKey: %ld\n\rCorpse: %s",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]?"Yes":"No");
            break;
        case ITEM_DRINKCON :
            snprinttype(j->value[2],drinknames,buf2,sizeof(buf2));
            sb.printf(
                "Max-contains: %ld\n\rContains: %ld\n\rPoisoned: %ld\n\rLiquid: %s",
                j->value[0],
                j->value[1],
                j->value[3],
                buf2);
            break;
        case ITEM_NOTE :
            sb.printf("Tongue: %ld", j->value[0]);
            break;
        case ITEM_KEY :
            sb.printf("Keytype: %ld", j->value[0]);
            break;
        case ITEM_FOOD :
            sb.printf("Makes full: %ld\n\rPoisoned: %ld",
                      j->value[0],
                      j->value[3]);
            break;
        case ITEM_INSTRUMENT:
            snprinttype(j->value[0], instrument_types, buf2,sizeof(buf2));
            sb.printf("Type: %s\n\rStatus: %d/%d",
                      buf2, j->value[1], j->value[2]);
            break;
        default:
            sb.printf("Values 0-3: [%ld] [%ld] [%ld] [%ld]",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]);
            break;
        }

        if(j->specials) {
            for(SpecialProc* sp = j->specials ; sp ; sp = sp->next) {
                sb.append("\n\rSpecial Proc: ");
                sb.append(sp->name);
            }
            sb.append("\n\r");
        } else
            sb.append("\n\rNo Special Proc\n\r");

        if(!j->contains.empty()) {

            sb.append("Contains :\n\r");
            OBJ_IN_OBJLIST(obj, j->contains) {
                sb.append(fname(OBJ_NAME(obj)));
                sb.append("\n\r");
            }
            END;
        } else
            sb.append("Contains: Nothing\n\r");

        found = FALSE;
        for(at = j->affected, i=0 ; i<MAX_OBJ_AFFECT ; at++, i++) {
            if((at->location != APPLY_NONE) && (at->modifier != 0)) {
                if (!found) {
                    sb.append("Can affect char:\n\r");
                    found = TRUE;
                }

                snprinttype(at->location,apply_types,buf2,sizeof(buf2));
                switch(at->location) {
                case APPLY_SPELL: {
                        snprintbit(at->modifier, affected_bits, buf3,sizeof(buf3));
                        sb.printf("    Affects: %s By %s\n\r", buf2, buf3);
                    }
                    break;

                case APPLY_WEAPON_SPELL:
                case APPLY_EAT_SPELL: {
                        sb.printf("    Affects: %s By %s\n\r", buf2,
                                  spell_name(at->modifier));
                    }
                    break;

                case APPLY_RESIST:
                case APPLY_IMMUNE:
                case APPLY_SUSC: {
                        snprintbit(at->modifier, immunity_names, buf3,sizeof(buf3));
                        sb.printf("    Affects: %s By %s\n\r", buf2, buf3);
                    }
                    break;

                default:
                    sb.printf("    Affects: %s By %ld\n\r", buf2,
                              at->modifier);
                }
            }
        }
    } else {
        sb.append("No mobile or object by that name in the world\n\r");
    }

    sb.page_string(ch);
}


void do_viewfile(COMMAND_ARGS) {
    char namefile[MAX_INPUT_LENGTH];
    char bigbuf[32000];

    only_argument(argument, namefile);
    if(!strcmp(namefile,"bug"))
        file_to_string(BUG_FILE,bigbuf, sizeof(bigbuf));
    else if(!strcmp(namefile,"idea"))
        file_to_string(IDEA_FILE,bigbuf, sizeof(bigbuf));
    else if(!strcmp(namefile,"typo"))
        file_to_string(TYPO_FILE,bigbuf, sizeof(bigbuf));
    else {
        send_to_char("Usage:  viewfile [bug | typo | idea].\n\r", ch);
        return;
    }

    page_string(ch->desc,bigbuf,1);
}


void do_set(COMMAND_ARGS) {
    char field[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH], parmstr[MAX_INPUT_LENGTH], buf2[MAX_INPUT_LENGTH], str[MAX_INPUT_LENGTH];
    char_data *mob;
    command_info* command;
    int parm, parm2;

    if (IS_NPC(ch))
        return;

    if (!*argument) {
        send_to_char("Usage: @set <field> <char> <value>\n\r", ch);
        return;
    }

    argument = one_argument(argument, field);
    argument = one_argument(argument, name);
    argument = one_argument(argument, parmstr);

    if (is_abbrev(field,"help")) {
        send_to_char(
            "Use one of these fields:\n\r"
            "  startlev, startgold, chaos, disaster, align,\n\r"
            "  c_align, class, exp, level, sex, race, hitpts, mhitpts, board,\n\r"
            "  tohit, todam, armorclass, bank, gold, practice, age, str, int,\n\r"
            "  wis, dex, con, peaceful, mana, mmana, thirst, hunger, drunk,\n\r"
            "  home, delete, damnodice, damsizedice, move, mmove, help\n\r", ch);
        return;
    }

    if (is_abbrev(field,"chaos")) {
        CHAOS = atoi(name);
        if(CHAOS==1) {
            send_to_char("Chaos Night variables set.  This will turn on auto-restore for deaths,\n\r", ch);
            send_to_char("and in the future, it will undoubtedly do more.\n\r", ch);
            log("Chaos variables turned on.");
        }
        if(CHAOS==0) {
            send_to_char("Chaos Night variables inactivated.\n\r", ch);
            log("Chaos variables turned off.");
        }
        return;
    }
    if (is_abbrev(field,"startlev")) {
        START_LEVEL=atoi(name);
        print_ch(ch, "The womb will now give experience up to level %d.\n\r",
                 START_LEVEL);
        return;
    }
    if (is_abbrev(field,"startgold")) {
        START_GOLD=atoi(name);
        print_ch(ch, "The womb will now give %d coins.\n\r", START_GOLD);
        return;
    }
    if (is_abbrev(field,"disaster")) {
        DISASTER=atoi(name);
        if(DISASTER==1)
            send_to_char("A natural disaster will occur at 11am game time.\n\r",ch);
        return;
    }

    if ((mob = get_char_vis(ch, name)) == NULL) {
        send_to_char("I don't see that person here\n\r",ch);
        return;
    }

    if (is_abbrev(field,"alignment")) {
        GET_ALIGNMENT(mob) = atoi(parmstr);
    } else if (is_abbrev(field,"c_alignment")) {
        parm = atoi(parmstr);
        if (parm > 350) {
            parm = 1000;
            send_to_char("You make them a minion of Goodness.\n\r", ch);
        } else if (parm < -350) {
            parm = -1000;
            send_to_char("You make them a minion of Evil.\n\r",ch);
        } else  {
            parm = 0;
            send_to_char("You make them a minion of Neutrality.\n\r",ch);
        }
        mob->c_alignment = parm;
    } else if (is_abbrev(field,"class")) {
        mob->clss = atoi(parmstr);
    } else if (is_abbrev(field,"experience")) {
        GET_EXP(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "level")) {
        parm = atoi(parmstr);
        argument=one_argument(argument, parmstr);
        sscanf(parmstr,"%s", str);

        if(is_abbrev(str, "all"))
            parm2 = -1;
        else if((parm2 = search_block(str, pc_class_types, FALSE)) < 0) {
            send_to_char("Usage: @set level <char> <level> <class>\n\r", ch);
            send_to_char("Where <class> is an abbreviation for a valid class, or the word all\n\r", ch);
            return;
        }

        if (IS_PC(mob) && (GET_TRUST(mob) > GET_TRUST(ch) && (ch != mob))) {
            print_ch(ch, "%s just tried to change your level.\n\r", mob);
            return;
        }

        if(parm2 == -1) {
            for (parm2 = 0; parm2 <= MAX_LEVEL_IND; parm2++)
                GET_LEVEL(mob, parm2) = parm;
        } else
            GET_LEVEL(mob, parm2) = parm;

        SET_MAX_LEVEL(mob);
        SET_MOB_LEVEL(mob);
        update_speed(mob);
    } else if (is_abbrev(field, "sex")) {
        if (is_number(parmstr)) {
            GET_SEX(mob) = atoi(parmstr);
        } else {
            send_to_char("argument must be a number\n\r", ch);
        }
    } else if (is_abbrev(field, "race")) {
        if (is_number(parmstr)) {
            parm = atoi(parmstr);
            if(parm > MAX_RACE || parm < 0) {
                send_to_char("Look pal...lets not get Silly!\n\r",ch);
                parm = RACE_RODENT;
            }
            GET_RACE(mob) = parm;
            mob->immune = 0;
            mob->resist = 0;	/* Remove imm's etc. for the race */
            mob->susc = 0;
            SetRacialAttribs(mob);
            send_to_char("Make sure you make your target rewear their eq to reset any affects from eq.\n\r",ch);
        } else {
            send_to_char("argument must be a number\n\r", ch);
        }
    } else if (is_abbrev(field, "hitpts")) {
        GET_HIT(mob) = atoi(parmstr);
        update_pos(mob);
        update_regens(mob, updateHP);
    } else if (is_abbrev(field, "mhitpts")) {
        mob->max_hit = atoi(parmstr);
        update_pos(mob);
        update_regens(mob, updateHP);
    } else if (is_abbrev(field, "tohit")) {
        mob->damroll=atoi(parmstr);
    } else if (is_abbrev(field, "todam")) {
        mob->damroll=atoi(parmstr);
    } else if (is_abbrev(field, "armorclass")) {
        mob->armor = atoi(parmstr);
    } else if (is_abbrev(field, "bank")) {
        GET_BANK(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "gold")) {
        GET_GOLD(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "prac")) {
        mob->spells_to_learn = atoi(parmstr);
    } else if (is_abbrev(field, "age")) {
        mob->birth -= SECS_PER_MUD_YEAR*atoi(parmstr);
    } else if (is_abbrev(field, "str")) {
        mob->abilities.str = atoi(parmstr);
    } else if (is_abbrev(field, "int")) {
        mob->abilities.intel = atoi(parmstr);
    } else if (is_abbrev(field, "wis")) {
        mob->abilities.wis = atoi(parmstr);
    } else if (is_abbrev(field, "dex")) {
        mob->abilities.dex = atoi(parmstr);
    } else if (is_abbrev(field, "con")) {
        mob->abilities.con = atoi(parmstr);
    } else if (is_abbrev(field, "peaceful")) {
        PeacefulFlag = atoi(parmstr);

    } else if (is_abbrev(field, "mana")) {
        mob->mana     = atoi(parmstr);
        update_regens(mob, updateMana);
    } else if (is_abbrev(field, "mmana")) {
        mob->max_mana = atoi(parmstr);
        update_regens(mob, updateMana);
    } else if (is_abbrev(field, "move"))   {
        mob->move = atoi(parmstr);
        update_regens(mob, updateMove);
    } else if (is_abbrev(field, "mmove"))  {
        mob->max_move = atoi(parmstr);
        update_regens(mob, updateMove);
    } else if (is_abbrev(field, "thirst")) {
        mob->conditions[THIRST] = atoi(parmstr);
    } else if (is_abbrev(field, "hunger")) {
        mob->conditions[FULL] = atoi(parmstr);
    } else if (is_abbrev(field, "drunk")) {
        mob->conditions[DRUNK] = atoi(parmstr);
    } else if (is_abbrev(field, "home")) {
        GET_HOME(mob) = atoi(parmstr);
    } else if (is_abbrev(field, "damnodice")) {
        parm = atoi(parmstr);
        if(parm > 0 && parm <=100)
            mob->damnodice = parm;
        else
            send_to_char("Your magic is not strong enough.\n\r",ch);
    } else if (is_abbrev(field, "damsizedice")) {
        parm = atoi(parmstr);
        if(parm > 0 && parm <=100)
            mob->damsizedice = parm;
        else
            send_to_char("Your magic is not strong enough.\n\r",ch);
    } else if (is_abbrev(field, "delete")) {
        if(IS_MOB(mob))
            send_to_char("You can't do this to a mob!\n\r", ch);
        else {
            sscanf(parmstr, "%s", buf2);
            if (is_abbrev(buf2, "delete")) {
                if(IS_SET(mob->delete_flag, PROTECT)) {
                    send_to_char("This character is protected, you must remove the protect flag first.\n\r", ch);
                    return;
                } else if(IS_SET(mob->delete_flag, DELETE)) {
                    REMOVE_BIT(mob->delete_flag, DELETE);
                    send_to_char("Delete flag removed.\n\r", ch);
                } else {
                    SET_BIT(mob->delete_flag, DELETE);
                    send_to_char("Delete flag set.\n\r", ch);
                }
            } else if (is_abbrev(buf2, "protect")) {
                if(IS_SET(mob->delete_flag, PROTECT)) {
                    REMOVE_BIT(mob->delete_flag, PROTECT);
                    send_to_char("Protect flag removed.\n\r", ch);
                } else {
                    SET_BIT(mob->delete_flag, PROTECT);
                    REMOVE_BIT(mob->delete_flag, DELETE);
                    send_to_char("Protect flag set.\n\r", ch);
                }
            } else if(is_abbrev(buf2, "housed")) {
                if(IS_SET(mob->delete_flag, HOUSED)) {
                    REMOVE_BIT(mob->delete_flag, HOUSED);
                    send_to_char("Housed flag removed.\n\r", ch);
                } else {
                    SET_BIT(mob->delete_flag, HOUSED);
                    REMOVE_BIT(mob->delete_flag, DELETE);
                    send_to_char("Housed flag set.\n\r", ch);
                }
            } else {
                send_to_char("Usage @set delete <player> [delete | protect]\n\r", ch);
                send_to_char("  to toggle the delete or protect flags\n\r", ch);
            }
        }

    } else if (is_abbrev(field, "godcmd")) {
        if ((GET_TRUST(ch) < TRUST_IMP) ||
                !IS_SET(ch->god_cmds, GCMD_CMDSET) || IS_NPC(mob))
            send_to_char("You can't do that!\n\r", ch);
        else {
            long long bits = 0;

            while (isspace(*argument))
                argument++;
            if (is_abbrev(parmstr, "all"))
                bits = ~GCMD_SET;
            else if (is_abbrev(parmstr, "cmdset"))
                bits = GCMD_SET;
            else if ((command = lookup_command(parmstr, 0)) == NULL) {
                send_to_char("Never heard of that one\n\r", ch);
                return;
            } else if (!command->godcmd) {
                send_to_char("That ain't no god cmd!\n\r", ch);
                return;
            } else
                bits = command->godcmd;

            if(!str_cmp(argument, "on"))
                mob->god_cmds |= bits;
            else
                mob->god_cmds &= ~bits;

            if(mob == ch && GCMD_SET != bits)
                mob->god_cmds |= GCMD_SET;
        }

    } else {
        do_set(ch, "help", cmd);
        return;
    }
    if(!IS_NPC(mob))
        add_char_to_hero_list(mob);
}


void do_shutdow(COMMAND_ARGS) {
    send_to_char("If you want to shut something down - say so!\n\r", ch);
}

class shutdown_event_t*	shutdown_event = 0;

class shutdown_event_t : public event_t {
public:
    shutdown_event_t(long when)
            : event_t("shutdown %s", ctime(&when)) {
        print_log("shutdown scheduled: %s", ctime(&when));
        m_time = when;
        shutdown_event = this;
        requeue(::time(0));
    }
    ~shutdown_event_t(void) {
        if(shutdown_event == this)
            shutdown_event = 0;
    }

    long	time(void) const	{
        return m_time;
    }

    void	process(int now) {
        int delta = (time() - now) / 60;

        if (delta <= 0) {
            descriptor_data *d;

            print_log("shutdown occuring: %s", ctime((time_t*) &now));

            EACH_DESCRIPTOR(d) {
                if (!d->connected && (d->character)) {
                    send_to_char("The demi-lich has forced you to 'wake'.\n\r",
                                 d->character);
                    do_wake(d->character, "", 46);
                    send_to_char("The tangle tree has forced you to 'stand'.\n\r",
                                 d->character);
                    do_stand(d->character, "", 42);
                    send_to_char("The avatar of Lue Chi Woe has forced you to 'return'.\n\r",
                                 d->character);
                    do_return(d->character, "", 204);
                    send_to_char("The Purple Spotted Snorklewacker has forced you to 'save'.\n\r",
                                 d->character);
                    do_save(d->character, "", 69);
                }
            }
            END;

            send_to_all_regardless("\n\rThe world explodes, scattering bits of humanity across the universe.\n\r\n\r");

            goaway = 1;
        } else {
            requeue(now);
        }
    }

    void requeue(time_t now) {
        int delta = (time() - now) / 60;
        int warning;
        char buf[100];

        snprintf(buf,sizeof(buf),
                 "\n\rThe game will autoreboot in %d minute%s.\n\r\n\r",
                 delta, delta == 1 ? "" : "s");

        send_to_all_regardless(buf);

        if(delta > 10) {
            if(delta % 10)
                warning = delta - delta % 10;
            else
                warning = delta - 10;
        } else if(delta > 5)
            warning = 5;
        else if(delta > 3)
            warning = 3;
        else if(delta > 2)
            warning = 2;
        else if(delta > 1)
            warning = 1;
        else
            warning = 0;

        queue(time() - warning * 60, FALSE);
    }

private:
    long	m_time;
};

void do_shutdown(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH], flag[MAX_INPUT_LENGTH];
    int tm = 0;

    if (IS_NPC(ch))
        return;

    argument = one_argument(argument, flag);

    if (!*flag || !str_cmp(flag, "shutdown")) {
        print_log("Shutdown by %s.", GET_REAL_NAME(ch) );
        snprintf(buf, sizeof(buf),"%s reaches down and smashes the world flat!\n\r",
                 GET_NAME(ch));
        send_to_all_regardless(buf);
        goaway = 1;
    } else if (!str_cmp(flag, "reboot")) {
        print_log("Reboot by %s.", GET_REAL_NAME(ch));
        snprintf(buf, sizeof(buf),"%s grabs the edge of the world and shakes it like a carpet!\n\r", GET_NAME(ch));
        send_to_all_regardless(buf);
        goaway = -1;
    } else if (!str_cmp(flag, "timed")) {
        one_argument(argument, flag);

        if (!*flag) {
            if (!shutdown_event)
                send_to_char("No shutdown is scheduled.\n\r", ch);
            else {
                tm = shutdown_event->when() - time(0);
                print_ch(ch, "Shutdown will occur in %d:%02d minutes.\n\r",
                         tm / 60, tm % 60);
            }
        } else if ((tm = atoi(flag)) > 0) {
            if (shutdown_event) {
                send_to_char(
                    "There is already a shutdown scheduled.  Use \"shutdown cancel\"\n\r"
                    "before rescheduling.\n\r", ch);
                return;
            }

            new shutdown_event_t(tm * 60 + time(0));

            send_to_char("Okay.\n\r", ch);
            snprintf(buf, sizeof(buf),"Automatic shutdown started by %s for %d minutes.",
                     GET_NAME(ch), tm);
            slog(buf);
            WriteToImmort(buf, GET_INVIS_LEV(ch));
        } else
            send_to_char(
                "If you want to shutdown now, just use \"shutdown\".\n\r", ch);
    } else if (!str_cmp(flag, "cancel")) {
        if (!shutdown_event)
            send_to_char("No shutdown had been scheduled.\n\r", ch);
        else {
            delete shutdown_event;
            send_to_char("Okay.\n\r", ch);
            send_to_all("Automatic shutdown has been canceled.\n\r");
            snprintf(buf, sizeof(buf), "Shutdown canceled by %s.", GET_NAME(ch));
            slog(buf);
            WriteToImmort(buf, GET_INVIS_LEV(ch));
        }
    }
    else
        send_to_char("Go shut down someone your own size.\n\r", ch);
}


void do_snoop(COMMAND_ARGS) {
    char targ[MAX_STRING_LENGTH];
    char_data *victim;
    char_data* snoop_targ;

    if (!ch->desc)
        return;

    if (IS_NPC(ch))
        return;

    only_argument(argument, targ);

    if(!*targ) {
        char_data* snoop_targ;
        if(ch->desc && (snoop_targ = FindChar(ch->desc->snoop.snooping))) {
            print_ch(ch, "You are snooping: %s\n\r",
                     GET_NAME(snoop_targ));
        } else
            send_to_char("You aren't nosy right now\n\r", ch);
        return;
    }

    if(!(victim=get_char_vis(ch, targ)) || (!CAN_SEE(ch,victim)))	{
        send_to_char("No such person around.\n\r",ch);
        return;
    }

    if(!victim->desc)	{
        send_to_char("There's no link.. nothing to snoop.\n\r",ch);
        return;
    }
    if(victim == ch)	{
        send_to_char("Ok, you just snoop yourself.\n\r",ch);
        if((snoop_targ=FindChar(ch->desc->snoop.snooping))) {
            if (snoop_targ->desc)
                snoop_targ->desc->snoop.snoop_by = 0;
            else {
                print_see_log(ch, "caught %s snooping %s with no descriptor!",
                              GET_REAL_NAME(ch), GET_NAME(snoop_targ));
            }
            ch->desc->snoop.snooping = 0;
        }
        return;
    }

    if(victim->desc->snoop.snoop_by) {
        send_to_char("Busy already. \n\r",ch);
        return;
    }

    if (GET_TRUST(victim)>=GET_TRUST(ch))	{
        send_to_char("You failed.\n\r",ch);
        return;
    }

    send_to_char("Ok. \n\r",ch);

    if((snoop_targ=FindChar(ch->desc->snoop.snooping)))
        if (snoop_targ->desc)
            snoop_targ->desc->snoop.snoop_by = 0;

    ch->desc->snoop.snooping = victim->Ident();
    victim->desc->snoop.snoop_by = ch->Ident();
    return;
}



void do_switch(COMMAND_ARGS) {
    char targ[MAX_INPUT_LENGTH];
    char_data *victim;

    if(!ch->desc)
        return;

    if (IS_NPC(ch))
        return;

    only_argument(argument, targ);

    if (!*targ)
        send_to_char("Switch with who?\n\r", ch);
    else if (!(victim = get_char_vis(ch, targ)))
        send_to_char("They aren't here.\n\r", ch);
    else if (ch == victim)
        send_to_char("He he he... We are jolly funny today, eh?\n\r", ch);
    else if (!ch->desc ||
             ch->desc->snoop.snoop_by ||
             ch->desc->snoop.snooping ||
             (GET_TRUST(victim) > GET_TRUST(ch)))
        /* Mixing snoop & switch is bad for your health. */
        send_to_char("Switch has been temporarily disabled.\n\r", ch);
    else if(victim->desc || (!IS_NPC(victim)))
        send_to_char(
            "You can't do that, the body is already in use!\n\r",ch);
    else {
        send_to_char("Ok.\n\r", ch);
        push_character(ch, victim);
    }
}

void trans_fights(char_data *old, char_data *to) {
    char_data*	tmp;

    if (!old->attackers && !old->fighting)
        return;

    if (old->fighting) {
        tmp = FindChar(old->fighting);
        stop_fighting(old);
        set_fighting(to, tmp);
    }
}

void do_return(COMMAND_ARGS) {
                  char_data *per;

                  if (!ch->desc)
                      return;

                  if (!(per = pop_character(ch))) {
                      send_to_char("Arglebargle, glop-glyf!?!\n\r", ch);
                      return;
                  }

                  if (cmd>=0) {
                      if(MobHasProc(per, liquid_proc))
                          send_to_char("You solidify and return to your original form.\n\r", per);
                      else if(MobHasProc(per, cocoon_proc))
                          send_to_char("You come out of your regenerative cocoon.\n\r", per);
                      else
                          send_to_char("You return to your original form.\n\r", per);
                  }

                  if (IS_SET(ch->mob_act, ACT_POLYSELF)) {

                      if (affected_by_spell (ch, SKILL_SHIFT))
                          affect_from_char (ch, SKILL_SHIFT);

                      char_from_room(per);
                      char_to_room(per, ch->in_room);

                      per->flags = ch->flags;

                      SwitchStuff(ch, per);

                      if (cmd>=0) {
                          if(MobHasProc(per, liquid_proc))
                              act("$n begins to stir and solidify, reforming as $N.",TRUE,ch,0,per,TO_ROOM);
                          else if(MobHasProc(per, cocoon_proc))
                              act("$n liquifies and shifts, reforming as $N.",TRUE,ch,0,per,TO_ROOM);
                          else
                              act("$n turns liquid, and reforms as $N",TRUE,ch,0,per,TO_ROOM);
                      }

                      trans_fights(ch, per);

                      extract_char(ch);
                      do_save(per, "", 0);
                  }

                  WAIT_STATE(per, 18);
              }

              void do_force(COMMAND_ARGS) {
                  descriptor_data *i;
                  char_data *vict;
                  char name[MAX_INPUT_LENGTH], to_force[MAX_INPUT_LENGTH];
                  char buf[MAX_INPUT_LENGTH];

                  if (IS_NPC(ch) && (cmd != 0))
                      return;

                  half_chop(argument, name, to_force);

                  snprintf(buf, sizeof(buf), "$n has forced you to '%s'.", to_force);

                  if (!*name || !*to_force)
                      send_to_char("Who do you wish to force to do what?\n\r", ch);
                  else if (*(to_force) == '!')
                      send_to_char("You can't force someone to do that!\n\r", ch);
                  else if (!str_cmp("all", name))	// force all
                  {
                      EACH_DESCRIPTOR(i) {
                          if (i->character != ch && i->connected == CON_PLAYING) {
                              vict = i->character;
                              if ((GET_TRUST(ch) > GET_TRUST(vict))) {
                                  act(buf, FALSE, ch, 0, vict, TO_VICT);
                                  command_interpreter(vict, to_force, 1);
                              }
                          }
                      }
                      END;
                      send_to_char("Ok.\n\r", ch);
                  } else if(!str_cmp("room", name))	// force room
                  {
                      room_data*	rp = real_roomp(ch->in_room);

                      if(!rp) {
                          send_to_char("I haven't a clue where you are.\n\r", ch);
                          return;
                      }

                      CHAR_IN_CHARLIST(vict, rp->people)
                      if(IS_PC(vict) && GET_TRUST(ch) > GET_TRUST(vict)) {
                          act(buf, FALSE, ch, 0, vict, TO_VICT);
                          command_interpreter(vict, to_force, 1);
                      }
                      END;
                      send_to_char("Ok.\n\r", ch);
                  } else				// force <name>
                  {
                      if (!(vict = get_char_vis(ch, name)) ||
                              (!IS_NPC(vict) && (!CAN_SEE(ch,vict))))
                          send_to_char("No-one by that name here..\n\r", ch);
                      else if ((GET_TRUST(ch) <= GET_TRUST(vict)))
                          send_to_char("Oh no you don't!!\n\r", ch);
                      else {
                          act(buf, FALSE, ch, 0, vict, TO_VICT);
                          command_interpreter(vict, to_force, 1);
                          send_to_char("Ok.\n\r", ch);
                      }
                  }
              }



              void do_expset(COMMAND_ARGS) {
                  char name[MAX_INPUT_LENGTH], parmstr[MAX_INPUT_LENGTH];
                  char_data *mob;
                  int parm;

                  argument = one_argument(argument, name);
                  argument = one_argument(argument, parmstr);

                  parm = atoi(parmstr);

                  if (!name[0] || !parmstr[0] || !strcmp(name,"help")) {
                      send_to_char(" exp player value  adds on to players experience the amount of value.\n\r",ch);
                      send_to_char(" exp amount will give you the current max.\n\r",ch);
                      send_to_char(" exp auth will allow you to change the current max.\n\r", ch);
                      return;
                  } else if ((!strcmp(name,"auth")) && (GET_TRUST(ch) >= TRUST_LORD)) {
                      MAX_EXP_REIMB = parm;
                      print_ch(ch,"Max exp reimb set to %d. \n\r",MAX_EXP_REIMB);
                      return;
                  } else if (!strcmp(name,"amount")) {
                      print_ch(ch,"Max exp reimb is %d. \n\r",MAX_EXP_REIMB);
                      return;
                  }

                  if (((mob = get_char_vis(ch, name)) == NULL) || (!CAN_SEE(ch,mob))) {
                      send_to_char("That player is not around \n\r",ch);
                      return;
                  }

                  if (!IS_PC(mob)) {
                      send_to_char("Only players need to be reimbursed \n\r",ch);
                      return;
                  }

                  if (parm > MAX_EXP_REIMB) {
                      send_to_char("Value is too high. \n\r",ch);
                      return;
                  }

                  if ((GET_EXP(mob) += parm) >= 150000000) {
                      send_to_char("That character doesn't need reimbursing! \n\r",ch);
                      GET_EXP(mob) -= parm;
                  } else
                      send_to_char("Done \n\r",ch);

                  if (GET_EXP(mob)<0)
                      GET_EXP(mob)=0;
              }


              void do_csocket(COMMAND_ARGS) {
                  int i;
                  descriptor_data *d;

                  i = 0;
                  if(!scan_number(argument, &i))
                      send_to_char("You must supply a number that's in the users list.\n\r",
                                   ch);
                  else if (i <= 0)
                      send_to_char("Number must be greater than 0.\n\r", ch);
                  else {
                      EACH_DESCRIPTOR(d) {
                          if (d->descriptor == i) {
                              if((d->character) && GET_TRUST(ch) < GET_TRUST(d->character))
                                  send_to_char("No, that's violent.\n\r", ch);
                              else {
                                  print_see_log(ch, "CSOCKET: %s.", GET_NAME(ch));
                                  close_socket(d);
                              }

                              return;
                          }
                      }
                      END;

                      send_to_char("Sorry, I couldn't find that socket.\n\r", ch);
                  }
              }


              void do_freeze(COMMAND_ARGS) {
                  char_data *mob;
                  char name[MAX_INPUT_LENGTH],*arg2;

                  arg2 = one_argument(argument, name);
                  if (!(mob=get_char_vis(ch,name)))
                      send_to_char("You can't seem to find anyone by that name!\n\r",ch);
                  else if (GET_TRUST(mob)>=GET_TRUST(ch))
                      send_to_char("I don't think so!\n\r",ch);
                  else if(mob->freeze) {
                      send_to_char("Unfrozen.\n\r",ch);
                      mob->freeze=0;
                  } else {
                      mob->freeze=1;
                      send_to_char("Frozen. (freeze again to unfreeze)\n\r",ch);
                  }
              }


              void do_zreset(COMMAND_ARGS) {
                  int z, i;

                  z = atoi(argument);

                  if (z == -1)
                      for (i = 0; i < (int) zone_table.size() ; i++)
                          reset_zone(i, 0);
                  else if (z >= 0 && z < (int) zone_table.size())
                      reset_zone(z, 0);
                  else {
                      send_to_char("That's not a real zone.\n\r", ch);
                      return;
                  }
                  send_to_char("The zone is now loaded and reset.\n\r", ch);
              }


              void do_make(COMMAND_ARGS) {
                  char_data *mob;
                  obj_data *obj;
                  char type[MAX_INPUT_LENGTH], num[MAX_INPUT_LENGTH], fname[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
                  int number;

                  if (IS_NPC(ch))
                      return;

                  argument = one_argument(argument, type);

                  only_argument(argument, num);
                  if (isdigit(*num))
                      number = atoi(num);
                  else
                      number = -1;

                  if (is_abbrev(type, "mobile")) {
                      if (number<0)
                          number = mob_index.lookup(num);
                      else
                          number = real_mobile(number);

                      if ( number<0) {
                          send_to_char("There is no such monster.\n\r", ch);
                          return;
                      }

                      if(!(mob = make_mobile(number, REAL))) {
                          send_to_char("Internal Errors Occured\n\r", ch);
                          return;
                      }
                      char_to_room(mob, ch->in_room);

                      act("$n has summoned $N from the ether!", FALSE, ch, 0, mob, TO_ROOM);
                      act("You load $N.", FALSE, ch, 0, mob, TO_CHAR);

                  } else if (is_abbrev(type, "object")) {
                      if (number<0)
                          number = obj_index.lookup(num);
                      else
                          number = real_object(number);

                      if ( number<0) {
                          send_to_char("There is no such object.\n\r", ch);
                          return;
                      }

                      switch(virt_object(number)) {
                          /* IMP BOARD */
                      case 3095:

                          /* SILVER LONG SWORDS */
                      case 24000:
                      case 24001:
                      case 24002:
                      case 24003:
                      case 24004:
                      case 24005:
                      case 24006:
                      case 24007:
                      case 24008:
                      case 24009:
                      case 24010:
                      case 29000:

                          if (GET_TRUST(ch)< TRUST_LORD) {
                              send_to_char("*cackle*  Your not an IMP!\n\r", ch);
                              return;
                          }
                          break;

                          /* DWB PERSONAL ITEMS */
                      case 32000:
                          if(GET_TRUST(ch) < MAX_TRUST) {
                              send_to_char("Better luck next time!\n\r", ch);
                              return;
                          }
                      }
                      if(((obj_index[number].number>=obj_index[number].limit)
                              || (obj_index[number].limit < 0))
                              && (GET_TRUST(ch) < TRUST_GOD)) {
                          send_to_char("It takes REAL power to make non-loading items\n\r",
                                       ch);
                          return;
                      }

                      if(!(obj = make_object(number, REAL))) {
                          send_to_char("Internal Errors Occured.\n\r", ch);
                          return;
                      }

                      obj_to_char(obj, ch);
                      act("$n grabs $p from nothingness!", FALSE, ch, obj, 0, TO_ROOM);
                      act("You now have $p.", FALSE, ch, obj, 0, TO_CHAR);
                  } else if (is_abbrev(type, "room")) {
                      int	start, end;

                      if (GET_TRUST(ch) < TRUST_CREATOR)
                          return;

                      switch (sscanf(num, "%d %d %s", &start, &end, fname)) {
                      case 3:			/* 2 numbers and a filename */
                          RoomLoad(ch, start, end, fname);
                          break;
                      case 2:			/* we got both numbers */
                          RoomLoad(ch, start, end, GET_NAME(ch));
                          break;
                      case 1:			/* we only got one, load it */
                          RoomLoad(ch, start, start, GET_NAME(ch));
                          break;
                      default:
                          send_to_char("Load? Fine!  Load we must, But what?\n\r", ch);
                          break;
                      }
                  } else if (is_abbrev(type, "file")) {
                      if (GET_TRUST(ch) < TRUST_LORD) {
                          send_to_char("Sorry, you cannot do this.\n\r", ch);
                          return;
                      }

                      if(!*num) {
                          print_ch(ch, "Usage: load file <filename>\n\r"
                                   "  where <filename> is one of these: actions, motd, help, "
                                   "helptable, info,\n\r  credits, message, news, policy, "
                                   "greeting, or poses\n\r");
                          return;
                      }

                      if(is_abbrev(num, "actions") || is_abbrev(num, "socials")) {
                          boot_social_messages();
                          send_to_char("Actions/Socials re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "motd")) {
                          motd.load(MOTD_FILE);
                          motd_time = file_mtime(MOTD_FILE);
                          send_to_char("MOTD re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "imotd")) {
                          imotd.load(IMOTD_FILE);
                          imotd_time = file_mtime(IMOTD_FILE);
                          send_to_char("IMOTD re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "help")) {
                          help.load(HELP_PAGE_FILE);
                          send_to_char("Help re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "helptable")) {
                          delete_help_index();
                          build_help_index();
                          send_to_char("Help Table Reloaded\n\r", ch);
                      } else if(is_abbrev(num, "credits")) {
                          credits.load(CREDITS_FILE);
                          send_to_char("Credits re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "info")) {
                          info.load(INFO_FILE);
                          send_to_char("Info re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "message")) {
                          load_messages();
                          send_to_char("Messages re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "news")) {
                          news.load(NEWS_FILE);
                          send_to_char("News re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "policy")) {
                          policy.load(POLICY_FILE);
                          send_to_char("Policy re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "poses")) {
                          boot_pose_messages();
                          send_to_char("Poses re-loaded.\n\r", ch);
                      } else if(is_abbrev(num, "greeting")) {
                          greeting.load(GREETING);
                          send_to_char("Greeting re-loaded.\n\r", ch);
                      } else
                          send_to_char("I don't recognize that name.\n\r", ch);
                  } else if(is_abbrev(type, "player")) {
                      char_data* victim;

                      if(GET_TRUST(ch) < TRUST_IMP) {
                          send_to_char("You want a player loaded, go log him in...\n\r", ch);
                          return;
                      }

                      if(!*num) {
                          send_to_char("Load who?\n\r", ch);
                          return;
                      }

                      if((victim = get_player(NULL, num)) != 0) {
                          send_to_char("That would be bad.  They're already playing.\n\r",
                                       ch);
                          send_to_char("You feel a cold chill up your spine.\n\r", victim);
                          return;
                      }

                      if(!(victim = LoadChar(0, num, READ_ALL))) {
                          send_to_char("No player by that name.\n\r", ch);
                          return;
                      }

                      char_to_world(victim);

                      char_to_room(victim, ch->in_room);

                      act("You wave your hands and out of the smoke steps $N!",
                          TRUE, ch, 0, victim, TO_CHAR);
                      act("$n waves $s hands and out of the smoke steps $N!",
                          TRUE, ch, 0, victim, TO_ROOM);
                  } else {
                      strncpy(buf, "Usage: load (object|mobile) (number|name)\n\r"
                              "       load room start [end [filename]]\n\r",sizeof(buf));
                      if(GET_TRUST(ch) > TRUST_GRGOD)
                          strncat(buf, "       load file <filename>\n\r",sizeof(buf));
                      if(GET_TRUST(ch) > TRUST_LORD)
                          strncat(buf, "       load player <player_name>\n\r",sizeof(buf));
                      send_to_char(buf, ch);
                  }
              }



              static void purge_one_room(int rnum, room_data *rp, int *range) {
                  char_data	*ch;
                  obj_data	*obj;

                  if (rnum==0 ||		/* purge the void?  I think not */
                          rnum < range[0] || rnum > range[1])
                      return;

                  while(!rp->people.empty()) {
                      ch = FindChar(rp->people.back());
                      if (ch) {
                          send_to_char("A god strikes the heavens making the ground around you erupt into a\n\r", ch);
                          send_to_char("fluid fountain boiling into the ether.  All that's left is the Void\n\r.", ch);
                          char_from_room(ch);
                          char_to_room(ch, ROOM_NULL);	/* send character to the void */
                          do_look(ch, "", 15);
                          act("$n tumbles into the Void.", TRUE, ch, 0, 0, TO_ROOM);
                      } else {
                          print_log("Bad stuff happening in purge_one_room with people");
                          rp->people.pop_back();
                      }
                  }

                  while (!rp->contents.empty()) {
                      obj = FindObject(rp->contents.back());
                      if (obj) {
                          obj_from_room(obj);
                          obj_to_room(obj, ROOM_NULL);	/* send item to the void */
                      } else {
                          print_log("Bad stuff happening in purge_one_room with contents");
                          rp->contents.pop_back();
                      }
                  }

                  completely_cleanout_room(rp); /* clear out the pointers */
                  room_remove(rnum);
              }

              void purge_char(char_data* vict);

/* clean a room of all mobiles and objects */
void do_purge(COMMAND_ARGS) {
    char_data *vict = NULL;
    obj_data *obj;
    char name[MAX_INPUT_LENGTH];

    if (IS_NPC(ch))
        return;

    only_argument(argument, name);

    /* argument supplied. destroy single object or char */
    if (*name && str_cmp(name, "all")) {
        if ((vict = get_char_room_vis(ch, name)) != 0) {
            if (!IS_NPC(vict) && (!CAN_SEE(ch,vict))) {
                send_to_char("I don't see that here.\n\r", ch);
                return;
            }
            if (IS_PC(vict) && (GET_TRUST(ch)<GET_TRUST(vict))) {
                send_to_char("I'm sorry, Dave.  I can't let you do that.\n\r", ch);
                return;
            }

            if (cmd==349) {	/* chomp */
                act("$n chomps you!",FALSE,ch,0,vict,TO_VICT);
                act("$n chomps $N whole!",
                    FALSE,ch,0,vict,TO_NOTVICT);
            } else {
                act("$n disintegrates you! Ahhhh your molecules are ripping apart!",
                    FALSE, ch, 0, vict, TO_VICT);
                act("$n disintegrates $N.", FALSE, ch, 0, vict, TO_NOTVICT);
            }
            purge_char(vict);
        } else if((obj = get_obj_in_list_vis(ch, name,
                                             real_roomp(ch->in_room)->contents)) != 0) {
            if(!cmd==349)
                act("$n destroys $p.", FALSE, ch, obj, 0, TO_ROOM);
            else
                act("$n chomps $p.  BURP!", FALSE, ch, obj, 0, TO_ROOM);
            extract_obj(obj);
        } else {
            argument = one_argument(argument, name);
            if (0==str_cmp("room", name)) {
                int	range[2];
                if (GET_TRUST(ch)<TRUST_IMP) {
                    send_to_char("I'm sorry, Dave.  I can't let you do that.\n\r", ch);
                    return;
                }
                argument = one_argument(argument,name);
                if (!isdigit(*name)) {
                    send_to_char("purge room start [end]\n\r",ch);
                    return;
                }
                range[0] = atoi(name);
                argument = one_argument(argument,name);
                if (isdigit(*name))
                    range[1] = atoi(name);
                else
                    range[1] = range[0];

                if (range[0]==0 || range[1]==0) {
                    send_to_char("usage: purge room start [end]\n\r", ch);
                    return;
                }
                room_iterate((room_iterate_func) purge_one_room, range);
            } else {
                send_to_char("I don't see that here.\n\r", ch);
                return;
            }
        }

        if(ch != vict)
            send_to_char("Ok.\n\r", ch);
    } else			/* no argument. clean out the room */ {
        int all = !str_cmp(name, "all");

        if (GET_TRUST(ch) < TRUST_DEMIGOD)
            return;

        if (IS_NPC(ch)) {
            send_to_char("You would only kill yourself..\n\r", ch);
            return;
        }

        if(cmd!=349)
            act("Thousands of tiny scrubbing bubbles fill the room!\n\r",
                FALSE, ch, 0, 0, TO_ROOM);
        else
            act("$n purges the room.\n\r",
                FALSE, ch, 0, 0, TO_ROOM);

        CHAR_IN_CHARLIST(vict, real_roomp(ch->in_room)->people)
        if(!IS_PC(vict))
            purge_char(vict);
        END;

        OBJ_IN_OBJLIST(obj, real_roomp(ch->in_room)->contents)
        if(!IS_OBJ_STAT(obj, ITEM_NOPURGE) || all)
            extract_obj(obj);
        END;

        send_to_room("The world is cleaner.\n\r", ch->in_room);
    }
}

void purge_char(char_data* vict) {
    BEGIN_ACTOR(vict) {
        if(vict->orig)
            do_return(vict, "", 0);

        extract_char(vict);
    }
    END_ACTOR;
}

/* Give pointers to the five abilities */
struct class_info {
    uword			clss;
    struct char_ability_data	prio; // stat rankings
}
;

const class_info class_info[] = {				// str int wis dex con
                                    {
                                        CLASS_MAGIC_USER,	{   5,	1,  3,  2,  4	}
                                    },
                                    {	CLASS_CLERIC,		{   2,	4,  1,  5,  3	}},
                                    {	CLASS_THIEF,		{   4,	2,  5,  1,  3	}},
                                    {	CLASS_WARRIOR,		{   1,	5,  4,  3,  2	}},

                                    {	CLASS_PALADIN,		{   1,	5,  3,  4,  2	}},
                                    {	CLASS_RANGER,		{   2,	3,  5,  4,  1	}},
                                    {	CLASS_PSI,		{   4,	1,  2,  3,  5	}},
                                    {	CLASS_DRUID,		{   4,	2,  1,  5,  3	}},
                                    {	CLASS_SHIFTER,		{   2,	5,  4,  3,  1	}},

                                    {	CLASS_BARD,		{   5,	1,  3,  2,  4	}},

                                    {	0,			{   1,	2,  3,  4,  5	}}
                                };

void roll_abilities(char_data *ch) {
    int			i, j;
    ubyte		rolls[5];
    const struct class_info*		ci;
    const struct race_info*		ri;

    for(i = 0 ; i < 5 ; ++i)
        rolls[i] = 6 + roll_drop(3, 6, 1);

    for(i = 0 ; i < 4 ; ++i)
        for(j = i ; j < 5 ; ++j)
            if(rolls[i] < rolls[j]) {			// fast no temp swap
                rolls[i] ^= rolls[j];
                rolls[j] ^= rolls[i];
                rolls[i] ^= rolls[j];
            }

    for(ci = class_info ; ci->clss && ci->clss != ch->clss ; ci++)
        ;

    ch->abilities.str = rolls[ci->prio.str - 1];
    ch->abilities.con = rolls[ci->prio.con - 1];
    ch->abilities.wis = rolls[ci->prio.wis - 1];
    ch->abilities.dex = rolls[ci->prio.dex - 1];
    ch->abilities.intel = rolls[ci->prio.intel - 1];

    ri = &race_info[GET_RACE(ch)];

    ch->abilities.str += ri->stat_adjust.str;
    ch->abilities.con += ri->stat_adjust.con;
    ch->abilities.wis += ri->stat_adjust.wis;
    ch->abilities.dex += ri->stat_adjust.dex;
    ch->abilities.intel += ri->stat_adjust.intel;

    ch->abilities.str = GET_STR(ch);
    ch->abilities.con = GET_CON(ch);
    ch->abilities.wis = GET_WIS(ch);
    ch->abilities.dex = GET_DEX(ch);
    ch->abilities.intel = GET_INT(ch);
}

#define MAX_CLASS_OBJ		4

void equip_newbie(char_data* ch) {
    int start_objs[] = { NEWBIE_BREAD, NEWBIE_BREAD,
                         NEWBIE_CUP, NEWBIE_CUP,
                         NEWBIE_HELM, NEWBIE_LANTERN,
                         PANGAEA_MAP,
                         NEWBIE_FAQ,
                         0 };
    int class_objs[MAX_LEVEL_IND + 1][MAX_CLASS_OBJ] = {
                { NEWBIE_DAGGER, 0 },					// mage
                { NEWBIE_HAMMER, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// cleric
                { NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// warrior
                { NEWBIE_DAGGER, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// thief
                { NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// paladin
                { NEWBIE_CLUB, NEWBIE_JACKET, 0 },			// druid
                { NEWBIE_DAGGER, 0 },					// psi
                { NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 },	// ranger
                { NEWBIE_S_SWORD, 0 },					// shifter
                { NEWBIE_L_SWORD, NEWBIE_JACKET, NEWBIE_SHIELD, 0 }	// bard
            };
    int*		ptr;
    obj_data*	obj;

    for(ptr = start_objs ; *ptr ; ptr++) {
        if((obj = make_object(*ptr, VIRTUAL)) != NULL)
            obj_to_char(obj, ch);
    }

    for(ptr = class_objs[ClassIndex(ch->clss)] ; *ptr ; ptr++) {
        if((obj = make_object(*ptr, VIRTUAL)) != NULL)
            obj_to_char(obj, ch);
    }
}

void do_start(char_data *ch) {
    int i;
    const size_info *si;

    send_to_char("Welcome to the MUD.  Enjoy the game...\n\r",ch);

    ch->birth = time(0);
    ch->played = 0;
    ch->logon = time(0);

    set_title(ch);

    GET_EXP(ch) = 0;

    roll_abilities(ch);

    ch->hometown = ROOM_RECALL;

    for (i = 0; i < MAX_TONGUE; i++)
        ch->talks[i] = 0;

    /* make favors for sex */
    si = &race_info[GET_RACE(ch)].size_info[GET_SEX(ch)];

    ch->weight = number(si->min_wt, si->max_wt);
    ch->height = number(si->min_ht, si->max_ht);

    ch->max_hit  = 25; /* These are BASE numbers   */
    ch->max_mana = 0;
    ch->max_move = GET_CON(ch) + number(1,20) - 9;

    if(!no_pscan && player_count++ < 1) {
        for(i = 0 ; i <= MAX_LEVEL_IND ; ++i)
            GET_LEVEL(ch,i) = 1;
        ch->trust = MAX_TRUST;
        ch->god_cmds = ~0;
    } else
        StartLevels(ch);

    SET_MAX_LEVEL(ch);
    SET_MOB_LEVEL(ch, GET_MAX_LEVEL(ch));

    if (!ch->skills)
        SpaceForSkills(ch);

    for (i = 0; i <= MAX_SKILLS - 1; i++)	{
        if (GET_TRUST(ch) < TRUST_IMP) {
            ch->skills[i].learned = 0;
            ch->skills[i].recognize = FALSE;
        } else {
            ch->skills[i].learned = 100;
            ch->skills[i].recognize = FALSE;
        }
    }

    ch->affected_by = 0;

    SetRacialAttribs(ch);

    ch->spells_to_learn = 2;

    ch->flags = PLR_ECHO | PLR_WIMPY | PLR_AUTOEXIT;

    for (i = 0; i < 5; i++)
        ch->apply_saving_throw[i] = 0;

    GET_COND(ch, DRUNK) = 0;
    GET_COND(ch, FULL) = (GET_TRUST(ch) > TRUST_GOD ? -1 : 24);
    GET_COND(ch, THIRST) = (GET_TRUST(ch) > TRUST_GOD ? -1 : 24);

    /*
       outfit char with valueless items
       */
    equip_newbie(ch);

    if(IS_SET(ch->clss,CLASS_PALADIN))
        GET_ALIGNMENT(ch)=700;

    GET_HIT(ch) = GET_MAX_HIT(ch);
    GET_MANA(ch) = GET_MAX_MANA(ch);
    GET_MOVE(ch) = GET_MAX_MOVE(ch);

    ch->armor = default_ac(ch);
}


void do_advance(COMMAND_ARGS) {
    char_data *victim;
    char name[MAX_INPUT_LENGTH];
    char level[MAX_INPUT_LENGTH];
    char cstr[MAX_INPUT_LENGTH];
    int newlevel, lin_clss, clss = 0;

    if (IS_NPC(ch))
        return;

    argument = one_argument(argument, name);

    if (*name)	{
        if (!(victim = get_char_room_vis(ch, name)))		{
            send_to_char("That player is not here.\n\r", ch);
            return;
        }
    } else {
        send_to_char("Advance who?\n\r", ch);
        return;
    }

    if (IS_NPC(victim)) {
        send_to_char("NO! Not on NPC's.\n\r", ch);
        return;
    }

    argument = one_argument(argument, cstr);

    if (!*cstr || (lin_clss = WhichClass(*cstr)) < 0) {
        send_to_char("Syntax is advance <name> <M|C|W|T|P|D|S|R|H> <level>\n\r", ch);
        return;
    }

    clss = 1 << lin_clss;

    if (!HasClass(victim, clss)) {
        send_to_char("This player does not have that class.\n\r", ch);
        return;
    }

    argument = one_argument(argument, level);

    if (!*level) {
        send_to_char("You must supply a level number.\n\r", ch);
        return;
    }

    if (!isdigit(*level)) {
        send_to_char("Level must be a positive integer.\n\r",ch);
        return;
    }

    newlevel=atoi(level);
    if (newlevel <= GET_LEVEL(victim, lin_clss)) {
        send_to_char("Illegal advance level.\n\r", ch);
        return;
    }

    if (GET_TRUST(ch) < GET_TRUST(victim)) {
        send_to_char("Thou art not godly enough.\n\r", ch);
        return;
    }

#ifdef MAX_LEVEL
    if (newlevel>MAX_LEVEL)	{
        send_to_char("Sorry, thats more than the highest possible level.\n\r", ch);
        return;
    }
#endif

    send_to_char("You feel generous.\n\r", ch);
    act("$n makes some strange gestures around $N.",FALSE,ch,0,victim,TO_ROOM);
    act("$n makes strange gestures around you and you feel improved.",
        FALSE, ch, 0, victim, TO_VICT);

    while(GET_LEVEL(victim, lin_clss) < newlevel)
        advance_level(victim, lin_clss);

    send_to_char("Character is now advanced.\n\r", ch);
}

void do_reroll(COMMAND_ARGS) {
    char_data *victim;
    char buf[MAX_INPUT_LENGTH];

    if (IS_NPC(ch))
        return;

    only_argument(argument,buf);
    if (!*buf)
        send_to_char("Who do you wish to reroll?\n\r",ch);
    else
        if(!(victim = get_char_vis(ch, buf)))
            send_to_char("No-one by that name in the world.\n\r",ch);
        else if (IS_NPC(victim))
            send_to_char("You can not reroll mobs.\n\r", ch);
        else {
            send_to_char("Rerolled...\n\r", ch);
            roll_abilities(victim);
        }
}


void restore_one(char_data* victim, char_data* ch) {
    int	i;

    GET_MANA(victim) = GET_MAX_MANA(victim);
    GET_HIT(victim) = GET_MAX_HIT(victim);
    GET_MOVE(victim) = GET_MAX_MOVE(victim);

    update_regens(victim, updateAll);

    if (IS_PC(victim)) {
        if (!IS_GOD(victim)) {
            if (GET_COND(victim,THIRST) != -1)
                GET_COND(victim,THIRST) = 24;
            if (GET_COND(victim,FULL) != -1)
                GET_COND(victim,FULL) = 24;
        } else {
            GET_COND(victim,THIRST) = -1;
            GET_COND(victim,FULL) = -1;
        }

        if (GET_TRUST(victim) >= TRUST_CREATOR) {
            for (i = 0; i < MAX_SKILLS; i++) {
                victim->skills[i].learned = 100;
                victim->skills[i].recognize = TRUE;
            }

            if (GET_TRUST(victim) >= TRUST_GOD) {
                victim->abilities.intel = MAX_STAT;
                victim->abilities.wis = MAX_STAT;
                victim->abilities.dex = MAX_STAT;
                victim->abilities.str = MAX_STAT;
                victim->abilities.con = MAX_STAT;
            }
        }
    }

    update_pos( victim );
    act("You have been fully healed by $N!",
        FALSE, victim, 0, ch, TO_CHAR);
}

void do_restore(COMMAND_ARGS) {
    char_data *victim;
    char buf[MAX_INPUT_LENGTH];

    if (cmd == 0)
        return;

    only_argument(argument,buf);

    if (!*buf)
        send_to_char("Who do you wish to restore?\n\r",ch);
    else if(!strcmp(buf, "all")) {
        if(GET_TRUST(ch) < 7) {
            send_to_char("Not yet shorty.\n\r", ch);
            return;
        }

        EACH_CHARACTER(victim) {
            if(IS_PC(victim))
                restore_one(victim, ch);
        }
        END;
    } else if(!strcmp(buf, "room")) {
        room_data*	rp = real_roomp(ch->in_room);

        if(GET_TRUST(ch) < 4) {
            send_to_char("Not yet shorty.\n\r", ch);
            return;
        }

        if(!rp) {
            send_to_char("I haven't a clue where you are.\n\r", ch);
            return;
        }

        CHAR_IN_CHARLIST(victim, rp->people)
        if(IS_PC(victim))
            restore_one(victim, ch);
        END;
    } else if(!(victim = get_char_vis(ch, buf)))
        send_to_char("No-one by that name in the world.\n\r",ch);
    else
        restore_one(victim, ch);
}

void do_noshout(COMMAND_ARGS) {
    send_to_char("use \"set noshout\" instead\n\r", ch);
}

void do_nohassle(COMMAND_ARGS) {
    send_to_char("use \"set nohassle\" instead\n\r", ch);
}

void do_stealth(COMMAND_ARGS) {
    send_to_char("use \"set stealth\" instead\n\r", ch);
}

static void print_room(int rnum, room_data *rp, string_block *sb) {
    char buf2[MAX_STRING_LENGTH];

    if ((rp->sector_type < 0) || (rp->sector_type > 9)) { /* non-optimal */
        rp->sector_type = 0;
    }

    snprintbit(rp->room_flags, room_bits, buf2,sizeof(buf2));

    sb->printf("%5ld %4d %-12s %s [%s]\n\r", rp->number, rnum,
               sector_types[rp->sector_type], rp->name.data(), buf2);
}

static void print_death_room(int rnum, room_data *rp, void *sb) {
    if (rp && rp->room_flags&DEATH)
        print_room(rnum, rp, (string_block*) sb);
}

static void print_nomagic_room(int rnum, room_data *rp, void *sb) {
    if (rp && rp->room_flags&NO_MAGIC)
        print_room(rnum, rp, (string_block*) sb);
}

struct show_room_zone_struct {
    int	blank;
    int	startblank, lastblank;
    int	bottom, top;
    string_block *sb;
};

static void show_room_zone(int rnum, room_data *rp, void* data) {
    show_room_zone_struct *srzs = (show_room_zone_struct*) data;

    if (!rp || rp->number<srzs->bottom || rp->number>srzs->top)
        return;			/* optimize later*/

    if (srzs->blank && (srzs->lastblank+1 != rp->number) ) {
        srzs->sb->printf("rooms %d-%d are blank\n\r",
                         srzs->startblank, srzs->lastblank);
        srzs->blank = 0;
    }
    if (1==sscanf(rp->name, "%d", &srzs->lastblank) &&
            srzs->lastblank==rp->number) {
        if (!srzs->blank) {
            srzs->startblank = srzs->lastblank;
            srzs->blank = 1;
        }
        return;
    } else if (srzs->blank) {
        srzs->sb->printf("rooms %d-%d are blank\n\r",
                         srzs->startblank, srzs->lastblank);
        srzs->blank = 0;
    }

    print_room(rnum, rp, srzs->sb);
}


static void show_room_errors(int rnum, room_data *rp, void* data) {
    string_block *sb = (string_block *) data;
    room_direction_data *exitp;
    int i;

    for (i = 0; i < 6; i++) {
        if ((exitp = EXIT(rp, i))) {
            if (real_roomp(exitp->to_room) == NULL)
                sb->printf("  %d: invalid exit to room %d.\n\r",
                           rp->number, exitp->to_room);
            if (exitp->key > 0 && real_object(exitp->key) < 0)
                sb->printf("  %d: missing key object %d.\n\r",
                           rp->number, exitp->key);
        }
    }

    if (rp->tele_time > 0 && real_roomp(rp->tele_targ) == NULL)
        sb->printf("  %d: invalid teleport target %d.\n\r",
                   rp->number, rp->tele_targ);
}

struct show_int_struct {
    int num;
    string_block *sb;
};


static void show_room_exits(int rnum, room_data *rp, void *data) {
    show_int_struct *sis = (show_int_struct *) data;
    int i;

    for (i = 0; i < 6; i++) {
        if (EXIT(rp, i) && EXIT(rp, i)->to_room == sis->num)
            sis->sb->printf("  %d:  %s exit.\n\r", rp->number, dirs[i]);
    }

    if (rp->tele_time > 0 && rp->tele_targ == sis->num)
        sis->sb->printf("  %d:  teleports.\n\r", rp->number);
}


static void show_room_key(int rnum, room_data *rp, void *data) {
    show_int_struct *sis = (show_int_struct *) data;
    int i;

    for (i = 0; i < 6; i++) {
        if (EXIT(rp, i) && EXIT(rp, i)->key == sis->num)
            sis->sb->printf("  %d: %s door.\n\r", rp->number, dirs[i]);
    }
}


static void show_obj_key(int rnum, obj_data *obj, void *data) {
    show_int_struct *sis = (show_int_struct *) data;

    if (obj->type_flag == ITEM_CONTAINER &&
            obj->value[2] == sis->num)
        sis->sb->printf("  Key to object %d.\n\r", ObjVnum(obj));
}


void do_show(COMMAND_ARGS) {
    int	zone;
    char buf[MAX_STRING_LENGTH], zonenum[MAX_INPUT_LENGTH];
    index_table<game_data*> *which_i = 0;
    index_table<game_data*>::iterator it;
    int	bottom = 0, top = 0;
    string_block	sb;

    if (IS_NPC(ch))
        return;

    argument = one_argument(argument, buf);

    if (is_abbrev(buf, "zones")) {
        vector<zone_data, collectable>::iterator	zd;
        int				zone = 0;

        bottom = 0;
        sb.append(
            "# Zone   name                        lifespan age     rooms     reset   pcs"
            "\n\r");

        for(zd = zone_table.begin() ; zd != zone_table.end() ; zd++, zone++) {
            char	*mode;

            switch((*zd).reset_mode) {
            case 0:
                mode = "never";
                break;
            case 1:
                mode = "ifempty";
                break;
            case 2:
                mode = "always";
                break;
            default:
                mode = "!unknown!";
                break;
            }
            sb.printf("%4d %-32s %4dm %4dm %6d-%-6d %-8.8s %d\n\r",
                      zone, (*zd).name, (*zd).lifespan,
                      (*zd).age, bottom, (*zd).top,
                      mode, (*zd).pcs_in_zone);
            bottom = (*zd).top+1;
        }
    } else if(is_abbrev(buf, "objects")) {
        which_i = (index_table<game_data*>*) &obj_index;
        goto do_list;
    } else if(is_abbrev(buf, "mobiles")) {
        which_i = (index_table<game_data*>*) &mob_index;

do_list:
        only_argument(argument, zonenum);
        zone = -1;
        if (1==sscanf(zonenum,"%d", &zone) &&
                ( zone<0 || zone > (int) zone_table.size()))
            sb.append("That is not a valid zone_number\n\r");

        else {
            if (zone>=0) {
                bottom = zone ? (zone_table[zone-1].top+1) : 0;
                top = zone_table[zone].top;
            }

            sb.append("VNUM  count limit names\n\r");
            int objn = 0;
            for(it = which_i->begin() ; it != which_i->end() ; ++it, ++objn)
                if((*it).pos) {
                    if((zone >= 0) ? (objn<bottom || objn>top)
                            : !isname(zonenum, (*it).name))
                        continue;	/* optimize later*/

                    sb.printf("%5d %4d %4d  %s\n\r",
                              objn, (*it).number, (*it).limit,
                              (*it).name.data());
                }
        }


    } else if (is_abbrev(buf, "rooms")) {
        only_argument(argument, zonenum);

        sb.append("VNUM  rnum type         name [BITS]\n\r");
        if (is_abbrev(zonenum, "death")) {
            room_iterate(print_death_room, &sb);
        } else if (is_abbrev(zonenum, "nomagic")) {
            room_iterate(print_nomagic_room, &sb);
        } else if (1!=sscanf(zonenum,"%d", &zone) ||
                   zone<0 || zone>(int) zone_table.size()) {
            sb.append("I need a zone number with this command\n\r");


        } else {
            show_room_zone_struct	srzs;

            srzs.bottom = zone ? (zone_table[zone-1].top+1) : 0;
            srzs.top = zone_table[zone].top;

            srzs.blank = 0;
            srzs.sb = &sb;
            room_iterate(show_room_zone, &srzs);

            if (srzs.blank) {
                sb.printf("rooms %d-%d are blank\n\r", srzs.startblank,
                          srzs.lastblank);
                srzs.blank = 0;
            }
        }

    } else if (is_abbrev(buf, "errors")) {
        sb.printf("Room Errors\n\r-----------\n\r");
        room_iterate(show_room_errors, &sb);
    }
    else if (is_abbrev(buf, "exits")) {
        show_int_struct sis;

        only_argument(argument, zonenum);
        if (!*zonenum || !isdigit(*zonenum))
            sb.append("That is not a valid room number.\n\r");

        else {
            sis.num = atoi(zonenum);
            sis.sb = &sb;
            sb.printf("Rooms with exit to room %d:\n\r", sis.num);

            room_iterate(show_room_exits, &sis);
        }
    }
    else if (is_abbrev(buf, "key")) {
        show_int_struct sis;

        only_argument(argument, zonenum);
        if (!*zonenum || !isdigit(*zonenum))
            sb.append("That is not a valid key number.\n\r");

        else {
            sis.num = atoi(zonenum);
            sis.sb = &sb;
            sb.printf("Locks which fit key %d:\n\r", sis.num);

            room_iterate(show_room_key, &sis);
            object_iterate(show_obj_key, &sis);
        }
    } else if(is_abbrev(buf, "shoperr")) {
        check_shops(ch);
    } else {
        sb.append("Usage:\n\r"
                  "  show zones\n\r"
                  "  show (objects|mobiles) (zone#|name)\n\r"
                  "  show rooms (zone#|death|nomagic)\n\r"
                  "  show errors\n\r"
                  "  show exits <room number>\n\r"
                  "  show key <key number>\n\r");
    }
    sb.page_string(ch);
}

extern time_record	busy_times[];
extern int			busy_count;

class pulse_timer : public event_t {
public:
    pulse_timer(char_data* who, int pulse)
            : event_t("Pulse Timer") {
        m_who = who->Ident();
        m_pulse = pulse;
        gettimeofday(&m_start, NULL);
    }

    void process(int now) {
        char_data* ch;
        timeval	end;

        if((ch = FindChar(m_who))) {
            double elapsed;

            gettimeofday(&end, NULL);

            send_to_char("Pulse Timer fired\n\r", ch);

            end = timediff(end, m_start);
            elapsed = tv_double(end);
            print_ch(ch, "Real Time:  %12.6f\n\r", elapsed);

            m_pulse = now - m_pulse;
            while(m_pulse < 0)
                m_pulse += PULSE_PER_MUD_HOUR;
            print_ch(ch, "Tick Time:  %5ld\n\r", m_pulse);

            elapsed = elapsed / (double) m_pulse;
            print_ch(ch, "Avg. Time:  %12.6f\n\r", elapsed);

            tr_dump_char(ch, busy_times, busy_count);
        }

        delete this;
    }

private:
    struct timeval	m_start;
    long		m_pulse;
    CHARACTER		m_who;
};

void do_debug(COMMAND_ARGS) {
    char flag[MAX_INPUT_LENGTH];

    argument = one_argument(argument, flag);

    if(!*flag)
        return;

    switch(atoi(flag)) {
    case 1:
#ifndef USE_GC

        one_argument(argument, flag);
        malloc_debug(atoi(flag));
#else

        send_to_char("memory debugging disabled with GC in use\n\r", ch);
#endif

        break;

    case 2:
#ifdef HAVE_MALLINFO

        {
            mallinfo	mi;
            mi = mallinfo();

            print_ch(ch, "arena:        %x\n\r", mi.arena);
            print_ch(ch, "ordblks:      %x\n\r", mi.ordblks);
            print_ch(ch, "smblks:       %x\n\r", mi.smblks);
            print_ch(ch, "hblks:        %x\n\r", mi.hblks);
            print_ch(ch, "hblkhd:       %x\n\r", mi.hblkhd);
            print_ch(ch, "usmblks:      %x\n\r", mi.usmblks);
            print_ch(ch, "fsmblks:      %x\n\r", mi.fsmblks);
            print_ch(ch, "uordblks:     %x\n\r", mi.uordblks);
            print_ch(ch, "fordblks:     %x\n\r", mi.fordblks);
            print_ch(ch, "keepcost:     %x\n\r", mi.keepcost);
            print_ch(ch, "mxfast:       %x\n\r", mi.mxfast);
            print_ch(ch, "nlblks:       %x\n\r", mi.nlblks);
            print_ch(ch, "grain:        %x\n\r", mi.grain);
            print_ch(ch, "uordbytes:    %x\n\r", mi.uordbytes);
            print_ch(ch, "allocated:    %x\n\r", mi.allocated);
            print_ch(ch, "treeoverhead: %x\n\r", mi.treeoverhead);
        }

#else
        send_to_char("Memory usage info disabled for this platform\n\r", ch);
#endif

        break;

    case 3:
        for(int i = 0 ; i < busy_count ; ++i)
            tr_reset(busy_times + i, NULL);
        send_to_char("Busy Times reset\n\r", ch);
        new pulse_timer(ch, next_pulse(300));
        send_to_char("Pulse Timer Started\n\r", ch);
        break;

    case 4:
        send_to_char("Busy Times:\n\r", ch);
        tr_dump_char(ch, busy_times, busy_count);
        break;

    case 5:
        for(int i = 0 ; i < busy_count ; ++i)
            tr_reset(busy_times + i, NULL);
        break;
    }
}

void do_home(COMMAND_ARGS) {
    send_to_char("The home command has been replaced with \"set home\"\n\r",
                 ch);
}

void do_invis(COMMAND_ARGS) {
    int	level;

    if (cmd == 242 && !IS_GOD(ch))
        return;

    if (cmd != 242) {
        appear(ch);
        ch->invis_level = 0;
        return;
    }

    if (scan_number(argument, &level)) {
        if (level<0)
            level=0;
        else if (level>GET_TRUST(ch))
            level = GET_TRUST(ch);
        GET_INVIS_LEV(ch) = level;
        print_ch(ch,"Invis level set to %d.\n\r", level);
    } else {
        if (GET_INVIS_LEV(ch) > 0) {
            GET_INVIS_LEV(ch) = 0;
            send_to_char("You are now totally visible.\n\r",ch);
        } else {
            GET_INVIS_LEV(ch) = GET_TRUST(ch);
            send_to_char("You are now invisible to everyone below your level.\n\r",ch);
        }
    }
}

void do_create(COMMAND_ARGS) {
    int i, count, start, end;

    if (!IS_GOD(ch)) {
        return;
    }


    count = sscanf(argument, "%d %d", &start, &end);
    if (count < 2) {
        send_to_char(" create <start> <end>\n\r", ch);
        return;
    }
    if (start > end) {
        send_to_char(" create <start> <end>\n\r", ch);
        return;
    }

    send_to_char("You form much order out of Chaos\n\r", ch);
    for (i = start; i<= end; i++) {
        if (!real_roomp(i))
            CreateOneRoom(i);
    }

}


void CreateOneRoom(dword loc_nr) {
    room_data *rp;
    char buf[256];

    rp = room_find_or_create(loc_nr);

    rp->number = loc_nr;
    if(zone_table.size() > 0) {
        vector<zone_data, collectable>::iterator it;

        /* OBS: Assumes ordering of input rooms */
        for(it = zone_table.begin() ;
                it != zone_table.end() && rp->number > (*it).top ;
                ++it)
            ;

        if(it == zone_table.end()) {
            fprintf(stderr, "Room %ld is outside of any zone.\n", rp->number);
        }

        rp->zone = it - zone_table.begin();
    }
    snprintf(buf, sizeof(buf), "%ld", loc_nr);
    rp->name = buf;
    rp->description = "Empty\n";
}

typedef struct {
    char* cmd;
    int   bits_off;
    int   bits_on;
    char* mesg;
}
flag_table;

flag_table* find_flag(const char* str, flag_table* table) {
    while(table->cmd) {
        if(is_abbrev(str, table->cmd))
            return table;
        table++;
    }

    return NULL;
}

void do_judge(COMMAND_ARGS) {
    char	buf[MAX_INPUT_LENGTH];
    struct	char_data* victim;
    flag_table	judge_table[] =
        {
            { "killer",	0,		PLR_PKILLER,	"a killer" },
            { "nokiller",	PLR_PKILLER,	0,		"not a killer" },
            { "loser",	0,		PLR_LOSER,	"open season" },
            { "noloser",	PLR_LOSER,	0,		"not open season" },
            { "thief",	0,		PLR_THIEF,	"a thief" },
            { "nothief",	PLR_THIEF,	0,		"not a thief" },
            { "innocent",	PLR_THIEF | PLR_PKILLER | PLR_LOSER,
              0,		"innocent" },
            { NULL }
        };
    flag_table	*the_flag;
    int	tflag;
    char_data *i;

    argument = one_argument(argument, buf);

    if(!*buf) {
        send_to_char("Who do you wish to judge?\n\r", ch);
        return;
    }

    if((victim = get_char_vis(ch, buf)) == NULL) {
        send_to_char("Can't find that person.\n\r", ch);
        return;
    }

    if(!IS_PC(victim)) {
        send_to_char("That's just a foolish mob!\n\r", ch);
        return;
    }

    if(GET_TRUST(victim) > GET_TRUST(ch)) {
        send_to_char("They appeal to a higher court, themselves...\n\r", ch);
        return;
    }

    one_argument(argument, buf);
    tflag = victim->flags;
    if(!*buf) {
        int guilty = 0;

        if(IS_SET(victim->flags, PLR_LOSER)) {
            send_to_char("It's open season on them.\n\r", ch);
            guilty++;
        }
        if(IS_SET(victim->flags, PLR_PKILLER)) {
            send_to_char("That person is a killer.\n\r", ch);
            guilty++;
        }
        if(IS_SET(victim->flags, PLR_THIEF)) {
            send_to_char("That person is a thief.\n\r", ch);
            guilty++;
        }
        if(!guilty)
            send_to_char("That person is innocent.\n\r", ch);
    } else if(!(the_flag = find_flag(buf, judge_table))) {
        send_to_char("Judge them how?\n\r", ch);
    } else {
        victim->flags &= ~the_flag->bits_off;
        victim->flags |= the_flag->bits_on;

        if(ch != victim) {
            snprintf(buf, sizeof(buf), "You judge $N %s", the_flag->mesg);
            act(buf, FALSE, ch, NULL, victim, TO_CHAR);
            snprintf(buf, sizeof(buf), "$n has judged you %s", the_flag->mesg);
            act(buf, FALSE, ch, NULL, victim, TO_VICT);
        } else {
            print_ch(ch, "You judge yourself %s\n\r", the_flag->mesg);
        }
        snprintf(buf, sizeof(buf), "$n has judged $N %s", the_flag->mesg);
        act(buf, FALSE, ch, NULL, victim, TO_WORLD_NOTVICT);

        if( (IS_SET( tflag, PLR_PKILLER) || IS_SET( tflag, PLR_LOSER) ||
                IS_SET( tflag, PLR_THIEF) ) &&
                !(IS_SET(victim->flags, PLR_PKILLER) ||
                  IS_SET(victim->flags, PLR_LOSER) ||
                  IS_SET(victim->flags, PLR_THIEF) ) ) {

            EACH_CHARACTER(i) {
                if( i->specials )
                    for(SpecialProc* sp = i->specials ; sp ; sp = sp->next)
                        if( sp->name == "bounty_hunter" )
                            RemHated(i, ch );
            }
            END;
        }//end bigass iff
    }//end long else
}//end func


int finger_input(process_t* proc, char* line, int len) {
    char_data*	ch;

    if((ch = FindChar((CHARACTER) proc->refcon)) != NULL)
        send_to_char(line, ch);

    return 0;
}

void do_finger(COMMAND_ARGS) {
    char_data*	victim;
    const char*	targ;
    char	buf[256];

    one_argument(argument, buf);

    if((victim = get_char_vis(ch, buf)) == NULL) {
        send_to_char("Can't find 'em anywhere.\n\r", ch);
        return;
    }

    if(!(victim->desc)) {
        send_to_char("Need a connection for that\n\r", ch);
        return;
    }

    targ = victim->hostname;
    while(*targ == '?')
        targ++;

    if(!strchr(targ, '@')) {
        memmove(buf + 1, targ, strlen(targ) + 1);
        buf[0] = '@';
        targ = buf;
    }

    if(!(process_create((void*) ch->Ident(),
                        NULL, finger_input, finger_input,
                        "/usr/bin/finger", "finger", targ, NULL)))
        send_to_char("Can't launch finger.\n\r", ch);
}

void do_skills(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH];
    char skill[MAX_INPUT_LENGTH];
    char value[MAX_INPUT_LENGTH];
    char_data* victim;
    spell_info* sinfo;

    argument = one_argument(argument, name);
    argument = get_quoted(argument, skill);
    argument = one_argument(argument, value);

    if(!name[0]) {
        send_to_char("usage: skills <player> [<skill> [<value>]]\n\r", ch);
        return;
    }

    if((victim = get_char_vis_world(ch, name, NULL)) == NULL) {
        send_to_char("can't find 'em\n\r", ch);
        return;
    }

    if(!victim->skills) {
        send_to_char("They don't know nothing\n\r", ch);
        return;
    }

    if(!skill[0]) {
        string_block sb;
        int col, i;

        for(i = 0, col = 0 ; i < MAX_SKILLS ; ++i) {
            spell_info*	skill;

            if(victim->skills[i].learned > 0 &&
                    (skill = spell_by_number(i)) != NULL) {
                sb.printf("%3d%c%-19s%s",
                          victim->skills[i].learned,
                          CanLearn(victim, skill) ? ' ' : '*',
                          skill->name,
                          ((col++ % 3) == 2) ? "\n\r" : "   ");
            }
        }

        if(col % 3)
            sb.append("\n\r");

        sb.page_string(ch);

        return;
    }

    if(!(sinfo = locate_spell(skill, FALSE))) {
        send_to_char("You don't know of it.\n\r", ch);
        return;
    }

    if(value[0])
        victim->skills[sinfo->skill].learned = atoi(value);

    print_ch(ch, "%19s %3d%c\n\r",
             sinfo->name,
             victim->skills[sinfo->skill].learned,
             CanLearn(victim, sinfo) ? ' ' : '*');
}

void do_wizlock(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];

    argument = one_argument(argument, buf);

    if(!*buf) {
        print_log("WizLock is now %d", WizLock);
    } else if(GET_TRUST(ch) < 5) {
        send_to_char("Not yet shorty.\n\r", ch);
    } else if(isdigit(*buf)) {
        WizLock = atoi(buf);
        if(WizLock > MAX_TRUST)
            WizLock = MAX_TRUST;
        print_log("WizLock is now %d", WizLock);
    } else if (is_abbrev(buf, "all")) {
        if (WizLock)
            send_to_char("Its already on!\n\r", ch);
        else {
            WizLock = 1;
            print_log("WizLock is now %d", WizLock);
        }
    } else if (is_abbrev(buf, "off")) {
        if (!WizLock)
            send_to_char("Its already off!\n\r", ch);
        else {
            log("WizLock is now off.");
            WizLock = 0;
        }
    } else
        send_to_char("Usage: wizlock <level>|on|off\n\r", ch);
}

void do_bolt(COMMAND_ARGS) {
    char	name[MAX_INPUT_LENGTH];
    char_data*	victim;

    argument = one_argument(argument, name);
    if(!*name) {
        send_to_char("Bolt who?\n\r", ch);
        return;
    }

    if((victim = get_char_vis_world(ch, name, NULL)) == NULL) {
        send_to_char("You can't seem to find them.\n\r", ch);
        return;
    }

    if(GET_TRUST(victim) > GET_TRUST(ch) ||
            ((GET_TRUST(victim) == GET_TRUST(ch)) && (number(1, 2) == 1))) {
        act("They carelessly return your lightning bolt.",
            FALSE, ch, NULL, victim, TO_CHAR);
        act("$n throws a lightning bolt at $N who casually returns it.",
            FALSE, ch, NULL, victim, ACT_TO_ROOM | ACT_TO_WORLD | ACT_TO_ZONE);
        act("$n throws a lightning bolt which you casually return.",
            FALSE, ch, NULL, victim, TO_VICT);

        GET_HIT(ch) = 1;
        GET_MANA(ch) = 1;
        GET_MOVE(ch) = 1;
    } else {
        act("You strike $N down with a lightning bolt.",
            FALSE, ch, NULL, victim, TO_CHAR);
        act("$n strikes $N with a lightning bolt.",
            FALSE, ch, NULL, victim, ACT_TO_ROOM | ACT_TO_WORLD | ACT_TO_ZONE);
        act("$n strikes you down with a lighting bolt.",
            FALSE, ch, NULL, victim, TO_VICT);

        GET_HIT(victim) = 1;
        GET_MANA(victim) = 1;
        GET_MOVE(victim) = 1;
    }
}
