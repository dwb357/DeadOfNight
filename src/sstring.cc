/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2003/02/25 06:34:13 $
*  $Revision: 1.28 $
 */

#include "system.h"

#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "util_str.h"
#include "util_mem.h"
#include "utils.h"
#include "utility.h"
#include <list>
#include <algorithm>
#include <ctype.h>

#include "XMLTranscode.h"

sstring_t gEmptyString;

sstring_t::sstring_t(FILE* fp)
{
    fread(fp);
}

sstring_t::sstring_t(const XMLCh* strX)
{
    XMLTranscode	str(strX);
    assign(str);
}


sstring_t& sstring_t::operator=(const char* src)
{
    string::operator=(src ? src : "");
    return *this;
}

sstring_t& sstring_t::operator=(const sstring_t& src)
{
    string::operator=(src);
    return *this;
}

sstring_t& sstring_t::operator=(const XMLCh* src)
{
    if(NULL != src && XMLString::stringLen(src))
    {
	XMLTranscode	str(src);
	string::operator=(str.c_str());
    }
    else
	assign("");

    return *this;
}

sstring_t& sstring_t::operator=(const string& src)
{
    string::operator=(src);
    return *this;
}

void sstring_t::fread(FILE* fp)
{
    assign("");

    char	buf[2048];

    while(fgets(buf, sizeof(buf) - 5, fp) != 0)
    {
	int len = strlen(buf);

	while(len-- > 0 && strchr("\n\r", buf[len]))
	    ;

	if(buf[len] == '~')
	{
	    if(len > 0)
	    {
		buf[len] = 0;
		append(buf);
	    }
	    break;
	}

	buf[++len] = '\n';
	buf[++len] = '\r';
	buf[++len] = 0;

	append(buf);
    }
}

sstring_t& sstring_t::make_lower(void)
{
    char	temp[size() + 1];

    strncpy(temp, c_str(), sizeof(temp));
    lcase(temp);
    assign(temp);

    return *this;
}

sstring_t& sstring_t::make_capitalize(void)
{
    if(size() > 0)
	replace(0, 1, 1, toupper(at(0)));

    return *this;
}

sstring_t sstring_t::lower(void) const
{
    char	temp[size() + 1];

    strncpy(temp, c_str(), sizeof(temp));
    lcase(temp);

    return sstring_t(temp);
}

sstring_t sstring_t::capitalize(void) const
{
    return sstring_t(*this).make_capitalize();
}

bool sstring_t::ends_with(const char *str) const
{
    sstring_t::size_type sizetmp = size();
    unsigned long sizetmp2 = strlen(str);
    if (sizetmp>=sizetmp2)
        return rfind(str) == (sizetmp - sizetmp2);
    else
        return false;
}

bool sstring_t::ends_with(const string& str) const
{
    sstring_t::size_type sizetmp = size();
    sstring_t::size_type sizetmp2 = str.size();
    if (sizetmp>=sizetmp2)
        return rfind(str) == (sizetmp - sizetmp2);
    else
        return false;
}
