#include "XMLErrorHandler.h"
#include "XMLTranscode.h"

#include <xercesc/dom/DOM.hpp>

XMLErrorHandler::XMLErrorHandler(void)
{
}

XMLErrorHandler::~XMLErrorHandler(void)
{
}

// ---------------------------------------------------------------------------
//  MyHandlers: Overrides of the DOM ErrorHandler interface
// ---------------------------------------------------------------------------
bool XMLErrorHandler::handleError(const DOMError& domError)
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

void XMLErrorHandler::resetErrors()
{
    error = "";
}

