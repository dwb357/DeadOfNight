/**************************************************************************
*  File: triggers.c                                                       *
*                                                                         *
*  Usage: contains all the trigger functions for scripts.                 *
*                                                                         *
*  $Author: egreen $
*  $Date: 1996/03/25 00:14:47 $
*  $Revision: 1.3 $
**************************************************************************/

#include "config.h"

#include <stdio.h>
#include <string.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "db.h"
#include "scripts.h"
#include "utils.h"
#include "utility.h"
#include "util_str.h"
#include "spell_util.h"
#include "spec.h"


int trigger_huh(struct script_data *script, game_data *go, char_data *actor,
		char *arg)
{
    struct trigger_data *trg;
    char buf[MAX_INPUT_LENGTH], *argument;

    for (trg = script->trig_list; trg; trg = trg->next)
    {
	if (!IS_SET(trg->interest, interestHuh) || TRIG_DEPTH(trg))
	    continue;

	argument = one_argument(arg, buf);
	
	if (!strn_cmp(TRIG_SARG(trg), buf, strlen(buf)))
	{
	    sprintf(buf, "#C%ld", actor->myIdent);
	    add_var(&TRIG_VARS(trg), "actor", buf);
	    add_var(&TRIG_VARS(trg), "arg", skip_spaces(argument));

	    if (script_driver(go, script, trg, TRIG_NEW))
		return 1;
	}
    }

    return 0;
}


int script_special(game_data *targ, char_data *ch, OccurType type,
		   int cmd, const void *arg, SpecialProc *sp)
{
    struct script_data *script = (struct script_data *) sp->extra;
    
    switch (type)
    {
    case occurHuh:
	return trigger_huh(script, targ, ch, (char *) arg);
	break;
	
    case occurDelete:
	free_script(script);
	return 1;
	break;
	
    default:
	print_log("Unimplemented occur type %d passed to script_special.",
		  type);
	return 0;
	break;
    }

    return 0;
}

