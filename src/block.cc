/*
*  $Author: dwb $
*  $Date: 1997/06/14 05:30:56 $
*  $Revision: 1.20.2.2 $
*/
#include "config.h"

#include <stdio.h>
#include <ctype.h>
#if USE_stdlib
#include <stdlib.h>
#endif

#include "structs.h"
#include "comm.h"
#include "db.h"
#include "utility.h"
#include "multiclass.h"
#include "smart_mobs.h"
#include "block.h"
#include "utils.h"
#include "spec.h"
#include "act.h"
#include "CGuild.h"

/* a blocker will intercept a move command to see if it leads to a room   */
/* he is blocking. the block routine is the one used to determine who is  */
/* allowed to pass and who isn't. the fight routine is the routine called */
/* if the blocker is in combat. hmmmm, do blockers stop pushed chars?     */

int mage_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_MAGIC_USER)) {
    act("$n steps forward and refuses to let you pass.",FALSE,c,0,v,TO_VICT);
    act("$n steps forward and refuses to let $N pass.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}


int clan_block(struct char_data *c, struct char_data *v)
{
    int		guild;
    
    switch(MobVnum(c))
    {
    case 7600:	guild = 3;	break; // solarian
    case 7605:	guild = 5;	break; // ZHA
    case 7617:	guild = 10;	break; // sherwood
    default:	guild = 0;	break;
    }
    
    if(v->guild != guild)
    {
	act("$n steps forward and refuses to let you pass.",
	    FALSE,c,0,v,TO_VICT);
	act("$n steps forward and refuses to let $N pass.",
	    FALSE,c,0,v,TO_ROOM);
	act("You step forward and bar $N's passage.", 
	    FALSE,c,0,v,TO_CHAR);
	return (TRUE);
    }
    return (FALSE);
}

int diablo_block(struct char_data* c, struct char_data* v)
{
    if(v->guild != 7 || !IS_EVIL(v))
    {
	act("$n says 'We don't allow your sort in here!'",
	    FALSE, c, 0, 0, TO_ROOM);
	act("You say 'We don't allow your sort in here!'",
	    FALSE, c, 0, 0, TO_CHAR);
	return TRUE;
    }

    return FALSE;
}

int cleric_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_CLERIC)) {
    act("$n steps forward and refuses to let you pass.",FALSE,c,0,v,TO_VICT);
    act("$n steps forward and refuses to let $N pass.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}

int warrior_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_WARRIOR)) {
    act("$n grabs you by the arm and refuses to let you pass.",FALSE,c,0,v,TO_VICT);
    act("$n grabs $N by the arm and refuses to let $M pass.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}

int thief_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_THIEF)) {
    act("$n steps forward and blocks your way.",FALSE,c,0,v,TO_VICT);
    act("$n steps forward and blocks $N's way.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}

int paladin_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_PALADIN)) {
    act("$n steps forward and refuses to let you pass.",FALSE,c,0,v,TO_VICT);
    act("$n steps forward and refuses to let $N pass.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}

int druid_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_DRUID)) {
    act("$n steps forward and refuses to let you pass.",FALSE,c,0,v,TO_VICT);
    act("$n steps forward and refuses to let $N pass.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}

int ranger_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_RANGER)) {
    act("$n grabs you by the arm and refuses to let you pass.",FALSE,c,0,v,TO_VICT);
    act("$n grabs $N by the arm and refuses to let $M pass.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}

int psi_block(struct char_data *c, struct char_data *v)
{
  if (!HasClass(v, CLASS_PSI)) {
    act("$n steps forward and blocks your way.",FALSE,c,0,v,TO_VICT);
    act("$n steps forward and blocks $N's way.",FALSE,c,0,v,TO_ROOM);
    act("You step forward and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
  }
  return (FALSE);
}

int sisyphus_block(struct char_data *c, struct char_data *v)
{
  if (GET_MAX_LEVEL(v) > 9 && !MobHasProc(v, delivery_elf)) {
    act("$n grabs you and easily tosses you onto the street.",
	FALSE,c,0,v,TO_VICT);
    act("$n grabs $N roughly and throws $M onto the street.",
	FALSE,c,0,v,TO_ROOM);
    act("You grab $N and throw him onto the street.",
	FALSE,c,0,v,TO_CHAR);
    GET_POS(v)=POSITION_SITTING;
    return (TRUE);
  }
  return (FALSE);
}

int abyss_block(struct char_data *c, struct char_data *v)
{
    act("$n snarls angrily and bars your passage.",FALSE,c,0,v,TO_VICT);
    act("$n snarls angrily and bars $N's passage.",FALSE,c,0,v,TO_ROOM);
    act("You snarl angrily and bar $N's passage.", FALSE,c,0,v,TO_CHAR);
    return (TRUE);
}

int camelot_block(struct char_data* c, struct char_data* v)
{
    do_say(c, "I'm not dead yet!", 0);
    return (TRUE);
}

/* here's the actual blocking routine */
int blocker(struct char_data *targ, struct char_data* ch,
	    OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    static struct block_data blockers[]= {
	/* guildguards in Midgaard */
	{ 1218,  1220,  NORTH, mage_block },
	{ 1219,  1207,  NORTH, cleric_block },
	{ 1220,  1230,  EAST,  thief_block },
	{ 1221,  1224,  NORTH, warrior_block },
	{ 1179,  1178,  UP,    paladin_block },
	{ 1180,  1180,  NORTH, ranger_block },
	{ 1181,  1182,  UP,    druid_block },
	{ 1182,  1184,  UP,    psi_block },

	/* guildguards in Pangaea */
	{ 3710,	 3720,  WEST,  mage_block },
	{ 3711,	 3806,  NORTH, cleric_block },
	{ 3712,	 3743,  SOUTH, warrior_block },
	{ 3713,	 3757,  NORTH, thief_block },
	{ 3714,	 3808,  NORTH, paladin_block },
	{ 3715,	 3742,  EAST,  druid_block },
	{ 3716,	 3722,  EAST,  psi_block },
	{ 3717,	 3738,  NORTH, ranger_block },

	/* guildguards in Mordilnia */
	{ 1468,  1527,  WEST,  mage_block },
	{ 1469,  1537,  EAST,  cleric_block },
	{ 1471,  1517,  SOUTH, warrior_block },
	{ 1470,  1533,  NORTH, thief_block },
	{ 1464,  1450,  UP,    paladin_block },
	{ 1466,  1466,  SOUTH, druid_block },
	{ 1467,  1456,  DOWN,  psi_block },
	{ 1465,  1452,  SOUTH, ranger_block },

	/* guildguards in New Thalos */
	{ 1718,  1834,  NORTH, mage_block },
	{ 1719,  1821,  SOUTH, cleric_block },
	{ 1720,  1835,  SOUTH, warrior_block },
	{ 1721,  1841,  SOUTH, thief_block },

	/* high guildguards */
	{ 5017,  5135,  DOWN,  mage_block },
	{ 3853,  3871,  UP,    cleric_block },
	{ 2251,  2292,  SOUTH, warrior_block },
	{ 2174,  2182,  DOWN,  thief_block },
	{ 3156,  3174,  DOWN,  paladin_block },
	{ 6427,  6496,  WEST,  druid_block },		
	{ 6052,  6157,  DOWN,  psi_block },
	{ 3081,  3121,  DOWN,  ranger_block },

	/* misc blockers */
	{ 5516,  5507,  NORTH, abyss_block },
	{ 5516,  5500,  DOWN,  abyss_block },
	{ 1126,  1173,  WEST,  sisyphus_block },
	{ 6663,  6669,  NORTH, camelot_block },

	/* clan blockers */
	{ 7600,  7607,  WEST,  clan_block },	// solarian
	{ 7605,  7609,  WEST,  clan_block },	// zha
	{ 7611,  7619,  NORTH, diablo_block },	// diablo
	{ 7617,  7646,  WEST,  clan_block },	// sherwood

	{ 0, 0, 0, NULL }
    };
    int vnum=0;
    struct block_data* bi;
    
    switch(type)
    {
    case occurCommand:
	/* this is an intercepted command,
	   let's first see if it's a direction */
	if (cmd-- > 6)
	    break;

	int vnum = MobVnum(targ);
	for(bi = blockers ; bi->mob_vnum ; bi++)
	    if(bi->mob_vnum == vnum &&
	       bi->room == targ->in_room &&
	       cmd == bi->blocked_direction)
		break;

	if(!bi->mob_vnum)
	    return FALSE;
	    
	/* if i'm fighting, asleep, or can't see them, then i can't block */
	if (!AWAKE(targ) || targ->fighting || !CAN_SEE(targ, ch) ||
	    IS_IMMORTAL(ch) || targ==ch)
	    break;

	if (bi->b_proc)
	    return (bi->b_proc)(targ, ch);
    }
  
    return (FALSE);
}

