/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/04/19 03:19:48 $
*  $Revision: 1.5 $
 */
#ifndef __NS_H
#define __NS_H

#include "structs.h"
#include <netinet/in.h>

bool		start_name_server(descriptor_data* desc,
				  sockaddr_in* local,
				  sockaddr_in* remote);

#endif
