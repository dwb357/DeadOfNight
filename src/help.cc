#include "help.h"
#include "parse.h"
#include "structs.h"
#include "utility.h"

template <typename T> inline
bool setFromAttribute(T& field, DOMElement* node, const char* attr);
bool setFromAttribute(sstring_t& field, DOMElement* node, const char* attr);

/* Get class shit out of the way */
  void help_data::addSeealso(sstring_t sa) {
    sas.push_back(sa);;
  }

  void help_data::addDescription(sstring_t desc, int mintrust ) {
    descs.push_back(trustDesc(desc,mintrust));
  }

  void help_data::addKeyword(sstring_t keyword) {
    kwords.push_back(keyword);
  }

  trustDesc help_data::getTrustDesc(int d) {
    return descs[d];
  }

  int help_data::descCount() {
    return descs.size();
  }

  sstring_t help_data::getSeealso(int sal) {
    return sas[sal];
  }

  int help_data::keywordCount() {
    return kwords.size();
  }

  sstring_t help_data::getKeyword(int kw) {
    return kwords[kw];
  }



static vector<help_data*, collectable> hTable;
typedef vector<help_data*, collectable>::iterator hTableIterator;
static sstring_t hTableMaster;

parse_table* helpParseTable;

void help_data::AddHelp(help_data* hd) {
  //add it to vector
  hTable.push_back(hd);
  //for each keyword, add it to hash
  for( int i=0 ; i < hd->keywordCount() ; i++ ) {
    AddParseEntry(helpParseTable, hd->getKeyword(i), (void*)hd);
  }
}

#define HELP_XML_FILE "helptable.xml"

void help_data::InitHelp(void) {
  Kill();

  XMLParser parser;
  DOMDocument* doc=parser.parse(HELP_XML_FILE,"helptable");

  if(NULL==doc) {
    print_log("InitHelp::%s",parser.GetError().c_str());
  }
  // get the root element (guildlist)
  DOMElement*		list = doc->getDocumentElement();
  // process root element attributes (helpMaster)
  DOMNamedNodeMap*	attribs = list->getAttributes();

  // for each attribute of helptable, do get & set it
  for(unsigned int i = 0 ; i < attribs->getLength() ; ++i) {
    DOMNode*	attr = attribs->item(i);
    XMLTranscode	name(attr->getNodeName());
    XMLTranscode	value(attr->getNodeValue());
    
    if(0 == XMLString::compareString(name, "helpmaster"))
      hTableMaster = value.c_str();
    else
      {
	print_log("%s: helptable: illegal attribute: %s",
		  HELP_XML_FILE,
		  name.c_str());
      }
  }
  
  // process each <helpentry> tag
  XMLTranscode	tag("helpentry");
  DOMNodeList*	hEntrys = list->getElementsByTagName(tag.xml_str());
  for(unsigned int i = 0 ; i < hEntrys->getLength() ; ++i)
    {
      DOMNode*	element = hEntrys->item(i);
      help_data* helpentry = new help_data(element);
      
      help_data::AddHelp(helpentry);
    }
}

help_data::help_data(DOMNode* node) {
  // get all the keywords
  XMLTranscode	tag("keyword");
  DOMNodeList*	kwd = list->getElementsByTagName(tag.xml_str());
  for(unsigned int i = 0 ; i < kwd->getLength() ; ++i)
    {
      DOMNode*	element = kwd->item(i);
      sstring_t keyword=(element->getNodeValue());

      addKeyword(keyword);
    }

  // get all the descriptions, with trust if applicable
  XMLTranscode	hd_tag("helpdesc");
  DOMNodeList*	hdl = list->getElementsByTagName(hd_tag.xml_str());
  for(unsigned int i = 0 ; i < hdl->getLength() ; ++i)
    {
      int t;
      DOMNode*	element = hdl->item(i);
      // get mintrust for this description
      if( !setFromAttribute(t,element,"minTrust") )
	t=0;
      sstring_t desc=(element->getNodeValue());
      addDescription( desc, t );
    }

  // get all seealso
  XMLTranscode	sa_tag("seealso");
  DOMNodeList*	sa_l = list->getElementsByTagName(sa_tag.xml_str());
  for(unsigned int i = 0 ; i < sa_l->getLength() ; ++i)
    {
      DOMNode*	element = sa_l->item(i);
      sstring_t keyword=("%s",element->getNodeValue());
      
      addSeealso(keyword);
    }
}

void help_data::Kill(void) 
{
    hTableIterator i;

    while((i = hTable.begin()) != hTable.end())
        delete *i;
}

template <typename T> inline
bool setFromAttribute(T& field, DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = XMLString::parseInt(node->getAttribute(attrX));

    return true;
}


bool setFromAttribute(sstring_t& field, DOMElement* node, const char* attr)
{
    XMLTranscode	attrX(attr);

    if(!node->hasAttribute(attrX))
	return false;

    field = node->getAttribute(attrX);

    return true;
}

