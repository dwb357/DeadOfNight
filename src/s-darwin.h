/*
 * Copr. 1994-7 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/08/12 12:56:38 $
*  $Revision: 1.6 $
 */

//
// define presence of some headers to include
//
#define HAVE_SYS_FILE_H		1
#define	HAVE_TIME_H		1
#define HAVE_STDLIB_H		1
#define HAVE_UNISTD_H		1
#define HAVE_ARPA_INET_H	1
#undef HAVE_FEATURES_H		
#undef HAVE_MALLOC_H		
#undef HAVE_GETOPT_H		
#define	HAVE_ERRNO_H		1
#undef HAVE_GDBM_H		

#if defined(__GNUG__) && ((__GNUC__ * 1000 + __GNUC_MINOR__) <= 3000)
#define HAVE_strstream		1
#else
#define HAVE_sstream		1
#endif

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
#define	HAVE_TM_ZONE		1
#undef HAVE_TZNAME


#define MAX_OPEN_FILES	128

typedef char		byte;
typedef unsigned char	ubyte;
typedef short		word;
typedef unsigned short	uword;
typedef long		dword;
typedef unsigned long	udword;
typedef udword		FLAGS;
typedef long long	qword;
typedef unsigned long long uqword;

typedef int		socklen_t;

using namespace std;
