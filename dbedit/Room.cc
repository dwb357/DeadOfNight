#pragma implementation "ItemDescEditor.h"

#include "Room.h"
#include "ItemDescEditor.h"

#include "constants.h"
#include "diku.h"

#include <string.h>

#define	EDIT_COLS	78
#define EDIT_LINES	21

typedef ItemDescEditor<Room>		RoomEditor;
typedef ItemDesc<Room>			RoomItemDesc;

enum
{
    itemNumber,
    itemName,

    itemDesc,

    itemFlags,

    itemType,
    itemZone,
    itemMobLimit,

    itemRiverDir,
    itemRiverSpeed,

    itemTeleFlags,
    itemTeleTime,
    itemTeleTarg,
    itemTeleCount,

    itemExtras,
    itemExits,
    itemProcs,

    RoomItemCount = itemExtras + 21
    };

RoomItemDesc RoomItems[RoomItemCount] = 
{
    { "VNum: ",		1,  1,	&Room::EditNumber,	&Room::DrawNumber },
    { "Name: ", 	21, 1,	&Room::EditString,	&Room::DrawString },
    { "Desc:    ", 	1,  2,	&Room::EditString,	&Room::DrawString },

    { "Flags: ",	1,  11,	&Room::EditFlags,	&Room::DrawFlags },

    { "Type: ",		1,  12,	&Room::EditSelect,	&Room::DrawSelect },
    { "Zone: ",		25, 12,	&Room::EditNumber,	&Room::DrawNumber },
    { "Mob Limit: ",	50, 12,	&Room::EditNumber,	&Room::DrawNumber },

    { "River Dir: ",	1,  13,	&Room::EditSelect,	&Room::DrawSelect },
    { "River Speed: ",  21, 13, &Room::EditNumber,	&Room::DrawNumber },

    { "Tele Flags: ",	1,  14,	&Room::EditFlags,	&Room::DrawFlags },
    { "Time: ",		35, 14,	&Room::EditNumber,	&Room::DrawNumber },
    { "Target: ",	50, 14,	&Room::EditNumber,	&Room::DrawNumber },
    { "Delay: ",	65, 14,	&Room::EditNumber,	&Room::DrawNumber },

    { "Extra Keywords:", 6, 15, NULL,			&Room::DrawLabel },
    { "Exits:",		31, 15, NULL,			&Room::DrawLabel },
    { "Procs:",		60, 15, NULL,			&Room::DrawLabel },
    
    { "",		 1, 16,	&Room::EditExtras,	&Room::DrawExtras },
    { "North:",		31, 16,	&Room::EditExits,	&Room::DrawExits },
    { "",		60, 16,	&Room::EditString,	&Room::DrawString },

    { "",		 1, 17,	&Room::EditExtras,	&Room::DrawExtras },
    { "East: ",		31, 17,	&Room::EditExits,	&Room::DrawExits },
    { "",		60, 17,	&Room::EditString,	&Room::DrawString },

    { "",		 1, 18,	&Room::EditExtras,	&Room::DrawExtras },
    { "South:",		31, 18,	&Room::EditExits,	&Room::DrawExits },
    { "",		60, 18,	&Room::EditString,	&Room::DrawString },

    { "",		 1, 19,	&Room::EditExtras,	&Room::DrawExtras },
    { "West: ",		31, 19,	&Room::EditExits,	&Room::DrawExits },
    { "",		60, 19,	&Room::EditString,	&Room::DrawString },

    { "",		 1, 20,	&Room::EditExtras,	&Room::DrawExtras },
    { "Up:   ",		31, 20,	&Room::EditExits,	&Room::DrawExits },
    { "",		60, 20,	&Room::EditString,	&Room::DrawString },

    { "",		 1, 21,	&Room::EditExtras,	&Room::DrawExtras },
    { "Down: ",		31, 21,	&Room::EditExits,	&Room::DrawExits },
    { "",		60, 21,	&Room::EditString,	&Room::DrawString }

};

Room::Room(void)
    : flags(room_bits, room_bits_count),
      sector_type(sector_types, sector_types_count),
      river_dir(dirs, dirs_count),
      tele_mask(tel_type, tel_type_count)
{
    number = 0;
    name = strdup("name");
    description = strdup("description\n");
    zone = 0;
    
    river_speed = 0;
    
    moblim = 0;
    
    tele_time = 0;
    tele_targ = 0;
    tele_cnt = 0;

    for(int i = 0 ; i < Room::MAX_ROOM_PROC ; ++i)
	procs[i] = 0;
}

Room::Room(const Room& src)
    : flags(src.flags),
      sector_type(src.sector_type),
      river_dir(src.river_dir),
      tele_mask(src.tele_mask)
{
    number = 0;
    
    name = 0;
    description = 0;
    zone = src.zone;
    
    Name(src.name);
    Desc(src.description);
    
    river_speed = src.river_speed;
    
    moblim = src.moblim;
    
    tele_time = src.tele_time;
    tele_targ = src.tele_targ;
    tele_cnt = src.tele_cnt;

    for(int i = 0 ; i < Room::MAX_ROOM_PROC ; ++i)
	if(src.procs[i])
	    procs[i] = strdup(src.procs[i]);
	else
	    procs[i] = 0;
}

Room::~Room(void)
{
    if(name)		free(name);
    if(description)	free(description);
    
    for(int i = 0 ; i < Room::MAX_ROOM_PROC ; ++i)
	if(procs[i])
	    free(procs[i]);
}

Room& Room::operator=(const Room& src)
{
    number = src.number;
    
    flags = src.flags;
    
    Name(src.name);
    Desc(src.description);
    
    sector_type = src.sector_type;
    
    river_dir = src.river_dir;
    river_speed = src.river_speed;
    
    moblim = src.moblim;
    
    tele_mask = src.tele_mask;
    tele_time = src.tele_time;
    tele_targ = src.tele_targ;
    tele_cnt = src.tele_cnt;

    for(int i = 0 ; i < Room::MAX_ROOM_PROC ; ++i)
	if(src.procs[i])
	    procs[i] = strdup(src.procs[i]);
	else
	    procs[i] = 0;

    return *this;
}

int Room::Edit(void)
{
    RoomEditor		editor(this, name,
			       RoomItems, RoomItemCount,
			       EDIT_LINES, EDIT_COLS);
    
    return editor.Edit();
}

void Room::Describe(char* desc, int len) const
{
    strncpy(desc, name, len);
}

const char* Room::Name(const char* n)
{
    if(name)	free(name);
    name = n ? strdup(n) : 0;
    
    return name;
}

const char* Room::Desc(const char* d)
{
    if(description)	free(description);
    description = d ? strdup(d) : 0;
    return description;
}


int Room::EditString(int index)
{
    char*	title = 0;
    char**	str = 0;
    int		lines = 1;
    int		cols = COLS - 3;
    
    switch(index)
    {
    case itemName:
	str = &name;
	title = "Name";
	break; 

    case itemDesc:
	str = &description;
	title = "Description";
	lines = LINES - 3;
	break;
	
    case itemProcs + 3:
    case itemProcs + 6:
    case itemProcs + 9:
    case itemProcs + 12:
    case itemProcs + 15:
    case itemProcs + 18:
	str = &procs[(index - itemProcs - 3) / 3];
	title = "Special Proc";
	break;
	
    }

    StringEditor	editor(str, title, lines, cols);
    
    return editor.Edit();
}

void Room::DrawString(Editor* win, int index, int high)
{
    win->move(RoomItems[index].line, RoomItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s", RoomItems[index].label);
    
    switch(index)
    {
    case itemName:
	win->addstr(name);
	break;

    case itemDesc:
	win->DrawString(description, RoomItems[index].line + 1, 1, 7, 78);
	break;

    case itemProcs + 3:
    case itemProcs + 6:
    case itemProcs + 9:
    case itemProcs + 12:
    case itemProcs + 15:
    case itemProcs + 18:
	{
	    int	proc = (index - itemProcs - 3) / 3;
	    char* name = procs[proc];
	    
	    win->DrawString((name && *name) ? name : "<NONE>",
			    RoomItems[index].line, RoomItems[index].col,
			    1, 19);
	}
	break;
    }

    if(high)
	win->standend();

    win->move(RoomItems[index].line, RoomItems[index].col);
}

int Room::EditNumber(int index)
{
    long*		val;
    const char*		name;
    
    switch(index)
    {
    case itemNumber:	val = &number;	name = "VNum";		break;
    case itemZone:	val = &zone;	name = "Zone";		break;
    case itemMobLimit:	val = &moblim;	name = "Mob Limit";	break;
    case itemRiverSpeed:val = &river_speed;	name = "River Speed";	break;
    case itemTeleTime:	val = &tele_time;	name = "Teleport Delay";break;
    case itemTeleTarg:	val = &tele_targ;	name = "Teleport Target";break;
    case itemTeleCount:	val = &tele_cnt;	name = "Teleport Count";break;
    default:		return 0;
    }

    NumberEditor	editor(val, name);

    return editor.Edit();
}

void Room::DrawNumber(Editor* win, int index, int high)
{
    dword	val = 0;
    
    switch(index)
    {
    case itemNumber:	val = number;			break;
    case itemZone:	val = zone;			break;
    case itemMobLimit:	val = moblim;			break;
    case itemRiverSpeed:val = river_speed;		break;
    case itemTeleTime:	val = tele_time;		break;
    case itemTeleTarg:	val = tele_targ;		break;
    case itemTeleCount:	val = tele_cnt;			break;
    }
    
    win->move(RoomItems[index].line, RoomItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %ld", RoomItems[index].label, val);
    
    if(high)
	win->standend();

    win->move(RoomItems[index].line, RoomItems[index].col);
}

int Room::EditFlags(int index)
{
    switch(index)
    {
    case itemFlags:	return flags.Edit("Room Flags");
    case itemTeleFlags:	return tele_mask.Edit("Teleport Flags");
    }

    return 0;
}

void Room::DrawFlags(Editor* win, int index, int high)
{
    char	buf[256];
    
    switch(index)
    {
    case itemFlags:	flags.Describe(buf, sizeof(buf));	break;
    case itemTeleFlags:	tele_mask.Describe(buf, sizeof(buf));	break;
    }
    
    win->move(RoomItems[index].line, RoomItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %s", RoomItems[index].label, buf);
    
    if(high)
	win->standend();

    win->move(RoomItems[index].line, RoomItems[index].col);
}

int Room::EditSelect(int index)
{
    switch(index)
    {
    case itemType:	return sector_type.Edit("Sector Type");
    case itemRiverDir:	return river_dir.Edit("River Direction");
    }
    
    return 0;
}

void Room::DrawSelect(Editor* win, int index, int high)
{
    char		buf[256];
    
    switch(index)
    {
    case itemType:
	sector_type.Describe(buf, sizeof(buf));
	break;
    case itemRiverDir:
	river_dir.Describe(buf, sizeof(buf));
	break;
    default:
	return;
    }
    
    win->move(RoomItems[index].line, RoomItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %s", RoomItems[index].label, buf);
    
    if(high)
	win->standend();
}

int Room::EditExtras(int index)
{
    index = (index - itemExtras - 1) / 3;
    return extras[index].Edit("Extra Keyword");
}

void Room::DrawExtras(Editor* win, int index, int high)
{
    char	buf[256];
    
    win->move(RoomItems[index].line, RoomItems[index].col);
    
    if(high)
	win->standout();

    index = (index - itemExtras - 1) / 3;
    extras[index].Describe(buf, sizeof(buf));

    win->addstr(buf);
    
    if(high)
	win->standend();
}

int Room::EditExits(int index)
{
    index = (index - itemExits - 1) / 3;

    return exits[index].Edit(dirs[index]);
}

void Room::DrawExits(Editor* win, int index, int high)
{
    char	buf[256];

    win->move(RoomItems[index].line, RoomItems[index].col);
    
    if(high)
	win->standout();

    win->addstr(RoomItems[index].label);
    
    index = (index - itemExits - 1) / 3;
    exits[index].Describe(buf, sizeof(buf));

    win->addstr(buf);
    
    if(high)
	win->standend();
}

void Room::DrawLabel(Editor* win, int index, int high)
{
    win->move(RoomItems[index].line, RoomItems[index].col);
    
    if(high)
	win->standout();
    
    win->addstr(RoomItems[index].label);
    
    if(high)
	win->standend();
}


istream& operator>>(istream& str, Room& r)
{
    int	i;
    char cmd;
    char buf[256];
    extern int gVerbose;

    str.getline(buf, sizeof(buf));
    r.number = strtol(buf, NULL, 10);
    
    if(gVerbose)
	cerr << r.number << '\r';
    
    if(r.name)		free(r.name);
    if(r.description)	free(r.description);
    
    r.name = diku_read_string(str);
    r.description = diku_read_string(str);
    
    str >> r.zone >> r.flags >> r.sector_type;
    
    if(r.sector_type == -1)
    {
	str >> r.tele_time >> r.tele_targ >> r.tele_mask;
	if(r.tele_mask & 2)
	    str >> r.tele_cnt;
	else
	    r.tele_cnt = 0;
	str >> r.sector_type;
    }
    else
    {
	r.tele_time = 0;
	r.tele_targ = 0;
	r.tele_mask = 0;
	r.tele_cnt = 0;
    }
    
    if(r.sector_type == 7 || r.sector_type == 9)
    {
	str >> r.river_speed >> r.river_dir;
    }

    if(r.flags & 256)
	str >> r.moblim;
    
    str.getline(buf, sizeof(buf));

    do
    {
	str >> cmd;
	
	switch(cmd)
	{
	case 'E':
	    str.getline(buf, sizeof(buf));
	    if(str.eof())
		break;
	    for(i = 0 ; i < Room::MAX_ROOM_EXTRA ; ++i)
		if(r.extras[i].Available())
		{
		    str >> r.extras[i];
		    break;
		}
	    if(i >= Room::MAX_ROOM_EXTRA)
	    {
		cerr << "Too many extra keywords: room #" << r.number << "\n";
		diku_read_string(str);
		diku_read_string(str);
	    }
	    break;

	case 'S':
	    str.getline(buf, sizeof(buf));
	    break;
	    
	case 'P':
	    str.getline(buf, sizeof(buf)); // eat rest of line
	    str.getline(buf, sizeof(buf));
	    for(i = 0 ; i < Room::MAX_ROOM_PROC ; ++i)
		if(!r.procs[i])
		{
		    r.procs[i] = strdup(buf);
		    break;
		}
	    if(i >= Room::MAX_ROOM_PROC)
		cerr << "Too many special procs room #" << r.number << "\n";
	    break;
	    
	case '#':
	case '$':
	    cerr << "Room #" << r.number << ": No trailing 'S'\n";
	    str.putback(cmd);
	    return str;
	    
	case 'D':
	    str.getline(buf, sizeof(buf));
	    if(str.eof())
		break;
	    str >> r.exits[atoi(buf)];
	    break;

	default:
	    cerr << "Room #" << r.number << ": Unknown optional arg \'" 
		<< cmd << "\'\n";
	    str.getline(buf, sizeof(buf));
	    if(str.eof())
		break;
	    break;
	}	    
    }
    while(cmd != 'S' && !str.eof());
    
    return str;
}
    

ostream& operator<<(ostream& str, Room& r)
{
    int i;
    
    str << '#' << r.number << "\n";
    str << r.name << "~\n";
    str << r.description << "~\n";
    
    str << r.zone << ' ' << r.flags;
    
    if(r.tele_targ)
    {
	str << " -1 " << r.tele_time << ' ' <<
	    r.tele_targ << ' ' << r.tele_mask;
	if(r.tele_mask & 2)
	    str << ' ' << r.tele_cnt;
    }
    str << ' ' << r.sector_type;

    if(r.sector_type == 7 || r.sector_type == 9)
	str << ' ' << r.river_speed << ' ' << r.river_dir;

    if(r.flags & 256)
	str << ' ' << r.moblim;
    
    str << '\n';
    
    for(i = 0 ; i < Room::MAX_ROOM_EXIT ; ++i)
	if(!r.exits[i].Available())
	{
	    str << 'D' << i << '\n';
	    str << r.exits[i];
	}

    for(i = 0 ; i < Room::MAX_ROOM_EXTRA ; ++i)
	if(!r.extras[i].Available())
	    str << r.extras[i];

    for(i = 0 ; i < Room::MAX_ROOM_PROC ; ++i)
	if(r.procs[i] && *r.procs[i])
	    str << "P\n" << r.procs[i] << '\n';
    
    return str << "S\n";
}
