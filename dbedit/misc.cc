#include <stdlib.h>

#include "misc.h"

// parse a aDy+z expression, if average is true return average expression
// value, otherwise generate a random value based on the expression

int DoDieRolls(const char* string, int average)
{
    int count = 0;
    int size = 0;
    int bonus = 0;
    char* ptr;

    count = strtol(string, &ptr, 10);
    switch(*ptr)
    {
    case 'D':
    case 'd':
	size = strtol(ptr + 1, &ptr, 10);
	if(*ptr == '+' || *ptr == '-')
	{
	    bonus = strtol(ptr, &ptr, 10);
	}
	break;

    case '+':
	size = 1;
	bonus = strtol(ptr, &ptr, 10);
	break;
    }

    if(average || (size == 1))
    {
	return (count * (1 + size)) / 2 + bonus;
    }
    else
    {
	int	total = 0;

	while(count-- > 0)
	    total += random() % size + 1;

	return total + bonus;
    }
}
