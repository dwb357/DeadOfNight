#include "system.h"
#include "structs.h"
#include "config.h"
#include "help.h"
#include "parse.h"
#include "util_mem.h"
#include "utility.h"
#include "act.h"
#include "comm.h"
#include "sblock.h"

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

int help_hash(char data)
{
    if (data == 0)
	return 0;
    switch (data) {
    case 0:
	return 0;
    case ' ':
	return 1;
    case '\'':
	return 37;
    case '@':
	return 38;
    case ':':
	return 39;
    case '*':
	return 40;
    case '^':
	return 41;
    default:
	if (islower(data))
	    return data - 'a' + 2;
	else if (isdigit(data))
	    return data - '0' + 26 + 2;
	else if (isupper(data))
	    return data - 'A' + 2;
	return 42;
    }
}

static vector < help_data *, collectable > hTable;
typedef vector < help_data *, collectable >::iterator hTableIterator;
static sstring_t hTableMaster;

//hashtable
//static parse_table *helpParseTable;

// hash_tree - range is 44 since help_hash can return 0-43
static hash_tree<helpMatch> helpHashTree(44, help_hash);

void help_data::AddHelp(help_data * hd)
{
    //add it to vector
    hTable.push_back(hd);
    //for each keyword, add it to hash
    for (int i = 0; i < hd->keywordCount(); i++) {
        
//	AddParseEntry(helpParseTable, hd->getKeyword(i), (void *) hd);
        helpHashTree.add(hd->getKeyword(i), helpMatch(hd->getKeyword(i), hd));
    }
}

#define HELP_XML_FILE "help_table.xml"

void help_data::RetrievePartials( vector <helpMatch*>& partials,
                                  parse_table* ptable) {
  int i;
  parse_entry* entry;

  if( !ptable )
    return;

  for(i=0,entry = ptable->entries ; i < ptable->range ; ++i, ++entry ) {
    if(entry->key) {
      help_data* hd = (help_data*)entry->data;
      sstring_t key = entry->key;
      helpMatch* hm = new helpMatch(key,hd);
      partials.push_back(hm);
      if( entry->next ) {
        RetrievePartials( partials, entry->next );
      }
    }
  }
}

void help_data::FindHelpEntry( const char* key,
                               help_data*& exact_match,
                               vector <helpMatch*>& part_mat ) {

  int match_exact = 0;
  int matched = 0;
  int hash;
  parse_entry* entry;
  parse_table* ptable = NULL;
  vector <helpMatch*> partial_matches;

/*
 * go through the parse table checking all the while if we have an exact 
 * match. if we have an exact match, point exact_match at it
 * Keep on checking to see what else might match it.. specifically
 * partial matches.. put all of these into partial_matches
 */

  while( ptable ) {
    hash = (ptable->hash)(key[matched]);
    /* out of range hash means somethins broke */
    if( (hash < 0 ) || (hash >= ptable->range))
      return;
    entry = &ptable->entries[hash];

    /* if this entry has no key, it can't possibly be a match */
    if( !entry->key )
      return;
    while( ( matched < entry->same_len) &&
           ( toupper(key[matched]) == toupper(entry->key[matched]))) {
      /* this is an exact match? */
      if( key[matched+1] == '\0' ) {
        exact_match = (help_data*) entry->data;
        match_exact = 1;
      }
      matched++;
    }

    /* Get partial matches.  All of them. */
    if( !key[matched] ) {
      RetrievePartials( part_mat, entry->next );
    }
    ptable = entry->next;
  }
}

void do_helpxml(COMMAND_ARGS) {
  char buf[MAX_STRING_LENGTH];
//  char arg[MAX_STRING_LENGTH];
  
//  bool exact_match = false;
//  unsigned int num_partial = 0;

  if( !ch->desc )
    return;

//  if ( helpParseTable == NULL ) {
//    send_to_char("The help table is currently unavailable.",ch);
//    return;
//  }

  for( ; isspace(*argument) ; argument ++ )
    ;

  if( !*argument )
    argument = "help";

/* not needed anymore
  unsigned int u;
  unsigned int arglen = strlen(argument);
  for( u = 0 ; u < arglen ; u++ )
    arg[u] = toupper(argument[u]);

  arg[u] = '\0';
*/

/*
  help_data* exact = NULL;
  vector <helpMatch*> partials;
*/
// this is evil - should use a static member function rather then 
// dereferencing a NULL pointer.
//  exact->FindHelpEntry( arg, exact , partials );

/*
  cases:
  0 matches exact == NULL && partials.size() == 0
  1 match  exact != NULL && partials.size() == 0
  1 match  exact == NULL && partials.size() == 1
  2+ matches exact == NULL && partials.size() > 1
  2+ matches exact != NULL && partials.size() >= 1
 */
#if 0
  exact_match = (exact != NULL);
  num_partial = partials.size();

  if( !exact_match ) {
    sprintf(buf,"There is no help available for: %s.\n\r",argument);
    send_to_char(buf, ch);
    return;
  }

  vector <helpMatch*> trusted;
  if( num_partial <= 0 ) {
    if( exact->minTrust() <= GET_TRUST(ch) ) {
      sstring_t arg_s = arg;
      helpMatch* hpm = new helpMatch(arg_s,exact);
      trusted.push_back(hpm);
    } else {
      sprintf(buf,"There is no help available for: %s.\n\r",argument);
      send_to_char(buf, ch);
      return;
    }
  } else if ( num_partial >= 1 ) {
    /* doesn't matter what exact is, it'll be in partials */
    /* unless exact is a subset of the keywords in partials.. */
    sstring_t arg_s = arg;
    helpMatch* hpm = new helpMatch(arg_s,exact);
    trusted.push_back(hpm);
    for( unsigned int pms = 0 ; pms < num_partial ; pms ++ ) {
      helpMatch* hm = partials[pms];
      help_data* helpentry = hm->getHelpData();
      if( helpentry->minTrust() > GET_TRUST(ch) )
        continue;
      unsigned int trusteds = trusted.size();
      bool trustedmatch = false;
      for( unsigned int tms = 0 ; tms < trusted.size() ; tms++ ) {
        helpMatch* hmt = trusted[tms];
        if( hmt->getHelpData() == helpentry )
          trustedmatch = true;
      }
      if( trustedmatch )
        continue;
      trusted.push_back(hm);
    }
  }

#endif

  // begin new code - this code doesnt leak a stack of memory like the old.

  vector<helpMatch> results;
  // returns true if the first entry is an exact match, but we dont care.
  helpHashTree.get_all(argument, results);

  vector<helpMatch*> trusted;
  for (unsigned int i = 0; i < results.size(); ++i)
  {
    helpMatch* hm = &(results[i]);
    help_data* helpentry = hm->getHelpData();
    if (helpentry->minTrust() > GET_TRUST(ch))
      continue;
    bool trustedmatch = false;
    for (unsigned int tms = 0; !trustedmatch && tms < trusted.size(); tms++)
    {
      helpMatch* hmt = trusted[tms];
      if (hmt->getHelpData() == helpentry)
        trustedmatch = true;
    }
    if( trustedmatch )
      continue;
    trusted.push_back(hm);    
  }

  // old code.

  help_data* help;
  helpMatch* helpm;
  if( trusted.size() <= 0 ) {
    sprintf(buf,"There is no help available for: %s.\n\r",argument);
    send_to_char(buf, ch);
    return;
  } else {
    helpm = trusted[0];
    help = helpm->getHelpData();
    string_block sb = help->display_help(ch);
    sprintf(buf,"There are %d other matching help files.\n\r",trusted.size()-1);
    sb.append(buf);
    for( unsigned int i = 1 ; i < trusted.size() ; i++ ) {
      helpMatch* helm = trusted[i];
      sstring_t keyw = helm->getKeyword();
      sb.append("\t");
      sb.append(keyw.c_str());
      sb.append("\n\r");
    }
    sb.page_string(ch);
  }
}

string_block help_data::display_help( char_data *ch ) {
  string_block sb;
  sstring_t line, curr;
  int counter=0;
/*
 * Keywords
 */
  line = sstring_t("");
  for( int i = 0 ; i < keywordCount() ; i++ ) {
// if current line + length of next keyword > 78, add this line, start new
    curr = getKeyword(i);
    if( ( line.size() + curr.size() + 2 ) < 79 ) {
      line += "\"";
      line += curr.c_str();
      line += "\" ";
    } else {
      line += "\n\r";
      sb.append(line.c_str());
      line = sstring_t("\""); 
      line += curr.c_str();
      line += "\" ";
    }
  }
  sb.append(line.c_str());
  sb.append("\n\r");

/*
 * Syntaxes
 */
  if( syntaxCount() > 0 )
    sb.append("Syntax:\t");

  for( counter = 0 ; counter < syntaxCount() ; counter++ ) {
    syntaxItem si = getSyntaxItem(counter);
    if( si.getMinTrust() <= GET_TRUST(ch) ) {
      if( counter != 0 )
        sb.append("\t\t");
      sb.append(si.getSyntax().c_str());
      sb.append("\n\r");
    }
  }

/*
 * Level
 */

/*
 * Race
 */
  for( counter = 0 ; counter < raceCount() ; counter++ ) {
    sb.append("Race:\t\t");
    sb.append(getRace(counter).c_str());
    sb.append("\n\r");
  }
/*
 * Mana Cost
 */
  if( strlen( getMana().c_str() ) != 0 ) {
    sb.append("Mana Cost:\t");
    sb.append(getMana().c_str() );
    sb.append("\n\r");
  }

/*
 * Move Cost
 */
  if( strlen( getMove().c_str() ) != 0 ) {
    sb.append("Move Cost:\t");
    sb.append(getMove().c_str() );
    sb.append("\n\r");
  }
/*
 * Damage
 */
  if( strlen( getDamage().c_str() ) != 0 ) {
    sb.append("Damage:\t");
    sb.append(getDamage().c_str() );
    sb.append("\n\r");
  }
/*
 * Duration
 */
  if( strlen( getDuration().c_str() ) != 0 ) {
    sb.append("Duration:\t");
    sb.append(getDuration().c_str() );
    sb.append("\n\r");
  }

/*
 * Trust based descriptions
 */
  for( counter = 0 ; counter < descCount() ; counter ++ ) {
    trustDesc td = getTrustDesc(counter);
    if( td.getMinTrust() <= GET_TRUST(ch) ) {
      sb.append( td.getDescription() );
      sb.append("\n\r");
    }
  }

/*
 * See Also
 */
  if( seeAlsoCount() > 0 )
    sb.append("\n\r<----------  See Also ---------->\n\r");

  for( counter = 0 ; counter < seeAlsoCount() ; counter++ ) {
    sb.append(getSeealso(counter));
    sb.append("\t");
  }
  sb.append("\n\r");

  return sb;
  sb.page_string(ch);
}

void help_data::InitHelp(void)
{
  Kill();

//  helpParseTable = MakeParseTable(help_hash(0),help_hash);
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
  for(DOMNode* help_entryX = list->getFirstChild() ;
      NULL != help_entryX ;
      help_entryX = help_entryX->getNextSibling()) {

    if( help_entryX->getNodeType() != DOMNode::ELEMENT_NODE )
      continue;

// only interested in helpentry .. anything else is invalid
    XMLTranscode nodeName(help_entryX->getNodeName());
    if( strcmp(nodeName,"helpentry") != 0 )
      continue;

    help_data *help_entry = new help_data();
    help_data::ParseXMLhelp_entry(help_entryX,help_entry);
    AddHelp(help_entry);
  }
}

void help_data::ParseXMLhelp_entry( DOMNode* helpEntryNode, help_data* help_entry ) {
  sstring_t tmp_sstring_t = "";
/*
 * We get a 'help_entry' node here.  we want to go through each child, figure out
 * what it is, and add it to help_entry
 */

  for(DOMNode* entryChild = helpEntryNode->getFirstChild() ;
      NULL != entryChild ;
      entryChild = entryChild->getNextSibling()) {

    if( entryChild->getNodeType() != DOMNode::ELEMENT_NODE )
      continue; 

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
          for ( unsigned int index = 0;
                string::npos != (index = keyword.find('\n', index));
                ++index)
            keyword.replace(index, 1,'\0');
          keyword += '\0';
          help_entry->addKeyword(keyword);
        }
        break;
      }
      case ELEMENT_SYNTAX:
      {
        int t=0;
        sstring_t syntax = "";
        if (!setFromAttribute(t, (DOMElement *)entryChild, "minTrust"))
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
        if (!setFromAttribute(clss, (DOMElement *) entryChild, "class"))
          clss += "ANY";
        if (!setFromAttribute(lev, (DOMElement*) entryChild, "lev"))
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
        int t = 0;
        if (!setFromAttribute(t, (DOMElement *) entryChild, "minTrust"))
          t = 0;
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
//    helpParseTable = 0;
}
