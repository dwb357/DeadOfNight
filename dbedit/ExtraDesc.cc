#ifndef EXTRADESC_H
#include "ExtraDesc.h"
#endif
#ifndef DIKU_H
#include "diku.h"
#endif
#ifndef EDITORS_H
#include "Editors.h"
#endif

#include <strings.h>

#define	EDIT_LINES	8
#define EDIT_COLS	78

class ExtraDescEditor : public Editor
{
public:
    ExtraDescEditor(const char* title, ExtraDesc* extra);
    
    virtual int		DoCommand(int cmd);
    virtual void	DrawItems(void);
    
    virtual void	Save(void);
    virtual void	Undo(void);
    
    virtual void	DrawItem(int item, int high);

    virtual void	EditItem(int item);
    
private:
    ExtraDesc		saved;
    ExtraDesc*		extra;
    int			curItem;
};



int ExtraDesc::Edit(const char* title)
{
    int			changed;
    
    ExtraDescEditor	editor(title, this);

    if(!key)	Key("");
    if(!desc)	Desc("");
    
    changed = editor.Edit();

    if(strlen(key) == 0)
    {
	Key(0);
	Desc(0);
    }

    return changed;
}

void ExtraDesc::Describe(char* desc, int len) const
{
    if(Available())
	strncpy(desc, ">>Empty<<", len);
    else
	strncpy(desc, key, len);
}

const char* ExtraDesc::Key(const char* src)
{
    if(key)	free(key);
    key = src ? strdup(src) : 0;
    return key;
}

const char* ExtraDesc::Desc(const char* src)
{
    if(desc)	free(desc);
    desc = src ? strdup(src) : 0;
    return desc;
}

ostream&		operator<<(ostream& str, ExtraDesc& ex)
{
    if(!ex.Available())
	str << "E\n" << ex.key << "~\n" << ex.desc << "~\n";
    return str;
}

istream&		operator>>(istream& str, ExtraDesc& ex)
{
    if(ex.key)	free(ex.key);
    if(ex.desc)	free(ex.desc);
    
    ex.key = diku_read_string(str);
    ex.desc = diku_read_string(str);

    return str;
}




ExtraDescEditor::ExtraDescEditor(const char* title, ExtraDesc* e)
: Editor(title, EDIT_LINES, EDIT_COLS)
{
    extra = e;
    curItem = 0;
}

int ExtraDescEditor::DoCommand(int cmd)
{
    int		next = curItem;
    
    switch(cmd)
    {
    case cUP:
    case cLEFT:
	next = curItem - 1;
	break;
	
    case cDOWN:
    case cRIGHT:
	next = curItem + 1;
	break;
	
    case cNEXT:
	next ^= 1;
	break;
	
    case cSELECT:
    case cTOGGLE:
	EditItem(curItem);
	erase();
	DrawFrame();
	DrawItems();
	break;

    default:
	return Editor::DoCommand(cmd);
    }
    
    if(next != curItem && next >= 0 && next < 2)
    {
	DrawItem(curItem, 0);
	DrawItem(curItem = next, 1);
    }
    
    return cmd != cQUIT;
}

void ExtraDescEditor::DrawItems(void)
{
    DrawItem(0, curItem == 0);
    DrawItem(1, curItem == 1);
}

void ExtraDescEditor::Save(void)
{
    saved = *extra;
}

void ExtraDescEditor::Undo(void)
{
    *extra = saved;
}

void ExtraDescEditor::DrawItem(int item, int high)
{
    int		l, c;
    int		ls, cs;
    const char*	string;
    char	buf[256];
    
    switch(item)
    {
    case 0:
	snprintf(buf, sizeof(buf), " Keyword: %s", extra->Key());
	string = buf;
	l = 1;
	c = 1;
	ls = 1;
	cs = cols();
	break;
	
    case 1:
	string = extra->Desc();
	l = 2;
	c = 1;
	ls = lines() - 2;
	cs = cols();
	break;

    default:
	return;
    }
    
    move(l, c);
    
    if(high)
	standout();
    
    DrawString(string, l, c, ls, cs);
    
    if(high)
	standend();
    
    move(l, c);
}

void ExtraDescEditor::EditItem(int item)
{
    char**	text;
    char*	title;
    int		l, c;
    
    switch(item)
    {
    case 0:
	title = "Keyword";
	text = &extra->key;
	l = 1;
	c = 78;
	break;
    case 1:
	title = "Description";
	text = &extra->desc;
	l = 5;
	c = 78;
	break;
    default:
	return;
    }
    
    StringEditor	editor(text, title, l, c);
    
    editor.Edit();
}
