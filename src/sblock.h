/*
*  $Author: dwb $
*  $Date: 1996/12/17 03:02:19 $
*  $Revision: 1.4 $
*/

/* string blocks */
class string_block : public mem_debug
{
public:
    string_block(void);
    ~string_block(void);

    void append(const char* str);
    void append(const sstring_t* str)
    {
	append(ss_data(str));
    }
    int printf(const char* fmt, ...);
    void page_string(char_data *ch);
    int is_empty(void);

    sstring_t* make_string(void);
    void empty(void);

private:
    int			size;
    int			cur;
    char*		data;
};
