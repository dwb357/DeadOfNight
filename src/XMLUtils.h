#ifndef __XMLUtils__
#define __XMLUtils__

#include "sstring.h"
#include "XMLTranscode.h"

#include <xercesc/util/XMLString.hpp>
#include <iostream>

class DOMAttr;
class DOMElement;
class DOMDocument;
class DOMNode;
class sstring_t;

template <typename T> inline
bool setFromAttribute(T& field, DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = XMLString::parseInt(node->getAttribute(attrX));

    return true;
}

bool setFromAttribute(sstring_t& field, DOMElement* node, const char* attr);

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      const char* value);

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      int value);

inline DOMAttr* setAttribute(DOMDocument* document,
			     DOMElement* element,
			     const char* name,
			     const sstring_t& value)
{
    return setAttribute(document, element, name, value.c_str());
}

DOMElement* addTextElement(DOMDocument* document,
			   DOMElement* element,
			   const char* name,
			   const sstring_t& value);

int getIntAttribute(DOMElement* node, const char* attr, int defValue);

void setFromElement(sstring_t& str, DOMElement* node);

DOMNode* getNamedChild(DOMNode* node, const char* name);

void XMLDump(const DOMNode* node,
	     int indent = 0,
	     bool recurse = true,
	     ostream& str = std::cerr);

#endif
