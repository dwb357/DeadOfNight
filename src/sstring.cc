/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/10/12 09:32:52 $
*  $Revision: 1.17 $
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

sstring_t gEmptyString;

sstring_t::sstring_t(FILE* fp)
{
    fread(fp);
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

void sstring_t::lcase() 
{
    char	temp[size() + 1];

    strcpy(temp, c_str());
    std::lcase(temp);
    assign(temp);
}
