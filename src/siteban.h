#ifndef SITEBAN_H
#define SITEBAN_H

/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*
*  $Author: dwb $
*  $Date: 2002/06/12 08:32:13 $
*  $Revision: 1.11 $
************************************************************************* */

void add_ban(bool allow, const char* site, const char* name, int trust, const char* comment);

void boot_bans(void);
void kill_bans(void);

enum CheckBans {
    checkConnect,		// can site connect
    checkCreate,		// can site create new chars
    checkLogin			// can site login old chars
};

bool BanCheck(descriptor_data* data, CheckBans check);

#endif
