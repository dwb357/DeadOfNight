/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1998/12/15 22:13:45 $
*  $Revision: 1.6 $
************************************************************************* */

#include "CTaggedFactory.h"
#include "MTaggedObject.h"

#include "iostream.h"

CTaggedFactory* CTaggedFactory::gFactory;

CTaggedFactory::CTaggedFactory(void)
{
    gFactory = this;
    assocList = 0;
}

MTaggedObject* CTaggedFactory::CreateClass(const string& iName,
					   CTaggedFile* iFile)
{
    CTaggedAssociation*	it;
    
    for(it = assocList ; it ; it = it->next)
	if(it->name == iName)
	    break;
    
    return it ? it->Make(iFile) : 0;
}

void CTaggedFactory::AddAssoc(CTaggedAssociation* assoc)
{
    assoc->next = assocList;
    assocList = assoc;
}

CTaggedAssociation::CTaggedAssociation(const string& iName)
{
    name = iName;
    if(!CTaggedFactory::gFactory)
	new CTaggedFactory();
    CTaggedFactory::gFactory->AddAssoc(this);
}
