#ifndef WIZLIST_H
#define WIZLIST_H

/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/05/24 14:58:24 $
*  $Revision: 1.7.4.1 $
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
