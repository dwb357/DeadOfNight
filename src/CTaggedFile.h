#ifndef __CTaggedFile_H
#define __CTaggedFile_H

/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/21 21:59:42 $
*  $Revision: 1.14 $
 */

#include "system.h"
#include "util_mem.h"
#include <fstream>
#include <string>

#include "sstring.h"

class CTaggedFactory;
class MTaggedObject;

class CTaggedFile : public fstream {
private:
    CTaggedFactory*	factory;

public:
    CTaggedFile(const char* file, openmode mode, CTaggedFactory* iFactory = NULL);

    MTaggedObject*	ReadObject(void);
    string		ReadToken(void);
    string		ReadString(void);
    long		ReadNumber(void);
    unsigned long	ReadUnsigned(void);
    void		SkipLine(void);
    void		SkipWhite(void);

    void		WriteString(const char* str);
    void		WriteString(const sstring_t& str) {
        WriteString(str.c_str());
    }

protected:
    string		ReadQuoted(void);
    string		ReadBlock(void);
    void		WriteBlock(const char*);
};

#endif
