#ifndef CMDTAB_H
#define CMDTAB_H

/*
*  $Author: egreen $
*  $Date: 1996/07/14 02:15:04 $
*  $Revision: 1.8 $
*/

struct command_info
{
  char* name;
  int index;
  dword minimum_position;
  void (*command_pointer) (char_data *ch, char *argument, int cmd);
  byte minimum_level;
  uqword godcmd;
};

#define	whDead		(1 << POSITION_DEAD)
#define	whMortal	(1 << POSITION_MORTALLYW)
#define whIncap		(1 << POSITION_INCAP)
#define whStunned	(1 << POSITION_STUNNED)
#define whSleeping	(1 << POSITION_SLEEPING)
#define whResting	(1 << POSITION_RESTING)
#define whSitting	(1 << POSITION_SITTING)
#define whStanding	(1 << POSITION_STANDING)

#define whActing	(1 << PS_POSITION_ACTING)
#define whMounted	(1 << PS_POSITION_MOUNTED)
#define	whFighting	(1 << PS_POSITION_FIGHTING)

/* define a few common abbreviations */
#define WHILE_DEAD	(~whActing)
#define WHILE_AWAKE	(whResting | whSitting | whStanding | \
			 whMounted | whFighting)
#define WHILE_SLEEPING	(whSleeping | whResting | whSitting | whStanding)
#define WHILE_RESTING	(whResting | whSitting | whStanding)
#define WHILE_SITTING	(whSitting | whStanding)
#define	WHILE_STANDING	(whStanding)

/* forward declaration of huge table, its at the end of this file,
   but I don't want to have to wade through it to get to interesting
   code */
extern struct command_info cmd_list[];

void assign_command_pointers(void);
void kill_command_pointers(void);
struct command_info* lookup_command(const char* command, int exact);
int command_hash(char data);

#endif
