#ifndef EDIT_H
#define EDIT_H

#if 0
#include <sys/types.h>
#endif

#if !defined(__GNUC__) || __GNUC__ < 2 || __GNUC_MINOR__ < 6
typedef ubyte		bool;
#endif

typedef long		VNUM;
typedef short		word;
typedef long		dword;

#define	CTRL(x)	(x & 0x1f)

enum {
    // special characters
    SOFT_CR = '\r',
    HARD_CR = '\n',
    ESC = '\033',
    SPACE = ' ',
    TAB = CTRL('i'),
    DEL = 0177,

    // command characters
    cBEGIN = CTRL('a'),
    cEND = CTRL('e'),
    cUP = CTRL('p'),
    cDOWN = CTRL('n'),
    cLEFT = CTRL('b'),
    cRIGHT = CTRL('f'),
    cNEXT = TAB,
    cSELECT = CTRL('j'),
    cTOGGLE = SPACE,
    cINSERT = CTRL('o'),
    cDELETE_F = CTRL('d'),
    cDELETE_B = DEL,
    cUNDO = CTRL('u'),
    cREDRAW = CTRL('l'),
    cKILL = CTRL('k'),

    cSEARCH_F = '/',
    cSEARCH_B = '?',

    cSTANDARDIZE = 's',
    cEVALUATE = 'e',

    cMUD = 'm',

    cQUIT = ESC
    };

#endif
