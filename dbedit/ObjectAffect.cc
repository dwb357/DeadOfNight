#include "ObjectAffect.h"
#include "constants.h"
#include "Editors.h"
#include "Select.h"

#include <string.h>
#include <stdio.h>

#define EDIT_LINES	2
#define EDIT_COLS	40

class AffectEditor : public Editor
{
public:
    AffectEditor(const char* title, ObjectAffect* affect);
    
    virtual int		DoCommand(int command);
    
    virtual void	DrawItems(void);
    virtual void	DrawItem(int item, int high);
    
    virtual void	EditItem(int item);

    virtual void	Save(void);
    virtual void	Undo(void);
    
private:
    ObjectAffect	saved;
    ObjectAffect*	affect;
    int			curItem;
};


int ObjectAffect::Edit(const char*)
{
    AffectEditor	editor("Affects user as", this);
    
    return editor.Edit();
}

void ObjectAffect::Describe(char* desc, int len) const
{
    if(Available())
	strncpy(desc, ">>Empty<<", len);
    else if(location < 0 || location >= apply_types_count)
	snprintf(desc, len, "Affects Location %d by %d",
		 location, modifier);
    else
	snprintf(desc, len, "Affects %s by %d",
		 apply_types[location], modifier);
}

ostream& operator<<(ostream& str, ObjectAffect& aff)
{
    if(!aff.Available())
	str << "A\n" << aff.location << ' ' << aff.modifier << '\n';

    return str;
}

istream& operator>>(istream& str, ObjectAffect& aff)
{
    return str >> aff.location >> aff.modifier;
}



AffectEditor::AffectEditor(const char* title, ObjectAffect* a)
: Editor(title, EDIT_LINES, EDIT_COLS)
{
    affect = a;
    curItem = 0;
}


int AffectEditor::DoCommand(int cmd)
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

void AffectEditor::DrawItems(void)
{
    DrawItem(0, curItem == 0);
    DrawItem(1, curItem == 1);
}

void AffectEditor::Save(void)
{
    saved = *affect;
}

void AffectEditor::Undo(void)
{
    *affect = saved;
}

void AffectEditor::DrawItem(int item, int high)
{
    const char*		label;
    char		buf[256];
    
    switch(item)
    {
    case 0:
	label = "Location:";
	if(item < 0 || item >= apply_types_count ||
	   !apply_types[affect->location])
	    snprintf(buf, sizeof(buf), "Unused %d", item);
	else
	    strcpy(buf, apply_types[affect->location]);
	break;
	
    case 1:
	label = "Modifier:";
	snprintf(buf, sizeof(buf), "%d", affect->modifier);
	break;
	
    default:
	return;
    }
    
    move(item + 1, 1);
    
    if(high)
	standout();
    
    printw(" %s %s", label, buf);
    
    if(high)
	standend();
    
    move(item + 1, 1);
}

void AffectEditor::EditItem(int item)
{
    switch(item)
    {
    case 0:
	{
	    Select	select(apply_types, apply_types_count);
	    select = affect->location;
	    
	    select.Edit("Affect location");
	    
	    affect->location = select.Value();
	}
	break;
    case 1:
	{
	    NumberEditor	editor(&affect->modifier, "Apply modifier");
	    
	    editor.Edit();
	}
	break;
    }

    erase();
    DrawFrame();
    DrawItems();
}


