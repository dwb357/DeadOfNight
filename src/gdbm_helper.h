#ifndef __gdbm_helper__
#define __gdbm_helper__

#include <gdbm.h>
#include <netinet/in.h>

#include "config.h"
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

class GDBM_Datum : public datum {
public:
    // various constructors
    GDBM_Datum(void) {
        dsize = 0;
        dptr = 0;
    }
    GDBM_Datum(int value) {
        dsize = sizeof(value);
        dptr = reinterpret_cast<char*>(malloc(sizeof(value)));
        *reinterpret_cast<int*>(dptr) = htonl(value);
    }
    GDBM_Datum(const char* string) {
        dsize = strlen(string);
        dptr = reinterpret_cast<char*>(malloc(dsize + 1));
        strncpy(dptr, string, dsize+1);
    }
    GDBM_Datum(const GDBM_Datum& src) {
        dsize = src.dsize;
        dptr = reinterpret_cast<char*>(malloc(dsize));
        memcpy(dptr, src.dptr, dsize);
    }
    GDBM_Datum(const datum& src) {
        dsize = src.dsize;
        dptr = src.dptr;
    }

    // single deconstructor, gotta release that space
    ~GDBM_Datum(void) {
        if(0 != dptr) {
            free(dptr);
            dptr = 0;
        }
    }

    // type-cast operators
    operator int(void) const {
        if(0 == dptr || sizeof(int) != dsize)
            return 0;
        return ntohl(* reinterpret_cast<int*>(dptr));
    }

    operator const char*(void) const {
        return dptr;
    }

    // assignment operations
    const GDBM_Datum&	operator=(int value) {
        if(0 != dptr)
            free(dptr);

        dsize = sizeof(value);
        dptr = reinterpret_cast<char*>(malloc(sizeof(value)));
        *reinterpret_cast<int*>(dptr) = htonl(value);

        return *this;
    }

    const GDBM_Datum&	operator=(const char* value) {
        if(0 != dptr)
            free(dptr);

        dsize = strlen(value);
        dptr = reinterpret_cast<char*>(malloc(dsize + 1));
        strncpy(dptr, value, dsize + 1);

        return *this;
    }

    const GDBM_Datum&	operator=(const GDBM_Datum& src) {
        if(0 != dptr)
            free(dptr);

        dsize = src.dsize;
        dptr = reinterpret_cast<char*>(malloc(dsize));
        memcpy(dptr, src.dptr, dsize);

        return *this;
    }

    const GDBM_Datum&	operator=(const datum& src) {
        if(0 != dptr)
            free(dptr);

        dsize = src.dsize;
        dptr = src.dptr;

        return *this;
    }
};

#endif
