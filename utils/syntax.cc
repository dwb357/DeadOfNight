/*
 * Copr 1994. David W. Berry, All Rights Reserved
 */
#include "system.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#ifdef HAVE_GETOPT_H
#include <getopt.h>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "db.h"
#include "util_str.h"
#include "libdb.h"

void load_objects(void);
void load_mobiles(void);

void syntax(const char* progName)
{
    fprintf(stderr,
"syntax: %s [-d lib_dir] [-o obj_file] [-m mob_file] [-M] [-O] [-a]\n",
	    progName);
}

int main(int argc, char* argv[])
{
    int do_obj = 0;
    int do_mob = 0;
    int option;
    
    srand(time(0));
    
    while((option = getopt(argc, argv, "d:O:M:moa?")) != EOF)
    {
	switch(option)
	{
	case 'O':
	    do_obj = 1;
	    break;

	case 'M':
	    do_mob = 1;
	    break;

	case 'a':
	    do_mob = 1;
	    do_obj = 1;
	    break;

	default:
	    if(db_arg(option))
		continue;

	case '?':
	    syntax(argv[0]);
	    break;
	}
    }

    if(do_obj)
	load_objects();

    if(do_mob)
	load_mobiles();

    return 0;
}

void load_objects(void)
{
    struct obj_data* obj;
    
    db_boot_objects();

    for(size_t i = 1 ; i < obj_index.size() ; ++i)
    {
	obj = make_object(i, REAL);
	if(obj)
	    delete obj;
    }
}

void load_mobiles(void)
{
    struct char_data* mob;

    db_boot_mobiles();

    for(size_t i = 1 ; i < mob_index.size() ; ++i)
    {
	mob = make_mobile(i, REAL);
	if(mob)
	    delete mob;
    }
}
