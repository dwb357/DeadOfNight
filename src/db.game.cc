#include "config.h"

#if USE_stdlib
#include <stdlib.h>
#endif
    
#include "structs.h"
#include "util_mem.h"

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
