#ifndef __CTaggedFile_H
#define __CTaggedFile_H

#include <fstream.h>
#include "util_mem.h"
#include <string>

class CTaggedFactory;
class MTaggedObject;

class CTaggedFile
{
private:
    fstream*		stream;
    CTaggedFactory*	factory;
    
public:
    CTaggedFile(fstream* iStream, CTaggedFactory* iFactory);
    CTaggedFile(fstream* oStream);
    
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
    
friend CTaggedFile&	operator<<(CTaggedFile& file, string& string);
friend CTaggedFile&	operator<<(CTaggedFile& file, const char* string);
friend CTaggedFile&	operator<<(CTaggedFile& file, int n);
friend CTaggedFile&	operator<<(CTaggedFile& file, long n);
friend CTaggedFile&	operator<<(CTaggedFile& file, unsigned int n);
friend CTaggedFile&	operator<<(CTaggedFile& file, unsigned long n);
friend CTaggedFile&	operator<<(CTaggedFile& file, char c);
};

inline CTaggedFile&	operator<<(CTaggedFile& file, string& string)
{
    (*file.stream) << string;
    return file;
}

inline CTaggedFile&	operator<<(CTaggedFile& file, const char* string)
{
    (*file.stream) << string;
    return file;
}

inline CTaggedFile&	operator<<(CTaggedFile& file, int n)
{
    (*file.stream) << n;
    return file;
}

inline CTaggedFile&	operator<<(CTaggedFile& file, long n)
{
    (*file.stream) << n;
    return file;
}

inline CTaggedFile&	operator<<(CTaggedFile& file, unsigned int n)
{
    (*file.stream) << n;
    return file;
}

inline CTaggedFile&	operator<<(CTaggedFile& file, unsigned long n)
{
    (*file.stream) << n;
    return file;
}

inline CTaggedFile&	operator<<(CTaggedFile& file, char c)
{
    (*file.stream) << c;
    return file;
}

#endif
