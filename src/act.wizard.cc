/*************************************************************************
*  file: actwiz.c , Implementation of commands.           Part of DIKUMUD *
*  Usage : Wizard Commands.                                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998-2002 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2003/04/28 12:12:29 $
*  $Revision: 1.253 $
************************************************************************* */

#include "system.h"

#include <cstdio>
#include <cctype>
#if HAVE_STDLIB_H
#include <cstdlib>
#endif
#if HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <sys/time.h>
#ifdef HAVE_MALLOC_H
#include <malloc.h>
#endif
#ifdef NEED_CRYPT_H
#include <crypt.h>
#endif

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "interp.h"
#include "cmdtab.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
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
#include "shop.h"
#include "find.h"
#include "textfiles.h"
#include "opinion.h"
#include "CGuild.h"
#include "help.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef HAVE_UNISTD_H
    char* crypt(const char*, const char*);
#endif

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
    } END;
}

void trans_affects(char_data *from, char_data *to) {

    while(!from->affected.empty()) {
        // form and stone fist should not persist across poly/tree/shift etc.
        //	if( af->type() == SKILL_FORM || af->type() == SPELL_STONE_FIST )
        //	  af->expire();
        //	else
        from->affected.front()->transfer(to, from);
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

    victim->set_modified();
}

void give_reimb_items(char_data* ch, int level) {
    obj_data* obj;
    class {
    public:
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
    bool done=false;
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
                false, ch, 0, 0, TO_LOG);
            AUTH_PLAYER = 0;
            flag = NEWBIE_START;
        } else if(is_abbrev(name, "no")) {
            act("$n has denied all new chars.",
                false, ch, 0, 0, TO_LOG);
            AUTH_PLAYER = -1;
            flag = NEWBIE_AXE;
        } else if(is_abbrev(name, "ask")) {
            act("$n has turned on new character authorization.",
                false, ch, 0, 0, TO_LOG);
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
    done = false;

    EACH_DESCRIPTOR(d) {
        char_data* tmp_char = FindChar(d->character);
        if((tmp_char) && tmp_char->name &&
                d->connected == CON_AUTH) {
            if(!name[0] || !str_cmp(GET_IDENT(tmp_char), name)) {
                done = true;

                if(flag == -2) {
                    print_ch(ch, "%-20s: %s\n\r",
                             GET_REAL_NAME(tmp_char).c_str(),
                             d->hostname.c_str());
                } else if(flag == -1) {
                    SEND_TO_Q(argument, d);
                    SEND_TO_Q("\n\r", d);
                    snprintf(buf, sizeof(buf), "do_auth: $n sent $N '%s'",
                             argument);
                    act(buf, true, ch, 0, tmp_char, TO_LOG);
                } else if(flag == NEWBIE_START) {
                    d->auth_state = NEWBIE_START;
                    SEND_TO_Q("You have been accepted.  Press enter\n\r", d);
                    act("do_auth: $n allowed $N",
                        true, ch, 0, tmp_char, TO_LOG);
                } else if(flag == NEWBIE_AXE) {
                    SEND_TO_Q("You have been denied.  Press enter\n\r", d);
                    d->auth_state = NEWBIE_AXE;
                    act("do_auth: $n denied $N",
                        true, ch, 0, tmp_char, TO_LOG);
                }

                if(name[0])
                    break;
            }
        }
    } END;


    /*
      if not found, return error
      */
    if(!done)
        send_to_char("That player was not found.\n\r", ch);
}

const char* salt(void)
{
    const char encode[] =
	"./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    static char str[3];

    str[0] = encode[rand() & 0x3f];
    str[1] = encode[rand() & 0x3f];
    str[2] = 0;

    return str;
}

void do_passwd(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH], npasswd[MAX_INPUT_LENGTH];
    char_data* player;
    bool loaded = false;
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
        if(NULL == (player = get_player(NULL, name)))
	{
	    if(!(player = LoadChar(name))) {
		send_to_char("No such player\n\r", ch);
		return;
	    }
	    loaded = true;
	}

        /*
        * Check if the guy should be doing this
        */
        if(GET_TRUST(ch) <= GET_TRUST(player)) 
	{
            send_to_char("You can't do that!\n\r", ch);
	    if(loaded)
		delete player; //clean up.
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

    player->password = crypt(npasswd, salt());

    /*
     *   save char to file
     */
    AutoSave(ch, player, player->in_room, true, false);

    /*
     * and delete them from memory
     */
    if(player != ch && loaded)
       delete player;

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

    fp = MakeZoneFile(ch);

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
            CHAR_IN_GDLIST(p, room->people) {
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
                    OBJ_IN_GDLIST(o, p->carrying) {
                        if (o->item_number >= 0) {
                            com = 'G';
                            arg1 = ObjVnum(o);
                            arg2 = obj_index[o->item_number].number;
                            arg3 = 0;
                            Zwrite(fp, com, 1, arg1, arg2, arg3, OBJ_SHORT(o));
                            RecZwriteObj(fp, o);
                        }
		    } END;
                }
	    } END;

            /*
             *  write out objects in rooms
             */
            OBJ_IN_GDLIST(o, room->contents) {
                if (o->item_number >= 0) {
                    com = 'O';
                    arg1 = ObjVnum(o);
                    arg2 = obj_index[o->item_number].number;
                    arg3 = i;
                    Zwrite(fp, com, 0, arg1, arg2, arg3, OBJ_SHORT(o));
                    RecZwriteObj(fp, o);
                }
	    } END;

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
                false, ch, 0, tch, TO_WORLD_NOTVICT);
        else
            act("$n high fives $mself.", true, ch, 0, tch, TO_ROOM);
        act("You high five yourself.", false, ch, 0, tch, TO_CHAR);
    } else if (IS_GOD(tch) && IS_GOD(ch)) {
        act("Time stops for a moment as $n and $N high five.",
            false, ch, 0, tch, TO_WORLD_NOTVICT);
        act("Time stops for a moment as you high five $N.",
            false, ch, 0, tch, TO_CHAR);
        act("Time stops for a moment as $n high fives you.",
            false, ch, 0, tch, TO_VICT);
    } else {
        act("$n gives you a high five.", true, ch, 0, tch, TO_VICT);
        act("You give a hearty high five to $N.", true, ch, 0, tch, TO_CHAR);
        act("$n and $N do a high five.", true, ch, 0, tch, TO_NOTVICT);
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

    /* if (IS_NPC(ch) && (cmd != cmd_fake))
       return; */

    if (apply_soundproof(ch)) {
        return;
    }


    while(isspace(*argument))
        argument++;

    if(!*argument)
        send_to_char("Yes.. But what?\n\r", ch);
    else {
        snprintf(buf,sizeof(buf),"~%s %s", ch->StrIdent().c_str(), escape(argument));
        sub_write(buf, ch, false, TO_ROOM);
        if(IS_SET(ch->flags, PLR_ECHO)) {
            snprintf(buf, sizeof(buf), "%s %s", GET_NAME(ch).c_str(), escape(argument));
            sub_write(buf, ch, false, TO_CHAR);
        } else
            send_to_char("Ok.\n\r", ch);
    }
}

// function for expanding echo/secho/system input.
void echo_expand(const char* buf,char* outbuf, int size) {
    const char* ptr=buf;
    char* ptr2=outbuf;
    while(*ptr != '\0' && size >1) {
        if (*ptr == '\\') {
            ptr++;
            if (*ptr != '\0') {
                *ptr2++ = *ptr++;
                size--;
            }
        } else if (*ptr == '`') {
            *ptr2++ = '\n';
            size--;
            if (size<=1)
                continue;
            *ptr2++ = '\r';
            size--;
            ptr++;
        } else {
            *ptr2++ = *ptr++;
            size--;
        }
    }
    *ptr2= '\0';
}

class SendToFlagged :public SendTo {
public:
    SendToFlagged(char_data* sender, const char* params) {\
        echomaker=sender;
        char buf[MAX_INPUT_LENGTH + 3];
        deadish=false;
        asleep=false;
        awake=false;
        inside=false;
        outside=false;
        world=false;
        room=false;
        zone=false;
        donothing=false;
        
        const char* ptr;
        ptr=params;
        bool done=false;
        while (!done) {
            while (isspace(*ptr))
                ptr++;
                
            if (ptr[0]=='-') {
                ptr++;
                switch(*ptr) {
                case 'd':
                    deadish=true;
                    break;
                case 's':
                    asleep=true;
                    break;
                case 'a':
                    awake=true;
                    break;
                case 'o':
                    outside=true;
                    break;
                case 'i':
                    inside=true;
                    break;
                default:
                    send_to_char("Invalid flag passed.\n\r", sender);
                    send_to_char("Valid flags are -a -s -d -o and -i.\n\r", sender);
                    break;
                 }
                 if (*ptr!='\0')
                     ptr++;
            } else {
                done=true;
            }
        }

        ptr=one_argument(ptr,buf);
        
        if (buf[0]=='\0') {
            send_to_char("Need a target.\n\r", sender);
            donothing=true;
        } else if (!str_cmp(buf, "room")) {
            room=true;
        } else if (!str_cmp(buf, "zone")) {
            zone=true;
        } else if (!str_cmp(buf, "world")) {
            world=true;
        } else if ((target=get_char_vis(sender,buf))==NULL) {
            send_to_char("secho who??\n\r", sender);
            donothing=true;
        }
        
        if (!deadish&&!asleep&&!awake) {
            deadish=true;
            asleep=true;
            awake=true;
        }
        if (!inside&&!outside) {
            inside=true;
            outside=true;
        }
    }
   
    ~SendToFlagged() {}
   
    bool operator()(char_data* ch) {
        if (donothing)
            return false;
        if (!outside && OUTSIDE(ch))
            return false;
        if (!inside && !OUTSIDE(ch))
            return false;
        if (!awake && (GET_POS(ch)>POSITION_SLEEPING))
            return false;        
        if (!asleep && (GET_POS(ch)==POSITION_SLEEPING))
            return false;        
        if (!deadish && (GET_POS(ch)<=POSITION_SLEEPING))
            return false;        
        if (room) 
            return echomaker->in_room==ch->in_room;
        else if (zone)
            return same_zone(echomaker, ch);
        else if (world)
            return true;
        else if (target==ch)
            return true;
        return false;
    }
   
private:
// flags for selection - sent if any are set true - and applies to target
    bool deadish;
    bool asleep;
    bool awake;
    bool inside;
    bool outside;

// flags for indicating target to send to.
    bool world;
    bool zone;
    bool room;
    char_data* target;
    
// extras needed to make it work.
    char_data* echomaker;
    bool donothing;
};

const char* skip_flags(const char* ptr) {
    while (true) {
        while (isspace(*ptr))
            ptr++;
            
        if (ptr[0]=='-') {
            ptr++;
            if (*ptr!='\0')
               ptr++;
        } else 
            break;
    }
    return ptr;
}

void do_echo(COMMAND_ARGS)
{
    char buf[MAX_INPUT_LENGTH + 3];
    char outbuf[MAX_INPUT_LENGTH*3];

    if (cmd==cmdSecho) {
        SendToFlagged sendthing(ch, argument);
        argument=skip_flags(argument);
        argument=one_argument(argument, buf);

        while(isspace(*argument))
            argument++;
                
        if (*buf != '\0') {
            snprintf(buf,sizeof(buf),"%s\n\r", argument);
            echo_expand(buf,outbuf,sizeof(outbuf));
            if (sendthing.send(outbuf))
                send_to_char("Ok.\n\r", ch);
            else
                send_to_char("No valid targets.\n\r", ch);
        } else {
            send_to_char("secho who??\n\r", ch);
        }
        return;
    }
    
    // must be echo ...

    while(isspace(*argument))
        argument++;
        
    snprintf(buf,sizeof(buf),"%s\n\r", argument);
    echo_expand(buf,outbuf,sizeof(outbuf));
    if(!IS_SET(ch->flags, PLR_ECHO))
        send_to_room_except(outbuf, ch->in_room, ch);
    else
        send_to_room(outbuf,ch->in_room);
    send_to_char("Ok.\n\r", ch);
}

void do_system(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH + 5];
    char outbuf[MAX_INPUT_LENGTH*3];

    while(isspace(*argument))
        argument++;

    if(!*argument)
        send_to_char("That must be a mistake...\n\r", ch);
    else	{
        snprintf(buf,sizeof(buf),"\n\r%s\n\r", argument);
        echo_expand(buf,outbuf,sizeof(outbuf));
        send_to_all_regardless(outbuf);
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
                false, victim, 0, 0, TO_ROOM);
            target = ch->in_room;
            char_from_room(victim);
            char_to_room(victim,target);
            act("$n arrives with a blinding flash of green light.",
                false, victim, 0, 0, TO_ROOM);
            act("$n has transferred you!",false,ch,0,victim,TO_VICT);
            do_look(victim,"",cmdLook);
            send_to_char("Ok.\n\r",ch);
        }
    } else			/* Trans All */ {
        EACH_DESCRIPTOR(i) {
            char_data* tmp_char = FindChar(i->character);
            if (!tmp_char || (GET_TRUST(ch) < GET_TRUST(tmp_char)))
                continue;
            if (tmp_char != ch && i->connected == CON_PLAYING) {
                victim = tmp_char;
                act("$n disappears with a loud bang!", false, victim, 0, 0, TO_ROOM);
                target = ch->in_room;
                char_from_room(victim);
                char_to_room(victim,target);
                act("$n arrives with a blinding flash of green light.", false, victim, 0, 0, TO_ROOM);
                act("$n has transferred you!",false,ch,0,victim,TO_VICT);
                do_look(victim,"",cmdLook);
            }
	} END;

        send_to_char("Ok.\n\r",ch);
    }
}


bool at_internals(char_data* ch, int location, const char* command) {
    int original_loc;
    
    // make sure destination room exists
    if(!real_roomp(location)) {
        print_log("at %d: room doesn't exist", location);
        return true;
    }

    /* check for peeking */
    if (IS_SET(real_roomp(location)->room_flags, GOD_RM) &&
            (GET_TRUST(ch) < TRUST_LORD)) {
        send_to_char(
            "If they wanted you nosing around it wouldn't be GOD_ROOM, now would it?\n\r",
            ch);
        return true;
    }

    /* a location has been found. */
    original_loc = ch->in_room;
    char_from_room(ch);
    char_to_room(ch, location);

    command_interpreter(ch, command, 0);

    /* check if the guy's still there */
    CHAR_IN_GDLIST(target_mob2, real_roomp(location)->people) {
        if (ch == target_mob2) {
            char_from_room(ch);
            char_to_room(ch, original_loc);
            return true;
        }
    } END;
    return false;
}

// seems as good a place as any for the moment.
bool PlayerIterator::iterate(void) {
    descriptor_data *i;
    EACH_DESCRIPTOR(i) {
        char_data* tmp_char = FindChar(i->character);
        if (tmp_char)
            if(operator()(tmp_char))
                return true;
    } END;
    return false;
}

class AtIterator : public PlayerIterator {
public:
    AtIterator(char_data* ch, const char* targ, const char* comm) {
        at_user=ch;
        world=false;
        zone=false;
        room=false;
        if (!str_cmp(targ, "world"))
            world=true;
        if (!str_cmp(targ, "zone"))
            zone=true;
        if (!str_cmp(targ, "room"))
            room=true;
        if (comm!=NULL)
            command=comm;
    }
    
    ~AtIterator() {}
    
    bool operator()(char_data* ch) {
        if ((room && (at_user->in_room==ch->in_room)) ||
                (zone && same_zone(at_user, ch)) ||
                (world))
            return !at_internals(at_user, ch->in_room, special(ch));
        return false;
    }
private:
    sstring_t special(char_data* ch) {
        sstring_t temp=command;
        sstring_t::size_type pos=0;
        while ((pos=temp.find("~n",pos))!=sstring_t::npos) {
            temp.replace(pos,2,GET_REAL_NAME(ch));
        }
        pos=0;
        while ((pos=temp.find("~N",pos))!=sstring_t::npos) {
            temp.replace(pos,2,GET_NAME(ch));
        }
        pos=0;
        while ((pos=temp.find("~t",pos))!=sstring_t::npos) {
            temp.replace(pos,2,"~");
            pos++;
        }
        return temp;
    }
// store base commands and what counts for valid targets.
    sstring_t command;
    bool room;
    bool world;
    bool zone;
    char_data* at_user;
};

void do_at(COMMAND_ARGS) {
    char command[MAX_INPUT_LENGTH], loc_str[MAX_INPUT_LENGTH];
    int loc_nr, location;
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
// TRUST_GOD is arbitary - but probably not wise to expose this to all immediately
    } else if ((GET_TRUST(ch)>TRUST_GOD) && (!str_cmp(loc_str,"room") || !str_cmp(loc_str,"zone") || !str_cmp(loc_str, "world"))) {
        AtIterator atprocess(ch, loc_str, command);
        atprocess.iterate();
        return;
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
    
    at_internals(ch, location, command);

}


void do_goto(COMMAND_ARGS) {
    char buf[MAX_INPUT_LENGTH];
    int loc_nr, location;
    char_data *target_mob;
    obj_data *target_obj;
    room_data* rp;
    bool new_room = false;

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
                new_room = true;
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
        CHAR_IN_GDLIST(v, real_roomp(ch->in_room)->people) {
            if((ch != v) && !is_stealthy(v, ch)) {
                act("$n steps into the shadows.", false, ch, 0, v, TO_VICT);
            }
	} END;
    } else {
        act("$n steps into the shadows.", false, ch, 0, 0, TO_ROOM);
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
        CHAR_IN_GDLIST(v, real_roomp(ch->in_room)->people) {
            if((ch != v) && !is_stealthy(v, ch)) {
                act("$n slowly fades into existence.", true, ch, 0,v,TO_VICT);
            }
	} END;
    } else {
        act("$n slowly fades into existence.", true, ch, 0, 0, TO_ROOM);
    }

    do_look(ch, "", cmdLook);
}

void affects_stat(game_data* k, string_block& sb) {
    char buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
        /* Routine to show what spells a char is affected by */
        if (!k->affected.empty()) {
            sb.append(
                "\n\rAffecting Spells/Skills:\n\r------------------------\n\r");
            list<affected_type*>::iterator aff;
            for(aff = k->affected.begin(); aff != k->affected.end(); aff++) {
                spell_info*	spell = spell_by_number((*aff)->type());

                sb.printf("%5.5s: '%s'\n\r",
                          spell ? spell->stype() : "spell?",
                          spell_name((*aff)->type()));

                if((*aff)->mana_cost()) {
                    game_data* caster = (*aff)->caster();
                    sb.printf("     Mana: %d  Caster: %s\n\r",
                              (*aff)->mana_cost(),
                              caster ? caster->GetName() : "not here...");
                } else if((*aff)->caster()) {
                    game_data* caster = (*aff)->caster();
                    sb.printf("     Caster: %s\n\r",
                              caster ? caster->GetName() : "not here...");
                }
                if((*aff)->duration()) {
                    if(spell && spell->type() == SPELL_TYPE_SONG) {
                        sb.printf("     Expires in %ld pulses\n\r",
                                  (*aff)->when() - pulse);
                    } else {
                        sb.printf("     Expires in %ld hours\n\r",
                                  (*aff)->duration());
                    }

                }
                for(int i = 0 ; i < (*aff)->count() ; ++i) {
                    switch((*aff)->location(i)) {
                    case APPLY_NONE:
                        break;

                    case APPLY_RESIST:
                    case APPLY_SUSC:
                    case APPLY_IMMUNE:
                        snprintbit((*aff)->modifier(i), immunity_names, buf2,sizeof(buf2));
                        sb.printf("     %s to %s\n\r",
                                  apply_types[(*aff)->location(i)], buf2);
                        break;

		    case APPLY_RACIAL_WEAPON:
			sb.printf("     Racial Weapon: %s\n\r",
				  race_info[(*aff)->modifier(i)].name);
			break;

                    default:
                        sb.printf("     Modifies %s by %ld points\n\r",
                                  apply_types[(*aff)->location(i)],
				  (*aff)->modifier(i));
                        break;
                    }
                    if((*aff)->bitvector(i)) {
                        sb.append("     Bits Set: ");
                        if (typeid(*k)==typeid(char_data))
                            snprintbit((*aff)->bitvector(i), affected_bits, buf, sizeof(buf));
                        else if (typeid(*k)==typeid(room_data))
                            snprintbit((*aff)->bitvector(i), room_bits, buf, sizeof(buf));
                        else
                            snprintf(buf, sizeof(buf), "Shouldn't be happening.");
                        sb.append(buf);
                        sb.append("\n\r");
                    }
                }
            }
        }
}

void do_stat(COMMAND_ARGS) {
    obj_affected_type *at;
    char arg1[MAX_STRING_LENGTH];
    char buf[MAX_STRING_LENGTH];
    char buf2[MAX_STRING_LENGTH];
    char buf3[MAX_STRING_LENGTH];
    room_data *rm=0;
    char_data* tch;
    char_data* k=0;
    obj_data* j=0;
    int virt;
    int count;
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
        if (rm->zone<0||rm->zone>=static_cast<int>(zone_table.size())) {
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
                  rm->name.c_str(), rm->zone, rm->number, ch->in_room);

        sb.append("Sector type: ");
        snprinttype(rm->sector_type,sector_types,buf,sizeof(buf));
        sb.append(buf);

        if(!rm->specials.empty()) {
            for(unsigned int i=0;i<rm->specials.size() ; ++i) {
                sb.append("\n\rSpecial Proc: ");
                sb.append(rm->specials[i].name);
            }
        } else
            sb.append("\n\rNo Special Proc");

        sb.append("\n\rRoom flags: ");
        snprintbit(rm->room_flags,room_bits,buf,sizeof(buf));
        sb.append(buf);
        sb.printf("  light: %ld", rm->light);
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
        CHAR_IN_GDLIST(k2, rm->people) {
            if(CAN_SEE(ch, k2)) {
                sb.append(GET_NAME(k2));
                if(IS_NPC(k2)) {
                    if(IS_SET(k2->mob_act, ACT_POLYSELF))
                        sb.printf(" (%s) (PC)\n\r",
                                  GET_REAL_NAME(k2).c_str());
                    else
                        sb.append("(MOB)\n\r");
                } else
                   sb.append("(PC)\n\r");
            }
	} END;

        if(!rm->lurkers.empty()) {
            sb.append("\n\r------- Lurkers present -------\n\r");
            CHAR_IN_GDLIST(k2, rm->lurkers) {
                sb.append(GET_NAME(k2));
                if(IS_NPC(k2)) {
                    if(IS_SET(k2->mob_act, ACT_POLYSELF))
                        sb.printf(" (%s) (PC)\n\r",
                                  GET_REAL_NAME(k2).c_str());
                    else
                        sb.append("(MOB)\n\r");
                } else
                    sb.append("(PC)\n\r");
	    } END;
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
        OBJ_IN_GDLIST(j2, rm->contents) {
            sb.append(OBJ_NAME(j2));
            sb.append("\n\r");
	} END;

        sb.append("\n\r------- Exits defined -------\n\r");
        for (int i = 0; i <= 5; i++) {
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
                snprintbit(rm->dir_option[i]->exit_info,
                          exit_bits,buf2,sizeof(buf2));
                sb.printf(
                    "Exit flag: %s \n\rKey no: %ld\n\rTo room (R-Number): %ld\n\r",
                    buf2, rm->dir_option[i]->key,
                    rm->dir_option[i]->to_room);
            }
        }
        affects_stat(rm, sb);
    } else if ((k = get_char_vis_world(ch, arg1, &count)) != 0) {
        /* mobile in world */
        snprinttype(k->sex, sex_types, buf,sizeof(buf));
        sb.append(buf);

        sb.printf(" %s - Name: '%s' [R-Number%d], In room [%ld]",
                  (!IS_NPC(k) ? "PC" : (!IS_MOB(k) ? "NPC" : "MOB")),
		  k->name.c_str(), k->nr, k->in_room);

        if(IS_SET(k->delete_flag, DELETE))
            sb.append(" DELETE");
        if(IS_SET(k->delete_flag, PROTECT))
            sb.append(" PROTECTED");
        if(IS_SET(k->delete_flag, HOUSED))
            sb.append(" HOUSED");

        sb.append("\n\r");

        sb.printf("Unique ID: %s\n\r", k->StrIdent().c_str());

        if (!IS_MOB(k))
            sb.printf("File version: %d", k->file_version);

        sb.append("\n\rShort description: ");
        sb.append(k->short_descr.length() ? k->short_descr.c_str() : "None");
        sb.append("\n\r");

        sb.append("Title: ");
        sb.append(k->title.length() ? k->title.c_str() : "None");
        sb.append("\n\r");

        sb.append("Long description: ");
        sb.append((k->long_descr.length() ? k->long_descr.c_str() : "None"));
        sb.append("\n\r");

        sb.append("Description:\n\r");
        sb.append((k->description.length() ? k->description.c_str() : "None"));
        sb.append("\n\r");

        sb.append("Local sounds: ");
        sb.append(k->sounds.length() ? k->sounds.c_str() : "None");
        sb.append("\n\r");

        sb.append("Distant sounds: ");
        sb.append((k->distant_snds.length() ? k->distant_snds.c_str() : "None"));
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
        enable_affects(k, false);
        sb.printf("Birth:  %s\r", ctime(&k->birth));
        enable_affects(k, true);
        sb.printf("Fake Birth:  %s\r", ctime(&k->birth));
        sb.printf("Last Save Time:  %s\r", ctime(&k->logon));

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
        descriptor_data* tmp_desc = FindDescriptor(k->desc);
        if (tmp_desc) {
            sb.append("Connected: ");
            snprinttype(tmp_desc->connected,connected_types,buf2,sizeof(buf2));
            sb.append(buf2);

            sb.append("  From: ");
            sb.append("Connected from: ");
            if(tmp_desc->hostname)
                sb.append(tmp_desc->hostname);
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
            if(!k->specials.empty()) {
                for(unsigned int i=0;i<k->specials.size() ; ++i) {
                    sb.append("Special Proc: ");
                    sb.append(k->specials[i].name);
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
                    GET_SKILL(k, SKILL_DUAL_WIELD) > 0) {
                sb.printf("  Offhand: %s for %ldd%ld ",
                          attack_hit_text[eq->value[3]].plural,
                          eq->value[1], eq->value[2]);
            }
        }

        sb.printf("  SPD: %d\n\r", k->mult_att);

        sb.printf("Carried weight: %d   Carried items: %d\n\r",
                  IS_CARRYING_W(k),
                  IS_CARRYING_N(k) );

        sb.printf("Items in inventory: %d  ", 
		  static_cast<int>(k->carrying.size()));

	{
	    int count2 = 0;
	    for(int i=1;i<MAX_WEAR;i++)
		if (k->equipment[i])
		    count2++;

	    sb.printf("Items in equipment: %d\n\r", count2);
	}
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
                      (leader ? GET_NAME(leader).c_str() : "NOBODY"));
            sb.append("Followers are:");
            EACH_FOLLOWER(k, fol) {
                if(CAN_SEE(k, fol)) {
                    sb.append("\n\r    ");
                    sb.append(GET_NAME(fol));
                }
	    } END;
        }

        /*  race, action pointer */
        sb.append("\n\rRace: ");
        sb.append(GET_RACE_NAME(k));

	if(k->i_immune)
	{
	    sb.append("\n\rInherently Immune to: ");
	    snprintbit(k->i_immune, immunity_names, buf,sizeof(buf));
	    sb.append(buf);
	}

	if(k->i_resist)
	{
	    sb.append("\n\rInherently Resistant to: ");
	    snprintbit(k->i_resist, immunity_names, buf,sizeof(buf));
	    sb.append(buf);
	}

	if(k->i_susc)
	{
	    sb.append("\n\rInherently Susceptible to: ");
	    snprintbit(k->i_susc, immunity_names, buf,sizeof(buf));
	    sb.append(buf);
	}

	if(k->i_affected_by)
	{
	    sb.append("\n\rInherently Affected by: ");
	    snprintbit(k->i_affected_by,affected_bits,buf,sizeof(buf));
	    sb.append(buf);
	}

        /* immunities */
        sb.append("\n\rImmune to: ");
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

        /* Showing the bitvector */
        sb.append("\n\rAffected by: ");
        snprintbit(k->affected_by,affected_bits,buf,sizeof(buf));
        sb.append(buf);

        sb.append("\n\r");
        affects_stat(k,sb);

    } else if ((j = get_obj_vis_world(ch, arg1, &count)) != 0) {
        virt = ObjVnum(j);
        sb.printf(
            "Object name: [%s], R-number: [%ld], V-number: [%d] Item type: ",
            OBJ_NAME(j).c_str(), j->item_number, virt);
        snprinttype(GET_ITEM_TYPE(j),item_types,buf2,sizeof(buf2));
        sb.append(buf2);
        sb.append("\n\r");

        sb.printf("Unique ID: %s\n\r", j->StrIdent().c_str());

        sb.printf("Short description: %s\n\rLong description:\n\r%s\n\r",
                  (OBJ_SHORT(j) ? OBJ_SHORT(j).c_str() : "None"),
                  (OBJ_DESC(j) ? OBJ_DESC(j).c_str() : "None") );

        if(GET_TRUST(ch) >= TRUST_IMP)
            sb.printf("Loader: %s\n\r", j->loader.c_str());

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

        sb.printf("\n\rLevel: %d %s\n\r",
		  GetObjectLevel(j),
		  j->auto_level ? "(auto)" : "");

        sb.append("Restrs: ");
        snprintbit(j->rest_flags, rest_bits, buf,sizeof(buf));
        sb.append(buf);

        sb.printf(
"\n\rWeight: %ld, Value: %ld, Cost/day: %ld, Timer: %ld, CWeight: %ld\n\r",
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
            sb.printf("  Carried by: %s\n\r", GET_NAME(carrier).c_str());
        else if((carrier=FindChar(j->equipped_by)))
            sb.printf("  Equipped by: %s\n\r", GET_NAME(carrier).c_str());
        else if((container=FindObject(j->in_obj)))
            sb.printf("  In object: %s\n\r", fname(OBJ_NAME(container)));
        else
            sb.append("  On floor\n\r");

        switch (j->type_flag) {
        case ITEM_LIGHT:
            sb.printf(
		      "Colour: [%ld]\n\r"
		      "Type: [%ld]\n\r"
		      "Hours: [%ld]\n\r"
		      "Intensity: [%ld]\n\r",
		      j->value[0],
		      j->value[1],
		      j->value[2],
		      j->value[3]);
            break;
        case ITEM_SCROLL:
        case ITEM_POTION:
            sb.printf("Level: %ld  Spells: %s, %s, %s\n\r",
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
            sb.printf("Level: %ld\n\r"
		      "Spell: %s\n\r"
		      "Charges: %ld/%ld\n\r",
                      j->value[0],
                      spell_name(j->value[3]),
                      j->value[2],
                      j->value[1]);
            break;
        case ITEM_WEAPON :
            sb.printf("Damage: %s for %ldd%ld\n\r",
                      attack_hit_text[j->value[3]].plural,
                      j->value[1], j->value[2]);
            break;
        case ITEM_FIREWEAPON:
            sb.printf("Strength to draw: %ld\n\r"
		      "Max range/Todam: %ld\n\r"
		      "Type: %ld",
                      j->value[0],
                      j->value[2],
                      j->value[3]);
            break;
        case ITEM_MISSILE:
            sb.printf("Percentage chance of breaking: %ld\n\r"
		      "Damage: %ldD%ld\n\r"
		      "Type: %ld\n\r",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]);
            break;
        case ITEM_ARMOR :
            sb.printf("AC-apply: [%ld]\n\r"
		      "Full Strength: [%ld]\n\r",
                      j->value[0],
                      j->value[1]);

            break;
        case ITEM_TRAP :
            sb.printf("effect flags: %ld, att type: %ld, damage level: %ld, charges: %ld\n\r",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]);
            break;
        case ITEM_CONTAINER :
            sb.printf("Max-contains: %ld\n\r"
		      "Locktype: %ld\n\r"
		      "Key: %ld\n\r"
		      "Corpse: %s\n\r",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]?"Yes":"No");
            break;
        case ITEM_DRINKCON :
            snprinttype(j->value[2],drinknames,buf2,sizeof(buf2));
            sb.printf(
                "Max-contains: %ld\n\r"
		"Contains: %ld\n\r"
		"Poisoned: %ld\n\r"
		"Liquid: %s\n\r",
                j->value[0],
                j->value[1],
                j->value[3],
                buf2);
            break;
        case ITEM_NOTE :
            sb.printf("Tongue: %ld\n\r", j->value[0]);
            break;
        case ITEM_KEY :
            sb.printf("Keytype: %ld\n\r", j->value[0]);
            break;
        case ITEM_FOOD :
            sb.printf("Makes full: %ld\n\r"
		      "Poisoned: %ld\n\r",
                      j->value[0],
                      j->value[3]);
            break;
        case ITEM_INSTRUMENT:
            snprinttype(j->value[0], instrument_types, buf2,sizeof(buf2));
            sb.printf("Type: %s\n\r"
		      "Status: %ld/%ld\n\r",
                      buf2, j->value[1], j->value[2]);
            break;
        default:
            sb.printf("Values 0-3: [%ld] [%ld] [%ld] [%ld]\n\r",
                      j->value[0],
                      j->value[1],
                      j->value[2],
                      j->value[3]);
            break;
        }

        if(!j->specials.empty()) {
            for(unsigned int i=0;i< j->specials.size() ; ++i) {
                sb.append("Special Proc: ");
                sb.append(j->specials[i].name);
		sb.append("\n\r");
            }
        } else
            sb.append("No Special Proc\n\r");

        if(!j->contains.empty()) {

            sb.append("Contains :\n\r");
            OBJ_IN_GDLIST(obj, j->contains) {
                sb.append(fname(OBJ_NAME(obj)));
                sb.append("\n\r");
            } END;
        } else
            sb.append("Contains: Nothing\n\r");

        found = false;
        for(unsigned int i = 0 ; i<j->affected.size() ; i++) {
	    at = &j->affected[i];
            if((at->location != APPLY_NONE) && (at->modifier != 0)) {
                if (!found) {
                    sb.append("Can affect char:\n\r");
                    found = true;
                }
                spell_info* applyspell;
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
                case APPLY_SKILL: {
                        applyspell=spell_by_number((at->modifier>>16) & 0xffff);
                        if (applyspell)
                            sb.printf("    Affects: %s %s By %ld\n\r", buf2, 
				      applyspell->name,
				      at->modifier & 0xffff );
                        else
                            sb.printf("    Affects: %s no. %ld By %ld\n\r", buf2, (at->modifier>>16) & 0xffff, at->modifier & 0xffff );
                    }
                    break;
                   
                default:
                    sb.printf("    Affects: %s By %ld\n\r", buf2,
                              at->modifier);
                }
            }
        }
        affects_stat(j,sb);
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
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if (tmp_desc)
        page_string(tmp_desc,bigbuf,1);
    else
        print_log("dodgy stuff going on in do_viewfile");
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
        GET_EXP(mob) = atol(parmstr);
    } else if (is_abbrev(field, "level")) {
        parm = atoi(parmstr);
        argument=one_argument(argument, parmstr);
        sscanf(parmstr,"%s", str);

        if(is_abbrev(str, "all"))
            parm2 = -1;
        else if((parm2 = search_block(str, pc_class_types, false)) < 0) {
            send_to_char("Usage: @set level <char> <level> <class>\n\r", ch);
            send_to_char("Where <class> is an abbreviation for a valid class, or the word all\n\r", ch);
            return;
        }

        if (IS_PC(mob) && (GET_TRUST(mob) > GET_TRUST(ch) && (ch != mob))) {
            print_ch(ch, "%s just tried to change your level.\n\r", GET_NAME(mob).c_str());
            return;
        }

        if(parm2 == -1) {
            for (parm2 = 0; parm2 <= MAX_LEVEL_IND; parm2++)
		SET_LEVEL(mob, parm2, parm);
        } else
            SET_LEVEL(mob, parm2, parm);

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
	    enable_affects(mob, false);
            GET_RACE(mob) = parm;
            mob->immune = 0;
            mob->resist = 0;	/* Remove imm's etc. for the race */
            mob->susc = 0;
	    mob->affected_by = 0;
            SetRacialAttribs(mob);
	    SetClassAttribs(mob);
	    enable_affects(mob, true);
        } else {
            send_to_char("argument must be a number\n\r", ch);
        }
    } else if (is_abbrev(field, "hitpts")) {
        mob->hit = atoi(parmstr);
        update_pos(mob);
        update_regens(mob, updateHP);
    } else if (is_abbrev(field, "mhitpts")) {
        mob->max_hit = atoi(parmstr);
        update_pos(mob);
        update_regens(mob, updateHP);
    } else if (is_abbrev(field, "tohit")) {
        mob->hitroll=atoi(parmstr);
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
            mob->i_damsizedice = mob->damsizedice = parm;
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

EVENTDATA	shutdown_event = 0;

class shutdown_event_t : public event_t {
public:
    shutdown_event_t(time_t when_in)
            : event_t("shutdown %s", ctime(&when_in)) {
        print_log("shutdown scheduled: %s", ctime(&when_in));
        m_time = when_in;
        shutdown_event = this->EventIdent();
        requeue(::time(0));
    }
    ~shutdown_event_t(void) {
        if(shutdown_event == this->EventIdent())
            shutdown_event = 0;
    }

    long	time(void) const	{
        return m_time;
    }

    void	process(int now) {
        int delta = (time() - now) / 60;

        if (delta <= 0) {
            descriptor_data *d;

            print_log("shutdown occuring: %s", ctime(reinterpret_cast<time_t*>(&now)));

            EACH_DESCRIPTOR(d) {
                char_data* tmp_char = FindChar(d->character);
                if (!d->connected && (tmp_char)) {
                    send_to_char("The demi-lich has forced you to 'wake'.\n\r",
                                 tmp_char);
                    do_wake(tmp_char, "", cmdWake);
                    send_to_char("The tangle tree has forced you to 'stand'.\n\r",
                                 tmp_char);
                    do_stand(tmp_char, "", cmdStand);
                    send_to_char("The avatar of Lue Chi Woe has forced you to 'return'.\n\r",
                                 tmp_char);
                    do_return(tmp_char, "", cmdReturn);
                    send_to_char("The Purple Spotted Snorklewacker has forced you to 'save'.\n\r",
                                 tmp_char);
		    tmp_char->set_modified();
                    do_save(tmp_char, "", cmdSave);
                }
	    } END;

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

        queue(time() - warning * 60, false);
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
        print_log("Shutdown by %s.", GET_REAL_NAME(ch).c_str());
        snprintf(buf, sizeof(buf),"%s reaches down and smashes the world flat!\n\r",
                 GET_NAME(ch).c_str());
        send_to_all_regardless(buf);
        goaway = 1;
    } else if (!str_cmp(flag, "reboot")) {
        print_log("Reboot by %s.", GET_REAL_NAME(ch).c_str());
        snprintf(buf, sizeof(buf),"%s grabs the edge of the world and shakes it like a carpet!\n\r", GET_NAME(ch).c_str());
        send_to_all_regardless(buf);
        goaway = -1;
    } else if (!str_cmp(flag, "timed")) {
        one_argument(argument, flag);

        if (!*flag) {
            if (!shutdown_event)
                send_to_char("No shutdown is scheduled.\n\r", ch);
            else {
                shutdown_event_t* shuteve;
                FindTypedEvent(shutdown_event, shuteve);
                tm = shuteve->when() - time(0);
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
                     GET_NAME(ch).c_str(), tm);
            slog(buf);
            WriteToImmort(buf, GET_INVIS_LEV(ch));
        } else
            send_to_char(
                "If you want to shutdown now, just use \"shutdown\".\n\r", ch);
    } else if (!str_cmp(flag, "cancel")) {
        if (!shutdown_event)
            send_to_char("No shutdown had been scheduled.\n\r", ch);
        else {
            shutdown_event_t* shuteve;
            FindTypedEvent(shutdown_event, shuteve);
            if (shuteve)
                delete shuteve;
            send_to_char("Okay.\n\r", ch);
            send_to_all("Automatic shutdown has been canceled.\n\r");
            snprintf(buf, sizeof(buf), "Shutdown canceled by %s.", GET_NAME(ch).c_str());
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

    if (!ch->desc)
        return;

    if (IS_NPC(ch))
        return;

    only_argument(argument, targ);

    if(!*targ) {
        char_data* snoop_targ;
        descriptor_data* tmp_desc = FindDescriptor(ch->desc);
        if(tmp_desc && (snoop_targ = FindChar(tmp_desc->snoop.snooping))) {
            print_ch(ch, "You are snooping: %s\n\r",
                     GET_NAME(snoop_targ).c_str());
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

    char_data* snoop_targ;
    descriptor_data* tmp_desc = FindDescriptor(ch->desc);
    if(victim == ch)	{
        send_to_char("Ok, you just snoop yourself.\n\r",ch);
        if(tmp_desc && (snoop_targ=FindChar(tmp_desc->snoop.snooping))) {
            descriptor_data* tmp_desc2 = FindDescriptor(snoop_targ->desc);
            if (tmp_desc2)
                tmp_desc2->snoop.snoop_by = 0;
            else {
                print_see_log(ch, "caught %s snooping %s with no descriptor!",
                              GET_REAL_NAME(ch).c_str(),
			      GET_NAME(snoop_targ).c_str());
            }
            tmp_desc->snoop.snooping = 0;
        }
        return;
    }
    descriptor_data* tmp_desc3 = FindDescriptor(victim->desc);
    if(tmp_desc3->snoop.snoop_by) {
        send_to_char("Busy already. \n\r",ch);
        return;
    }

    if (GET_TRUST(victim)>=GET_TRUST(ch))	{
        send_to_char("You failed.\n\r",ch);
        return;
    }

    send_to_char("Ok. \n\r",ch);

    if((snoop_targ=FindChar(tmp_desc->snoop.snooping))) {
        descriptor_data* tmp_char4 = FindDescriptor(snoop_targ->desc);
        if (tmp_char4)
            tmp_char4->snoop.snoop_by = 0;
    }

    tmp_desc->snoop.snooping = victim->Ident();
    tmp_desc3->snoop.snoop_by = ch->Ident();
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
    descriptor_data* tmp_desc;
    if (!*targ)
        send_to_char("Switch with who?\n\r", ch);
    else if (!(victim = get_char_vis(ch, targ)))
        send_to_char("They aren't here.\n\r", ch);
    else if (ch == victim)
        send_to_char("He he he... We are jolly funny today, eh?\n\r", ch);
    else if (!(tmp_desc=FindDescriptor(ch->desc)) ||
             tmp_desc->snoop.snoop_by ||
             tmp_desc->snoop.snooping ||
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

    affect_from_char(ch, SKILL_FORM);

    if (!(per = pop_character(ch))) {
	send_to_char("Arglebargle, glop-glyf!?!\n\r", ch);
	return;
    }

    if (cmd>=cmd_fake) {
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

	if (cmd>=cmd_fake) {
	    if(MobHasProc(per, liquid_proc))
		act("$n begins to stir and solidify, reforming as $N.",true,ch,0,per,TO_ROOM);
	    else if(MobHasProc(per, cocoon_proc))
		act("$n liquifies and shifts, reforming as $N.",true,ch,0,per,TO_ROOM);
	    else
		act("$n turns liquid, and reforms as $N",true,ch,0,per,TO_ROOM);
	}

	trans_fights(ch, per);

	extract_char(ch);
	per->set_modified();
    }

    WAIT_STATE(per, 18);
}

void do_force(COMMAND_ARGS) {
    descriptor_data *i;
    char_data *vict;
    char name[MAX_INPUT_LENGTH], to_force[MAX_INPUT_LENGTH];
    char buf[MAX_INPUT_LENGTH];

    if (IS_NPC(ch) && (cmd != cmd_fake))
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
	    char_data* tmp_char = FindChar(i->character);
	    if (tmp_char != ch && i->connected == CON_PLAYING) {
		vict = tmp_char;
		if ((GET_TRUST(ch) > GET_TRUST(vict))) {
		    act(buf, false, ch, 0, vict, TO_VICT);
		    command_interpreter(vict, to_force, 1);
		}
	    }
        } END;
	send_to_char("Ok.\n\r", ch);
    } else if(!str_cmp("room", name))	// force room
    {
	room_data*	rp = real_roomp(ch->in_room);

	if(!rp) {
	    send_to_char("I haven't a clue where you are.\n\r", ch);
	    return;
	}

	CHAR_IN_GDLIST(vict2, rp->people) {
	    if(IS_PC(vict2) && GET_TRUST(ch) > GET_TRUST(vict2)) {
		act(buf, false, ch, 0, vict2, TO_VICT);
		command_interpreter(vict2, to_force, 1);
	    }
	} END;
	send_to_char("Ok.\n\r", ch);
    } else				// force <name>
    {
	if (!(vict = get_char_vis(ch, name)) ||
	    (!IS_NPC(vict) && (!CAN_SEE(ch,vict))))
	    send_to_char("No-one by that name here..\n\r", ch);
	else if ((GET_TRUST(ch) <= GET_TRUST(vict)))
	    send_to_char("Oh no you don't!!\n\r", ch);
	else {
	    act(buf, false, ch, 0, vict, TO_VICT);
	    command_interpreter(vict, to_force, 1);
	    send_to_char("Ok.\n\r", ch);
	}
    }
}



void do_expset(COMMAND_ARGS) {
    char name[MAX_INPUT_LENGTH], parmstr[MAX_INPUT_LENGTH];
    char_data *mob;
    experience_t parm;

    argument = one_argument(argument, name);
    argument = one_argument(argument, parmstr);

    parm = atol(parmstr);

    if (!name[0] || !parmstr[0] || !strcmp(name,"help")) {
	send_to_char(" exp player value  adds on to players experience the amount of value.\n\r",ch);
	send_to_char(" exp amount will give you the current max.\n\r",ch);
	send_to_char(" exp auth will allow you to change the current max.\n\r", ch);
	return;
    } else if ((!strcmp(name,"auth")) && (GET_TRUST(ch) >= TRUST_LORD)) {
	MAX_EXP_REIMB = parm;
	print_ch(ch,"Max exp reimb set to %ld. \n\r",MAX_EXP_REIMB);
	return;
    } else if (!strcmp(name,"amount")) {
	print_ch(ch,"Max exp reimb is %ld. \n\r",MAX_EXP_REIMB);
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
	        char_data* tmp_char= FindChar(d->character);
		if((tmp_char) && GET_TRUST(ch) < GET_TRUST(tmp_char))
		    send_to_char("No, that's violent.\n\r", ch);
		else {
		    print_see_log(ch, "CSOCKET: %s.", GET_NAME(ch).c_str());
		    close_socket(d);
		}

		return;
	    }
	} END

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
	for (i = 0; i < static_cast<int>(zone_table.size()) ; i++)
	    reset_zone(i);
    else if (z >= 0 && z < static_cast<int>(zone_table.size()))
	reset_zone(z);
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

	act("$n has summoned $N from the ether!", false, ch, 0, mob, TO_ROOM);
	print_ch(ch, "You load %s.", GET_NAME(mob).c_str());
	if(IS_SET(ch->flags, PLR_UID_WHERE))
	    print_ch(ch, " (%s)\n", mob->StrIdent().c_str());
	else
	    print_ch(ch, "\n");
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
	act("$n grabs $p from nothingness!", false, ch, obj, 0, TO_ROOM);
	print_ch(ch, "You now have %s.", OBJ_SHORT(obj).c_str());
	if(IS_SET(ch->flags, PLR_UID_WHERE))
	    print_ch(ch, " (%s)\n", obj->StrIdent().c_str());
	else
	    print_ch(ch, "\n");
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
		     "  where <filename> is one of these: actions, socials, motd, imotd, help,"
		     "\n\r  helptable, info, credits, message, news, policy, "
		     "greeting, guilds or poses\n\r");
	    return;
	}

	if(is_abbrev(num, "actions") || is_abbrev(num, "socials")) {
	    kill_social_messages();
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
/*
	} else if(is_abbrev(num, "help")) {
	    help.load(HELP_PAGE_FILE);
	    send_to_char("Help re-loaded.\n\r", ch);
*/
        } else if( is_abbrev(num, "help")) {
            help_data::InitHelp();
            send_to_char("Help re-loaded\n\r", ch);
/*
	} else if(is_abbrev(num, "helptable")) {
	    delete_help_index();
	    build_help_index();
	    send_to_char("Help Table Reloaded\n\r", ch);
*/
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
	    kill_pose_messages();
	    boot_pose_messages();
	    send_to_char("Poses re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "greeting")) {
	    greeting.load(GREETING);
	    send_to_char("Greeting re-loaded.\n\r", ch);
	} else if(is_abbrev(num, "guilds")) {
	    CGuild::InitGuilds();
	    send_to_char("Guilds re-loaded.\n\r", ch);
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

	if(!(victim = LoadChar(num))) {
	    send_to_char("No player by that name.\n\r", ch);
	    return;
	}

	char_to_world(victim);

	char_to_room(victim, ch->in_room);

	act("You wave your hands and out of the smoke steps $N!",
	    true, ch, 0, victim, TO_CHAR);
	act("$n waves $s hands and out of the smoke steps $N!",
	    true, ch, 0, victim, TO_ROOM);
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

class purge_one_room : public RoomIterator
{
public:
    purge_one_room(int start, int end)
    {
	mStart = start;
	mEnd = end;
    }

    bool operator()(room_data* rp)
    {
	char_data	*ch;
	obj_data	*obj;

	if (rp->number == 0 ||	/* purge the void?  I think not */
	    rp->number < mStart || rp->number > mEnd)
	    return false;

	while(!rp->people.empty())
	{
	    ch = FindChar(rp->people.back());
	    if (ch)
	    {
		send_to_char(
"A god strikes the heavens making the ground around you erupt into a\n\r",
			     ch);
		send_to_char(
"fluid fountain boiling into the ether.  All that's left is the Void\n\r.",
			     ch);
		char_from_room(ch);
		char_to_room(ch, ROOM_NULL);	// send character to the void
		do_look(ch, "", cmdLook);
		act("$n tumbles into the Void.", true, ch, 0, 0, TO_ROOM);
	    }
	    else
	    {
		print_log("Bad stuff happening in purge_one_room with people");
		rp->people.pop_back();
	    }
	}

	while (!rp->contents.empty())
	{
	    obj = FindObject(rp->contents.back());
	    if (obj)
	    {
		obj_from_room(obj);
		obj_to_room(obj, ROOM_NULL);	/* send item to the void */
	    }
	    else
	    {
		print_log(
"Bad stuff happening in purge_one_room with contents");
		rp->contents.pop_back();
	    }
	}

	completely_cleanout_room(rp); /* clear out the pointers */
	room_remove(rp->number);

	return false;
    }

private:
    int mStart, mEnd;
};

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

            if (cmd==cmdChomp) {	/* chomp */
                act("$n chomps you!",false,ch,0,vict,TO_VICT);
                act("$n chomps $N whole!",
                    false,ch,0,vict,TO_NOTVICT);
            } else {
                act("$n disintegrates you! Ahhhh your molecules are ripping apart!",
                    false, ch, 0, vict, TO_VICT);
                act("$n disintegrates $N.", false, ch, 0, vict, TO_NOTVICT);
            }
            purge_char(vict);
        } else if((obj = get_obj_in_list_vis(ch, name,
                                             real_roomp(ch->in_room)->contents)) != 0) {
            if(!(cmd==cmdChomp))
                act("$n destroys $p.", false, ch, obj, 0, TO_ROOM);
            else
                act("$n chomps $p.  BURP!", false, ch, obj, 0, TO_ROOM);
            extract_obj(obj);
        } else {
            argument = one_argument(argument, name);
            if (0==str_cmp("room", name)) {
		int start, end;
                if (GET_TRUST(ch)<TRUST_IMP)
		{
                    send_to_char("I'm sorry, Dave.  I can't let you do that.\n\r", ch);
                    return;
                }
                argument = one_argument(argument,name);
                if (!isdigit(*name))
		{
                    send_to_char("purge room start [end]\n\r",ch);
                    return;
                }
                start = atoi(name);
                argument = one_argument(argument,name);
		end = isdigit(*name) ? atoi(name) : start;

                if (start==0 || end==0)
		{
                    send_to_char("usage: purge room start [end]\n\r", ch);
                    return;
                }
		purge_one_room purge(start, end);
		purge.iterate();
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

        if(cmd!=cmdChomp)
            act("Thousands of tiny scrubbing bubbles fill the room!\n\r",
                false, ch, 0, 0, TO_ROOM);
        else
            act("$n purges the room.\n\r",
                false, ch, 0, 0, TO_ROOM);

        CHAR_IN_GDLIST(vict2, real_roomp(ch->in_room)->people) {
	    if(!IS_PC(vict2))
		purge_char(vict2);
        } END;

        OBJ_IN_GDLIST(obj2, real_roomp(ch->in_room)->contents) {
	    if(!IS_OBJ_STAT(obj2, ITEM_NOPURGE) || all)
		extract_obj(obj2);
        } END;

        send_to_room("The world is cleaner.\n\r", ch->in_room);
    }
}

void purge_char(char_data* vict) {
    if(vict->orig)
        do_return(vict, "", cmd_fake);
    else
        extract_char(vict);
}

/* Give pointers to the five abilities */
class class_info_struct {
public:
    uword			clss;
    char_ability_data	prio; // stat rankings
};

// these values dont have to be 1 to 5 now
// but think about things before you do something different

const class_info_struct class_info[] = {			
                                // str int wis dex con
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
    const class_info_struct*		ci;
    const race_info_struct*		ri;

    for(i = 0 ; i < 5 ; ++i)
        rolls[i] = 6 + roll_drop(3, 6, 1);

    for(i = 0 ; i < 4 ; ++i)
        for(j = i ; j < 5 ; ++j)
            if(rolls[i] < rolls[j]) {			// fast no temp swap
                rolls[i] ^= rolls[j];
                rolls[j] ^= rolls[i];
                rolls[i] ^= rolls[j];
            }

    // new ugly multiclass supporting priority calculator.

    // sum priorities to form an 'average' priority'
    int priorities[5] = {0,0,0,0,0};
    for(ci = class_info ; ci->clss ; ci++) 
        if ((ci->clss & ch->clss) != 0) {
                priorities[0]+=ci->prio.str;
                priorities[1]+=ci->prio.intel;
                priorities[2]+=ci->prio.wis;
                priorities[3]+=ci->prio.dex;
                priorities[4]+=ci->prio.con;
        }

    // sort priorities and keep track of the reordering.
    int order[5] = {0,1,2,3,4};
    for (int i=0;i<4;i++)
        for (int j=0;j<4-i;j++) 
            if (priorities[j]>=priorities[j+1]) {
                priorities[j+1] ^= priorities[j];
                priorities[j] ^= priorities[j+1];
                priorities[j+1] ^= priorities[j];
                order[j+1] ^= order[j];
                order[j] ^= order[j+1];
                order[j+1] ^= order[j];                
            }
 
    // invert order list to form real priority mapping.
    int realprio[5];
    for (int i=0;i<5;i++) 
        realprio[order[i]]=i;

    // assign stats by order.
    ch->abilities.str = rolls[realprio[0]];
    ch->abilities.intel = rolls[realprio[1]];
    ch->abilities.wis = rolls[realprio[2]];
    ch->abilities.dex = rolls[realprio[3]];
    ch->abilities.con = rolls[realprio[4]];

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
    const size_info_struct *si;

    send_to_char("Welcome to the MUD.  Enjoy the game...\n\r",ch);

    ch->birth = time(0);
    ch->played = 0;
    ch->logon = time(0);

    GET_EXP(ch) = 0;

    roll_abilities(ch);

    ch->hometown = ROOM_RECALL;

    /* make favors for sex */
    si = &race_info[GET_RACE(ch)].size_info[GET_SEX(ch)];

    ch->weight = number(si->min_wt, si->max_wt);
    ch->height = number(si->min_ht, si->max_ht);

    ch->max_hit  = 25; /* These are BASE numbers   */
    ch->max_mana = 0;
    ch->max_move = GET_CON(ch) + number(1,20) - 9;

    if(!no_pscan && player_count++ < 1) {
        for(i = 0 ; i <= MAX_LEVEL_IND ; ++i)
            SET_LEVEL(ch, i, 1);
        ch->trust = MAX_TRUST;
        ch->god_cmds = ~0;
    } else
        StartLevels(ch);

    set_title(ch);

    if (ch->skills.empty())
        SpaceForSkills(ch);

    for (i = 0; i <= MAX_SKILLS - 1; i++)	{
        if (GET_TRUST(ch) < TRUST_IMP)
	    SET_SKILL(ch, i, 0);
	else
	    SET_SKILL(ch, i, 100);
    }

    ch->affected_by = 0;
    ch->i_affected_by = 0;

    SetRacialAttribs(ch);

    ch->spells_to_learn = 2;

    ch->flags = PLR_ECHO | PLR_WIMPY | PLR_AUTOEXIT;

    for (i = 0; i < 5; i++)
        ch->apply_saving_throw[i] = 0;

    SET_COND(ch, DRUNK, 0);
    SET_COND(ch, FULL, GET_TRUST(ch) > TRUST_GOD ? -1 : 24);
    SET_COND(ch, THIRST, GET_TRUST(ch) > TRUST_GOD ? -1 : 24);

    /*
      outfit char with valueless items
    */
    equip_newbie(ch);

    if(IS_SET(ch->clss,CLASS_PALADIN))
        GET_ALIGNMENT(ch)=700;

    ch->hit = GET_MAX_HIT(ch);
    ch->mana = GET_MAX_MANA(ch);
    ch->move = GET_MAX_MOVE(ch);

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
    act("$n makes some strange gestures around $N.",false,ch,0,victim,TO_ROOM);
    act("$n makes strange gestures around you and you feel improved.",
        false, ch, 0, victim, TO_VICT);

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

    victim->mana = GET_MAX_MANA(victim);
    victim->hit = GET_MAX_HIT(victim);
    victim->move = GET_MAX_MOVE(victim);

    update_regens(victim, updateAll);

    if (IS_PC(victim)) {
        if (!IS_GOD(victim)) {
            if (GET_COND(victim,THIRST) != -1)
                SET_COND(victim,THIRST, 24);
            if (GET_COND(victim,FULL) != -1)
                SET_COND(victim,FULL, 24);
        } else {
            SET_COND(victim,THIRST, -1);
            SET_COND(victim,FULL, -1);
        }

        if (GET_TRUST(victim) >= TRUST_CREATOR) {
            for (i = 0; i < MAX_SKILLS; i++)
		SET_SKILL(victim, i, 100);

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
        false, victim, 0, ch, TO_CHAR);
}

void do_restore(COMMAND_ARGS) {
    char_data *victim;
    char buf[MAX_INPUT_LENGTH];

    if (cmd == cmd_fake)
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
	} END;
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

        CHAR_IN_GDLIST(victim2, rp->people) {
	    if(IS_PC(victim2))
		restore_one(victim2, ch);
        } END;
    } else if(!(victim = get_char_vis(ch, buf)))
        send_to_char("No-one by that name in the world.\n\r",ch);
    else
        restore_one(victim, ch);
}

class PrintRoom : public RoomIterator
{
public:
    PrintRoom(string_block& sb) : mSB(sb)
    {
        sb.append("VNUM  rnum type         name [BITS]\n\r");
    }
    ~PrintRoom(void) {}

    virtual bool operator()(room_data* rp)
    {
	char buf2[MAX_STRING_LENGTH];

	if ((rp->sector_type < 0) || (rp->sector_type > 9)) { /* non-optimal */
	    rp->sector_type = 0;
	}

	snprintbit(rp->room_flags, room_bits, buf2, sizeof(buf2));

	mSB.printf("%5ld %-12s %s [%s]\n\r", rp->number,
		   sector_types[rp->sector_type], rp->name.c_str(), buf2);

	return false;
    }

private:
    string_block&		mSB;
};

class PrintFlaggedRoom : public PrintRoom
{
public:
    PrintFlaggedRoom(string_block& sb, FLAGS flags)
	: PrintRoom(sb), mFlags(flags)
    {
    }

    bool operator()(room_data* rp)
    {
	if(rp->room_flags & mFlags)
	    PrintRoom::operator()(rp);

	return false;
    }

private:
    FLAGS		mFlags;
};

class ShowRoomZone : public PrintRoom
{
public:
    ShowRoomZone(string_block& sb, int top, int bottom)
	: PrintRoom(sb), mTop(top), mBottom(bottom)
    {
	if(mTop < mBottom)
	    swap(mTop, mBottom);
    }

    bool operator()(room_data* rp)
    {
	if(rp->number >= mBottom && rp->number <= mTop)
	    PrintRoom::operator()(rp);

	return false;
    }

private:
    int mTop, mBottom;
};

class ShowRoomErrors : public RoomIterator
{
public:
    ShowRoomErrors(string_block& sb) : mSB(sb) {}

    bool operator()(room_data* rp)
    {
	room_direction_data *exitp;
	int i;

	for (i = 0; i < 6; i++)
	{
	    if ((exitp = EXIT(rp, i)))
	    {
		if (real_roomp(exitp->to_room) == NULL)
		    mSB.printf("  %ld: invalid exit to room %ld.\n\r",
			       rp->number, exitp->to_room);
		if (exitp->key > 0 && real_object(exitp->key) < 0)
		    mSB.printf("  %ld: missing key object %ld.\n\r",
			       rp->number, exitp->key);
	    }
	}

	if (rp->tele_time > 0 && real_roomp(rp->tele_targ) == NULL)
	    mSB.printf("  %ld: invalid teleport target %d.\n\r",
		      rp->number, rp->tele_targ);
	
	return false;
    }

private:
    string_block& mSB;
};

class ShowRoomExits : public RoomIterator
{
public:
    ShowRoomExits(string_block& sb, int target) : mSB(sb), mTarget(target) {}

    bool operator()(room_data* rp)
    {
	for (int i = 0; i < 6; i++)
	    if (EXIT(rp, i) && EXIT(rp, i)->to_room == mTarget)
		mSB.printf("  %ld:  %s exit.\n\r", rp->number, dirs[i]);
	if (rp->tele_time > 0 && rp->tele_targ == mTarget)
	    mSB.printf("  %ld:  teleports.\n\r", rp->number);

	return false;
    }

private:
    string_block&	mSB;
    int			mTarget;
};

class ShowRoomKey : public RoomIterator
{
public:
    ShowRoomKey(string_block& sb, int target) : mSB(sb), mTarget(target) {}

    bool operator()(room_data* rp)
    {
	for (int i = 0; i < 6; i++)
	    if (EXIT(rp, i) && EXIT(rp, i)->key == mTarget)
		mSB.printf("  %ld: %s door.\n\r", rp->number, dirs[i]);

	return false;
    }

private:
    string_block&	mSB;
    int			mTarget;
};

class ShowObjectKey : public ObjectIterator
{
public:
    ShowObjectKey(string_block& sb, int target) : mSB(sb), mTarget(target) {}

    bool operator()(obj_data* obj)
    {
	if (obj->type_flag == ITEM_CONTAINER &&
	    obj->value[2] == mTarget)
	    mSB.printf("  Key to object %d.\n\r", ObjVnum(obj));
	return false;
    }

private:
    string_block&	mSB;
    int			mTarget;
};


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
        zone = 0;

        sb.append(
            "# Zone   name                        lifespan age     rooms     reset   pcs"
            "\n\r");

        int previous = -1;

        for(zd = zone_table.begin() ; zd != zone_table.end() ; zd++, zone++) {
            const char	*mode;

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
            if ((*zd).bottom!=previous+1)
            {
                sb.printf("%4d %-32s %4dm %4dm %6d-%-6d %-8.8s %d\n\r",
                          -1, "vacant spot", 0,
                          0, previous+1, (*zd).bottom-1,
                          "noway", 0);                
            }
            sb.printf("%4d %-32s %4dm %4dm %6d-%-6d %-8.8s %d\n\r",
                      zone, (*zd).name.c_str(), (*zd).lifespan,
                      (*zd).age, (*zd).bottom, (*zd).top,
                      mode, (*zd).pcs_in_zone);
            previous = (*zd).top;
        }
    } else if(is_abbrev(buf, "objects")) {
        which_i = reinterpret_cast<index_table<game_data*>*>(&obj_index);
        goto do_list;
    } else if(is_abbrev(buf, "mobiles")) {
        which_i = reinterpret_cast<index_table<game_data*>*>(&mob_index);

    do_list:
        only_argument(argument, zonenum);
        zone = -1;
        if (1==sscanf(zonenum,"%d", &zone) &&
	    ( zone<0 || zone > static_cast<int>(zone_table.size())))
            sb.append("That is not a valid zone_number\n\r");

        else {
            if (zone>=0) {
                bottom = zone ? (zone_table[zone].bottom) : 0;
                top = zone_table[zone].top;
            }

            sb.append("VNUM  count limit names\n\r");
            int objn = 0;
            for(it = which_i->begin() ; it != which_i->end() ; ++it, ++objn)
            {
                if((zone >= 0) ? (objn<bottom || objn>top)
                               : !isname(zonenum, (*it).name))
                    continue;	/* optimize later*/

                if (!(*it).name)
                    continue;
                    
                sb.printf("%5d %4d %4d  %s\n\r",
                          objn, (*it).number, (*it).limit,
                          (*it).name.c_str());
            }
        }
    }
    else if (is_abbrev(buf, "rooms"))
    {
        only_argument(argument, zonenum);

	char* ptr;
	zone = strtol(zonenum, &ptr, 10);

	if(ptr == zonenum)
	{
	    FLAGS	flags = getbit(zonenum, room_bits);

	    if(static_cast<FLAGS>(-1) == flags)
		print_ch(ch, "Unknown flags: %s\n", zonenum);
	    else
	    {
		PrintFlaggedRoom iter(sb, flags);
		iter.iterate();
	    }
	}
	else if(zone < 0 || zone >= static_cast<int>(zone_table.size()))
	{
	    sb.printf("Illegal zone #%d\n\r", zone);
        }
	else
	{
            bottom = zone ? (zone_table[zone-1].top+1) : 0;
            top = zone_table[zone].top;

	    ShowRoomZone	srzs(sb, bottom, top);

	    srzs.iterate();
        }

    } else if (is_abbrev(buf, "errors")) {
        sb.printf("Room Errors\n\r-----------\n\r");
	ShowRoomErrors	iter(sb);
	iter.iterate();
    }
    else if (is_abbrev(buf, "exits")) {
        only_argument(argument, zonenum);
        if (!*zonenum || !isdigit(*zonenum) || !real_roomp(atoi(zonenum)))
            sb.append("That is not a valid room number.\n\r");

        else
	{
	    int	number = atoi(zonenum);

            sb.printf("Rooms with exit to room %d:\n\r", number);

	    ShowRoomExits  iter(sb, number);

	    iter.iterate();
        }
    }
    else if (is_abbrev(buf, "key")) {
        only_argument(argument, zonenum);
        if (!*zonenum || !isdigit(*zonenum))
            sb.append("That is not a valid key number.\n\r");

        else
	{
	    int key = atoi(zonenum);

            sb.printf("Locks which fit key %d:\n\r", key);

	    ShowRoomKey	rooms(sb, key);
	    rooms.iterate();

	    ShowObjectKey objects(sb, key);
	    objects.iterate();
        }
    } else if(is_abbrev(buf, "shoperr")) {
        check_shops(ch);
    } else {
        sb.append("Usage:\n\r"
                  "  show zones\n\r"
                  "  show (objects|mobiles) (zone#|name)\n\r"
                  "  show rooms <zone#>|<flags>\n\r"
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
    pulse_timer(char_data* who, int pulse_in)
	: event_t("Pulse Timer") {
        m_who = who->Ident();
        m_pulse = pulse_in;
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

            elapsed = elapsed / static_cast<double>(m_pulse);
            print_ch(ch, "Avg. Time:  %12.6f\n\r", elapsed);

            tr_dump_char(ch, busy_times, busy_count);
        }

        delete this;
    }

private:
    timeval		m_start;
    long		m_pulse;
    GAMEDATA		m_who;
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

    if (cmd == cmdInvisible && !IS_GOD(ch))
        return;

    if (cmd != cmdInvisible) {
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

class flag_table {
public:
    const char* cmd;
    int   bits_off;
    int   bits_on;
    const char* mesg;
};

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
    char_data* victim;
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
            act(buf, false, ch, NULL, victim, TO_CHAR);
            snprintf(buf, sizeof(buf), "$n has judged you %s",  the_flag->mesg);
            act(buf, false, ch, NULL, victim, TO_VICT);
        } else {
            print_ch(ch, "You judge yourself %s\n\r",  the_flag->mesg);
        }
        snprintf(buf, sizeof(buf), "$n has judged $N %s",  the_flag->mesg);
        act(buf, false, ch, NULL, victim, TO_WORLD_NOTVICT);

        if( (IS_SET( tflag, PLR_PKILLER) || IS_SET( tflag, PLR_LOSER) ||
	     IS_SET( tflag, PLR_THIEF) ) &&
	    !(IS_SET(victim->flags, PLR_PKILLER) ||
	      IS_SET(victim->flags, PLR_LOSER) ||
	      IS_SET(victim->flags, PLR_THIEF) ) ) {

            EACH_CHARACTER(i) {
                if(MobHasProc(i, bounty_hunter))
                    RemHated(i, ch );
	    } END;
        }//end bigass iff
    }//end long else
}//end func


void finger_input(process_t* proc, char* line, int len) {
    char_data*	ch;

    if((ch = FindChar(reinterpret_cast<GAMEDATA>(proc->refcon))) != NULL)
        send_to_char(line, ch);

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

    if(!(process_create(reinterpret_cast<void*>(ch->Ident()),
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

    if(victim->skills.empty()) {
        send_to_char("They don't know nothing\n\r", ch);
        return;
    }

    if(!skill[0]) {
        string_block sb;
        int col, i;
	vector<word>::iterator it = victim->skills.begin();

        for(i = 0, col = 0 ; it != victim->skills.end() ; ++i, it++) {
            spell_info* skill2;

            if((*it) > 0 &&
	       (skill2 = spell_by_number(i)) != NULL) {
                sb.printf("%3d%c%-19s%s",
			  (*it),
                          CanLearn(victim, skill2) ? ' ' : '*',
                           skill2->name,
                          ((col++ % 3) == 2) ? "\n\r" : "   ");
            }
        }

        if(col % 3)
            sb.append("\n\r");

        sb.page_string(ch);

        return;
    }

    if(!(sinfo = locate_spell(skill, false))) {
        send_to_char("You don't know of it.\n\r", ch);
        return;
    }

    if(value[0])
	SET_SKILL(victim, sinfo->skill, atoi(value));

    print_ch(ch, "%19s %3d%c\n\r",
	     sinfo->name,
	     GET_SKILL(victim, sinfo->skill),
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

void bolt_target(char_data* ch, char_data* victim) {
    if(GET_TRUST(victim) > GET_TRUST(ch) ||
       ((GET_TRUST(victim) == GET_TRUST(ch)) && (number(1, 2) == 1))) {
        act("They carelessly return your lightning bolt.",
            false, ch, NULL, victim, TO_CHAR);
        act("$n throws a lightning bolt at $N who casually returns it.",
            false, ch, NULL, victim, ACT_TO_ROOM | ACT_TO_WORLD | ACT_TO_ZONE);
        act("$n throws a lightning bolt which you casually return.",
            false, ch, NULL, victim, TO_VICT);
           
	ch->hit = ch->mana = ch->move = 1;
    } else {
        act("You strike $N down with a lightning bolt.",
            false, ch, NULL, victim, TO_CHAR);
        act("$n strikes $N with a lightning bolt.",
            false, ch, NULL, victim, ACT_TO_ROOM | ACT_TO_WORLD | ACT_TO_ZONE);
        act("$n strikes you down with a lighting bolt.",
            false, ch, NULL, victim, TO_VICT);

	victim->hit = victim->mana = victim->move = 1;
    }
}

void do_bolt(COMMAND_ARGS) {
    char	name[MAX_INPUT_LENGTH];
    char_data*	victim;

    argument = one_argument(argument, name);
    if(!*name) {
        send_to_char("Bolt who?\n\r", ch);
        return;
    }

    if (str_cmp("all", name)) {

        if((victim = get_char_vis_world(ch, name, NULL)) == NULL) {
            send_to_char("You can't seem to find them.\n\r", ch);
            return;
        }
        bolt_target(ch, victim);

    } else if (GET_TRUST(ch)>=TRUST_LORD){
        descriptor_data* i;
        EACH_DESCRIPTOR(i) {
            char_data* tmp_char = FindChar(i->character);
            if (tmp_char && CAN_SEE(ch,tmp_char))
                bolt_target(ch, tmp_char);
	} END;
    } else {
        send_to_char("Oh no you don't!\n\r", ch);
    }
}

void do_notes(COMMAND_ARGS)
{
    char	name[MAX_INPUT_LENGTH];
    char_data*	victim;

    argument = one_argument(argument, name);
    if(!*name)
    {
	send_to_char("Who do you wish to be nosy about?\n\r", ch);
	return;
    }

    if(NULL == (victim = get_char_vis_world(ch, name, NULL)))
    {
	send_to_char("Can't find 'em\n\r", ch);
	return;
    }

    // make sure we're operating on the real thing, not the cheap
    // immitation of a shift or poly
    victim = real_character(victim);

    if(GET_TRUST(victim) > GET_TRUST(ch))
    {
	send_to_char("Yeah... right... go home... you annoy me.\n\r", ch);
	return;
    }

    while(isspace(*argument))
	argument++;

    if(*argument)
    {
	if(!strcmp(argument, "edit") && GET_TRUST(ch) >= TRUST_IMP)
	{
	    descriptor_data* desc = FindDescriptor(ch->desc);
	    if(desc)
		begin_editing(desc, &victim->notes, 32768);
	}
	else
	{
	    time_t ct	= time(0);
	    char		buf[32];
	    strftime(buf, sizeof(buf), "%m/%d/%Y: ", localtime(&ct));

	    victim->notes += buf;
	    victim->notes += argument;
	    victim->notes += " - ";
	    victim->notes += GET_REAL_NAME(ch);
	    victim->notes += "\n\r";

	    string_block	sb(victim->notes);
	    sb.page_string(ch);
            victim->set_modified();
	}
    }
    else if(victim->notes)
    {
	string_block	sb(victim->notes);
	sb.page_string(ch);
    }
    else
    {
	send_to_char("No notes\n\r", ch);
    }
}
