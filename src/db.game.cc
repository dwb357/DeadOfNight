/* ************************************************************************
 * Copyright 1995-8 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/14 05:02:44 $
*  $Revision: 1.10.4.1 $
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


descriptor_data::descriptor_data(bool stack)
        : game_data(stack) {
    /* init desc data */
    connected  = CON_NAME;
    wait = 1;
    prompt_timer = 0;
    *buf = '\0';
    sstr = NULL;
    input_fun = NULL;
    showstr_head = "";
    showstr_point = 0;
    *last_input= '\0';
    character = 0;
    snoop.snooping = 0;
    snoop.snoop_by = 0;
    hostname = "";
    pwd_attempt = 0;
}

descriptor_data::~descriptor_data(void) {}  



// not sure where else to put this really.
descriptor_data*      FindDescriptor(GAMEDATA id) {
    game_data* temp = game_data::FindGame(id);
    if (temp && typeid(*temp)==typeid(descriptor_data))
        return (descriptor_data*) temp;
    return NULL; 
}



