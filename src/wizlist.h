/*
*  $Author: thrytis $
*  $Date: 1995/04/29 08:09:09 $
*  $Revision: 2.30 $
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

