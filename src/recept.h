#ifndef RECEPT_H
#define RECEPT_H

/*
* Copyright 1997 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/10/12 09:32:51 $
*  $Revision: 1.11 $
*/

#ifndef DB_H
#include "db.h"
#endif

class rent_info_t {
public:
    int	normal;
    int	limited;
};

char_data* LoadChar(char_data* ch, const char* name, int parts);
int SaveChar(char_data* recept, char_data* ch,
             int in_room, int get_offer);
void OfferChar(char_data* recept, char_data* ch,
              obj_cost*, int in_room,
              rent_info_t* rate = 0);
bool ChargeRent(char_data* ch);
void drop_unrented(char_data* ch);

#endif


