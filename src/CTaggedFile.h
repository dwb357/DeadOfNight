#ifndef __CTaggedFile_H
#define __CTaggedFile_H

#include <iostream.h>
#include <string>

class CTaggedFactory;
class MTaggedObject;

class CTaggedFile
{
private:
    istream*		stream;
    CTaggedFactory*	factory;
    
public:
    CTaggedFile(istream* iStream, CTaggedFactory* iFactory);
    
    MTaggedObject*	ReadObject(void);
    string		ReadToken(void);
    string		ReadString(void);
    int			ReadNumber(void);
    void		SkipLine(void);
    void		SkipWhite(void);

protected:
    string		ReadQuoted(void);
    string		ReadBlock(void);
};

#endif
