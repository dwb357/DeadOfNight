#ifndef COMM_H
#define COMM_H

/* ************************************************************************
*  file: comm.h , Communication module.                   Part of DIKUMUD *
*  Usage: Prototypes for the common functions in comm.c                   *
* Copyright 1998-2001 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/11/10 09:59:28 $
*  $Revision: 1.16 $
************************************************************************* */

#include "structs.h"

void send_to_all(const char *messg);
void send_to_all_regardless(const char *messg);

class SendTo {
public:
    SendTo(void) {}
    virtual ~SendTo(void) {}

    virtual bool operator()(char_data* ch) = 0;

    bool send(const char* messg);
};

void send_to_char(const char *messg, const char_data *ch);
void send_to_except(const char *messg, const char_data *ch);
void send_to_room(const char *messg, int room);
void send_to_room_except(const char *messg, int room, char_data *ch);
void send_to_room_except_two(const char *messg, int room,
                             char_data *ch1, char_data *ch2);
void send_to_outdoor(const char* messg);
void send_to_indoor(const char* messg);
void perform_to_all(const char *messg, char_data *ch);
void perform_complex(char_data *ch1, char_data *ch2,
                     obj_data *obj1, obj_data *obj2,
                     const char *mess, byte mess_type, bool hide);

void act(const char *str, bool hide_invisible, char_data *ch,
         const obj_data *obj, const void *vict_obj, int type);
void expand_act(const char_data* to, const char* str,
                char* buf, int buf_len,
                char_data* ch, const obj_data* obj,
                const void* vict_obj);

void sub_write(char *arg, char_data *ch, bool find_invis, byte targets);

#define ACT_TO_CHAR		1
#define ACT_TO_VICT		2
#define ACT_TO_ROOM		4
#define ACT_TO_ZONE		8
#define ACT_TO_WORLD		16
#define ACT_TO_IMMORT		32
#define ACT_TO_LOG		64
#define ACT_TO_SLEEP		128


#define TO_ROOM    		ACT_TO_ROOM
#define TO_VICT    		ACT_TO_VICT
#define TO_NOTVICT 		ACT_TO_ROOM
#define TO_CHAR    		ACT_TO_CHAR
#define TO_LOG			(ACT_TO_IMMORT|ACT_TO_LOG)
#define TO_WORLD		(ACT_TO_WORLD|ACT_TO_ZONE|ACT_TO_VICT)
#define TO_WORLD_NOTVICT	(ACT_TO_WORLD|ACT_TO_ZONE)
#define TO_SLEEP		ACT_TO_SLEEP

#define ACT_NORMAL		"$C0"
#define ACT_RED			"$C1"
#define ACT_GREEN		"$C2"
#define ACT_ORANGE		"$C3"
#define ACT_BLUE		"$C4"
#define ACT_VIOLET		"$C5"
#define ACT_CYAN		"$C6"
#define ACT_WHITE		"$C7"

int write_to_descriptor(int desc, const char *txt);
void write_to_q(const char *txt, txt_q *queue);
bool get_from_q(txt_q* queue, char* txt, int max);

#define SEND_TO_Q(messg, desc)  write_to_q((messg), &(desc)->output)

#define ANSI_NORMAL "\033[0m"
#define ANSI_BLACK "\033[30m"
#define ANSI_RED "\033[31m"
#define ANSI_GREEN "\033[32m"
#define ANSI_ORANGE "\033[33m"
#define ANSI_BLUE "\033[34m"
#define ANSI_VIOLET "\033[35m"
#define ANSI_CYAN "\033[36m"
#define ANSI_WHITE "\033[37m"

int init_socket(int port);
void close_sockets(int s);
void close_socket(descriptor_data* d);
void check_idling(char_data* ch);
int new_descriptor(int s);
int process_input(descriptor_data *t);
int process_output(descriptor_data *t);
int new_connection(int s);
void player_prompt(descriptor_data* point);

extern game_list<descriptor_data*> descriptor_list;

#define EACH_DESCRIPTOR(desc) \
	LIVE_IN_LIST(descriptor_data, desc, descriptor_list)

extern long Uptime;
extern int pulse;
extern int no_specials;
extern int no_pscan;
extern int slow_death;
extern long bytes_read, bytes_written;

extern char** hostlist;
extern int numberhosts;

extern int goaway;

extern int tics;

#endif
