#ifndef RECEPT_H
#define RECEPT_H

/*
*  $Author: dwb $
*  $Date: 1997/09/30 01:34:03 $
*  $Revision: 1.5 $
*/

#ifndef DB_H
#include "db.h"
#endif

typedef struct 
{
  int	normal;
  int	limited;
} rent_info_t;

struct char_data* LoadChar(struct char_data* ch, const char* name, int parts);
int SaveChar(struct char_data* recept, struct char_data* ch,
	     int in_room, int get_offer);
int OfferChar(struct char_data* recept, struct char_data* ch,
	      struct obj_cost*, int in_room, int noisy, 
	      rent_info_t* rate = 0);
int ChargeRent(struct char_data* ch);
void drop_unrented(struct char_data* ch);

#endif


