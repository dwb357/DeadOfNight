#ifndef CHANNELS_H
#define CHANNELS_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/06/22 07:42:42 $
*  $Revision: 1.8 $
*/

#define COM_THINK	0x001
#define COM_IMP		0x002
#define COM_SHOUT	0x004
#define COM_AUCTION	0x008
#define COM_RUMOR	0x010
#define COM_LOG		0x020
#define COM_CLAN	0x040
#define COM_OOC		0x080
#define COM_BUILDERS	0x100
#define COM_ISAY        0x200
#define COM_OSAY        0x400

#define COM_DEAF_MASK	(COM_SHOUT|COM_AUCTION|COM_RUMOR|COM_OOC)

#endif
