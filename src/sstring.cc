/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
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
    return rfind(str) == (size() - strlen(str));
}

bool sstring_t::ends_with(const string& str) const
{
    return rfind(str) == (size() - str.size());
}
