/*
 * Copr 1994. David W. Berry, All Rights Reserved
 */
#include "system.h"

#include <stdio.h>
#include <time.h>
#ifdef HAVE_GETOPT_H
#include <getopt.h>
#endif
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#include <stdlib.h>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "multiclass.h"
#include "utils.h"
#include "libdb.h"

#define GET_SEX_TEXT(s)            \
	(s == SEX_NEUTRAL ? 'N' :  \
	(s == SEX_MALE ? 'M' :     \
	(s == SEX_FEMALE ? 'F' : 'U')))

#define GET_RACE_TEXT(r)\
        (r == 0 ? 'U' : \
	(r == 1 ? 'E' : \
	(r == 2 ? 'D' : \
	(r == 3 ? 'B' : \
	(r == 4 ? 'G' : \
	(r == 5 ? 'L' : \
	(r == 6 ? 'e' : \
	(r == 7 ? 'o' : \
	(r == 51 ? 'V' : '?')))))))))

#define IS_SET(flag,bit)  ((flag) & (bit))

#define	DoClasses	0x0001
#define	DoLevels	0x0002
#define DoAge		0x0004
#define DoFlags		0x0008
#define DoHostname	0x0010
#define DoRaceSex	0x0020
#define	DoVersion	0x0040
#define DoPlayTime	0x0080
#define DoExperience	0x0100
#define DoMultis	0x0200
#define DoGuild		0x0400
#define DoBuilders	0x0800
#define	DefaultFlags	(DoClasses|DoLevels|DoAge|DoFlags|DoRaceSex)

int flags = 0;
int ClassMask = -1;

void ListPlayer(char* name);
void ListDirectory(void);
void show(char_data* ch);

void Usage(const char* name) __attribute__((noreturn));
void Usage(const char* name)
{
    fprintf(stderr,
	    "usage: %s [-d <directory] [-fclaxhrvepm] [<player>|<file>]\n"
	    "	-f	args are files, not player names\n"
	    "	-c	display classes\n"
	    "	-l	display levels\n"
	    "	-a	display age\n"
	    "	-x	display extra flags (delete, protect)\n"
	    "	-h	display hostname\n"
	    "	-r	display race and sex\n"
	    "	-v	display file version\n"
	    "	-e	display experience\n"
	    "	-p	display playing time\n"
	    "   -g      display guild and level\n"
	    "	-C <CM>	display only chars matching CM\n" 
	    "	-m	display multi-classed chars only\n"
	    "	-b	display builders only\n"
	    "	default flags are -claxr\n",
	    name);
    exit(1);
}

int main(int argc, char **argv)
{
    int opt;
    extern int optind;
    extern char* optarg;
    
    while((opt = getopt(argc, argv, DBARGS "claxhrvepmC:gb")) != EOF)
    {
	switch(opt)
	{
	case 'c':	flags |= DoClasses;		break;
	case 'l':	flags |= DoLevels;		break;
	case 'a':	flags |= DoAge;			break;
	case 'x':	flags |= DoFlags;		break;
	case 'h':	flags |= DoHostname;		break;
	case 'r':	flags |= DoRaceSex;		break;
	case 'v':	flags |= DoVersion;		break;
	case 'e':	flags |= DoExperience;		break;
	case 'p':	flags |= DoPlayTime;		break;
	case 'm':	flags |= DoMultis;		break;
	case 'g':	flags |= DoGuild;		break;
	case 'b':	flags |= DoBuilders;		break;
	case 'C':	ClassMask = atoi(optarg);	break;
	    
	default:
	    if(db_arg(opt))
		continue;

	case '?':
	    Usage(argv[0]);
	    break;
	}
    }

    if(!flags)
	flags = DefaultFlags;
    
    if(optind < argc)
	while(optind < argc)
	    ListPlayer(argv[optind++]);
    else
	ListDirectory();

    return 0;
}

void ListPlayer(char* name)
{
    char_data* ch;
    
    if(!(ch = db_load_player(name)))
    {
	fprintf(stderr, "Error reading %s\n", name);
	return;
    }

    show(ch);

    delete ch;
}

void ListDirectory(void)
{
    PlayerDir*		dir;
    char_data*	ch;

    if(!(dir = db_open_players()))
	return;

    while(0 != (ch = ReadPlayer(dir)))
    {
	show(ch);

	delete ch;
    }

    ClosePlayers(dir);
}

void show(char_data *ch)
{
    char class_text[MAX_LEVEL_IND + 2];
    int days;
    long played;

    played = 0;

    if(!(ch->clss & ClassMask))
	return;
    
    if((flags & DoMultis) && (HowManyClasses(ch) == 1))
	return;
    
    if((flags & DoBuilders) && (!IS_SET(ch->flags, PLR_BUILDER)))
	return;

    if(flags & DoVersion)
	printf("(%2d) ", ch->file_version);
    
    printf("%-15s ", ch->name.data());

    if(flags & DoLevels)
    {
	if(flags & DoMultis)
	    printf("%d", HowManyClasses(ch));
	printf("<%3d %3d %3d %3d %3d %3d %3d %3d %3d> ",
	       ch->level[0], ch->level[1],
	       ch->level[2], ch->level[3],
	       ch->level[4], ch->level[5],
	       ch->level[6], ch->level[7],
	       ch->level[8]);
    }
    
    if(flags & (DoRaceSex|DoClasses))
	printf("[");

    if(flags & DoRaceSex)
	printf("%c%c", GET_SEX_TEXT(ch->sex),
	       GET_RACE_TEXT(ch->race));

    if(flags & DoClasses)
    {
	if (IS_SET(ch->clss, CLASS_MAGIC_USER))
	    class_text[0] = 'M';
	else
	    class_text[0] = ' ';

	if (IS_SET(ch->clss, CLASS_CLERIC))
	    class_text[1] = 'C';
	else
	    class_text[1] = ' ';

	if (IS_SET(ch->clss, CLASS_WARRIOR))
	    class_text[2] = 'W';
	else
	    class_text[2] = ' ';

	if (IS_SET(ch->clss, CLASS_THIEF))
	    class_text[3] = 'T';
	else
	    class_text[3] = ' ';

	if (IS_SET(ch->clss, CLASS_PALADIN))
	    class_text[4] = 'P';
	else
	    class_text[4] = ' ';

	if (IS_SET(ch->clss, CLASS_DRUID))
	    class_text[5] = 'D';
	else
	    class_text[5] = ' ';

	if (IS_SET(ch->clss, CLASS_PSI))
	    class_text[6] = 'S';
	else
	    class_text[6] = ' ';

	if (IS_SET(ch->clss, CLASS_RANGER))
	    class_text[7] = 'R';
	else
	    class_text[7] = ' ';

	if (IS_SET(ch->clss, CLASS_SHIFTER))
	    class_text[8] = 'H';
	else
	    class_text[8] = ' ';

	if(IS_SET(ch->clss, CLASS_BARD))
	    class_text[9] = 'B';
	else
	    class_text[9] = ' ';

	printf("%.*s", MAX_LEVEL_IND, class_text);
    }

    if(flags & (DoRaceSex|DoClasses))
	printf("] ");

    if(flags & DoAge)
    {
	days = (time(0)-ch->logon)/SECS_PER_REAL_DAY;

	if (days > 30)
	    printf("[%3d]*", days);
	else if (days >= 1)
	    printf("[%3d] ", days);
	else
	    printf("[---] ");
    }

    if(flags & DoFlags)
    {
	if IS_SET(ch->delete_flag, 1)
	    printf("D");
	else
	    printf(" ");
	if IS_SET(ch->delete_flag, 2)
	    printf("P");
	else
	    printf(" ");
	if IS_SET(ch->delete_flag, 4)
	    printf("H");
	else
	    printf(" ");
    }

    if(flags & DoHostname)
	printf("%s",
	       ch->hostname ? ch->hostname.data() : "**UNKNOWN**");

    if(flags & DoExperience)
	printf(" %9ld", ch->exp);

    if(flags & DoPlayTime)
	printf(" %3ld days", ch->played / SECS_PER_REAL_DAY);

    if(flags & DoGuild)
	printf(" %2d %d", ch->guild, ch->guild_level);

    printf("\n");
}
