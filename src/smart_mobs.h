#ifndef SMART_MOBS_H
#define SMART_MOBS_H

#ifndef OCCUR_H
#include "occur.h"
#endif

/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/05/24 14:58:20 $
*  $Revision: 1.8.4.1 $
*/

int rivendell_guard (char_data* targ, char_data *ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
int rivendell_gandalf (char_data* targ, char_data* ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);

int weaponsmaster (char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);

int nightmare (char_data* targ, char_data* ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

int astral_cleric (char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_ranger (char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int astral_psionist (char_data* targ, char_data* ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
int astral_beholder (char_data* targ, char_data* ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
int astral_spy (char_data* targ, char_data* ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int githyanki_knight (char_data* targ, char_data* ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp);
int githyanki_mage (char_data* targ, char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);

int mage_guildmasters (char_data* targ, char_data *ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);
int cleric_guildmasters (char_data* targ, char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp);
int thief_guildmasters (char_data* targ, char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp);
int warrior_guildmasters (char_data* targ, char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
int paladin_guildmasters (char_data* targ, char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
int druid_guildmasters (char_data* targ, char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp);
int psi_guildmasters (char_data* targ, char_data *ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp);
int ranger_guildmasters (char_data* targ, char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp);
int shifter_guildmasters (char_data* targ, char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
int bard_guildmasters (char_data* targ, char_data *ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);

int generic_mage(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_cleric(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_warrior(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_thief(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_paladin(char_data* targ, char_data *ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_druid(char_data* targ, char_data *ch,
                  OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_psi(char_data* targ, char_data *ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_ranger(char_data* targ, char_data *ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
int generic_bard(char_data* targ, char_data *ch,
                 OccurType type, int cmd, const void *arg, SpecialProc *sp);

#endif



