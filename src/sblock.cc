/*
*  $Author: dwb $
*  $Date: 1998/01/28 01:00:17 $
*  $Revision: 1.10 $
*/

#include "config.h"

#include <stdarg.h>
#include <unistd.h>
#include <fcntl.h>

#include "structs.h"
#include "modify.h"
#include "util_mem.h"
#include "sblock.h"
#include "utility.h"
#include "comm.h"

string_block::string_block(void)
{
    data = 0;
    size = 0;
    cur = 0;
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

    size = 0;
    cur = 0;
}

void string_block::append(const char *str)
{
    int	len, slen;

    slen = strlen(str);
    len = cur + slen + 1;

    if(!size)
    {
	size = (len + 1023) & ~1023;
	CREATE(data, char, size);
    }
    else if (len > size)
    {
	size = (len + 1023) & ~1023;
	RECREATE(data, char, size);
    }

    strcpy(data + cur, str);
    cur += slen;
}

void string_block::center(const char* str, int width)
{
    int pad = (width - strlen(str)) / 2;
    printf("%-*.*s%s", pad, pad, "", str);
}

void string_block::page_string(char_data *ch)
{
    if(data)
	::page_string(ch->desc, data, 1);
}

void string_block::send(descriptor_data* d)
{
    if(data)
	SEND_TO_Q(data, d);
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
    while(!is_empty() && strchr(chars, data[cur - 1]))
	cur--;

    data[cur] = 0;
}

sstring_t* string_block::make_string(void)
{
    return ss_make(data);
}

void string_block::load(const char* filename)
{
    int fd;
    int length;

    empty();

    if((fd = open(filename, O_RDONLY)) < 0)
    {
	print_log("string_block: can't open %s", filename);
	printf("couldn't open %s\n", filename);
	return;
    }

    length = lseek(fd, 0, SEEK_END);

    lseek(fd, 0, SEEK_SET);

    size = length;
    CREATE(data, char, size + 1);

    if((length = read(fd, data, size)) != size)
	print_log("string_block: error reading %s", filename);

    cur = length < 0 ? 0 : length;
    data[cur] = 0;
}
