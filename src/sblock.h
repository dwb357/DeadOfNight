/*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
*/

/* string blocks */
class string_block : public mem_debug
{
public:
    string_block(void);
    ~string_block(void);

    void append(const char* str);
    int printf(const char* fmt, ...);
    void page_string(char_data *ch);
    int is_empty(void);

private:
    int			size;
    int			cur;
    char*		data;
};
