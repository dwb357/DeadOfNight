#include "system.h"

#include <iostream>
#include <fstream>
#ifdef HAVE_GETOPT_H
#include <getopt.h>
#endif
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif

#include "safe_ofstream.h"
#include "values.h"

typedef signed long	VNUM;
typedef signed long	dword;

char*			program_name;
static const VNUM	max_vnum = 32000;

char			map_obj = 0;
char			map_mob = 0;
char			map_room = 0;
char			map_shop = 0;
char			map_zone = 0;
char			verbose = 0;

int			max_room = 0;

istream& eol(istream& str)
{
    char	buf[256];

    str.getline(buf, sizeof(buf));

    return str;
}

char* fread_string(istream& inp)
{
    static char	buf[4096];
    char	line[256];
    
    buf[0] = 0;

    while(1)
    {
	inp.getline(line, sizeof(line));
	if(inp.eof())
	    break;
	
	int	last = strlen(line);
	
	if(last > 0 && line[last - 1] == '~')
	{
	    line[last - 1] = 0;
	    strcat(buf, line);
	    break;
	}
	else
	{
	    line[last++] = '\n';
	    line[last] = 0;
	    strcat(buf, line);
	}
    }

    return buf;
}

class Map
{
private:
    Map*	fNext;
    char	fType;
    VNUM	fTo;
    VNUM	fStart;
    VNUM	fEnd;
    
    VNUM*	fMap;
    
public:
    static Map*	gMaps;

    Map(char type, const char* string);
    Map(char type, VNUM to, VNUM start, VNUM end);

    static VNUM	Remap(char type, VNUM num);
    static VNUM	Lookup(char type, VNUM num);
    
private:
    VNUM	DoRemap(VNUM num);
    VNUM	DoLookup(VNUM num);
    
    void	Link(void);
    void	MakeMap(void);
};

void Usage(void) __attribute__ ((noreturn));
void Usage(void)
{
    cerr << "usage: " << program_name << 
	" [-o<ms>] [-m<ms>] [-r<ms>] [-a<ms>] [-s] [-z] [-v] <basename>\n";
    cerr << "\twhere <ms> is: <to>[:<from_start>:<from_end]\n";
    exit(1);
}

void MapSimple(const char* basename, char type, const char* suffix)
{
    char		buf[256];

    sprintf(buf, "%s.%s", basename, suffix);
    
    if(verbose)
	cerr << buf << '\n';
    
    ifstream		inp(buf);
    if(!inp.is_open())
    {
	perror(buf);
	return;
    }
    
    safe_ofstream	out(buf);
    
    while(inp.getline(buf, sizeof(buf)), !inp.eof())
    {
	if(buf[0] == '#')
	{
	    VNUM	was = atoi(buf + 1);
	    VNUM	now = Map::Remap(type, was);
	    
	    if(verbose)
		cerr << "#" << was << "\r";
	    
	    sprintf(buf, "#%ld", now);
	}
	
	out << buf << '\n';
    }
}

void MapRoom(ifstream& inp, ofstream& out, char* buf)
{
    int		zone, flags, type;
    char	cmd;
    int		vnum;

    vnum = Map::Lookup('r', atoi(buf + 1));

    if(vnum > max_room)
	max_room = vnum;

    out << '#' << vnum << '\n';

    out << fread_string(inp) << "~\n";
    out << fread_string(inp) << "~\n";

    inp >> zone >> flags >> type;
    out << zone << ' ' << flags << ' ' << type;
    
    if(type == -1)
    {
	int	ttime, ttarg, tmask, tcnt;
	
	inp >> ttime >> ttarg >> tmask;
	ttarg = Map::Lookup('r', ttarg);
	out << ' ' << ttime << ' ' << ttarg << ' ' << tmask;
	
	if(tmask & TELE_COUNT)
	{
	    inp >> tcnt;
	    out << ' ' << tcnt;
	}
	
	inp >> type;
	out << ' ' << type;
    }
    
    if(type == SECT_WATER_NOSWIM || type == SECT_UNDERWATER)
    {
	int rspd, rdir;
	
	inp >> rspd >> rdir;
	out << ' ' << rspd << ' ' << rdir;
    }
    
    if(flags & TUNNEL)
    {
	int moblim;
	
	inp >> moblim;
	out << ' ' << moblim;
    }

    out << '\n';

    do
    {
	inp >> cmd;
	if(inp.eof())
	    break;
	
	switch(cmd)
	{
	case 'D':
	    {
		int	dir, flags2, key, dest;

		inp >> dir >> eol;
		
		out << 'D' << dir << '\n';
		out << fread_string(inp) << "~\n";
		out << fread_string(inp) << "~\n";

		inp >> flags2 >> key >> dest;
		
		dest = Map::Lookup('r', dest);
		
		out << flags2 << ' ' << key << ' ' << dest << '\n';
	    }
	    break;
	    
	case 'E':
	    {
		inp >> eol;
		
		out << "E\n";
		out << fread_string(inp) << "~\n";
		out << fread_string(inp) << "~\n";
	    }
	    break;

	default:
	    {
		char	buf2[256];
		
		inp.getline(buf2, sizeof(buf));
		out << cmd << buf2 << '\n';
	    }
	    break;
	}
    }
    while(cmd != 'S');
}

void MapRooms(const char* basename)
{
    char		file[256];
    char		buf[256];
    
    sprintf(file, "%s.wld", basename);
    
    if(verbose)
	cerr << file << '\n';
    
    safe_ofstream	out(file);

    // first, find all the room numbers to create the maps
    {
	ifstream		inp(file);
	if(!inp.is_open())
	{
	    perror(buf);
	    return;
	}
    
	while(inp.getline(buf, sizeof(buf)), !inp.eof())
	{
	    if(buf[0] == '#')
	    {
		int	o = atoi(buf + 1);
		
		Map::Remap('r', atoi(buf + 1));

		if(verbose)
		    cerr << "#" << o << "\r";
	    }
	}
    }

    // this time we actually do the work
    {
	ifstream		inp(file);
	if(!inp.is_open())
	{
	    perror(buf);
	    return;
	}

	while(inp.getline(buf, sizeof(buf)), !inp.eof())
	{
	    if(buf[0] == '#')
	    {
		if(verbose)
		    cerr << buf << "\r";
		MapRoom(inp, out, buf);
	    }
	    else
		out << buf << '\n';
	}
    }
}

void ParseVals(const char* buf, int* vals, int cnt, char*& comment)
{
    char*	ptr = const_cast<char*>(buf) + 1;   // skip over command
    
    while(--cnt >= 0)
	*vals++ = strtol(ptr, &ptr, 10);

    comment = ptr;
}

void WriteVals(char cmd, int* vals, int cnt, char* comment, ostream& str)
{
    str << cmd;
    while(--cnt >= 0)
	str << ' ' << *vals++;
    str << comment << '\n';
}

void MapZones(const char* basename)
{
    char	file[256];
    char	buf[256];
    int		max, delay, flags;

    sprintf(file, "%s.zon", basename);
    
    if(verbose)
	cerr << file << '\n';
    
    ifstream		inp(file);
    if(!inp.is_open())
    {
	perror(buf);
	return;
    }

    safe_ofstream	out(file);

    out << fread_string(inp) << "~\n";
    inp >> max >> delay >> flags;
    inp.getline(buf, sizeof(buf));
    out << max_room + 1 << ' ' << delay << ' ' << flags << '\n';

    while(inp.getline(buf, sizeof(buf)), !inp.eof() && *buf != 'S')
    {
	int	vals[4];
	char*	comment;
	
	switch(*buf)
	{
	case 'M':
	    ParseVals(buf, vals, 4, comment);
	    vals[1] = Map::Lookup('m', vals[1]);
	    vals[3] = Map::Lookup('r', vals[3]);
	    WriteVals(*buf, vals, 4, comment, out);
	    break;

	case 'C':
	    ParseVals(buf, vals, 4, comment);
	    vals[1] = Map::Lookup('m', vals[1]);
	    WriteVals(*buf, vals, 4, comment, out);
	    break;

	case 'L':
	    ParseVals(buf, vals, 3, comment);
	    vals[1] = Map::Lookup('o', vals[1]);
	    WriteVals(*buf, vals, 3, comment, out);
	    break;

	case 'O':
	    ParseVals(buf, vals, 4, comment);
	    vals[1] = Map::Lookup('o', vals[1]);
	    vals[3] = Map::Lookup('r', vals[3]);
	    WriteVals(*buf, vals, 4, comment, out);
	    break;

	case 'G':
	    ParseVals(buf, vals, 3, comment);
	    vals[1] = Map::Lookup('o', vals[1]);
	    WriteVals(*buf, vals, 3, comment, out);
	    break;

	case 'E':
	    ParseVals(buf, vals, 4, comment);
	    vals[1] = Map::Lookup('o', vals[1]);
	    WriteVals(*buf, vals, 4, comment, out);
	    break;

	case 'P':
	    ParseVals(buf, vals, 4, comment);
	    vals[1] = Map::Lookup('o', vals[1]);
	    vals[3] = Map::Lookup('o', vals[3]);
	    WriteVals(*buf, vals, 4, comment, out);
	    break;

	case 'D':
	    ParseVals(buf, vals, 3, comment);
	    vals[1] = Map::Lookup('r', vals[1]);
	    WriteVals(*buf, vals, 3, comment, out);
	    break;
	    
	case '#':
	    out << buf << '\n';
	    out << fread_string(inp) << "~\n";
	    inp.getline(buf, sizeof(buf));
	    out << buf << '\n';
	    break;
	    
	default:
	    out << buf << '\n';
	    break;
	}
    }

    out << "S\n";
}

class Shop
{
public:
    Shop(void);
    Shop(const Shop& src);
    ~Shop(void);
    
    Shop& operator=(const Shop& src);
    
    void		NoSuchBuy(const char*);
    void		NoSuchSell(const char*);
    void		SellerBroke(const char*);
    void		BuyerBroke(const char*);
    void		DontBuy(const char*);
    void		TellSell(const char*);
    void		TellBuy(const char*);

    VNUM		mob_number;
    VNUM		room_number;
    
    enum {
	MAX_SHOP_PROD = 5,
	MAX_SHOP_TRADE = 5
	};
    
    VNUM		producing[MAX_SHOP_PROD]; // items keeper can make
    VNUM		trade[MAX_SHOP_TRADE];	  // types of items he buys
    
    double		profit_buy;
    double		profit_sell;

    char*		no_such_buy;
    char*		no_such_sell;
    
    char*		seller_broke;
    char*		buyer_broke;
    
    char*		dont_buy;
    
    char*		tell_sell;
    char*		tell_buy;
    
    dword		temper_broke;
    dword		temper_attack;
    
    dword		open1, open2;		// opening hours
    dword		close1, close2;		// closing hours

    dword		with_who;		// ignored

friend istream&	operator>>(istream&, Shop&);
friend ostream& operator<<(ostream&, Shop&);
    
};

void MapShop(ifstream& inp, ofstream& out, char* buf)
{
    Shop		shop;

    inp >> shop;

    for(int i = 0 ; i < Shop::MAX_SHOP_PROD ; ++i)
	if(shop.producing[i] > 0)
	    shop.producing[i] = Map::Lookup('o', shop.producing[i]);

    shop.mob_number = Map::Lookup('m', shop.mob_number);
    shop.room_number = Map::Lookup('r', shop.room_number);
    
    out << shop;
}

void MapShops(const char* basename)
{
    char		file[256];
    char		buf[256];
    
    sprintf(file, "%s.shp", basename);
    
    if(verbose)
	cerr << file << '\n';
    
    ifstream		inp(file);
    if(!inp.is_open())
    {
	perror(buf);
	return;
    }

    safe_ofstream	out(file);

    while(inp.getline(buf, sizeof(buf)), !inp.eof())
    {
	if(buf[0] == '#')
	{
	    if(verbose)
		cerr << buf << '\r';
	    MapShop(inp, out, buf);
	}
    }
}

int main(int argc, char** argv)
{
    int			option;
    extern char*	optarg;
    extern int		optind;

    program_name = argv[0];
    
    while((option = getopt(argc, argv, "m:o:r:a:zsv")) != EOF)
    {
	switch(option)
	{
	case 'a':
	    map_mob++;
	    new Map('m', optarg);
	    map_obj++;
	    new Map('o', optarg);
	    map_room++;
	    new Map('r', optarg);
	    map_zone++;
	    map_shop++;
	    break;

	case 'm':
	    map_mob++;
	    new Map(option, optarg);
	    break;

	case 'o':
	    map_obj++;
	    new Map(option, optarg);
	    break;

	case 'r':
	    map_room++;
	    new Map(option, optarg);
	    break;

	case 'z':
	    map_zone++;
	    break;

	case 's':
	    map_shop++;
	    break;

	case 'v':
	    verbose++;
	    break;
	    
	default:
	    Usage();
	}
    }

    if(!Map::gMaps)
    {
	cerr << argv[0] << ": At least one map must be specified\n";
	return 1;
    }

    argv += optind;
    argc -= optind;
    if(argc != 1)
	Usage();

    if(map_mob)
	MapSimple(argv[0], 'm', "mob");
    
    if(map_obj)
	MapSimple(argv[0], 'o', "obj");
    
    if(map_room)
	MapRooms(argv[0]);

    if(map_shop)
	MapShops(argv[0]);
    
    if(map_zone)
	MapZones(argv[0]);

    return 0;
}

Map* Map::gMaps = 0;

Map::Map(char type, const char* range)
{
    char*	ptr;
    
    fType = type;
    fTo = 0;
    fStart = 0;
    fEnd = max_vnum;
    
    fTo = strtol(range, &ptr, 10);
    if(*ptr)
    {
	if(*ptr != ':')
	    Usage();
	fStart = strtol(++ptr, &ptr, 10);
	
	if(*ptr)
	{
	    if(*ptr != ':')
		Usage();
	    fEnd = strtol(++ptr, &ptr, 10);
	}
    }

    Link();
    MakeMap();
}

Map::Map(char type, VNUM to, VNUM start, VNUM end)
{
    fType = type;
    fTo = to;
    fStart = start;
    fEnd = end;

    Link();
    MakeMap();
}

void Map::Link(void)
{
    fNext = gMaps;
    gMaps = this;
}

void Map::MakeMap(void)
{
    int	cnt = fEnd - fStart;
    
    fMap = new VNUM[cnt];
    while(--cnt >= 0)
	fMap[cnt] = -1;
    
    if(verbose)
	cerr << "Map '" << fType << "' " <<
	    fStart << "-" << fEnd << " to " << fTo << '\n';
}

VNUM Map::DoRemap(VNUM num)
{
    if(num >= fStart && num < fEnd)
    {
	num -= fStart;
	    
	if(fMap[num] == -1)
	    fMap[num] = fTo++;

	return fMap[num];
    }

    return -1;
}

VNUM Map::DoLookup(VNUM num)
{
    if(num >= fStart && num < fEnd)
    {
	num -= fStart;
	    
	if(fMap[num] != -1)
	    return fMap[num];
    }

    return -1;
}

VNUM Map::Remap(char type, VNUM num)
{
    VNUM	mapped;
   
    for(Map* map = gMaps ; map ; map = map->fNext)
    {
	if(map->fType == type && (mapped = map->DoRemap(num)) != -1)
	    return mapped;
    }

    return num;
}

VNUM Map::Lookup(char type, VNUM num)
{
    VNUM	mapped;
   
    for(Map* map = gMaps ; map ; map = map->fNext)
    {
	if(map->fType == type && (mapped = map->DoLookup(num)) != -1)
	    return mapped;
    }

    return num;
}




Shop::Shop(void)
{
    for(int i = 0 ; i < MAX_SHOP_PROD ; ++i)
	producing[i] = 0;
    
    profit_buy = 1.0;
    profit_sell = 1.0;
    
    no_such_buy = 0;
    no_such_sell = 0;
    seller_broke = 0;
    buyer_broke = 0;
    dont_buy = 0;
    tell_sell = 0;
    tell_buy = 0;
    
    temper_broke = 0;
    temper_attack = 0;
    
    open1 = 8;
    close1 = 20;
    open2 = 0;
    close2 = 0;
    
    with_who = 0;
}

Shop::~Shop(void)
{
    if(no_such_buy)	free(no_such_buy);
    if(no_such_sell)	free(no_such_sell);
    if(seller_broke)	free(seller_broke);
    if(buyer_broke)	free(buyer_broke);
    if(dont_buy)	free(dont_buy);
    if(tell_sell)	free(tell_sell);
    if(tell_buy)	free(tell_buy);
}


void Shop::NoSuchBuy(const char* msg)
{
    if(no_such_buy)	free(no_such_buy);
    no_such_buy = msg ? strdup(msg) : 0;
}

void Shop::NoSuchSell(const char* msg)
{
    if(no_such_sell)	free(no_such_sell);
    no_such_sell = msg ? strdup(msg) : 0;
}

void Shop::SellerBroke(const char* msg)
{
    if(seller_broke)	free(seller_broke);
    seller_broke = msg ? strdup(msg) : 0;
}

void Shop::BuyerBroke(const char* msg)
{
    if(buyer_broke)	free(buyer_broke);
    buyer_broke = msg ? strdup(msg) : 0;
}

void Shop::DontBuy(const char* msg)
{
    if(dont_buy)	free(dont_buy);
    dont_buy = msg ? strdup(msg) : 0;
}

void Shop::TellSell(const char* msg)
{
    if(tell_sell)	free(tell_sell);
    tell_sell = msg ? strdup(msg) : 0;
}

void Shop::TellBuy(const char* msg)
{
    if(tell_buy)	free(tell_buy);
    tell_buy = msg ? strdup(msg) : 0;
}

istream& operator>>(istream& str, Shop& shop)
{
    char	buf[256];
    
    for(int i = 0 ; i < Shop::MAX_SHOP_PROD ; ++i)
	str >> shop.producing[i];
    
    str >> shop.profit_buy;
    str >> shop.profit_sell;
    
    for(int i = 0 ; i < Shop::MAX_SHOP_TRADE ; ++i)
	str >> shop.trade[i];
    
    str.getline(buf, sizeof(buf));
    
    shop.NoSuchBuy(fread_string(str));
    shop.NoSuchSell(fread_string(str));
    shop.DontBuy(fread_string(str));
    shop.SellerBroke(fread_string(str));
    shop.BuyerBroke(fread_string(str));
    shop.TellSell(fread_string(str));
    shop.TellBuy(fread_string(str));
    
    str >> shop.temper_broke;
    str >> shop.temper_attack;
    str >> shop.mob_number;
    str >> shop.with_who;
    str >> shop.room_number;
    str >> shop.open1;
    str >> shop.close1;
    str >> shop.open2;
    str >> shop.close2;
    
    return str;
}

ostream& operator<<(ostream& str, Shop& shop)
{
    str << '#' << shop.mob_number << '\n';

    for(int i = 0 ; i < Shop::MAX_SHOP_PROD ; ++i)
	str << shop.producing[i] << '\n';
    
    str << shop.profit_buy << '\n';
    str << shop.profit_sell << '\n';
    
    for(int i = 0 ; i < Shop::MAX_SHOP_TRADE ; ++i)
	str << shop.trade[i] << '\n';
    
    str << shop.no_such_buy << "~\n";
    str << shop.no_such_sell << "~\n";
    str << shop.dont_buy << "~\n";
    str << shop.seller_broke << "~\n";
    str << shop.buyer_broke << "~\n";
    str << shop.tell_sell << "~\n";
    str << shop.tell_buy << "~\n";

    str << shop.temper_broke << '\n';
    str << shop.temper_attack << '\n';
    str << shop.mob_number << '\n';
    str << shop.with_who << '\n';
    str << shop.room_number << '\n';
    str << shop.open1 << '\n';
    str << shop.close1 << '\n';
    str << shop.open2 << '\n';
    str << shop.close2 << '\n';

    return str;
}
