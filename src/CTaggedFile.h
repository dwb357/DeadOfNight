/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
 */
#ifndef __CTaggedFile_H
#define __CTaggedFile_H

#include <fstream.h>
#include "util_mem.h"
#include <string>

#include "sstring.h"

class CTaggedFactory;
class MTaggedObject;

class CTaggedFile : public fstream
{
private:
    CTaggedFactory*	factory;
    
public:
    CTaggedFile(const char* file, int mode, CTaggedFactory* iFactory = NULL);
    
    MTaggedObject*	ReadObject(void);
    string		ReadToken(void);
    string		ReadString(void);
    long		ReadNumber(void);
    unsigned long	ReadUnsigned(void);
    void		SkipLine(void);
    void		SkipWhite(void);

    void		WriteString(const char* str);
    void		WriteString(const sstring_t* str) {
	WriteString(ss_data(str));
    }

protected:
    string		ReadQuoted(void);
    string		ReadBlock(void);
    void		WriteBlock(const char*);
};

#endif
