/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2001/12/09 14:23:23 $
*  $Revision: 1.11 $
************************************************************************* */

#include "CTaggedFile.h"
#include "CTaggedFactory.h"
#include "MTaggedObject.h"
#include <cstdlib>

CTaggedFile::CTaggedFile(const char* name, openmode mode,
                         CTaggedFactory* iFactory)
        : fstream(name, mode) {
    factory = iFactory;
}

MTaggedObject* CTaggedFile::ReadObject(void) {
    string		token;
    MTaggedObject*	obj = 0;

    if((token = ReadToken()) == "create") {
        string		cname = ReadToken();

        if(!(obj = factory->CreateClass(cname, this))) {
            cerr << "CTaggedFile: illegal class name " << cname << "\n";
            return NULL;
        }

        do {
            string	fname = ReadToken();

            if(fname == "end")
                break;

            if(!obj->SetField(fname, this)) {
                cerr << cname << ": Illegal field: \"" << fname << "\"\n";
                SkipLine();
            }
        } while(1);

        SkipLine();
    } else if(good()) {
        cerr << "CTaggedFile: expected create, found " << token << "\n";
        return NULL;
    }

    return obj;
}

string CTaggedFile::ReadToken(void) {
    SkipWhite();

    char c = peek();

    // comments are good, comments are our friend
    while(c == '#') {
        SkipLine();
        c = peek();
    }

    if(c == '"')
        return ReadQuoted();
    else if(c == '<')
        return ReadBlock();
    else {
        string	tok;
        *this >> tok;
        return tok;
    }
}

string CTaggedFile::ReadQuoted(void) {
    string	value;
    char	quote = get();
    int		ch;

    while((ch = get()) != EOF && ch != quote)
        value += ch;

    return value;
}

string CTaggedFile::ReadBlock(void) {
    string	value;
    string	terminator;
    char	buf[256];

    get();		// drop the <

    *this >> terminator;
    SkipLine();

    while(get(buf, sizeof(buf), '\n'), good()) {
        if(buf == terminator)
            break;
        value += buf;
        value += get();
        value += '\r';
    }

    return value;
}

void CTaggedFile::WriteBlock(const char* str) {
    const char*		ptr;

    (*this) << " <EOF\n";
    while(*str && (ptr = index(str, '\r')) != 0) {
        write(str, ptr - str);
        str = ptr + 1;
    }

    if(*str)
        (*this) << str;

    (*this) << "EOF";
}

void CTaggedFile::SkipLine(void) {
    while(peek() != '\n' && good())
        get();
    get();
}

void CTaggedFile::SkipWhite(void) {
    while(isspace(peek()) && good())
        get();
}

string CTaggedFile::ReadString(void) {
    return ReadToken();
}

long CTaggedFile::ReadNumber(void) {
    string	token = ReadToken();

    return strtol(token.c_str(), NULL, 10);
}

unsigned long CTaggedFile::ReadUnsigned(void) {
    string	token = ReadToken();

    return strtoul(token.c_str(), NULL, 10);
}

void CTaggedFile::WriteString(const char* str) {
    if(index(str, '\n'))
        WriteBlock(str);
    else if(index(str, ' '))
        (*this) << '\"' << str << '\"';
    else
        (*this) << str;
}
