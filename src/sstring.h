#ifndef __sstring_h
#define __sstring_h

/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/21 22:07:24 $
*  $Revision: 1.15 $
 */

#include <cstdio>
#include <list>
#include <string>

class sstring_t : public std::string
{
public:
    sstring_t(void) {}
    sstring_t(const char* src) : std::string(src) {}
    sstring_t(const sstring_t& src) : std::string(src) {}
    sstring_t(const std::string& src) : std::string(src) {}
    sstring_t(FILE* fp);

    sstring_t&	lower(void);
    sstring_t	lower(void) const;

    sstring_t&	capitalize(void);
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
