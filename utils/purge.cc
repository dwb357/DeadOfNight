/*
 * Copr 1994. David W. Berry, All Rights Reserved
 */
#include "system.h"

#include <stdio.h>
#include <time.h>
#include <unistd.h>
#ifdef HAVE_GETOPT_H
#include <getopt.h>
#endif

#include "structs.h"
#include "config.h"
#include "db.h"
#include "utils.h"
#include "util_str.h"
#include "libdb.h"
#include "multiclass.h"

string script("purge.list");
string backup_dir;

FILE* sfp;

void PurgeDirectory(void);
int purge(struct char_data* ch);

#define NEWBIE_MAX_LEVEL	3
#define NEWBIE_MAX_AGE		14
#define HOUSED_MAX_AGE		120
#define MORTAL_MAX_AGE		30
#define IMMORTAL_MAX_AGE	90

void Usage(const char* name) __attribute__((noreturn));
void Usage(const char* name)
{
    fprintf(stderr,
	    "syntax: %s [-d <directory] [-b <backupdir>] [-s <script>]\n",
	    name);
    exit(1);
}

int main(int argc, char **argv)
{
    int opt;
    extern char* optarg;
    time_t now;
    struct tm* tm;
    
    while((opt = getopt(argc, argv, DBARGS "b:s:")) != EOF)
    {
	switch(opt)
	{
	case 's':
	    script = optarg;
	    break;

	case 'b':
	    backup_dir = optarg;
	    break;
	    
	default:
	    if(db_arg(opt))
		continue;

	case '?':
	    Usage(argv[0]);
	    break;
	}
    }

    db_init();
    
    if(backup_dir == "")
    {
	backup_dir = player_dir;
	backup_dir += "/back";
    }

    if(!(sfp = fopen(script.c_str(), "w")))
    {
	perror(script.c_str());
	exit(1);
    }
    
    fprintf(sfp, "find %s -type f -name \\*.bak -print | xargs rm -f\n",
	    player_dir.c_str());
    
    if(access(backup_dir.c_str(), W_OK))
	fprintf(sfp, "mkdir %s\n", backup_dir.c_str());

    PurgeDirectory();

    time(&now);
    tm = localtime(&now);
    
    fprintf(sfp, "tar czf purged/purged-%04d%02d%02d.tar.gz %s %s\n",
	    1900 + tm->tm_year, tm->tm_mon + 1, tm->tm_mday,
	    script.c_str(), backup_dir.c_str());
    fprintf(sfp, "rm -rf %s\n", backup_dir.c_str());
    fprintf(sfp, "mkdir %s\n", backup_dir.c_str());

    return 0;
}

void PurgeDirectory(void)
{
    PlayerDir*		dir;
    struct char_data*	ch;
    int			total, deleted;
    
    if(!(dir = db_open_players()))
	return;

    total = deleted = 0;
    
    while(0 != (ch = ReadPlayer(dir)))
    {
	total++;
	if(purge(ch))
	    deleted++;

	delete ch;
    }

    ClosePlayers(dir);

    fprintf(sfp, "# %d total players\n", total);
    fprintf(sfp, "# %d deleted players\n", deleted);
    fprintf(sfp, "# %d current players\n", total - deleted);
}

int purge(struct char_data *ch)
{
    int maxlevel, del, days, bound;
    const char* name = ch->name.data();
    
    if(IS_SET(ch->delete_flag, PROTECT))
	return 0;

    maxlevel = GetMaxLevel(ch);
    days = (time(0) - ch->logon) / SECS_PER_REAL_DAY;
    bound = ((maxlevel <= NEWBIE_MAX_LEVEL) ? NEWBIE_MAX_AGE :
	     (ch->trust <= 1) ? MORTAL_MAX_AGE : IMMORTAL_MAX_AGE);
    
    del = 0;
    
    if(IS_SET(ch->delete_flag, DELETE))
    {
	fprintf(sfp, "# %s: delete flag set\n", name);
	del = 1;
    }
    else if(IS_SET(ch->delete_flag, HOUSED))
    {
	if(days > HOUSED_MAX_AGE)
	{
	    fprintf(sfp, "# %s: housed: AGE %d\n", name, days);
	    del = 1;
	}
    }
    else if(days > bound)
    {
	fprintf(sfp, "# %s: MaxLevel: %d:  Age: %d\n",
	       name, maxlevel, days);
	del = 1;
    }

    if(del)
    {
	char* l = lower(name);
	char	src[256];

	snprintf(src, sizeof(src),
		 "%s/%c/%s.xml", player_dir.c_str(), *l, l);
	if(access(src, F_OK) != 0)
	    snprintf(src, sizeof(src),
		     "%s/%c/%s", player_dir.c_str(), *l, l);
	    
	fprintf(sfp, "mv %s %s\n", src, backup_dir.c_str());
    }

    return del;
}
