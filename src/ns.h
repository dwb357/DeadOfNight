/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:35 $
*  $Revision: 1.3.2.1 $
 */
#ifndef __NS_H
#define __NS_H

bool		start_name_server(struct descriptor_data* desc,
				  struct sockaddr_in* peer);

#endif
