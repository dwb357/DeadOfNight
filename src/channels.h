#ifndef CHANNELS_H
#define CHANNELS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1998/01/10 06:50:41 $
*  $Revision: 1.4 $
*/

#define COM_THINK	0x001
#define COM_IMP		0x002
#define COM_SHOUT	0x004
#define COM_AUCTION	0x008
#define COM_RUMOR	0x010
#define COM_LOG		0x020
#define COM_CLAN	0x040
#define COM_OOC		0x080

#define COM_DEAF_MASK	(COM_SHOUT|COM_AUCTION|COM_RUMOR|COM_OOC)

void do_comm(struct char_data* ch, char* argument, int cmd);
void do_channels(struct char_data* ch, char* argument, int cmd);
void do_deafen(struct char_data* ch, char* argument, int cmd);

#endif
