#ifndef __XMLParser__
#define __XMLParser__

#include "XMLErrorHandler.h"
#include <string>

class DOMDocument;
class DOMBuilder;

class XMLParser : public XMLErrorHandler
{
public:
			XMLParser(void);
			~XMLParser(void);

    DOMDocument*	parse(const char* fileName,
			      const char* rootType = NULL);

private:
    DOMBuilder*		parser;
};

#endif
