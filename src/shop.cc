/* ************************************************************************
*  file: shop.c , Shop module.                            Part of DIKUMUD *
*  Usage: Procedures handling shops and shopkeepers.                      *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwbx $
*  $Date: 1998/07/23 07:16:02 $
*  $Revision: 1.21 $
************************************************************************* */

#include "config.h"

#include <stdio.h>
#if USE_unistd
#include <unistd.h>
#endif
#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "act.h"
#include "utility.h"
#include "multiclass.h"
#include "constants.h"
#include "spec.h"
#include "shop.h"
#include "find.h"
#include "util_str.h"
#include "race.h"
#include "util_mem.h"
#include "utils.h"
#include "sblock.h"

#define SHOP_FILE "tinyworld.shp"
#define MAX_TRADE 5
#define MAX_PROD 5

void show_bought(struct char_data* who, struct obj_data* what,
		 const char* how, int howmany);

struct shop_data
{
	int producing[MAX_PROD];/* Which item to produce (virtual)      */
	double profit_buy;       /* Factor to multiply cost with.        */
	double profit_sell;      /* Factor to multiply cost with.        */
	byte type[MAX_TRADE];   /* Which item to trade.                 */
	char *no_such_item1;    /* Message if keeper hasn't got an item */
	char *no_such_item2;    /* Message if player hasn't got an item */
	char *missing_cash1;    /* Message if keeper hasn't got cash    */
	char *missing_cash2;    /* Message if player hasn't got cash    */
	char *do_not_buy;			/* If keeper dosn't buy such things. 	*/
	char *message_buy;      /* Message when player buys item        */
	char *message_sell;     /* Message when player sells item       */
	int temper1;           	/* How does keeper react if no money    */
	int temper2;           	/* How does keeper react when attacked  */
	int keeper;             /* The mobil who owns the shop (virtual)*/
	int with_who;		/* Who does the shop trade with?	*/
	int in_room;		/* Where is the shop?			*/
	int open1,open2;	/* When does the shop open?		*/
	int close1,close2;	/* When does the shop close?		*/
};

struct shop_data *shop_index;
int number_of_shops;

int shop_find(int nr);

int is_ok(struct char_data *keeper, struct char_data *ch, int shop_nr)
{
	if (shop_index[shop_nr].open1>time_info.hours){
		do_say(keeper,
		"Come back later!",17);
		return(FALSE);
	} else if (shop_index[shop_nr].close1<time_info.hours)
		if (shop_index[shop_nr].open2>time_info.hours){
			do_say(keeper,
			"Sorry, we have closed, but come back later.",17);
			return(FALSE);
		} else if (shop_index[shop_nr].close2<time_info.hours){
			do_say(keeper,
			"Sorry, come back tomorrow.",17);
			return(FALSE);
		};

	if(!(CAN_SEE(keeper,ch)))	{
		do_say(keeper,
		"I don't trade with someone I can't see!",17);
		return(FALSE);
	};

	if(check_convict(ch, keeper))
	    return FALSE;
	
	switch(shop_index[shop_nr].with_who){
		case 0 : return(TRUE);
		case 1 : return(TRUE);
		default : return(TRUE);
	};
}

int trade_with(struct obj_data *item, int shop_nr)
{
	int counter;

   if(item->cost < 1) return(FALSE);

	for(counter=0;counter<MAX_TRADE;counter++)
		if(shop_index[shop_nr].type[counter]==item->type_flag)
			return(TRUE);
	return(FALSE);
}

int shop_producing(struct obj_data *item, int shop_nr)
{
	int counter;

	if(item->item_number<0) return(FALSE);

	for(counter=0;counter<MAX_PROD;counter++)
		if (shop_index[shop_nr].producing[counter] == item->item_number)
			return(TRUE);
	return(FALSE);
}

void shopping_buy( char *arg, struct char_data *ch,
		  struct char_data *keeper, int shop_nr)
{
    char argm[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH], newarg[MAX_INPUT_LENGTH];
    int num = 1, cnt = 0, total = 0;
    struct obj_data *temp1;
    struct obj_data *it;
    struct shop_data* the_shop;
    struct obj_data *last;
    int bought;
    
    if(!(is_ok(keeper,ch,shop_nr)))
	return;
  
    the_shop = &shop_index[shop_nr];
    
    only_argument(arg, argm);
    if(!(*argm))
    {
	sprintf(buf, "%s what do you want to buy??", GET_REAL_NAME(ch));
	do_tell(keeper,buf,19);
	return;
    };
  
    if ((num = getabunch(argm,newarg)) != 0)
	strcpy(argm,newarg);
    if (num == 0) num = 1;
  
    if(!(temp1 = get_obj_in_list_vis(ch,argm,keeper->carrying)))
    {
	sprintf(buf, the_shop->no_such_item1, GET_REAL_NAME(ch));
	do_tell(keeper,buf,19);
	return;
    }
  
    if ((IS_CARRYING_N(ch) + num) > (CAN_CARRY_N(ch)))
    {
	print_ch(ch,"%s : You can't carry that many items.\n\r", 
		fname(OBJ_NAME(temp1)));
	return;
    }

    for(cnt = 0, bought = 0, last = 0 ; cnt < num ; )
    {
	it = get_obj_in_list_vis(ch, argm, keeper->carrying);
	
	if(!it)
	{
	    sprintf(buf, "I seem to have run out of those!\n\r");
	    do_tell(keeper, buf, 19);
	    break;
	}

	if(it->cost <= 0)
	{
	    extract_obj(it);
	    continue;
	}

	if(!IsLevelOk(ch, it, false))
	    break;

	if(last && (it != last))
	{
	    show_bought(ch, last, "buy", bought);

	    last = 0;
	    bought = 0;
	}
	else
	    last = it;
	
	if(GET_GOLD(ch) <
	   (total + (int) (it->cost * the_shop->profit_buy))
	   && GET_TRUST(ch) < TRUST_DEMIGOD)
	{
	    sprintf(buf,
		    the_shop->missing_cash2,
		    GET_REAL_NAME(ch));
	    do_tell(keeper,buf,19);
      
	    switch(the_shop->temper1)	{
	    case 0:
		do_action(keeper,GET_REAL_NAME(ch),30);
		break;
	    case 1:
		do_emote(keeper,"grins happily",36);
		break;
	    }
	    break;
	}
  
	if ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(it)) > CAN_CARRY_W(ch))
	{
	    print_ch(ch,"%s : You can't carry that much weight.\n\r", 
		    fname(OBJ_NAME(temp1)));
	    break;
	}

	if(shop_producing(it, shop_nr))
	{
	    if((it = make_object(it->item_number, REAL)) == NULL)
		break;
	}
	else
	    obj_from_char(it);
	
	obj_to_char(it, ch);

	bought++;
	cnt++;
	total += (int) ((double) it->cost * the_shop->profit_buy);
    }
    
    if(last)
	show_bought(ch, last, "buy", bought);
    
    if(total)
    {
	sprintf(buf, the_shop->message_buy, GET_REAL_NAME(ch), total);
	do_tell(keeper,buf,19);
    }

    GET_GOLD(keeper) += total;
    GET_GOLD(ch) -= total;
}

void shopping_sell( char *arg, struct char_data *ch,
		   struct char_data *keeper,int shop_nr)
{
  char argm[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
  int cost;
  struct obj_data *temp1;
  
  if(!(is_ok(keeper,ch,shop_nr)))
    return;
  
  only_argument(arg, argm);
  
  if(!(*argm))	{
    sprintf(buf, "%s What do you want to sell??"
	    ,GET_REAL_NAME(ch));
    do_tell(keeper,buf,19);
    return;
  }
  
  if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) {
    sprintf(buf, shop_index[shop_nr].no_such_item2,GET_REAL_NAME(ch));
    do_tell(keeper,buf,19);
    return;
  }
  
  if (IS_OBJ_STAT(temp1, ITEM_NODROP)) {
     send_to_char
      	("You can't let go of it, it must be CURSED!\n\r", ch);
     return;
  }

  if (!(trade_with(temp1,shop_nr))||(temp1->cost<1)) {
    sprintf(buf,shop_index[shop_nr].do_not_buy,
	    GET_REAL_NAME(ch));
    do_tell(keeper,buf,19);
    return;
  }
  
  if (GET_GOLD(keeper)<(int) (temp1->cost*
			      shop_index[shop_nr].profit_sell)) {
    sprintf(buf,shop_index[shop_nr].missing_cash1
	    ,GET_REAL_NAME(ch));
    do_tell(keeper,buf,19);
    return;
  }

  if (GET_GOLD(ch)>2000000) {
    send_to_char("You can not possibly carry any more coins!  Visit the bank.\n\r", ch);
    return;
  }
  
  cost = temp1->cost;
  
  if ((ITEM_TYPE(temp1) == ITEM_WAND) ||
      (ITEM_TYPE(temp1) == ITEM_STAFF)) {
    if (temp1->value[1]) {
      cost = (int)(cost * ((double) temp1->value[2] /
			   (double) temp1->value[1]));
    } else {
      cost = 0;
    }
  } else if (ITEM_TYPE(temp1) == ITEM_ARMOR) {
    if (temp1->value[1]) {
      cost = (int)(cost * ((double)temp1->value[0] /
			   (double)temp1->value[1]));
    } else {
      cost = 0;
    }
  }
  
  temp1->cost = cost;
  
  act("$n sells $p.", FALSE, ch, temp1, 0, TO_ROOM);
  
  sprintf(buf,shop_index[shop_nr].message_sell,
	  GET_REAL_NAME(ch),(int) (temp1->cost*
			      shop_index[shop_nr].profit_sell));
  
  do_tell(keeper,buf,19);
  
  print_ch(ch,"The shopkeeper now has %s.\n\r", OBJ_SHORT(temp1));
  
  if (GET_GOLD(keeper)<(int) (temp1->cost*
			      shop_index[shop_nr].profit_sell)) {
    sprintf(buf,shop_index[shop_nr].missing_cash1
	    ,GET_REAL_NAME(ch));
    do_tell(keeper,buf,19);
    return;
  }
  
  GET_GOLD(ch) += (int) (temp1->cost*
			 shop_index[shop_nr].profit_sell);
  GET_GOLD(keeper) -= (int) (temp1->cost*
			     shop_index[shop_nr].profit_sell);
  
  obj_from_char(temp1);
  if (temp1 == NULL) {
    send_to_char("As far as I am concerned, you are out..\n\r",ch);
    return;
  }
  if ((get_obj_in_list(argm,keeper->carrying)) || 
      (GET_ITEM_TYPE(temp1) == ITEM_TRASH)) {
    extract_obj(temp1);
  } else {
    obj_to_char(temp1,keeper);
  }
}

void shopping_value( char *arg, struct char_data *ch, 
		    struct char_data *keeper, int shop_nr)
{
  char argm[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
  struct obj_data *temp1;
  
  if(!(is_ok(keeper,ch,shop_nr)))
    return;
  
  only_argument(arg, argm);
  
  if(!(*argm))
    {
      sprintf(buf,"%s What do you want me to valuate??",
	      GET_REAL_NAME(ch));
      do_tell(keeper,buf,19);
      return;
    }
  
  if(!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying)))
    {
      sprintf(buf,shop_index[shop_nr].no_such_item2,
	      GET_REAL_NAME(ch));
      do_tell(keeper,buf,19);
      return;
    }
  
  if(!(trade_with(temp1,shop_nr)))
    {
      sprintf(buf,
	      shop_index[shop_nr].do_not_buy,
	      GET_REAL_NAME(ch));
      do_tell(keeper,buf,19);
      return;
    }
  
  sprintf(buf,"%s I'll give you %d gold coins for that!",
	  GET_REAL_NAME(ch),(int) (temp1->cost*
			      shop_index[shop_nr].profit_sell));
  do_tell(keeper,buf,19);
}

void shopping_list( char *arg, struct char_data *ch,
		   struct char_data *keeper, int shop_nr)
{
    struct obj_data *temp1;
    int found_obj;
    double cost, fac;
    struct shop_data* shop;
    char buf[MAX_STRING_LENGTH];
    
    if(!(is_ok(keeper,ch,shop_nr)))
	return;
  
    send_to_char("You can buy:\n\r", ch);
    found_obj = FALSE;

    shop = shop_index + shop_nr;
    
    for(temp1=keeper->carrying ; temp1 ; temp1 = temp1->next_content)
	if((CAN_SEE_OBJ(ch,temp1)) && (temp1->cost>0))
	{
	    if(!found_obj)
		print_ch(ch, "Lev  Gold Item\n\r");
	    
	    found_obj = TRUE; 

	    cost = (double) temp1->cost;
	    fac = shop->profit_buy;
	    cost *= fac;
	    
	    if((temp1->type_flag != ITEM_DRINKCON) ||
	       (temp1->value[1] == 0))
		print_ch(ch, "%3d %5d %s\n\r", 
			 temp1->level, (int) cost, OBJ_SHORT(temp1));
	    else
	    {
		sprinttype(temp1->value[2], drinknames, buf);
		print_ch(ch, "%3d %5d %s of %s\n\r",
			 temp1->level, (int) cost, OBJ_SHORT(temp1), buf);
	    }
	};
  
    if(!found_obj)
	send_to_char("Nothing!!\n\r", ch);
}

void shopping_kill( char *arg, struct char_data *ch,
		   struct char_data *keeper, int shop_nr)
{
  char buf[100];
  
  switch(shop_index[shop_nr].temper2)
    {
    case 0:
      sprintf(buf,"%s Don't ever try that again!",
	      GET_REAL_NAME(ch));
      do_tell(keeper,buf,19);
      return;
      
    case 1:
      sprintf(buf,"%s Scram - midget!",
	      GET_REAL_NAME(ch));
      do_tell(keeper,buf,19);
      return;
      
      default :
	return;
    }
}


int shop_keeper(struct char_data *targ, struct char_data *ch,
		OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    char argm[MAX_INPUT_LENGTH];
    int shop_nr;
  
    switch(type)
    {

    case occurDeath:
	do_say(targ, "Fortunately, I just went to the bank.", 0);
	GET_GOLD(targ) = 0;
	break;
	
    case occurCommand:
	shop_nr = shop_find(targ->nr);
	
	if(shop_nr < 0)
	    break;
	
	if(ch->in_room != shop_index[shop_nr].in_room)
	    break;
	
	switch(cmd)
	{
	case 56:		// buy
	    if(!AWAKE(targ))
		return false;

	    if(FIGHTING(targ))
	    {
		do_say(targ, "I'm to busy for that right now", 0);
		return true;
	    }
	    shopping_buy((char *) arg,ch,targ,shop_nr);
	    return(TRUE);

	case 57:		// sell
	    if(!AWAKE(targ))
		return false;

	    if(FIGHTING(targ))
	    {
		do_say(targ, "I'm to busy for that right now", 0);
		return true;
	    }
	    shopping_sell((char *) arg,ch,targ,shop_nr);
	    return(TRUE);
  
	case 58:		// value
	    if(!AWAKE(targ))
		return false;

	    if(FIGHTING(targ))
	    {
		do_say(targ, "I'm to busy for that right now", 0);
		return true;
	    }
	    shopping_value((char *) arg,ch,targ,shop_nr);
	    return(TRUE);
  
	case 59:		// list
	    if(!AWAKE(targ))
		return false;

	    if(FIGHTING(targ))
	    {
		do_say(targ, "I'm to busy for that right now", 0);
		return true;
	    }
	    shopping_list((char *) arg,ch,targ,shop_nr);
	    return(TRUE);
  
	case 25:		// kill
	case 70:		// hit
	    only_argument((char *) arg, argm);
      
	    if (targ == get_char_room(argm, ch->in_room))
	    {
		shopping_kill((char *) arg, ch, targ, shop_nr);
		return(TRUE);
	    }
	    break;
	    
	case 84:		// cast
	case 207:		// recite
	case 172:		// use
	    act("$N tells you 'No magic here - kid!'.",
		FALSE, ch, 0, targ, TO_CHAR);
	    return TRUE;
	}
    }
  
    return FALSE;
}

void boot_the_shops(void)
{
    char buf[256];
    int temp;
    int count;
    FILE *shop_f;
    int rm;
  
    if (!(shop_f = fopen(SHOP_FILE, "r")))
    {
	perror("Error in boot shop\n");
	exit(0);
    }
  
    number_of_shops = 0;
  
    while(fgets(buf, sizeof(buf), shop_f))
    {
	if(*buf == '#')		/* a new shop */
	{
	    if(!number_of_shops) /* first shop */
		CREATE(shop_index, struct shop_data, 1);
	    else
		RECREATE(shop_index, struct shop_data, number_of_shops + 1);
	  
	    for(count=0;count<MAX_PROD;count++)
	    {
		fscanf(shop_f,"%d \n", &temp);
		if (temp >= 0)
		    shop_index[number_of_shops].producing[count]=
			real_object(temp);
		else
		    shop_index[number_of_shops].producing[count]= temp;
	    }
	    fscanf(shop_f,"%lf \n",
		   &shop_index[number_of_shops].profit_buy);
	    fscanf(shop_f,"%lf \n",
		   &shop_index[number_of_shops].profit_sell);
	    for(count=0;count<MAX_TRADE;count++)
	    {
		fscanf(shop_f,"%d \n", &temp);
		shop_index[number_of_shops].type[count] =
		    (byte) temp;
	    }
	    shop_index[number_of_shops].no_such_item1 =
		fread_string(shop_f);
	    shop_index[number_of_shops].no_such_item2 =
		fread_string(shop_f);
	    shop_index[number_of_shops].do_not_buy =
		fread_string(shop_f);
	    shop_index[number_of_shops].missing_cash1 =
		fread_string(shop_f);
	    shop_index[number_of_shops].missing_cash2 =
		fread_string(shop_f);
	    shop_index[number_of_shops].message_buy =
		fread_string(shop_f);
	    shop_index[number_of_shops].message_sell =
		fread_string(shop_f);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].temper1);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].temper2);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].keeper);
	  
	    rm = real_mobile(shop_index[number_of_shops].keeper);
	    if(rm <= 0)
	    {
		print_log("Non-existent shopkeeper vnum = %d",
			  shop_index[number_of_shops].keeper);
		rm = 0;
	    }
	    shop_index[number_of_shops].keeper = rm;
	  
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].with_who);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].in_room);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].open1);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].close1);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].open2);
	    fscanf(shop_f,"%d \n",
		   &shop_index[number_of_shops].close2);
	  
	    number_of_shops++;
	}
	else if(*buf == '$')	/* EOF */
	    break;
    }
  
    fclose(shop_f);
}

void kill_shops(void)
{
    int			i;
    struct shop_data*	shop;
    
    for(i = number_of_shops - 1, shop = shop_index ; i >= 0 ; --i, ++shop)
    {
	if(shop->no_such_item1)	FREE(shop->no_such_item1);
	if(shop->no_such_item2)	FREE(shop->no_such_item2);
	if(shop->missing_cash1)	FREE(shop->missing_cash1);
	if(shop->missing_cash2)	FREE(shop->missing_cash2);
	if(shop->do_not_buy)	FREE(shop->do_not_buy);
	if(shop->message_buy)	FREE(shop->message_buy);
	if(shop->message_sell)	FREE(shop->message_sell);
    }
    FREE(shop_index);
}

void show_bought(struct char_data* who, struct obj_data* what,
		 const char* how, int howmany)
{
    char buf[256];

    if(howmany == 1)
    {
	sprintf(buf, "$n %ss $p.", how);
	act(buf, FALSE, who, what, NULL, TO_ROOM);
	sprintf(buf, "You %s $p.", how);
	act(buf, FALSE, who, what, NULL, TO_CHAR);
    }
    else if(howmany > 1)
    {
	sprintf(buf, "$n %ss $p (%d).", how, howmany);
	act(buf, FALSE, who, what, NULL, TO_ROOM);
	sprintf(buf, "You %s $p (%d).", how, howmany);
	act(buf, FALSE, who, what, NULL, TO_CHAR);
    }
}

int shop_find(int nr)
{
    int	shop_nr;
    
    for(shop_nr = number_of_shops -1 ;
	shop_nr >= 0 && shop_index[shop_nr].keeper != nr; 
	shop_nr--)
	;

    return shop_nr;
}

void check_shops(char_data* ch)
{
    char_data*	mob;
    void*		proc = MobProcByName("shop_keeper");
    string_block	sb;
    
    EACH_CHARACTER(iter, mob)
    {
	if(MobHasProc(mob, proc))
	{
	    shop_data*	data = shop_index + shop_find(mob->nr);

	    if(data < shop_index)
		sb.printf("Mob %d is shop_keeper but no shop\n\r", 
			  MobVnum(mob));
	    else
	    {
		for(int i = 0 ; i < MAX_PROD ; ++i)
		{
		    if(data->producing[i] > 0)
		    {
			obj_data*	o;
		    
			for(o = mob->carrying ; o ; o = o->next_content)
			    if(o->item_number == data->producing[i])
				break;
		    
			if(!o)
			    sb.printf("Mob %d doesn't have %d\n\r",
				      MobVnum(mob), data->producing[i]);
		    }
		}
	    }
	}
    }
    END_AITER(iter);

    sb.page_string(ch);
}
