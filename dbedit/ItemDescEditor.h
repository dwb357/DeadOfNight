#ifndef ITEMDESCEDITOR_H
#define ITEMDESCEDITOR_H

#pragma interface

#ifndef EDITORS_H
#include "Editors.h"
#endif

template <class T> struct ItemDesc
{
    char*	label;
    int		col, line;
    int		(T::*editor)(int index);
    void	(T::*drawer)(Editor*, int index, int high);
};
    
template <class T> class ItemDescEditor : public Editor
{
public:
    ItemDescEditor(T* it, const char* title, 
		   ItemDesc<T>* l, int c,
		   int lines, int cols);
    
protected:
    virtual int		DoCommand(int cmd);
    
    virtual void	DrawItems(void);
    virtual int		FindLeft(int cur);
    virtual int		FindRight(int cur);
    virtual int		FindUp(int cur);
    virtual int		FindDown(int cur);
    virtual int		FindFirst(int cur);
    virtual int		FindLast(int cur);

    virtual void	Save(void);
    virtual void	Undo(void);

private:
    int			curItem;
    T			saved;
    T*			item;
    ItemDesc<T>*	list;
    int			count;
};



template <class T> ItemDescEditor<T>::ItemDescEditor(
    T* it, const char* title, 
    ItemDesc<T>* l, int c,
    int lines, int cols
)
: Editor(title, lines, cols)
{
    list = l;
    count = c;
    item = it;
    curItem = 0;
}

template <class T> void ItemDescEditor<T>::DrawItems(void)
{
    for(int i = 0 ; i < count ; ++i)
	(item->*list[i].drawer)(this, i, 0);
    (item->*list[curItem].drawer)(this, curItem, 1);
}

template <class T> int ItemDescEditor<T>::FindLeft(int curItem)
{
    if(curItem == 0)
	return curItem;
    
    if(list[curItem].line == list[curItem - 1].line) 
	return curItem - 1;
    
    return curItem;
}

template <class T> int ItemDescEditor<T>::FindRight(int curItem)
{
    if(curItem == (count - 1))
	return curItem;
    
    if(list[curItem].line == list[curItem + 1].line)
	return curItem + 1;
    
    return curItem;
}

template <class T> int ItemDescEditor<T>::FindDown(int curItem)
{
    int line = list[curItem].line;
    
    for(int i = 0 ; i < count ; ++i)
	if(line < list[i].line && list[i].editor)
	    return i;
    
    return curItem;
}

template <class T> int ItemDescEditor<T>::FindUp(int curItem)
{
    int line = list[curItem].line;

    for(int i = count - 1 ; i >= 0 ; --i)
	if(list[i].line < line && list[i].editor)
	    return FindFirst(i);
    
    return curItem;
}

template <class T> int ItemDescEditor<T>::FindFirst(int cur)
{
    int	line = list[cur].line;
    
    for(int i = 0 ; i < count ; ++i)
	if(line == list[i].line && list[i].editor)
	    return i;
    
    return cur;
}

template <class T> int ItemDescEditor<T>::FindLast(int cur)
{
    int line = list[cur].line;
    
    for(int i = count - 1 ; i >= 0 ; --i)
	if(line == list[i].line && list[i].editor)
	    return i;
    
    return cur;
}

template <class T> int ItemDescEditor<T>::DoCommand(int cmd)
{
    int		next = curItem;
    
    switch(cmd)
    {
    case cUP:	next = FindUp(curItem);		break;
    case cDOWN:	next = FindDown(curItem);	break;
    case cLEFT:	next = FindLeft(curItem);	break;
    case cRIGHT:next = FindRight(curItem);	break;
    case cBEGIN:next = FindFirst(curItem);	break;
    case cEND:	next = FindLast(curItem);	break;
	
    case cNEXT:
	next = (curItem + 1) % count;
	break;

    case cSELECT:
    case cTOGGLE:
	if(list[curItem].editor)
	{
	    if((item->*list[curItem].editor)(curItem))
		SetChanged(1);
	    touchwin();
	    erase();
	    DrawFrame();
	    DrawItems();
	}
	break;

    default:
	return Editor::DoCommand(cmd);
    }

    if(next != curItem)
    {
	(item->*list[curItem].drawer)(this, curItem, 0);
	(item->*list[curItem = next].drawer)(this, curItem, 1);
    }
    
    return cmd != cQUIT;
}

template <class T> void ItemDescEditor<T>::Save(void)
{
    saved = *item;
}

template <class T> void ItemDescEditor<T>::Undo(void)
{
    *item = saved;
}

#endif
