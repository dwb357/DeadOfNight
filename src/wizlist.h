/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:42 $
*  $Revision: 1.3.2.1 $
************************************************************************* */

/*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:42 $
*  $Revision: 1.3.2.1 $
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

