/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:18 $
*  $Revision: 1.8 $
************************************************************************* */

#ifndef SITEBAN_H
#define SITEBAN_H

void do_siteban(struct char_data *ch, const char *argument, int cmd);
void boot_bans(void);
void kill_bans(void);

enum CheckBans {
    checkConnect,		// can site connect
    checkCreate,		// can site create new chars
    checkLogin			// can site login old chars
};

bool BanCheck(struct descriptor_data* data, CheckBans check);

#endif
