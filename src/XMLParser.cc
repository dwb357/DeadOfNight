#include "XMLParser.h"

#include <xercesc/dom/DOM.hpp>
#include <xercesc/parsers/XercesDOMParser.hpp>
#include <xercesc/sax/SAXException.hpp>
#include "XMLTempString.h"

XMLParser::XMLParser(void)
{
    parser = new XercesDOMParser();

    parser->setValidationScheme(AbstractDOMParser::Val_Auto);
    parser->setDoSchema(true);
}

XMLParser::~XMLParser(void)
{
    if(0 != parser)
	delete parser;
}

DOMDocument* XMLParser::parse(const char* fileName, const char* rootType)
{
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

	parser->parse(file.c_str());
    }
    catch (const XMLException& toCatch) 
    {
	XMLTempString message(toCatch.getMessage());
	error = fileName;
	error += ": ";
	error += message;
	return NULL;
    }
    catch (const DOMException& toCatch) 
    {
	XMLTempString message(toCatch.msg);
	error = fileName;
	error += ": ";
	error += message;
	return NULL;
    }
    catch (const SAXException& toCatch)
    {
	XMLTempString message(toCatch.getMessage());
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

    DOMDocument*	document = parser->getDocument();

    if(rootType)
    {
	XMLTempString	name(rootType);

	DOMNode*	root = document->getDocumentElement();
	if(NULL == root)
	{
	    error = fileName;
	    error += ": no root element";
	    document = NULL;
	}
	else if(0 != XMLString::compareString(root->getNodeName(), name))
	{
	    error = fileName;
	    error += ": must have doctype ";
	    error += rootType;
	    document = NULL;
	}
    }

    return document;
}

