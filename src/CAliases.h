#ifndef __CAliases_h__
#define __CAliases_h__

#include "util_mem.h"
#define Allocator debug_allocator
#include <map>

#include <stdio.h>

struct char_data;

class CAliases
{
public:
    CAliases(void);
    ~CAliases(void);

    void Add(const char* pattern, const char* alias);
    char* Expand(const char* pattern, char* destination, int max);
    void Delete(const char* pattern);
    bool Aliased(const char* pattern);

    void List(char_data* ch);

    bool Read(FILE* fp);
    bool Write(FILE* fp);

    class order
    {
    public:
	bool operator()(const char* a, const char* b) const {
	    return strcmp(a, b) < 0;
	}
    };

    typedef map<const char*, const char*, order>::iterator	iterator;

private:
    map<const char*, const char*, order>	mAliases;
};


#endif __CAliases_h__
