#include <stdio.h>
#include <iostream>

#include "system.h"

#include <xercesc/util/PlatformUtils.hpp>
#include <xercesc/dom/DOM.hpp>

#include "XMLFile.h"
#include "XMLTranscode.h"

#define BOARD_QUALNAME	"board"
#define BOARD_PUBID	"-//dead.greenwing.com//Board File 1.0//EN"
#define BOARD_SYSID	"board.dtd"

XMLTranscode	gMessage("message");
XMLTranscode	gSubject("subject");
XMLTranscode	gText("text");
XMLTranscode	gAuthor("author");
XMLTranscode	gDate("date");

bool get(size_t& value, FILE* fp)
{
    unsigned char	bytes[sizeof(int)];

    if(fread(bytes, 1, sizeof(int), fp) != sizeof(int))
	return false;

    value = ((bytes[0] << 0) |
	     (bytes[1] << 8) |
	     (bytes[2] << 16) |
	     (bytes[3] << 24));

    return true;
}

void Convert(const char* src)
{
    XMLFile		writer;
    DOMDocument*	document = writer.createDocument(BOARD_QUALNAME,
							 BOARD_PUBID,
							 BOARD_SYSID);
    if(NULL == document)
    {
	std::cerr << writer.GetError() << std::endl;
	return;
    }

    DOMElement*	root = dynamic_cast<DOMElement*>(document->getDocumentElement());

    FILE*		fp = fopen(src, "r");
    if(NULL == fp)
    {
	perror(src);
	return;
    }

    size_t	mesgs;
    if(get(mesgs, fp))
    {
	for(size_t i = 0 ; i < mesgs ; ++i)
	{
	    size_t	size;

	    if(!get(size, fp))
		break;
	    char	subject[size + 1];
	    if(size != fread(subject, 1, size, fp))
		break;
	    subject[size] = 0;

	    fprintf(stderr, "%s\n", subject);

	    if(!get(size, fp))
		break;
	    char	message[size + 1];
	    if(size != fread(message, 1, size, fp))
		break;
	    message[size] = 0;
	}
    }

    fclose(fp);

    std::string		new_file(src);
    new_file += ".xml";

    writer.write(new_file.c_str());
}

int main(int argc, char* argv[])
{
    XMLPlatformUtils::Initialize();

    for(int i = 1 ; i < argc ; ++i)
	Convert(argv[i]);

    XMLPlatformUtils::Terminate();
}
