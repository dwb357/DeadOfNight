/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:09 $
*  $Revision: 1.6 $
 */
#ifndef __CAliases_h__
#define __CAliases_h__

#include "util_mem.h"
#include <map>

#include <stdio.h>

struct char_data;

class CAliases
{
public:
    CAliases(void);
    ~CAliases(void);

    void Add(const char* pattern, const char* alias);
    char* Expand(const char* pattern, char* destination, int max) const;
    const char* Find(const char* pattern) const;
    void Delete(const char* pattern);
    bool Aliased(const char* pattern) const;

    void List(char_data* ch) const;

    bool Read(FILE* fp);
    bool Write(FILE* fp) const;

    class order
    {
    public:
	bool operator()(const char* a, const char* b) const {
	    return strcmp(a, b) < 0;
	}
    };

    typedef map<const char*, const char*, order, collectable>	alias_map;
    typedef alias_map::iterator				iterator;
    typedef alias_map::const_iterator			const_iterator;

private:
    alias_map						mAliases;
};


#endif /* __CAliases_h__ */
