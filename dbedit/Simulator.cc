#include "edit.h"
#include "Simulator.h"
#include "Room.h"
#include "constants.h"

#include <ctype.h>

#define	MOVE_HELP					\
      "usage: n|e|s|w|u|d\n"				\
      "  Move one room in the requested direction\n",	\
      0

Simulator::CommandTable	Simulator::commands[] = 
{
    { "n",		&Simulator::CmdMove,	MOVE_HELP },
    { "e",		&Simulator::CmdMove,	MOVE_HELP },
    { "s",		&Simulator::CmdMove,	MOVE_HELP },
    { "w",		&Simulator::CmdMove,	MOVE_HELP },
    { "u",		&Simulator::CmdMove,	MOVE_HELP },
    { "d",		&Simulator::CmdMove,	MOVE_HELP },

    { "quit",		&Simulator::CmdQuit,
      "usage: quit\n"
      "  Quit the simulator and return to the room list\n",
      "    quit -	Return to the room list window\n"
      },

    { "look",		&Simulator::CmdLook,
      "usage: look\n"
      "  Re-display the current room.\n",
      "    look -	Look around the current room\n"
      },

    { "goto",		&Simulator::CmdGoto,
      "usage: goto <room#>\n"
      "  Move to the indicated room\n",
      "    goto -	Zap to an existing room\n"
      },

    { "dig",		&Simulator::CmdDig,
      "usage: dig <dir>[/<rdir>] #<room>|\"name\"\n"
      "  Create an exit in the direction <dir>, if /<rdir> is also\n"
      "specified then a return exit will be created.  If #<VNUM> is\n"
      "given then the exit will be created to an already existing\n"
      "room.  If \"name\" is given then a new room will be created\n"
      "with the given name.  Note that if name consists of multiple\n"
      "rooms then it must be quoted with \"\n",
      "    dig -	Create a new exit\n"
      },
    
    { "edit",		&Simulator::CmdEdit,
      "usage: edit\n"
      "  Open a room editor on the current room.\n",
      "    edit -	Open a room editor on the current room\n"
      },

    { "exits",		&Simulator::CmdExits,
      "usage: exits\n"
      "  Display a list of valid exits from the room.\n",
      "    exits -	Display exits from the current room\n"
      },

    { "help",		&Simulator::CmdHelp,
      "usage: help [topic ...]\n"
      "  Display this message or help on a particular command\n",
      "    help -	general help or help on a command\n"
      },
    
    { "teleport",	&Simulator::CmdTeleport,
      "usage: teleport\n"
      "  If the current room is a teleport room, teleport as specified\n"
      "by the rooms teleport flags and destination.\n",
      "    teleport -   follow a teleport\n"
      },
    
    { 0 }
};
	 

Simulator::Simulator(Room** l, int m, int* c, int start)
    : NCursesWindow(LINES, COLS, 0, 0)
{
    rooms = l;
    max = m;
    count = c;
    room = rooms[start];
    location = room->number;
    scrollok(1);
}

void Simulator::Run(void)
{
    char	buf[256];
    char*    	argv[256];
    int		argc;
    int		quit;

    clear();
    
    ShowRoom();

    do
    {
	if(GetCommand(buf, sizeof(buf)) < 0)
	    break;
	
	argc = MakeCommand(buf, argv, sizeof(argv) / sizeof(*argv));
	
	if(argc)
	    quit = DoCommand(argc, argv);
	else
	    quit = 0;
    }
    while(!quit);
}

int Simulator::GetCommand(char* buf, int)
{
    char*	ptr;
    int		c;
    
    printw("\n%d> ", room->VNum());
    
    refresh();
    
    for(ptr = buf ; (c = getch()) != '\n' ; )
    {
	switch(c)
	{
	case cREDRAW:
	    refresh();
	    break;

	case CTRL('u'):
	    while(ptr > buf)
	    {
		ptr--;
		addstr("\b \b");
	    }
	    refresh();
	    break;
	    
	case '\b':
	case 0177:
	    if(ptr > buf)
	    {
		ptr--;
		addstr("\b \b");
		refresh();
	    }
	    break;

	case EOF:
	    return EOF;
	    
	default:
	    if(isprint(c))
	    {
		*ptr++ = c;
		addch(c);
		refresh();
	    }
	    else
		putchar(CTRL('g'));
	    break;
	}
    }
    
    addch('\n');
    
    *ptr = 0;
    
    return ptr - buf;
}

int Simulator::MakeCommand(char* buf, char** argv, int)
{
    int		argc = 0;
    
    do
    {
	while(isspace(*buf))
	    buf++;
	
	if(!*buf)
	    break;
	else if(*buf == '"')
	{
	    *buf++ = 0;
	    argv[argc++] = buf;
	    while(buf[0] && (buf[0] != '"' || buf[-1] == '\\'))
		buf++;
	    if(!*buf)
	    {
		addstr("Unterminated string\n");
		return 0;
	    }
	    *buf++ = 0;
	}
	else
	{
	    argv[argc++] = buf;
	    while(*buf && !isspace(*buf))
		buf++;
	    if(*buf)
		*buf++ = 0;
	}
    } while(*buf);
    
    argv[argc] = 0;
    
    return argc;
}

int Simulator::DoCommand(int argc, char** argv)
{
    if(argc <= 0)
	return 0;
    
    CommandTable*	found;
    
    if((found = FindCommand(argv[0])) != NULL)
	return (this->*found->proc)(argc, argv);

    return 0;
}

Simulator::CommandTable* Simulator::FindCommand(const char* name)
{
    int				len = strlen(name);
    Simulator::CommandTable	*found = 0;
    int				ambiguous = 0;
    
    for(Simulator::CommandTable* ptr = commands ; ptr->name ; ptr++)
    {
	if(!strcmp(name, ptr->name))		// return exact match
	    return ptr;
	
	if(!strncmp(name, ptr->name, len))	// check abbreviation
	{
	    if(ambiguous)
		printw(", %s", ptr->name);
	    else if(found)
	    {
		ambiguous++;
		printw("Ambiguous Command: %s, %s", found->name, ptr->name);
		found = 0;
	    }
	    else
		found = ptr;
	}
    }
    
    if(ambiguous)
	printw("\n");
    else if(!found)
	printw("Unknown command: %s\n", name);
    else
	return found;

    return 0;
}

int Simulator::CmdQuit(int, char**)
{
    return 1;
}

int Simulator::CmdMove(int, char** argv)
{
    VNUM	target = 0;
    
    target = GetDirection(argv[0][0]);

    if(target < 0 || room->exits[target].Available())
	printw("You can't go that way\n");
    else
	GoTo(room->exits[target].dest);
    
    return 0;
}

int Simulator::CmdLook(int, char**)
{
    ShowRoom();
    
    return 0;
}

int Simulator::CmdGoto(int argc, char** argv)
{
    if(argc < 2)
	printw("Go to where?\n");
    else
	GoTo(atoi(argv[1]));

    return 0;
}

int Simulator::CmdDig(int argc, char** argv)
{
    int		to = -1, from = -1;
    char*	ptr;
    
    if(argc != 3)
    {
	printw("usage: dig <dir>[/<rev] #<room>|\"<room name>\"\n");
	return 0;
    }
    
    if((to = GetDirection(argv[1][0])) < 0)
	return 0;
	
    for(ptr = &argv[1][1] ; *ptr && *ptr != '/' ; ptr++)
	;
    if(*ptr == '/')
    {
	if((from = GetDirection(ptr[1])) < 0)
	    return 0;
    }

    if(argv[2][0] == '#')	// dig to existing room
    {
	int		dest = atoi(argv[2] + 1);
	int		index = FindRoom(dest);

	if(index < 0)
	{
	    printw("No such room: #%d\n", dest);
	    return 0;
	}
	
	room->exits[to].dest = dest;

	if(from >= 0)
	    rooms[index]->exits[from].dest = location;
    }
    else			// dig to new room
    {
	Room*		nr = new Room;
	int		index = (*count)++;
	
	nr->Name(argv[2]);
	nr->number = rooms[index - 1]->number + 1;
	rooms[index] = nr;
	
	room->exits[to].dest = nr->number;
	
	if(from >= 0)
	    nr->exits[from].dest = location;

	printw("Room %d created\n", nr->number);
    }
    
    return 0;
}

int Simulator::CmdEdit(int, char**)
{
    room->Edit();

    touchwin();
    
    return 0;
}

int Simulator::CmdExits(int, char**)
{
    for(int i = 0 ; i < 6 ; ++i)
	if(!room->exits[i].Available())
	{
	    int	index = FindRoom(room->exits[i].dest);
	    
	    printw("%-5.5s -- %s (%d)\n",
		   dirs[i],
		   index >= 0 ? rooms[index]->name : ">>NONEXISTANT<<",
		   room->exits[i].dest);
	}

    return 0;
}

int Simulator::CmdHelp(int argc, char** argv)
{
    if(argc == 1)
    {
	printw("  The following commands are available:\n");
	printw("    <dir> -     Move in the requested direction: neswud\n");

	for(CommandTable* ptr = commands ; ptr->name ; ptr++)
	{
	    if(ptr->short_help)
		printw(ptr->short_help, ptr->name);
	}

	printw(
"  For more help on any of the above use \"help <cmd>\"\n"
"  Command may be abbreviated to a non-ambiguous abbreviation.\n"
	       );
    }
    else
    {
	CommandTable*	command;
    
	for(int i = 1 ; i < argc ; ++i)
	{
	    if((command = FindCommand(argv[i])) != NULL)
		printw(command->help, argv[i]);
	}
    }

    return 0;
}

int Simulator::CmdTeleport(int, char**)
{
    if(!room->tele_targ)
	printw("This is not a teleport room yet.\n");
    else
	GoTo(room->tele_targ);
    
    return 0;
}

void Simulator::ShowRoom(void)
{
    int		found = 0;
    char	type[256];
    char	flags[256];
    
    printw("#%d %s\n", room->number, room->name);
    
    room->sector_type.Describe(type, sizeof(type));
    room->flags.Describe(flags, sizeof(flags));
    
    printw("%s: %s\n", type, flags[0] ? flags : "NONE");
	   
    addstr(room->description);
    
    for(int i = 0 ; i < 6 ; ++i)
    {
	if(!room->exits[i].Available())
	{
	    if(found++)
		printw("  %s", dirs[i]);
	    else
		printw("Exits:  %s", dirs[i]);
	}
    }

    if(found)
	addch('\n');
}


int Simulator::FindRoom(VNUM rm)
{
    for(int i = 0 ; i < *count ; ++i)
	if(rooms[i]->number == rm)
	    return i;
    
    return -1;
}

void Simulator::GoTo(VNUM rm)
{
    int		index;
    
    if((index = FindRoom(rm)) >= 0)
    {
	location = rm;
	room = rooms[index];
	ShowRoom();
    }
    else
	printw("%d: No Such Room\n", rm);
}

int Simulator::GetDirection(char c)
{
    switch(c)
    {
    case 'n':	return 0;
    case 'e':	return 1;
    case 's':	return 2;
    case 'w':	return 3;
    case 'u':	return 4;
    case 'd':	return 5;
    default:	return -1;		
    }
}

