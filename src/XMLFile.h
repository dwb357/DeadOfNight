#ifndef __XMLFile__
#define __XMLFile__

#include <string>
#include <xercesc/dom/DOMWriterFilter.hpp>
#include <xercesc/dom/DOMErrorHandler.hpp>
#include <xercesc/dom/DOMBuilder.hpp>
#include <xercesc/dom/DOMImplementation.hpp>
#include <xercesc/dom/DOMWriter.hpp>

#ifdef XERCES_HAS_CPP_NAMESPACE
using namespace xercesc;
#endif

class XMLFile :
    public DOMErrorHandler,
    public DOMWriterFilter
{
public:
				XMLFile(void);
				~XMLFile(void);


    // -----------------------------------------------------------------------
    // unimplemented copy constructor and assignment operator
    // -----------------------------------------------------------------------
				XMLFile(const XMLFile& file);
				XMLFile& operator=(const XMLFile& file);


    // -----------------------------------------------------------------------
    // create a new empty document with the given document element
    // type and possibly referencing an external DTD
    // -----------------------------------------------------------------------
    DOMDocument*		createDocument(const char* qualName,
					       const char* publicId = 0,
					       const char* systemId = 0,
					       const char* namespaceURI = 0);


    // -----------------------------------------------------------------------
    // create a new document by parsing an xml file, if specified, the
    // root element must be of the specified type
    // -----------------------------------------------------------------------
    DOMDocument*		parse(const char* fileName,
				      const char* rootType = NULL);


    // -----------------------------------------------------------------------
    // fetch the document, note that in the case of a parsed document
    // with an invalid/incorrect root element, this will contain the
    // document actually red
    // -----------------------------------------------------------------------
    DOMDocument*		GetDocument(void);


    // -----------------------------------------------------------------------
    // fetch the DOMBuilder currently in use, creating it if necessary
    // -----------------------------------------------------------------------
    DOMBuilder*			GetBuilder(void);


    // -----------------------------------------------------------------------
    // write the contained document to an xml file
    // -----------------------------------------------------------------------
    bool			write(const char* filename = NULL);


    // -----------------------------------------------------------------------
    // Error handling, determine the specific cause of failure of the
    // last operation
    // -----------------------------------------------------------------------
    virtual const std::string&	GetError(void) const;
    virtual void		SetError(const std::string& str);
    virtual bool		SawError(void) const;


    // -----------------------------------------------------------------------
    //  DOMWriterFilter interface
    // -----------------------------------------------------------------------
    virtual short		acceptNode(const DOMNode* node) const;
    virtual unsigned long	getWhatToShow() const;
    virtual void		setWhatToShow(unsigned long toShow);


    // -----------------------------------------------------------------------
    //  Implementation of the DOMErrorHandler interface
    // -----------------------------------------------------------------------
    virtual bool		handleError(const DOMError& domError);
    virtual void		resetErrors();

protected:
    // -----------------------------------------------------------------------
    // Utility Functions
    // -----------------------------------------------------------------------
    virtual DOMImplementation*	GetImplementation(void);
    virtual DOMBuilder*		MakeDOMBuilder(void);
    virtual DOMWriter*		MakeDOMWriter(void);
    virtual std::string		FullPathToFile(const char* file);
    virtual void		SetDocument(DOMDocument* doc);

private:
    DOMBuilder*			mParser;
    DOMDocument*		mDocument;
    unsigned long		mShow;
    std::string			mError;
};

inline DOMDocument* XMLFile::GetDocument(void)
{
    return mDocument;
}

inline DOMBuilder* XMLFile::GetBuilder(void)
{
    if(NULL == mParser)
	mParser = MakeDOMBuilder();

    return mParser;
}

inline const std::string& XMLFile::GetError(void) const
{
    return mError;
}

inline void XMLFile::SetError(const std::string& str)
{
    mError = str;
}

inline bool XMLFile::SawError(void) const {
    return mError != "";
}

inline void XMLFile::resetErrors(void)
{
    mError = "";
}

inline unsigned long XMLFile::getWhatToShow() const
{
    return mShow;
}

inline void XMLFile::setWhatToShow(unsigned long toShow)
{
    mShow = toShow;
}

#endif
