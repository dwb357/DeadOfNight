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
XMLTranscode	gLF("\n");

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

void AddAttribute(DOMDocument* doc,
		  DOMElement* element,
		  const XMLCh* name,
		  const XMLCh* value)
{
    DOMAttr*	attr = doc->createAttribute(name);
    attr->setValue(value);

    element->setAttributeNode(attr);
}

void AddMessage(DOMDocument* doc,
		const char* author,
		const char* date,
		const char* subject,
		const char* message)
{
    DOMElement* mesg = doc->createElement(gMessage);

    AddAttribute(doc, mesg, gAuthor, XMLTranscode(author));
    AddAttribute(doc, mesg, gDate, XMLTranscode(date));
    AddAttribute(doc, mesg, gSubject, XMLTranscode(subject));

    string		str(message);
    {
	sstring_t::size_type	index;
	while(sstring_t::npos != (index = str.find('\r')))
	    str.replace(index, 1, "");
	str.replace(0, 0, "\n");
    }

    DOMText*		text = doc->createTextNode(XMLTranscode(str.c_str()));
    mesg->appendChild(text);

    DOMElement*	root = dynamic_cast<DOMElement*>(doc->getDocumentElement());
    root->appendChild(mesg);
    root->appendChild(doc->createTextNode(gLF));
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

    {
	DOMElement*	root = dynamic_cast<DOMElement*>(document->getDocumentElement());
	root->appendChild(document->createTextNode(gLF));
    }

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
	    char	buffer[size + 1];
	    if(size != fread(buffer, 1, size, fp))
		break;
	    buffer[size] = 0;

	    char*	date = buffer + 1;
	    date[12] = 0;

	    char*	author = date + 15;
	    char*	subject = index(author, '/');

	    *subject = 0;
	    subject += 3;

	    if(!get(size, fp))
		break;
	    char	message[size + 1];
	    if(size != fread(message, 1, size, fp))
		break;
	    message[size] = 0;

	    AddMessage(document, author, date, subject, message);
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

