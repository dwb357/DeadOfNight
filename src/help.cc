#include "system.h"
#include "structs.h"
#include "config.h"
#include "help.h"
#include "parse.h"
#include "util_mem.h"
#include "utility.h"

#include <string>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>

#include <xercesc/dom/DOM.hpp>
#include "XMLFile.h"
#include "XMLTranscode.h"
#include "XMLUtils.h"

const char* help_element_types[] = {
    "keyword",
    "syntax",
    "level",
    "mana",
    "move",
    "race",
    "type",
    "duration",
    "damage",
    "helpdesc",
    "seealso",
    "\n"
};


void help_data::addSeealso(const sstring_t& sa)
{
    sas.push_back(sa);;
}

void help_data::addDescription(const sstring_t& desc, int mintrust)
{
    descs.push_back(trustDesc(desc, mintrust));
}

void help_data::addRace(const sstring_t& rac)
{
    races.push_back(rac);
}

void help_data::addKeyword(const sstring_t& keyword)
{
    kwords.push_back(keyword);
}

void help_data::addSyntax(const sstring_t& line, int mintrust)
{
    syntaxes.push_back(syntaxItem(line, mintrust));
}

void help_data::addLevel(int level, const sstring_t& clss )
{
// find which class clss corresponds to
// convert level into an int (or try to)
// minlevel[<index of clss>] = <int of level>
  int index=0;
  for( index=0 ; index < NCLASS ; index++ ) {
    if( strncmp(clss.c_str(),pc_class_types[index],strlen(pc_class_types[index])) == 0 ) {
      minLevel[index]=level;
    }
  }
}

void help_data::setDuration(const sstring_t& dur)
{
    duration = dur;
}

void help_data::setDamage(const sstring_t& dam)
{
    damage = dam;
}

void help_data::setMove(const sstring_t& mov)
{
    move = mov;
}

void help_data::setMana(const sstring_t& man)
{
    mana = man;
}

void help_data::setType(const sstring_t& typ)
{
    type = typ;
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
	return 43;
    switch (data) {
    case 0:
	return 43;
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
    case '^':
	return 41;
    default:
	if (islower(data))
	    return data - 'a';
	else if (isdigit(data))
	    return data - '0' + 26;
	else if (isupper(data))
	    return data - 'A';
	return 42;
    }
}

void help_data::InitHelp(void)
{
  Kill();

  helpParseTable = MakeParseTable(help_hash(0),help_hash);
  XMLFile parser;
  DOMDocument *doc = parser.parse(HELP_XML_FILE,"helptable");

  if( NULL == doc ) {
    print_log("InitHelp::%s", parser.GetError().c_str());
  }

  DOMElement *list = doc->getDocumentElement();
  DOMNamedNodeMap *attribs = list->getAttributes();
  for ( unsigned int i = 0 ; i < attribs->getLength() ; ++i ) {
    DOMNode *attr = attribs->item(i);
    XMLTranscode name(attr->getNodeName());
    XMLTranscode value(attr->getNodeValue());
    if( 0 == XMLString::compareString(name, "helpmaster")) {
      hTableMaster = value.c_str();
    } else {
      print_log("%s: helptable : illegal attribute: %s",
                HELP_XML_FILE, name.c_str());
    }
  }

/* 
 * we want to start at the top, and make our way down
 * we should be certain that the tree will look something like
 *  <helptable>
 *  |- <help_entry>
 *  |  |- <keyword/>					1..*
 *  |  |- <syntax minTrust=[0..9]/>			0..*
 *  |  |- <level class=[0..MAX_CLASS lev=[1..127]/>	0..MAX_CLASS
 *  |  |- <mana/>					0..*
 *  |  |- <move/>					0..*
 *  |  |- <race/>					0..*
 *  |  |- <type/>					0..1
 *  |  |- <duration/>					0..1
 *  |  |- <damage/>					0..1
 *  |  |- <helpdesc minTrust=[0..9]/>			1..*
 *  |  |- <seealso/>					0..*
 *  |  </help_entry>
 *  |- <help_entry>
 *  |  |- ...
 *  |  </helentry>
 *  |- ...
 *  </helptable>
 */

 // since we know helptable to be the root, we can be lazyish
  DOMNode *help_entryX = list->getFirstChild();
  help_entryX = help_entryX->getNextSibling();
  XMLTranscode tmp(help_entryX->getNodeName());
  print_log("InitHelp(%s,help_entry)",tmp.c_str());
  if( 0 == help_entryX ) {
    print_log("InitHelp()::Empty helptable...");
    return;
  }
  while(1) {
    help_data *help_entry = new help_data();
    help_data::ParseXMLhelp_entry(help_entryX, help_entry);
    AddHelp(help_entry);    
    help_entryX = help_entryX->getNextSibling();
    if( (help_entryX = help_entryX->getNextSibling()) == NULL ) {
      /* if there are no more siblings, it must be the end *couHACKgh* */
      return;
    }
  }
}

void help_data::ParseXMLhelp_entry( DOMNode* helpEntryNode, help_data* help_entry ) {
  sstring_t tmp_sstring_t = "";
/*
 * We get a 'help_entry' node here.  we want to go through each child, figure out
 * what it is, and add it to help_entry
 */
  DOMNode *entryChild = helpEntryNode->getFirstChild();
  if( 0 == entryChild ) {
    print_log("InitHelp()::Empty help_entry");
  }
  while(1) {
    // get name of node
    // determine which node type this corresponds to, for switch
    int elementType = 0;
    for( elementType = 0 ; elementType < MAX_ELEMENT_TYPE ; elementType++ ) {
      XMLTranscode name(entryChild->getNodeName());
      XMLTranscode value(entryChild->getNodeValue());
      tmp_sstring_t = name.c_str();
      if( 0 == XMLString::compareString(name,help_element_types[elementType]) ) {
        break;
      }
    }
    DOMNode *node = entryChild->getFirstChild();
    switch( elementType ) {
      case ELEMENT_KEYWORD:
      {
        sstring_t keyword = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText*    text = (DOMText*) node;
          keyword += XMLTranscode(text->getNodeValue());
          print_log("%s",keyword.c_str());
          for ( unsigned int index = 0;
                string::npos != (index = keyword.find('\n', index));
                ++index)
            keyword.replace(index, 1, "\n\r");
          help_entry->addKeyword(keyword);
        }
        break;
      }
      case ELEMENT_SYNTAX:
      {
        int t=0;
        sstring_t syntax = "";
        if (!setFromAttribute(t, (DOMElement *)node, "minTrust"))
         t = 0;
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText*    text = (DOMText*) node;
          syntax += XMLTranscode(text->getNodeValue());
          for (unsigned int index = 0;
             string::npos != (index = syntax.find('\n', index));
             ++index)
            syntax.replace(index, 1, "\n\r");
          help_entry->addSyntax(syntax, t);
        } 
        break;
      }
      case ELEMENT_LEVEL:
      {
        sstring_t clss = "";
        sstring_t levs = "";
        int lev = 0;
        if (!setFromAttribute(clss, (DOMElement *) node, "class"))
          clss += "ANY";
        if (!setFromAttribute(lev, (DOMElement*) node, "lev"))
          lev = -1;
        help_entry->addLevel(lev,clss);
        break;
      }
      case ELEMENT_MANA:
      {
        sstring_t mana = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText *text = (DOMText *) node;
          mana += XMLTranscode(text->getNodeValue());
          for( unsigned int index=0;
               string::npos != (index = mana.find('\n',index));
               ++index )
               mana.replace(index,1,"\n\r");
          help_entry->setMana(mana);
        }
        break;
      }
      case ELEMENT_MOVE:
      {
        sstring_t move = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText *text = (DOMText *) node;
          move += XMLTranscode(text->getNodeValue());
          for( unsigned int index=0;
             string::npos != (index = move.find('\n',index));
             ++index )
             move.replace(index,1,"\n\r");
          help_entry->setMove(move);
        }
        break;
      }
      case ELEMENT_RACE:
      {
        sstring_t race = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText*    text = (DOMText*) node;
          race += XMLTranscode(text->getNodeValue());
          for ( unsigned int index = 0;
                string::npos != (index = race.find('\n', index));
                ++index)
            race.replace(index, 1, "\n\r");
          help_entry->addRace(race);
        }
        break;
      }
      case ELEMENT_TYPE:
      {
        sstring_t typ = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText *text = (DOMText *) node;
          typ += XMLTranscode(text->getNodeValue());
          for( unsigned int index=0;
             string::npos != (index = typ.find('\n',index));
             ++index)
            typ.replace(index,1,"\n\r");
          help_entry->setType(typ);
        }
        break;
      }
      case ELEMENT_DURATION:
      {
        sstring_t duration = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText *text = (DOMText *) node;
          duration += XMLTranscode(text->getNodeValue());
          for( unsigned int index=0;
               string::npos != (index = duration.find('\n',index));
               duration.replace(index,1,"\n\r") );
            help_entry->setDuration(duration);
        }
        break;
      }
      case ELEMENT_DAMAGE:
      {
        sstring_t damage = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText *text = (DOMText *) node;
          damage += XMLTranscode(text->getNodeValue());
          for( unsigned int index=0;
               string::npos != (index = damage.find('\n',index));
               ++index )
            damage.replace(index,1,"\n\r");
          help_entry->setDamage(damage);
        }
        break;
      }
      case ELEMENT_HELPDESC:
      {
print_log("helpdesc");
        int t = 0;
        if (!setFromAttribute(t, (DOMElement *) node, "minTrust"))
          t = 0;
print_log("minTrust:%d",t);
        sstring_t desc = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText *text = (DOMText *) node;
          desc += XMLTranscode(text->getNodeValue());
          for (unsigned int index = 0;
               string::npos != (index = desc.find('\n', index));
               ++index)
            desc.replace(index, 1, "\n\r");
          help_entry->addDescription(desc, t);
        } 
        break;
      }
      case ELEMENT_SEEALSO:
      {
        sstring_t salso = "";
        if(node->getNodeType() == DOMNode::TEXT_NODE) {
          DOMText *text = (DOMText *) node;
          salso += XMLTranscode(text->getNodeValue());
          for ( unsigned int index = 0;
               string::npos != (index = salso.find('\n', index));
               ++index)
              salso.replace(index, 1, "\n\r");
          help_entry->addSeealso(salso);
        }
        break;
      }
      default:
	print_log("unknown type:%s",tmp_sstring_t.c_str());
	break;
    }
    if( NULL == (entryChild = entryChild->getNextSibling()) ) {
      /* if there are no more siblings, it must be the end of this help_entry */
      return;
    }
  }
}

void help_data::InitHelp2(void)
{
    int keywordCounter=0;
    Kill();

    helpParseTable = MakeParseTable(help_hash(0), help_hash);
    print_log("InitHelp()::parser.parse()");
    XMLFile parser;
    DOMDocument *doc = parser.parse(HELP_XML_FILE, "helptable");
    print_log("InitHelp()::parser.parse() complete");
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

    // process each <helpentry> tag
    string::size_type index;
    XMLTranscode tag("helpentry");
    DOMNodeList *hEntrys = list->getElementsByTagName(tag.xml_str());
    for (unsigned int index_hentry = 0; index_hentry < hEntrys->getLength(); ++index_hentry) {
	DOMNode *element = hEntrys->item(index_hentry);
	help_data *help_entry = new help_data();

	XMLTranscode key_tag("keyword");
	DOMNodeList *kwd =
	    ((DOMElement *) element)->getElementsByTagName(key_tag.xml_str());
	for (unsigned int i = 0; i < kwd->getLength(); ++i) {
	    DOMNode *element = kwd->item(i);
	    sstring_t keyword = "";
	    DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
	            DOMText*    text = (DOMText*) node;
	            keyword += XMLTranscode(text->getNodeValue());
	    }
	    for (index = 0;
	         string::npos != (index = keyword.find('\n', index));
	         ++index) {
	        keyword.replace(index, 1, "\n\r");
            }
            keywordCounter++;
            help_entry->addKeyword(keyword);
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
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		desc += XMLTranscode(text->getNodeValue());
		for (index = 0;
		     string::npos != (index = desc.find('\n', index));
		     ++index)
		    desc.replace(index, 1, "\n\r");
		help_entry->addDescription(desc, t);
	    }
	}

	XMLTranscode syn_tag("syntax");
	DOMNodeList *syn =
	    ((DOMElement *) element)->getElementsByTagName(syn_tag.
							   xml_str());
	for (unsigned int i = 0; i < syn->getLength(); ++i) {
	    int t;
	    DOMNode *element = syn->item(i);
	    // get mintrust for this description
	    if (!setFromAttribute(t, (DOMElement *) element, "minTrust"))
		t = 0;
	    sstring_t syntax = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
                    DOMText*    text = (DOMText*) node;
                    syntax += XMLTranscode(text->getNodeValue());
            }
	    for (index = 0;
	         string::npos != (index = syntax.find('\n', index));
	         ++index) {
	        syntax.replace(index, 1, "\n\r");
	    }
            help_entry->addSyntax(syntax, t);
	}

// read in level (which includes level, class(attribute))
// *** TO DO ***
// compare each keyword to spell list.. if no match, insert level
// if there is a match, overwrite with what the mud knows to be correct
	XMLTranscode lev_tag("level");
	DOMNodeList *lev_l =
	    ((DOMElement *) element)->getElementsByTagName(lev_tag.
							   xml_str());
	for (unsigned int i = 0; i < lev_l->getLength(); ++i ) {
	    DOMNode *element = lev_l->item(i);
	    sstring_t clss = "";
	    sstring_t levs = "";
	    int lev = -1;
	    if (!setFromAttribute(clss, (DOMElement *) element, "class"))
		clss += "ANY";
	    if (!setFromAttribute(lev, (DOMElement*) element, "lev"))
		lev = -1;
/* We don't really care about what the element contains as the important
   info is all in the attributes.
   But in case anyone ever -does- care, level is an attribute, and in the
   pcdata of the element */
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		levs += XMLTranscode(text->getNodeValue());
		for( index=0;
		     string::npos != (index = levs.find('\n', index));
		     index++ )
		    levs.replace(index,1,"\n\r");
	    }
	    help_entry->addLevel(lev,clss);
	}

	XMLTranscode ty_tag("type");
	DOMNodeList *ty_l =
	    ((DOMElement*) element)->getElementsByTagName(ty_tag.
							  xml_str());
	for( unsigned int i = 0 ; i < ty_l->getLength(); ++i ) {
	    DOMNode *element = ty_l->item(i);
	    sstring_t typ = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		typ += XMLTranscode(text->getNodeValue());
		for( index=0;
		     string::npos != (index = typ.find('\n',index));
		    typ.replace(index,1,"\n\r") );
		help_entry->setType(typ);
	    }
	}

	XMLTranscode sa_tag("seealso");
	DOMNodeList *sa_l =
	    ((DOMElement *) element)->getElementsByTagName(sa_tag.
							   xml_str());
	for (unsigned int i = 0; i < sa_l->getLength(); ++i) {
	    DOMNode *element = sa_l->item(i);
	    sstring_t salso = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		salso += XMLTranscode(text->getNodeValue());
		for (index = 0;
		     string::npos != (index = salso.find('\n', index));
		     ++index)
		    salso.replace(index, 1, "\n\r");
		help_entry->addSeealso(salso);
	    }
	}

	XMLTranscode mana_tag("mana");
	DOMNodeList *mana_l =
	    ((DOMElement*) element)->getElementsByTagName(mana_tag.
							  xml_str());
	for( unsigned int i = 0 ; i < mana_l->getLength(); ++i ) {
	    DOMNode *element = mana_l->item(i);
	    sstring_t mana = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		mana += XMLTranscode(text->getNodeValue());
		for( index=0;
		     string::npos != (index = mana.find('\n',index));
		    mana.replace(index,1,"\n\r") );
		help_entry->setMana(mana);
	    }
	}

	XMLTranscode move_tag("move");
	DOMNodeList *move_l =
	    ((DOMElement*) element)->getElementsByTagName(move_tag.
							  xml_str());
	for( unsigned int i = 0 ; i < move_l->getLength(); ++i ) {
	    DOMNode *element = move_l->item(i);
	    sstring_t move = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		move += XMLTranscode(text->getNodeValue());
		for( index=0;
		     string::npos != (index = move.find('\n',index));
		    move.replace(index,1,"\n\r") );
		help_entry->setMove(move);
	    }
	}

	XMLTranscode damage_tag("damage");
	DOMNodeList *damage_l =
	    ((DOMElement*) element)->getElementsByTagName(damage_tag.
							  xml_str());
	for( unsigned int i = 0 ; i < damage_l->getLength(); ++i ) {
	    DOMNode *element = damage_l->item(i);
	    sstring_t damage = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		damage += XMLTranscode(text->getNodeValue());
		for( index=0;
		     string::npos != (index = damage.find('\n',index));
		    damage.replace(index,1,"\n\r") );
		help_entry->setDamage(damage);
	    }
	}

	XMLTranscode duration_tag("duration");
	DOMNodeList *duration_l =
	    ((DOMElement*) element)->getElementsByTagName(duration_tag.
							  xml_str());
	for( unsigned int i = 0 ; i < duration_l->getLength(); ++i ) {
	    DOMNode *element = duration_l->item(i);
	    sstring_t duration = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
		DOMText *text = (DOMText *) node;
		duration += XMLTranscode(text->getNodeValue());
		for( index=0;
		     string::npos != (index = duration.find('\n',index));
		    duration.replace(index,1,"\n\r") );
		help_entry->setDuration(duration);
	    }
	}

        XMLTranscode race_tag("race");
        DOMNodeList *race_l =
            ((DOMElement *) element)->getElementsByTagName(race_tag.xml_str());
        for (unsigned int i = 0; i < race_l->getLength(); ++i) {
            DOMNode *element = race_l->item(i);
            sstring_t race = "";
            DOMNode* node = element->getFirstChild();
            if(node->getNodeType() == DOMNode::TEXT_NODE) {
                    DOMText*    text = (DOMText*) node;
                    race += XMLTranscode(text->getNodeValue());
            }
            for (index = 0;
                 string::npos != (index = race.find('\n', index));
                 ++index) {
                race.replace(index, 1, "\n\r");
            }
            help_entry->addRace(race);
        }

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
    // nuke each entry in the table
    for(hTableIterator i = hTable.begin() ; i != hTable.end() ; ++i)
	delete *i;

    // empty the table itself
    hTable.clear();

    // get rid of the hash tree
    // this should happen after Kill() in kill_help_table() or somesuch
    //KillParseTable(helpParseTable);
    helpParseTable = 0;
}
