/* ************************************************************************
 *  File: ident.c							  *
*                                                                         *
*  Usage: utility used by the MUD to resolve host names and user names    *
*                                                                         *
*  $Author: dwb $
*  $Date: 2003/04/10 11:05:21 $
*  $Revision: 1.9 $
************************************************************************ */

#include "system.h"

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

#define CONN_TIMEOUT	1
#define READ_TIMEOUT	1
#define MULTI		30

void getremoteuser(
    long s_host, int s_port,
    long d_host, int d_port,
    char* buf, int bufmax,
    char* host
    );

int main(int argc, char* argv[])
{
    long			s_host;
    int				s_port;
    long			d_host;
    int				d_port;
    const struct hostent*	hp;
    char			hostname[256];
    char			username[256] = "???";

    s_host = inet_addr(argv[1]);
    s_port = atoi(argv[2]);
    d_host = inet_addr(argv[3]);
    d_port = atoi(argv[4]);
    
    if(0 != (hp = gethostbyaddr(reinterpret_cast<char*>(&d_host), sizeof(d_host), AF_INET)))
	strcpy(hostname, hp->h_name);
    else
	strcpy(hostname, argv[3]);

    getremoteuser(
	s_host, s_port,
	d_host, d_port,
	username, sizeof(username),
	hostname
	);

    printf("%s@%s\n", username, hostname);

    return 0;
}


void getremoteuser(
    long s_host, int s_port,
    long d_host, int d_port,
    char* name, int namelen,
    char* host
    )
{
    int			sock;
    struct sockaddr_in	sa;
    int			len;
    int			flags;
    char*		ptr;
    struct servent*	sp;
    char		buf[512];
    int			retn;
    fd_set		rset, wset;
    struct timeval 	tval;
    socklen_t		len2;

    // create a socket
    if((sock = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
	perror("socket");
	return;
    }

    // bind to the appropriate local host address, use any port
    bzero(&sa, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = INADDR_ANY;
    sa.sin_addr.s_addr = s_host;

    if(bind(sock, reinterpret_cast<struct sockaddr*>(&sa), sizeof(sa)) != 0)
    {
	perror("ident: bind");
	return;
    }

    // look up the service port
    if(!(sp = getservbyname("ident", "tcp")))
    {
	perror("ident: getservbyname");
	return;
    }

    errno = 0;

    /* enable non-blocking for non-blocking select based connect. */
    flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags |O_NONBLOCK);

    // connect to the ident at the remote address
    bzero(&sa, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = sp->s_port;
    sa.sin_addr.s_addr = d_host;
    if((retn=connect(sock, reinterpret_cast<struct sockaddr*>(&sa), sizeof(sa))) != 0)
    {
	if (errno != EINPROGRESS) {
	    if (errno != ECONNREFUSED)
	         fprintf(stderr, "ident: %s connect: %s\n", host, strerror(errno));
	    goto done;
        }
    }
    /* didnt connect instantly - use select to wait for connect
    complete or error */
    if(retn!=0) {
        FD_ZERO(&rset);
        FD_SET(sock, &rset);
        wset = rset;
        tval.tv_sec = CONN_TIMEOUT*MULTI;
        tval.tv_usec = 0;
        if ( (retn = select( sock +1, &rset, &wset, NULL, &tval)) ==0) {
            errno=ETIMEDOUT;
            fprintf(stderr, "ident: %s connect: %s\n", host, strerror(errno));
            goto done;
        }
        if (FD_ISSET(sock, &rset) || FD_ISSET(sock, &wset)) {
            len2 = sizeof(retn);
            if (getsockopt(sock, SOL_SOCKET, SO_ERROR, &retn, &len2) < 0) {
                fprintf (stderr, "ident: %s connect: %s\n",host,strerror(errno));
                goto done;
            }
            if (retn) {
                errno=retn;
	        if (errno != ECONNREFUSED)
                    fprintf(stderr, "ident: %s connect: %s\n", host, strerror(errno));
                goto done;
            }
        }
    }

    /* return to original flags - (turning blocking back on) */
    fcntl(sock, F_SETFL, flags);

    // format and send the appropriate request
    sprintf(buf, "%d, %d\n\r", d_port, s_port);
    len = strlen(buf);
    if(write(sock, buf, len) != len)
    {
	fprintf(stderr, "ident: %s write: %s\n", host, strerror(errno));
	goto done;
    }

    /* use select to allow timeout on read */    
    FD_ZERO(&rset);
    FD_SET(sock, &rset);
    tval.tv_sec = READ_TIMEOUT*MULTI;
    tval.tv_usec = 0;
    if ( (retn = select( sock +1, &rset, NULL, NULL, &tval)) ==0) {
        errno=ETIMEDOUT;
        fprintf(stderr, "ident: %s read: %s\n", host, strerror(errno));
        goto done;
    }
    
    // read the response
    if((len = read(sock, buf, sizeof(buf))) < 0)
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

    strncpy(name, ptr, namelen);
    for(ptr = name ; *ptr && !isspace(*ptr) ; ptr++)
	;
    *ptr = 0;
    
 done:
    close(sock);
}
