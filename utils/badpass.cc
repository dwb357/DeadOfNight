#include "system.h"

#include <stdio.h>
#include <time.h>

#ifdef HAVE_GETOPT_H
#include <getopt.h>
#endif

#include "structs.h"
#include "config.h"

#include "db.h"
#include "security.h"
#include "libdb.h"

#include <gdbm.h>
#include "gdbm_helper.h"

void DoUsage(int argc, char** argv)
{
    fprintf(stderr,
	    "usage: %s [-l <libdir>] [-f <file>] [-c] <site> ...\n",
	    argv[0]);
    exit(1);
}

int ClearAttempts(char* filename, char** sites);
int ListAttempts(char* filename, char** sites);

int main(int argc, char** argv)
{
    int opt;
    extern int optind;
    extern char* optarg;

    bool	clear = false;
    char*	filename = 0;

    while((opt = getopt(argc, argv, DBARGS "f:c")) != EOF)
    {
	switch(opt)
	{
	case 'f':
	    filename = optarg;
	    break;

	case 'c':
	    clear = true;
	    break;

	default:
	    if(db_arg(opt))
		continue;
	    // fall through

	case '?':
	    DoUsage(argc, argv);
	    break;
	}
    }

    db_init();

    db_path(&filename, lib_dir, BAD_PASSWORDS);

    if(clear)
	return ClearAttempts(filename, argv + optind);
    else
	return ListAttempts(filename, argv + optind);
}

int ClearAttempts(char* filename, char** sites)
{
    if(0 == sites[0])
    {
	fprintf(stderr, "You must specify the sites to clear.\n");
	return -1;
    }

    GDBM_FILE	file = gdbm_open(filename,
				 2048,
				 GDBM_WRITER,
				 0666,
				 0);
    if(0 == file)
    {
	fprintf(stderr, "%s: %s", filename, gdbm_strerror(gdbm_errno));
	return -1;
    }

    while(0 != *sites)
    {
	GDBM_Datum	key(*sites);

	if(gdbm_delete(file, key) == -1)
	    fprintf(stderr, "%s: %s", *sites, gdbm_strerror(gdbm_errno));

	sites++;
    }

    // release the file
    gdbm_close(file);

    return 0;
}

int ListAttempts(char* filename, char** sites)
{
    GDBM_FILE	file = gdbm_open(filename,
				 2048,
				 GDBM_READER,
				 0666,
				 0);
    if(0 == file)
    {
	fprintf(stderr, "%s: %s", filename, gdbm_strerror(gdbm_errno));
	return -1;
    }

    if(0 == sites[0])
    {
	GDBM_Datum	key;

	for(key = gdbm_firstkey(file) ;
	    0 != key.dptr ; 
	    key = gdbm_nextkey(file, key))
	{
	    GDBM_Datum	count(gdbm_fetch(file, key));

	    printf("%5d: %.*s\n", (int) count, key.dsize, key.dptr);
	}
    }
    else
    {
	while(0 != *sites)
	{
	    GDBM_Datum	key(*sites);
	    GDBM_Datum	count(gdbm_fetch(file, key));

	    if(0 == count)
		printf("None:  %s\n", *sites);
	    else
		printf("%5d: %s\n", (int) count, *sites);
	    
	    sites++;
	}
    }

    // release the file
    gdbm_close(file);

    return 0;
}
