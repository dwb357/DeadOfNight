#ifndef RECEPT_H
#define RECEPT_H

/*
* Copyright 1997 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/11/12 11:18:06 $
*  $Revision: 1.12.2.1 $
*/

#ifndef DB_H
#include "db.h"
#endif

class rent_info_t {
public:
    int	normal;
    int	limited;
};

void OfferChar(
	       char_data* ch,
	       int in_room,
	       char_data* recept = 0, 
	       obj_cost* cost = 0,
	       rent_info_t* rate = 0
	       );
bool ChargeRent(char_data* ch);
void drop_unrented(char_data* ch);

#endif


