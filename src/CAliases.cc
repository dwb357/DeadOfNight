/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/06/12 09:17:03 $
*  $Revision: 1.6 $
************************************************************************* */

#include "config.h"

#include "structs.h"
#include "utils.h"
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

char* CAliases::Expand(const char* pattern, char* dest, int max) const
{
    char		pat[MAX_INPUT_LENGTH];
    char*		arg = one_argument(pattern, pat);
    const_iterator	it = mAliases.find(pat);

    if(it != mAliases.end())
    {
	snprintf(dest, max, "%s%s", (*it).second, arg);
	return dest;
    }
    else
	return (char*) pattern;
}

const char* CAliases::Find(const char* pattern) const
{
    const_iterator	it = mAliases.find(pattern);

    if(it != mAliases.end())
	return (*it).second;
    else
	return NULL;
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

bool CAliases::Aliased(const char* pattern) const
{
    return mAliases.find(pattern) != mAliases.end();
}

void CAliases::List(char_data* ch) const
{
    for(const_iterator it = mAliases.begin() ; it != mAliases.end() ; it++)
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

	if(pattern && *pattern && alias && *alias)
	    Add(pattern, alias);
    }

    return false;
}

bool CAliases::Write(FILE* fp) const
{
    byte	cnt = mAliases.size();

    if(fwrite(&cnt, sizeof(byte), 1, fp) != 1)
	return true;

    for(const_iterator it = mAliases.begin() ; it != mAliases.end() ; it++)
	if(putstring((*it).first, fp) || putstring((*it).second, fp))
	    return true;

    return false;
}

void do_alias(struct char_data *ch, char *argument, int cmd)
{
    char key[MAX_INPUT_LENGTH];

    argument = one_argument(argument, key);

    if(IS_AFFECTED(ch, AFF_CHARM)) /* prevent charmers from nasty aliasing */
        send_to_char("You can't seem to remember it.\n\r", ch);
    else {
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
	  const char* replace;

	  while(isspace(*argument))
	      argument++;

	  if(*argument)
	  {
	      if(!ch->aliases)
		  ch->aliases = new CAliases;
	
	      ch->aliases->Add(str_dup(key), str_dup(argument));
	  }
	  else if(ch->aliases && (replace = ch->aliases->Find(key)))
	      print_ch(ch, "%s: %s\n\r", key, replace);
	  else
	      send_to_char("No such alias\n\r", ch);
      }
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


