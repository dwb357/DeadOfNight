#include "Editors.h"

#include <ctype.h>
#include <string.h>
#include <stdlib.h>

Editor::Editor(const char* t, int l, int c)
: CursesWindow(l + 2, c + 2, (LINES - l - 2) / 2, (COLS - c - 2) / 2 )
{
    title = strdup(t);
    width = c;
    changed = 0;
}

Editor::~Editor(void)
{
    if(title)
	free((void*) title);
}

void Editor::Redraw(int force)
{
    if(force)
	touchwin();
    erase();
    DrawFrame();
    DrawItems();
}

int Editor::Edit(void)
{
    cbreak();
    noecho();

    Save();
    
    Redraw(0);
    
    do
    {
	refresh();
    } while(DoCommand(getch()));

    return changed;
}

void Editor::SetChanged(int iChanged)
{
    if(changed != iChanged)
    {
	changed = iChanged;
	DrawFrame();
    }
}

int Editor::DoCommand(int cmd)
{
    switch(cmd)
    {

    case cUNDO:
	Undo();
	// fall through to redraw

    case cREDRAW:
	::clearok(stdscr, 1);
	Redraw(1);
	break;
	
    }
    
    return cmd != cQUIT;
}

void Editor::DrawFrame(void)
{
    box('|', '-');
    
    move(0, (width - strlen(title) - Changed()) / 2);
    if(Changed())
	addch('*');
    addstr(title);
}

void Editor::DrawString(const char* str,
			int line, int col,
			int lines, int cols)
{
    int		c;
    
    move(line, col);
    c = cols;
    
    while(*str)
    {
	if(--c >= 0 && isprint(*str))
	    addch(*str);
	else if(*str == '\n')
	{
	    if(--lines <= 0)
		break;
	    move(++line, col);
	    c = cols;
	}
	    
	str++;
    }
    
}


ItemEditor::ItemEditor(unsigned long* v, const char* title, int i,
		       int lines, int cols, int sPt, int c)
: Editor(title, lines, cols)
{
    value = v;
    curItem = sPt;
    items = i;
    colCount = c;
}

void ItemEditor::DrawItems(void)
{
    for(int i = 0 ; i < items ; ++i)
	DrawItem(i, 0);
    DrawItem(curItem, 1);
}

void ItemEditor::MoveToItem(int item)
{
    move(1 + item / colCount,
	 2 + (item % colCount) * width / colCount);
}

int ItemEditor::DoCommand(int cmd)
{
    int		next = curItem;
    
    switch(cmd)
    {
    case cUP:
	next = curItem - colCount;
	break;
    case cDOWN:
	next = curItem + colCount;
	break;
    case cLEFT:
	next = curItem - 1;
	break;
    case cRIGHT:
	next = curItem + 1;
	break;
    case cNEXT:
	next = (curItem + 1) % items;
	break;
    case cSELECT:
    case cTOGGLE:
	if(curItem < items)
	{
	    UseItem(curItem);
	    DrawItem(curItem, 1);
	}
	break;

    default:
	return Editor::DoCommand(cmd);
    }
	
    if(next >= 0 && next < items && next != curItem)
    {
	SelectItem(next);
	if(next != curItem)
	{
	    DrawItem(curItem, 0);
	    DrawItem(curItem = next, 1);
	}
    }

    return cmd != cQUIT;
}

int ItemEditor::Items(int i)
{
    items = i;

    Redraw(0);

    return items;
}

void ItemEditor::Save(void)
{
    if(value)
	startValue = *value;
    else
	startValue = 0;
}

void ItemEditor::Undo(void)
{
    *value = startValue;
    SetChanged(0);
}


inline int MIN(int a, int b)
{
    return (a < b) ? a : b;
}

StringEditor::StringEditor(char** val, const char* title, int l, int c)
: Editor(title, l, MIN(c, 74))
{
    value = val;
    lines = l;
    cols = MIN(c, 74);
    insert = 1;
    
    MakeBuffer();

    SetString(*value);
}

StringEditor::StringEditor(const char* title, int l, int c)
: Editor(title, l, MIN(c, 74))
{
    value = 0;
    lines = l;
    cols = MIN(c, 74);
    insert = 1;
    
    MakeBuffer();
}

StringEditor::~StringEditor(void)
{
    if(value)
    {
	if(*value)
	    free(*value);
	ReplaceSoftCR();
	*value = buffer;
    }
    else
	KillBuffer();
}

int StringEditor::DoCommand(int cmd)
{
    switch(cmd)
    {
    case cINSERT:
	ToggleInsert();
	break;
	
    case cDELETE_F:
	DeleteChar(0);
	break;
	
    case cKILL:
	DeleteLine();
	break;
	
    case cLEFT:
	if(point > buffer)
	{
	    point--;
	    if(col > 0)
		col--;
	    else
		DrawItems();
	}
	break;
	
    case cRIGHT:
	if(*point == SOFT_CR || *point == HARD_CR)
	{
	    point++;
	    line++;
	    col = 0;
	}
	else if(*point)
	{
	    point++;
	    col++;
	}
	break;
	
    case cBEGIN:
	point -= col;
	col = 0;
	break;
	
    case cEND:
	while(*point && *point != SOFT_CR && *point != HARD_CR)
	{
	    point++;
	    col++;
	}
	break;

    case cUP:
	point = FindPoint(line - 1, col);
	DrawItems();
	break;

    case cDOWN:
	point = FindPoint(line + 1, col);
	DrawItems();
	break;
	
    case cDELETE_B:
	DeleteChar(1);
	break;

    default:
	if(isprint(cmd) || (cmd == HARD_CR))
	{
	    if(insert)
		InsertChar(cmd);
	    else
		OverwriteChar(cmd);
	    SetChanged(1);
	}
	else
	    return Editor::DoCommand(cmd);
    }

    move(line + 1, col + 1);

    return cmd != cQUIT;
}

void StringEditor::Save(void)
{
}

void StringEditor::Undo(void)
{
    SetString(*value);
}

void StringEditor::MakeBuffer(void)
{
    length = lines * cols;
    buffer = (char*) calloc(1, length + 1);
    *buffer = 0;
    point = buffer;
}

void StringEditor::SetString(const char* v)
{
    char*	dst;
    
    if(!v)
	v = "";
    
    // remove any hard CR's that aren't at the end of the buffer or
    //	followed by a space
    for(dst = buffer ; *v ; v++)
    {
	if(*v != HARD_CR || v[1] == 0 || v[1] == ' ')
	    *dst++ = *v;
	else
	    *dst++ = ' ';
    }
    *dst = 0;

    point = buffer;
    
    WordWrap();
}

void StringEditor::KillBuffer(void)
{
    free(buffer);
}

void StringEditor::DrawFrame(void)
{
    Editor::DrawFrame();

    DrawInsert();
}

void StringEditor::DrawInsert(void)
{
    mvaddstr(lines + 1, 3, insert ? " Insert ----" : " Overwrite ");
}

void StringEditor::ToggleInsert(void)
{
    insert ^= 1;
    DrawInsert();
}

void StringEditor::DrawItems(void)
{
    char*	ptr;
    int		l, c;
    
    move(1, 1);

    for(l = 0, c = 0, ptr = buffer ; *ptr ; )
    {
	if(point == ptr)
	{
	    line = l;
	    col = c;
	}
	
	if(*ptr == SOFT_CR || *ptr == HARD_CR)
	{
	    while(++c < cols)
		addch(' ');
	    l++;
	    c = 0;
	    move(l + 1, c + 1);
	    if(*ptr++ == SOFT_CR)
	    {
		while(*ptr == ' ')
		    ptr++;
	    }
	}
	else
	{
	    addch(*ptr++);
	    c++;
	}
    }

    if(point == ptr)
    {
	line = l;
	col = c;
    }
	
    do
    {
	move(l + 1, c + 1);
	while(c++ < cols)
	    addch(' ');
	c = 0;
    } while(++l < lines);
    
    move(line + 1, col + 1);
}

char* StringEditor::FindPoint(int line, int col)
{
    char*	ptr;
    
    if(line < 0)
	return buffer;
    
    if(line > 0)
    {
	for(ptr = buffer ; *ptr && line > 0 ; ptr++)
	    if(*ptr == SOFT_CR || *ptr == HARD_CR)
		line--;

	if(line > 0)
	{
	    while(*ptr)	ptr++;
	    return ptr;
	}
    
	if(*ptr)
	    ptr++;
    }
    else
	ptr = buffer;
    
    while(*ptr && *ptr != SOFT_CR && *ptr != HARD_CR && col > 0)
	ptr++, col--;
    
    return ptr;
}

void StringEditor::ReplaceSoftCR(void)
{
    char*	dst;
    char*	src;
    
    for(src = dst = buffer ; *src ; )
    {
	if(*src == SOFT_CR)
	{
	    *dst++ = HARD_CR;
	    while(*++src == ' ')
		;
	}
	else
	    *dst++ = *src++;
    }

    *dst = 0;
}

void StringEditor::WordWrap(void)
{
    char*	src;
    char*	dst;
    int		col;
    int		space;
    
    // first, nuke all soft breaks
    for(src = dst = buffer ; *src ; ++src)
    {
	if(*src != SOFT_CR)
	    *dst++ = *src;
	else if(src < point)
	    point--;
    }
    *dst = 0;
    
    for(src = buffer, col = 0, space = -1 ; *src ; )
    {
	if(*src == HARD_CR)
	{
	    col = 0;
	    space = -1;
	    src++;
	}
	else if(*src == ' ')
	{
	    space = col++;
	    src++;
	}
	else if(col > 72)	// need a break before here
	{
	    if(space >= 0)		// know where a space is
	    {
		src = src - col + space;
		RawInsert(src, SOFT_CR);
		if(src < point)
		    point++;
		while(*++src == ' ')
		    ;
		col = 0;
		space = -1;
	    }
	    else		// catastrophic case, single word too long
	    {			// just skip to the end of the word
		while(*src && *src != HARD_CR && *src != ' ')
		    src++;
		if(*src == ' ' || !*src)
		{
		    RawInsert(src, SOFT_CR);
		    if(src < point)
			point++;
		    while(*++src == ' ')
			;
		}
		col = 0;
		space = -1;
	    }
	}
	else
	{
	    src++;
	    col++;
	}
    }
}

void StringEditor::InsertChar(char ch)
{
    RawInsert(point++, ch);
    
    WordWrap();
    
    DrawItems();

    SetChanged(1);
}

void StringEditor::RawInsert(char* point, char ch)
{
    char*	ptr;
    
    for(ptr = point ; *ptr && (ptr < (buffer + length)) ; ptr++)
	;
    while(ptr >= point)
    {
	ptr[1] = ptr[0];
	ptr--;
    }
    *point = ch;
}

void StringEditor::OverwriteChar(char ch)
{
    if(*point)
	*point++ = ch;
    else if(point < (buffer + length - 1))
    {
	*point++ = ch;
	*point = 0;
    }
    
    WordWrap();
    DrawItems();

    SetChanged(1);
}

void StringEditor::DeleteChar(int before)
{
    if(before)
    {
	if(point == buffer)
	    return;
	strcpy(point - 1, point);
	point--;
    }
    else if(*point)
    {
	strcpy(point, point + 1);
    }
    
    WordWrap();
    DrawItems();

    SetChanged(1);
}

void StringEditor::DeleteLine(void)
{
    char*	end;
    
    for(end = point ; *end && *end != SOFT_CR && *end != HARD_CR ; end++)
	;
    if(*end)
	end++;
    strcpy(point, end);
    
    WordWrap();
    DrawItems();

    SetChanged(1);
}



NumberEditor::NumberEditor(long* v, const char* title)
: StringEditor(title, 1, 20)
{
    char	buf[32];
    
    value = v;
    
    sprintf(buf, "%ld", *v);
    SetString(buf);
    SetInsert(0);
}

NumberEditor::~NumberEditor(void)
{
    char* ptr;

    *value = strtol(buffer, &ptr, 0);
}



DoubleEditor::DoubleEditor(double* v, const char* title)
: StringEditor(title, 1, 25)
{
    char buf[32];
    
    value = v;
    
    sprintf(buf, "%f", *v);
    SetString(buf);
    SetInsert(0);
}

DoubleEditor::~DoubleEditor(void)
{
    *value = strtod(buffer, NULL);
}
