#ifndef __NS_H
#define __NS_H

/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
 */

#include "structs.h"
#include <netinet/in.h>

bool		start_name_server(descriptor_data* desc,
                        sockaddr_in* local,
                        sockaddr_in* remote);
extern void	printhost(in_addr* addr, char* buf);
extern void	printhostaddr(in_addr* addr, char* buf);

#endif
