#ifndef __XMLUtils__
#define __XMLUtils__

#include "sstring.h"
#include "XMLTranscode.h"

#include <xercesc/util/XMLString.hpp>
#include <xercesc/dom/DOMElement.hpp>
#include <xercesc/dom/DOMAttr.hpp>
#include <xercesc/dom/DOMDocument.hpp>
#include <xercesc/dom/DOMNode.hpp>
#include <iostream>

class sstring_t;

template <typename T> inline
bool setFromAttribute(T& field, const DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = XMLString::parseInt(node->getAttribute(attrX));

    return true;
}

bool setFromAttribute(sstring_t& field, const DOMElement* node, const char* attr);
bool setFromAttribute(udword& field, const DOMElement* node, const char* attr);
bool setFromAttribute(dword& field, const DOMElement* node, const char* attr);
bool setFromAttribute(uqword& field, const DOMElement* node, const char* attr);
bool setFromAttribute(qword& field, const DOMElement* node, const char* attr);

template <typename T> inline
DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      T value)
{
    char		valStr[32];
    snprintf(valStr, sizeof(valStr), "%d", value);

    return setAttribute(document, element, name, valStr);
}

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      const sstring_t& value);
DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      char* value);
DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      const char* value);
DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      dword value);
DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      udword value);
DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      qword value);
DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      uqword value);

DOMElement* addTextElement(DOMDocument* document,
			   DOMElement* element,
			   const char* name,
			   const sstring_t& value);

int getIntAttribute(const DOMElement* node, const char* attr, int defValue);

void setFromElement(sstring_t& str, const DOMElement* node);

DOMNode* getNamedChild(DOMNode* node, const char* name);

void XMLDump(const DOMNode* node,
	     int indent = 0,
	     bool recurse = true,
	     ostream& str = std::cerr);

#endif
