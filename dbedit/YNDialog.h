#ifndef YNDIALOG_H
#define YNDIALOG_H

#include "CursesW.h"

class YNDialog : public CursesWindow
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
    
