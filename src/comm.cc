/* ************************************************************************
*  file: comm.c , Communication module.                   Part of DIKUMUD *
*  Usage: Communication, central game loop.                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*  All Rights Reserved                                                    *
*  Using *any* part of DikuMud without having read license.doc is         *
*  violating our copyright.                                               *
*
*  $Author: dwb $
*  $Date: 1998/01/27 07:13:02 $
*  $Revision: 1.32 $
************************************************************************* */

#include "config.h"

#if USE_errno
#include <errno.h>
#endif
#include <stdio.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <netdb.h>
#ifdef USE_sys_file
#include <sys/file.h>
#else
#include <fcntl.h>
#endif
#include <signal.h>
#include <sys/time.h>

#ifdef HAVE_inet_ntoa
#include <arpa/inet.h>
#endif

#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_unistd
#include <unistd.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "utility.h"
#include "whod.h"
#include "events.h"
#include "editor.h"
#include "page.h"
#include "weather.h"
#include "fight.h"
#include "spell_util.h"
#include "modify.h"
#include "multiclass.h"
#include "comm.h"
#include "signals.h"
#include "board.h"
#include "util_str.h"
#include "act.h"
#include "recept.h"
#include "interp.h"
#include "util_mem.h"
#include "utils.h"
#include "ns.h"
#include "vnum.h"
#include "find.h"
#include "sblock.h"

#define MAX_NAME_LENGTH 15
#define MAX_HOSTNAME   256

#define STATE(d) ((d)->connected)

int maxdesc, avail_descs, real_avail_descs;
list_head descriptor_list;
int slow_death = 0;		/* Shut her down, Martha, she's sucking mud */
int goaway = 0;			/* clean shutdown */
int no_specials = 0;		/* Suppress ass. of special routines */
int no_pscan = 0;		// suppress scanning players at boot time
long Uptime;			/* time that the game has been up */

long bytes_written = 0;		/* total bytes written */
long bytes_read = 0;		/* total bytes read */

int pulse;

char **hostlist;
int numberhosts;

int tics = 0;        /* for extern checkpointing */

/* extern declaration for something that should be in stdlib.h... */
#ifdef __cplusplus
extern "C"
{
#endif
    int strcasecmp(const char* a, const char* b);
#ifdef __cplusplus
};
#endif

/* forward declarations */
int new_connection(int s);
int new_descriptor(int s);
int process_output(struct descriptor_data *t);
int process_input(struct descriptor_data *t);
void close_sockets(int s);
void close_socket(struct descriptor_data *d);
void flush_queues(struct descriptor_data *d);
void nonblock(int s);
void parse_name(struct descriptor_data *desc, char *arg);
void save_all(void);
void player_prompt(struct descriptor_data* point);
void mobile_prompt(struct descriptor_data* point);
void mortal_prompt(struct descriptor_data* point);
void immortal_prompt(struct descriptor_data* point);

/* ******************************************************************
*  general utility stuff (for local use)									 *
****************************************************************** */


int get_from_q(struct txt_q *queue, char *dest, int max)
{
	struct txt_block *tmp;
	int len;
	bool all = true;
	
 	/* Q empty? */
	if (!(tmp = queue->head))
		return(0);

	if((len = strlen(tmp->text + tmp->start)) > (max - 1))
	{
	    len = max - 1;
	    all = false;
	}
	
	strncpy(dest, tmp->text + tmp->start, len);
	dest[len] = 0;

	if(all)
	{
	    queue->head = tmp->next;
	    if(!queue->head)
		queue->tail = NULL;
	    
	    FREE(tmp->text);
	    FREE(tmp);
	}
	else
	    tmp->start += len;
	
	return(1);
}

void write_to_q(const char *txt, struct txt_q *queue)
{
	struct txt_block *n;

        if (!queue) {
	  log("Output message to non-existant queue");
	  return;
	}

	if(!txt)
	    return;
	
	CREATE(n, struct txt_block, 1);
	n->text = str_dup(txt);
	n->start = 0;

       	n->next = NULL;

	/* Q empty? */
	if (!queue->head)  {
		queue->head = queue->tail = n;
	} else	{
		queue->tail->next = n;
		queue->tail = n;
	}
}
		












/* Empty the queues before closing connection */
void flush_queues(struct descriptor_data *d)
{
	char dummy[MAX_STRING_LENGTH];

	while (get_from_q(&d->output, dummy, sizeof(dummy)));
	while (get_from_q(&d->input, dummy, sizeof(dummy)));
}


char *caret_fix(char *prev, char *curr)
{
    /* allows one to fix typo's using ^ just like in unix  -- CMP */

    char *replacer, buff[MAX_INPUT_LENGTH], *mark;

    if (*(++curr) == '^')	/* nothing to search for */
	return (0);

    if ((replacer = strchr(curr+1, '^')) != 0)
    {
	*replacer = '\0';	/* replace 2nd ^ with NULL */
	replacer++;

	if ((mark = strstr(curr, prev))	!= 0) /* find target */
	{
	    if(strlen(prev) - strlen(curr) + strlen(replacer) + 1
	       > MAX_INPUT_LENGTH)
		return (0);	/* make sure its not too long */
	    else
	    {
		strcpy(buff, mark + strlen(curr)); /* copy stuff after target to buff */
		strcpy(mark, replacer);
		strcat(mark, buff);
		return (prev);
	    }
	} else                                                  
	    return (0);
    } else
	return (0);
}     




/* ******************************************************************
*  socket handling							 *
****************************************************************** */




int init_socket(int port)
{
    int s, attempts, opt;
    char hostname[MAX_HOSTNAME+1];
    struct sockaddr_in sa;
    struct hostent *hp;
    int last_port = port + 10;

    bzero(&sa, sizeof(struct sockaddr_in));
    gethostname(hostname, MAX_HOSTNAME);
    if(!(hp = gethostbyname(hostname)))
    {
	perror("gethostbyname");
	exit(1);
    }

    sa.sin_family = hp->h_addrtype;

    if((s = socket(AF_INET, SOCK_STREAM, 0)) < 0)
    {
	perror("Init-socket");
	exit(1);
    }

#if 0
#if defined(SO_SNDBUF)
    opt = LARGE_BUFSIZE + GARBAGE_SPACE;
    if (setsockopt(s, SOL_SOCKET, SO_SNDBUF, (char *) &opt, sizeof(opt)) < 0) {
	perror("setsockopt SNDBUF");
	exit(1);
    }
#endif
#endif

#if defined(SO_REUSEADDR)
    opt = 1;
    if (setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (char *) &opt, sizeof(opt)) < 0) {
	perror("setsockopt REUSEADDR");
	exit(1);
    }
#endif

#if defined(SO_REUSEPORT)
    opt = 1;
    if(setsockopt(s, SOL_SOCKET, SO_REUSEPORT,
		  (char *) &opt, sizeof(opt)) < 0) 
    {
	perror("setsockopt REUSEPORT");
	exit(1);
    }
#endif

#if defined(SO_LINGER)
    {
	struct linger ld;

	ld.l_onoff = 0;
	ld.l_linger = 0;
	if (setsockopt(s, SOL_SOCKET, SO_LINGER, (char*)&ld, sizeof(ld)) < 0) 
	{
	    perror("setsockopt LINGER");
	    exit(1);
	}
    }
#endif

    for(last_port = port + 10 ; port < last_port ; ++port)
    {
	sa.sin_port = htons(port);
	for(attempts = 2 ; attempts >= 0 ; --attempts)
	{
	    if (bind(s, (struct sockaddr*) &sa, sizeof(sa)) == 0)	
	    {
		print_log("Using Port: %d", port);

		listen(s, 5);

		nonblock(s);
	      
		return(s);
	    }
	    perror("bind");
	    sleep(5);
	}
    }

    exit(1);

    return 0;
}





int new_connection(int s)
{
	struct sockaddr_in isa;
	/* struct sockaddr peer; */
	size_t i;
	int t;

	i = sizeof(isa);
	getsockname(s, (struct sockaddr*) &isa, &i);

	if ((t = accept(s, (struct sockaddr*) &isa, &i)) < 0)
	{
		perror("Accept");
		return(-1);
	}
	nonblock(t);

	return(t);
}

#ifndef HAVE_inet_ntoa
char* inet_ntoa(struct in_addr addr)
{
    static char buf[64];
    
    sprintf(buf,"%d.%d.%d.%d",
	    addr.S_un.S_un_b.s_b1,
	    addr.S_un.S_un_b.s_b2,
	    addr.S_un.S_un_b.s_b3,
	    addr.S_un.S_un_b.s_b4);
}
#endif

int new_descriptor(int s)
{
    int desc;
    size_t size;
    struct descriptor_data *newd;
    struct sockaddr_in sock;
  
    if ((desc = new_connection(s)) < 0)
	return (-1);

    if ((maxdesc + 1) >= avail_descs)
    {
	print_log("Debug Info: maxdesc=%d,avail descs=%d,desc=%d",
		  maxdesc,avail_descs,desc);
	write_to_descriptor(desc, "Sorry.. The game is full...\n\r");
	close(desc);
	return(0);
    }
    else if (desc > maxdesc)
	maxdesc = desc;
  
    /* find info */
    size = sizeof(sock);
    if (getpeername(desc, (struct sockaddr *) &sock, &size) < 0)
    {
	perror("getpeername");
	write_to_descriptor(desc, "Sorry.. I can't tell where you are...\n\r");
	close(desc);
	return 0;
    }
  
    CREATE(newd, struct descriptor_data, 1);
	
    /* init desc data */
    newd->descriptor = desc;
    newd->connected  = CON_NAME;
    newd->wait = 1;
    newd->prompt_timer = 0;
    *newd->buf = '\0';
    newd->str = 0;
    newd->showstr_head = 0;
    newd->showstr_point = 0;
    *newd->last_input= '\0';
    newd->output.head = NULL;
    newd->input.head = NULL;
    newd->character = 0;
    newd->snoop.snooping = 0;
    newd->snoop.snoop_by = 0;
    newd->hostname = 0;
    
    if(start_name_server(newd, &sock))
	return 0;
    
    /* prepend to list */
    list_push(&descriptor_list, &newd->link);

    SEND_TO_Q(greeting, newd);

    SEND_TO_Q("By what name do you wish to be known? ", newd);
    newd->input_fun = NULL;
  
    return(0);
}

int process_output(struct descriptor_data *t)
{
    char i[MAX_STRING_LENGTH + 1];

    if (t->prompt_timer < 0 && t->connected == CON_PLAYING)
	if (write_to_descriptor(t->descriptor, "\n\r") < 0)
	    return(-1);

    /* Cycle thru output queue */
    while (get_from_q(&t->output, i, sizeof(i)))	{  
	if ((t->snoop.snoop_by) && (t->snoop.snoop_by->desc)) {
	    write_to_q("% ",&t->snoop.snoop_by->desc->output);
	    write_to_q(i,&t->snoop.snoop_by->desc->output);
	}
	if (write_to_descriptor(t->descriptor, i))
	    return(-1);
    }

    return(1);
}


int write_to_descriptor(int desc, const char *txt)
{
    int sofar, thisround, total;
  
    total = strlen(txt);
    sofar = 0;
  
    do
    {
	thisround = write(desc, txt + sofar, total - sofar);
	if (thisround < 0)
	{
	    if (errno == EWOULDBLOCK)
		break;
	    perror("Write to socket");
	    return(-1);
	}
	sofar += thisround;
	bytes_written += thisround;
    } 
    while (sofar < total);
  
    return(0);
}

int process_input(struct descriptor_data *t)
{
    int sofar, thisround, begin, squelch, i, k, flag;
    char tmp[MAX_INPUT_LENGTH+2], buffer[MAX_INPUT_LENGTH + 60];

    sofar = 0;
    flag = 0;
    begin = strlen(t->buf);

    /* Read in some stuff */
    do
    {
	if ((thisround = read(t->descriptor, t->buf + begin + sofar,
			      MAX_STRING_LENGTH - (begin + sofar) - 1)) > 0)
	{
	    sofar += thisround;
	    bytes_read += thisround;
	}
	else
	    if (thisround < 0)
		if(errno != EWOULDBLOCK && errno != EAGAIN)
		{
		    perror("Read1 - ERROR");
		    return(-1);
		}
		else
		    break;
	    else
	    {
		slog ("EOF encountered - read() returned 0 bytes.");
		return (-1);
	    }
    }
    while (!ISNEWL(t->buf[begin + sofar - 1]));

    t->buf[begin + sofar] = 0;

    /* if no newline is contained in input, return without proc'ing */
    for (i = begin; !ISNEWL(t->buf[i]); i++)
	if (!t->buf[i])
	    return(0);

    /* input contains 1 or more newlines; process the stuff */
    for (i = 0, k = 0; t->buf[i];)
    {
	if (!ISNEWL(t->buf[i]) && !(flag = (k >= (MAX_INPUT_LENGTH - 2))))
	{
	    if(t->buf[i] == '\b') /* backspace */
	    {
		if (k)		      /* more than one char ? */
		    k--;
		i++;
	    }
	    else if (isascii(t->buf[i]) && isprint(t->buf[i]))
	    {
		tmp[k++] = t->buf[i++];
	    }
	    else
		i++;
	}
	else
	{
	    tmp[k] = 0;
	    if(*tmp == '!')
		strcpy(tmp,t->last_input);
	    else
		strcpy(t->last_input,tmp);

	    write_to_q(tmp, &t->input);
	    if(t->snoop.snoop_by)
	    {
		write_to_q("% ",&t->snoop.snoop_by->desc->output);
		write_to_q(tmp,&t->snoop.snoop_by->desc->output);
		write_to_q("\n\r",&t->snoop.snoop_by->desc->output);
	    }
	    if (flag)
	    {
		sprintf(buffer,
			"Line too long. Truncated to:\n\r%s\n\r", tmp);
		if (write_to_descriptor(t->descriptor, buffer) < 0)
		    return(-1);

		/* skip the rest of the line */
		for (; !ISNEWL(*(t->buf + i)); i++);
	    }

	    /* find end of entry */
	    for (; ISNEWL(*(t->buf + i)); i++);
	    /* squelch the entry from the buffer */
	    for (squelch = 0;; squelch++)
		if ((*(t->buf + squelch) =
		     *(t->buf + i + squelch)) == '\0')
		    break;
	    k = 0;
	    i = 0;
	}
    }
    return(1);
}

void close_sockets(int s)
{
    struct descriptor_data* desc;
    
    log("Closing all sockets.");

    EACH_DESCRIPTOR(d_iter, desc)
    {
	close_socket(desc);
    }
    END_ITER(d_iter);

    close(s);
}





void close_socket(struct descriptor_data *d)
{
    char buf[100];

    if (!d) return;
  
    /* remove from the list early so we don't put stuff in our queue
     * if we wind up calling "log" */
    list_delete(&descriptor_list, &d->link);

    close(d->descriptor);
    flush_queues(d);
    if (d->descriptor == maxdesc)
	--maxdesc;
  
    /* Forget snooping */
    if (d->snoop.snooping)
	d->snoop.snooping->desc->snoop.snoop_by = 0;
  
    if (d->snoop.snoop_by)
    {
	send_to_char("Your victim is no longer among us.\n\r",
		     d->snoop.snoop_by);
	d->snoop.snoop_by->desc->snoop.snooping = 0;
    }
  
    if (d->character)
    {
	if (d->connected == CON_PLAYING)	
	{
	    connected--;
	
	    if(d->character->in_room == ROOM_WOMB)
	    {
		set_descriptor(d->character, 0);
		extract_char(d->character);
	    }
	    else
	    {
		act("$n has lost $s link.", TRUE, d->character, 0, 0, TO_ROOM);
		print_log("Closing link to: %s.",
			  GET_REAL_NAME(d->character));
		if (IS_GOD(d->character))
		    d->character->invis_level = GET_TRUST(d->character);
		else
		    d->character->invis_level = 1;
		do_save(d->character, "", 0);
		set_descriptor(d->character, 0);
		if(d->character->board)
		    d->character->board->done();
	    }
	}
	else
	{
	    sprintf(buf, "Losing player: %s",
		    d->character->name ?
		    GET_REAL_NAME(d->character) : "unnamed");
	    slog(buf);
	    WriteToImmort(buf, d->character->invis_level);
	    set_descriptor(d->character, 0);
	    extract_char(d->character);
	}
    }
  
    if (d->showstr_head)
	FREE(d->showstr_head);
    
    ss_free(d->hostname);

    FREE(d);
}





void nonblock(int s)
{
    if (fcntl(s, F_SETFL, FNDELAY) == -1)
    {
	perror("Noblock");
	exit(1);
    }
}







/* ****************************************************************
*	Public routines for system-to-player-communication	  *
**************************************************************** */



void send_to_char(const char *messg, struct char_data *ch)
{
  if (ch)
     if (ch->desc && messg)
       	write_to_q(messg, &ch->desc->output);
}


void save_all(void)
{
    struct descriptor_data *i;

    EACH_DESCRIPTOR(d_iter, i)
    {
	if (i->character)
	{
	    SaveChar(NULL, i->character, AUTO_RENT, TRUE);
	}
    }
    END_ITER(d_iter);
}

void send_to_all_regardless(const char *messg)
{
    struct descriptor_data *i;

    if (messg)
    {
	EACH_DESCRIPTOR(d_iter, i)
	{
	    if (i->connected == CON_PLAYING)
		write_to_q(messg, &i->output);
	}
	END_ITER(d_iter);
    }
}

void send_to_all(const char *messg)
{
    struct descriptor_data *i;

    if (messg)
    {
	EACH_DESCRIPTOR(d_iter, i)
	{
	    if (i->connected == CON_PLAYING)
		if(!IS_WRITING(i->character))
		    write_to_q(messg, &i->output);
	}
	END_ITER(d_iter);
    }
}


void send_to_indoor(const char *messg)
{
    struct descriptor_data *i;
   
    if (messg)
    {
	EACH_DESCRIPTOR(d_iter, i)
	{
	    if (i->connected == CON_PLAYING)
		if (!OUTSIDE(i->character) && !IS_WRITING(i->character))
		    write_to_q(messg, &i->output);
	}
	END_ITER(d_iter);
    }
}

void send_to_outdoor(const char *messg)
{
    struct descriptor_data *i;

    if (messg)
    {
	EACH_DESCRIPTOR(d_iter, i)
	{
	    if (i->connected == CON_PLAYING)
		if (OUTSIDE(i->character) && !IS_WRITING(i->character))
		    write_to_q(messg, &i->output);
	}
	END_ITER(d_iter);
    }
}


void send_to_except(const char *messg, struct char_data *ch)
{
    struct descriptor_data *i;

    if (messg)
    {
	EACH_DESCRIPTOR(d_iter, i)
	{
	    if (ch->desc != i && i->connected == CON_PLAYING
		&& !IS_WRITING(i->character))
		write_to_q(messg, &i->output);
	}
	END_ITER(d_iter);
    }
}



void send_to_room(const char *messg, int room)
{
	struct char_data *i;
	
	if (messg)
	  for (i = real_roomp(room)->people; i; i = i->next_in_room)
	    if (i->desc && !IS_WRITING(i))
	      write_to_q(messg, &i->desc->output);
      }




void send_to_room_except(const char *messg, int room, struct char_data *ch)
{
  struct char_data *i;
  
  if (messg)
    for (i = real_roomp(room)->people; i; i = i->next_in_room)
      if (i != ch && i->desc && !IS_WRITING(i))
	write_to_q(messg, &i->desc->output);
}

void send_to_room_except_two
  (const char *messg, int room, struct char_data *ch1, struct char_data *ch2)
{
  struct char_data *i;
  
  if (messg)
    for (i = real_roomp(room)->people; i; i = i->next_in_room)
      if (i != ch1 && i != ch2 && i->desc && !IS_WRITING(i))
	write_to_q(messg, &i->desc->output);
}



/* higher-level communication */
void expand_act(struct char_data* to, const char* str, char* buf,
		struct char_data* ch, struct obj_data* obj, void* vict_obj)
{
    const char* strp;
    char* point;
    char* i;
    struct char_data* vict = (struct char_data*) vict_obj;
    struct obj_data* obj2 = (struct obj_data*) vict_obj;
    
    for (strp = str, point = buf ; *strp ; strp++)
    {
	if (*strp == '$')
	{
	    switch(*++strp)
	    {
	    case 'n':
		i = ch ? (ch == to ? "you" : PERS(ch, to)) : "<VOID>";
		break;
	    case 'N': 
		i = vict ? (vict == to ? "you" : PERS(vict, to)) : "<VOID>";
		break;
	    case 'm':
		i = ch ? (ch == to ? "you" : HMHR(ch)) : "<VOID>";
		break;
	    case 'M': 
		i = vict ? (vict == to ? "you" : HMHR(vict)) : "<VOID>";
		break;
	    case 's':
		i = ch ? (ch == to ? "your" : HSHR(ch)) : "<VOID>";
		break;
	    case 'S':
		i = vict ? (vict == to ? "your" : HSHR(vict)) : "<VOID>";
		break;
	    case 'e':
		i = ch ? (ch == to ? "you" : HSSH(ch)) : "<VOID>";
		break;
	    case 'E': 
		i = vict ? (vict == to ? "you" : HSSH(vict)) : "<VOID>";
		break;
	    case 'o':
		i = obj ? OBJN(obj, to) : "<VOID>";
		break;
	    case 'O': 
		i = obj2 ? OBJN(obj2, to) : "<VOID>";
		break;
	    case 'p':
		i = obj ? OBJS(obj, to) : "<VOID>";
		break;
	    case 'P':
		i = obj2 ? OBJS(obj2, to) : "<VOID>";
		break;
	    case 'a':
		i = obj ? SANA(obj) : "<VOID>";
		break;
	    case 'A': 
		i = obj2 ? SANA(obj2) : "<VOID>";
		break;
	    case 'T':
		i = vict_obj ? (char *) vict_obj : "<VOID>";
		break;
	    case 'F':
		i = vict_obj ? fname((char *) vict_obj) : "<VOID>";
		break;
	    case '$':
		i = "$"; 
		break;
	    default:
		{
		    print_log("Illegal $-code to act(): %c\n%s",
			    *strp, str);
		    i = "";
		}
		break;
	    }
	  
	    while(*i)
		*point++ = *i++;
	}
	else
	    *point++ = *strp;
    }

    *point = 0;
    
    buf[0] = UPPER(buf[0]);
}

void act_to_char(struct char_data* to, const char* str, int hide_invisible,
		 struct char_data* ch, struct obj_data* obj, void* vict_obj)
{
    char buf[256];

    if(!to || !to->desc ||
       (hide_invisible && !CAN_SEE(to, ch)) ||
       !AWAKE(to) || IS_WRITING(to))
	return;

    expand_act(to, str, buf, ch, obj, vict_obj);

    strcat(buf, "\n\r");

    send_to_char(buf, to);
}

void act(const char *str, int hide_invisible, struct char_data *ch,
	 struct obj_data *obj, void *vict_obj, int type)
{
    struct room_data* rp = 0;
    struct char_data* to;
    char buf[256];
    int subtype;
    
    if(!str || !*str)
	return;
    
    if(ch == (struct char_data*) vict_obj)
    {
	if(type & (ACT_TO_CHAR|ACT_TO_VICT))
	    act_to_char(ch, str, hide_invisible, ch, obj, vict_obj);
    }
    else
    {
	if(type & ACT_TO_CHAR)
	    act_to_char(ch, str, hide_invisible, ch, obj, vict_obj);

	if(type & ACT_TO_VICT)
	    act_to_char((struct char_data*) vict_obj, str, hide_invisible,
			ch, obj, vict_obj);
    }

    if(type & ACT_TO_ROOM)
    {
	if((rp = real_roomp(ch->in_room)) == NULL)
	{
	    act("$n acting in non-existent room",
		TRUE, ch, NULL, NULL, TO_LOG);
	    return;
	}
	for(to = rp->people ; to ; to = to->next_in_room)
	{
	    if((to != ch) && (to != (struct char_data*) vict_obj))
		act_to_char(to, str, hide_invisible, ch, obj, vict_obj);
	}
    }

    if((subtype = (type & (ACT_TO_ZONE|ACT_TO_WORLD|ACT_TO_IMMORT))) != 0)
    {
	int zone = -1;

	if((subtype & ACT_TO_ZONE) && (rp = real_roomp(ch->in_room)) != 0)
	    zone = rp->zone;

	if(subtype == ACT_TO_ZONE)
	{
	    struct char_data*	to;
	    
#if 0
    {
	struct room_data*	_rp = real_roomp(ch->in_room);
	struct zone_data*	_zp = &zone_table[_rp->zone];
	int			_room;
	
	for(_room = _zp[-1].top + 1 ; _room < _zp[0].top ; _room++)
	{
	    struct char_data*	_nch;
	    
	    if((_rp = real_roomp(_room)) != NULL)
	    {
		_nch = _rp->people;
		while(_nch)
		{
		    to = _nch;
		    _nch = _nch->next_in_room;
		    
		    if(to->in_room != ch->in_room &&
		       to != ch &&
		       to != (struct char_data*) vict_obj)
			act_to_char(to, str, hide_invisible, 
				    ch, obj, vict_obj);
		}
	    }
	}
    }

#else
	    CHAR_IN_ZONE(ch->in_room, to)
	    {
		if(to->in_room != ch->in_room &&
		   to != ch &&
		   to != (struct char_data*) vict_obj)
		    act_to_char(to, str, hide_invisible, ch, obj, vict_obj);
	    }
	    END_CIZ;
#endif

	}
	else
	{
	    EACH_CHARACTER(c_iter, to)
	    {
		/* if this is for mortals, elminate the inappropriate ones */
		if(type & (ACT_TO_WORLD|ACT_TO_ZONE))
		{
		    /* exclude char and victim, they've already seen it if
		       appropriate */
		    if((to == ch) || (to == (struct char_data*) vict_obj))
			continue;

		    /* exclude room, it's already been done if appropriate */
		    if(to->in_room == ch->in_room)
			continue;
	    
		    /* if zone shouldn't see it, exclude zone */
		    if(!(type & ACT_TO_ZONE))
		    {
			rp = real_roomp(ch->in_room);
			if(zone == (rp ? rp->zone : -1))
			    continue;
		    }
		}

		if((type & ACT_TO_IMMORT) && !IS_IMMORTAL(to))
		    continue;
	    
		/* if we got this far, they might as well see it */
		act_to_char(to, str, hide_invisible, ch, obj, vict_obj);
	    }
	    END_AITER(c_iter);
	}
	
    }

    if(type & ACT_TO_LOG)
    {
	expand_act(ch, str, buf, ch, obj, vict_obj);
	slog(buf);
    }
}

void sub_write_to_char(char_data *ch, char *tokens[],
		       game_data *otokens[], char type[])
{
    string_block sb;
    int i;
    
    for (i = 0; tokens[i + 1]; i++)
    {
	sb.append(tokens[i]);

	switch (type[i])
	{
	case '~':
	    if (!otokens[i])
		sb.append("someone");
	    else if (otokens[i] == ch)
		sb.append("you");
	    else
		sb.append(PERS((char_data *) otokens[i], ch));
	    break;

	case '@':
	    if (!otokens[i])
		sb.append("someone's");
	    else if (otokens[i] == ch)
		sb.append("yours");
	    else
	    {
		sb.append(PERS((char_data *) otokens[i], ch));
		sb.append("'s");
	    }
	    break;

	case '^':
	    if (!otokens[i] || !CAN_SEE(ch, (char_data *) otokens[i]))
		sb.append("its");
	    else if (otokens[i] == ch)
		sb.append("your");
	    else
		sb.append(HSHR((char_data *) otokens[i]));
	    break;
		
	case '&':
	    if (!otokens[i] || !CAN_SEE(ch, (char_data *) otokens[i]))
		sb.append("it");
	    else if (otokens[i] == ch)
		sb.append("you");
	    else
		sb.append(HSSH((char_data *) otokens[i]));
	    break;
	    
	case '*':
	    if (!otokens[i] || !CAN_SEE(ch, (char_data *) otokens[i]))
		sb.append("it");
	    else if (otokens[i] == ch)
		sb.append("you");
	    else
		sb.append(HMHR((char_data *) otokens[i]));
	    break;

	case '`':
	    if (!otokens[i])
		sb.append("something");
	    else
		sb.append(OBJS(((obj_data *) otokens[i]), ch));
	    break;
	}
    }

    sb.append(tokens[i]);
    sb.append("\n\r");
    sb.page_string(ch);
}


#define SEND_OKAY(to) ((to) && (to)->desc && \
		       (AWAKE(to) || IS_SET(targets, TO_SLEEP)) && \
		       !IS_WRITING(to))

void sub_write(char *arg, char_data *ch, byte find_invis, byte targets)
{
    char str[MAX_INPUT_LENGTH * 2];
    char type[MAX_INPUT_LENGTH], name[MAX_INPUT_LENGTH];
    char *tokens[MAX_INPUT_LENGTH], *s, *p;
    game_data *otokens[MAX_INPUT_LENGTH];
    obj_data *obj;
    int i, tmp;

    if (!arg)
	return;
    
    tokens[0] = str;
    
    for (i = 0, p = arg, s = str; *p;)
    {
	switch (*p)
	{
	case '~':
	case '@':
	case '^':
	case '&':
	case '*':
	    /* get char_data, move to next token */
	    type[i] = *p;
	    *s = '\0';
	    p = any_one_name(++p, name);
	    otokens[i] =
		find_invis ? get_char_not_wizinvis(name) :
		  get_char_room_vis(ch, name);
	    tokens[++i] = ++s;
	    break;
	    
	case '`':
	    /* get obj_data, move to next token */
	    type[i] = *p;
	    *s = '\0';
	    p = any_one_name(++p, name);
	    otokens[i] =
		find_invis ? (obj = get_obj(name)) :
		    ((obj = get_obj_in_list_vis(ch, name,
			       real_roomp(ch->in_room)->contents)) ? obj :
		     (obj = get_object_in_equip_vis(ch, name,
						    ch->equipment, &tmp)) ?
		     obj :
		     (obj = get_obj_in_list_vis(ch, name, ch->carrying)));
	    otokens[i] = obj;
	    tokens[++i] = ++s;
	    break;

	case '\\':
	    p++;
	    *s++ = *p++;
	    break;
	    
	default:
	    *s++ = *p++;
	}
    }

    *s = '\0';
    tokens[++i] = NULL;
    
    if (IS_SET(targets, TO_CHAR) && SEND_OKAY(ch))
	sub_write_to_char(ch, tokens, otokens, type);

    if (IS_SET(targets, TO_ROOM))
	for (char_data *to = real_roomp(ch->in_room)->people;
	     to; to = to->next_in_room)
	    if (to != ch && SEND_OKAY(to))
		sub_write_to_char(to, tokens, otokens, type);
}

void immortal_prompt(struct descriptor_data* point)
{
    struct char_data* ch = point->character;
    struct room_data* rm = real_roomp(ch->in_room);
    char promptbuf[80], *prompt;
    
    prompt = promptbuf;
    *prompt = 0;
    
    if(GET_HIT(point->character) < GET_MAX_HIT(point->character)) {
	if (CheckColor(point->character))
	    sprintf(prompt, "%sH:%d%s ",
		    ANSI_RED, GET_HIT(point->character), ANSI_NORMAL);
	else
	    sprintf(prompt, "H:%d ", GET_HIT(point->character));
	prompt += strlen(prompt);
    }

    if (CheckColor(point->character)) {
	sprintf(prompt, "%sR:%ld%s I:%d %c> ",
		ANSI_BLUE, rm->number, ANSI_NORMAL,
		ch->invis_level,
		IS_SET(ch->flags, PLR_STEALTH) ? 'S' : 's');
    } else {
	sprintf(prompt, "R:%ld I:%d %c> ",
		rm->number,
		ch->invis_level,
		IS_SET(ch->flags, PLR_STEALTH) ? 'S' : 's');
    }

    write_to_descriptor(point->descriptor, promptbuf);
}

void mortal_prompt(struct descriptor_data* point)
{
    struct char_data* ch = point->character;
    char promptbuf[80];
    char* prompt;
    int display;

    display = IS_SET(ch->flags, PLR_DISPLAY);

    prompt = promptbuf;
    *prompt = 0;
    
    if(display || (GET_HIT(ch) < GET_MAX_HIT(ch)))
    {
	if(CheckColor(ch))
	    sprintf(prompt, "%sH:%d%s ", ANSI_RED, GET_HIT(ch), ANSI_NORMAL);
	else
	    sprintf(prompt, "H:%d ", GET_HIT(ch));
	prompt += strlen(prompt);
    }

    if(display || (GET_MANA(ch) < GET_MAX_MANA(ch)))
    {
	if(CheckColor(ch))
	    sprintf(prompt, "%sM:%d%s ",
		    ANSI_VIOLET, GET_MANA(ch), ANSI_NORMAL);
	else
	    sprintf(prompt, "M:%d ", GET_MANA(ch));
	prompt += strlen(prompt);
    }

    if(display || (GET_MOVE(ch) < GET_MAX_MOVE(ch)))
    {
	if(CheckColor(ch))
	    sprintf(prompt, "%sV:%d%s ", ANSI_CYAN, GET_MOVE(ch), ANSI_NORMAL);
	else
	    sprintf(prompt, "V:%d ", GET_MOVE(ch));
	prompt += strlen(prompt);
    }

    strcpy(prompt, "> ");
    
    write_to_descriptor(point->descriptor, promptbuf);
}

void mobile_prompt(struct descriptor_data* point)
{
    struct char_data* ch = point->character;
    char promptbuf[80];

    sprintf(promptbuf,"*H:%d V:%d> ",
	    ch->hit,
	    ch->move);

    write_to_descriptor(point->descriptor, promptbuf);
}    

void player_prompt(struct descriptor_data* point)
{
    struct char_data* ch = point->character;
    
    if(!IS_SET(ch->flags, PLR_COMPACT))
	if (write_to_descriptor(point->descriptor, "\n\r") < 0)
	    return;

    if(IS_GOD(ch))
	immortal_prompt(point);
    else if(IS_PC(ch))
	mortal_prompt(point);
    else
	mobile_prompt(point);
}



void check_idling(struct char_data *ch)
{
    struct descriptor_data* d;
    
    if(++ch->timer > 27)
    {
	struct obj_cost cost;
	int res;

	if(ch->in_room == ROOM_STORAGE)
	    return;
	
	res = OfferChar(NULL, ch, &cost, AUTO_RENT, FALSE);
	
	if((res == -1) || SaveChar(NULL, ch, AUTO_RENT, FALSE))
	{
	    print_log("%s just failed an autosave, we'll try again",
		      GET_REAL_NAME(ch));
	}
	else
	{
	    switch(res)
	    {
	    case 0:
		print_log("autorent: %s  offer: %d",
			  GET_REAL_NAME(ch), cost.total_cost);
		break;

	    case 1:

		print_log("autorent: %s  offer: %d  gold: %ld",
			  GET_REAL_NAME(ch), cost.total_cost,
			  PLUNDER_BANK ? 
			  GET_BANK(ch) + GET_GOLD(ch) : GET_GOLD(ch)
			  );
		break;

	    case 2:
		print_log("autorent: %s  offer: %d  items: %d",
			  GET_REAL_NAME(ch), cost.total_cost,
			  cost.no_carried);
		break;
	    }

	    drop_unrented(ch);

	    d = ch->desc;
		
	    extract_char(ch);

	    if(d)
		close_socket(d);			      
	}
    }
    else if(ch->timer > 7 &&
	    ch->in_room != ROOM_VOID &&
	    ch->in_room != ROOM_STORAGE &&
	    ch->in_room != ROOM_COMBAT_STORAGE)
    {
	if(ch->in_room == ROOM_WOMB && !ch->desc)
	    extract_char(ch);
	else
	{
	    ch->was_in_room = ch->in_room;
	    stop_fighting(ch);
	    do_save(ch, "", 0);
	    act("$n disappears into the void.", TRUE, ch, 0, 0, TO_ROOM);
	    send_to_char("You have been idle, and are pulled into a void.\n\r",
			 ch);
	    char_from_room(ch);
	    char_to_room(ch, ROOM_VOID);	/* Into room number 1 */
	}
    }
}
