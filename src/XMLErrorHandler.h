#ifndef __XMLErrorHandler__
#define __XMLErrorHandler__

#include <string>
#include <xercesc/dom/DOMErrorHandler.hpp>

class XMLErrorHandler : public DOMErrorHandler
{
public:
    XMLErrorHandler(void);
    ~XMLErrorHandler(void);

    bool		SawError(void) const { return error != ""; }

    const std::string&	GetError(void) const { return error; }

    void		SetError(const std::string& str) { error = str; }

    // -----------------------------------------------------------------------
    //  Implementation of the DOM ErrorHandler interface
    // -----------------------------------------------------------------------
    bool handleError(const DOMError& domError);
    void resetErrors();

private:
    std::string		error;
};

#endif

