#ifndef RECEPT_H
#define RECEPT_H

/*
* Copyright 1997 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.9.4.1 $
*/

#ifndef DB_H
#include "db.h"
#endif

typedef struct {
    int	normal;
    int	limited;
}
rent_info_t;

char_data* LoadChar(char_data* ch, const char* name, int parts);
int SaveChar(char_data* recept, char_data* ch,
             int in_room, int get_offer);
int OfferChar(char_data* recept, char_data* ch,
              obj_cost*, int in_room, int noisy,
              rent_info_t* rate = 0);
int ChargeRent(char_data* ch);
void drop_unrented(char_data* ch);

#endif


