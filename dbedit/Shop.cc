#pragma implementation "ItemDescEditor.h"

#include "Shop.h"
#include "constants.h"
#include "diku.h"
#include "ItemDescEditor.h"
#include "Editors.h"

#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define	EDIT_COLS	78
#define EDIT_LINES	18

typedef ItemDescEditor<Shop>		ShopEditor;
typedef ItemDesc<Shop>			ShopItemDesc;

enum
{
    itemMob,
    itemRoom,

    itemProfitBuy,
    itemProfitSell,

    itemNoSuchBuy,
    itemNoSuchSell,
    itemDontBuy,
    itemSellerBroke,
    itemBuyerBroke,
    itemTellBuy,
    itemTellSell,

    itemTemperBroke,
    itemTemperAttack,

    itemOpen1,
    itemClose1,
    itemOpen2,
    itemClose2,

    itemProduceLabel,
    itemTypeLabel,

    itemProduces,
    itemTypes,

    ShopItemCount = itemProduces + 10
    };

ShopItemDesc ShopItems[ShopItemCount] =
{
    { "MobVNum:       ",  1,  1, &Shop::EditNumber,	&Shop::DrawNumber },
    { "RoomVNum:      ", 40,  1, &Shop::EditNumber,	&Shop::DrawNumber },

    { "Buy Profit:    ",  1,  2, &Shop::EditDouble,	&Shop::DrawDouble },
    { "Sell Profit:   ", 40,  2, &Shop::EditDouble,	&Shop::DrawDouble },
    
    { "Keeper No Item:",  1,  3, &Shop::EditString,	&Shop::DrawString },
    { "Seller No Item:",  1,  4, &Shop::EditString,	&Shop::DrawString },
    { "Doesn't Buy:   ",  1,  5, &Shop::EditString,	&Shop::DrawString },
    { "Keeper Broke:  ",  1,  6, &Shop::EditString,	&Shop::DrawString },
    { "Buyer Broke:   ",  1,  7, &Shop::EditString,	&Shop::DrawString },
    { "Tell Buy:      ",  1,  8, &Shop::EditString,	&Shop::DrawString },
    { "Tell Sell:     ",  1,  9, &Shop::EditString,	&Shop::DrawString },

    { "Temper Broke:  ",  1, 10, &Shop::EditNumber,	&Shop::DrawNumber },
    { "Temper Attack: ", 40, 10, &Shop::EditNumber,	&Shop::DrawNumber },

    { "Hours:  Open:  ",  1, 11, &Shop::EditNumber,	&Shop::DrawNumber },
    { "Close:  ",        20, 11, &Shop::EditNumber,	&Shop::DrawNumber },
    { "Open:  ",         40, 11, &Shop::EditNumber,	&Shop::DrawNumber },
    { "Close:  ",        60, 11, &Shop::EditNumber,	&Shop::DrawNumber },

    { "Produces",         1, 13, NULL,			&Shop::DrawLabel },
    { "Merchandise Types",41,13, NULL,			&Shop::DrawLabel },

    { "",                 1, 14, &Shop::EditNumber,	&Shop::DrawNumber },
    { "",                 41,14, &Shop::EditSelect,	&Shop::DrawSelect },
    { "",                 1, 15, &Shop::EditNumber,	&Shop::DrawNumber },
    { "",                 41,15, &Shop::EditSelect,	&Shop::DrawSelect },
    { "",                 1, 16, &Shop::EditNumber,	&Shop::DrawNumber },
    { "",                 41,16, &Shop::EditSelect,	&Shop::DrawSelect },
    { "",                 1, 17, &Shop::EditNumber,	&Shop::DrawNumber },
    { "",                 41,17, &Shop::EditSelect,	&Shop::DrawSelect },
    { "",                 1, 18, &Shop::EditNumber,	&Shop::DrawNumber },
    { "",                 41,18, &Shop::EditSelect,	&Shop::DrawSelect }
};


Shop::Shop(void)
{
    mob_number = 0;
    room_number = 0;
    
    for(int i = 0 ; i < MAX_SHOP_TRADE ; ++i)
	trade[i].Names(item_types, item_types_count);
    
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

Shop::Shop(const Shop& src)
{
    mob_number = src.mob_number;
    room_number = src.room_number;
    
    for(int i = 0 ; i < MAX_SHOP_TRADE ; ++i)
	trade[i] = src.trade[i];
    
    for(int i = 0 ; i < MAX_SHOP_PROD ; ++i)
	producing[i] = src.producing[i];
    
    profit_buy = src.profit_buy;
    profit_sell = src.profit_sell;
    
    no_such_buy = 0;	NoSuchBuy(src.no_such_buy);
    no_such_sell = 0;	NoSuchSell(src.no_such_sell);
    seller_broke = 0;	SellerBroke(src.seller_broke);
    buyer_broke = 0;	BuyerBroke(src.buyer_broke);
    dont_buy = 0;	DontBuy(src.dont_buy);
    tell_sell = 0;	TellSell(src.tell_sell);
    tell_buy = 0;	TellBuy(src.tell_buy);
    
    temper_broke = src.temper_broke;
    temper_attack = src.temper_attack;
    
    open1 = src.open1;
    close1 = src.close1;
    open2 = src.open2;
    close2 = src.close2;
    
    with_who = src.with_who;
}

Shop& Shop::operator=(const Shop& src)
{
    for(int i = 0 ; i < MAX_SHOP_TRADE ; ++i)
	trade[i] = src.trade[i];

    for(int i = 0 ; i < MAX_SHOP_PROD ; ++i)
	producing[i] = src.producing[i];
    
    profit_buy = src.profit_buy;
    profit_sell = src.profit_sell;
    
    NoSuchBuy(src.no_such_buy);
    NoSuchSell(src.no_such_sell);
    SellerBroke(src.seller_broke);
    BuyerBroke(src.buyer_broke);
    DontBuy(src.dont_buy);
    TellSell(src.tell_sell);
    TellBuy(src.tell_buy);
    
    temper_broke = src.temper_broke;
    temper_attack = src.temper_attack;
    
    open1 = src.open1;
    close1 = src.close1;
    open2 = src.open2;
    close2 = src.close2;
    
    with_who = src.with_who;

    return *this;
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

int Shop::Edit(void)
{
    ShopEditor		editor(this, "Shop",
			       ShopItems, ShopItemCount,
			       EDIT_LINES, EDIT_COLS);
    
    return editor.Edit();
}

int Shop::EditString(int index)
{
    char*	title = 0;
    char**	str = 0;
    int		lines = 1;
    int		cols = COLS - 3;
    
    switch(index)
    {
    case itemNoSuchBuy:
	title = "No Item to Buy";
	str = &no_such_buy;
	break;
    case itemNoSuchSell:
	title = "No Item to Sell";
	str = &no_such_sell;
	break;
    case itemSellerBroke:
	title = "Keeper's Broke";
	str = &seller_broke;
	break;
    case itemBuyerBroke:
	title = "Buyer Broke";
	str = &buyer_broke;
	break;
    case itemDontBuy:
	title = "Doesn't Buy";
	str = &dont_buy;
	break;
    case itemTellSell:
	title = "Tell Sell";
	str = &tell_sell;
	break;
    case itemTellBuy:
	title = "Tell Buy";
	str = &tell_buy;
	break;
    }
    
    StringEditor	editor(str, title, lines, cols);
    
    return editor.Edit();
}

void Shop::DrawString(Editor* win, int index, int high)
{
    char*	str = 0;

    switch(index)
    {
    case itemNoSuchBuy:
	str = no_such_buy;
	break;
    case itemNoSuchSell:
	str = no_such_sell;
	break;
    case itemSellerBroke:
	str = seller_broke;
	break;
    case itemBuyerBroke:
	str = buyer_broke;
	break;
    case itemDontBuy:
	str = dont_buy;
	break;
    case itemTellSell:
	str = tell_sell;
	break;
    case itemTellBuy:
	str = tell_buy;
	break;
    default:
	return;
    }

    win->move(ShopItems[index].line, ShopItems[index].col);
    
    if(high)
	win->standout();

    char	buf[256];
    
    snprintf(buf, sizeof(buf), " %s %s", ShopItems[index].label, str);

    win->DrawString(buf, ShopItems[index].line, ShopItems[index].col, 1, 78);

    if(high)
	win->standend();
    
    win->move(ShopItems[index].line, ShopItems[index].col);
}

int Shop::EditNumber(int index)
{
    long*		val = 0;
    const char*		name;
    
    switch(index)
    {
    case itemMob:	val = &mob_number;	name = "Mob";	break;
    case itemRoom:	val = &room_number;	name = "Room";	break;
    case itemTemperBroke:val = &temper_broke;	name = "Temper Broke";	break;
    case itemTemperAttack:val = &temper_attack;	name = "Temper Attack";	break;
    case itemOpen1:	val = &open1;		name = "Opens";	break;
    case itemClose1:	val = &close1;		name = "Closes";break;
    case itemOpen2:	val = &open2;		name = "Opens";	break;
    case itemClose2:	val = &close2;		name = "Closes";break;

    case itemProduces:
    case itemProduces + 2:
    case itemProduces + 4:
    case itemProduces + 6:
    case itemProduces + 8:
	val = &producing[(index - itemProduces) / 2];
	name = "Produces";
	break;
	
    default:
	return 0;
    }

    NumberEditor	editor(val, name);

    return editor.Edit();
}

void Shop::DrawNumber(Editor* win, int index, int high)
{
    long		val = 0;
    
    switch(index)
    {
    case itemMob:		val = mob_number;	break;
    case itemRoom:		val = room_number;	break;
    case itemTemperBroke:	val = temper_broke;	break;
    case itemTemperAttack:	val = temper_attack;	break;
    case itemOpen1:		val = open1;		break;
    case itemClose1:		val = close1;		break;
    case itemOpen2:		val = open2;		break;
    case itemClose2:		val = close2;		break;

    case itemProduces:
    case itemProduces + 2:
    case itemProduces + 4:
    case itemProduces + 6:
    case itemProduces + 8:	
	val = producing[(index - itemProduces) / 2];
	break;
	
    default:				       		return;
    }

    win->move(ShopItems[index].line, ShopItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %ld", ShopItems[index].label, val);
    
    if(high)
	win->standend();

    win->move(ShopItems[index].line, ShopItems[index].col);
}

int Shop::EditSelect(int index)
{
    switch(index)
    {
    case itemTypes:
    case itemTypes + 2:
    case itemTypes + 4:
    case itemTypes + 6:
    case itemTypes + 8:
	return trade[(index - itemTypes) / 2].Edit("Trade Type");
	break;
    }

    return 0;
}

void Shop::DrawSelect(Editor* win, int index, int high)
{
    char		buf[256];
    
    switch(index)
    {
    case itemTypes:
    case itemTypes + 2:
    case itemTypes + 4:
    case itemTypes + 6:
    case itemTypes + 8:
	trade[(index - itemTypes) / 2].Describe(buf, sizeof(buf));
	break;
    default:
	return;
    }
    
    win->move(ShopItems[index].line, ShopItems[index].col);

    if(high)
	win->standout();

    win->printw(" %s %s", ShopItems[index].label, buf);
    
    if(high)
	win->standend();
}

void Shop::DrawLabel(Editor* win, int index, int high)
{
    win->move(ShopItems[index].line, ShopItems[index].col);
    
    if(high)
	win->standout();
    
    win->addstr(ShopItems[index].label);
    
    if(high)
	win->standend();
}

int Shop::EditDouble(int index)
{
    double		*value = 0;
    char*		name = 0;
    
    switch(index)
    {
    case itemProfitBuy:	value = &profit_buy;	name = "Profit Buy";	break;
    case itemProfitSell:value = &profit_sell;	name = "Profit Sell";	break;
    default:	return 0;
    }

    DoubleEditor	editor(value, name);
    
    return editor.Edit();
}

void Shop::DrawDouble(Editor* win, int index, int high)
{
    double		value = 0.0;

    switch(index)
    {
    case itemProfitBuy:		value = profit_buy;	break;
    case itemProfitSell:	value = profit_sell;	break;
    default:	return;
    }

    win->move(ShopItems[index].line, ShopItems[index].col);
    
    if(high)
	win->standout();
    
    win->printw(" %s %f", ShopItems[index].label, value);

    if(high)
	win->standend();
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
    extern int gVerbose;

    str.getline(buf, sizeof(buf));		// ignore shop #

    if(gVerbose)
	cerr << buf << '\r';
    
    for(int i = 0 ; i < Shop::MAX_SHOP_PROD ; ++i)
	str >> shop.producing[i];
    
    str >> shop.profit_buy;
    str >> shop.profit_sell;
    
    for(int i = 0 ; i < Shop::MAX_SHOP_TRADE ; ++i)
	str >> shop.trade[i];
    
    str.getline(buf, sizeof(buf));
    
    shop.NoSuchBuy(diku_read_string(str));
    shop.NoSuchSell(diku_read_string(str));
    shop.DontBuy(diku_read_string(str));
    shop.SellerBroke(diku_read_string(str));
    shop.BuyerBroke(diku_read_string(str));
    shop.TellBuy(diku_read_string(str));
    shop.TellSell(diku_read_string(str));
    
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
    str << shop.tell_buy << "~\n";
    str << shop.tell_sell << "~\n";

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
