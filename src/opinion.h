#ifndef OPINION_H
#define OPINION_H

/*
 * Copyright 1995 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.7 $
*/

bool RemHated( char_data *ch, char_data *pud);
bool AddHated( char_data *ch, char_data *pud);
void AddHatred( char_data *ch, int parm_type, int parm);
void RemHatred( char_data *ch, unsigned short bitv);
void FreeHates( char_data *ch);
bool Hates( char_data *ch, char_data *v);
char_data *FindAHatee( char_data *ch);

bool RemFeared( char_data *ch, char_data *pud);
void AddFears( char_data *ch, int parm_type, int parm);
bool AddFeared( char_data *ch, char_data *pud);
bool RemFears( char_data *ch, unsigned short bitv);
void FreeFears( char_data *ch);
bool Fears( char_data *ch, char_data *v);
char_data *FindAFearee( char_data *ch);

#endif
