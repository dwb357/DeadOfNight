#ifndef __CAliases_h__
#define __CAliases_h__

/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:15 $
*  $Revision: 1.11.4.1 $
 */

#include "util_mem.h"
#include <map>

#include <cstdio>

class char_data;

class CAliases {
public:
    CAliases(void);
    ~CAliases(void);

    void Add(const char* pattern, const char* alias);
    char* Expand(const char* pattern, char* destination, int max) const;
    const char* Find(const char* pattern) const;
    void Delete(const char* pattern);
    bool Aliased(const char* pattern) const;

    void List(char_data* ch) const;
    int Size() const;

    bool Read(FILE* fp);
    bool Write(FILE* fp) const;

    class order {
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
