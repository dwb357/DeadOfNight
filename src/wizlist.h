/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:20 $
*  $Revision: 1.4 $
************************************************************************* */

#ifndef WIZLIST_H
#define WIZLIST_H

/*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:20 $
*  $Revision: 1.4 $
*/

struct wiznest {
  char *name;
  char *title; 
};

struct wiznode {
  struct wiznest stuff[150];
};

struct wizlistgen {
   int number[10];
   struct wiznode lookup[10];
};

#endif /* WIZLIST_H */
