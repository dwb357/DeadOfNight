#ifndef YNDIALOG_H
#define YNDIALOG_H

#include "ncurses/cursesw.h"

class YNDialog : public NCursesWindow
{
public:
    YNDialog(const char* title, ...);
    ~YNDialog(void);
    int			Ask(const char* question, ...);

private:
    char*		title;
    int			width;
};

#endif
    
