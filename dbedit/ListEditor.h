#ifndef LISTEDITOR_H
#define LISTEDITOR_H

#pragma interface

#ifndef EDITORS_H
#include "Editors.h"
#endif

#include <iostream.h>
#include <fstream.h>
#include <string.h>
#include <unistd.h>

class BaseListEditor : public ItemEditor
{
public:
    BaseListEditor(const char* t, void* data, int count);
    
    enum SortCriteria {
	sortByVNUM,
	sortByName
	};

    virtual int		WriteIfChanged(void);
    virtual int		AskSave(void);
    
    virtual int		Read(void) = 0;
    virtual int		Write(void) = 0;
    
protected:
    int			DoCommand(int cmd);
    void		PickSort(void);
    
    void		SetSort(SortCriteria crit);
    
    void		DrawItems(void);
    void		SelectItem(int item);
    void		UseItem(int item);
    
    void		StartSearch(int forward);
    void		Search(char ch);
    void		EndSearch(void);
    void		NextSearch(int forward, int anchor);
    void		ShowSearch(void);
    
    void		DrawItem(int item, int high);

    virtual void	EditItem(int item) = 0;
    virtual VNUM	GetVNum(int item) const = 0;
    virtual const char*	GetName(int item) const = 0;
    virtual void	Describe(int item, char* buf, size_t len) const = 0;
    virtual void	SortItems(void) = 0;

    virtual void	DeleteItem(int item) = 0;
    virtual void	CreateItem(void) = 0;
    virtual void	CloneItem(int item) = 0;
    
protected:
    SortCriteria	sort : 6;

    int			start;		// first item displayed
    void*		elems;

private:
    int			searching : 1;
    int			search_forward : 1;
    int			search_anchor;
    char		search_string[80];
};
    
template <class T> class ListEditor : public BaseListEditor
{
public:
    ListEditor(const char* file, int max);
    
    int			Read(void);
    int			Write(void);

    const char*		FileType(void) const;
    
protected:
    virtual void	EditItem(int item);
    virtual VNUM	GetVNum(int item) const;
    virtual const char*	GetName(int item) const;
    virtual void	Describe(int item, char* name, size_t max) const;
    
    virtual void	DeleteItem(int item);
    virtual void	CreateItem(void);
    virtual void	CloneItem(int item);
    virtual void	SortItems(void);
    
    T**			list;
    const char*		file;
    int			max;
    const char*		fileType;
};


template <class T> ListEditor<T>::ListEditor(const char* t, int m)
: BaseListEditor(t, 0, 0)
{
    list = new T*[m];
    elems = list;
    file = strdup(t);
    max = m;
    if((fileType = strrchr(file, '.')) != NULL)
	fileType++;
}

template <class T> int ListEditor<T>::Read(void)
{
    extern int gVerbose;

    ifstream	stream(file);
    
    if(!stream.is_open())
	return -1;
    
    if(gVerbose)
	cerr << file << "\n\r";
    
    while(!stream.eof())
    {
	char	cmd;
	
	stream >> cmd;
	if(stream.eof())
	    break;
	
	if(cmd == '#')
	{
	    T*	it = new T;
	    stream >> *it;

	    list[items++] = it;
	}
	else if(cmd == '$')
	    break;
	else
	{
	    char	buf[256];
	    buf[0] = cmd;
	    stream.getline(buf, sizeof(buf));
	    cerr << "Error: " << buf << "\n\r";
	}

	if(items >= max)
	{
	    cerr << "Error: out of space at #" << list[items]->VNum() << "\n";
	    break;
	}
    }

    return 0;
}

template <class T> int ListEditor<T>::Write(void)
{
    if(access(file, F_OK) == 0)
    {
	char	backup[256];
    
	strcpy(backup, file);
	strcat(backup, "~");
    
	unlink(backup);
    
	if(rename(file, backup))
	{
	    perror(file);
	    return -1;
	}
    }
    
    ofstream	stream(file);
    
    if(!stream.is_open())
    {
	perror(file);
	return -1;
    }
    
    for(int i = 0 ; i < items ; ++i)
	stream << *list[i];
    
    stream << "$~\n";

    return 0;
}

template <class T> const char* ListEditor<T>::FileType(void) const
{
    return fileType;
}

template <class T> void ListEditor<T>::EditItem(int item)
{
    if((item < items) && list[item]->Edit())
	SetChanged(1);
}

template <class T> VNUM ListEditor<T>::GetVNum(int item) const
{
    return list[item]->VNum();
}

template <class T> const char* ListEditor<T>::GetName(int item) const
{
    return list[item]->Name();
}

template <class T> void ListEditor<T>::Describe(
    int item, char* buf, size_t max
) const
{
    strncpy(buf, list[item]->Name(), max);
}

template <class T> void ListEditor<T>::DeleteItem(int item)
{
    delete list[item];
    list[item] = 0;
    SetChanged(1);
}

template <class T> void ListEditor<T>::CreateItem(void)
{
    list[items++] = new T;
    SetChanged(1);
}

template <class T> void ListEditor<T>::CloneItem(int item)
{
    list[items++] = new T(*list[item]);
    SetChanged(1);
}

template <class T> int CompareVNum(const T** a, const T** b)
{
    return (*a)->VNum() - (*b)->VNum();
}

template <class T> int CompareName(const T** a, const T** b)
{
    return strcmp((*b)->Name(), (*a)->Name());
}

template <class T> void ListEditor<T>::SortItems(void)
{
    typedef int (*T_compare)(const T** a, const T** b);
    T*		sel;
    T_compare	compare;
    
    switch(sort)
    {
    case sortByVNUM:
	compare = CompareVNum;
	break;
	
    case sortByName:
	compare = CompareName;
	break;
	
    default:
	return;
    }

    sel = list[curItem];
    
    qsort(list, items, sizeof(T*), (__compar_fn_t) compare);

    for(int i = 0 ; i < items ; ++i)
	if(sel == list[i])
	{
	    SelectItem(i);
	    break;
	}
}



#endif
