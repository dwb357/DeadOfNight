#ifndef SHOP_H
#define SHOP_H

#ifndef EDIT_H
#include "edit.h"
#endif
#ifndef SELECT_H
#include "Select.h"
#endif

#include <iostream.h>

class Editor;

class Shop
{
public:
    Shop(void);
    Shop(const Shop& src);
    ~Shop(void);
    
    Shop& operator=(const Shop& src);
    
    int			Edit(void);
    void		Describe(char* desc, int len) const;
    VNUM		VNum(void) const	{ return mob_number; }
    const char*		Name(void) const	{ return ""; }

    void		NoSuchBuy(const char*);
    void		NoSuchSell(const char*);
    void		SellerBroke(const char*);
    void		BuyerBroke(const char*);
    void		DontBuy(const char*);
    void		TellSell(const char*);
    void		TellBuy(const char*);

private:
    VNUM		mob_number;
    VNUM		room_number;
    
    enum {
	MAX_SHOP_PROD = 5,
	MAX_SHOP_TRADE = 5
	};
    
    VNUM		producing[MAX_SHOP_PROD]; // items keeper can make
    Select		trade[MAX_SHOP_TRADE];	  // types of items he buys
    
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

public:
    int			EditString(int index);
    int			EditNumber(int index);
    int			EditSelect(int index);
    int			EditDouble(int index);
    
    void		DrawString(Editor* win, int index, int high);
    void		DrawNumber(Editor* win, int index, int high);
    void		DrawSelect(Editor* win, int index, int high);
    void		DrawLabel(Editor* win, int index, int high);
    void		DrawDouble(Editor* win, int index, int high);
    
friend istream&	operator>>(istream&, Shop&);
friend ostream& operator<<(ostream&, Shop&);
    
};

#endif
