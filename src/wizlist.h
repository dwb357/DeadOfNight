/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/12/15 22:13:45 $
*  $Revision: 1.6 $
************************************************************************* */

/*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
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

