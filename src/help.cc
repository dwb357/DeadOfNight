#include "help.h"
#include "parse.h"
#include "structs.h"
#include "utility.h"
#include "system.h"
#include <string>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>

#include "XMLFile.h"
#include "XMLTranscode.h"

/*
template < typename T > inline
    bool setFromAttribute(T & field, DOMElement * node, const char *attr);
bool setFromAttribute(sstring_t & field, DOMElement * node,
		      const char *attr);
*/

template < typename T > inline
    bool setFromAttribute(T & field, DOMElement * node, const char *attr)
{
    XMLTranscode attrX(attr);

    if (!node->hasAttribute(attrX))
	return false;

    field = XMLString::parseInt(node->getAttribute(attrX));

    return true;
}

void help_data::addSeealso(sstring_t sa)
{
    sas.push_back(sa);;
}

void help_data::addDescription(sstring_t desc, int mintrust)
{
    descs.push_back(trustDesc(desc, mintrust));
}

void help_data::addKeyword(sstring_t keyword)
{
    kwords.push_back(keyword);
}

trustDesc help_data::getTrustDesc(int d)
{
    return descs[d];
}

int help_data::descCount()
{
    return descs.size();
}

sstring_t help_data::getSeealso(int sal)
{
    return sas[sal];
}

int help_data::keywordCount()
{
    return kwords.size();
}

sstring_t help_data::getKeyword(int kw)
{
    return kwords[kw];
}



static vector < help_data *, collectable > hTable;
typedef vector < help_data *, collectable >::iterator hTableIterator;
static sstring_t hTableMaster;

//hashtable
static parse_table *helpParseTable;

void help_data::AddHelp(help_data * hd)
{
    //add it to vector
    hTable.push_back(hd);
    //for each keyword, add it to hash
    for (int i = 0; i < hd->keywordCount(); i++) {
	AddParseEntry(helpParseTable, hd->getKeyword(i), (void *) hd);
    }
}

#define HELP_XML_FILE "help_table.xml"
int help_hash(char data)
{
    if (data == 0)
	return 42;
    switch (data) {
    case 0:
	return 42;
    case '\'':
	return 36;
    case '@':
	return 37;
    case ' ':
	return 38;
    case ':':
	return 39;
    case '*':
	return 40;
    default:
	if (islower(data))
	    return data - 'a';
	else if (isdigit(data))
	    return data - '0' + 26;
	return 41;
    }
}

help_data::help_data(void)
{
}

void help_data::InitHelp(void)
{
    Kill();

    helpParseTable = MakeParseTable(help_hash(0), help_hash);

    XMLParser parser;
    DOMDocument *doc = parser.parse(HELP_XML_FILE, "helptable");

    if (NULL == doc) {
	print_log("InitHelp::%s", parser.GetError().c_str());
    }
    // get the root element (guildlist)
    DOMElement *list = doc->getDocumentElement();

    // process root element attributes (helpMaster)
    DOMNamedNodeMap *attribs = list->getAttributes();

    // for each attribute of helptable, do get & set it
    for (unsigned int i = 0; i < attribs->getLength(); ++i) {
	DOMNode *attr = attribs->item(i);
	XMLTranscode name(attr->getNodeName());
	XMLTranscode value(attr->getNodeValue());

	if (0 == XMLString::compareString(name, "helpmaster")) {
	    hTableMaster = value.c_str();
	} else {
	    print_log("%s: helptable: illegal attribute: %s",
		      HELP_XML_FILE, name.c_str());
	}
    }

    print_log("InitHelp::Processing helpentry tags.");
    // process each <helpentry> tag
    string::size_type index;
    XMLTranscode tag("helpentry");
    DOMNodeList *hEntrys = list->getElementsByTagName(tag.xml_str());
    print_log("InitHelp::enter for loop");
    for (unsigned int i = 0; i < hEntrys->getLength(); ++i) {
	DOMNode *element = hEntrys->item(i);
	help_data *help_entry = new help_data();

	XMLTranscode tag("keyword");
	DOMNodeList *kwd =
	    ((DOMElement *) element)->getElementsByTagName(tag.xml_str());
	print_log("InitHelp::got keyword elements by tag from sublist");
	print_log("kwd->getLength()::%d", kwd->getLength());
	for (unsigned int i = 0; i < kwd->getLength(); ++i) {
	    DOMNode *element = kwd->item(i);
	    sstring_t keyword = "";
	    if (element->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) element;
		keyword += XMLTranscode(text->getNodeValue());
		for (index = 0;
		     string::npos != (index = keyword.find('\n', index));
		     ++index)
		    keyword.replace(index, 1, "\n\r");
		help_entry->addKeyword(keyword);
	    }
	}

	XMLTranscode hd_tag("helpdesc");
	DOMNodeList *hdl =
	    ((DOMElement *) element)->getElementsByTagName(hd_tag.
							   xml_str());
	for (unsigned int i = 0; i < hdl->getLength(); ++i) {
	    int t;
	    DOMNode *element = hdl->item(i);
	    // get mintrust for this description
	    if (!setFromAttribute(t, (DOMElement *) element, "minTrust"))
		t = 0;
	    sstring_t desc = "";
	    if (element->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) element;
		desc += XMLTranscode(text->getNodeValue());
		for (index = 0;
		     string::npos != (index = desc.find('\n', index));
		     ++index)
		    desc.replace(index, 1, "\n\r");
		help_entry->addDescription(desc, t);
	    }
	}

	XMLTranscode sa_tag("seealso");
	DOMNodeList *sa_l =
	    ((DOMElement *) element)->getElementsByTagName(sa_tag.
							   xml_str());
	for (unsigned int i = 0; i < sa_l->getLength(); ++i) {
	    DOMNode *element = sa_l->item(i);
	    sstring_t salso = "";
	    if (element->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) element;
		salso += XMLTranscode(text->getNodeValue());
		for (index = 0;
		     string::npos != (index = salso.find('\n', index));
		     ++index)
		    salso.replace(index, 1, "\n\r");
		help_entry->addSeealso(salso);
	    }
	}
	print_log("InitHelp::About to AddHelp(helpentry)");
	help_data::AddHelp(help_entry);
    }
}


help_data::help_data(DOMNode * node)
{

    print_log("new help_data(DOMNode)");
    /*
       for (DOMNode * child = node->getFirstChild();
       NULL != child; child = child->getNextSibling()) {
       int t=0;

       if (child->getNodeType() != DOMNode::ELEMENT_NODE) {
       print_log("child nodetype isn't ELEMENT_NODE");
       continue;
       }
       XMLTranscode type(child->getNodeName());
       print_log("new help_data::child type:%s",type);
       if (!strcmp(type, "keyword")) {
       sstring_t kwds(child->getNodeValue());
       addKeyword(kwds);
       } else if (!strcmp(type, "seealso")) {
       sstring_t seeals(child->getNodeValue());
       addSeealso(seeals);
       } else if (!strcmp(type, "helpdesc")) {
       if (!setFromAttribute(t, (DOMElement *) child, "minTrust"))
       t = 0;
       sstring_t body(child->getNodeValue());
       addDescription(body, t);
       }
       }


       // get the root element (guildlist)
       DOMElement*         list = doc->getDocumentElement();

       XMLTranscode     tag("keyword");
       DOMNodeList*     kwd = list->getElementsByTagName(tag.xml_str());
       for(unsigned int i = 0 ; i < kwd->getLength() ; ++i)
       {
       DOMNode* element = kwd->item(i);
       sstring_t keyword=(element->getNodeValue());

       addKeyword(keyword);
       }

       XMLTranscode     hd_tag("helpdesc");
       DOMNodeList*     hdl = list->getElementsByTagName(hd_tag.xml_str());
       for(unsigned int i = 0 ; i < hdl->getLength() ; ++i)
       {
       int t;
       DOMNode* element = hdl->item(i);
       // get mintrust for this description
       if( !setFromAttribute(t,(DOMElement*)element,"minTrust") )
       t=0;
       sstring_t desc=(element->getNodeValue());
       addDescription( desc, t );
       }

       XMLTranscode     sa_tag("seealso");
       DOMNodeList*     sa_l = list->getElementsByTagName(sa_tag.xml_str());
       for(unsigned int i = 0 ; i < sa_l->getLength() ; ++i)
       {
       DOMNode* element = sa_l->item(i);
       sstring_t keyword=(element->getNodeValue());

       addSeealso(keyword);
       } */
}

void help_data::Kill(void)
{
    hTableIterator i;

    while ((i = hTable.begin()) != hTable.end())
	delete *i;
}

/*
template < typename T > inline
    bool setFromAttribute(T & field, DOMElement * node, const char *attr)
{
    XMLTranscode attrX(attr);

    if (!node->hasAttribute(attrX))
	return false;

    field = XMLString::parseInt(node->getAttribute(attrX));

    return true;
}


bool setFromAttribute(sstring_t & field, DOMElement * node,
		      const char *attr)
{
    XMLTranscode attrX(attr);

    if (!node->hasAttribute(attrX))
	return false;

    field = node->getAttribute(attrX);

    return true;
}
*/
