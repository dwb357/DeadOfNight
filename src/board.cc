/*
*  $Author: egreen $
*  $Date: 1996/03/26 08:13:45 $
*  $Revision: 1.9 $
*/

#include "config.h"

#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <time.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "comm.h"
#include "db.h"
#include "board.h"
#include "multiclass.h"
#include "utility.h"
#include "modify.h"
#include "handler.h"
#include "util_str.h"
#include "util_mem.h"
#include "utils.h"
#include "find.h"
#include "vnum.h"

/* forward declarations */
#define READ_BOARD	0
#define WRITE_BOARD	1
#define REMOVE_BOARD	2

int board(struct char_data *targ, struct char_data *ch,
	  OccurType type, int cmd, char *arg);

int check_board_limits(struct char_data *ch, struct Board *b, int cmd);
void board_load_board(struct Board *b);
int board_show_board(struct obj_data* board, struct char_data *ch,
		     char *arg, struct Board *b);
void board_write_msg(struct char_data *ch, char *arg, struct Board *b);
int board_display_msg(struct char_data *ch, char *arg, struct Board *b);
int board_remove_msg(struct char_data *ch, char *arg, struct Board *b);
void board_fix_long_desc(struct Board *b);
void error_log(const char *str);
void board_reset_board(struct Board *b);


void OpenBoardFile(struct Board *b);

struct Board *board_list;

const struct board_limit
{
    int		board;
    int		read;
    int		write;
    int		remove;
}
board_limits[] =
{ 
    /* -1 means read/write/removable by mortals */
    /* #		read        write       remove  */
    { BOARD_IMP,	TRUST_LORD, TRUST_LORD, TRUST_LORD}, /* imp board    */
    { BOARD_PC,		-1,		-1,	    0},	     /* pc board     */
    { BOARD_QUEST,	-1,		-1,	    0},	     /* quest board  */
    { BOARD_WIZ,	 0,        	 0,         0},	     /* wiz board    */
    { BOARD_MORTAL,	-1,         	-1,         0},	     /* mortal board */
    { -1 }
};

int check_board_limits(struct char_data *ch, struct Board *b, int cmd)
{
   int onum;
   const struct board_limit*	limit;

   onum = virt_object(b->Rnum);
   
   for(limit = board_limits ; limit->board > 0 ; limit++)
       if(onum == limit->board)
       {
	   int	min = 0;
	   
	   switch(cmd)
	   {
	   case READ_BOARD:     min = limit->read;	break;
	   case WRITE_BOARD:    min = limit->write;	break;
	   case REMOVE_BOARD:	min = limit->remove;	break;
	   }
	   
	   if ((min != -1) &&
	       (!IS_GOD(ch) || (GET_TRUST(ch) < min)))
	   {
	       send_to_char(
"Using this board in that fashion is beyond your comprehension.\n\r", ch);
	       return(TRUE);
	   }
	   else
	       return(FALSE);
       }
   return FALSE;
}

void InitBoards(void)
{
    /*
     **  this is called at the very beginning, like shopkeepers
     */
    board_list = 0;
}

void kill_boards(void)
{
    struct Board*	board;

    while((board = board_list))
    {
	board_list = board->next;
	board_reset_board(board);
	FREE(board);
    }
}

struct Board* InitABoard( struct obj_data *obj)
{
    struct Board *next, *tmp;
  
    if (board_list)
    {
	/*
	 **  try to match a board with an existing board in the game
	 */
	for (tmp = board_list; tmp; tmp = tmp->next)
	{
	    if (tmp->Rnum == obj->item_number)
		return tmp;
	}
    }
  
    CREATE(next, struct Board, 1);
  
    next->Rnum = obj->item_number;
  
    sprintf(next->filename, "%d.messages", ObjVnum(obj));

    OpenBoardFile(next);
  
    board_load_board(next);
  
    /*
     **  add our new board to the beginning of the list
     */
  
    tmp = board_list;
    next->next = tmp;
    board_list = next;
  
    fclose(next->file);

    return next;
}

void OpenBoardFile(struct Board *b)
{
    b->file = fopen(b->filename, "r+");
  
    if (!b->file) {
	perror("OpenBoardFile(fopen)");
    }
}

struct Board *FindBoard(struct obj_data* o)
{
    struct Board *nb;
  
    for (nb = board_list; nb; nb = nb->next)
    {
	if (nb->Rnum == o->item_number)
	    return(nb);
    }

    return InitABoard(o);
}

int board(struct obj_data *targ, struct char_data *ch,
	  OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    struct Board *nb;

    if(type != occurCommand)
	return FALSE;
    
    switch(cmd)
    {
    case 15:
    case 149:
    case 63:
    case 66:
	break;

    default:
	return FALSE;
    }
    
    if(!(nb = FindBoard(targ)))
	return FALSE;
    
    if (!ch->desc)
	return(FALSE); 
  
    switch (cmd) {
    case 15:			/* look */
	return(board_show_board(targ, ch, (char *) arg, nb));
    case 149:			/* write */
	board_write_msg(ch, (char *) arg, nb);
	return 1;
    case 63:			/* read */
	return(board_display_msg(ch, (char *) arg, nb));
    case 66:			/* remove */
	return(board_remove_msg(ch, (char *) arg, nb));
    }

    return FALSE;
}


void board_write_msg(struct char_data *ch, char *arg, struct Board *b) 
{
    long ct;
    char *tmstr;

    if(check_board_limits(ch, b, WRITE_BOARD))
      return;

    if (b->msg_num > MAX_MSGS - 1) {
	send_to_char("The board is full already.\n\r", ch);
	return;
    }
  
    if (b->writer) {
	send_to_char("Sorry, but someone has stolen the pen.. wait a few minutes.\n\r",ch);
	return;
    }
  
    /* skip blanks */
  
    for(; isspace(*arg); arg++);
  
    if (!*arg) {
	send_to_char("We must have a headline!\n\r", ch);
	return;
    }
  
    b->writer = ch;
    ch->board = b;
  
    ct = time(0);
    tmstr = ctime(&ct);
    tmstr += 4;
    tmstr[12] = 0;

    /* +7 is for a space and '()' around the character name and the " > ". */
    CREATE(b->head[b->msg_num], char,
	   strlen(arg) + strlen(GET_REAL_NAME(ch)) + strlen(tmstr) + 8);
  
  
    sprintf(b->head[b->msg_num], "/%s - %s/  %s",tmstr,GET_REAL_NAME(ch),arg);
    b->msgs[b->msg_num] = NULL;
  
    send_to_char("Write your message. Terminate with an @ at the beginning.\n\r \
	of a blank line.\n\r\n\r", ch);
    act("$n starts to write a message.", TRUE, ch, 0, 0, TO_ROOM);
  
    ch->desc->str = &b->msgs[b->msg_num];
    ch->desc->max_str = MAX_MESSAGE_LENGTH;
  
    b->msg_num++;
}


int board_remove_msg(struct char_data *ch, char *arg, struct Board *b) 
{
    int ind, msg;
    char buf[256], number[MAX_INPUT_LENGTH];
  
    one_argument(arg, number);
    
    if (check_board_limits(ch, b, REMOVE_BOARD))
       return(0);

    if (!*number || !isdigit(*number))
	return(0);
    if (!(msg = atoi(number))) return(0);
    if (!b->msg_num) {
	send_to_char("The board is empty!\n\r", ch);
	return(1);
    }
    if (msg < 1 || msg > b->msg_num) {
	send_to_char("That message exists only in your imagination..\n\r",
		     ch);
	return(1);
    }
  
    ind = msg - 1;
    FREE(b->head[ind]);
    if (b->msgs[ind] && *b->msgs[ind])
	FREE(b->msgs[ind]);
    for (; ind < b->msg_num -1; ind++) {
	b->head[ind] = b->head[ind + 1];
	b->msgs[ind] = b->msgs[ind + 1];
    }
    b->msg_num--;
    send_to_char("Message removed.\n\r", ch);
    sprintf(buf, "$n just removed message %d.", msg);
    act(buf, FALSE, ch, 0, 0, TO_ROOM);
    board_save_board(b);
  
    return(1);
}

void board_save_board(struct Board *b) 
{
    int ind, len;
  
    if (!b) return;
  
    OpenBoardFile(b);
  
    fwrite(&b->msg_num, sizeof(int), 1, b->file);
    for (ind = 0; ind < b->msg_num; ind++) {
	len = strlen(b->head[ind]) + 1;
	fwrite(&len, sizeof(int), 1, b->file);
	fwrite(b->head[ind], sizeof(char), len, b->file);
	if (!b->msgs[ind])
	    CREATE(b->msgs[ind], char, 1);
	len = strlen(b->msgs[ind]) + 1;
	fwrite(&len, sizeof(int), 1, b->file);
	fwrite(b->msgs[ind], sizeof(char), len, b->file);
    }
    fclose(b->file);
    board_fix_long_desc(b);
}

void board_load_board(struct Board *b) 
{
    int ind, len = 0;
  
    if(b->loaded)
	return;
    
    OpenBoardFile(b);
    board_reset_board(b);
  
    if(b->file)
    {
	fread(&b->msg_num, sizeof(int), 1, b->file);
  
	if (b->msg_num < 1 || b->msg_num > MAX_MSGS || feof(b->file)) {
	    error_log("Board-message file corrupt or nonexistent.\n\r");
	    fclose(b->file);
	    return;
	}
	for (ind = 0; ind < b->msg_num; ind++) {
	    fread(&len, sizeof(int), 1, b->file);
	    CREATE(b->head[ind], char, len + 1);
	    fread(b->head[ind], sizeof(char), len,b->file);
	    b->head[ind][len] = 0;

	    fread(&len, sizeof(int), 1, b->file);
	    CREATE(b->msgs[ind], char, len + 1);
	    fread(b->msgs[ind], sizeof(char), len, b->file);
	    b->msgs[ind][len] = 0;
	}
	fclose(b->file);
    }
    else
	b->msg_num = 0;
	
    b->loaded = TRUE;
    
    board_fix_long_desc(b);
}

void board_reset_board(struct Board *b) 
{
    int ind;
  
    for (ind = 0; ind < MAX_MSGS; ind++) {
	if (b->head[ind])
	    FREE(b->head[ind]);
	if (b->msgs[ind])
	    FREE(b->msgs[ind]);
	b->head[ind] = b->msgs[ind] = NULL;
    }
    b->msg_num = 0;
    b->loaded = FALSE;
    board_fix_long_desc(b);
}

void error_log(const char *str) 
{				/* The original error-handling was MUCH */
    print_log("Board: %s", str);
}

int board_display_msg(struct char_data *ch, char *arg, struct Board *b) 
{
    char buf[512], number[MAX_INPUT_LENGTH], buffer[MAX_STRING_LENGTH];
    int msg;
  
    one_argument(arg, number);

    if(check_board_limits(ch, b, READ_BOARD))
      return(1);

    if (!*number || !isdigit(*number))
	return(0);
    if (!(msg = atoi(number))) return(0);
    if (!b->msg_num) {
	send_to_char("The board is empty!\n\r", ch);
	return(1);
    }
    if (msg < 1 || msg > b->msg_num) {
	send_to_char("That message exists only in your imagination..\n\r",
		     ch);
	return(1);
    }
  
    sprintf(buf, "$n reads message %d titled : %s.",
	    msg, b->head[msg - 1]);
    act(buf, TRUE, ch, 0, 0, TO_ROOM); 
  
    /* Bad news */
  
    sprintf(buffer, "Message %d : %s\n\r\n\r%s", msg, b->head[msg - 1],
	    b->msgs[msg - 1]);
    page_string(ch->desc, buffer, 1);
    return(1);
}



void board_fix_long_desc(struct Board *b) 
{
}


int board_show_board(struct obj_data* board, struct char_data *ch,
		     char *arg, struct Board *b)
{
    int i;
    char buf[MAX_STRING_LENGTH], tmp[MAX_INPUT_LENGTH];
  
    one_argument(arg, tmp);
  
    if (!*tmp || 
	get_obj_vis_accessible(ch, tmp) != board)
	return(0);
  
    if (check_board_limits(ch, b, READ_BOARD))
      return(1);    

    if (b->writer) {
	send_to_char("Sorry, but someone is writing a message\n\r",ch);
	return(1);
    }
  
    act("$n studies the board.", TRUE, ch, 0, 0, TO_ROOM);
  
    strcpy(buf,
	   "This is a bulletin board. Usage: READ/REMOVE <messg #>, WRITE <header>\n\r");
    if (!b->msg_num) {
	strcat(buf, "The board is empty.\n\r");
    } else {
	sprintf(buf + strlen(buf), "There are %d messages on the board.\n\r",
		b->msg_num);
	for (i = 0; i < b->msg_num; i++)
	    sprintf(buf + strlen(buf), "%-2d : %s\n\r", i + 1, b->head[i]);
    }
    page_string(ch->desc, buf, 1);
  
    return(1);
}
