#ifndef __CAliases_h__
#define __CAliases_h__

/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/21 21:59:40 $
*  $Revision: 1.14 $
 */

#include "util_mem.h"
#include "sstring.h"
#include <map>

#include <cstdio>

class char_data;

class CAliases {
public:
    CAliases(void);
    ~CAliases(void);

    void Add(const char* pattern, const char* alias);
    char* Expand(const char* pattern, char* destination, int max) const;
    const char* Find(const char*) const;
    void Delete(const char* pattern);
    void erase();
    bool Aliased(const char* pattern) const;

    void List(char_data* ch) const;
    int Size() const;

    bool empty() const;


    bool Read(FILE* fp);

    class order {
    public:
        bool operator()(const sstring_t& a, const sstring_t& b) const {
            return a.compare(b) < 0;
        }
    };

    typedef map<sstring_t, sstring_t, order, collectable> alias_map;
    typedef alias_map::iterator				iterator;
    typedef alias_map::const_iterator			const_iterator;

private:
    alias_map						mAliases;
};


#endif /* __CAliases_h__ */
