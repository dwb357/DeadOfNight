#include "XMLFile.h"

#include <iostream>
#include <unistd.h>

#include <xercesc/dom/DOM.hpp>
#include <xercesc/parsers/AbstractDOMParser.hpp>
#include <xercesc/sax/SAXException.hpp>
#include <xercesc/framework/LocalFileFormatTarget.hpp>
#include <xercesc/framework/StdOutFormatTarget.hpp>
#include <xercesc/util/XMLUniDefs.hpp>

#include "XMLTranscode.h"

XMLFile::XMLFile(void)
    : mParser(NULL), mDocument(NULL), mShow(DOMNodeFilter::SHOW_ALL)
{
}

XMLFile::~XMLFile(void)
{
    if(NULL != mParser)
	mParser->release();
    else if(NULL != mDocument)
	mDocument->release();
}


// -----------------------------------------------------------------------
// create a new empty document with the given document element
// type and possibly referencing an external DTD
// -----------------------------------------------------------------------
DOMDocument* XMLFile::createDocument(const char* qualName,
				     const char* publicId,
				     const char* systemId,
				     const char* namespaceURI)
{
    // Instantiate the DOM parser.
    DOMImplementation*	impl = GetImplementation();
    DOMDocumentType*	docType = 0;

    XMLTranscode	qualNameX(qualName);

    if(publicId && systemId)
    {
	XMLTranscode	publicIdX(publicId);
	XMLTranscode	systemIdX(systemId);

	docType = impl->createDocumentType(qualNameX,
					   publicIdX,
					   systemIdX);
    }

    XMLTranscode	namespaceURIX(namespaceURI);

    SetDocument(impl->createDocument(namespaceURIX,
				     qualNameX,
				     docType));

    return mDocument;
}


// -----------------------------------------------------------------------
// create a new document by parsing an xml file, if specified, the
// root element must be of the specified type
// -----------------------------------------------------------------------
DOMDocument* XMLFile::parse(const char* fileName,
			    const char* rootType)
{
    DOMDocument*	document = NULL;

    try 
    {
	mParser = GetBuilder();

	mParser->resetDocumentPool();

	std::string	file(FullPathToFile(fileName));

	SetDocument(document = mParser->parseURI(file.c_str()));

	if(NULL == document)
	{
	    if(mError == "")
	    {
		mError = file;
		mError += ": unknown error";
	    }
	}
	else  if(rootType)
	{
	    XMLTranscode	name(rootType);

	    DOMNode*	root = mDocument->getDocumentElement();
	    if(NULL == root)
	    {
		mError = fileName;
		mError += ": no root element";
		document = NULL;
	    }
	    else if(0 != XMLString::compareString(root->getNodeName(),
						  name))
	    {
		mError = fileName;
		mError += ": must have doctype ";
		mError += rootType;
		document = NULL;
	    }
	}
    }
    catch (const XMLException& toCatch) 
    {
	XMLTranscode message(toCatch.getMessage());
	mError = fileName;
	mError += ": ";
	mError += message;
    }
    catch (const DOMException& toCatch) 
    {
	XMLTranscode message(toCatch.msg);
	mError = fileName;
	mError += ": ";
	mError += message;
    }
    catch (const SAXException& toCatch)
    {
	XMLTranscode message(toCatch.getMessage());
	mError = fileName;
	mError += ": ";
	mError += message;
    }
    catch (...) 
    {
	mError = fileName;
	mError += ": unexpected exception";
    }

    return document;
}


// -----------------------------------------------------------------------
// write the contained document to an xml file
// -----------------------------------------------------------------------
bool XMLFile::write(const char* fileName)
{
    DOMWriter*		writer = NULL;
    XMLFormatTarget*	target = NULL;
    bool		success = false;

    try 
    {
	writer = MakeDOMWriter();

	if(fileName)
	{
	    std::string	file(FullPathToFile(fileName));

	    target = new LocalFileFormatTarget(file.c_str());
	}
	else
	    target = new StdOutFormatTarget();

	if(!writer->writeNode(target, *mDocument) && mError == "")
	{
	    mError = fileName;
	    mError += ": unknown error";
	}
	else
	    success = true;
    }
    catch (const XMLException& toCatch) 
    {
	XMLTranscode message(toCatch.getMessage());
	mError = fileName;
	mError += ": ";
	mError += message;
    }
    catch (const DOMException& toCatch) 
    {
	XMLTranscode message(toCatch.msg);
	mError = fileName;
	mError += ": ";
	mError += message;
    }
    catch (const SAXException& toCatch)
    {
	XMLTranscode message(toCatch.getMessage());
	mError = fileName;
	mError += ": ";
	mError += message;
    }
    catch (...) 
    {
	mError = fileName;
	mError += ": unexpected exception";
    }

    if(writer)
	writer->release();

    if(target)
	delete target;

    return success;
}


// -----------------------------------------------------------------------
//  DOMWriterFilter interface
// -----------------------------------------------------------------------
short XMLFile::acceptNode(const DOMNode* node) const
{
    return DOMNodeFilter::FILTER_ACCEPT;
}


// -----------------------------------------------------------------------
//  Implementation of the DOMErrorHandler interface
// -----------------------------------------------------------------------
bool XMLFile::handleError(const DOMError& domError)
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

    if(mError == "")
	mError = mesg;

    return domError.getSeverity() == DOMError::DOM_SEVERITY_WARNING;
}


// -----------------------------------------------------------------------
// Utility Functions
// -----------------------------------------------------------------------
DOMImplementation* XMLFile::GetImplementation(void)
{
    static XMLCh	gLS[] = { chLatin_L, chLatin_S, chNull };

    return dynamic_cast<DOMImplementation*>(
	DOMImplementationRegistry::getDOMImplementation(gLS)
	);
}

DOMBuilder* XMLFile::MakeDOMBuilder(void)
{
    DOMImplementation*	impl = GetImplementation();
    DOMBuilder*		parser;

    parser = impl->createDOMBuilder(DOMImplementationLS::MODE_SYNCHRONOUS, 0);

    parser->setErrorHandler(this);

    parser->setFeature(XMLUni::fgDOMNamespaces, false);
    parser->setFeature(XMLUni::fgXercesSchema, false);
    parser->setFeature(XMLUni::fgXercesSchemaFullChecking, false);

    parser->setFeature(XMLUni::fgDOMValidateIfSchema, true);

    parser->setFeature(XMLUni::fgDOMDatatypeNormalization, true);

    return parser;
}

DOMWriter* XMLFile::MakeDOMWriter(void)
{
    DOMImplementation*	impl = GetImplementation();
    DOMWriter*		writer = impl->createDOMWriter();

    writer->setErrorHandler(this);
    writer->setFilter(this);

    writer->setFeature(XMLUni::fgDOMWRTDiscardDefaultContent, true);
    writer->setFeature(XMLUni::fgDOMWRTFormatPrettyPrint, true);

    return writer;
}

std::string XMLFile::FullPathToFile(const char* fileName)
{
    std::string	file(fileName);

    if(file[0] != '/')
    {
	char	buf[512];
	getcwd(buf, sizeof(buf));
	    
	file.replace(0, 0, "/");
	file.replace(0, 0, buf);
    }

    return file;
}

void XMLFile::SetDocument(DOMDocument* document)
{
    if(NULL != mDocument)
	mDocument->release();

    mDocument = document;
}
