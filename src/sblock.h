#ifndef __SBLOCK__
#define __SBLOCK__

/*
*  $Author: dwb $
*  $Date: 1998/03/02 03:32:01 $
*  $Revision: 1.7 $
*/

/* string blocks */
class string_block : public mem_debug
{
public:
    // creation/destruction
    string_block(void);
    ~string_block(void);

    // putting stuff in
    void load(const char* filename);
    void append(const char* str);
    void append(const sstring_t* str)
    {
	append(ss_data(str));
    }
    void center(const char* str, int width);
    int printf(const char* fmt, ...);

    // getting rid of stuff
    void empty(void);
    void truncate(const char* str);

    // getting stuff out
    void send(descriptor_data* d);
    void page_string(char_data *ch);
    sstring_t* make_string(void);

    // status
    int is_empty(void);

protected:
    int available(void) const { return (size - cur); }
    void require(int need);

private:
    int			size;
    int			cur;
    char*		data;
};

#endif
