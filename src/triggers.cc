/**************************************************************************
*  File: triggers.c                                                       *
*                                                                         *
*  Usage: contains all the trigger functions for scripts.                 *
*                                                                         *
*  $Author: egreen $
*  $Date: 1996/06/03 04:41:29 $
*  $Revision: 1.4 $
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


int trigger_command(struct trigger_data *trg, char_data *actor, int cmd,
		    char *arg)
{
    char buf[MAX_INPUT_LENGTH];

    // change to command check.
    if (!strn_cmp(TRIG_SARG(trg), buf, strlen(buf)))
    {
	sprintf(buf, "#C%ld", actor->myIdent);
	add_var(&TRIG_VARS(trg), "actor", buf);
	add_var(&TRIG_VARS(trg), "arg", skip_spaces(arg));

	return 1;
    }
    
    return 0;
}


int trigger_huh(struct trigger_data *trg, char_data *actor, char *arg)
{
    char buf[MAX_INPUT_LENGTH], *argument;

    argument = one_argument(arg, buf);
	
    if (!strn_cmp(TRIG_SARG(trg), buf, strlen(buf)))
    {
	sprintf(buf, "#C%ld", actor->myIdent);
	add_var(&TRIG_VARS(trg), "actor", buf);
	add_var(&TRIG_VARS(trg), "arg", skip_spaces(argument));

	return 1;
    }

    return 0;
}


int trigger_gen_actor(struct trigger_data *trg, char_data *vict)
{
    char buf[MAX_INPUT_LENGTH];

    sprintf(buf, "#C%ld", vict->myIdent);
    add_var(&TRIG_VARS(trg), "actor", buf);

    return 1;
}


int trigger_receive(struct trigger_data *trg, char_data *actor, obj_data *obj)
{
    char buf[MAX_INPUT_LENGTH];
    
    sprintf(buf, "#C%ld", actor->myIdent);
    add_var(&TRIG_VARS(trg), "actor", buf);
    sprintf(buf, "#O%ld", obj->myIdent);
    add_var(&TRIG_VARS(trg), "object", buf);

    return 1;
}


int trigger_pay(struct trigger_data *trg, char_data *actor, int amount)
{
    char buf[MAX_INPUT_LENGTH];
    
    sprintf(buf, "#C%ld", actor->myIdent);
    add_var(&TRIG_VARS(trg), "actor", buf);
    sprintf(buf, "%d", amount);
    add_var(&TRIG_VARS(trg), "amount", buf);

    return 1;
}


/* The SpecialProc called for scripts */
int script_special(game_data *targ, char_data *ch, OccurType type,
		   int cmd, const void *arg, SpecialProc *sp)
{
    struct script_data *script = (struct script_data *) sp->extra;
    struct trigger_data *trg = NULL;

    if (type == occurDelete)
    {
	/* delete itself */
	free_script(script);
	return 1;
    }

    /*
     * step through the list of triggers on the script.
     * the trigger_x functions check to make sure the
     * script should be run, and sets up any new vars.
     */
    for (trg = script->trig_list; trg; trg = trg->next)
    {
	if (!IS_SET(trg->interest, 1 << type) || TRIG_DEPTH(trg))
	    continue;
	
	switch (type)
	{
	case occurCommand:
	    if (!trigger_command(trg, ch, cmd, (char *) arg))
		continue;
	    break;
	    
	case occurCreate:	break;
	case occurEnter:	break;
	case occurLeft:		break;
	    
	case occurHuh:
	    if (!trigger_huh(trg, ch, (char *) arg))
		continue;
	    break;
	    
	case occurIdle:		break;
	    
	case occurCombat:
	case occurDeath:
	case occurKill:
	case occurFume:
	case occurAbandon:
	case occurGive:
	case occurSteal:
	case occurDrop:
	    trigger_gen_actor(trg, ch);
	    break;
	    
	case occurReceive:
	    trigger_receive(trg, ch, (obj_data *) cmd);
	    break;
	    
	case occurPay:
	    trigger_pay(trg, ch, cmd);
	    break;
    
	default:
	    print_log("Unimplemented occur type %d passed to script_special.",
		      type);
	    return 0;
	}

	if (script_driver(targ, script, trg, TRIG_NEW))
	    return 1;
    }
    
    return 0;
}
