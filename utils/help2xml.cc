#include <fstream>
#include <iostream>

#include <xercesc/util/PlatformUtils.hpp>
#include <xercesc/dom/DOM.hpp>

#include "XMLFile.h"
#include "XMLTranscode.h"
#include "XMLDump.h"


#define OLD_HELP_FILE	"help_table"
#define NEW_HELP_FILE	"help_table.xml"
#define HELP_QUALNAME	"helptable"
#define HELP_PUBID	"-//dead.greenwing.com//Help Table 1.0//EN"
#define HELP_SYSID	"help.dtd"

XMLTranscode    gCostElement("cost");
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

	if(*key)
	{
	    DOMElement*	keyword = document->createElement(gKeywordElement);
	    keyword->appendChild(document->createTextNode(XMLTranscode(key)));

	    entry->appendChild(keyword);
	    entry->appendChild(document->createTextNode(gLF));
	}
    }
}

void SplitSeeAlso(DOMElement* entry, const std::string& text, DOMDocument* doc)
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
	{
	    DOMElement*	desc = doc->createElement(gSeeAlsoElement);
	    desc->appendChild(doc->createTextNode(XMLTranscode(word.c_str())));

	    entry->appendChild(desc);
	    entry->appendChild(doc->createTextNode(gLF));
	}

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

	std::string     tbuf = "";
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
	      tbuf = sbuf;
	      DOMElement*	tgSE = document->createElement(gSyntaxElement);
	      tgSE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgSE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Mana:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgME = document->createElement(gManaElement);
	      tgME->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgME);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Move:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgMoE = document->createElement(gMoveElement);
	      tgMoE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgMoE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Race:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgRE = document->createElement(gRaceElement);
	      tgRE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgRE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Type:",5)){
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgTE = document->createElement(gTypeElement);
	      tgTE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgTE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Duration:",9 )) {
	      inSyntax=0;
	      eatSpace(buffer+9,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgDuE = document->createElement(gDurationElement);
	      tgDuE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgDuE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Damage:",7)) {
	      inSyntax=0;
	      eatSpace(buffer+7,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgDaE = document->createElement(gDamageElement);
	      tgDaE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgDaE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Level:",6)) {
	      inSyntax=0;
	      eatSpace(buffer+6,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgLE = document->createElement(gLvlElement);
	      tgLE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgLE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer,"Class:",6)) {
	      inSyntax=0;
	      eatSpace(buffer+6,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgCE = document->createElement(gClssElement);
	      tgCE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgCE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(!strncmp(buffer, "Cost:",5)) {
	      inSyntax=0;
	      eatSpace(buffer+5,sbuf);
	      tbuf=sbuf;
	      DOMElement*	tgCoE = document->createElement(gCostElement);
	      tgCoE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgCoE);
	      entry->appendChild(document->createTextNode(gLF));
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
	      }
	      eatSpace(buffer,sbuf);
	      tbuf = sbuf;
	      DOMElement*	tgSE = document->createElement(gSyntaxElement);
	      tgSE->appendChild(document->createTextNode(XMLTranscode(tbuf)));
	      entry->appendChild(tgSE);
	      entry->appendChild(document->createTextNode(gLF));
	    } else if(see_also.size()) {
		see_also += ',';
		see_also += buffer;
	    } else
		text += buffer;
	}

	if(text.size())
	{
	    DOMElement*	desc = document->createElement(gDescElement);
	    desc->appendChild(document->createTextNode(XMLTranscode(text)));

	    entry->appendChild(desc);
	    entry->appendChild(document->createTextNode(gLF));
	}

	if(see_also.size())
	    SplitSeeAlso(entry, see_also, document);
    }

    return entry;
}

int main(int argc, char* argv[])
{
    XMLPlatformUtils::Initialize();

    {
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
