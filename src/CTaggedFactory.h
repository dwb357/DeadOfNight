#ifndef __CTaggedFactory_H
#define __CTaggedFactory_H

/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:57 $
*  $Revision: 1.8 $
 */

using namespace std;

#include "util_mem.h"
#include <string>
#include <iostream>

class CTaggedFile;
class MTaggedObject;

typedef MTaggedObject*	(*TTaggedCreator)(void);

class CTaggedFactory
{
friend class CTaggedAssociation;

private:
    CTaggedAssociation*		assocList;
    void			AddAssoc(CTaggedAssociation* assoc);

public:
    static CTaggedFactory*	gFactory;

    CTaggedFactory(void);
    
    MTaggedObject*	CreateClass(const string& iName, CTaggedFile* iFile);
};



class CTaggedAssociation
{
private:
    string			name;
    CTaggedAssociation*		next;
    
public:
    CTaggedAssociation(const string& iName);
    virtual ~CTaggedAssociation(void) {}

    virtual MTaggedObject*		Make(CTaggedFile* iFile) = 0;

friend class CTaggedFactory;
};

template <class T>
class CTaggedRegistration : public CTaggedAssociation
{
public:
    CTaggedRegistration(const string& name) :
    CTaggedAssociation(name)
    {
    }
    
    MTaggedObject*	Make(CTaggedFile* iFile)
    {
	return new T(iFile);
    }
};


#define DEFINE_CLASS(t)\
static CTaggedRegistration<t>	gRegistry_##t(#t)

#endif
