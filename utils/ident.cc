/* ************************************************************************
*  File: ident.c                                 Part of Death's Gate MUD *
*                                                                         *
*  Usage: utility used by the MUD to resolve host names and user names    *
*                                                                         *
*  $Author: smith $
*  $Date: 2001/12/10 00:25:40 $
*  $Revision: 1.5.2.1 $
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
#include <signal.h>

#define	SEP		": \t\n"

#define CONN_TIMEOUT	15
#define READ_TIMEOUT	10
#define GETH_TIMEOUT	5
#define MULTI		60

void getremoteuser(
    long s_host, int s_port,
    long d_host, int d_port,
    char* buf, int bufmax,
    char* host
    );

static void sig_alrm(int) {
    return;
}

int main(int argc, char* argv[])
{
    long			s_host;
    int				s_port;
    long			d_host;
    int				d_port;
    const struct hostent*	hp;
    const struct servent*	sp;
    char			hostname[256];
    char			username[256] = "???";

    signal(SIGALRM, sig_alrm);

    s_host = inet_addr(argv[1]);
    s_port = atoi(argv[2]);
    d_host = inet_addr(argv[3]);
    d_port = atoi(argv[4]);
    
    alarm(GETH_TIMEOUT*MULTI);
    if(0 != (hp = gethostbyaddr((char*) &d_host, sizeof(d_host), AF_INET)))
	strcpy(hostname, hp->h_name);
    else
	strcpy(hostname, argv[3]);
    alarm(0);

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
    int			rc;
    int			flags;
    char*		ptr;
    struct servent*	sp;
    char		buf[512];

    // create a socket
    if((sock = socket(PF_INET, SOCK_STREAM, 0)) < 0)
    {
	perror("socket");
	return;
    }


    // bind to the appropriate local host address, use any port
    sa.sin_family = AF_INET;
    sa.sin_port = 0;
    sa.sin_addr.s_addr = s_host;
    if(bind(sock, (struct sockaddr*) &sa, sizeof(sa)) != 0)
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


    // connect to the ident at the remote address
    sa.sin_family = AF_INET;
    sa.sin_port = sp->s_port;
    sa.sin_addr.s_addr = d_host;
    alarm(CONN_TIMEOUT*MULTI);
    if(connect(sock, (struct sockaddr*) &sa, sizeof(sa)) != 0)
    {
	alarm(0);
	if (errno != ECONNREFUSED)
	    fprintf(stderr, "ident: %s connect: %s\n", host, strerror(errno));

	goto done;
    }
    alarm(0);
  

    // format and send the appropriate request
    sprintf(buf, "%d, %d\n\r", d_port, s_port);
    len = strlen(buf);
    if(write(sock, buf, len) != len)
    {
	fprintf(stderr, "ident: %s write: %s\n", host, strerror(errno));
	goto done;
    }

    
    // read the response
    alarm(READ_TIMEOUT*MULTI);
    if((len = read(sock, buf, sizeof(buf))) < 0)
    {
	alarm(0);
	fprintf(stderr, "ident: %s read: %s\n", host, strerror(errno));
	goto done;
    }
    alarm(0);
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
