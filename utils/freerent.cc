/*
 * Copr 1994. David W. Berry, All Rights Reserved
 */
#include <stdio.h>
#include <unistd.h>
#include <netinet/in.h>

/* This is really gross and is likely to break for future versions of */
/* the player file.  However, we need it right now, and I don't have */
/* the time necessary to do it right.   -- DWB */

extern "C"
{
    int open(const char*, int, int mode = 0666);
};

#define PLAYER_VERSION	20
#define PLAYER_MAGIC	0x1badc0de

typedef struct 
{
    unsigned long magic;
    unsigned long version;
    unsigned long p_offset;
    unsigned long o_offset;
    unsigned long a_offset;
} player_header;

void freerent(const char* file);

int main(int argc, char* argv[])
{
    while(*++argv)
	freerent(*argv);
}

void freerent(const char* file)
{
    int 		fd;
    player_header	hdr;
    int			offset;
    long		zero = 0;
    
    if((fd = open(file, 2)) < 0)
    {
	perror(file);
	return;
    }
    
    if(read(fd, &hdr, sizeof(hdr)) != sizeof(hdr))
    {
	fprintf(stderr, "%s: not a player file, too short", file);
	return;
    }
    
    if(hdr.magic == htonl(PLAYER_MAGIC))
    {
	hdr.magic = htonl(hdr.magic);
	hdr.version = htonl(hdr.version);
	hdr.p_offset = htonl(hdr.p_offset);
    }
    
    if(hdr.magic != PLAYER_MAGIC)
    {
	fprintf(stderr, "%s: not a player file: %lx\n", file, hdr.magic);
    }
    else if(hdr.version > PLAYER_VERSION)
    {
	fprintf(stderr, "%s: version number to high... %ld\n", 
		file, hdr.version);
    }
    else if(offset = hdr.p_offset, lseek(fd, offset, 0) != offset)
    {
	fprintf(stderr, "%s: file too short?  can't seek\n", file);
    }
    else if(write(fd, &zero, sizeof(zero)) != sizeof(zero))
    {
	fprintf(stderr, "%s: Can't write\n", file);
    }

    close(fd);
}
