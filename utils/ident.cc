/* ************************************************************************
*  File: ident.c                                 Part of Death's Gate MUD *
*                                                                         *
*  Usage: utility used by the MUD to resolve host names and user names    *
*                                                                         *
*  $Author: dwb $
*  $Date: 1995/12/15 17:48:01 $
*  $Revision: 1.3 $
************************************************************************ */

#include <netdb.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <fcntl.h>
#include <errno.h>

#define	SEP		": \t\n"

#define CONN_TIMEOUT	15
#define READ_TIMEOUT	10

char*	getremoteuser(long addr, int sport, int dport,
		      char* buf, const char* host);
int	ident_port;

int main(int argc, char* argv[])
{
    char			buf[256];
    char			buf2[256];
    char*			ident;
    char*			host;
    char*			src;
    char*			dst;
    char*			name;
    long			addr;
    const struct hostent*	hp;
    const struct servent*	sp;

    
    if(!(sp = getservbyname("ident", "tcp")))
    {
	fprintf(stderr, "ident: no such service\n");
	return -1;
    }

    ident_port = sp->s_port;
    
    src = argv[1];
    host = argv[2];
    dst = argv[3];
    
    addr = inet_addr(host);

    hp = gethostbyaddr((char*) &addr, sizeof(addr), AF_INET);

    name = getremoteuser(addr, atoi(src), atoi(dst), buf2,
			 hp ? hp->h_name : host);

    printf("%s@%s\n", name ? name : "???", hp ? hp->h_name : host);
    fflush(stdout);

    return 0;
}


char* getremoteuser(long addr, int sport, int dport,
		    char* buf, const char* host)
{
    int			sock;
    struct sockaddr_in	sa;
    int			len;
    int			rc;
    int			flags;
    char*		name = NULL;
    char*		ptr;
    struct timeval	tv;
    fd_set		writeable;
    fd_set		readable;
    
    if((sock = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
	perror("socket");
	return NULL;
    }

    sa.sin_family = AF_INET;
    sa.sin_port = ident_port;
    sa.sin_addr.s_addr = addr;

    errno = 0;

    if(connect(sock, (struct sockaddr*) &sa, sizeof(sa)) != 0)
    {
	if (errno == ECONNREFUSED)
	{
//	    fprintf(stderr, "ident: %s doesn't support ident\n", host);
	    goto done;
	}
	else 
	{
	    fprintf(stderr, "ident: %s connect: %s\n", host, strerror(errno));
	    goto done;
	}
    }
  
    sprintf(buf, "%d, %d\n\r", dport, sport);

    len = strlen(buf);
    if(write(sock, buf, len) != len)
    {
	fprintf(stderr, "ident: %s write: %s\n", host, strerror(errno));
	goto done;
    }

    if((len = read(sock, buf, 256)) < 0)
    {
	fprintf(stderr, "ident: %s read: %s\n", host, strerror(errno));
	goto done;
    }
    buf[len] = 0;
    
    /* argument echo */
    ptr = strtok(buf, ":");
    if(!ptr)
    {
    malformed:
	fprintf(stderr, "ident: %s malformed response:\n%s",
		host, buf);
	goto done;
    }

    /* status */
    if(!(ptr = strtok(NULL, ":")))
	goto malformed;
    while(*ptr && isspace(*ptr))
    {
	ptr++;
    }

    if(!strncmp(ptr, "ERROR", 5))
    {
	fprintf(stderr, "ident: %s error returned: %s\n", host, ptr);
	goto done;
    }

    /* system type */
    if(!(ptr = strtok(NULL, ":")))
	goto malformed;

    /* name */
    if(!(ptr = strtok(NULL, ":")))
	goto malformed;
    while(*ptr && isspace(*ptr))
    {
	ptr++;
    }

    name = ptr;

    while(*ptr && !isspace(*ptr))
    {
	ptr++;
    }
    *ptr = 0;
    
 done:

    close(sock);

    return name;
}
