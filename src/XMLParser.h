#ifndef __XMLParser__
#define __XMLParser__

#include <string>

#include <xercesc/dom/DOM.hpp>

class XMLParser : DOMErrorHandler
{
public:
			XMLParser(void);
			~XMLParser(void);

    DOMDocument*	parse(const char* fileName,
			      const char* rootType = NULL);

    bool		SawError(void) const { return error != ""; }

    const std::string&	GetError(void) const { return error; }

    // -----------------------------------------------------------------------
    //  Implementation of the DOM ErrorHandler interface
    // -----------------------------------------------------------------------
    bool handleError(const DOMError& domError);
    void resetErrors();

private:
    DOMBuilder*		parser;
    std::string		error;
};

#endif
