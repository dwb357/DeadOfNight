#ifndef __CTaggedFile_H
#define __CTaggedFile_H

#include <fstream.h>
#include "util_mem.h"
#include <string>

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

protected:
    string		ReadQuoted(void);
    string		ReadBlock(void);
    void		WriteBlock(const char*);
};

#endif
