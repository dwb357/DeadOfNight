/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2003/01/28 12:50:36 $
*  $Revision: 1.75 $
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

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "comm.h"
#include "sstring.h"
#include "util_str.h"
#include "multiclass.h"
#include "utility.h"
#include "find.h"
#include "util_mem.h"
#include "act.h"
#include "db.h"
#include "legend.h"
#include "hero.h"
#include "CGuild.h"
#include "CGuildMember.h"
#define MAX_NAME_LEN	20

enum VariableType
{
    vtString,
    vtSString,
    vtWord,
    vtDWord,
    vtFlag,
    vtByte,
    vtAbil,
    vtWordArray // ONLY works for word[n] does not work for word*
}			type;

class Variable;

typedef bool	(*VariableProc)(char_data* ch,
                            char_data* vict,
                            Variable* var,
                            const char* arg);

typedef  union
{
    dword       char_data::*mDWord;
    word        char_data::*mWord;
    byte        char_data::*mByte;
    bool        char_data::*mBool;
    char*       char_data::*mStr;
    sstring_t   char_data::*mSStr;
    char_ability_data   char_data::*mAbil;
    FLAGS	char_data::*mFlags;
    word       (char_data::*mWordArray)[];
}charVar;



class  Variable {
public:
    const char*		name;
    const char*		desc;
    VariableType	type;
    charVar		offset;
    int			level;
    byte		trust;
    VariableProc	proc;
    int			extra;
    dword		min, max;
};


static bool var_name(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg);
static bool var_title(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg);
static bool var_invis(char_data* ch,
                     char_data* vict,
                     Variable* var, const char* arg);
static bool var_trust(char_data* ch,
                     char_data* vict,
                     Variable* var, const char* arg);
static bool var_flee(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg);
static bool var_home(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg);
static bool var_legend(char_data* ch,
                      char_data* vict,
                      Variable* var, const char* arg);
static bool var_guild(char_data* ch,
                      char_data* vict,
                      Variable* var, const char* arg);
static bool var_glevel(char_data* ch,
                      char_data* vict,
                      Variable* var, const char* arg);
static bool var_anon(char_data* ch,
                      char_data* vict,
                      Variable* var, const char* arg);

#define	OFFSET_OF(field, type)	((long) &((type*) 0)->field)
#define	ADDR_OF(ptr, off, type)	((type) ((long) (ptr) + off))
#define CHAROFF(field)		OFFSET_OF(field, char_data)

#define CAST(blah) {(dword char_data::*) & blah}

Variable Variables[] =
    {
        {	"name",		"displayed whenever you take an action",
		vtSString,	
		CAST(char_data::short_descr),	21,	0, var_name
        },
        {	"title",	"displayed along with your name when possible",
		vtSString,
		CAST(char_data::title),		21,	0,	var_title
        },
        {	"delay",	"# of ticks to wait before displaying prompt",
		vtWord,
		CAST(char_data::prompt_delay),	1,	0,	NULL,	0,
		-1, 12
        },
        {	"home",		"initial room on log in",
		vtDWord,	
		CAST(char_data::hometown),	0,	1,	var_home
        },
        {	"brief",	"display brief room descriptions",
		vtFlag,	
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_BRIEF
        },
        {	"continuous",	"don't page output",
		vtFlag,	
		CAST(char_data::flags),		1,	0,	NULL,
		PLR_CONTINUOUS
        },
        {	"compact",	"display an extra blank line before prompts",
		vtFlag,
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_COMPACT
        },
        {	"nohassle",	"don't trigger aggressive mobs",
		vtFlag,	
		CAST(char_data::flags),		0,	1,	NULL,
		PLR_NOHASSLE
        },
        {	"builder",	"player is allowed to use builder port",
		vtFlag,
		CAST(char_data::flags),		0,	7,	NULL,
		PLR_BUILDER
        },
        {	"stealth",	"don't show others when entering/leaving a room",
		vtFlag,
		CAST(char_data::flags),		0,	1,	NULL,
		PLR_STEALTH
        },
        {	"echo",		"echo commands",
		vtFlag,		
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_ECHO
        },
        {	"wimpy",	"whether or not to flee when badly injured",
		vtFlag,	
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_WIMPY
        },
        {	"flee",		"Hit point threshold for wimpy",
		vtWord,	
		CAST(char_data::flee),		1,	0,	var_flee,0,0,0
        },
        {	"display",	"display hp, man, move in prompt",
		vtFlag,
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_DISPLAY
        },
        {	"aggressive",	"makes player aggr to aggr mobs",
		vtFlag,
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_AGGR
        },
        {	"color",	"use ansi color",
		vtFlag,
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_COLOR
        },
        {	"notell",	"block all incoming tells",
		vtFlag,	
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_NOTELL
        },
        {	"noshout",	"block all outbound channel usage",
		vtFlag,	
		CAST(char_data::flags),		0,	1,	NULL,
		PLR_NOSHOUT
        },
        {	"autoexit",	"display visible exits when displaying room",
		vtFlag,	
		CAST(char_data::flags),		0,	0,	NULL,
		PLR_AUTOEXIT
        },
        {	"invis",	"wiz invisibility level",
		vtByte,
		CAST(char_data::invis_level),	0,	1,	var_invis,0,0,0
        },

        {	"logall",	"log all commands",
		vtFlag,
		CAST(char_data::flags),		0,	TRUST_LORD, NULL,
		PLR_LOGALL
        },
        {	"strength",	"",
		vtAbil,	
		CAST(char_data::abilities),	0,	TRUST_LORD, NULL,
		APPLY_STR
        },
        {	"intelligence",	"",
		vtAbil,
		CAST(char_data::abilities), 	0,	TRUST_LORD, NULL,
		APPLY_INT
        },
        {	"wisdom",	"",
		vtAbil,	
		CAST(char_data::abilities),	0,	TRUST_LORD, NULL,
		APPLY_WIS
        },
        {	"dexterity",	"",
		vtAbil,
		CAST(char_data::abilities),	0,	TRUST_LORD, NULL,
		APPLY_DEX
        },
        {	"constitution",	"",
		vtAbil,
		CAST(char_data::abilities),	0,	TRUST_LORD, NULL,
		APPLY_CON
        },
        {	"trust",	"",
		vtByte,
		CAST(char_data::trust),	0,	TRUST_IMP,	var_trust,
		0,	0,	MAX_TRUST
        },
        {	"guild",	"",
		vtWord,		
		CAST(char_data::guild),	0,	1,	var_guild
        },
        {	"glevel",	"",
		vtWord,	
		CAST(char_data::guild_level),0,	1,	var_glevel
        },
        // *FIXME* min imm level to toggle legend status - Smith.
        {	"legend",	"make target a legend",
		vtFlag,		CAST(char_data::flags),		0,	1,
		var_legend,
		PLR_LEGEND
        },
        {   "notitle",	"allow/deny target from setting name/title",
            vtFlag,
	    CAST(char_data::flags),	0,	1,	NULL,
	    PLR_NOTITLE
        },
        {   "uid",       "see uid's in 'where'",
            vtFlag,
	    CAST(char_data::flags),     0,      TRUST_CREATOR, NULL,
	    PLR_UID_WHERE
        },
        {   "anon",      "don't show up in hero list",
            vtFlag,
	    CAST(char_data::flags),     0,      TRUST_LORD, var_anon,
	    PLR_ANON
        },
        {   "isay_default",      "changes ' to isay",
            vtFlag,
	    CAST(char_data::flags),     0,      0, NULL,
	    PLR_DEFAULT_ISAY
        },
        {   "savings_all",       "set all saving_throw applies to value",
             vtWordArray,
             CAST(char_data::apply_saving_throw),     0,     TRUST_LORD, NULL,
             5 //array size
        },
        {	(const char*) NULL   }
    };

static Variable* find_variable(const char* name) {
    Variable*	var;

    for(var = Variables ; var->name ; var++) {
        if(is_abbrev(name, var->name))
            return var;
    }

    return NULL;
}

static void set_variable(char_data* ch,
                         char_data* vict,
                         Variable* var, const char* arg) {
    if(var->proc && (var->proc)(ch, vict, var, arg))
        return;

    switch(var->type) {
    case vtString: {
	char**	ptr = &(vict->*var->offset.mStr);
	if(*ptr)
	    delete[] *ptr;
	*ptr = str_dup(arg);
    }
        break;

    case vtSString: {
	sstring_t* ptr = &(vict->*var->offset.mSStr);
	*ptr = arg;
    }
        break;

    case vtWord: {
	word	val = atoi(arg);
	word*	ptr = &(vict->*var->offset.mWord);

	if((var->max && val > var->max) ||
	   (var->min && val < var->min)) {
	    if(var->max && var->min)
		print_ch(ch, "%s must be between %ld and %ld inclusive.\n\r",
			 (const char*) var->name, var->min, var->max);
	    else if(var->max)
		print_ch(ch, "%s must be less than %ld.\n\r",
			 (const char*) var->name, var->max);
	    else
		print_ch(ch, "%s must be greater than %ld.\n\r",
			 (const char*) var->name, var->max);
	    return;
	}

	*ptr = val;
    }
        break;

    case vtWordArray: {
	word	val = atoi(arg);
	word	(*ptr)[0] = &(vict->*var->offset.mWordArray);

	if((var->max && val > var->max) ||
	   (var->min && val < var->min)) {
	    if(var->max && var->min)
		print_ch(ch, "%s must be between %ld and %ld inclusive.\n\r",
			 (const char*) var->name, var->min, var->max);
	    else if(var->max)
		print_ch(ch, "%s must be less than %ld.\n\r",
			 (const char*) var->name, var->max);
	    else
		print_ch(ch, "%s must be greater than %ld.\n\r",
			 (const char*) var->name, var->max);
	    return;
	}

        for (int i=0;i<var->extra;i++)
	    (*ptr)[i] = val;
    }
        break;

    case vtDWord: {
	dword*	ptr = &(vict->*var->offset.mDWord);
	dword	val = atoi(arg);

	if((var->max && val > var->max) ||
	   (var->min && val < var->min)) {
	    if(var->max && var->min)
		print_ch(ch, "%s must be between %ld and %ld inclusive.\n\r",
			 (const char*) var->name, var->min, var->max);
	    else if(var->max)
		print_ch(ch, "%s must be less than %ld.\n\r",
			 (const char*) var->name, var->max);
	    else
		print_ch(ch, "%s must be greater than %ld.\n\r",
			 (const char*) var->name, var->max);
	    return;
	}

	*ptr = val;
    }
        break;

    case vtFlag: {
	FLAGS*	ptr = &(vict->*var->offset.mFlags);

	if(!strcmp(arg, "off"))
	    *ptr &= ~var->extra;
	else if(!strcmp(arg, "on"))
	    *ptr |= var->extra;
	else
	    send_to_char("argument must be \"on\" or \"off\"\n\r", ch);
    }
        break;

    case vtByte: {
	byte*	ptr = &(vict->*var->offset.mByte);
	byte	val = atoi(arg);

	if((var->max && val > var->max) ||
	   (var->min && val < var->min)) {
	    if(var->max && var->min)
		print_ch(ch, "%s must be between %ld and %ld inclusive.\n\r",
			 (const char*) var->name, var->min, var->max);
	    else if(var->max)
		print_ch(ch, "%s must be less than %ld.\n\r",
			 (const char*) var->name, var->max);
	    else
		print_ch(ch, "%s must be greater than %ld.\n\r",
			 (const char*) var->name, var->max);
	    return;
	}

	*ptr = val;
    }
        break;

    case vtAbil: {
	char_ability_data*	ptr2 = &(vict->*var->offset.mAbil);
	byte	val = atoi(arg);
	byte* ptr;
	switch(var->extra) {
	case APPLY_STR: {
	    ptr=&ptr2->str;
	}
	    break;
	case APPLY_INT: {
	    ptr=&ptr2->intel;
	}
	    break;
	case APPLY_WIS: {
	    ptr=&ptr2->wis;
	}
	    break;
	case APPLY_DEX: {
	    ptr=&ptr2->dex;
	}
	    break;
	case APPLY_CON: {
	    ptr=&ptr2->con;
	}
	    break;
	default: {
	    print_log("Invalid ability field accessed.");
	    return;
	}
	}

	if((var->max && val > var->max) ||
	   (var->min && val < var->min)) {
	    if(var->max && var->min)
		print_ch(ch, "%s must be between %ld and %ld inclusive.\n\r",
			 (const char*) var->name, var->min, var->max);
	    else if(var->max)
		print_ch(ch, "%s must be less than %ld.\n\r",
			 (const char*) var->name, var->max);
	    else
		print_ch(ch, "%s must be greater than %ld.\n\r",
			 (const char*) var->name, var->max);
	    return;
	}

	*ptr = val;
    }
        break;

    }
}

static int show_variable(char_data* ch,
                         char_data* vict,
                         Variable* var) {
    int		len = 0;

    switch(var->type) {
    case vtString: {
            char**	ptr = &(vict->*var->offset.mStr);
            len = print_ch(ch, "%-12.12s \"%s\"", (const char*)var->name, *ptr);
        }
        break;

    case vtSString: {
            sstring_t* ptr = &(vict->*var->offset.mSStr);
            len = print_ch(ch, "%-12.12s \"%s\"", (const char*)var->name, ptr->c_str());
        }
        break;

    case vtWord: {
            word*	ptr = &(vict->*var->offset.mWord);
            len = print_ch(ch, "%-12.12s %d", (const char*) var->name, *ptr);
        }
        break;

    case vtWordArray: {
            word	(*ptr)[0] = &(vict->*var->offset.mWordArray);
            char temp[MAX_STRING_LENGTH];
            *temp='\0';
            snprintf(temp, sizeof(temp), "%d",(*ptr)[0]);
            for (int i=1;i<var->extra;i++)
                snprintf(temp, sizeof(temp),"%s %d", temp, (*ptr)[i]);
            len = print_ch(ch, "%-12.12s %s", (const char*) var->name, temp);
        }
        break;

    case vtDWord: {
            dword*	ptr = &(vict->*var->offset.mDWord);
            len = print_ch(ch, "%-12.12s %ld", (const char*) var->name, *ptr);
        }
        break;

    case vtFlag: {
            FLAGS*	ptr = &(vict->*var->offset.mFlags);
            len = print_ch(ch, "%-12.12s %s", (const char*) var->name,
                           (*ptr & var->extra) ? "on" : "off");
        }
        break;

    case vtByte: {
            byte*	ptr = &(vict->*var->offset.mByte);
            len = print_ch(ch, "%-12.12s %d", (const char*) var->name, *ptr);
        }
        break;
   
    case vtAbil: {
            char_ability_data*	ptr2 = &(vict->*var->offset.mAbil);
            byte* ptr;
            switch(var->extra) {
            case APPLY_STR: {
                    ptr=&ptr2->str;
                }
                break;
            case APPLY_INT: {
                    ptr=&ptr2->intel;
                }
                break;
            case APPLY_WIS: {
                    ptr=&ptr2->wis;
                }
                break;
            case APPLY_DEX: {
                    ptr=&ptr2->dex;
                }
                break;
            case APPLY_CON: {
                    ptr=&ptr2->con;
                }
                break;
            default: {
                    return print_log("Invalid ability field accessed.");
                }
            }
            len = print_ch(ch, "%-12.12s %d", (const char*) var->name, *ptr);
        }
        break;
    }

    return len;
}

static void show_variables(char_data* ch) {
    Variable*	var;

    for(var = Variables ; var->name ; var++) {
        if(var->level && (GET_MAX_LEVEL(ch) >= var->level) ||
                (IS_GOD(ch) && (GET_TRUST(ch) >= var->trust))) {
            print_ch(ch, "  %-12.12s %s\n\r", (const char*) var->name, (const char*) var->desc);
        }
    }
}

static void show_all_variables(char_data* ch,
                               char_data* vict) {
    Variable*	var;
    int width = 0;

    for(var = Variables ; var->name ; var++) {
        if((GET_MAX_LEVEL(ch) >= var->level) &&
                (GET_TRUST(ch) >= var->trust)) {
            width += show_variable(ch, vict, var);
            if(width < 40) {
                print_ch(ch, "%-.*s", 40 - width,
                         "                              ");
                width = 40;
            } else {
                send_to_char("\n\r", ch);
                width = 0;
            }
        }
    }

    if(width)
        send_to_char("\n\r", ch);
}

static void set_usage(char_data* ch, CmdType cmd) {
    if(cmd == cmdOset)
        send_to_char("usage: oset <char> <variable> [<value>]\n\r", ch);
    else
        send_to_char("usage: set <variable> [<value>]\n\r", ch);
    send_to_char("  <variable> may be one of:\n\r", ch);
    show_variables(ch);
    send_to_char("  omit <value> to display the current value\n\r", ch);
}

void do_mortal_set(COMMAND_ARGS) {
    char		name[256];
    Variable*		var;
    char_data*	vict;

    if(cmd == cmdOset) {
        argument = one_argument(argument, name);
        if(!*argument) {
            set_usage(ch, cmd);
            return;
        } else if(!(vict = get_char_vis(ch, name))) {
            send_to_char("Can't find them anywhere\n\r", ch);
            return;
        }

        if((GET_TRUST(ch) <= GET_TRUST(vict)) && (ch != vict)) {
            send_to_char("You can't do that!\n\r", ch);
            return;
        }
    } else
        vict = ch;

    if(!IS_PC(vict)) {
        send_to_char("Not for monsters, sorry.\n\r", vict);
        return;
    }

    argument = one_argument(argument, name);

    if(!strcmp(name, "all")) {
        show_all_variables(ch, vict);
    } else if(!(var = find_variable(name))) {
        set_usage(ch, cmd);
    } else if((GET_MAX_LEVEL(ch) < var->level) ||
              (GET_TRUST(ch) < var->trust)) {
        send_to_char("Not yet shorty\n\r", ch);
    } else {
        while(isspace(*argument))
            argument++;

        if(*argument)
            set_variable(ch, vict, var, argument);

        show_variable(ch, vict, var);
        send_to_char("\n\r", ch);
    }
}

static bool var_name(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg) {

    if(IS_NPC(vict) && (GET_TRUST(ch) == 0)) {
        send_to_char("Nah, mobs like they're OWN names\n\r", ch);
        return true;
    }

    if( vict == ch && IS_SET(vict->flags, PLR_NOTITLE) && GET_TRUST(ch) == 0) {
        send_to_char("You don't seem able to do that anymore.\n\r", ch );
        return true;
    }

    sstring_t			name(arg);
    string::size_type	index = name.find("~n");

    if(string::npos == index)
	index = name.find("~N");

    if(string::npos != index)
    {
	sstring_t		repl(real_character(vict)->name.capitalize());

	if(GET_TRUST(ch) < TRUST_GOD)
	{
	    if(index > 0 && name[index - 1] != ' ')
		repl.replace(0, 0, " ");

	    string::size_type	end = index + 2;

	    if(end < name.size() && name[end] != ' ')
		repl += ' ';
	}

	name.replace(index, 2, repl);
    }
    else if(GET_TRUST(ch) < TRUST_LORD)
    {
	name += ' ';
	name += real_character(vict)->name.capitalize();
    }

    if(name.size() > MAX_NAME_LEN && GET_TRUST(ch) < 1)
    {
	print_ch(ch, "'%s' is too long\n\r", name.c_str());
	return true;
    }

    vict->short_descr = name;

    return true;
}

static bool var_title(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg) {

    if( vict == ch && IS_SET(vict->flags, PLR_NOTITLE) && GET_TRUST(ch) == 0)
    {
        send_to_char("You don't seem able to do that anymore.\n\r", ch );
        return true;
    }

    if(strlen(arg) > (72 - MAX_NAME_LEN) && GET_TRUST(ch) < 1)
    {
	print_ch(ch, "'%s' is too long.\n\r", arg);
	return true;
    }

    return false;
}

static bool var_invis(char_data* ch,
                     char_data* vict,
                     Variable* var, const char* arg) {
    int		invis = 0;

    invis = atoi(arg);

    if(GET_TRUST(ch) > 5) {
        if(invis > GET_TRUST(ch))
            invis = GET_TRUST(ch);
    } else if(invis > GET_TRUST(vict))
        invis = GET_TRUST(vict);

    vict->invis_level = invis;

    return true;
}

static bool var_trust(char_data* ch,
                     char_data* vict,
                     Variable* var, const char* arg) {
    int		trust = atoi(arg);

    if(trust < 0)
        trust = 0;
    else if(GET_TRUST(ch) < MAX_TRUST) {
        if(trust >= GET_TRUST(ch))
            trust = GET_TRUST(ch) - 1;
    } else if(trust > MAX_TRUST)
        trust = MAX_TRUST;

    vict->trust = trust;

    return true;
}

static bool var_guild(char_data* ch,
                     char_data* vict,
                     Variable* var, const char* arg) {
    int		guild = atoi(arg);

    if((ch->trust < TRUST_LORD) && !CGuild::IsClanMaster(ch))
        send_to_char("Only the clan imm and those of high trust can do this.\n\r", ch);
    else
        vict->guild = guild;

    if( guild == 0 ) {
      remove_char_from_clan_member_list(ch);
    } else {
      add_char_to_clan_member_list(ch);
    }

    return true;
}

static bool var_glevel(char_data* ch,
                     char_data* vict,
                     Variable* var, const char* arg) {
    int		guild_level = atoi(arg);

    if((ch->trust < TRUST_LORD) && !CGuild::IsClanMaster(ch))
        send_to_char("Only the clan imm and those of high trust can do this.\n\r", ch);
    else
        vict->guild_level = guild_level;

    add_char_to_clan_member_list(ch);
  
    return true;
}

static bool var_home(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg) {
    int home = strcmp(".", arg) ? atoi(arg) : ch->in_room;

    if((0 == home) || !real_roomp(home))
        send_to_char("Not a valid room.\n\r", ch);
    else
        vict->hometown = home;

    return true;
}

static bool var_flee(char_data* ch,
                    char_data* vict,
                    Variable* var, const char* arg) {
    int         flee = atoi(arg);
    int         hp = GET_MAX_HIT(vict) / 3;

    if(flee < 0)
        flee = 0;
    else if(flee > hp) {
        print_ch(ch, "flee must be between 0 and %d\n\r", hp);
        flee = hp;
    }

    vict->flee = flee;

    return true;
}

static bool var_legend(char_data* ch,
                      char_data* vict,
                      Variable* var, const char* arg) {
    dword*	ptr = &(vict->*var->offset.mDWord);

    if(!strcmp(arg, "off")) {
        *ptr &= ~var->extra;
        remove_char_from_legend_list(vict);
        add_char_to_hero_list(vict);
    } else if(!strcmp(arg, "on")) {
        *ptr |= var->extra;
        add_char_to_legend_list(vict);
        remove_char_from_hero_list(vict);
    } else
        send_to_char("argument must be \"on\" or \"off\"\n\r", ch);

    return true;
}

static bool var_anon(char_data* ch,
                      char_data* vict,
                      Variable* var, const char* arg)
{
    dword*	ptr = &(vict->*var->offset.mDWord);

    if(!strcmp(arg, "off"))
    {
	*ptr &= ~var->extra;
	add_char_to_hero_list(vict);
	add_char_to_legend_list(vict);
    }
    else if(!strcmp(arg, "on"))
    {
	*ptr |= var->extra;
	remove_char_from_hero_list(vict);
	remove_char_from_legend_list(vict);
    }
    else
	send_to_char("value must be \"on\" or \"off\"\n\r", ch);

    return true;
}
