#ifndef __FILE_H__
#define __FILE_H__

int getbyte(ubyte* ptr, FILE* fp);
int getbyte(byte* ptr, FILE* fp);
int getbytearray(byte* ptr, size_t len, FILE* fp);
int getword(word* ptr, FILE* fp);
int getword(uword* ptr, FILE* fp);
int getwordarray(word* array, int len, FILE* fp);
int getdword(dword* ptr, FILE* fp);
int getdword(udword* ptr, FILE* fp);
#ifdef TIME_T_ISNT_DWORD
int getdword(time_t* ptr, FILE* fp);
#endif
int getqword(qword* ptr, FILE* fp);
int getqword(uqword* ptr, FILE* fp);
int getint(uqword* word, int bytes, FILE* fp);
int getstring(char** string, FILE* fp);
int getsstring(sstring_t& string, FILE* fp);

#endif
