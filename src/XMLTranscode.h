#ifndef __XMLTranscode__
#define __XMLTranscode__

#include <xercesc/util/XMLString.hpp>
#include <string>

#ifdef XERCES_HAS_CPP_NAMESPACE
using namespace xercesc;
#endif

class XMLTranscode
{
public:
    XMLTranscode(const XMLCh* chars)
    {
	xmlstr = chars ? XMLString::replicate(chars) : 0;
	cstr = 0;
    }
    XMLTranscode(const char* chars)
    {
	xmlstr = 0;
	cstr = chars ? XMLString::replicate(chars) : 0;
    }
    XMLTranscode(const std::string& chars)
    {
	xmlstr = 0;
	cstr = chars.size() ? XMLString::replicate(chars.c_str()) : 0;
    }
    ~XMLTranscode(void)
    {
	if(0 != cstr)	delete[] cstr;
	if(0 != xmlstr)	delete[] xmlstr;
    }

    const char* c_str(void) const
    {
	if(0 == cstr && 0 != xmlstr)
	    cstr = XMLString::transcode(xmlstr);
	return cstr;
    }
    operator const char*(void) const { return c_str(); }

    const XMLCh* xml_str(void) const
    {
	if(0 == xmlstr && 0 != cstr)
	    xmlstr = XMLString::transcode(cstr);
	return xmlstr;
    }
    operator const XMLCh*(void) const { return xml_str(); }

private:
    mutable char*	cstr;
    mutable XMLCh*	xmlstr;
};

#endif
