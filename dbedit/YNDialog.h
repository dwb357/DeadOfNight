#ifndef YNDIALOG_H
#define YNDIALOG_H

#include <linux/termios.h>
#ifndef _CursesWindow_h
#include <CursesW.h>
#endif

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
    
