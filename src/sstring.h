#ifndef __sstring_h
#define __sstring_h

/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
 */

#include <cstdio>
#include <list>

#define SS_HASH         8197


extern bool booted;

class sstring_ref;

class sstring_t {
public:
    sstring_t(void);
    sstring_t(const char* src);
    sstring_t(const sstring_t& src);
    sstring_t(FILE* fp);
    ~sstring_t(void);

    void	fread(FILE* fp);

    sstring_t&	operator=(const char* src);
    sstring_t&	operator=(const sstring_t& src);

    int		compare(const char* src) const;
    int		compare(const sstring_t& src) const;

    bool	operator!(void) const {
        return length() == 0;
    }

    operator bool(void) const {
        return length() != 0;
    }

    bool	operator==(const char* src) const;
    bool	operator==(const sstring_t& src) const;

    bool	operator!=(const char* src) const;
    bool	operator!=(const sstring_t& src) const;

    bool	operator<(const char* src) const;
    bool	operator<(const sstring_t& src) const;

    bool	operator>(const char* src) const;
    bool	operator>(const sstring_t& src) const;

    bool	operator<=(const char* src) const;
    bool	operator<=(const sstring_t& src) const;

    bool	operator>=(const char* src) const;
    bool	operator>=(const sstring_t& src) const;

    int		length(void) const;
    const char*	data(void) const;

    operator const char*(void) const	{
        return data();
    }

    static void	stats(FILE* fp);
    void lcase();
private:
    sstring_ref* mData;
};

inline sstring_t::sstring_t(void) {
    mData = NULL;
}

inline bool sstring_t::operator==(const char* src) const {
    return compare(src) == 0;
}

inline bool sstring_t::operator==(const sstring_t& src) const {
    return compare(src) == 0;
}

inline bool sstring_t::operator!=(const char* src) const {
    return compare(src) != 0;
}

inline bool sstring_t::operator!=(const sstring_t& src) const {
    return compare(src) != 0;
}

inline bool sstring_t::operator<(const char* src) const {
    return compare(src) < 0;
}

inline bool sstring_t::operator<(const sstring_t& src) const {
    return compare(src) < 0;
}

inline bool sstring_t::operator>(const char* src) const {
    return compare(src) > 0;
}

inline bool sstring_t::operator>(const sstring_t& src) const {
    return compare(src) > 0;
}

inline bool sstring_t::operator<=(const char* src) const {
    return compare(src) <= 0;
}

inline bool sstring_t::operator<=(const sstring_t& src) const {
    return compare(src) <= 0;
}

inline bool sstring_t::operator>=(const char* src) const {
    return compare(src) >= 0;
}

inline bool sstring_t::operator>=(const sstring_t& src) const {
    return compare(src) >= 0;
}

void ss_audit(FILE* fp);

extern sstring_t gEmptyString;

#endif
