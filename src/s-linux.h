/*
 * Copr. 1994-7 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:17 $
*  $Revision: 1.7 $
 */

//
// define presence of some headers to include
//
#define HAVE_SYS_FILE_H		1
#define	HAVE_TIME_H		1
#define HAVE_STDLIB_H		1
#define HAVE_UNISTD_H		1
#define HAVE_ARPA_INET_H	1
#define HAVE_FEATURES_H		1
#define HAVE_MALLOC_H		1
#define HAVE_GETOPT_H		1
#if defined(__GLIBC__) && (__GLIBC__ >= 2)
#define HAVE_ERRNO_H		1
#else
#undef HAVE_ERRNO_H
#endif
#define HAVE_GDBM_H		1

//
// define existence of some specific routines
//
#define HAVE_inet_ntoa		1
#define HAVE_srand		1
#define HAVE_getdtablesize	1
#if !defined(__GLIBC__) || (__GLIBC__ < 2)
#define HAVE_sbrk		1
#endif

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

typedef char		byte;
typedef unsigned char	ubyte;
typedef short		word;
typedef unsigned short	uword;
typedef long		dword;
typedef unsigned long	udword;
typedef udword		FLAGS;
typedef long long	qword;
typedef unsigned long long uqword;

typedef size_t		socket_size_t;

#define USE_errno 1
#else
#define USE_errno 0
#endif
