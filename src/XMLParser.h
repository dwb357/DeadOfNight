#ifndef __XMLParser__
#define __XMLParser__

#include <string>

class DOMDocument;
class XercesDOMParser;

class XMLParser
{
public:
    XMLParser(void);
    ~XMLParser(void);

    DOMDocument*		parse(const char* fileName,
				      const char* rootType = NULL);

    const std::string&		GetError(void) const { return error; }

private:
    XercesDOMParser*		parser;
    std::string			error;
};

#endif
