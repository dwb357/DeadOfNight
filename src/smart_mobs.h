#ifndef SMART_MOBS_H
#define SMART_MOBS_H

#ifndef OCCUR_H
#include "occur.h"
#endif

/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:18 $
*  $Revision: 1.7 $
*/

int rivendell_guard (struct char_data* targ, struct char_data *ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
int rivendell_gandalf (struct char_data* targ, struct char_data* ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);

int weaponsmaster (struct char_data* targ, struct char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);

int nightmare (struct char_data* targ, struct char_data* ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

int astral_cleric (struct char_data* targ, struct char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_ranger (struct char_data* targ, struct char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_psionist (struct char_data* targ, struct char_data* ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
int astral_beholder (struct char_data* targ, struct char_data* ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
int astral_spy (struct char_data* targ, struct char_data* ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int githyanki_knight (struct char_data* targ, struct char_data* ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp);
int githyanki_mage (struct char_data* targ, struct char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);

int mage_guildmasters (struct char_data* targ, struct char_data *ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);
int cleric_guildmasters (struct char_data* targ, struct char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp);
int thief_guildmasters (struct char_data* targ, struct char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp);
int warrior_guildmasters (struct char_data* targ, struct char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
int paladin_guildmasters (struct char_data* targ, struct char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
int druid_guildmasters (struct char_data* targ, struct char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp);
int psi_guildmasters (struct char_data* targ, struct char_data *ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp);
int ranger_guildmasters (struct char_data* targ, struct char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp);
int shifter_guildmasters (struct char_data* targ, struct char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
int bard_guildmasters (struct char_data* targ, struct char_data *ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);

int generic_mage(struct char_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_cleric(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_warrior(struct char_data* targ, struct char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_thief(struct char_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_paladin(struct char_data* targ, struct char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_druid(struct char_data* targ, struct char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_psi(struct char_data* targ, struct char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_ranger(struct char_data* targ, struct char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_bard(struct char_data* targ, struct char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);

#endif



