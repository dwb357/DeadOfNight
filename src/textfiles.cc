/*************************************************************************
*  Copyright (C) 1998-1999 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/19 07:49:18 $
*  $Revision: 1.10 $
 ************************************************************************* */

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
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif

#include "structs.h"
#include "config.h"
#include "textfiles.h"
#include "utils.h"
#include "utility.h"
#include "util_mem.h"
#include "comm.h"
#include "util_str.h"
#include "act.h"

string_block policy;
string_block credits;
string_block news;
string_block help;
string_block info;
string_block greeting;

string_block motd;
time_t motd_time;

string_block imotd;
time_t imotd_time;

FILE     *help_fl;		/* file for help texts (HELP <kwd>)*/
struct help_index_element *help_index = 0;
int top_of_helpt;		/* top of help index table         */

void boot_text_files(void) {
    news.load(NEWS_FILE);
    policy.load(POLICY_FILE);
    credits.load(CREDITS_FILE);
    motd.load(MOTD_FILE);
    motd_time = file_mtime(MOTD_FILE);
    imotd.load(IMOTD_FILE);
    imotd_time = file_mtime(IMOTD_FILE);
    help.load(HELP_PAGE_FILE);
    info.load(INFO_FILE);
    greeting.load(GREETING);
}

void kill_text_files(void) {
    news.empty();
    policy.empty();
    credits.empty();
    motd.empty();
    imotd.empty();
    help.empty();
    info.empty();
    greeting.empty();
}

int help_compare(const void* a, const void* b) {
    return strcasecmp(((struct help_index_element*) a)->keyword,
                      ((struct help_index_element*) b)->keyword);
}

void build_help_index(void) {
    struct help_index_element *list = 0;
    char buf[81], tmp[81];
    const char *scan;
    long pos;
    int nr = 0, max = 0;

    if(!(help_fl = fopen(HELP_KWRD_FILE, "r"))) {
        log("  Could not open help file.");
        return;
    }

    for (;;) {
        pos = ftell(help_fl);
        fgets(buf, 81, help_fl);
        *(buf + strlen(buf) - 1) = '\0';
        scan = buf;
        for (;;) {
            /* extract the keywords */
            scan = get_quoted(scan, tmp);

            if (!*tmp)
                break;

            if(nr >= max) {
                max += 16;
                if (!list) {
                    CREATE(list, struct help_index_element, max);
                } else  {
                    RECREATE(list, struct help_index_element, max);
                }
            }

            list[nr].pos = pos;
            list[nr].keyword = str_dup(tmp);

            nr++;
        }
        /* skip the text */
        do
            fgets(buf, 81, help_fl);
        while (*buf != '#');
        if ((*(buf + 1) == '~') || feof(help_fl))
            break;
    }

    /* we might as well sort the stuff */
    qsort(list, nr, sizeof(*list), help_compare);

    help_index = list;
    top_of_helpt = nr - 1;
}

void delete_help_index(void) {
    int i;

    for(i = 0 ; i <= top_of_helpt ; ++i)
        if(help_index[i].keyword)
            FREE(help_index[i].keyword);
    FREE(help_index);

    help_index = 0;
    top_of_helpt = 0;

    fclose(help_fl);
    help_fl = 0;
}

void do_policy(COMMAND_ARGS) {
    policy.page_string(ch);
}

void do_credits(COMMAND_ARGS) {
    credits.page_string(ch);
}

void do_news(COMMAND_ARGS) {
    news.page_string(ch);
}

void do_info(COMMAND_ARGS) {
    info.page_string(ch);
}

void do_wizlist(COMMAND_ARGS) {
    wizlist.page_string(ch);
}

void do_read_motd(COMMAND_ARGS) {
    motd.page_string(ch);
    ch->motd = motd_time;
}

void do_imotd(COMMAND_ARGS) {
    imotd.page_string(ch);
    ch->imotd = imotd_time;
}

static int start_match(const void* pa, const void* pb) {
    const char* a = (const char*) pa;
    const help_index_element* el = (const help_index_element*) pb;

    static const char* key = 0;
    static int len;

    if(!key || key != a) {
        if(a)
            len = strlen(a);
        key = a;
    }

    if(!a)
        return 0;

    return strncasecmp(a, el->keyword, len);
}

static int exact_match(const void* pa, const void* pb) {
    const char* a = (const char*) pa;
    const help_index_element* el = (const help_index_element*) pb;

    return strcasecmp(a, el->keyword);
}

void do_help(COMMAND_ARGS) {
    char buf[MAX_STRING_LENGTH];
    help_index_element* it;

    if (!ch->desc)
        return;

    if (!help_index) {
        send_to_char("The help table is currently not available.", ch);
        return;
    }

    for(;isspace(*argument); argument++)
        ;

    if (!*argument)
        argument = "help";

    start_match(0, 0);

    if((it = (help_index_element*) bsearch(argument, help_index,
                                           top_of_helpt + 1,
                                           sizeof(*help_index),
                                           exact_match)) == 0)
        it = (help_index_element*) bsearch(argument, help_index,
                                           top_of_helpt + 1,
                                           sizeof(*help_index),
                                           start_match);

    if(it) {
        string_block sb;

        fseek(help_fl, it->pos, 0);
        for (;;) {
            fgets(buf, 80, help_fl);
            if (*buf == '#')
                break;
            sb.append(buf);
            sb.append("\r");
        }
        sb.page_string(ch);
    } else {
        send_to_char("There is no help on that topic.\n\r",ch);
    }
}

void do_helptopics(COMMAND_ARGS) {
    int 	i;
    string_block sb;

    if (IS_NPC(ch) && !IS_SET(ch->mob_act, ACT_POLYSELF) )
        return;

    sb.append("The following help topics are available to you:\n\r\n\r");

    for (i = 0; i<top_of_helpt; i++)
        sb.printf("%-25s%s", help_index[i].keyword,
                  (i%3) == 2 ? "\n\r" : "");

    sb.printf("\n\rTotal number of help topics on system: %d\n\r", i);

    sb.page_string(ch);
}

