#include "YNDialog.h"

#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

YNDialog::YNDialog(const char* iTitle, ...)
: CursesWindow(3, COLS - 8, 2, 4)
{
    va_list	args;
    char	buf[COLS];
    
    va_start(args, iTitle);
    vsnprintf(buf, COLS - 1, iTitle, args);
    va_end(args);
    
    title = strdup(buf);
    width = COLS - 8;
}

YNDialog::~YNDialog(void)
{
    if(title)
	free((void*) title);
}

int YNDialog::Ask(const char* question, ...)
{
    char	c;
    va_list	args;
    char	buf[COLS];
    
    va_start(args, question);
    vsnprintf(buf, COLS - 1, question, args);
    va_end(args);
    
    cbreak();
    
    do
    {
	erase();
	box('|', '-');
	mvaddstr(0, (width - strlen(title)) / 2, title);
	mvaddstr(2, width - 15, "Answer y or n");
	mvaddstr(1, 1, buf);
    
	refresh();
	c = getch();
    }
    while(!strchr("yYnN", c));

    return (c == 'y') || (c == 'Y');
}
