#include "CTaggedFile.h"
#include "CTaggedFactory.h"
#include "MTaggedObject.h"
#include <stdlib.h>

CTaggedFile::CTaggedFile(fstream* iStream, CTaggedFactory* iFactory)
{
    stream = iStream;
    factory = iFactory;
}

CTaggedFile::CTaggedFile(fstream* oStream)
{
    stream = oStream;
    factory = 0;
}

MTaggedObject* CTaggedFile::ReadObject(void)
{
    string		token;
    MTaggedObject*	obj = 0;

    if((token = ReadToken()) == "create")
    {
	string		cname = ReadToken();
	    
	if(!(obj = factory->CreateClass(cname, this)))
	{
	    cerr << "CTaggedFile: illegal class name " << cname << "\n";
	    return NULL;
	}

	do
	{
	    string	fname = ReadToken();
	    
	    if(fname == "end")
		break;
	    
	    if(!obj->SetField(fname, this))
	    {
		cerr << cname << ": Illegal field: \"" << fname << "\"\n";
		SkipLine();
	    }
	}
	while(1);

	SkipLine();
    }
    else if(stream->good())
    {
	cerr << "CTaggedFile: expected create, found " << token << "\n";
	return NULL;
    }

    return obj;
}

string CTaggedFile::ReadToken(void)
{
    SkipWhite();
    
    if(stream->peek() == '"')
	return ReadQuoted();
    else if(stream->peek() == '<')
	return ReadBlock();
    else
    {
	string	token;
	*stream >> token;
	return token;
    }
}

string CTaggedFile::ReadQuoted(void)
{
    string	value;
    char	quote = stream->get();
    int		ch;
    
    while((ch = stream->get()) != EOF && ch != quote)
	value += ch;
    
    return value;
}

string CTaggedFile::ReadBlock(void)
{
    string	value;
    string	terminator;
    char	buf[256];
    
    stream->get();		// drop the <
    
    *stream >> terminator;
    SkipLine();

    while(stream->get(buf, sizeof(buf), '\n'), stream->good())
    {
	if(buf == terminator)
	    break;
	value += buf;
	value += stream->get();
	value += '\r';
    }
    
    return value;
}

void CTaggedFile::WriteBlock(const char* str)
{
    const char*		ptr;
    
    (*stream) << " <EOF\n";
    while(*str && (ptr = index(str, '\r')) != 0)
    {
	stream->write(str, ptr - str);
	str = ptr + 1;
    }

    if(*str)
	(*stream) << str;
	    
    (*stream) << "EOF";
}

void CTaggedFile::SkipLine(void)
{
    while(stream->peek() != '\n' && stream->good())
	stream->get();
    stream->get();
}

void CTaggedFile::SkipWhite(void)
{
    while(isspace(stream->peek()) && stream->good())
	stream->get();
}

string CTaggedFile::ReadString(void)
{
    return ReadToken();
}

long CTaggedFile::ReadNumber(void)
{
    const char* ptr = ReadToken().c_str();

    return strtol(ptr, NULL, 10);
}

unsigned long CTaggedFile::ReadUnsigned(void)
{
    const char* ptr = ReadToken().c_str();

    return strtoul(ptr, NULL, 10);
}

void CTaggedFile::WriteString(const char* str)
{
    if(index(str, '\n'))
	WriteBlock(str);
    else if(index(str, ' '))
	(*stream) << '\"' << str << '\"';
    else
	(*stream) << str;
}
