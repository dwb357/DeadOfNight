#include "XMLUtils.h"

#include "system.h"
#include "sstring.h"

#include <stdio.h>
#include <xercesc/dom/DOM.hpp>
#include <string>

static XMLTranscode	gLF("\n");

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      const char* value)
{
    XMLTranscode	xName(name);
    DOMAttr*		attr = document->createAttribute(xName);

    XMLTranscode	xValue(value);
    attr->setValue(xValue);

    element->setAttributeNode(attr);

    return attr;
}

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      int value)
{
    char		valStr[32];
    snprintf(valStr, sizeof(valStr), "%d", value);

    return setAttribute(document, element, name, valStr);
}

void addTextElement(DOMDocument* document,
		    DOMElement* element,
		    const char* name,
		    const sstring_t& value)
{
    sstring_t			str(value);
    sstring_t::size_type	index;

    while(sstring_t::npos != (index = str.find('\r')))
	str.replace(index, 1, "");

    DOMElement*	node = document->createElement(XMLTranscode(name));
    DOMText*	text = document->createTextNode(XMLTranscode(str.c_str()));

    node->appendChild(text);
    element->appendChild(node);
    element->appendChild(document->createTextNode(gLF));
}

bool setFromAttribute(sstring_t& field, DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = node->getAttribute(attrX);

    return true;
}

int getIntAttribute(DOMElement* node, const char* attr, int defValue)
{
    const XMLCh*	val = node->getAttribute(XMLTranscode(attr));
    if(NULL == val)
	return defValue;

    return XMLString::parseInt(val);
}

void XMLDump(const DOMNode* node, int indent, bool recurse, ostream& str)
{
    XMLTranscode	name(node->getNodeName());
    XMLTranscode	value(node->getNodeValue());
    const char* types[] = {
	"BADTYPE",
	"ELEMENT",
	"ATTRIBUTE",
	"TEXT",
	"CDATA",
	"ENTITY REF",
	"ENTITY",
	"PROC INST",
	"COMMENT",
	"DOCUMENT",
	"DOCTYPE",
	"DOCFRAG",
	"NOTATION"
    };

    for(int i = 0 ; i < indent ; ++i)
	str << ' ';

    str << "name='"
	      << name
	      << "' type="
	      << types[node->getNodeType()];

    switch(node->getNodeType())
    {
    case DOMNode::DOCUMENT_TYPE_NODE:
	{
	    DOMDocumentType* dt = (DOMDocumentType*)(node);

	    if(dt->getPublicId())
	    {
		str << " pub='"
			  << XMLTranscode(dt->getPublicId())
			  << "'";
	    }
	    else
		str << " pub=NULL";

	    if(dt->getSystemId())
		str << " sys='"
			  << XMLTranscode(dt->getSystemId())
			  << "'";
	    else
		str << " sys=NULL";
	    break;
	}
    }

    str << std::endl;

    if(recurse)
	for(node = node->getFirstChild() ;
	    node ;
	    node = node->getNextSibling())
	    XMLDump(node, indent + 2, true);
}

