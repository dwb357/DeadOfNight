#ifndef SAFE_OFSTREAM
#define SAFE_OFSTREAM

#include <fstream.h>

using namespace std;

class safe_ofstream : public ofstream
{
public:
    safe_ofstream(const char* name, openmode mode = ios::out, int prot = 0664);
    ~safe_ofstream(void);
    
private:
    char	temp_name[256];
    char	file_name[256];
    char	back_name[256];
};

#endif
