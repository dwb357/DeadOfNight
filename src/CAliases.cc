/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2003/02/25 06:34:09 $
*  $Revision: 1.17 $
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
#include "fileutil.h"

#include <xercesc/dom/DOM.hpp>
#include <xercesc/util/XMLUniDefs.hpp>
#include "XMLTranscode.h"
#include "XMLUtils.h"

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

void CAliases::Add(const char* pattern, const char* alias) {
    Delete(pattern);

    mAliases[pattern] = alias;
}

char* CAliases::Expand(const char* pattern, char* dest, int max) const {
    char		pat[MAX_INPUT_LENGTH];
    char*		arg = any_one_arg(pattern, pat);
    const_iterator	it = mAliases.find(pat);

    if(it != mAliases.end()) {
        snprintf(dest, max, "%s%s", (*it).second.c_str(), arg);
        return dest;
    } else
        return const_cast<char*>(pattern);
}

const char* CAliases::Find(const char* pattern) const {
    const_iterator	it = mAliases.find(pattern);

    if(it != mAliases.end())
        return (*it).second;
    else
        return NULL;
}

void CAliases::Delete(const char* pattern) {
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
        print_ch(ch, "%s: %s\n\r", (*it).first.c_str(), (*it).second.c_str());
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

static XMLCh	gLF[] = { chLF, chNull };
static XMLCh	aliasesEltName[] = {
    chLatin_a,
    chLatin_l,
    chLatin_i,
    chLatin_a,
    chLatin_s,
    chLatin_e,
    chLatin_s,
    chNull
};

CAliases& CAliases::operator=(DOMElement* element)
{
    erase();

    for(DOMNode* c = element->getFirstChild() ; c ; c = c->getNextSibling())
    {
	sstring_t	name(c->getNodeName());
	DOMElement*	e = dynamic_cast<DOMElement*>(c);

	if(name == "alias")
	{
	    sstring_t	key;
	    sstring_t	alias;

	    setFromAttribute(key, e, "key");
	    setFromElement(alias, e);

	    mAliases[key] = alias;
	}

    }

    return *this;
}

DOMElement* CAliases::buildDOM(DOMDocument* doc)
{
    DOMElement*		elt = doc->createElement(aliasesEltName);

    elt->appendChild(doc->createTextNode(gLF));
    for(const_iterator it = mAliases.begin() ; it != mAliases.end() ; ++it)
    {
	DOMElement*	a = addTextElement(doc, elt, "alias", (*it).second);
	setAttribute(doc, a, "key", (*it).first);
    }

    return elt;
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
                ch->aliases.Add(key, argument);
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
        ch->aliases.Delete(key);
    } else
        send_to_char("That isn't aliased\n\r", ch);
}


