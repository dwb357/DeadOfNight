#include "config.h"

#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "util_mem.h"

game_list<game_data*>	delete_list;

game_data::~game_data(void)
{
    if(!mLive)
	delete_list.erase(this);
}

void game_data::kill(void)
{
    if(mLive && !mStack)
    {
	delete_list.push_back(this);
	mLive = false;
    }
}

#if 0
void *game_data::operator new(size_t size)
{
    void *p;

    CREATE(p, byte, size);

    return p;
}

void game_data::operator delete(void *p, size_t size)
{
    FREE(p);
}
#endif
