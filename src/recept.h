#ifndef RECEPT_H
#define RECEPT_H

/*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
*/

#ifndef DB_H
#include "db.h"
#endif

struct char_data* LoadChar(struct char_data* ch, const char* name, int parts);
int SaveChar(struct char_data* recept, struct char_data* ch,
	     int in_room, int get_offer);
int OfferChar(struct char_data* recept, struct char_data* ch,
	      struct obj_cost*, int in_room, int noisy);
int ChargeRent(struct char_data* ch);
void drop_unrented(struct char_data* ch);

#endif
