#include "XMLParser.h"

#include <xercesc/parsers/AbstractDOMParser.hpp>
#include <xercesc/dom/DOM.hpp>
#include <xercesc/sax/SAXException.hpp>
#include <iostream>

#include "XMLTranscode.h"

static void DumpNode(const DOMNode* node, int indent = 0)
{
    XMLTranscode	name(node->getNodeName());
    XMLTranscode	value(node->getNodeValue());

    for(int i = 0 ; i < indent ; ++i)
	putchar(' ');

    printf("name='%s' type=%d\n",
	   name.c_str(), node->getNodeType());

    for(node = node->getFirstChild() ; node ; node = node->getNextSibling())
	DumpNode(node, indent + 2);
}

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

// ---------------------------------------------------------------------------
//  MyHandlers: Overrides of the DOM ErrorHandler interface
// ---------------------------------------------------------------------------
bool XMLParser::handleError(const DOMError& domError)
{
    std::string	mesg;

#if 0
    DOMLocator*		loc = domError.getLocation();
    const XMLCh*	uri = loc ? loc->getURI() : NULL;

    if(uri)
    {
	mesg += XMLTranscode(uri).c_str();
	mesg += ":";
	mesg += loc->getLineNumber();

	switch(domError.getSeverity())
	{
	case DOMError::DOM_SEVERITY_WARNING:
	    mesg += ": Warning: ";
	    break;

	case DOMError::DOM_SEVERITY_ERROR:
	    mesg += ": Error: ";
	    break;

	default:
	    mesg += ": Fatal: ";
	    break;
	}
    }
#endif

    if(domError.getMessage())
	mesg += XMLTranscode(domError.getMessage()).c_str();

    if(error == "")
	error = mesg;

    return domError.getSeverity() == DOMError::DOM_SEVERITY_WARNING;
}

void XMLParser::resetErrors()
{
    error = "";
}

