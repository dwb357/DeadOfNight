/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/11/24 21:06:26 $
*  $Revision: 1.3.2.1 $
************************************************************************* */

#include "MTaggedObject.h"
#include "CTaggedFile.h"

int MTaggedObject::WriteObject(CTaggedFile& oFile)
{
    WriteHeader(oFile);
    WriteFields(oFile);
    WriteTrailer(oFile);

    return 0;
}

void MTaggedObject::WriteHeader(CTaggedFile& oFile)
{
    oFile << "create " << GetClass();
    WriteExtra(oFile);
    oFile << '\n';
}

void MTaggedObject::WriteTrailer(CTaggedFile& oFile)
{
    oFile << "end\n";
}
