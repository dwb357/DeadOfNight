#ifndef __sstring_h
#define __sstring_h

/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/23 06:35:41 $
*  $Revision: 1.17 $
 */

#include "system.h"

#include <cstdio>
#include <list>
#include <string>

class sstring_t : public string
{
public:
    sstring_t(void) {}
    sstring_t(const char* src) : string(src) {}
    sstring_t(const sstring_t& src) : string(src) {}
    sstring_t(const string& src) : string(src) {}
    sstring_t(FILE* fp);

    sstring_t&	make_lower(void);
    sstring_t	lower(void) const;

    sstring_t&	make_capitalize(void);
    sstring_t	capitalize(void) const;

    operator const char*(void) const {
	return c_str();
    }

    operator bool(void) const {
	return 0 != size();
    }

    bool operator!(void) const {
	return 0 == size();
    }

    void	fread(FILE* fp);
};

extern sstring_t gEmptyString;

#endif
