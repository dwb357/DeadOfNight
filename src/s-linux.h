/*
 * Copr. 1994-7 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:36 $
*  $Revision: 1.6.2.1 $
 */

#define LINUX		1

#define HAVE_srand	1

#define USE_sys_file	1
#define USE_time	1
#define USE_stdlib	1
#define USE_unistd	1

#define HAVE_inet_ntoa	1

#define MAX_OPEN_FILES	128
#undef	HAVE_TM_ZONE
#define HAVE_TZNAME

/*
 * if some things are builtin or not..
 */
#define NEED_STRDUP	0

typedef char		byte;
typedef unsigned char	ubyte;
typedef short		word;
typedef unsigned short	uword;
typedef long		dword;
typedef unsigned long	udword;
typedef udword		FLAGS;
typedef long long	qword;
typedef unsigned long long uqword;

#include <features.h>

#if defined(__GLIBC__) && (__GLIBC__ >= 2)
#define USE_errno 1
#else
#define USE_errno 0
#endif
