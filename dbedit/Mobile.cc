#pragma implementation "ItemDescEditor.h"

#include "Mobile.h"
#include "ItemDescEditor.h"
#include "constants.h"
#include "diku.h"
#include "misc.h"

#include <string.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#define EDIT_COLS	78
#define EDIT_LINES	21

typedef ItemDesc<Mobile>		MobileItemDesc;

enum
{
    itemNumber,
    itemName,
    itemAction,
    itemView,
    itemDescription,
    itemRace,		// select
    itemPosition,	// select
    itemDefPosition,	// select
    itemSex,		// select
    itemSpeed,		// number
    itemLevel,		// number
    itemHitRoll,	// number
    itemArmor,		// number
    itemDamage,		// number
    itemMobAct,		// flags
    itemAffects,	// flags
    itemMaxHit,		// number
    itemMaxMana,	// number
    itemMaxMove,	// number
    itemAlignment,	// number
    itemGold,		// number
    itemExp,		// number
    itemImmune,		// flags
    itemResist,		// flags
    itemSusc,		// flags
    itemSound,		// string
    itemDistant,	// string
    itemProcsLabel,	// strings
    itemProcs,		// strings
    MobileItemCount = itemProcs + 4
    };

MobileItemDesc MobileItems[MobileItemCount] = 
{
    { "VNum: ",		1,  1,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "Name: ", 	21, 1,	&Mobile::EditString,	&Mobile::DrawString },
    { "Action:  ",	1,  2,	&Mobile::EditString,	&Mobile::DrawString },
    { "View:    ", 	1,  3,	&Mobile::EditString,	&Mobile::DrawString },
    { "Desc:   ",	1,  4,	&Mobile::EditString,	&Mobile::DrawString },

    { "Race:",		1,  11,	&Mobile::EditSelect,	&Mobile::DrawSelect },
    { "Position: ",	21, 11,	&Mobile::EditSelect,	&Mobile::DrawSelect },
    { "Def. Pos: ",	41, 11,	&Mobile::EditSelect,	&Mobile::DrawSelect },
    { "Sex: ",		61, 11,	&Mobile::EditSelect,	&Mobile::DrawSelect },

    { "Speed: ",	1,  12,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "Level: ",	16, 12,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "To Hit: ",	31, 12,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "Armor: ",	46, 12,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "Damage: ",	61, 12,	&Mobile::EditString,	&Mobile::DrawString },

    { "Acts: ",		1,  13,	&Mobile::EditFlags,	&Mobile::DrawFlags },
    { "Affected By: ",	1,  14,	&Mobile::EditFlags,	&Mobile::DrawFlags },

    { "HPs: ",		1,  15,	&Mobile::EditString,	&Mobile::DrawString },
    { "Mana: ",		27, 15,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "Move: ",		53, 15,	&Mobile::EditNumber,	&Mobile::DrawNumber },

    { "Align: ",	1,  16,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "Gold: ",		27, 16,	&Mobile::EditNumber,	&Mobile::DrawNumber },
    { "Exp: ",		53, 16,	&Mobile::EditNumber,	&Mobile::DrawNumber },

    { "Immune: ",	1,  17,	&Mobile::EditFlags,	&Mobile::DrawFlags },
    { "Resist: ",	1,  18,	&Mobile::EditFlags,	&Mobile::DrawFlags },
    { "Susc: ",		1,  19,	&Mobile::EditFlags,	&Mobile::DrawFlags },
    { "Sound: ",	1,  20,	&Mobile::EditString,	&Mobile::DrawString },
    { "Distant: ",	1,  21,	&Mobile::EditString,	&Mobile::DrawString },

    { "Procs: ",	60, 17,	NULL,			&Mobile::DrawLabel },
    { "",		60, 18,	&Mobile::EditString,	&Mobile::DrawString },
    { "",		60, 19,	&Mobile::EditString,	&Mobile::DrawString },
    { "",		60, 20,	&Mobile::EditString,	&Mobile::DrawString },
    { "",		60, 21,	&Mobile::EditString,	&Mobile::DrawString },
    
};

class MobileEditor : public ItemDescEditor<Mobile>
{
public:
    MobileEditor(Mobile* mob) 
	: ItemDescEditor<Mobile>(mob, mob->Name(),
				 MobileItems, MobileItemCount,
				 EDIT_LINES, EDIT_COLS)
    {
    };

    int			DoCommand(int cmd);
};


Mobile::Mobile(void)
    : mob_act(action_bits, action_bits_count),
      affects(affected_bits, affected_bits_count),
      race(race_names, race_names_count),
      position(position_types, position_types_count),
      def_position(position_types, position_types_count),
      sex(sex_type, sex_type_count),
      immune(immunity_names, immunity_names_count),
      resist(immunity_names, immunity_names_count),
      susc(immunity_names, immunity_names_count)
{
    number = 0;
    
    type = 'A';
    
    name = strdup("name");
    action = strdup("action");
    view = strdup("view");
    description = strdup("description");
    
    alignment = 0;
    
    speed = 1;
    
    level = 1;
    max_hit = 0;
    damage = 0;
    Standardize();

    max_mana = 0;
    max_move = 0;
    
    gold = 0;
    exp = 0;

    sound = 0;
    distant = 0;

    position = 7;
    def_position = 7;

    for(int i = 0 ; i < Mobile::MAX_MOB_PROC ; ++i)
	procs[i] = 0;
}

Mobile::Mobile(const Mobile& src)
    : mob_act(src.mob_act),
      affects(src.affects),
      race(src.race),
      position(src.position),
      def_position(src.def_position),
      sex(src.sex),
      immune(src.immune),
      resist(src.resist),
      susc(src.susc)
{
    type = src.type;
    
    number = src.number;
    
    name = src.name ? strdup(src.name) : 0;
    action = src.action ? strdup(src.action) : 0;
    view = src.view ? strdup(src.view) : 0;
    description = src.description ? strdup(src.description) : 0;
    
    alignment = src.alignment;
    
    speed = src.speed;
    
    level = src.level;
    hitroll = src.hitroll;
    armor = src.armor;
    
    damage = src.damage ? strdup(src.damage) : 0;
    max_hit = src.max_hit ? strdup(src.max_hit) : 0;
    max_mana = src.max_mana;
    max_move = src.max_move;
    
    gold = src.gold;
    exp = src.exp;

    sound = src.sound ? strdup(src.sound) : 0;
    distant = src.distant ? strdup(src.distant) : 0;

    for(int i = 0 ; i < Mobile::MAX_MOB_PROC ; ++i)
	procs[i] = src.procs[i] ? strdup(src.procs[i]) : 0;
}

Mobile& Mobile::operator=(const Mobile& src)
{
    type = src.type;
    
    mob_act = src.mob_act;
    affects = src.affects;
    race = src.race;
    position = src.position;
    def_position = src.def_position;
    sex = src.sex;
    immune = src.immune;
    resist = src.resist;
    susc = src.susc;

    number = src.number;
    
    name = src.name ? strdup(src.name) : 0;
    action = src.action ? strdup(src.action) : 0;
    view = src.view ? strdup(src.view) : 0;
    description = src.description ? strdup(src.description) : 0;
    
    alignment = src.alignment;
    
    speed = src.speed;
    
    level = src.level;
    hitroll = src.hitroll;
    armor = src.armor;
    
    damage = src.damage ? strdup(src.damage) : 0;
    max_hit = src.max_hit ? strdup(src.max_hit) : 0;
    max_mana = src.max_mana;
    max_move = src.max_move;
    
    gold = src.gold;
    exp = src.exp;

    sound = src.sound ? strdup(src.sound) : 0;
    distant = src.distant ? strdup(src.distant) : 0;

    for(int i = 0 ; i < Mobile::MAX_MOB_PROC ; ++i)
	procs[i] = src.procs[i] ? strdup(src.procs[i]) : 0;

    return *this;
}

Mobile::~Mobile(void)
{
    if(name)		free(name);
    if(action)		free(action);
    if(view)		free(view);
    if(description)	free(description);
    if(sound)		free(sound);
    if(distant)		free(distant);

    for(int i = 0 ; i < MAX_MOB_PROC ; ++i)
	if(procs[i])
	    free(procs[i]);
}

int Mobile::Edit(void)
{
    MobileEditor	editor(this);

    return editor.Edit();
}

int Mobile::Standardize(void)
{
    char buf[32];

    switch(level)
    {
    case 1:
	Damage("1d3");	
	MaxHit("1d4");
	break;
    case 2:
	Damage("1d4");
	MaxHit("2d5");
	break;
    case 3:
	Damage("1d6");
	MaxHit("3d6");
	break;
    case 4:
	Damage("4d7");
	goto damage;
    case 5:
	Damage("5d8");
	goto damage;
    default:
    {
	double hps = level;

	hps = .7322 * hps * hps + 2.5506 * hps - 11.934;
	hps -= (double) level * 4.5;
	snprintf(buf, sizeof(buf), "%ldd8+%ld", level, (long) hps);
	MaxHit(buf);
    }

    damage:
    {
	dword dice = (level + 9) / 10;
	dword bonus = level - (dice * 9 / 2);

	snprintf(buf, sizeof(buf), "%ldd8+%ld", dice, bonus);
	Damage(buf);
	break;
    }

    }

    hitroll = 21 - level;

    armor = 21 - level;

    speed = (level + 9) / 10;
    if(speed > 6)
	speed = 6;

    return 1;
}

const EVAL_W = 30;
const EVAL_H = 8;

void Mobile::Evaluate(void)
{
    CursesWindow	window(EVAL_H, EVAL_W,
			       (LINES - EVAL_H) / 2, (COLS - EVAL_W) / 2);
    double		hp_level;
    int			use = 0;

    // title/frame
    window.erase();
    window.box('|', '-');
    window.mvaddstr(0, (EVAL_W - strlen(Name())) / 2, Name());

    hp_level = 2.5506 * 2.5506 - 4 * .7322 * (-11.934 - 
					      DoDieRolls(max_hit, 1));
    hp_level = -2.5506 + sqrt(hp_level) / 2. / .7322;

    window.mvprintw(1, 2, "Level:           %4d", level);
    window.mvprintw(2, 2, "Dam:   %-9s %4d", damage, DoDieRolls(damage, 1));
    window.mvprintw(3, 2, "Hps:   %-9s %4d", max_hit, (int) hp_level);
    window.mvprintw(4, 2, "AC:    %-9d %4d", armor, 21 - armor);
    window.mvprintw(5, 2, "ToHit: %-9d %4d", hitroll, 21 - hitroll);

    use = (DoDieRolls(damage, 1) * 3 +
	   (int) hp_level * 3) / 6;

    window.mvprintw(6, 2, "Use:             %4d", use);

    // get it drawn
    refresh();

    // wait for acknowledgement
    window.getch();
}

void Mobile::Name(const char* n)
{
    if(name)	free(name);
    name = n ? strdup(n) : 0;
}

void Mobile::Action(const char* n)
{
    if(action)	free(action);
    action = n ? strdup(n) : 0;
}

void Mobile::View(const char* n)
{
    if(view)	free(view);
    view = n ? strdup(n) : 0;
}

void Mobile::Description(const char* n)
{
    if(description)	free(description);
    description = n ? strdup(n) : 0;
}

void Mobile::MaxHit(const char* n)
{
    if(max_hit)	free(max_hit);
    max_hit = n ? strdup(n) : 0;
}

void Mobile::Damage(const char* n)
{
    if(damage)	free(damage);
    damage = n ? strdup(n) : 0;
}


void Mobile::DrawLabel(Editor* win, int index, int high)
{
    win->move(MobileItems[index].line, MobileItems[index].col);
    
    if(high)
	win->standout();
    
    win->addstr(MobileItems[index].label);
    
    if(high)
	win->standend();
}


int Mobile::EditString(int index)
{
    char*	title = MobileItems[index].label;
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
	title = "Short";
	break;

    case itemView:
	str = &view;
	lines = LINES - 3;
	title = "View";
	break;

    case itemDescription:
	str = &description;
	lines = LINES - 3;
	title = "Description";
	break;

    case itemDamage:
	str = &damage;
	cols = 30;
	break;
	
    case itemMaxHit:
	str = &max_hit;
	cols = 30;
	break;
	
    case itemSound:
	str = &sound;
	break;
	
    case itemDistant:
	str = &distant;
	break;

    case itemProcs + 0:
    case itemProcs + 1:
    case itemProcs + 2:
    case itemProcs + 3:
    case itemProcs + 4:
	str = &procs[index - itemProcs];
	title = "Special Proc";
	break;
	
    default:
	return 0;
    }

    StringEditor	editor(str, title, lines, cols);
    
    return editor.Edit();
}

void Mobile::DrawString(Editor* win, int index, int high)
{
    char*	src = 0;
    int		lines = 1, cols = 0;
    int		line = MobileItems[index].line;
    int		col = MobileItems[index].col;
    
    win->move(line, col);

    if(high)
	win->standout();

    win->printw(" %s", MobileItems[index].label);
    col += strlen(MobileItems[index].label) + 1;
    
    switch(index)
    {
    case itemName:
	src = name;
	break;
    case itemView:
	src = view;
	break;
    case itemAction:
	src = action;
	break;
    case itemDescription:
	src = description;
	lines = 6;
	cols = 78;
	col = 1;
	break;
    case itemDamage:
	src = damage;
	break;
    case itemMaxHit:
	src = max_hit;
	break;
    case itemSound:
	src = sound;
	break;
    case itemDistant:
	src = distant;
	break;
    case itemProcs + 0:
    case itemProcs + 1:
    case itemProcs + 2:
    case itemProcs + 3:
    case itemProcs + 4:
	{
	    int	i = index - itemProcs;
	    src = procs[i] ? procs[i] : ">>NONE<<";
	}
	break;
    }

    if(src)
    {
	if(cols == 0)
	    cols = 77 - col;
    
	win->DrawString(src,
			MobileItems[index].line, col,
			lines, cols);
    }
    
    if(high)
	win->standend();

    win->move(MobileItems[index].line, MobileItems[index].col);
}

int Mobile::EditNumber(int index)
{
    long*		val;
    const char*		name;
    int			rval, old = 0;

    switch(index)
    {
    case itemNumber:	val = &number;	name = "VNum";	break;
    case itemSpeed:	val = &speed;	name = "Speed";	break;
    case itemLevel:	val = &level;	name = "Level";	old = level; break;
    case itemHitRoll:	val = &hitroll;	name = "Hit Roll"; break;
    case itemArmor:	val = &armor;	name = "Armor";	break;
    case itemMaxMana:	val = &max_mana;name = "Mana";	break;
    case itemMaxMove:	val = &max_move;name = "Move";	break;
    case itemAlignment:	val = &alignment;name = "Align";break;
    case itemGold:	val = &gold;	name = "Gold";	break;
    case itemExp:	val = &exp;	name = "Exp";	break;
    default:		return 0;
    }

    {
	NumberEditor	editor(val, name);

	rval = editor.Edit();
    }

    if(rval && (index == itemLevel) && (old == 1))
	Standardize();

    return rval;
}

void Mobile::DrawNumber(Editor* win, int index, int high)
{
    dword	val = 0;
    
    switch(index)
    {
    case itemNumber:	val = number;			break;
    case itemSpeed:	val = speed;			break;
    case itemLevel:	val = level;			break;
    case itemHitRoll:	val = hitroll;			break;
    case itemArmor:	val = armor;			break;
    case itemMaxMana:	val = max_mana;			break;
    case itemMaxMove:	val = max_move;			break;
    case itemAlignment:	val = alignment;		break;
    case itemGold:	val = gold;			break;
    case itemExp:	val = exp;			break;
    default:						break;
    }
    
    win->move(MobileItems[index].line, MobileItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %ld", MobileItems[index].label, val);
    
    if(high)
	win->standend();

    win->move(MobileItems[index].line, MobileItems[index].col);
}

int Mobile::EditFlags(int index)
{
    switch(index)
    {
    case itemMobAct:	return mob_act.Edit("Mob acts");
    case itemAffects:	return affects.Edit("Affected by");
    case itemImmune:	return immune.Edit("Immune to");
    case itemResist:	return resist.Edit("Resistant to");
    case itemSusc:	return susc.Edit("Susceptible to");
    }

    return 0;
}

void Mobile::DrawFlags(Editor* win, int index, int high)
{
    char	buf[256];
    int		col = MobileItems[index].col;
    int		cols = 0;
    
    win->move(MobileItems[index].line, col);

    if(high)
	win->standout();

    win->printw(" %s ", MobileItems[index].label);
    col += strlen(MobileItems[index].label) + 2;

    switch(index)
    {
    case itemMobAct:
	mob_act.Describe(buf, sizeof(buf));
	break;
    case itemAffects:
	affects.Describe(buf, sizeof(buf));
	break;
    case itemImmune:
	immune.Describe(buf, sizeof(buf));
	cols = 60 - col;
	break;
    case itemResist:
	resist.Describe(buf, sizeof(buf));
	cols = 60 - col;
	break;
    case itemSusc:	
	susc.Describe(buf, sizeof(buf));
	cols = 60 - col;
	break;
    default:
	break;
    }
    
    if(!cols)
	cols = 78 - col;

    win->DrawString(buf, MobileItems[index].line, col, 1, cols);
    
    if(high)
	win->standend();

    win->move(MobileItems[index].line, MobileItems[index].col);
}

int Mobile::EditSelect(int index)
{
    switch(index)
    {
    case itemRace:		return race.Edit("Race");
    case itemPosition:		return position.Edit("Race");
    case itemDefPosition:	return def_position.Edit("Race");
    case itemSex:		return sex.Edit("Race");
    }

    return 0;
}

void Mobile::DrawSelect(Editor* win, int index, int high)
{
    char		buf[256];
    
    switch(index)
    {
    case itemRace:		race.Describe(buf, sizeof(buf));	break;
    case itemPosition:		position.Describe(buf, sizeof(buf));	break;
    case itemDefPosition:	def_position.Describe(buf, sizeof(buf));break;
    case itemSex:		sex.Describe(buf, sizeof(buf));		break;
    default:	return;
    }

    win->move(MobileItems[index].line, MobileItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %s", MobileItems[index].label, buf);
    
    if(high)
	win->standend();
}



istream& operator>>(istream& str, Mobile& mob)
{
    char	buf[256];
    int		i;
    extern int gVerbose;

    str >> mob.number;

    if(gVerbose)
	cerr << mob.number << "\r";

    str.getline(buf, sizeof(buf));
    
    mob.Name(diku_read_string(str));
    mob.Action(diku_read_string(str));
    mob.View(diku_read_string(str));
    mob.Description(diku_read_string(str));
    
    str >> mob.mob_act >> mob.affects >> mob.alignment;
    
    do
    {
	mob.type = 'X';
	str >> mob.type;
    }
    while(!str.eof() && isspace(mob.type));
    
    switch(mob.type)
    {
    case 'A':
    case 'B':
    case 'L':
	str >> mob.speed;
	mob.speed++;
	// fall through

    case 'S':
    case 'N':
	str >> mob.level >> mob.hitroll >> mob.armor;
	
	str >> buf;
	mob.MaxHit(buf);
	
	str >> buf;
	mob.Damage(buf);
	
	str >> mob.gold;
	if(mob.gold == -1)
	    str >> mob.gold >> mob.exp >> mob.race;
	else
	    str >> mob.exp;
	
	str >> mob.position >> mob.def_position >> mob.sex;
	if(mob.sex < 3)
	{
	    mob.resist = 0;
	    mob.immune = 0;
	    mob.susc = 0;
	}
	else if(mob.sex < 6)
	{
	    mob.sex = mob.sex - 3;
	    str >> mob.resist >> mob.immune >> mob.susc;
	}
	
	str.getline(buf, sizeof(buf));
	
	if(mob.type == 'L')
	{
	    mob.sound = diku_read_string(str);
	    mob.distant = diku_read_string(str);
	}

    }
    
    do
    {
	char cmd;
	
	if(str >> cmd, str.eof())
	    break;
	
	switch(cmd)
	{
	case 'P':
	    str.getline(buf, sizeof(buf));
	    str.getline(buf, sizeof(buf));
	    for(i = 0 ; i < Mobile::MAX_MOB_PROC ; ++i)
		if(!mob.procs[i])
		{
		    mob.procs[i] = strdup(buf);
		    break;
		}
	    if(i >= Mobile::MAX_MOB_PROC)
	    {
		cerr << "Too many special procs mob #" << mob.number << "\n";
	    }
	    break;

	case 'S':
	    str.getline(buf, sizeof(buf));
	    mob.sound = diku_read_string(str);
	    break;
	    
	case 'F':
	    str.getline(buf, sizeof(buf));
	    mob.distant = diku_read_string(str);
	    break;
	    
	case '#':
	case '$':
	    str.putback(cmd);
	    return str;
	}
    }
    while(!str.eof());
    
    return str;
}

ostream& operator<<(ostream& str, Mobile& mob)
{
    str << '#' << mob.number << '\n';
    
    str << mob.name << "~\n";
    str << mob.action << "~\n";
    str << mob.view << "~\n";
    str << mob.description << "~\n";
    
    str << mob.mob_act << ' ' << mob.affects << ' '
	<< mob.alignment << ' ' << mob.type;
    if(mob.type == 'A' || mob.type == 'B' || mob.type == 'L')
	str << ' ' << (mob.speed - 1) << '\n';
    else
	str << '\n';

    str << mob.level << ' ' << mob.hitroll << ' ' << mob.armor << ' '
	<< mob.max_hit << ' ' << mob.damage << '\n';
    
    if(mob.race)
	str << "-1 " << mob.gold << ' ' << mob.exp << ' ' << mob.race << '\n';
    else
	str << mob.gold << ' ' << mob.exp << '\n';
    
    str << mob.position << ' ' << mob.def_position << ' ';
    if(mob.immune || mob.resist || mob.susc)
	str << (mob.sex + 3) << ' ' << mob.resist << ' '
	    << mob.immune << ' ' << mob.susc << '\n';
    else
	str << mob.sex << '\n';

    if(mob.type == 'L')
    {
	str << mob.sound << "~\n";
	str << mob.distant << "~\n";
    }
    mob.type = 'A';
    
    for(int i = 0 ; i < Mobile::MAX_MOB_PROC ; ++i)
	if(mob.procs[i] && *mob.procs[i])
	    str << "P\n" << mob.procs[i] << "\n";

    if(mob.sound)
	str << "S\n" << mob.sound << "~\n";
    
    if(mob.distant)
	str << "F\n" << mob.distant << "~\n";
    
    return str;
}

int MobileEditor::DoCommand(int cmd)
{
    switch(cmd)
    {
    case cSTANDARDIZE:	
	item->Standardize();
	SetChanged(1);
	Redraw(0);
	break;
    case cEVALUATE:	
	item->Evaluate();
	Redraw(0);
	break;
    default:
	return ItemDescEditor<Mobile>::DoCommand(cmd);
    }

    return 1;
}
