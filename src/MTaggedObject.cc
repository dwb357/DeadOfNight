/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/03/05 06:56:00 $
*  $Revision: 1.3 $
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
