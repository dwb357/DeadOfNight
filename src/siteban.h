/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*
*  $Author: dwb $
*  $Date: 2000/10/18 03:36:54 $
*  $Revision: 1.8.2.1 $
************************************************************************* */

#ifndef SITEBAN_H
#define SITEBAN_H

void do_siteban(struct char_data *ch, const char *argument, int cmd);
void add_ban(bool allow, const char* site, const char* name, int trust, const char* comment);

void boot_bans(void);
void kill_bans(void);

enum CheckBans {
    checkConnect,		// can site connect
    checkCreate,		// can site create new chars
    checkLogin			// can site login old chars
};

bool BanCheck(struct descriptor_data* data, CheckBans check);

#endif
