/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:35 $
*  $Revision: 1.3.2.1 $
*/

#ifndef OPINION_H
#define OPINION_H

int RemHated( struct char_data *ch, struct char_data *pud); 
int AddHated( struct char_data *ch, struct char_data *pud); 
void AddHatred( struct char_data *ch, int parm_type, int parm);
void RemHatred( struct char_data *ch, unsigned short bitv);
void FreeHates( struct char_data *ch);
int Hates( struct char_data *ch, struct char_data *v);
struct char_data *FindAHatee( struct char_data *ch);

int RemFeared( struct char_data *ch, struct char_data *pud);
void AddFears( struct char_data *ch, int parm_type, int parm);
int AddFeared( struct char_data *ch, struct char_data *pud);
int RemFears( struct char_data *ch, unsigned short bitv);
void FreeFears( struct char_data *ch);
int Fears( struct char_data *ch, struct char_data *v);
struct char_data *FindAFearee( struct char_data *ch);

#endif
