#ifndef __CBitMap__
#define __CBitMap__

/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/20 22:20:21 $
*  $Revision: 1.11 $
 */

// FIXME: - not used anywhere! - vector<bool> does this anyway.

#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

class CBitMap {
private:
    unsigned long*	map;
    size_t		bits;
    size_t		longs;
    static const size_t	bits_per_entry = sizeof(unsigned long) * 8;

    void		Allocate(size_t iBits) {
        longs = (iBits + bits_per_entry - 1) / bits_per_entry;
        bits = iBits;
        map = new unsigned long[longs];
    }

    void		Free(void) {
        if(map)
            delete[] map;
        map = 0;
        bits = 0;
        longs = 0;
    }

    void		Zero(void) {
        for(size_t i = 0 ; i < longs ; ++i)
            map[i] = 0;
    }

public:
    CBitMap(size_t iBits) {
        Allocate(iBits);
        Zero();
    }

    CBitMap(CBitMap& iMap) {
        Allocate(iMap.bits);
        for(int i = longs ; --i > 0 ; )
            map[i] = iMap.map[i];
    }

    ~CBitMap(void) {
        Free();
    }


    bool		operator[](size_t offset) {
        return Tst(offset);
    }

    bool		Tst(size_t offset) {
        if(offset >= bits)
            return FALSE;

        return (map[offset / bits_per_entry] &
                (1 << (offset % bits_per_entry))) ? TRUE : FALSE;
    }

    bool		Set(size_t offset, bool val) {
        return val ? Set(offset) : Clr(offset);
    }

    bool		Set(size_t offset) {
        if(offset >= bits)
            return FALSE;

        map[offset / bits_per_entry] |= (1 << (offset % bits_per_entry));

        return TRUE;
    }

    bool		Clr(size_t offset) {
        if(offset >= bits)
            return FALSE;

        map[offset / bits_per_entry] &= ~(1 << (offset % bits_per_entry));

        return FALSE;
    }

    bool		Flip(size_t offset) {
        if(offset >= bits)
            return FALSE;

        map[offset / bits_per_entry] ^= (1 << (offset % bits_per_entry));

        return Tst(offset);
    }
};

#endif
