/* ************************************************************************
 * Copyright 1995-8 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/22 06:23:24 $
*  $Revision: 1.8.2.1 $
************************************************************************* */

#include "system.h"

#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "util_mem.h"
#include "handler.h"

game_list<game_data*>	delete_list;

long game_data::currentMax = 1;

map<GAMEDATA,game_data*> game_data::game_hash;

game_data::~game_data(void) {
    affected_type* aff;
    while(!affected.empty()) {
        aff = affected.front();
        if (aff)
            delete aff;
    }

    game_hash.erase(mGlobalIdent);
    if(!mLive)
        delete_list.erase(this);
}

void game_data::kill(void) {
    if(mLive && !mStack) {
        delete_list.push_back(this);
        mLive = false;
    }
}

// not sure where else to put this really.
descriptor_data*      FindDescriptor(GAMEDATA id) {
    game_data* temp = game_data::FindGame(id);
    if (temp && typeid(*temp)==typeid(descriptor_data))
        return (descriptor_data*) temp;
    return NULL; 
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
