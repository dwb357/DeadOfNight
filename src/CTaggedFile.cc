#include "CTaggedFile.h"
#include "CTaggedFactory.h"
#include "MTaggedObject.h"
#include <stdlib.h>

CTaggedFile::CTaggedFile(istream* iStream, CTaggedFactory* iFactory)
{
    stream = iStream;
    factory = iFactory;
}
    
MTaggedObject* CTaggedFile::ReadObject(void)
{
    string		token;
    MTaggedObject*	obj = 0;

    if((token = ReadToken()) == "create")
    {
	string		cname = ReadToken();
	    
	if(!(obj = factory->CreateClass(cname)))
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
		cerr << cname << ": Illegal field: \"" << fname << "\"\n";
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
    }
    
    return value;
}

void CTaggedFile::SkipLine(void)
{
    while(stream->peek() != '\n')
	stream->get();
    stream->get();
}

void CTaggedFile::SkipWhite(void)
{
    while(isspace(stream->peek()))
	stream->get();
}

string CTaggedFile::ReadString(void)
{
    return ReadToken();
}

int CTaggedFile::ReadNumber(void)
{
    return atoi(ReadToken().c_str());
}
