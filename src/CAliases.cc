#include "config.h"

#include "structs.h"
#include "utility.h"
#include "CAliases.h"
#include "db.h"
#include "util_str.h"
#include "comm.h"

CAliases::CAliases(void)
{
}

CAliases::~CAliases(void)
{
    while(!mAliases.empty())
    {
	iterator	it = mAliases.begin();

	debug_free((void*) (*it).first);
	debug_free((void*) (*it).second);
	mAliases.erase(it);
    }
}

void CAliases::Add(const char* pattern, const char* alias)
{
    Delete(pattern);

    mAliases[pattern] = alias;
}

char* CAliases::Expand(const char* pattern, char* dest, int max)
{
    char	pat[MAX_INPUT_LENGTH];
    char*	arg = one_argument(pattern, pat);
    iterator	it = mAliases.find(pat);

    if(it != mAliases.end())
    {
	strncpy(dest, (*it).second, max);
	strncat(dest, arg, max);

	return dest;
    }
    else
	return (char*) pattern;
}

void CAliases::Delete(const char* pattern)
{
    iterator it = mAliases.find(pattern);

    if(it != mAliases.end())
    {
	debug_free((void*) (*it).first);
	debug_free((void*) (*it).second);
	mAliases.erase(it);
    }
}

bool CAliases::Aliased(const char* pattern)
{
    return mAliases.find(pattern) != mAliases.end();
}

void CAliases::List(char_data* ch)
{
    for(iterator it = mAliases.begin() ; it != mAliases.end() ; it++)
	print_ch(ch, "%s: %s\n\r", (*it).first, (*it).second);
}

bool CAliases::Read(FILE* fp)
{
    byte	cnt;
    char*	pattern;
    char*	alias;

    if(fread(&cnt, sizeof(byte), 1, fp) != 1)
	return true;

    for(byte i = 0 ; i < cnt ; ++i)
    {
	if(getstring(&pattern, fp) || getstring(&alias, fp))
	    return true;

	Add(pattern, alias);
    }

    return false;
}

bool CAliases::Write(FILE* fp)
{
    byte	cnt = mAliases.size();

    if(fwrite(&cnt, sizeof(byte), 1, fp) != 1)
	return true;

    for(iterator it = mAliases.begin() ; it != mAliases.end() ; it++)
	if(putstring((*it).first, fp) || putstring((*it).second, fp))
	    return true;

    return false;
}

void do_alias(struct char_data *ch, char *argument, int cmd)
{
    char key[MAX_INPUT_LENGTH];

    argument = one_argument(argument, key);

    if(!*key)
    {				/* show alias-list */
	if(!ch->aliases)
	    send_to_char("No Aliases\n\r", ch);
	else
	{
	    send_to_char("Your aliases:\n\r", ch);
	    ch->aliases->List(ch);
	}
    }
    else 
    {
	if(!ch->aliases)
	    ch->aliases = new CAliases;
	
	while(isspace(*argument))
	    argument++;

	ch->aliases->Add(str_dup(key), str_dup(argument));
    }
}

void do_unalias(struct char_data *ch, char *argument, int cmd)
{
    char key[MAX_INPUT_LENGTH];

    argument = one_argument(argument, key);

    if(ch->aliases && ch->aliases->Aliased(key))
	ch->aliases->Delete(key);
    else
	send_to_char("That isn't aliased\n\r", ch);
}


