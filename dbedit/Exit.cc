#pragma implementation "ItemDescEditor.h"

#include "Exit.h"
#include "ItemDescEditor.h"

#include "diku.h"
#include "constants.h"

#include <string.h>
#include <stdlib.h>

#define	EDIT_COLS	78
#define EDIT_LINES	13

typedef ItemDescEditor<Exit>		ExitEditor;
typedef ItemDesc<Exit>			ExitItemDesc;

enum
{
    itemName,
    itemDesc,
    itemFlags,
    itemKey,
    itemTarget,

    ExitItemCount
    };

ExitItemDesc ExitItems[ExitItemCount] = 
{
    { "Name: ", 	1,  1,	&Exit::EditString,	&Exit::DrawString },
    { "Desc:    ", 	1,  2,	&Exit::EditString,	&Exit::DrawString },

    { "Flags: ",	1,  11,	&Exit::EditFlags,	&Exit::DrawFlags },

    { "Key: ",		1,  12,	&Exit::EditNumber,	&Exit::DrawNumber },
    { "Target: ",	38, 12,	&Exit::EditNumber,	&Exit::DrawNumber }
};



Exit::Exit(void)
: flags(exit_bits, exit_bits_count)
{
    name = strdup("");
    description = strdup("");
    dest = 0;
    key = 0;
    flags = 0;
}

Exit::Exit(const Exit& src)
: flags(src.flags)
{
    name = 0;
    description = 0;
    
    Name(src.name);
    Description(src.description);
    
    key = src.key;
    dest = src.dest;
}

Exit::~Exit(void)
{
    if(name)		free(name);
    if(description)	free(description);
}

Exit& Exit::operator=(const Exit& src)
{
    Name(src.name);
    Description(src.description);
    flags = src.flags;
    key = src.key;
    dest = src.dest;
    
    return *this;
}

const char* Exit::Name(const char* n)
{
    if(name)		free(name);
    return name = n ? strdup(n) : 0;
}

const char* Exit::Description(const char* d)
{
    if(description)	free(description);
    return description = d ? strdup(d) : 0;
}

void Exit::Describe(char* buf, int len)
{
    if(Available())
	strncpy(buf, ">>UNUSED<<", len);
    else if(!name)
	strncpy(buf, ">>EMPTY<<", len);
    else
	strncpy(buf, name, len);
}

int Exit::Edit(const char* title)
{
    ExitEditor		editor(this, title,
			       ExitItems, ExitItemCount,
			       EDIT_LINES, EDIT_COLS);
    
    return editor.Edit();
}


int Exit::EditString(int index)
{
    char*	title = 0;
    char**	str = 0;
    int		lines = 1;
    int		cols = COLS - 3;
    
    switch(index)
    {
    case itemName:
	str = &name;
	title = "Name";
	break; 

    case itemDesc:
	str = &description;
	title = "Description";
	lines = LINES - 3;
    }

    StringEditor	editor(str, title, lines, cols);
    
    return editor.Edit();
}

void Exit::DrawString(Editor* win, int index, int high)
{
    win->move(ExitItems[index].line, ExitItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s", ExitItems[index].label);
    
    switch(index)
    {
    case itemName:
	win->addstr(name);
	break;
    case itemDesc:
	win->DrawString(description, ExitItems[index].line + 1, 1, 7, 78);
	break;
    }

    if(high)
	win->standend();

    win->move(ExitItems[index].line, ExitItems[index].col);
}

int Exit::EditNumber(int index)
{
    long*		val;
    const char*		name;
    
    switch(index)
    {
    case itemKey:	val = &key;	name = "Key";		break;
    case itemTarget:	val = &dest;	name = "Target";	break;
    default:		return 0;
    }

    NumberEditor	editor(val, name);

    return editor.Edit();
}

void Exit::DrawNumber(Editor* win, int index, int high)
{
    dword	val;
    
    switch(index)
    {
    case itemKey:	val = key;		break;
    case itemTarget:	val = dest;		break;
    default:					return;
    }
    
    win->move(ExitItems[index].line, ExitItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %ld", ExitItems[index].label, val);
    
    if(high)
	win->standend();

    win->move(ExitItems[index].line, ExitItems[index].col);
}

int Exit::EditFlags(int index)
{
    switch(index)
    {
    case itemFlags:	return flags.Edit("Exit Flags");
    }

    return 0;
}

void Exit::DrawFlags(Editor* win, int index, int high)
{
    char	buf[256];
    
    switch(index)
    {
    case itemFlags:	flags.Describe(buf, sizeof(buf));	break;
    default:							return;
    }
    
    win->move(ExitItems[index].line, ExitItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %s", ExitItems[index].label, buf);
    
    if(high)
	win->standend();

    win->move(ExitItems[index].line, ExitItems[index].col);
}



istream& operator>>(istream& str, Exit& e)
{
    if(e.name)		free(e.name);
    if(e.description)	free(e.description);
    
    e.description = diku_read_string(str);
    e.name = diku_read_string(str);

    return str >> e.flags >> e.key >> e.dest;
}

ostream& operator<<(ostream& str, Exit& e)
{
    str << e.description << "~\n";
    str << e.name << "~\n";
    
    str << e.flags << ' ' << e.key << ' ' << e.dest << '\n';
    
    return str;
}
