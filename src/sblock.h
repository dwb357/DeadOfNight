/*
*  $Author: egreen $
*  $Date: 1996/06/08 22:42:01 $
*  $Revision: 1.3 $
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

private:
    int			size;
    int			cur;
    char*		data;
};
