#ifndef __CTaggedFactory_H
#define __CTaggedFactory_H

#include <string>
#include <iostream.h>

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
    
    MTaggedObject*	CreateClass(const string& iName);
};



class CTaggedAssociation
{
private:
    string			name;
    CTaggedAssociation*		next;
    
public:
    CTaggedAssociation(const string& iName);
    
    virtual MTaggedObject*		Make() = 0;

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
    
    MTaggedObject*	Make(void)
    {
	return new T();
    }
};


#define DEFINE_CLASS(t)\
static CTaggedRegistration<t>	gRegistry_##t(#t);

#endif
