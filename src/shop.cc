/* ************************************************************************
*  file: shop.c , Shop module.                            Part of DIKUMUD *
*  Usage: Procedures handling shops and shopkeepers.                      *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/09 16:38:40 $
*  $Revision: 1.51 $
************************************************************************* */

#include "system.h"

#include <cstdio>
#ifdef HAVE_UNISTD_H
#include <unistd.h>
#endif
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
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

void show_bought(char_data* who, obj_data* what,
                 const char* how, int howmany);

class shop_data {
public:
    int producing[MAX_PROD];	/* Which item to produce (virtual)      */
    double profit_buy;		/* Factor to multiply cost with.        */
    double profit_sell;		/* Factor to multiply cost with.        */
    byte type[MAX_TRADE];	/* Which item to trade.                 */
    sstring_t no_such_item1;	/* Message if keeper hasn't got an item */
    sstring_t no_such_item2;    /* Message if player hasn't got an item */
    sstring_t missing_cash1;    /* Message if keeper hasn't got cash    */
    sstring_t missing_cash2;    /* Message if player hasn't got cash    */
    sstring_t do_not_buy;	/* If keeper dosn't buy such things. 	*/
    sstring_t message_buy;      /* Message when player buys item        */
    sstring_t message_sell;     /* Message when player sells item       */
    int temper1;           	/* How does keeper react if no money    */
    int temper2;           	/* How does keeper react when attacked  */
    int keeper;			/* The mobil who owns the shop (virtual)*/
    int with_who;		/* Who does the shop trade with?	*/
    int in_room;		/* Where is the shop?			*/
    int open1,close1;		/* "morning" hours */
    int open2,close2;		/* "afternoon" hours */

    shop_data(void) :
	profit_buy(1.),
	profit_sell(1.),
	temper1(0),
	temper2(0),
	keeper(0),
	with_who(0),
	in_room(0),
	open1(8), close1(12),
	open2(13), close2(20)
    {
	for(int i = 0 ; i < MAX_PROD ; ++i)
	    producing[i] = 0;
	for(int i = 0 ; i < MAX_TRADE ; ++i)
	    type[i] = 0;
    }

    shop_data(const shop_data& src) :
	profit_buy(src.profit_buy),
	profit_sell(src.profit_sell),
	no_such_item1(src.no_such_item1),
	no_such_item2(src.no_such_item2),
	missing_cash1(src.missing_cash1),
	missing_cash2(src.missing_cash2),
	do_not_buy(src.do_not_buy),
	message_buy(src.message_buy),
	message_sell(src.message_sell),
	temper1(src.temper1),
	temper2(src.temper2),
	keeper(src.keeper),
	with_who(src.with_who),
	in_room(src.in_room),
	open1(src.open1),
	close1(src.close1),
	open2(src.open2),
	close2(src.close2)
    {
	for(int i = 0 ; i < MAX_PROD ; ++i)
	    producing[i] = src.producing[i];
	for(int i = 0 ; i < MAX_TRADE ; ++i)
	    type[i] = src.type[i];
    }

    shop_data& operator=(const shop_data& src)
    {
	profit_buy = src.profit_buy;
	profit_sell = src.profit_sell;
	no_such_item1 = src.no_such_item1;
	no_such_item2 = src.no_such_item2;
	missing_cash1 = src.missing_cash1;
	missing_cash2 = src.missing_cash2;
	do_not_buy = src.do_not_buy;
	message_buy = src.message_buy;
	message_sell = src.message_sell;
	temper1 = src.temper1;
	temper2 = src.temper2;
	keeper = src.keeper;
	with_who = src.with_who;
	in_room = src.in_room;
	open1 = src.open1;
	close1 = src.close1;
	open2 = src.open2;
	close2 = src.close2;
	for(int i = 0 ; i < MAX_PROD ; ++i)
	    producing[i] = src.producing[i];
	for(int i = 0 ; i < MAX_TRADE ; ++i)
	    type[i] = src.type[i];

	return *this;
    }
};

vector<shop_data, collectable>	shop_index;

shop_data* shop_find(int nr);

bool is_ok(char_data *keeper, char_data *ch, shop_data* shop) {
    if (IS_PC(keeper) ) {
        do_say(keeper,
               "What do I know about running a shop?", cmdSay);
        return false;
    }
    if (shop->open1>time_info.hours) {
        do_say(keeper,
               "Come back later!", cmdSay);
        return false;
    } else if (shop->close1<time_info.hours)
        if (shop->open2>time_info.hours) {
            do_say(keeper,
                   "Sorry, we have closed, but come back later.", cmdSay);
            return false;
        } else if (shop->close2<time_info.hours) {
            do_say(keeper,
                   "Sorry, come back tomorrow.", cmdSay);
            return false;
        };

    if(!(CAN_SEE(keeper,ch)))	{
        do_say(keeper,
               "I don't trade with someone I can't see!",cmdSay);
        return false;
    };

    if(check_convict(ch, keeper))
        return false;

    if(IS_SET(ch->mob_act, ACT_SWINDLER)) {
        do_say(keeper, "I don't deal with swindling thieves!", cmd_fake);
        return false;
    }

    switch(shop->with_who) {
    case 0 :
        return true;
    case 1 :
        return true;
    default :
        return true;
    };
}

bool trade_with(obj_data *item, shop_data* shop) {
    int counter;

    if(item->cost < 1)
        return false;

    for(counter=0;counter<MAX_TRADE;counter++)
        if(shop->type[counter]==item->type_flag)
            return true;

    return false;
}

bool shop_producing(obj_data *item, shop_data* shop) {
    int counter;

    if(item->item_number<0)
        return false;

    for(counter=0;counter<MAX_PROD;counter++)
        if (shop->producing[counter] == item->item_number)
            return true;
    return false;
}

void shopping_buy( const char *arg, char_data *ch,
                   char_data *keeper, shop_data* shop) {
    char argm[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH], newarg[MAX_INPUT_LENGTH];
    int num = 1, cnt = 0, total = 0;
    obj_data *temp1;
    obj_data *it;
    obj_data *last;
    int bought;

    if(!(is_ok(keeper,ch,shop)))
        return;

    only_argument(arg, argm);
    if(!(*argm)) {
        snprintf(buf, sizeof(buf),  "%s what do you want to buy??", GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    };

    if ((num = getabunch(argm,newarg)) != 0)
        strncpy(argm,newarg,sizeof(argm));
    if (num == 0)
        num = 1;

    if(!(temp1 = get_obj_in_list_vis(ch,argm,keeper->carrying))) {
        snprintf(buf, sizeof(buf),  shop->no_such_item1, GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    }

    if ((IS_CARRYING_N(ch) + num) > (CAN_CARRY_N(ch))) {
        print_ch(ch,"%s : You can't carry that many items.\n\r",
                 fname(OBJ_NAME(temp1)));
        return;
    }

    for(cnt = 0, bought = 0, last = 0 ; cnt < num ; ) {
        it = get_obj_in_list_vis(ch, argm, keeper->carrying);

        if(!it) {
            snprintf(buf, sizeof(buf),  "I seem to have run out of those!\n\r");
            do_tell(keeper, buf, cmdTell);
            break;
        }

        if(it->cost <= 0) {
            extract_obj(it);
            continue;
        }

        if(!IsLevelOk(ch, it, false))
            break;

        if(last && (it != last)) {
            show_bought(ch, last, "buy", bought);

            last = 0;
            bought = 0;
        } else
            last = it;

        if(GET_GOLD(ch) <
                (total + (int) (it->cost * shop->profit_buy))
                && GET_TRUST(ch) < TRUST_DEMIGOD) {
            snprintf(buf, sizeof(buf),
                     shop->missing_cash2,
                     GET_REAL_NAME(ch).c_str());
            do_tell(keeper,buf,cmdTell);

            switch(shop->temper1)	{
            case 0:
                do_action(keeper,GET_REAL_NAME(ch), cmdPuke);
                break;
            case 1:
                do_emote(keeper,"grins happily", cmdEmote);
                break;
            }
            break;
        }

        if ((IS_CARRYING_W(ch) + GET_OBJ_WEIGHT(it)) > CAN_CARRY_W(ch)) {
            print_ch(ch,"%s : You can't carry that much weight.\n\r",
                     fname(OBJ_NAME(temp1)));
            break;
        }

        if(shop_producing(it, shop)) {
            if((it = make_object(it->item_number, REAL)) == NULL)
                break;
        } else
            obj_from_char(it);

        obj_to_char(it, ch);

        bought++;
        cnt++;
        total += (int) ((double) it->cost * shop->profit_buy);
    }

    if(last)
        show_bought(ch, last, "buy", bought);

    if(total) {
        snprintf(buf, sizeof(buf),  shop->message_buy, GET_REAL_NAME(ch).c_str(), total);
        do_tell(keeper,buf, cmdTell);
    }

    GET_GOLD(keeper) += total;
    GET_GOLD(ch) -= total;
}

void shopping_sell( const char *arg, char_data *ch,
                    char_data *keeper,shop_data* shop) {
    char argm[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
    int cost;
    obj_data *temp1;

    if(!(is_ok(keeper,ch,shop)))
        return;

    only_argument(arg, argm);

    if(!(*argm))	{
        snprintf(buf, sizeof(buf),  "%s What do you want to sell??",
                 GET_REAL_NAME(ch).c_str());
        do_tell(keeper, buf, cmdTell);
        return;
    }

    if (!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) {
        snprintf(buf, sizeof(buf),  shop->no_such_item2,GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    }

    if (IS_OBJ_STAT(temp1, ITEM_NODROP)) {
        send_to_char
        ("You can't let go of it, it must be CURSED!\n\r", ch);
        return;
    }

    if (!(trade_with(temp1,shop))||(temp1->cost<1)) {
        snprintf(buf, sizeof(buf), shop->do_not_buy,
                 GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    }

    if (GET_GOLD(keeper)<(int) (temp1->cost*
                                shop->profit_sell)) {
        snprintf(buf, sizeof(buf), shop->missing_cash1
                 ,GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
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

    cost = (int) ((double) cost * shop->profit_sell);

    if(!can_carry_gold(ch, NULL, cost, true)) {
        send_to_char(
            "You can not possibly carry any more coins!  Visit the bank.\n\r", ch);
        return;
    }

    act("$n sells $p.", false, ch, temp1, 0, TO_ROOM);

    snprintf(buf, sizeof(buf), shop->message_sell,
             GET_REAL_NAME(ch).c_str(), cost);

    do_tell(keeper,buf, cmdTell);

    print_ch(ch,"The shopkeeper now has %s.\n\r", OBJ_SHORT(temp1).c_str());

    if (GET_GOLD(keeper)<(int) (temp1->cost*
                                shop->profit_sell)) {
        snprintf(buf, sizeof(buf), shop->missing_cash1
                 ,GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    }

    GET_GOLD(ch) += cost;
    GET_GOLD(keeper) -= cost;

    obj_from_char(temp1);
    if (temp1 == NULL) {
        send_to_char("As far as I am concerned, you are out..\n\r",ch);
        return;
    }
    if(shop_producing(temp1, shop) ||
            (GET_ITEM_TYPE(temp1) == ITEM_TRASH)) {
        extract_obj(temp1);
    } else {
        obj_to_char(temp1, keeper);
    }
}

void shopping_value( const char *arg, char_data *ch,
                     char_data *keeper, shop_data* shop) {
    char argm[MAX_INPUT_LENGTH], buf[MAX_STRING_LENGTH];
    obj_data *temp1;

    if(!(is_ok(keeper,ch,shop)))
        return;

    only_argument(arg, argm);

    if(!(*argm)) {
        snprintf(buf, sizeof(buf), "%s What do you want me to valuate??",
                 GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    }

    if(!( temp1 = get_obj_in_list_vis(ch,argm,ch->carrying))) {
        snprintf(buf, sizeof(buf), shop->no_such_item2,
                 GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    }

    if(!(trade_with(temp1,shop))) {
        snprintf(buf, sizeof(buf),  shop->do_not_buy, GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;
    }

    snprintf(buf, sizeof(buf), "%s I'll give you %d gold coins for that!",
             GET_REAL_NAME(ch).c_str(),(int) (temp1->cost * shop->profit_sell));
    do_tell(keeper,buf, cmdTell);
}

void shopping_list( const char *arg, char_data *ch,
                    char_data *keeper, shop_data* shop) {
    bool found_obj = false;

    if(!(is_ok(keeper,ch,shop)))
        return;

    send_to_char("You can buy:\n\r", ch);

    OBJ_IN_GDLIST(temp1, keeper->carrying) {
        if((CAN_SEE_OBJ(ch,temp1)) && (temp1->cost>0)) {
            if(!found_obj)
                print_ch(ch, "Lev  Gold Item\n\r");

            found_obj = true;

            int cost = int(double(temp1->cost) * shop->profit_buy);

            print_ch(ch, "%3d %5d %s\n\r",
                     GetObjectLevel(temp1), cost, OBJ_SHORT(temp1).c_str());
        }
    } END;

    if(!found_obj)
        send_to_char("Nothing!!\n\r", ch);
}

void shopping_kill( const char *arg, char_data *ch,
                    char_data *keeper, shop_data* shop) {
    char buf[100];

    switch(shop->temper2) {
    case 0:
        snprintf(buf, sizeof(buf), "%s Don't ever try that again!",
                 GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;

    case 1:
        snprintf(buf, sizeof(buf), "%s Scram - midget!",
                 GET_REAL_NAME(ch).c_str());
        do_tell(keeper,buf, cmdTell);
        return;

    default :
        return;
    }
}


bool shop_keeper(SPEC_MOB_ARGS) {
    char argm[MAX_INPUT_LENGTH];

    switch(type) {

    case occurDeath:
        do_say(targ, "Fortunately, I just went to the bank.", cmd_fake);
        GET_GOLD(targ) = 0;
        break;

    case occurCommand: {
            shop_data* shop = shop_find(targ->nr);

            if(0 == shop)
                break;

            if(ch->in_room != shop->in_room)
                break;

            switch(cmd) {
            case cmdBuy:		// buy
                if(!AWAKE(targ))
                    return false;

                if(FIGHTING(targ)) {
                    do_say(targ, "I'm too busy for that right now", cmd_fake);
                    return true;
                }
                shopping_buy((const char *) arg,ch,targ,shop);
                return true;

            case cmdSell:		// sell
                if(!AWAKE(targ))
                    return false;

                if(FIGHTING(targ)) {
                    do_say(targ, "I'm too busy for that right now", cmd_fake);
                    return true;
                }
                shopping_sell((const char *) arg,ch,targ,shop);
                return true;

            case cmdValue:		// value
                if(!AWAKE(targ))
                    return false;

                if(FIGHTING(targ)) {
                    do_say(targ, "I'm too busy for that right now", cmd_fake);
                    return true;
                }
                shopping_value((const char *) arg,ch,targ,shop);
                return true;

            case cmdList:		// list
                if(!AWAKE(targ))
                    return false;

                if(FIGHTING(targ)) {
                    do_say(targ, "I'm too busy for that right now", cmd_fake);
                    return true;
                }
                shopping_list((const char *) arg,ch,targ,shop);
                return true;

            case cmdKill:		// kill
            case cmdHit:		// hit
                only_argument((const char *) arg, argm);

                if (targ == get_char_room(argm, ch->in_room)) {
                    shopping_kill((const char *) arg, ch, targ, shop);
                    return true;
                }
                break;

            case cmdCast:		// cast
            case cmdRecite:		// recite
            case cmdUse:		// use
                act("$N tells you 'No magic here - kid!'.",
                    false, ch, 0, targ, TO_CHAR);
                return true;
            default:
                return false;
            }
        }
        break;
    default:
        return false;
    }

    return false;
}

void boot_the_shops(void) {
    char buf[256];
    int temp;
    int count;
    FILE *shop_f;

    if (!(shop_f = fopen(SHOP_FILE, "r"))) {
        perror("Error in boot shop\n");
        exit(0);
    }

    while(fgets(buf, sizeof(buf), shop_f)) {
        if(*buf == '#')		/* a new shop */
        {
            shop_data	shop;

            for(count=0;count<MAX_PROD;count++) {
                fscanf(shop_f,"%d \n", &temp);
                if (temp >= 0)
                    shop.producing[count]= real_object(temp);
                else
                    shop.producing[count]= temp;
            }
            fscanf(shop_f,"%lf \n", &shop.profit_buy);
            fscanf(shop_f,"%lf \n", &shop.profit_sell);
            for(count=0;count<MAX_TRADE;count++) {
                fscanf(shop_f,"%d \n", &temp);
                shop.type[count] = (byte) temp;
            }
            shop.no_such_item1.fread(shop_f);
            shop.no_such_item2.fread(shop_f);
            shop.do_not_buy.fread(shop_f);
            shop.missing_cash1.fread(shop_f);
            shop.missing_cash2.fread(shop_f);
            shop.message_buy.fread(shop_f);
            shop.message_sell.fread(shop_f);
            fscanf(shop_f,"%d \n", &shop.temper1);
            fscanf(shop_f,"%d \n", &shop.temper2);
            fscanf(shop_f,"%d \n", &shop.keeper);
            fscanf(shop_f,"%d \n", &shop.with_who);
            fscanf(shop_f,"%d \n", &shop.in_room);
            fscanf(shop_f,"%d \n", &shop.open1);
            fscanf(shop_f,"%d \n", &shop.close1);
            fscanf(shop_f,"%d \n", &shop.open2);
            fscanf(shop_f,"%d \n", &shop.close2);

            if(real_mobile(shop.keeper) > 0)
                shop.keeper = real_mobile(shop.keeper);
            else {
                print_log("Non-existent shopkeeper vnum = %d in room %d",
                          shop.keeper, shop.in_room);
                shop.keeper = 0;
            }

            shop_index.push_back(shop);
        } else if(*buf == '$')	/* EOF */
            break;
    }

    fclose(shop_f);
}

void kill_shops(void) {

    shop_index.erase(shop_index.begin(), shop_index.end());
}

void show_bought(char_data* who, obj_data* what,
                 const char* how, int howmany) {
    char buf[256];

    if(howmany == 1) {
        snprintf(buf, sizeof(buf),  "$n %ss $p.", how);
        act(buf, false, who, what, NULL, TO_ROOM);
        snprintf(buf, sizeof(buf),  "You %s $p.", how);
        act(buf, false, who, what, NULL, TO_CHAR);
    } else if(howmany > 1) {
        snprintf(buf, sizeof(buf),  "$n %ss $p (%d).", how, howmany);
        act(buf, false, who, what, NULL, TO_ROOM);
        snprintf(buf, sizeof(buf), "You %s $p (%d).", how, howmany);
        act(buf, false, who, what, NULL, TO_CHAR);
    }
}

shop_data* shop_find(int nr) {
    vector<shop_data, collectable>::iterator	it;

    for(it = shop_index.begin() ; it != shop_index.end() ; ++it)
        if((*it).keeper == nr)
            return &(*it);

    return NULL;
}

void check_shops(char_data* ch) {
    char_data*	mob;
    MobOccurHandler	proc = MobProcByName("shop_keeper");
    string_block	sb;

    EACH_CHARACTER(mob) {
        if(MobHasProc(mob, proc)) {
            shop_data*	shop = shop_find(mob->nr);

            if(0 == shop)
                sb.printf("Mob %d is shop_keeper but no shop\n\r",
                          MobVnum(mob));
            else {
                for(int i = 0 ; i < MAX_PROD ; ++i) {
                    if(shop->producing[i] > 0) {
                        bool found = false;

                        OBJ_IN_GDLIST(obj, mob->carrying) {
                            if(obj->item_number == shop->producing[i]) {
                                found = true;
                                break;
                            }
                        } END;

                        if(!found)
                            sb.printf("Mob %d doesn't have %d\n\r",
                                      MobVnum(mob), shop->producing[i]);
                    }
                }
            }
        }
    } END;

    sb.page_string(ch);
}
