/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:09 $
*  $Revision: 1.4 $
************************************************************************* */

#include "MTaggedObject.h"
#include "CTaggedFile.h"

int MTaggedObject::WriteObject(CTaggedFile& oFile) {
    WriteHeader(oFile);
    WriteFields(oFile);
    WriteTrailer(oFile);

    return 0;
}

void MTaggedObject::WriteHeader(CTaggedFile& oFile) {
    oFile << "create " << GetClass();
    WriteExtra(oFile);
    oFile << '\n';
}

void MTaggedObject::WriteTrailer(CTaggedFile& oFile) {
    oFile << "end\n";
}
