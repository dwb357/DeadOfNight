#ifndef __XMLTempString__
#define __XMLTempString__

#include <xercesc/util/XMLString.hpp>

class XMLTempString
{
public:
    XMLTempString(const XMLCh* chars) 
    {
	xmlstr = XMLString::replicate(chars);
	cstr = 0;
    }
    XMLTempString(const char* chars)
    {
	xmlstr = 0;
	cstr = XMLString::replicate(chars);
    }
    ~XMLTempString(void)
    {
	if(0 == cstr)	delete[] cstr;
	if(0 == xmlstr)	delete[] xmlstr;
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

#endif __XMLTempString__
