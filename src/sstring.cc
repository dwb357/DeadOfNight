/*
 * Copr. 1994-8 David W. Berry -- All Rights Reserved
*
*  $Author$
*  $Date$
*  $Revision$
 */

#include "system.h"

#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
#include "util_str.h"
#include "util_mem.h"
#include "utils.h"
#include "utility.h"
#include <list>
#include <algorithm>

static void munge_file(FILE* fp, char* buf, int max);

sstring_t gEmptyString;

bool booted = false;

class sstring_ref {
public:
    sstring_ref(const char* src);
    sstring_ref(const sstring_ref& src);
    ~sstring_ref(void);

    int length(void) const {
        return mLength;
    }

    const char* data(void) const {
        return mData;
    }

    int links(void) const {
        return mLinks;
    }

    sstring_ref* ref(void);
    void unref(void);

    int hash(void) const;

    static list<sstring_ref*>       gStringCache[SS_HASH];

    static sstring_ref*	 findOrCreate(const char* src);
    static sstring_ref*		findOrCreate(FILE* fp);

    static int			hash(const char* string);

    void			unshare(void);
    void			share(void);

    bool operator==(const char* src) const;
    sstring_ref* lcase();
    bool	mBoot;
private:
    int		mLength;
    char*	mData;
    int		mLinks;
};

sstring_t::sstring_t(const char* src) {
// significant change. remove test for empty string.
    if(src)
        mData = sstring_ref::findOrCreate(src)->ref();
    else
        mData = NULL;
}

sstring_t::sstring_t(const sstring_t& src) {
    if(src.mData)
        mData = src.mData->ref();
    else
        mData = NULL;
}

sstring_t::sstring_t(FILE* fp) {
    mData = sstring_ref::findOrCreate(fp)->ref();
}

sstring_t::~sstring_t(void) {
    if(mData)
        mData->unref();
}

sstring_t& sstring_t::operator=(const char* src) {
    if(mData)
        mData->unref();

// significant change. remove test for empty string.
    if(src)
        mData = sstring_ref::findOrCreate(src)->ref();
    else
        mData = NULL;

    return *this;
}

sstring_t& sstring_t::operator=(const sstring_t& src) {
    if(mData)
        mData->unref();

    if(src.mData)
        mData = src.mData->ref();
    else
        mData = NULL;

    return *this;
}

int sstring_t::compare(const char* src) const {
    if(NULL == data())
        return src == NULL ? 0 : -1;

    if(src == NULL)
        return 1;

    return str_cmp(this->data(), src);
}

int sstring_t::compare(const sstring_t& src) const {
    if(src.mData == mData)
        return 0;

    if(NULL == data())
        return -1;

    if(NULL == src.data())
        return 1;

    return str_cmp(this->data(), src.data());
}

int sstring_t::length(void) const {
    return mData ? mData->length() : 0;
}

const char* sstring_t::data(void) const {
    return mData ? mData->data() : 0;
}

void sstring_t::fread(FILE* fp) {
    if(mData) {
        mData->unref();
        mData = NULL;
    }

    char	buf[16384];
    munge_file(fp, buf, sizeof(buf));

    if(*buf)
        mData = (new sstring_ref(buf))->ref();
}

void sstring_t::lcase() {
    if (mData)
        mData = mData->lcase();    
}

sstring_ref* sstring_ref::lcase() {
    char temp[mLength];
    strncpy(temp, mData, mLength);
    std::lcase(temp);
    unref();
    return findOrCreate(temp)->ref();
}

list<sstring_ref*>	ss_hash_table[SS_HASH];

sstring_ref::sstring_ref(const char* src) {
    mLength = strlen(src) + 1;
    mData = new char[mLength];
    strncpy(mData, src,mLength);
    mLinks = 0;
    mBoot=booted;
}

sstring_ref::sstring_ref(const sstring_ref& src) {
    mLength = src.mLength;
    mData = new char[mLength];
    strncpy(mData, src.mData,mLength);
    mLinks = 0;
    mBoot=booted;
}

sstring_ref::~sstring_ref(void) {
    unshare();

    if(mData)
        delete[] mData;
}

sstring_ref* sstring_ref::ref(void) {
    if(mLinks + 1 > 0) {
        mLinks++;
        return this;
    } else {
        print_log("Splitting stringref: count = %d", mLinks);
        return (new sstring_ref(*this))->ref();
    }
}

void sstring_ref::unref(void) {
    if(--mLinks <= 0)
        delete this;
}

list<sstring_ref*>       sstring_ref::gStringCache[SS_HASH];


sstring_ref* sstring_ref::findOrCreate(const char* src) {
    list<sstring_ref*>&			bucket = gStringCache[hash(src)];
    list<sstring_ref*>::iterator	it;

    for(it = bucket.begin() ; it != bucket.end() ; it++)
        if(!strcmp((*it)->data(), src))
            return *it;

    sstring_ref*			ref = new sstring_ref(src);

    bucket.push_back(ref);

    return ref;
}

sstring_ref* sstring_ref::findOrCreate(FILE* fp) {
    char	buf[16384];

    munge_file(fp, buf, sizeof(buf));

    if(*buf)
        return findOrCreate(buf);
    else
        return NULL;
}

static void munge_file(FILE* fp, char* buf, int max) {
    int		off;
    char*	ptr;
    int		len;

    for(off = 0 ; (ptr = fgets(buf + off, max - off, fp)) != 0 ; off += len) {
        len = strlen(ptr);
        while((len > 0) && (ptr[--len] == '\n'))
            ;

        if(ptr[len] == '~') {
            ptr[len] = 0;
            break;
        }

        ptr[++len] = '\n';
        ptr[++len] = '\r';
        ptr[++len] = 0;
    }
}

int sstring_ref::hash(void) const {
    return hash(data());
}

bool sstring_ref::operator==(const char* string) const {
    if(!string)
        return length() == 0;

    return str_cmp(data(), string) == 0;
}

int sstring_ref::hash(const char* string) {
    unsigned long hash = 0;

    if(!string)
        return 0;

    for( ; *string ; string++)
        hash = (hash << 4) ^ *string ^ (hash >> 28);

    return (hash & 0x7fffffff) % SS_HASH;
}

void sstring_ref::share(void) {
    list<sstring_ref*>&		bucket = gStringCache[hash()];

    if(find(bucket.begin(), bucket.end(), this) != bucket.end())
        return;

    bucket.push_back(this);
}

void sstring_ref::unshare(void) {
    list<sstring_ref*>&			bucket = gStringCache[hash()];
    list<sstring_ref*>::iterator	it;

    if((it = find(bucket.begin(), bucket.end(), this)) != bucket.end())
        bucket.erase(it);
}

void ss_audit(FILE* fp) {
    list<sstring_ref*>*	ptr;
    int			i;

    for(ptr = sstring_ref::gStringCache, i = 0 ; i < SS_HASH ; ++i, ++ptr) {
        list<sstring_ref*>::iterator it;

        for(it = ptr->begin() ; it != ptr->end() ; ++it)
            if ((*it)->mBoot)
                fprintf(fp, "%4d: \"%s\"\n",
                    (*it)->links(),
                    (*it)->data());
    }
}

void sstring_t::stats(FILE* fp) {
    list<sstring_ref*>*	ptr;
    int			i;
    size_t		strings = 0, low = 0x7fffffff, high = 0;
    int			share = 0, slow = 0x7fffffff, shigh = 0;
    int			lbucket = -1, hbucket = -1;

    for(ptr = sstring_ref::gStringCache, i = 0 ; i < SS_HASH ; ++i, ++ptr) {
        strings += ptr->size();
        if(ptr->size() < low) {
            low = ptr->size();
            lbucket = i;
        }
        if(ptr->size() > high) {
            high = ptr->size();
            hbucket = i;
        }

        list<sstring_ref*>::iterator	it;

        for(it = ptr->begin() ; it != ptr->end() ; ++it) {
            share += (*it)->links();
            slow = min(slow, (*it)->links());
            shigh = max(shigh, (*it)->links());
        }
    }

    fprintf(fp, "buckets = %d\n", SS_HASH);
    fprintf(fp, "strings = %d\n", (int) strings);
    fprintf(fp, "average = %d\n", (int) (strings / SS_HASH));
    fprintf(fp, "low     = %d (%d)\n", (int) low, lbucket);
    fprintf(fp, "high    = %d (%d)\n", (int) high, hbucket);
    fprintf(fp, "s.ave   = %d\n", (int) (share / strings));
    fprintf(fp, "s.low   = %d\n", slow);
    fprintf(fp, "s.high  = %d\n", shigh);
}
