#ifndef __NS_H
#define __NS_H

/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:58 $
*  $Revision: 1.7 $
 */

#include "structs.h"
#include <netinet/in.h>

bool		start_name_server(descriptor_data* desc,
                        sockaddr_in* local,
                        sockaddr_in* remote);

#endif
