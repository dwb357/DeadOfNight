#include <xercesc/dom/DOM.hpp>
#include "XMLDump.h"
#include "XMLTranscode.h"
#include <iostream>

void XMLDump(const DOMNode* node, int indent, bool recurse)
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
	std::cerr << ' ';

    std::cerr << "name='"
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
		std::cerr << " pub='"
			  << XMLTranscode(dt->getPublicId())
			  << "'";
	    }
	    else
		std::cerr << " pub=NULL";

	    if(dt->getSystemId())
		std::cerr << " sys='"
			  << XMLTranscode(dt->getSystemId())
			  << "'";
	    else
		std::cerr << " sys=NULL";
	    break;
	}
    }

    std::cerr << std::endl;

    if(recurse)
	for(node = node->getFirstChild() ;
	    node ;
	    node = node->getNextSibling())
	    XMLDump(node, indent + 2, true);
}

