/* ************************************************************************
 * Copyright 1995-8 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:46 $
*  $Revision: 1.6 $
************************************************************************* */

#include "config.h"

#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "util_mem.h"

game_list<game_data*>	delete_list;

game_data::~game_data(void) {
    if(!mLive)
        delete_list.erase(this);
}

void game_data::kill(void) {
    if(mLive && !mStack) {
        delete_list.push_back(this);
        mLive = false;
    }
}

#if 0
void *game_data::operator new(size_t size) {
    void *p;

    CREATE(p, byte, size);

    return p;
}

void game_data::operator delete(void *p, size_t size) {
    FREE(p);
}
#endif
