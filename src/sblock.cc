/*
*  $Author: dwb $
*  $Date: 1997/09/30 01:34:04 $
*  $Revision: 1.8 $
*/

#include "config.h"

#include <stdarg.h>

#include "structs.h"
#include "modify.h"
#include "util_mem.h"
#include "sblock.h"

string_block::string_block(void)
{
    data = 0;
    empty();
}

string_block::~string_block(void)
{
    if(data)
    {
	FREE(data);
	data = NULL;
    }
}

void string_block::empty(void)
{
    if(data)
	FREE(data);

    size = 1024;
    CREATE(data, char, size);
    *data = '\0';
    cur = 0;
}

void string_block::append(const char *str)
{
    int	len, slen;

    slen = strlen(str);
    len = cur + slen + 1;

    if (len > size)
    {
	if (len > (size += 1024))
	    size = (len + 1023) & 1023;
	RECREATE(data, char, size);
    }

    strcpy(data + cur, str);
    cur += slen;
}

void string_block::page_string(char_data *ch)
{
    ::page_string(ch->desc, data, 1);
}

static	char	print_buffer[MAX_STRING_LENGTH];

int string_block::printf(const char* fmt, ...)
{
    va_list	args;
    int		len;
    
    va_start(args, fmt);
    len = vsnprintf(print_buffer, sizeof(print_buffer), fmt, args);
    va_end(args);
    
    append(print_buffer);

    return len;
}

int string_block::is_empty(void)
{
    return !cur;
}

void string_block::truncate(const char* chars)
{
    while(!is_empty() && strchr(chars, data[cur]))
	cur--;
}

sstring_t* string_block::make_string(void)
{
    return ss_make(data);
}
