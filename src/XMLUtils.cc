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
		      char* value)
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
		      const sstring_t& value)
{
    return setAttribute(document, element, name, value.c_str());
}

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      udword value)
{
    char		valStr[32];
    snprintf(valStr, sizeof(valStr), "%lu", value);

    return setAttribute(document, element, name, valStr);
}

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      dword value)
{
    char		valStr[32];
    snprintf(valStr, sizeof(valStr), "%ld", value);

    return setAttribute(document, element, name, valStr);
}

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      qword value)
{
    char		valStr[64];
    snprintf(valStr, sizeof(valStr), "%lld", value);

    return setAttribute(document, element, name, valStr);
}

DOMAttr* setAttribute(DOMDocument* document,
		      DOMElement* element,
		      const char* name,
		      uqword value)
{
    char		valStr[64];
    snprintf(valStr, sizeof(valStr), "%llu", value);

    return setAttribute(document, element, name, valStr);
}

DOMElement* addTextElement(DOMDocument* document,
			   DOMElement* element,
			   const char* name,
			   const sstring_t& value)
{
    sstring_t			str(value);
    sstring_t::size_type	index;

    while(sstring_t::npos != (index = str.find('\r')))
	str.replace(index, 1, "");

    XMLTranscode	nameX(name);
    DOMElement*		node = document->createElement(nameX);
    
    XMLTranscode	textX(str.c_str());
    DOMText*		text = document->createTextNode(textX);

    node->appendChild(text);
    element->appendChild(node);
    element->appendChild(document->createTextNode(gLF));

    return node;
}

bool setFromAttribute(sstring_t& field, const DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = node->getAttribute(attrX);

    return true;
}

bool setFromAttribute(dword& field, const DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    XMLTranscode	value(node->getAttribute(attrX));

    field = strtol(value, NULL, 10);

    return true;
}

bool setFromAttribute(udword& field, const DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    XMLTranscode	value(node->getAttribute(attrX));

    field = strtoul(value, NULL, 10);

    return true;
}

bool setFromAttribute(qword& field, const DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    XMLTranscode	value(node->getAttribute(attrX));

    field = strtoll(value, NULL, 10);

    return true;
}

bool setFromAttribute(uqword& field, const DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    XMLTranscode	value(node->getAttribute(attrX));

    field = strtoull(value, NULL, 10);

    return true;
}

int getIntAttribute(const DOMElement* node, const char* attr, int defValue)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return defValue;

    try
    {
	defValue = XMLString::parseInt(node->getAttribute(attrX));
    }
    catch(...)
    {
    }

    return defValue;
}

void XMLDump(const DOMNode* node, int indent, bool recurse, ostream& str)
{
    XMLTranscode	name(node->getNodeName());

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

    DOMNamedNodeMap*	atts = node->getAttributes();

    if(NULL != atts)
    {
	for(unsigned int i = 0 ; i < atts->getLength() ; ++i)
	{
	    DOMNode*	attr = atts->item(i);
	    XMLTranscode	name(attr->getNodeName());
	    XMLTranscode	value(attr->getNodeValue());

	    str << " " << name.c_str() << "='" << value.c_str() << "'";
	}
    }

    switch(node->getNodeType())
    {
    case DOMNode::DOCUMENT_TYPE_NODE:
	{
	    const DOMDocumentType* dt =
		dynamic_cast<const DOMDocumentType*>(node);

	    if(dt->getPublicId())
	    {
		XMLTranscode	pubID(dt->getPublicId());
		str << " pub='" << pubID << "'";
	    }
	    else
		str << " pub=NULL";

	    if(dt->getSystemId())
	    {
		XMLTranscode	sysID(dt->getSystemId());
		str << " sys='" << sysID << "'";
	    }
	    else
		str << " sys=NULL";
	    break;
	}

    case DOMNode::TEXT_NODE:
	{
	    XMLTranscode	value(node->getNodeValue());
	    str << " '" << value.c_str() << "'";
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

DOMNode* getNamedChild(DOMNode* node, const char* name)
{
    XMLTranscode	nameX(name);

    for(DOMNode* c = node->getFirstChild() ; c ; c = c->getNextSibling())
	if(0 == XMLString::compareString(nameX, c->getNodeName()))
	    return c;

    return NULL;
}

void setFromElement(sstring_t& str, const DOMElement* node)
{
    static XMLTranscode	gTextName("#text");

    str = "";

    if(node)
    {
	for(DOMNode* c = node->getFirstChild() ; c ; c = c->getNextSibling())
	{
	    if(DOMNode::TEXT_NODE == c->getNodeType())
	    {
		XMLTranscode	value(c->getNodeValue());
		str += value.c_str();
	    }
	}
    }
}

