/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:17 $
*  $Revision: 1.4 $
 */
#ifndef __NS_H
#define __NS_H

bool		start_name_server(descriptor_data* desc,
				  sockaddr_in* local,
				  sockaddr_in* remote);

#endif
