#include "Select.h"
#include "Editors.h"

#include <linux/termios.h>
#include "ncurses/cursesw.h"
#include <string.h>

#define EDIT_COLS	60
#define	EDIT_LINES	21

class SelectEditor : public ItemEditor
{
public:
    SelectEditor(Select* select, int mx, const char* title,
		 int lines, int cols, int colCnt);
    
protected:
    void		DrawItem(int item, int high);
    void		SelectItem(int item);
    void		UseItem(int /* item */) {};

private:
    Select*		select;
};


int Select::Edit(const char* title)
{
    int			lines = EDIT_LINES - 2, colCnt;
    
    for(colCnt = 1 ; max > (lines * colCnt) ; colCnt++)
	;
    
    lines = (max + colCnt) / colCnt;
    
    SelectEditor	editor(this, max, title, lines, EDIT_COLS, colCnt);

    return editor.Edit();
}

void Select::Describe(char* ptr, int len) const
{
    strncpy(ptr, ItemName(value), len);
}

const char* Select::ItemName(int item) const
{
    static char	buf[32];
    
    if(item >= 0 && item < max && names[item])
	return names[item];
    else
    {
	sprintf(buf, "Unnamed %d", item);
	return buf;
    }
}



SelectEditor::SelectEditor(Select* s, int mx, const char* t,
			   int lines, int cols, int colCnt)
: ItemEditor((unsigned long*) &s->Value(), t, mx, 
	     lines, cols, s->Value(), colCnt)
{
    select = s;
}
    
void SelectEditor::DrawItem(int item, int high)
{
    MoveToItem(item);

    if(high)
	standout();
    
    printw(" %s", select->ItemName(item));
    
    if(high)
	standend();
    
    MoveToItem(item);
}

void SelectEditor::SelectItem(int item)
{
    select->Value(item);
    SetChanged(1);
}


ostream& operator<<(ostream& str, Select& sel)
{
    return str << sel.value;
}

istream& operator>>(istream& str, Select& sel)
{
    return str >> sel.value;
}

    
