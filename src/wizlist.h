#ifndef WIZLIST_H
#define WIZLIST_H

/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:53 $
*  $Revision: 1.7 $
************************************************************************* */

struct wiznest {
    char *name;
    char *title;
};

struct wiznode {
    wiznest stuff[150];
};

struct wizlistgen {
    int number[10];
    wiznode lookup[10];
};

#endif /* WIZLIST_H */
