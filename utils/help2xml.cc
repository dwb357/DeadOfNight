#include <fstream>
#include <iostream>
#include <vector>

#include <xercesc/util/PlatformUtils.hpp>
#include <xercesc/dom/DOM.hpp>

#include "XMLFile.h"
#include "XMLTranscode.h"
#include "XMLDump.h"

#define SLIST_FILE      "slist"
#define OLD_HELP_FILE	"help_table"
#define NEW_HELP_FILE	"help_table.xml"
#define HELP_QUALNAME	"helptable"
#define HELP_PUBID	"-//dead.greenwing.com//Help Table 1.0//EN"
#define HELP_SYSID	"help.dtd"

XMLTranscode    gLevelElement("level");
XMLTranscode    gClssElement("clss");
XMLTranscode    gLvlElement("lvl");
XMLTranscode    gDamageElement("damage");
XMLTranscode    gDurationElement("duration");
XMLTranscode    gTypeElement("type");
XMLTranscode    gRaceElement("race");
XMLTranscode    gMoveElement("move");
XMLTranscode    gManaElement("mana");
XMLTranscode    gSyntaxElement("syntax");
XMLTranscode	gHelpTable("helptable");
XMLTranscode	gHelpElement("helpentry");
XMLTranscode	gKeywordElement("keyword");
XMLTranscode	gHelpMasterElement("helpmaster");
XMLTranscode	gDescElement("helpdesc");
XMLTranscode	gSeeAlsoElement("seealso");
XMLTranscode	gLF("\n");
XMLTranscode	gHelpMasterAttr("helpmaster");
XMLTranscode	gHelpMaster("sadis@dead.greenwing.com");

char* classes[] = { "mage","cleric","warrior","thief","paladin","druid","psionist","ranger","shifter","bard",0 };


class sListItem {
public:
  std::string type;
  int sId;
  std::string name;
  int classlvl[10];
  sListItem() {
    type[0]=name[0]=0;
    sId=0;
    for(int i=0;i<10;i++)
      classlvl[i]=0;
  }
};

std::vector<sListItem*> sList;

std::vector<sListItem*> readSList(FILE* fp) {
  int notdone=1;
  int i=0;
  sListItem* line;
  std::vector<sListItem*> sLI;
  sLI.clear();
  char tbuf[512];
  int a,b,c,d,e,f,g,h,x,y,z;
  char *buf1;
  char *buf2;
  buf1=(char*)malloc(3*sizeof(char*));
  buf2=(char*)malloc(30*sizeof(char*));

  while(notdone) {
    //    line=new sListItem();
    line=new sListItem();
    if(feof(fp))
      break;
  if(fgets(tbuf,sizeof(tbuf),fp)) {
      sscanf(tbuf,"%s%d%s%d%d%d%d%d%d%d%d%d%d",buf1,&a,buf2,&b,&c,&d,&e,&f,&g,&h,&x,&y,&z);
      line->type.assign(buf1);
      line->name.assign(buf2);
      line->sId=a;
      line->classlvl[0]=b;
      line->classlvl[1]=c;
      line->classlvl[2]=d;
      line->classlvl[3]=e;
      line->classlvl[4]=f;
      line->classlvl[5]=g;
      line->classlvl[6]=h;
      line->classlvl[7]=x;
      line->classlvl[8]=y;
      line->classlvl[9]=z;
      sLI.push_back(line);
      i++;
      continue;
    }
    notdone=0;
  }
  return sLI;
}


void eatSpace( const char* src, char* dest ) {
  unsigned int i = 0;
  int pos = 0;
  char sbuf[512];
  strcpy(sbuf,src);
  //eat trailing whitespace
  for(i=strlen(sbuf)-1;i>0;i--) {
    if( isspace(sbuf[i]) )
      sbuf[i]='\0';
    else
      break;
  }

  //eat leading whitespace
  for(i=0;i<strlen(sbuf);i++){
    if( !isspace(sbuf[i]) ) {
      pos=i;
      break;
    }
  }
  strcpy(dest,sbuf+pos);

}

void setAttribute(DOMDocument* document,
		  DOMElement* element,
		  const char* name,
		  const char* value) {
  XMLTranscode        xName(name);
  XMLTranscode        xValue(value);
  DOMAttr*            attr;
  
  attr = document->createAttribute(xName);
  attr->setValue(xValue);
  
  element->setAttributeNode(attr);
}

DOMElement*	AddTextElement(DOMDocument* document,
			       DOMNode* parent,
			       const XMLCh* elementType,
			       const char* elementText)
{
    DOMElement*	element = document->createElement(elementType);
    DOMText* text = document->createTextNode(XMLTranscode(elementText));

    element->appendChild(text);
    parent->appendChild(element);
    parent->appendChild(document->createTextNode(gLF));

    return element;
}

void SplitKeyWords(DOMElement* entry, 
		   char* buffer, 
		   DOMDocument* document)
{
    while(*buffer)
    {
	while(isspace(*buffer))
	    buffer++;

	const char*	key = buffer;

	if(*key == '"')
	{
	    key = ++buffer;
	    while(*buffer && *buffer != '"')
		buffer++;
	    if(*buffer)
		*buffer++ = 0;
	}
	else
	{
	    while(*buffer && !isspace(*buffer))
		buffer++;
	    if(*buffer)
		*buffer++ = 0;
	}
	// add keyword entry, also check if entry exists in slist
	// if it does, extract class/level/type
	if(*key) {
	    AddTextElement(document, entry, gKeywordElement, key);
	}
    }
}

void SplitSeeAlso(DOMElement* entry,
		  const std::string& text,
		  DOMDocument* document)
{
    std::string::size_type	begin = 0;

    while(begin < text.size())
    {
	begin = text.find_first_not_of(" \n\t\r", begin);
	if(begin == std::string::npos)
	    break;

	std::string::size_type	end = text.find(',', begin);
	std::string		word = text.substr(begin, end - begin);
	std::string::size_type	trunc = word.find_last_not_of(" \n\t\r");

	if(std::string::npos != trunc)
	    word.replace(trunc + 1, std::string::npos, "");

	if(word.size())
	    AddTextElement(document, entry, gSeeAlsoElement, word.c_str());

	if(end != std::string::npos)
	    begin = end + 1;
	else
	    begin = text.size();
    }
}

DOMElement*	BuildDOMEntry(FILE* fp, DOMDocument* document)
{
    char			buffer[512];
    DOMElement*			entry = NULL;
    std::string			line;

    // read keywords
    if(NULL == fgets(buffer, sizeof(buffer), fp))
	return NULL;

    // create the help entry
    if(NULL == (entry = document->createElement(gHelpElement)))
	return NULL;

    // formatting
    entry->appendChild(document->createTextNode(gLF));

    // create the keyword entries
    SplitKeyWords(entry, buffer, document);

    // create the description entry
    {
	std::string	text = "";
	std::string	see_also = "";
	std::string     syntax = "";
	char sbuf[512];
	int inSyntax=0;
	unsigned int i,t;
	t=0;
	while(fgets(buffer, sizeof(buffer), fp))
	{
	    if(buffer[0] == '#')
		break;

	    if(!strncmp(buffer, "Syntax:", 7 )) {
	      inSyntax=1;
	      eatSpace(buffer+7,sbuf);
	      AddTextElement(document, entry, gSyntaxElement, sbuf);
	    } else if(!strncmp(buffer,"Mana:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      AddTextElement(document, entry, gManaElement, sbuf);
	    } else if(!strncmp(buffer,"Move:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      AddTextElement(document, entry, gMoveElement, sbuf);
	    } else if(!strncmp(buffer,"Race:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      AddTextElement(document, entry, gRaceElement, sbuf);
	    } else if(!strncmp(buffer,"Type:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      AddTextElement(document, entry, gTypeElement, sbuf);
	    } else if(!strncmp(buffer,"Duration:",9 )) {
	      inSyntax=0;
	      eatSpace(buffer+9,sbuf);
	      AddTextElement(document, entry, gDurationElement, sbuf);
	    } else if(!strncmp(buffer,"Damage:",7)) {
	      inSyntax=0;
	      eatSpace(buffer+7,sbuf);
	      AddTextElement(document, entry, gDamageElement, sbuf);
	    } else if(!strncmp(buffer,"Level:",6)) {
	      inSyntax=0;
	      eatSpace(buffer+6,sbuf);
	      AddTextElement(document, entry, gLvlElement, sbuf);
	    } else if(!strncmp(buffer,"Class:",6)) {
	      inSyntax=0;
	      eatSpace(buffer+6,sbuf);
	      AddTextElement(document, entry, gClssElement, sbuf);
	    } else if(!strncmp(buffer, "See Also:", 9)) {
	      inSyntax=0;
	      if( see_also.size() )
	        see_also += buffer + 9;
	      else
		see_also = buffer + 9;
	    } else if(inSyntax) {
	      t=1;
	      for(i=0;i<strlen(buffer);i++){
		if( !isspace(buffer[i]) )
		  t=0;
	      }
	      if( t ) {
		inSyntax=0;
		text += buffer;
	      } else {
		eatSpace(buffer,sbuf);
		AddTextElement(document, entry, gSyntaxElement, sbuf);
	      }
	    } else if(see_also.size()) {
		see_also += ',';
		see_also += buffer;
	    } else
		text += buffer;
	}

	// check if keyword is in slist
	//  if in slist, construct 1..n level tags
	//               check type tag, correct mismatch
	sListItem sLI;
	int clvl;
	char valStr[3];

	XMLTranscode	tag("keyword");
	DOMNodeList*	keys = entry->getElementsByTagName(tag.xml_str());
	
	for(unsigned int i = 0 ; i < keys->getLength() ; ++i  )
	  {
	    DOMNode*	element = keys->item(i);

	    DOMNode* node = element->getFirstChild();
	    XMLTranscode foo(node->getNodeValue());
	    
	    for(unsigned int j=0;j<sList.size();j++) {
	      sListItem *sLItem=sList[j];
	      if( !strcasecmp(foo.c_str(),sLItem->name.c_str() ) ) {
		//keyword match
		for( unsigned int k=0;k<10;k++)
		  if((clvl=sLItem->classlvl[k])!=0){
		    snprintf(valStr, sizeof(valStr), "%d", clvl);
		    DOMElement* dome=AddTextElement(document, entry, gLevelElement, valStr);
		    setAttribute(document,dome,"class",classes[k]);
		  }
		//crosscheck type.  hoorah!
		XMLTranscode tig("type");
		DOMNodeList* types = entry->getElementsByTagName(tag.xml_str());
		for(unsigned int l=0;l<types->getLength();++l) {
		  int typecheck=0;
		  DOMNode* elemen=types->item(l);
		  DOMNode* nod=elemen->getFirstChild();
		  XMLTranscode fee(nod->getNodeValue());
		  char stype[10];
		  //racial skills aren't really a skill/spell type
		  if( !strcasecmp(fee.c_str(),"racial skill") )
		      continue;
		  if( !strcasecmp(sLItem->type.c_str(),"so")) {
		    strcpy(stype,"Song");
		    if( !strcasecmp(fee.c_str(),stype)) {
		      typecheck=1;
		    }
		  }
		  if( !strcasecmp(sLItem->type.c_str(),"sp")) {
		    strcpy(stype,"Spell");
		    if( !strcasecmp(fee.c_str(),stype)) {
		      typecheck=1;
		    }
		  }
		  if( !strcasecmp(sLItem->type.c_str(),"sk")) {
		    strcpy(stype,"Skill");
		    if( !strcasecmp(fee.c_str(),stype)) {
		      typecheck=1;
		    }
		  }
		  if(!typecheck) {
		    eatSpace(stype,stype);
		    //			setAttribute(document,dome,"type",stype);
		    DOMElement* domf=AddTextElement(document,entry,gTypeElement, stype );
		  }
		}
	      }
	    }
	  }
	AddTextElement(document, entry, gDescElement, text.c_str());
	
	if(see_also.size())
	  SplitSeeAlso(entry, see_also, document);
    }
    
    return entry;
}

int main(int argc, char* argv[])
{
    XMLPlatformUtils::Initialize();

    {
      //        std::vector<sListItem*> sList;
	XMLFile		writer;
	DOMDocument*	document = writer.createDocument(HELP_QUALNAME,
							 HELP_PUBID,
							 HELP_SYSID);
	if(NULL == document)
	{
	    std::cerr << writer.GetError() << std::endl;
	    return 1;
	}

	DOMElement*	root = document->getDocumentElement();

	root->setAttribute(gHelpMasterAttr, gHelpMaster);

	FILE*		fp = fopen(OLD_HELP_FILE, "r");
	if(NULL == fp)
	{
	    perror(OLD_HELP_FILE);
	    return 1;
	}


	FILE*           sp = fopen(SLIST_FILE,"r");
	if(NULL == sp) {
	  perror(SLIST_FILE);
	  return 1;
	}

	sList=readSList(sp);

	DOMElement*	entry;
	while(NULL != (entry = BuildDOMEntry(fp, document)))
	  {
	    root->appendChild(document->createTextNode(gLF));
	    root->appendChild(entry);
	}

	root->appendChild(document->createTextNode(gLF));

	writer.write(NEW_HELP_FILE);
    }

    XMLPlatformUtils::Terminate();
}
