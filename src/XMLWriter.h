#ifndef __XMLWriter__
#define __XMLWriter__

#include "XMLErrorHandler.h"
#include <xercesc/dom/DOMWriterFilter.hpp>

class DOMDocument;

class XMLWriter : public XMLErrorHandler, public DOMWriterFilter
{
public:
    XMLWriter(void);
    XMLWriter(DOMDocument* doc);
    ~XMLWriter(void);

    DOMDocument*	createDocument(const char* qualName,
				       const char* publicId = 0,
				       const char* systemId = 0,
				       const char* namespaceURI = 0);

    DOMDocument*	getDocument(void) {
	return mDocument;
    }

    bool		write(const char* filename);

    // -----------------------------------------------------------------------
    //  Virtual DOMWriterFilter interface
    // -----------------------------------------------------------------------
    virtual short acceptNode(const DOMNode* node) const;

    virtual unsigned long getWhatToShow() const { return mShow; }
    
    virtual void          setWhatToShow(unsigned long toShow)
    {
	mShow = toShow; 
    }

private:
    DOMDocument*	mDocument;
    unsigned long	mShow;
    bool		mOwnsDoc;
};

#endif
