/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
************************************************************************* */

#include "system.h"

#include <cctype>

#include "structs.h"
#include "config.h"
#include "utils.h"
#include "utility.h"
#include "CAliases.h"
#include "db.h"
#include "util_str.h"
#include "comm.h"
#include "act.h"

CAliases::CAliases(void) {}

CAliases::~CAliases(void) {
    erase();
}

void CAliases::erase() {
    while(!mAliases.empty()) {
        iterator	it = mAliases.begin();

        mAliases.erase(it);
    }
}

void CAliases::Add(sstring_t& pattern, sstring_t& alias) {
    Delete(pattern);

    mAliases[pattern] = alias;
}

char* CAliases::Expand(const char* pattern, char* dest, int max) const {
    char		pat[MAX_INPUT_LENGTH];
    char*		arg = any_one_arg(pattern, pat);
    const_iterator	it = mAliases.find(pat);

    if(it != mAliases.end()) {
        snprintf(dest, max, "%s%s", (const char*) (*it).second, arg);
        return dest;
    } else
        return (char*) pattern;
}

const char* CAliases::Find(const char* pattern) const {
    const_iterator	it = mAliases.find(pattern);

    if(it != mAliases.end())
        return (*it).second;
    else
        return NULL;
}

void CAliases::Delete(sstring_t& pattern) {
    iterator it = mAliases.find(pattern);

    if(it != mAliases.end()) {
        mAliases.erase(it);
    }
}

bool CAliases::Aliased(const char* pattern) const {
    return mAliases.find(pattern) != mAliases.end();
}

void CAliases::List(char_data* ch) const {
    for(const_iterator it = mAliases.begin() ; it != mAliases.end() ; it++)
        print_ch(ch, "%s: %s\n\r", (const char*) (*it).first, (const char*) (*it).second);
}

int CAliases::Size() const {
    return mAliases.size();
}

bool CAliases::empty() const {
    return mAliases.empty();
}

bool CAliases::Read(FILE* fp) {
    byte	cnt;

    if(fread(&cnt, sizeof(byte), 1, fp) != 1)
        return true;

    for(byte i = 0 ; i < cnt ; ++i) {
        sstring_t	pattern;
        sstring_t	alias;
        if(getsstring(pattern, fp) || getsstring(alias, fp))
            return true;

        if(pattern && alias)
            Add(pattern, alias);
    }

    return false;
}

bool CAliases::Write(FILE* fp) const {
    byte	cnt = min((int)mAliases.size(),127);

    if(fwrite(&cnt, sizeof(byte), 1, fp) != 1)
        return true;

    for(const_iterator it = mAliases.begin() ; it != mAliases.end() &&cnt>0; it++, cnt--) {
        sstring_t temp1,temp2;
        temp1=(*it).first;
        temp2=(*it).second;  
        if(putsstring(temp1, fp) || putsstring(temp2, fp))
            return true;
    }

    return false;
}

void do_alias(COMMAND_ARGS) {
    char key[MAX_INPUT_LENGTH];

    argument = one_argument(argument, key);

    if(IS_AFFECTED(ch, AFF_CHARM)) /* prevent charmers from nasty aliasing */
        send_to_char("You can't seem to remember it.\n\r", ch);
    else {
        if(!*key) {				/* show alias-list */
            if(ch->aliases.empty())
                send_to_char("No Aliases\n\r", ch);
            else {
                send_to_char("Your aliases:\n\r", ch);
                ch->aliases.List(ch);
            }
        } else {
            const char* replace;

            while(isspace(*argument))
                argument++;

            if(*argument) {
                sstring_t temp1,temp2;
                temp1=key;
                temp2=argument;
                ch->aliases.Add(temp1, temp2);
                if (ch->aliases.Size()>127) {
                    send_to_char("You are over the alias save size limit!\n\r", ch);
                    send_to_char("Remove some aliases if you want them to save properly.\n\r", ch);
                }
            } else if(!ch->aliases.empty() && (replace = ch->aliases.Find(key)))
                print_ch(ch, "%s: %s\n\r", key, replace);
            else
                send_to_char("No such alias\n\r", ch);
        }
    }
}

void do_unalias(COMMAND_ARGS) {
    char key[MAX_INPUT_LENGTH];

    argument = one_argument(argument, key);

    if(!ch->aliases.empty() && ch->aliases.Aliased(key)) {
        sstring_t temp=key;
        ch->aliases.Delete(temp);
    } else
        send_to_char("That isn't aliased\n\r", ch);
}


