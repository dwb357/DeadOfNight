/* ************************************************************************
*  file: modify.c                                         Part of DIKUMUD *
*  Usage: Run-time modification (by users) of game variables              *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:17 $
*  $Revision: 1.21 $
************************************************************************ */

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

#include "structs.h"
#include "config.h"
#include "handler.h"
#include "db.h"
#include "comm.h"
#include "editor.h"
#include "multiclass.h"
#include "recept.h"
#include "act.h"
#include "utility.h"
#include "modify.h"
#include "find.h"
#include "util_str.h"
#include "constants.h"
#include "interp.h"
#include "util_mem.h"
#include "utils.h"

#define TP_MOB    0
#define TP_OBJ	   1
#define TP_ERROR  2

/* globals */
struct room_data *world;              /* dyn alloc'ed array of rooms     */

const char *string_fields[] = {
                                  "name",
                                  "short",
                                  "long",
                                  "description",
                                  "title",
                                  "delete-description",
                                  "localsound",
                                  "distantsound",
                                  "\n"
                              };

const char *room_fields[] = {
                                "name",		/* 1 */
                                "description",
                                "fs",
                                "exit",
                                "exdsc",	/* 5 */
                                "extra",
                                "river",
                                "teleport",
                                "tunnel",	/* 9 */
                                "\n"
                            };

/* maximum length for text field x+1 */
size_t length[] =
    {
        15,
        60,
        256,
        240,
        60
    };


size_t room_length[] =
    {
        80,
        1024,
        50,
        50,
        512,
        512,
        50,
        100,
        50
    };

char *skill_fields[] =
    {
        "learned",
        "affected",
        "duration",
        "recognize",
        "\n"
    };

int max_value[] =
    {
        255,
        255,
        10000,
        1
    };

/* ************************************************************************
*  modification of malloc'ed strings                                      *
************************************************************************ */

/* Add user input to the 'current' string (as defined by d->str) */
void string_add(struct descriptor_data *d, char *str) {
    int terminator = 0, len;
    int olen = 0;
    char buf[256];

    if(LINE_EDITOR) {
        /* do nothing if we are paging through a string */
        if(d->showstr_point) {
            show_string(d, str);
            return;
        }

        /* before we do anything, lets call the handy-dandy editor */
        if( editor_parser(d, str) )
            return;
    }

    terminator = 0;

    /* determine if this is the terminal string, and truncate if so */
    strncpy(buf, str,sizeof(buf));
    len = strlen(buf);

    if((len > 0) && (buf[len - 1] == '@')) {
        len--;
        terminator = 1;
    } else {
        buf[len++] = '\n';
        buf[len++] = '\r';
    }
    buf[len] = 0;

    if(d->str)
        olen = *d->str ? strlen(*d->str) : 0;
    else
        olen = *d->sstr ? d->sstr->length() - 1 : 0;

    if ((len + olen) > d->max_str) {
        send_to_char("String too long - Truncated.\n\r", d->character);
        len = d->max_str - olen;
        buf[len] = 0;
        terminator = 1;
    }

    if(d->str) {
        if (!(*d->str))
            *d->str = str_dup(buf);
        else {
            RECREATE(*d->str, char, olen + len + 1);
            strncpy(*d->str + olen, buf, len+1);
        }

    } else if(d->sstr) {
        if(!(*d->sstr))
            *d->sstr = buf;
        else {
            char temp[olen + len + 1];

            strncpy(temp, *d->sstr,sizeof(temp));
            strncpy(temp + olen, buf,sizeof(temp)-olen);

            *d->sstr = temp;
        }
    }

    if (terminator) {
        d->str = 0;
        d->sstr = 0;
    }
}


#undef MAX_STR

/* interpret an argument for do_string */
void quad_arg(const char *arg, int *type, char *name, int *field, char *string) {
    char buf[MAX_STRING_LENGTH];
    char* ptr;

    /* determine type */
    arg = one_argument(arg, buf);
    if (is_abbrev(buf, "char"))
        *type = TP_MOB;
    else if (is_abbrev(buf, "obj"))
        *type = TP_OBJ;
    else {
        *type = TP_ERROR;
        return;
    }

    /* find name */
    arg = one_argument(arg, name);
    /* field name and number */
    arg = one_argument(arg, buf);
    if (!(*field = old_search_block(buf, 0, strlen(buf), string_fields, 0)))
        return;

    /* string */
    for(; isspace(*arg); arg++)
        ;		// skip spaces
    for(ptr = string ; (*ptr = *arg) != 0 ; arg++, ptr++)
        ;
    while(ptr > string && ptr[-1] == ' ')	// strip trailing spaces
        *--ptr = 0;
}


void do_describe(COMMAND_ARGS) {
    if(IS_NPC(ch)) {
        send_to_char("You're just a mob!\n\r", ch);
        return;
    }
    send_to_char("Enter description, terminate with @\n\r", ch);
    ch->description = "";
    ch->desc->sstr = &ch->description;
    ch->desc->max_str = 256;
}


void edit_string(
    char_data* ch, char** target, char* source, unsigned int maxlen
) {
    if(*target)
        FREE(*target);

    if(*source) {
        if(strlen(source) > maxlen) {
            send_to_char("String too long: truncated\n\r", ch);
            source[maxlen - 1] = 0;
        }

        CREATE(*target, char, strlen(source) + 1);
        strncpy(*target, source, strlen(source)+1);

        send_to_char("Ok.\n\r", ch);
    } else {
        ch->desc->str = target;
        ch->desc->max_str = maxlen;

        send_to_char("Enter string. terminate with '@'.\n\r", ch);
    }
}

void edit_string(
    char_data* ch, sstring_t* target, char* source, unsigned int maxlen
) {
    if(*source) {
        if(strlen(source) > maxlen) {
            send_to_char("String too long: truncated\n\r", ch);
            source[maxlen - 1] = 0;
        }

        *target = source;

        send_to_char("Ok.\n\r", ch);
    } else {
        *target = "";

        ch->desc->sstr = target;
        ch->desc->max_str = maxlen;

        send_to_char("Enter string. terminate with '@'.\n\r", ch);
    }
}

/* modification of malloc'ed strings in chars/objects */
void do_string(COMMAND_ARGS) {
    char name[MAX_STRING_LENGTH], string[MAX_STRING_LENGTH];
    vector<extra_descr_data>::iterator	ed;
    int field, type;
    struct char_data *mob;
    struct obj_data *obj;
    if (IS_NPC(ch))
        return;

    quad_arg(argument, &type, name, &field, string);

    if (type == TP_ERROR) {
        send_to_char(
            "Syntax:\n\rstring ('obj'|'char') <name> <field> [<string>].\n\r",
            ch);
        return;
    }

    if (!field) {
        send_to_char("No field by that name. Try 'help string'.\n\r", ch);
        return;
    }

    if (type == TP_MOB) {
        /* locate the beast */
        if (!(mob = get_char_vis(ch, name))) {
            send_to_char("I don't know anyone by that name...\n\r", ch);
            return;
        }

        switch(field) {
        case 1:
            if (!*string) {
                send_to_char("You have to supply a name!\n\r", ch);
                return;
            }

            if(IS_PC(mob)) {
                if(GET_TRUST(ch) < TRUST_IMP) {
                    send_to_char("You can't change that field for players.",
                                 ch);
                    return;
                }
                if(IS_NPC(mob)) {
                    send_to_char("You can't change that field for polies.",
                                 ch);
                    return;
                }
#if 0
                if(find_name(string) != -1) {
                    send_to_char("There is already a player by that name.",
                                 ch);
                    return;
                }
#endif
                if(parse_name(string, string)) {
                    send_to_char("That's not a legal character name!", ch);
                    return;
                }
                mob->name = string;
                mob->short_descr = mob->name;
                do_save(mob, "", 69);
                send_to_char(
                    "WARNING: You have changed the name of a player!\n\r", ch);
            } else
                edit_string(ch, &mob->name, string, length[field - 1]);
            break;

        case 2:
            if (!IS_NPC(mob) && (GET_TRUST(ch) < TRUST_LORD)) {
                send_to_char("That field is for monsters only.\n\r", ch);
                return;
            }

            if (!*string) {
                send_to_char("You have to supply a description!\n\r", ch);
                return;
            }
            edit_string(ch, &mob->short_descr, string, length[field - 1]);
            break;

        case 3:
            if (!IS_NPC(mob)) {
                send_to_char("That field is for monsters only.\n\r", ch);
                return;
            }
            edit_string(ch, &mob->long_descr, string, length[field - 1]);
            break;

        case 4:
            edit_string(ch, &mob->description, string, length[field - 1]);
            break;

        case 5:
            if (IS_NPC(mob)) {
                send_to_char("Monsters have no titles.\n\r",ch);
                return;
            }

            if ((GET_TRUST(ch) > GET_TRUST(mob)) && (ch != mob))
                edit_string(ch, &mob->title, string, length[field - 1]);
            else {
                send_to_char(
                    "Sorry, can't set the title of someone of higher level.\n\r", ch);
                return;
            }
            break;

        case 7:
            if(IS_PC(mob)) {
                send_to_char(
                    "You can't make people make noise! Use force you dolt!\n\r",ch);
                return;
            }
            edit_string(ch, &mob->sounds, string, length[field - 1]);
            break;

        case 8:
            if(IS_PC(mob)) {
                send_to_char(
                    "You can't make people make noise! Use force you dolt!\n\r",ch);
                return;
            }
            edit_string(ch, &mob->distant_snds, string, length[field - 1]);
            break;

        default:
            send_to_char("That field is undefined for monsters.\n\r", ch);
            return;
            break;
        }
    } else {			/* type == TP_OBJ */
        /* locate the object */
        if (!(obj = get_obj_vis(ch, name))) {
            send_to_char("Can't find such a thing here..\n\r", ch);
            return;
        }

        switch(field)  	{
        case 1:
            if (!*string) {
                send_to_char("You have to supply a keyword.\n\r", ch);
                return;
            }
            edit_string(ch, &obj->name, string, length[field - 1]);
            break;

        case 2:
            if (!*string) {
                send_to_char("You have to supply a keyword.\n\r", ch);
                return;
            }
            edit_string(ch, &obj->short_description,
                        string, length[field - 1]);
            break;

        case 3:
            edit_string(ch, &obj->description, string, length[field - 1]);
            break;

        case 4:
            if (!*string) {
                send_to_char("You have to supply a keyword.\n\r", ch);
                return;
            }

            /* try to locate extra description */
            for(ed = obj->ex_descriptions.begin() ;
                    ed != obj->ex_descriptions.end() ;
                    ed++)
                if(!str_cmp(string, (*ed).keyword))
                    break;

            if(ed == obj->ex_descriptions.end()) {
                send_to_char("New field.\n\r", ch);
                extra_descr_data	tmp(string, "");
                obj->ex_descriptions.push_back(tmp);
                ed = obj->ex_descriptions.end();
                --ed;

            } else
                send_to_char("Modifying description.\n\r", ch);

            edit_string(ch, &(*ed).description, "", length[field - 1]);
            break;

        case 6:			/* deletion */
            if (!*string) {
                send_to_char("You must supply a field name.\n\r", ch);
                return;
            }

            /* try to locate extra description */
            for(ed = obj->ex_descriptions.begin() ;
                    ed != obj->ex_descriptions.end() ;
                    ed++)
                if(!str_cmp(string, (*ed).keyword))
                    break;

            if(ed == obj->ex_descriptions.end())
                send_to_char("No Field with that name.\n\r", ch);
            else {
                send_to_char("Deleting description.\n\r", ch);
                obj->ex_descriptions.erase(ed);
            }
            break;

        default:
            send_to_char("That field is undefined for objects.\n\r", ch);
            break;
        }
    }
}




void bisect_arg(const char *arg, int *field, char *string) {
    char buf[MAX_INPUT_LENGTH];

    /* field name and number */
    arg = one_argument(arg, buf);
    if (!(*field = old_search_block(buf, 0, strlen(buf), room_fields, 0)))
        return;

    /* string */
    for (; isspace(*arg); arg++)
        ;
    for (; (*string = *arg) != 0 ; arg++, string++)
        ;

    return;
}


void do_edit(COMMAND_ARGS) {
    int field, dflags, dir, exroom, dkey, rspeed, rdir,
    tele_room, tele_time, tele_mask, moblim, tele_cnt;
    dword r_flags;
    int s_type;
    char string[512], dirstr[MAX_INPUT_LENGTH];
    vector<extra_descr_data>::iterator ed;
    struct room_data *rp;

    rp = real_roomp(ch->in_room);

    if ((IS_NPC(ch)) || !IS_GOD(ch))
        return;

    if (!ch->desc)		/* someone is forced to do something. can be bad! */
        return;			/* the ch->desc->str field will cause problems... */


    bisect_arg(argument, &field, string);

    if (!field) {
        send_to_char("No field by that name. Try 'help redit'.\n\r", ch);
        return;
    }

    r_flags = -1;
    s_type = -1;

    switch(field) {
    case 1:
        edit_string(ch, &rp->name, string, room_length[field - 1]);
        break;

    case 2:
        edit_string(ch, &rp->description, string, room_length[field - 1]);
        break;

    case 3:
        sscanf(string,"%ld %d ",&r_flags,&s_type);
        if ((r_flags < 0)  || (s_type < 0) || (s_type > 10)) {
            send_to_char("Flags must be 0 or positive, sectors must be from 0 to 10\n\r",ch);
            send_to_char("Usage: edit fs <flags> <sector_type>\n\r",ch);
            return;
        }
        rp->room_flags = r_flags;
        rp->sector_type = s_type;

        if (rp->sector_type == SECT_WATER_NOSWIM) {
            send_to_char(
                "You need to do speed and flow for this river.\n\r",ch);
            send_to_char("(Set to 0 by default)\n\r",ch);
            rp->river_speed = 0;
            rp->river_dir = 0;
            return;
        }
        break;

    case 4:
        strncpy(dirstr, "",sizeof(dirstr));
        dflags = 0;
        dkey = 0;
        exroom = -1;
        sscanf(string,"%s %d %d %d ", dirstr, &exroom, &dflags, &dkey);

        /* check if the exit exists */
        if((dir = search_block(dirstr, dirs, 0)) == -1) {
            send_to_char(
                "Usage: edit exit <dir> <to_room> <doorflags> <key>\n\r", ch);
            send_to_char("Where dir is one of these: n e s w u d\n\r", ch);
            return;
        }

        if (rp->dir_option[dir]) {
            send_to_char("Modifying exit.\n\r",ch);
            rp->dir_option[dir]->exit_info = dflags;
            rp->dir_option[dir]->key = dkey;
            if (real_roomp(exroom) != NULL)
                rp->dir_option[dir]->to_room = exroom;
            else {
                send_to_char("Deleting exit.\n\r",ch);
                delete rp->dir_option[dir];
                rp->dir_option[dir] = 0;
            }
        } else if (real_roomp(exroom)==NULL) {
            send_to_char("That target room doesn't seem to exist.\n\r", ch);
            return;
        } else {
            send_to_char("New exit.\n\r",ch);
            CREATE(rp->dir_option[dir], struct room_direction_data, 1);
            rp->dir_option[dir]->exit_info = dflags;
            rp->dir_option[dir]->key = dkey;
            rp->dir_option[dir]->to_room = exroom;
        }

        if (rp->dir_option[dir]->exit_info != 0) {
            string[0] = 0;
            send_to_char("Enter keywords.  Use only 1 line.\n\r",ch);
            edit_string(ch, &rp->dir_option[dir]->keyword,
                        string, room_length[field - 1]);
        }
        break;

    case 5:
        dir = -1;
        strncpy(dirstr,"",sizeof(dirstr));
        sscanf(string,"%s", dirstr);
        if((dir = search_block(dirstr, dirs, 0)) == -1) {
            send_to_char("Usage: edit exdsc <dir>\n\r", ch);
            send_to_char("Where dir is one of these: n e s w u d\n\r", ch);
            send_to_char("You will be prompted for text.\n\r", ch);
            return;
        }
        string[0] = 0;
        if (!rp->dir_option[dir])
            CREATE(rp->dir_option[dir], struct room_direction_data, 1);

        edit_string(ch, &rp->dir_option[dir]->general_description,
                    string, room_length[field - 1]);
        break;

    case 6:
        /*
           extra descriptions 
        */
        if (!*string) {
            send_to_char("Usage: edit extra <keyword>\n\r", ch);
            return;
        }

        /* try to locate extra description */
        for(ed = rp->ex_descriptions.begin() ;
                ed != rp->ex_descriptions.end() ;
                ed++)
            if(!str_cmp(string, (*ed).keyword))
                break;

        if(ed == rp->ex_descriptions.end()) {
            send_to_char("New field.\n\r", ch);
            extra_descr_data	tmp(string, "");
            rp->ex_descriptions.push_back(tmp);
            ed = rp->ex_descriptions.end();
            --ed;
        } else
            send_to_char("Modifying description.\n\r", ch);

        edit_string(ch, &(*ed).description, "", room_length[field - 1]);
        break;

    case 7:
        strncpy(dirstr, "",sizeof(dirstr));
        rspeed = -1;
        rdir = -1;
        sscanf(string,"%s %d", dirstr, &rspeed);
        if((rdir = search_block(dirstr, dirs, 0)) == -1) {
            send_to_char("Usage: edit river <dir> <speed>\n\r", ch);
            send_to_char("Where dir is one of these: n e s w u d\n\r", ch);
            return;
        }
        rp->river_speed = rspeed;
        rp->river_dir = rdir;
        return;

    case 8:
        tele_room = -1;
        tele_time = -1;
        tele_mask = -1, tele_cnt = 0;
        sscanf(string,"%d %d %d %d",
               &tele_time, &tele_room, &tele_mask, &tele_cnt);

        if (tele_room < 0 || tele_time < 0 || tele_mask < 0) {
            send_to_char(
                "Usage: edit tele <time> <room_nr> <tele-flags>\n\r", ch);
            return;
        } else {
            if (IS_SET(TELE_COUNT, tele_mask)) {
                if (tele_cnt < 0) {
                    send_to_char(
                        "Usage: edit tele <time> <room_nr> <tele-flags> [tele-count]\n\r", ch);
                    return;
                }
            } else
                tele_cnt = 0;


            rp->tele_time = tele_time;
            rp->tele_targ = tele_room;
            rp->tele_mask = tele_mask;
            rp->tele_cnt  = tele_cnt;
        }
        break;

    case 9:
        if (sscanf(string, "%d", &moblim) < 1) {
            send_to_char("Usage: edit tunnel <mob_limit>\n\r", ch);
            return;
        }
        rp->moblim = moblim;
        if(!IS_SET(rp->room_flags, TUNNEL))
            SET_BIT(rp->room_flags, TUNNEL);
        break;

    case 20:
        if (!*string) {
            send_to_char("You must supply a field name.\n\r", ch);
            return;
        }

        /* try to locate extra description */
        for(ed = rp->ex_descriptions.begin() ;
                ed != rp->ex_descriptions.end() ;
                ed++)
            if(!str_cmp(string, (*ed).keyword))
                break;

        if(ed == rp->ex_descriptions.end())
            send_to_char("No Field with that name.\n\r", ch);
        else {
            send_to_char("Deleting description.\n\r", ch);
            rp->ex_descriptions.erase(ed);
        }
        break;

    default:
        send_to_char("I'm so confused :-)\n\r",ch);
    }
}

/* db stuff *********************************************** */


/* One_Word is like one_argument, execpt that words in quotes "" are */
/* regarded as ONE word                                              */

void page_string(struct descriptor_data *d, const char *str, int keep_internal) {
    if (!d)
        return;

    if(d->character && IS_SET(d->character->flags, PLR_CONTINUOUS)) {
        send_to_char(str, d->character);
        return;
    }

    if (keep_internal) {
        d->showstr_head = str_dup(str);
        d->showstr_point = d->showstr_head;
    } else {
        d->showstr_head = 0;
        d->showstr_point = (char*) str;
    }

    show_string(d, "");
}



void show_string(struct descriptor_data *d, const char *input) {
    register char *src;
    int lines = 0;

    while(isspace(*input))
        input++;

    if (*input) {
        if (d->showstr_head) {
            FREE(d->showstr_head);
            d->showstr_head = 0;
        }
        d->showstr_point = 0;
        return;
    }

    /* find a pages worth */
    lines = 0;
    for(src = d->showstr_point ; *src ; src++) {
        if(src[0] == '\n') {
            lines++;
            if(src[1] == '\r')
                src++;

            if(lines >= 22)
                break;
        } else if(src[0] == '\r') {
            lines++;
            if(src[1] == '\n')
                src++;

            if(lines >= 22)
                break;
        }
    }

    /* display the page we found */
    char saved = *src;
    *src = 0;
    SEND_TO_Q(d->showstr_point, d);
    *src = saved;

    /* update pointer for next stuff to show */
    d->showstr_point = src;

    /* look for next none-white to see if we're close enough to done */
    while(isspace(*src))
        src++;

    /* done! */
    if(!*src) {
        if(d->showstr_head) {
            FREE(d->showstr_head);
            d->showstr_head = 0;
        }
        d->showstr_point = 0;
    }
}
