/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
 */
#ifndef __NS_H
#define __NS_H

bool		start_name_server(struct descriptor_data* desc,
				  struct sockaddr_in* peer);

#endif
