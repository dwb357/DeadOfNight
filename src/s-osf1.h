/*
 * Copr. 1994-7 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/08/12 13:28:53 $
*  $Revision: 1.1 $
 */

//
// define presence of some headers to include
//
#define HAVE_SYS_FILE_H		1
#define	HAVE_TIME_H		1
#define HAVE_STDLIB_H		1
#define HAVE_UNISTD_H		1
#define HAVE_ARPA_INET_H	1
#define HAVE_MALLOC_H		1
#define HAVE_GETOPT_H		1
#define HAVE_ERRNO_H		1
#define HAVE_GDBM_H		1
#define HAVE_DIRENT_H		1
#define HAVE_SIGNAL_H		1

#define HAVE_sstream		1

//
// define existence of some specific routines
//
#define HAVE_inet_ntoa		1
#define HAVE_srand		1
#define HAVE_getdtablesize	1
#undef HAVE_sbrk		
#undef HAVE_end		

//
// define existence of some fields
//
#undef	HAVE_TM_ZONE
#define HAVE_TZNAME

/*
 * if some things are builtin or not..
 */
#define NEED_STRDUP	0

#define MAX_OPEN_FILES	128


#include <sys/types.h>

typedef char		byte;
typedef unsigned char	ubyte;
typedef short		word;
typedef unsigned short	uword;
typedef long		dword;
typedef unsigned long	udword;
typedef udword		FLAGS;
typedef long long	qword;
typedef unsigned long long uqword;
typedef size_t		socklen_t;

#ifdef sigaction
#undef sigaction
#endif
#define sigaction _Esigaction
#define snprintf(a,b,...) sprintf(a,__VA_ARGS__)
#define vsnprintf(a,b,...) vsprintf(a,__VA_ARGS__)

using namespace std;

