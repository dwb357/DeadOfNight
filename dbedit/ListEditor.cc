#include "Object.h"
#include "ListEditor.h"
#include "YNDialog.h"

#include <ctype.h>

BaseListEditor::BaseListEditor(const char* t, void* data, int c)
: ItemEditor(NULL, t, c, LINES - 3, COLS - 2, 0, 1)
{
    start = 0;
    sort = sortByVNUM;
    elems = data;

    searching = 0;
    search_forward = 0;
    search_anchor = 0;
    search_string[0] = 0;
}

int BaseListEditor::DoCommand(int cmd)
{
    if(searching)
    {
	int	done = 1;
	
	switch(cmd)
	{
	case cSEARCH_F:
	    NextSearch(1, curItem + 1);
	    break;
	    
	case cSEARCH_B:
	    NextSearch(0, curItem - 1);
	    break;
	    
	case cQUIT:
	    EndSearch();
	    break;

	default:
	    if(isprint(cmd) || (cmd == cDELETE_B))
		Search(cmd);
	    else
	    {
		EndSearch();
		done = 0;
	    }
	    break;
	}
	
	if(done)
	    return 1;
    }
    
    switch(cmd)
    {
    case cSEARCH_F:
	StartSearch(1);
	break;
	
    case cSEARCH_B:
	StartSearch(0);
	break;

    case cSORT:
	PickSort();
	break;
	
    case cQUIT:
	return ItemEditor::DoCommand(cmd);
	break;

    case 'n':
	CreateItem();
	curItem = items - 1;
	SortItems();
	erase();
	DrawFrame();
	DrawItems();
	break;
       
    case 'c':
	CloneItem(curItem);
	curItem = items - 1;
	SortItems();
	erase();
	DrawFrame();
	DrawItems();
	break;
	
    case cDELETE_B:
	DeleteItem(curItem);

	if(curItem < (items - 1))
	{
	    void* dst = (void*) ((long) elems + curItem * sizeof(void*));
	    void* src = (void*) ((long) dst + sizeof(void*));
	    memcpy(dst, src, (items - curItem - 1) * sizeof(void*));
	}

	items--;
	
	if(curItem >= items)
	    curItem--;
	
	erase();
	DrawFrame();
	DrawItems();
	break;
	
    default:
	return ItemEditor::DoCommand(cmd);
	break;
    }

    return 1;
}

void BaseListEditor::DrawItems(void)
{
    int		end = start + lines() - 3;

    if(end > items)
	end = items;
    
    for(int i = start ; i < end ; ++i)
	DrawItem(i, 0);
    if(curItem < items)
	DrawItem(curItem, 1);
}

void BaseListEditor::SelectItem(int item)
{
    if(item < start || item >= (start + lines() - 3))
    {
	start = item - lines() / 2;
	if(start < 0)
	    start = 0;

	curItem = item;
	
	erase();
	DrawFrame();
	DrawItems();
    }
    else if(curItem != item)
    {
	if(curItem < items)
	    DrawItem(curItem, 0);
	DrawItem(curItem = item, 1);
    }
}

void BaseListEditor::UseItem(int item)
{
    EditItem(item);

    touchwin();

    SortItems();

    erase();
    
    DrawFrame();
    DrawItems();
}

void BaseListEditor::DrawItem(int item, int high)
{
    char	buf[256];

    sprintf(buf, " %5ld ", GetVNum(item));
    Describe(item, buf + 7, sizeof(buf) - 7);
    
    move(item - start + 1, 1);
    
    if(high)
	standout();
    
    addstr(buf);
    
    if(high)
	standend();
    
    move(item - start + 1, 1);
}

void BaseListEditor::SetSort(SortCriteria crit)
{
    sort = crit;
    SortItems();
}

void BaseListEditor::PickSort(void)
{
}

void BaseListEditor::StartSearch(int forward)
{
    searching = true;
    search_forward = forward;
    *search_string = 0;
    search_anchor = curItem;

    ShowSearch();
}

    
void BaseListEditor::EndSearch(void)
{
    searching = false;

    ShowSearch();
}

void BaseListEditor::Search(char ch)
{
    int		start = curItem;
    char*	ptr;
    
    for(ptr = search_string ; *ptr ; ptr++)
	;

    if(ch == cDELETE_B)
    {
	if(ptr > search_string)
	{
	    *--ptr = 0;
	    start = search_anchor;
	}
    }
    else
    {
	*ptr++ = ch;
	*ptr = 0;
    }

    NextSearch(search_forward, start);
}

void BaseListEditor::NextSearch(int forward, int start)
{
    int	i;

    search_forward = forward;
    
    ShowSearch();
    
    if(forward)
    {
	for(i = start ; i < items ; ++i)
	    if(strstr(GetName(i), search_string))
		break;
    }
    else
    {
	for(i = start ; i >= 0 ; --i)
	    if(strstr(GetName(i), search_string))
		break;
    }

    if(i < 0 || i >= items)
	putchar(CTRL('g'));
    else
	SelectItem(i);
}

void BaseListEditor::ShowSearch(void)
{
    ::move(LINES - 1, 0);
	
    if(searching)
	::printw("%c%s", search_forward ? '/' : '?', search_string);
	
    ::clrtoeol();

    ::wrefresh(stdscr);
}

int BaseListEditor::WriteIfChanged(void)
{
    if(Changed() && AskSave())
	return Write();

    return 0;
}

int BaseListEditor::AskSave(void)
{
    YNDialog	dialog(title);

    return dialog.Ask("Save Changes?");
}
