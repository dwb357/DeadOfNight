/**************************************************************************
*  File: db.script.cc                                                     *
*                                                                         *
*  Usage: contains general functions for using scripts.                   *
*                                                                         *
*  $Author: dwb $
*  $Date: 1997/05/30 05:10:39 $
*  $Revision: 1.12 $
**************************************************************************/

#include "config.h"

#include <stdio.h>
#include <ctype.h>
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "db.h"
#include "array.h"
#include "hash.h"
#include "utility.h"
#include "util_mem.h"
#include "utils.h"
#include "util_str.h"
#include "scripts.h"
#include "spell_util.h"
#include "occur.h"
#include "cmdtab.h"

/* globals */
long script_count=0;
long unique_script = 0;
FILE *script_f;				/* file containing script prototypes */
struct index_data *script_index;	/* index table for script file       */
int top_of_scriptt = 10000;		/* top of script index table         */
array_t script_list;			/* global l-list of scripts          */

#define	SCRIPT_HASH	16383
hash_header		script_hash;


struct script_data *read_script(int nr);
struct script_data *clone_script(struct script_data *script);
struct script_data *parse_script(FILE *script_f, int nr);
byte parse_script_type(char *str);
struct trigger_data *parse_trigger(FILE *script_f, char *buf, long *bc);


struct trig_type_table trig_types[] = {
    { "command"	, 0, 1 },
    { "create"	, 0, 0 },
    { ""	, 0, 0 },
    { "enter"	, 0, 0 },
    { "left"	, 0, 0 },
    { "huh"	, 0, 1 },
    { "idle"	, 0, 0 },
    { "combat"	, 0, 0 },
    { "death"	, 0, 0 },
    { "kill"	, 0, 0 },
    { "receive"	, 0, 0 },
    { "pay"	, 0, 0 },
    { "fume"	, 0, 0 },
    { "abandon"	, 0, 0 },
    { "give"	, 0, 0 },
    { "steal"	, 0, 0 },
    { "drop"	, 0, 0 },
};


void boot_scripts(const char* file)
{
    array_init(&script_list, 8196, 1024);

    init_hash_table(&script_hash, 0, SCRIPT_HASH);
    
    if (!(script_f = fopen(file, "r"))) {
	perror(file);
	exit(0);
    }
    
    script_index = generate_indices(script_f, &top_of_scriptt, "script");

    for(int i = top_of_scriptt - 1 ; i >= 0 ; --i)
	if(script_index[i].name)
	    unique_script++;
}

void kill_scripts(void)
{
    for(int i = top_of_scriptt - 1 ; i >= 0 ; --i)
	if(script_index[i].proto)
	    FREE(script_index[i].proto);

    kill_index(script_index, top_of_scriptt);
}

struct script_data* make_script(int nr, int type)
{
    int rl;
    struct script_data* script;
    
    if (type == VIRTUAL)
    {
	if ((rl = real_script(nr)) < 0)
	{
	    print_log("Script (V) %d does not exist in database.", nr);
	    return(NULL);
	}
    }
    else
	rl = nr;
    
    if(!script_index[rl].proto)
	script_index[rl].proto = read_script(rl);
    
    if(script_index[rl].proto)
	script = new script_data((script_data*) script_index[rl].proto);
    else
	script = NULL;
    
    if (script)
    {
	script_index[rl].number++;
	script_count++;
    }

    return script;
}


/* read a script from SCRIPT_FILE */
struct script_data *read_script(int nr)
{
    fseek(script_f, script_index[nr].pos, 0);
    return parse_script(script_f, nr);
}


struct script_data *parse_script(FILE *script_f, int nr)
{
    struct script_data *script;
    struct trigger_data *tr, **last_tr;
    long bc;
    int virt;
    char buf[256], *p;
    
    bc = sizeof(struct script_data);

    virt = virt_script(nr);

    script = new script_data;

    script->nr = nr;
    script->name = ss_fread(script_f);
    if (*SCRIPT_NAME(script))
	bc += strlen(SCRIPT_NAME(script));

    fgets(buf, 100, script_f);
    script->stype = parse_script_type(buf);

    script->interest = interestDelete;
    
    /* parse the triggers */
    last_tr = &(script->trig_list);
    
    while (!feof(script_f))
    {
	if (fgets(buf, sizeof(buf) - 1, script_f) == NULL)
	    break;
	
	p = skip_spaces(buf);
	if (*p == '#' || *p == '$')
	{
	    break;
	}
	else if (strn_cmp(p, "on ", 3))
	{
	    print_log("Script[%d]: format error in trigger descriptions.",
		      virt);
	    break;
	}

	if ((tr = parse_trigger(script_f, p + 3, &bc)) != NULL)
	{
	    *last_tr = tr;
	    last_tr = &(tr->next);
	}
	else
	{
	    print_log("Script[%d]: format error in trigger descriptions.",
		      virt);
	    break;
	}
    }
    
    /* add up the interests of the triggers for the script */
    for (tr = script->trig_list; tr; tr = tr->next)
      script->interest |= tr->interest;

#if BYTE_COUNT
    fprintf(stderr,"Script [%d]: byte count: %d\n", virt, bc);
#endif

    return script;
}


byte parse_script_type(char *str)
{
    byte type = 0;
    char *p;
    
    if(!str || !*str)
	return 0;
    
    for (p = str; *p; p++)
	*p = LOWER(*p);
    
    if(strstr(str, "mob"))
	type |= SCRIPT_MOB;
    if(strstr(str, "obj"))
	type |= SCRIPT_OBJ;
    if(strstr(str, "wld") || strstr(str, "world"))
	type |= SCRIPT_WLD;
    
    return type;
}


struct trigger_data *parse_trigger(FILE *script_f, char *buf, long *bc)
{
    struct trigger_data *trg;
    struct cmdlist_element *cl, **cl_end;
    char str[256], *arg;
    int i;
    
    arg = one_argument(buf, str);
    for (i = 0; *trig_types[i].name != '\n'; i++)
	if (!str_cmp(str, trig_types[i].name))
	    break;
    
    if (*trig_types[i].name == '\n')
	return NULL;

    CREATE(trg, struct trigger_data, 1);
    trg->interest = 1 << i;
    
    *bc += sizeof(struct trigger_data);

    if (trig_types[i].narg)
    {
	arg = one_argument(arg, str);
	trg->narg = str ? atoi(arg) : 0;
    }
    
    arg = skip_spaces(arg);
    strtok(arg, "\n\r");
    if (trig_types[i].sarg && arg && *arg)
    {
        trg->sarg = ss_make(arg);
	*bc += ss_length(trg->sarg);
    }
    
    cl_end = &trg->cmdlist;
    
    while (!feof(script_f))
    {
	if (fgets(str, MAX_INPUT_LENGTH - 1, script_f) == NULL)
	    break;
	
	arg = skip_spaces(str);
	strtok(arg, "\n\r");
	if (!strn_cmp(arg, "end ", 4))
	{
	    arg = skip_spaces(arg + 4);
	    if (!strn_cmp(arg, trig_types[i].name, strlen(trig_types[i].name)))
		break;
	}

	CREATE(cl, struct cmdlist_element, 1);
	*bc += sizeof(struct cmdlist_element);
	cl->cmd = ss_make(str);
	*bc += ss_length(cl->cmd);
	*cl_end = cl;
	cl_end = &cl->next;
    }

    /* Convert command name to number for efficient lookups */
    if (i == occurCommand)
    {
	struct command_info *cmd;

	if ((cmd = lookup_command(TRIG_SARG(trg), 0)))
	    TRIG_NARG(trg) = cmd->index;
    }
    
    return trg;
}


/* returns the real number of the script with given virtual number */
int real_script(int virt)
{
    return (virt >= 0 && virt < top_of_scriptt && script_index[virt].name) ? virt : -1;
}


int virt_script(int real)
{
    return (real >= 0 && real < top_of_scriptt && script_index[real].name) ? real : -1;
}


script_data::script_data(void)
{
    name = 0;
    nr = -1;
    stype = 0;
    trig_list = 0;
    interest = 0;
}

script_data::script_data(script_data* script)
{
    struct trigger_data **last, *i, *j;

    if (script->name)
	name = ss_share(script->name);

    nr = script->nr;
    stype = script->stype;
    interest = script->interest;

    /* shouldn't copy a list of vars */
    
    last = &trig_list;
    for (i = script->trig_list; i; i = i->next)
    {
	CREATE(j, struct trigger_data, 1);
	j->interest = i->interest;
	j->cmdlist = i->cmdlist; // cmdlist is shared
	j->narg = i->narg;
	if (i->sarg)
	    j->sarg = ss_share(i->sarg);
	/* depth, wait_event, var_list remain at 0 */

	*last = j;
	last = &j->next;
    }
}

void free_var_list(struct trig_var_data *var_list)
{
    struct trig_var_data *vd, *vd_next;

    for (vd = var_list; vd; vd = vd_next)
    {
	vd_next = vd->next;

	FREE(vd->name);
	FREE(vd->value);
	FREE(vd);
    }
}


/* release memory allocated for an script struct */
script_data::~script_data(void)
{
    struct trigger_data *trg, *next_trg, *proto_trg = NULL;

    script_count--;

    ss_free(name);
    free_var_list(global_vars);

    if (this != script_index[nr].proto)
	proto_trg = trig_list;
	
    for (trg = trig_list; trg; trg = next_trg)
    {
	next_trg = trg->next;

	ss_free(trg->sarg);
	delete trg->wait_event;

	free_var_list(trg->var_list);

	/* free command list */
	if (!proto_trg || (trg->cmdlist != proto_trg->cmdlist))
	{
	    struct cmdlist_element *cl, *cl_next;
	    for (cl = trg->cmdlist; cl; cl = cl_next)
	    {
		cl_next = cl->next;

		ss_free(cl->cmd);
		FREE(cl);
	    }
	}

	if (proto_trg)
	    proto_trg = proto_trg->next; // proto_trg can't equal trg
	
	FREE(trg);
    }
}


int script_rnum_from_name(char *name)
{
    int i = 0, n, found = 0;

    if (!strstr(name, ".") && isdigit(*name))
	return real_script(atoi(name));

    else if ((n = get_number(&name)) > 0)
	while (i <= top_of_scriptt)
	{
	    if (script_index[i].name &&
		isname(name, ss_data(script_index[i].name)))
		if (++found == n)
		    return i;
	    
	    i++;
	}

    return -1;
}
