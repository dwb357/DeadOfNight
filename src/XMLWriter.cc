#include "XMLWriter.h"
#include "XMLTranscode.h"
#include "XMLDump.h"

#include <xercesc/dom/DOM.hpp>
#include <xercesc/framework/LocalFileFormatTarget.hpp>
#include <xercesc/framework/StdOutFormatTarget.hpp>
#include <xercesc/sax/SAXException.hpp>
#include <xercesc/util/XMLUniDefs.hpp>
#include <unistd.h>
#include <iostream>

XMLWriter::XMLWriter(void)
{
    mDocument = 0;
    mOwnsDoc = true;
    mShow = DOMNodeFilter::SHOW_ALL;
}

XMLWriter::XMLWriter(DOMDocument* doc)
{
    mDocument = doc;
    mOwnsDoc = false;
    mShow = DOMNodeFilter::SHOW_ALL;
}

XMLWriter::~XMLWriter(void)
{
    if(0 != mDocument && mOwnsDoc)
	mDocument->release();
}

DOMDocument* XMLWriter::createDocument(const char* qualName,
				       const char* publicId,
				       const char* systemId,
				       const char* namespaceURI)
{
    // Instantiate the DOM parser.
    XMLTranscode	gLS("LS");
    DOMImplementation *impl =	dynamic_cast<DOMImplementation*>(
	 DOMImplementationRegistry::getDOMImplementation(gLS)
	 );

    DOMDocumentType*	docType = 0;

    if(publicId && systemId)
    {
	docType = impl->createDocumentType(XMLTranscode(qualName),
					   XMLTranscode(publicId),
					   XMLTranscode(systemId));
    }

    mDocument = impl->createDocument(XMLTranscode(namespaceURI),
				     XMLTranscode(qualName),
				     docType);

    return mDocument;
}

bool XMLWriter::write(const char* fileName)
{
    // Instantiate the DOM parser.
    XMLTranscode	gLS("LS");
    DOMImplementationLS *impl =	dynamic_cast<DOMImplementationLS*>(
	DOMImplementationRegistry::getDOMImplementation(gLS)
	);

    DOMWriter*		writer = impl->createDOMWriter();
    XMLFormatTarget*	target = 0;
	
    std::string	error;

    writer->setErrorHandler(this);
    writer->setFilter(this);

    writer->setFeature(XMLUni::fgDOMWRTDiscardDefaultContent, true);
    writer->setFeature(XMLUni::fgDOMWRTFormatPrettyPrint, true);

    try 
    {
	if(fileName)
	{
	    std::string	file(fileName);

	    if(file[0] != '/')
	    {
		char	buf[512];
		getcwd(buf, sizeof(buf));
	    
		file.replace(0, 0, "/");
		file.replace(0, 0, buf);
	    }

	    target = new LocalFileFormatTarget(file.c_str());
	}
	else
	    target = new StdOutFormatTarget();

	if(!writer->writeNode(target, *mDocument))
	{
	    error = fileName;
	    error += ": unknown error";
	}
    }
    catch (const XMLException& toCatch) 
    {
	XMLTranscode message(toCatch.getMessage());
	error = fileName;
	error += ": ";
	error += message;
    }
    catch (const DOMException& toCatch) 
    {
	XMLTranscode message(toCatch.msg);
	error = fileName;
	error += ": ";
	error += message;
    }
    catch (const SAXException& toCatch)
    {
	XMLTranscode message(toCatch.getMessage());
	error = fileName;
	error += ": ";
	error += message;
    }
    catch (...) 
    {
	error = fileName;
	error += ": unexpected exception";
    }

    if(writer)
	writer->release();

    if(target)
	delete target;

    if(SawError())
	return false;

    if(error != "")
    {
	SetError(error);
	return false;
    }

    return true;
}

short XMLWriter::acceptNode(const DOMNode* node) const
{
    return DOMNodeFilter::FILTER_ACCEPT;
}

