/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:44 $
*  $Revision: 1.5 $
************************************************************************* */

#include "CTaggedFactory.h"
#include "MTaggedObject.h"

#include <iostream>

CTaggedFactory* CTaggedFactory::gFactory;

CTaggedFactory::CTaggedFactory(void) {
    gFactory = this;
    assocList = 0;
}

MTaggedObject* CTaggedFactory::CreateClass(const string& iName,
        CTaggedFile* iFile) {
    CTaggedAssociation*	it;

    for(it = assocList ; it ; it = it->next)
        if(it->name == iName)
            break;

    return it ? it->Make(iFile) : 0;
}

void CTaggedFactory::AddAssoc(CTaggedAssociation* assoc) {
    assoc->next = assocList;
    assocList = assoc;
}

CTaggedAssociation::CTaggedAssociation(const string& iName) {
    name = iName;
    if(!CTaggedFactory::gFactory)
        new CTaggedFactory();
    CTaggedFactory::gFactory->AddAssoc(this);
}
