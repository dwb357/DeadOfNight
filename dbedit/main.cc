#pragma implementation "ListEditor.h"

#include "Object.h"
#include "Room.h"
#include "Mobile.h"
#include "Shop.h"
#include "Editors.h"
#include "ListEditor.h"
#include "Simulator.h"

#include <fstream.h>
#include <unistd.h>
#include <linux/termios.h>
#include <curses.h>

class File
{
public:
    File(void) { }
    File(const char* n, BaseListEditor* e)
    {
	name = n;
	editor = e;
    }
    ~File(void)
    {
	if(editor) delete editor;
    }
    
    void		Edit(void)	{ if(editor) editor->Edit(); }
    const char*		Name(void)	{ return name; }

    int			Write(void)	{ return editor->Write(); }

private:
    const char*		name;
    BaseListEditor*	editor;
};

class FileList : public BaseListEditor
{
public:
    FileList(int argc, char** argv);
    ~FileList(void);
    
    int			Read() { return 0; };
    int			Write() { return 0; };
    
    void		EditItem(int item);
    VNUM		GetVNum(int item) const;
    const char*		GetName(int item) const;
    void		SortItems(void);
    
    void		DeleteItem(int item);
    void		CreateItem(void);
    void		CloneItem(int item);

private:
    File**		list;
};
    
typedef ListEditor<Object> ObjectListEditor;
extern istream& operator>>(istream&, ListEditor<Object>&);
extern ostream& operator<<(ostream&, ListEditor<Object>&);

typedef ListEditor<Mobile> MobileListEditor;
extern istream& operator>>(istream&, ListEditor<Mobile>&);
extern ostream& operator<<(ostream&, ListEditor<Mobile>&);

typedef ListEditor<Shop> ShopListEditor;
extern istream& operator>>(istream&, ListEditor<Shop>&);
extern ostream& operator<<(ostream&, ListEditor<Shop>&);

extern istream& operator>>(istream&, ListEditor<Room>&);
extern ostream& operator<<(ostream&, ListEditor<Room>&);

class RoomListEditor : public ListEditor<Room>
{
public:
    RoomListEditor(const char* file, int max);
    
    virtual int		DoCommand(int command);
    
protected:
    virtual void	DoSimulate(void);
};


main(int argc, char** argv)
{
    initscr();
	    
    FileList		files(argc, argv);

    files.Edit();
    
    endwin();
}

FileList::FileList(int argc, char** argv)
    : BaseListEditor("files", 0, argc - 1)
{
    int i, cnt;
    
    list = new File*[argc - 1];
    
    elems = list;

    for(i = 1, cnt = 0 ; argv[i] ; ++i)
    {
	const char* suffix = strrchr(argv[i], '.');
	BaseListEditor*	editor = 0;

	if(!suffix)
	    goto unknown;
	else if(!strcmp(suffix, ".obj"))
	{
	    editor = new ObjectListEditor(argv[i], 30000);
	}
	else if(!strcmp(suffix, ".wld"))
	{
	    editor = new RoomListEditor(argv[i], 30000);
	}
	else if(!strcmp(suffix, ".mob"))
	{
	    editor = new MobileListEditor(argv[i], 30000);
	}
	else if(!strcmp(suffix, ".shp"))
	{
	    editor = new ShopListEditor(argv[i], 30000);
	}
	else
	{
	unknown:
	    cerr << "Unknown file type: " << argv[i] << "\n";
	    continue;
	}
	
	if(editor->Read())
	{
	    delete editor;
	    continue;
	}
	
	list[cnt++] = new File(argv[i], editor);
    }

    Items(cnt);
}

FileList::~FileList(void)
{
    for(int i = 0 ; i < Items() ; ++i)
    {
	if(list[i]->Write())
	    cerr << "Error writing file: " << list[i]->Name() << '\n';
    }
}

void FileList::EditItem(int item)
{
    if(list[item])	list[item]->Edit();
}

VNUM FileList::GetVNum(int item) const
{
    return item;
}

const char* FileList::GetName(int item) const
{
    return list[item] ? list[item]->Name() : "";
}

void FileList::SortItems(void)
{
}

void FileList::DeleteItem(int)
{
}

void FileList::CreateItem(void)
{
}

void FileList::CloneItem(int)
{
}



RoomListEditor::RoomListEditor(const char* name, int max)
: ListEditor<Room>(name, max)
{
}

int RoomListEditor::DoCommand(int cmd)
{
    switch(cmd)
    {
    case cMUD:
	DoSimulate();
	break;
	
    default:
	return ListEditor<Room>::DoCommand(cmd);
    }
    
    return 1;
}

void RoomListEditor::DoSimulate(void)
{
    Simulator	simulator(list, max, &items, curItem);
	    
    simulator.Run();

    DrawFrame();
    DrawItems();
}
