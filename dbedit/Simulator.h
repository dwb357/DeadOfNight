#ifndef SIMULATOR_H
#define SIMULATOR_H

#ifndef EDIT_H
#include "edit.h"
#endif
#ifndef ROOM_H
#include "Room.h"
#endif
#ifndef LISTEDITOR_H
#include "ListEditor.h"
#endif

#include <linux/termios.h>
#ifndef _CursesWindow_h
#include "CursesW.h"
#endif

class Simulator : public CursesWindow
{
public:
    Simulator(Room** l, int max, int* cnt, int start = 0);
    
    void		Run(void);

protected:
    struct CommandTable
    {
	const char*		name;
	int			(Simulator::*proc)(int argc, char** argv);
	const char*		help;
	const char*		short_help;
    };

    int			GetCommand(char* buf, int len);
    int			MakeCommand(char* buf, char** argv, int argc);
    int			DoCommand(int argc, char** argv);
    CommandTable*	FindCommand(const char* cmd);
    
    int			CmdQuit(int argc, char** argv);
    int			CmdLook(int argc, char** argv);
    int			CmdMove(int argc, char** argv);
    int			CmdGoto(int argc, char** argv);
    int			CmdDig(int argc, char** argv);
    int			CmdEdit(int argc, char** argv);
    int			CmdExits(int argc, char** argv);
    int			CmdTeleport(int argc, char** argv);
    int			CmdHelp(int argc, char** argv);
    
    void		ShowRoom(void);
    int			FindRoom(VNUM rm);
    void		GoTo(VNUM rm);
    int			GetDirection(char c);
    
private:
    Room**		rooms;
    int			max;
    int*		count;
    int		       	location;
    Room*		room;

    static CommandTable	commands[];
};

#endif
