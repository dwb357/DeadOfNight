#include "system.h"

#include <stdio.h>

#include "sstring.h"
#include "fileutil.h"
#include "util_mem.h"

int getbyte(ubyte* ptr, FILE* fp) {
    return fread(ptr, sizeof(byte), 1, fp) != 1;
}

int getbyte(byte* ptr, FILE* fp) {
    return fread(ptr, sizeof(byte), 1, fp) != 1;
}

int getbytearray(byte* ptr, size_t len, FILE* fp) {
    return fread(ptr, sizeof(byte), len, fp) != len;
}

int getword(word* ptr, FILE* fp)
{
    uqword	temp;
    int		error;

    if((error = getint(&temp, sizeof(word), fp)) != 0)
        return error;

    *ptr = temp;
    return 0;
}

int getword(uword* ptr, FILE* fp) 
{
    uqword	temp;
    int		error;

    if((error = getint(&temp, sizeof(word), fp)) != 0)
        return error;

    *ptr = temp;
    return 0;
}

int getwordarray(word* array, int len, FILE* fp) 
{
    int		error;

    while(len-- > 0) {
        uqword	temp;

        if((error = getint(&temp, sizeof(word), fp)) != 0)
            return error;
        *array++ = temp;
    }
    return 0;
}

int getdword(dword* ptr, FILE* fp) 
{
    uqword	temp;
    int		error;

    if((error = getint(&temp, sizeof(dword), fp)) != 0)
        return error;

    *ptr = temp;
    return 0;
}

int getdword(udword* ptr, FILE* fp)
{
    return getdword(reinterpret_cast<dword*>(ptr), fp);
}

#ifdef TIME_T_ISNT_DWORD
int getdword(time_t* ptr, FILE* fp) 
{
    return getdword(reinterpret_cast<dword*>(ptr), fp);
}
#endif

int getqword(qword* ptr, FILE* fp)
{
    return getint(reinterpret_cast<uqword*>(ptr), sizeof(qword), fp);
}

int getqword(uqword* ptr, FILE* fp) 
{
    return getqword(reinterpret_cast<qword*>(ptr), fp);
}

int getint(uqword* word, int bytes, FILE* fp) 
{
    int error = 0;

    *word = 0;

    while(bytes-- > 0) {
        unsigned char byte;

        if((error = getbyte(&byte, fp)) != 0)
            return error;
        *word |= static_cast<uqword>(byte) << (8 * bytes);
    }

    return 0;
}

int getstring(char** string, FILE* fp)
{
    uword               len;
    ubyte               data;

    if(getbyte(&data, fp))
        return 1;

    if(data == 0)
    {
        *string = 0;
        return 0;
    }

    if(data == 255)
    {
	if(getword(&len, fp))
	    return 2;
    }
    else
	len = data;

    CREATE(*string, char, len + 1);

    (*string)[len] = 0;

    return fread(*string, sizeof(char), len, fp) != len;
}

int getsstring(sstring_t& string, FILE* fp)
{
    uword len;
    unsigned char data;

    if(getbyte(&data, fp))
        return 1;

    if(data == 0)
    {
        string = "";
        return 0;
    }

    if(data == 255)
    {
	if(getword(&len, fp))
	    return 2;
    }
    else
	len = data;

    char	buf[len+1];
    buf[len]=0;

    if(fread(buf, 1, len, fp) != len)
        return 3;

    string = buf;

    return 0;
}

