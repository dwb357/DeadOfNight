#ifndef SMART_MOBS_H
#define SMART_MOBS_H

#ifndef OCCUR_H
#include "occur.h"
#endif

/*
*  $Author: dwb $
*  $Date: 1995/10/08 06:10:00 $
*  $Revision: 1.3 $
*/

int rivendell_guard (struct char_data* targ, struct char_data *ch,
		     OccurType type, int cmd, char *arg);
int rivendell_gandalf (struct char_data* targ, struct char_data* ch,
		       OccurType type, int cmd, char* arg);

int weaponsmaster (struct char_data* targ, struct char_data* ch,
		   OccurType type, int cmd, char* arg);

int nightmare (struct char_data* targ, struct char_data* ch,
	       OccurType type, int cmd, char* arg);

int astral_cleric (struct char_data* targ, struct char_data* ch,
		   OccurType type, int cmd, char* arg);
int astral_ranger (struct char_data* targ, struct char_data* ch,
		   OccurType type, int cmd, char* arg);
int astral_psionist (struct char_data* targ, struct char_data* ch,
		     OccurType type, int cmd, char* arg);
int astral_beholder (struct char_data* targ, struct char_data* ch,
		     OccurType type, int cmd, char* arg);
int astral_spy (struct char_data* targ, struct char_data* ch,
		OccurType type, int cmd, char* arg);
int githyanki_knight (struct char_data* targ, struct char_data* ch,
		      OccurType type, int cmd, char* arg);
int githyanki_mage (struct char_data* targ, struct char_data* ch,
		    OccurType type, int cmd, char* arg);

int mage_guildmasters (struct char_data* targ, struct char_data *ch,
		       OccurType type, int cmd, char *arg); 
int cleric_guildmasters (struct char_data* targ, struct char_data *ch,
			 OccurType type, int cmd, char *arg); 
int thief_guildmasters (struct char_data* targ, struct char_data *ch,
			OccurType type, int cmd, char *arg); 
int warrior_guildmasters (struct char_data* targ, struct char_data *ch,
			  OccurType type, int cmd, char *arg); 
int paladin_guildmasters (struct char_data* targ, struct char_data *ch,
			  OccurType type, int cmd, char *arg); 
int druid_guildmasters (struct char_data* targ, struct char_data *ch,
			OccurType type, int cmd, char *arg); 
int psi_guildmasters (struct char_data* targ, struct char_data *ch,
		      OccurType type, int cmd, char *arg); 
int ranger_guildmasters (struct char_data* targ, struct char_data *ch,
			 OccurType type, int cmd, char *arg); 
int shifter_guildmasters (struct char_data* targ, struct char_data *ch,
			  OccurType type, int cmd, char *arg);

int generic_mage(struct char_data* targ, struct char_data *ch,
		 OccurType type, int cmd, char *arg);
int generic_cleric(struct char_data* targ, struct char_data *ch,
		   OccurType type, int cmd, char *arg);
int generic_warrior(struct char_data* targ, struct char_data *ch,
		    OccurType type, int cmd, char *arg);
int generic_thief(struct char_data* targ, struct char_data *ch,
		  OccurType type, int cmd, char *arg);
int generic_paladin(struct char_data* targ, struct char_data *ch,
		    OccurType type, int cmd, char *arg);
int generic_druid(struct char_data* targ, struct char_data *ch,
		  OccurType type, int cmd, char *arg);
int generic_psi(struct char_data* targ, struct char_data *ch,
		OccurType type, int cmd, char *arg);
int generic_ranger(struct char_data* targ, struct char_data *ch,
		   OccurType type, int cmd, char *arg);

#endif



