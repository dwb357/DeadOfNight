#include <string.h>
#include <stdlib.h>

#include "diku.h"

char*	diku_read_string(istream& str)
{
    char	buf[256];
    char*	string = NULL;
    int		max = 0;
    int		total = 0;
    
    do
    {
	int	len;
	
	str.getline(buf, sizeof(buf));

	len = strlen(buf);
	
	if((total + len + 1) > max)
	{
	    if(string)
	    {
		max = total + len + 80;
		string = (char*) realloc(string, max);
	    }
	    else
		string = (char*) malloc(256);
	}
	
	strcpy(string + total, buf);
	total += len;

	if(string[total - 1] == '~')
	{
	    string[total - 1] = 0;
	    break;
	}

	string[total++] = '\n';
	string[total] = 0;
    }
    while(!str.eof());
    
    return (char*) realloc(string, total);
}
