/*
*  $Author: dwb $
*  $Date: 1996/11/16 07:15:31 $
*  $Revision: 1.10 $
*/

#include "config.h"

#include <stdio.h>

#include "structs.h"
#include "channels.h"
#include "db.h"
#include "util_str.h"
#include "comm.h"
#include "utility.h"
#include "util_str.h"
#include "multiclass.h"
#include "utils.h"
#include "CGuild.h"

typedef struct
{
    int  cmd_no;
    int  (*filter_proc)(struct char_data* sender, 
			struct char_data* receiver);
    int  mana_cost;
    char *mess_fmt;
    char *channel_name;
    int	noisy;
    int  flag;
} channel_info;

/* forward declarations */
static int flt_think(struct char_data* sender, struct char_data* receiver);
static int flt_imp(struct char_data* sender, struct char_data* receiver);
static int flt_shout(struct char_data* sender, struct char_data* receiver);
static int flt_auction(struct char_data* sender, struct char_data* receiver);
static int flt_rumor(struct char_data* sender, struct char_data* receiver);
static int flt_clan(struct char_data* sender, struct char_data* receiver);
static void tell_channel(struct char_data* ch,
			 channel_info* channel,
			 char* argument);
static void who_channel(struct char_data* ch, channel_info* channel);

static channel_info channels[] =
{
    { 195, flt_think,   0, "%s%s thinks '%s'\n\r",
	  "think",   0, COM_THINK},
    { 399, flt_imp,     0, "%s%s: %s\n\r",
          "imp",     0, COM_IMP},
    {  18, flt_shout,   0, "%s%s shouts '%s'\n\r",
	   "shout",  1, COM_SHOUT},
    { 415, flt_auction, 0, "%s%s auctions '%s'\n\r",
	  "auction", 1, COM_AUCTION},
    { 416, flt_rumor,   0, "%s%s rumors '%s'\n\r",
	  "rumor",   1, COM_RUMOR},
    { 346, flt_think,   0, "[%s %s]\n\r",
	  "log",     1, COM_LOG},
    { 440, flt_clan,	0, "%s%s tells the clan '%s'\n\r",
	  "clan",    1, COM_CLAN},
    {   0, 0,           0, 0,
	   0,        0, 0}
};

channel_info *find_channel (int cmd)
{
    channel_info* channel;
    
    for(channel = channels ; channel->cmd_no ; channel++)
	if(channel->cmd_no == cmd)
	    return channel;
    return NULL;
}

int flt_think (struct char_data *ch, struct char_data *vict)
{
    return (IS_GOD(vict));
}

int flt_imp (struct char_data *ch, struct char_data *vict)
{
    return (GET_TRUST(vict) > TRUST_LORD);
}

int flt_shout (struct char_data *ch, struct char_data *vict)
{
    struct room_data* rp = 0;
    
    return(!IS_AFFECTED(vict, AFF_SILENCE) &&
	   (rp = real_roomp(vict->in_room)) &&
	   !IS_SET(rp->room_flags, SILENCE) &&
	   (GET_POS(vict) >= POSITION_RESTING));
}

int flt_auction (struct char_data *ch, struct char_data *vict)
{
    struct room_data* rp = 0;
    
    return(!IS_AFFECTED(vict, AFF_SILENCE) &&
	   (rp = real_roomp(vict->in_room)) &&
	   !IS_SET(rp->room_flags, SILENCE));
}

int flt_rumor (struct char_data *ch, struct char_data *vict)
{
    struct room_data* rp = 0;
    
    return(!IS_AFFECTED(vict, AFF_SILENCE) &&
	   (rp = real_roomp(vict->in_room)) &&
	   !IS_SET(rp->room_flags, SILENCE) &&
	   (GET_POS(vict) >= POSITION_RESTING));
}

int flt_clan (struct char_data *ch, struct char_data *vict)
{
    struct room_data* rp = 0;
    struct CGuild* guild;
    
    if(!ch)
	return CGuild::FindGuild(vict) != 0;

    return(!IS_AFFECTED(vict, AFF_SILENCE) &&
	   (rp = real_roomp(vict->in_room)) &&
	   !IS_SET(rp->room_flags, SILENCE) &&
	   ((guild = CGuild::FindGuild(vict)) &&
	    guild->IsMember(ch)));
}

void do_comm(struct char_data *ch, char *argument, int cmd)
{
    channel_info *channel;
    
    if (ch->master && IS_AFFECTED(ch, AFF_CHARM))
    {
	send_to_char("You are charmed!", ch);
	return;
    }

    channel = find_channel(cmd);

    if(!channel)
    {
	print_log("illegal cmd (%d) calling comm function", cmd);
	send_to_char("Channels are experiencing technical difficulty.", ch);
	return;
    }

    for (; *argument==' '; argument++);

    if(IS_SET(ch->channels, channel->flag))
    {
	REMOVE_BIT(ch->channels, channel->flag);
	print_ch(ch, "You will now hear the %s channel.\n\r",
		 channel->channel_name);
    }
    else if (!*argument)
    {
	if(!IS_SET(ch->channels, channel->flag))
	{
	    SET_BIT(ch->channels, channel->flag);
	    print_ch(ch, "You will not hear the %s channel anymore.\n\r",
		     channel->channel_name);
	}

	return;
    }

    if(!strcmp(argument, "who"))
    {
	who_channel(ch, channel);
    }
    else if(*argument)
    {
	if(IS_SET(ch->flags, PLR_NOSHOUT))
	{
	    send_to_char("You've been noshouted, remember?", ch);
	    return;
	}
    
	tell_channel(ch, channel, argument);
    }
}

static void tell_channel(struct char_data* ch,
			 channel_info* channel,
			 char* argument)
{
  char plyr_buf[MAX_STRING_LENGTH];
  char gods_buf[MAX_STRING_LENGTH];
  char some_buf[MAX_STRING_LENGTH];
  char poly_buf[50];
  struct descriptor_data* i;
  struct char_data* vict;

  if (channel->noisy && !IS_IMMORTAL(ch) && apply_soundproof(ch))
    return;

  if(!IS_IMMORTAL(ch))
  {
    if (channel->mana_cost && (GET_MANA(ch)<channel->mana_cost))
    {
      send_to_char("You are too low on energy to do that.\n\r", ch);
      return;
    }
    use_mana(ch, channel->mana_cost);
  }

  if (IS_SET(ch->flags, PLR_ECHO))
  {
      print_ch(ch, "You %s '%s'\n\r", channel->channel_name, argument);
  }

  if(IS_SET(ch->mob_act, ACT_POLYSELF))
    sprintf(poly_buf, " (%s)", GET_REAL_NAME(ch));
  else
    poly_buf[0] = 0;

  sprintf(plyr_buf, channel->mess_fmt, GET_NAME(ch), "",       argument);
  sprintf(gods_buf, channel->mess_fmt, GET_NAME(ch), poly_buf, argument);
  sprintf(some_buf, channel->mess_fmt, "Someone",    "",       argument);

  EACH_DESCRIPTOR(d_iter, i)
  {
    vict = i->character;
    if (vict != ch && i->connected == CON_PLAYING &&
	(*channel->filter_proc)(ch, vict) &&
	!IS_SET(vict->channels, channel->flag))
    {
      if(!CAN_SEE(vict, ch))
	send_to_char(some_buf, vict);
      else if(IS_IMMORTAL(vict))
	send_to_char(gods_buf, vict);
      else
	send_to_char(plyr_buf, vict);
    }
  }
  END_ITER(d_iter);
}

static void who_channel(struct char_data* ch, channel_info* channel)
{
  struct descriptor_data* i;
  struct char_data* vict;
  int	god_flag = IS_GOD(ch);
  
  EACH_DESCRIPTOR(d_iter, i)
  {
    vict = i->character;
    if (i->connected == CON_PLAYING &&
	!IS_SET(vict->channels, channel->flag) &&
	(*channel->filter_proc)(ch, vict) &&
	CAN_SEE(ch, vict))
    {
      if(IS_NPC(vict))
      {
	if(god_flag)
	  print_ch(ch, "%s (%s)\n\r", GET_NAME(vict), GET_REAL_NAME(vict));
	else
	  print_ch(ch, "%s\n\r", GET_NAME(vict));
      }
      else
	print_ch(ch, "%s %s\n\r", GET_NAME(vict), GET_TITLE(vict));
    }
  }
  END_ITER(d_iter);
}

void do_channels(struct char_data* ch, char* argument, int cmd)
{
    channel_info*	channel;

    for(channel = channels ; channel->cmd_no ; channel++)
    {
	if(channel->filter_proc(0, ch))
	{
	    print_ch(ch, "%-15s %s\n\r", channel->channel_name,
		    IS_SET(ch->channels, channel->flag) ? "blocked" : "heard");
	}
    }
}

void do_deafen(struct char_data* ch, char* argument, int cmd)
{
    if(ch->channels & COM_DEAF_MASK)
    {
	ch->channels &= ~COM_DEAF_MASK;
	send_to_char("You will hear mortal channels now\n\r", ch);
    }
    else
    {
	ch->channels |= COM_DEAF_MASK;
	send_to_char("You will not hear mortal channels now\n\r", ch);
    }
}

void do_shout(struct char_data* ch, char* arg, int cmd)
{
    do_comm(ch, arg, 18);
}
