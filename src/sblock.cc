/*
*  $Author: dwb $
*  $Date: 1998/04/07 04:37:42 $
*  $Revision: 1.13 $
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
#include "util_str.h"

#define	SIZE_INCR	1024
#define SIZE_MASK	1023
#define PRINTF_INCR	128

string_block::string_block(void)
{
    data = 0;
    size = 0;
    cur = 0;
}

string_block::~string_block(void)
{
    if(data)
	FREE(data);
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
    int	slen;

    assert(str);

    slen = strlen(str);
    
    require(cur + slen + 1);

    strcpy(data + cur, str);
    cur += slen;
}

void string_block::center(const char* str, int width)
{
    int len;
    
    len = strlen(str);
    if((len = (width - len) / 2) < 0)
	len = 0;
    
    append(space(len));
    append(str);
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

int string_block::printf(const char* fmt, ...)
{
    va_list	args;
    int		len;
    int		guess = PRINTF_INCR;

    va_start(args, fmt);

    do
    {
	require(cur + guess);
	len = vsnprintf(data + cur, available(), fmt, args);
	guess += PRINTF_INCR;
    } while(len == -1);

    va_end(args);

    cur += len;

    return len;
}

int string_block::is_empty(void)
{
    return !cur;
}

void string_block::require(int need)
{
    if(!size)
    {
	size = (need + SIZE_MASK) & ~SIZE_MASK;
	CREATE(data, char, size);
    }
    else if (need > size)
    {
	size = (need + SIZE_MASK) & ~SIZE_MASK;
	RECREATE(data, char, size);
    }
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
