
#include "config.h"

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#include "structs.h"
#include "db.h"
#include "utils.h"
#include "comm.h"
#include "utility.h"
#include "util_str.h"
#include "util_mem.h"
#include "siteban.h"
#include "interp.h"

void do_wizlock(struct char_data *ch, char *argument, int cmd)
{
    FILE *fp;
    char *test;
    int a, length, b, i;
    char buf[MAX_INPUT_LENGTH];

    /* 4 commands */
    /* all,  add (place),  list,  rem  (place) */

    /*
     **  get first piece..
     */

    argument = one_argument(argument, buf);
    if (!*buf) 
    {
	send_to_char(
		     "Wizlock {<lev>|all|off|add <host>|rem <host>|list}\n\r",
		     ch);
	return;
    }

    if(isdigit(*buf))
    {
	WizLock = atoi(buf);
	if(WizLock > MAX_TRUST)
	    WizLock = MAX_TRUST;
	print_log("WizLock is now %d", WizLock);
    }
    else if (is_abbrev(buf, "all")) 
    {
	if (WizLock) 
	{
	    send_to_char("Its already on!\n\r", ch);
	}
	else
	{
	    WizLock = 1;
	    print_log("WizLock is now %d", WizLock);
	}
    }
    else if (is_abbrev(buf, "off")) 
    {
	if (!WizLock) 
	{
	    send_to_char("Its already off!\n\r", ch);
	}
	else
	{
	    log("WizLock is now off.");
	    WizLock = 0;
	}
    }
    else if(SITELOCK)
    {
	if (is_abbrev(buf, "add")) 
	{
	    argument = one_argument(argument,buf);
	    if (!*buf) 
	    {
		send_to_char("Wizlock add <host_name>\n\r", ch);
		return;
	    }
	    length = strlen(buf);
	    if ((length <= 3) || (length >= 30)) 
	    {
		send_to_char("Host is too long or short, please try again\n\r", ch);
		return;
	    } 
	    for( a = 0 ; a < numberhosts ; a++) 
	    {
		if (strncmp(hostlist[a],buf,length) == 0) 
		{
		    send_to_char("Host is already in database\n\r", ch);
		    return;
		}
	    }
	    hostlist[numberhosts] = str_dup(buf);
	    print_log("%s has added host %s to the access denied list.",
		      GET_NAME(ch),hostlist[numberhosts]);
	    numberhosts++;

	    if(!(fp=fopen(BAN_FILE, "wb"))) 
	    {
		perror("do_wizlock (BAN_FILE)");
		exit(0);
	    } 
	    for(i=0; i<numberhosts; i++)
		fprintf(fp, "%s\n", hostlist[i]);
	    fclose(fp);

	    return;

	}
	else if (is_abbrev(buf, "rem")) 
	{
	    if (numberhosts < 0) 
	    {
		send_to_char("Host list is empty.\n\r", ch);
		return;
	    }

	    for(test = argument; *test && isspace(*test) ; test++);
	    if (!*test) 
	    {
		send_to_char("Wizlock rem <host_name>\n\r", ch);
		return;
	    }
	    argument = test;

	    argument = one_argument(argument, buf);

	    if (!*buf) 
	    {
		send_to_char("Wizlock rem <host_name>\n\r", ch);
		return;
	    }

	    length = strlen(buf);
	    if ((length <= 3) || (length >= 30)) 
	    {
		send_to_char("Host length is bad, please try again\n\r", ch);
		return;
	    }
 
	    for( a = 0 ; a < numberhosts ; a++) 
	    {
		if (strncmp(hostlist[a],buf,length) == 0) 
		{
		    print_log("%s has removed host %s from the access denied list.",
			      GET_NAME(ch),hostlist[a]);
		    FREE(hostlist[a]);
		    for( b = a ; b < numberhosts - 1 ; b++) 
			hostlist[b] = hostlist[b + 1];
		    numberhosts--;
		    if(!(fp=fopen(BAN_FILE, "wb"))) 
		    {
			perror("do_wizlock (BAN_FILE)");
			exit(0);
		    }
		    for(i=0; i<numberhosts; i++)
			fprintf(fp, "%s\n", hostlist[i]);
		    fclose(fp);
		    return;
		}
	    }
	    send_to_char("Host is not in database\n\r", ch);
	    return;

	}
	else if (is_abbrev(buf, "list")) 
	{
	    if (numberhosts <= 0) 
	    {
		send_to_char("Host list is empty.\n\r", ch);
		return;
	    }

	    for( a = 0 ; a < numberhosts ; a++) 
	    {
		print_ch(ch,"Host: %s\n",hostlist[a]);
	    }
	    return;

	}
	else 
	{
	    send_to_char("Wizlock {all | add <host> | rem <host> | list}\n\r", ch);
	    return;
	}
    }
}

void boot_bans(void)
{
    FILE*	fp;
    int		a;
    
    if(SITELOCK)
    {
	char	buf[MAX_STRING_LENGTH];

	log("Blanking denied hosts.");
	
	CREATE(hostlist, char*, MAX_BAN_HOSTS);
	numberhosts = 0;
	if(!(fp=fopen(BAN_FILE, "rb"))) {
	    perror(BAN_FILE);
	    exit(0);
	}
	a = 0;
	while(fgets(buf, sizeof(buf), fp))
	{
	    char* ptr = strchr(buf, '\n');
	    if(ptr)
		*ptr = 0;
	    if(a >= MAX_BAN_HOSTS)
	    {
		print_log("Max banned hosts exceeded\n");
		break;
	    }
	    if(buf[0])
		hostlist[a++] = str_dup(buf);
	}
	
	fclose(fp);       
	numberhosts = a;
	print_log("Number of denied hosts: %d", numberhosts);
    }
}

void kill_bans(void)
{
    FREE(hostlist);
}

bool BanCheck(struct descriptor_data* desc)
{
    /* determine if the site is banned */
    if(SITELOCK)
    {
	char*	temphost;
	char	tempbuf[256];
	
	int	a;
	
	if(!(temphost = strchr(ss_data(desc->hostname), '@')))
	    temphost = ss_data(desc->hostname);

	for(a = 0 ; a < numberhosts ; a++)
	{
	    if (wildcmp(hostlist[a], temphost)) 
	    {
		write_to_descriptor(desc->descriptor,
				    "Your site has been banned.\n\r");
		print_slog(tempbuf,
"Host (%s) denied, under restriction (%s)", temphost, hostlist[a]);
		close_socket(desc);
		return true;
	    }
	} 
    }
    
    return false;
}
