/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:26 $
*  $Revision: 1.6.2.1 $
 */

#ifndef __MTaggedObject_H
#define __MTaggedObject_H

#include "util_mem.h"
#include <string>

class CTaggedFile;

class MTaggedObject
{
private:
    void*		base;
    string		type;
    
public:
    MTaggedObject(const string& iType, void* iBase)
    {
	type = iType;
	base = iBase;
    }
    virtual ~MTaggedObject(void) {}

    void*		GetBase(void)	{ return base; }
    string&		GetClass(void)	{ return type; }
  
    virtual int		SetField(const string& iField, CTaggedFile* iFile) = 0;

    virtual int		WriteObject(CTaggedFile& oFile);
    
protected:
    virtual void	WriteHeader(CTaggedFile& oFile);
    virtual void	WriteExtra(CTaggedFile& oFile) 	{}
    virtual void	WriteFields(CTaggedFile& oFile) = 0;
    virtual void       	WriteTrailer(CTaggedFile& oFile);
};

#endif
