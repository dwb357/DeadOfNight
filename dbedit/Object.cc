#pragma implementation "ItemDescEditor.h"

#include "Object.h"
#include "ItemDescEditor.h"

#include <linux/termios.h>
#include "CursesW.h"
#include <string.h>
#include <stdlib.h>

#include "Editors.h"
#include "diku.h"
#include "constants.h"

#define	EDIT_COLS	78
#define	EDIT_LINES	18


typedef ItemDescEditor<Object>			ObjectEditor;
typedef ItemDesc<Object>			ObjectItemDesc;

enum
{
    itemNumber,
    itemName,
    itemAction,
    itemView,
    itemUse,
    itemType,
    itemWeight,
    itemCost,
    itemRent,
    itemValues,
    itemWear = itemValues + 4,
    itemExtra,
    itemLevel,
    itemRest,
    itemAffectLabel,
    itemExtrasLabel,
    itemProcsLabel,

    itemAffect,
    itemExtras,
    itemProcs,

    ObjectItemCount = itemAffect + 15
    };

ObjectItemDesc ObjectItems[ObjectItemCount] = 
{
    { "VNum:  ",	1,  1,	&Object::EditNumber,	&Object::DrawNumber },
    { "Name:  ", 	21, 1,	&Object::EditString,	&Object::DrawString },
    { "Action:", 	1,  2,	&Object::EditString,	&Object::DrawString },
    { "View:  ",	1,  3,	&Object::EditString,	&Object::DrawString },
    { "Use:   ",	1,  6,	&Object::EditString,	&Object::DrawString },

    { "Type: ",		1,  7,	&Object::EditSelect,	&Object::DrawSelect },
    { "Weight: ",	21, 7,	&Object::EditNumber,	&Object::DrawNumber },
    { "Cost: ",		41, 7,	&Object::EditNumber,	&Object::DrawNumber },
    { "Rent: ",		61, 7,	&Object::EditNumber,	&Object::DrawNumber },

    { "Values  0:",	1,  8,	&Object::EditNumber,	&Object::DrawNumber },
    { "1:",		27, 8,	&Object::EditNumber,	&Object::DrawNumber },
    { "2:",		45, 8,	&Object::EditNumber,	&Object::DrawNumber },
    { "3:",		63, 8,	&Object::EditNumber,	&Object::DrawNumber },

    { "Worn: ",		1,  9,	&Object::EditFlags,	&Object::DrawFlags },
    { "Extra: ",	1,  10,	&Object::EditFlags,	&Object::DrawFlags },
    { "Level: ",	1,  11,	&Object::EditNumber,	&Object::DrawNumber },
    { "Rest: ",		15, 11,	&Object::EditFlags,	&Object::DrawFlags },

    { "Affects:",	10, 13, NULL,			&Object::DrawLabel },
    { "Extra Keywords:",35, 13, NULL,			&Object::DrawLabel },
    { "Procs:",		60, 13, NULL,			&Object::DrawLabel },

    { "",		1,  14,	&Object::EditAffects,	&Object::DrawAffects },
    { "",		35, 14,	&Object::EditExtras,	&Object::DrawExtras },
    { "",		60, 14,	&Object::EditString,	&Object::DrawString },

    { "",		1,  15,	&Object::EditAffects,	&Object::DrawAffects },
    { "",		35, 15,	&Object::EditExtras,	&Object::DrawExtras },
    { "",		60, 15,	&Object::EditString,	&Object::DrawString },

    { "",		1,  16,	&Object::EditAffects,	&Object::DrawAffects },
    { "",		35, 16,	&Object::EditExtras,	&Object::DrawExtras },
    { "",		60, 16,	&Object::EditString,	&Object::DrawString },

    { "",		1,  17,	&Object::EditAffects,	&Object::DrawAffects },
    { "",		35, 17,	&Object::EditExtras,	&Object::DrawExtras },
    { "",		60, 17,	&Object::EditString,	&Object::DrawString },

    { "",		1,  18,	&Object::EditAffects,	&Object::DrawAffects },
    { "",		35, 18,	&Object::EditExtras,	&Object::DrawExtras },
    { "",		60, 18,	&Object::EditString,	&Object::DrawString }
};

typedef ItemDescEditor<Object>	ObjectEditor;

Object::Object(const Object& src)
    : type(src.type),
      wear(src.wear),
      extra(src.extra),
      rest(src.rest)
{
    int		i;
    
    number = src.number;

    name = src.name ? strdup(src.name) : 0;
    action = src.action ? strdup(src.action) : 0;
    view = src.view ? strdup(src.view) : 0;
    use = src.use ? strdup(src.use) : 0;

    weight = src.weight;
    cost = src.cost;
    rent = src.rent;
    level = src.level;
    
    for(i = 0 ; i < 4 ; ++i)
	value[i] = src.value[i];

    for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	affects[i] = src.affects[i];

    for(i = 0 ; i < MAX_OBJ_EXTRA ; ++i)
	extras[i] = src.extras[i];

    for(i = 0 ; i < MAX_OBJ_PROC ; ++i)
	procs[i] = src.procs[i] ? strdup(src.procs[i]) : 0;
}

Object& Object::operator=(const Object& src)
{
    int		i;
    
    number = src.number;
    
    wear = src.wear;
    extra = src.extra;
    rest = src.rest;
    type = src.type;

    Name(src.name);
    Action(src.action);
    View(src.view);
    Use(src.use);
    
    weight = src.weight;
    cost = src.cost;
    rent = src.rent;
    level = src.level;
    
    for(i = 0 ; i < 4 ; ++i)
	value[i] = src.value[i];

    for(i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	affects[i] = src.affects[i];

    for(i = 0 ; i < MAX_OBJ_EXTRA ; ++i)
	extras[i] = src.extras[i];

    for(i = 0 ; i < MAX_OBJ_PROC ; ++i)
	procs[i] = src.procs[i] ? strdup(src.procs[i]) : 0;

    return *this;
}

Object::Object(void)
    : type(item_types, item_types_count),
      wear(wear_bits, wear_bits_count),
      extra(extra_bits, extra_bits_count),
      rest(rest_bits, rest_bits_count)
{
    int		i;
    
    number = 0;

    name = strdup("name");
    action = strdup("action");
    view = strdup("view");
    use = strdup("use");
    
    type = 13;			// ITEM_TRASH
    wear = 0;
    extra = 0;
    rest = 0;
    level = 0;
    
    weight = 0;
    cost = 0;
    rent = 0;
    
    for(i = 0 ; i < 4 ; ++i)
	value[i] = 0;

    for(i = 0 ; i < MAX_OBJ_PROC ; ++i)
	procs[i] = 0;
}

Object::~Object(void)
{
    if(name)	free(name);
    if(action)	free(action);
    if(view)	free(view);
    if(use)	free(use);

    for(int i = 0 ; i < MAX_OBJ_PROC ; ++i)
	if(procs[i])
	    free(procs[i]);
}

void Object::Describe(char* desc, int len) const
{
    strncpy(desc, name, len);
}

int Object::Edit(void)
{
    ObjectEditor	editor(this, name, 
			       ObjectItems, ObjectItemCount,
			       EDIT_LINES, EDIT_COLS);

    return editor.Edit();
}

const char* Object::Name(const char* src)
{
    if(name)	free(name);
    return name = src ? strdup(src) : 0;
}

const char* Object::Action(const char* src)
{
    if(action)	free(action);
    return action = src ? strdup(src) : 0;
}

const char* Object::View(const char* src)
{
    if(view)	free(view);
    return view = src ? strdup(src) : 0;
}

const char* Object::Use(const char* src)
{
    if(use)	free(use);
    return use = src ? strdup(src) : 0;
}


    

int Object::EditString(int index)
{
    char*	title = 0;
    char**	str = 0;
    int		lines = 1;
    int		cols = COLS - 3;
    
    switch(index)
    {
    case itemName:	
	str = &name;
	title = "Name (keywords)";
	break; 

    case itemAction:
	str = &action;
	title = "Action";
	break;

    case itemView:
	str = &view;
	title = "View";
	lines = LINES - 3;
	break;

    case itemUse:
	str = &use;
	title = "Use";
	break;

    case itemProcs + 0:
    case itemProcs + 3:
    case itemProcs + 6:
    case itemProcs + 9:
    case itemProcs + 12:
	str = &procs[(index - itemProcs) / 3];
	title = "Special Proc";
	break;
    }

    StringEditor	editor(str, title, lines, cols);
    
    return editor.Edit();
}

void Object::DrawString(Editor* win, int index, int high)
{
    win->move(ObjectItems[index].line, ObjectItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s", ObjectItems[index].label);
    
    switch(index)
    {
    case itemName:
	win->addstr(name);
	break;
    case itemUse:
	win->addstr(use);
	break;
    case itemAction:
	win->addstr(action);
	break;
    case itemView:
	win->DrawString(view, ObjectItems[index].line + 1, 1, 2, 78);
	break;

    case itemProcs + 0:
    case itemProcs + 3:
    case itemProcs + 6:
    case itemProcs + 9:
    case itemProcs + 12:
	{
	    char* proc = procs[(index - itemProcs) / 3];
	    
	    win->DrawString((proc && *proc) ? proc : ">NONE<",
			    ObjectItems[index].line, ObjectItems[index].col,
			    1, 20);
	}
	break;
	
    }

    if(high)
	win->standend();

    win->move(ObjectItems[index].line, ObjectItems[index].col);
}

int Object::EditNumber(int index)
{
    long*		val;
    const char*		name;
    
    switch(index)
    {
    case itemNumber:	val = &number;	name = "VNum";		break;
    case itemWeight:	val = &weight;	name = "Weight";	break;
    case itemCost:	val = &cost;	name = "Cost";		break;
    case itemLevel:	val = &level;	name = "Level";		break;
    case itemRent:	val = &rent;	name = "Rent";		break;
    case itemValues:	val = &value[0];name = "Value 0";	break;
    case itemValues + 1:val = &value[1];name = "Value 1";	break;
    case itemValues + 2:val = &value[2];name = "Value 2";	break;
    case itemValues + 3:val = &value[3];name = "Value 3";	break;
    default:		return 0;
    }

    NumberEditor	editor(val, name);

    return editor.Edit();
}

void Object::DrawNumber(Editor* win, int index, int high)
{
    dword	val = 0;
    
    switch(index)
    {
    case itemNumber:	val = number;			break;
    case itemWeight:	val = weight;			break;
    case itemCost:	val = cost;			break;
    case itemLevel:	val = level;			break;
    case itemRent:	val = rent;			break;
    case itemValues:	val = value[0];			break;
    case itemValues + 1:val = value[1];			break;
    case itemValues + 2:val = value[2];			break;
    case itemValues + 3:val = value[3];			break;
    default:						break;
    }
    
    win->move(ObjectItems[index].line, ObjectItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %ld", ObjectItems[index].label, val);
    
    if(high)
	win->standend();

    win->move(ObjectItems[index].line, ObjectItems[index].col);
}

int Object::EditFlags(int index)
{
    switch(index)
    {
    case itemWear:	return wear.Edit("Can be worn");
    case itemExtra:	return extra.Edit("Object is");
    case itemRest:	return rest.Edit("Restrictions");
    }

    return 0;
}

void Object::DrawFlags(Editor* win, int index, int high)
{
    char	buf[256];
    
    switch(index)
    {
    case itemWear:	wear.Describe(buf, sizeof(buf));	break;
    case itemExtra:	extra.Describe(buf, sizeof(buf));	break;
    case itemRest:	rest.Describe(buf, sizeof(buf));	break;
    default:							break;
    }
    
    win->move(ObjectItems[index].line, ObjectItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %s", ObjectItems[index].label, buf);
    
    if(high)
	win->standend();

    win->move(ObjectItems[index].line, ObjectItems[index].col);
}

int Object::EditSelect(int)
{
    return type.Edit("Object Type");
}

void Object::DrawSelect(Editor* win, int index, int high)
{
    char		buf[256];
    
    win->move(ObjectItems[index].line, ObjectItems[index].col);

    if(high)
	win->standout();

    type.Describe(buf, sizeof(buf));
    
    win->printw(" %s %s", ObjectItems[index].label, buf);
    
    if(high)
	win->standend();
}


void Object::DrawLabel(Editor* win, int index, int high)
{
    win->move(ObjectItems[index].line, ObjectItems[index].col);
    
    if(high)
	win->standout();
    
    win->addstr(ObjectItems[index].label);
    
    if(high)
	win->standend();
}


int Object::EditAffects(int index)
{
    index = (index - itemAffect) / 3;
    return affects[index].Edit("Can Affect Char as");
}

void Object::DrawAffects(Editor* win, int index, int high)
{
    char	buf[256];
    
    win->move(ObjectItems[index].line, ObjectItems[index].col);
    
    if(high)
	win->standout();

    index = (index - itemAffect) / 3;
    affects[index].Describe(buf, sizeof(buf));

    win->addstr(buf);
    
    if(high)
	win->standend();
}


int Object::EditExtras(int index)
{
    index = (index - itemExtras) / 3;
    return extras[index].Edit("Extra Keyword");
}

void Object::DrawExtras(Editor* win, int index, int high)
{
    char	buf[256];
    
    win->move(ObjectItems[index].line, ObjectItems[index].col);
    
    if(high)
	win->standout();

    index = (index - itemExtras) / 3;
    extras[index].Describe(buf, sizeof(buf));

    win->addstr(buf);
    
    if(high)
	win->standend();
}





ostream&		operator<<(ostream& s, Object& o)
{
    int	i;
    
    s << '#' << o.number << '\n';

    s << o.name << "~\n";
    s << o.action << "~\n";
    s << o.view << "~\n";
    s << o.use << "~\n";
    
    s << o.type << ' ' << o.extra << ' ' << o.wear << ' ' << o.rest << "\n";
    s << o.value[0] << ' ' << o.value[1] << ' ' <<
	o.value[2] << ' ' << o.value[3] << "\n";
    s << o.weight << ' ' << o.cost << ' ' << o.rent << "\n";

    for(i = 0 ; i < Object::MAX_OBJ_AFFECT ; ++i)
	s << o.affects[i];

    for(i = 0 ; i < Object::MAX_OBJ_EXTRA ; ++i)
	s << o.extras[i];

    for(i = 0 ; i < Object::MAX_OBJ_PROC ; ++i)
	if(o.procs[i] && *o.procs[i])
	    s << "P\n" << o.procs[i] << "\n";

    if(o.level)
	s << "L\n" << o.level << "\n";
    
    return s;
}

istream&		operator>>(istream& s, Object& o)
{
    char	buf[256];
    int		i;
    extern int gVerbose;

    s >> o.number;

    if(gVerbose)
	cerr << o.number << "\r";

    s.getline(buf, sizeof(buf));
    
    if(o.name)		free(o.name);
    if(o.action)	free(o.action);
    if(o.view)		free(o.view);
    if(o.use)		free(o.use);
    
    o.name = diku_read_string(s);
    o.action = diku_read_string(s);
    o.view = diku_read_string(s);
    o.use = diku_read_string(s);
    
    s >> o.type >> o.extra >> o.wear >> o.rest;
    s >> o.value[0] >> o.value[1] >> o.value[2] >> o.value[3];
    s >> o.weight >> o.cost >> o.rent;
    
    s.getline(buf, sizeof(buf));
    
    do
    {
	char	cmd;
	
	if(s >> cmd, s.eof())
	    break;

	switch(cmd)
	{
	case 'A':
	    s.getline(buf, sizeof(buf));
	    for(i = 0 ; i < Object::MAX_OBJ_AFFECT ; ++i)
		if(o.affects[i].Available())
		{
		    s >> o.affects[i];
		    break;
		}
	    s.getline(buf, sizeof(buf));
	    break;

	case 'E':
	    s.getline(buf, sizeof(buf));
	    for(i = 0 ; i < Object::MAX_OBJ_EXTRA ; ++i)
		if(o.extras[i].Available())
		{
		    s >> o.extras[i];
		    break;
		}
	    if(i >= Object::MAX_OBJ_EXTRA)
	    {
		diku_read_string(s);
		diku_read_string(s);
	    }
	    break;

	case 'P':
	    s.getline(buf, sizeof(buf));
	    s.getline(buf, sizeof(buf));
	    for(i = 0 ; i < Object::MAX_OBJ_PROC ; ++i)
	    {
		if(!o.procs[i])
		{
		    o.procs[i] = strdup(buf);
		    break;
		}
	    }
	    if(i >= Object::MAX_OBJ_PROC)
	    {
		cerr << "Too many special procs obj #" << o.number << "\n";
	    }
	    break;

	case 'L':
	    s.getline(buf, sizeof(buf));
	    s >> o.level;
	    s.getline(buf, sizeof(buf));
	    break;
	    
	case '#':
	case '$':
	    s.putback(cmd);
	    return s;
	default:
	    {
		s.getline(buf, sizeof(buf));
		cerr << "Error: " << cmd << buf;
	    }
	}
    }
    while(!s.eof());

    return s;
}

