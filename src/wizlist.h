#ifndef WIZLIST_H
#define WIZLIST_H

/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
************************************************************************* */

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
