#include "XMLParser.h"

#include <xercesc/parsers/AbstractDOMParser.hpp>
#include <xercesc/dom/DOM.hpp>
#include <xercesc/sax/SAXException.hpp>
#include <iostream>
#include <unistd.h>

#include "XMLTranscode.h"

XMLParser::XMLParser(void)
{
    // Instantiate the DOM parser.
    XMLTranscode	gLS("LS");
    DOMImplementationLS *impl =	dynamic_cast<DOMImplementationLS*>(
	DOMImplementationRegistry::getDOMImplementation(gLS)
	);

    parser = impl->createDOMBuilder(DOMImplementationLS::MODE_SYNCHRONOUS, 0);

    parser->setErrorHandler(this);

    parser->setFeature(XMLUni::fgDOMNamespaces, false);
    parser->setFeature(XMLUni::fgXercesSchema, false);
    parser->setFeature(XMLUni::fgXercesSchemaFullChecking, false);

    parser->setFeature(XMLUni::fgDOMValidateIfSchema, true);

    // enable datatype normalization - default is off
    parser->setFeature(XMLUni::fgDOMDatatypeNormalization, true);
}

XMLParser::~XMLParser(void)
{
    if(parser)
	parser->release();
}

DOMDocument* XMLParser::parse(const char* fileName, const char* rootType)
{
    DOMDocument*	document = NULL;
    std::string		error;

    parser->resetDocumentPool();

    try 
    {
	std::string	file(fileName);

	if(file[0] != '/')
	{
	    char	buf[512];
	    getcwd(buf, sizeof(buf));
	    
	    file.replace(0, 0, "/");
	    file.replace(0, 0, buf);
	}

	document = parser->parseURI(file.c_str());
    }
    catch (const XMLException& toCatch) 
    {
	XMLTranscode message(toCatch.getMessage());
	error = fileName;
	error += ": ";
	error += message;
	return NULL;
    }
    catch (const DOMException& toCatch) 
    {
	XMLTranscode message(toCatch.msg);
	error = fileName;
	error += ": ";
	error += message;
	return NULL;
    }
    catch (const SAXException& toCatch)
    {
	XMLTranscode message(toCatch.getMessage());
	error = fileName;
	error += ": ";
	error += message;
	return NULL;
    }
    catch (...) 
    {
	error = fileName;
	error += ": unexpected exception";
	return NULL;
    }

    if(SawError())
	return NULL;

    if(error != "")
    {
	SetError(error);
	return NULL;
    }

    if(document)
    {
	if(rootType)
	{
	    XMLTranscode	name(rootType);

	    DOMNode*	root = document->getDocumentElement();
	    if(NULL == root)
	    {
		error = fileName;
		error += ": no root element";
		return NULL;
	    }
	    else if(0 != XMLString::compareString(root->getNodeName(), name))
	    {
		error = fileName;
		error += ": must have doctype ";
		error += rootType;
		return NULL;
	    }
	}
    }
    else
    {
	error = fileName;
	error += ": unknown error";
	return NULL;
    }

    return document;
}

