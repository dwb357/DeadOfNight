#include "safe_ofstream.h"

#include <stdio.h>
#include <unistd.h>
#include <string.h>

safe_ofstream::safe_ofstream(const char* name, int mode, int prot)
: ofstream()
{
    sprintf(temp_name, "%s+", name);
    strcpy(file_name, name);
    sprintf(back_name, "%s~", name);

    open(temp_name, mode, prot);
}

safe_ofstream::~safe_ofstream(void)
{
    if(is_open())
    {
	unlink(back_name);
	if(rename(file_name, back_name))
	{
	    perror(back_name);
	    return;
	}
	if(rename(temp_name, file_name))
	{
	    perror(file_name);
	    return;
	}
    }
}
