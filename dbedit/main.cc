#pragma implementation "ListEditor.h"

#include "ncurses/cursesw.h"
#include "Object.h"
#include "Room.h"
#include "Mobile.h"
#include "Shop.h"
#include "Editors.h"
#include "ListEditor.h"
#include "Simulator.h"

#include "YNDialog.h"

#include <fstream.h>
#include <unistd.h>
#include <errno.h>

#include <asm/termios.h>

extern "C" 
{
#include <ncurses.h>
#include <signal.h>

int ioctl(int, int, void*);
};

class File
{
public:
    File(void) { }
    File(const char* n, BaseListEditor* e)
    {
	name = strdup(n);
	editor = e;
    }
    ~File(void)
    {
	if(editor) delete editor;
    }
    
    void		Edit(void)	{ if(editor) editor->Edit(); }
    int			Changed(void)	
				{ return editor ? editor->Changed() : 0; }

    const char*		Name(void)	{ return name; }

    int			Write(void)	{ return editor->WriteIfChanged(); }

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
    void		Describe(int item, char* name, size_t max) const;
    
    void		SortItems(void);
    
    void		DeleteItem(int item);
    void		CreateItem(void);
    void		CloneItem(int item);
    void		AppendItem(File* item);
    
    void		AddFile(const char* file);
    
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

int CheckCreate(const char* name);

inline void catch_signal(int signo, __sighandler_t handler)
{
    struct sigaction	action = { handler, { }, 0, 0 };
    
    sigemptyset(&action.sa_mask);
    sigaction(signo, &action, NULL);
}

int gVerbose = 0;

void suspend(int signo);
void terminate(int signo);
void getwinsize(void);

main(int argc, char** argv)
{
    int	opt;

    while((opt = getopt(argc, argv, "v")) != EOF)
    {
	switch(opt) {
	case 'v':	gVerbose++;				break;
	default:
	    fprintf(stderr, "%s: unknown option '%c'\n", argv[0], opt);
	    return -1;
	}
    }

    initscr();
	    
    getwinsize();

    catch_signal(SIGTSTP, suspend);	// catch ^Z
    catch_signal(SIGINT, terminate);	// catch interrupts
    
    {
	optind--;
	FileList		files(argc - optind, argv + optind);

	if(files.Items() > 0)
	    files.Edit();
    }
    
    endwin();

    nocbreak();
    echo();
}

void suspend(int)
{
    endwin();				// clean up the screen

    nocbreak();
    echo();

    kill(0, SIGSTOP);			// actually suspend process

    touchwin(curscr);			// redisplay the screen
    wrefresh(curscr);
    cbreak();

    catch_signal(SIGTSTP, suspend);	// catch future ^Z's
}

void terminate(int signo)
{
    endwin();				// clean up the screen

    nocbreak();
    echo();

    catch_signal(signo, SIG_DFL);	// so we really quit
   
    kill(0, signo);
}

void getwinsize(void)
{
    winsize	ws = { 0, 0, 0, 0};

    if(ioctl(0, TIOCGWINSZ, &ws))
	return;

    if(ws.ws_row)
	LINES = ws.ws_row;
    if(ws.ws_col)
	COLS = ws.ws_col;
}

FileList::FileList(int argc, char** argv)
    : BaseListEditor("files", 0, argc - 1)
{
    int i;
    
    list = new File*[(argc - 1) * 5];
    
    elems = list;

    Items(0);
    
    for(i = 1 ; argv[i] ; ++i)
	AddFile(argv[i]);
}

void FileList::AddFile(const char* name)
{
    const char* suffix = strrchr(name, '.');
    BaseListEditor*	editor = 0;

    if(!suffix)
    {
	char *suffixes[] = 
	{
	    "obj", "wld", "mob", "shp", 0
	    };
	
	for(char** suff = suffixes ; *suff ; suff++)
	{
	    char	buf[256];
	    sprintf(buf, "%s.%s", name, *suff);
	    AddFile(buf);
	}

	return;
    }
    else if(!strcmp(suffix, ".obj"))
    {
	editor = new ObjectListEditor(name, 30000);
    }
    else if(!strcmp(suffix, ".wld"))
    {
	editor = new RoomListEditor(name, 30000);
    }
    else if(!strcmp(suffix, ".mob"))
    {
	editor = new MobileListEditor(name, 30000);
    }
    else if(!strcmp(suffix, ".shp"))
    {
	editor = new ShopListEditor(name, 30000);
    }
    else
    {
	cerr << "Unknown file type: " << name << "\n";
	return;
    }
	
    if(editor->Read() && !CheckCreate(name))
    {
	delete editor;
	return;
    }
	
    AppendItem(new File(name, editor));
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

void FileList::Describe(int item, char* name, size_t max) const
{
    File*	file = list[item];
    
    if(file)
    {
	snprintf(name, max, "%s%s", 
		 file->Changed() ? "*" : "",
		 file->Name());
    }
    else
	name[0] = 0;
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

void FileList::AppendItem(File* file)
{
    list[items++] = file;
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

    Redraw(0);
}

int CheckCreate(const char* name)
{
    YNDialog	dialog("%s: %s", name, strerror(errno));
    return dialog.Ask("Create?");
}
