#ifndef SMART_MOBS_H
#define SMART_MOBS_H

#ifndef OCCUR_H
#include "occur.h"
#endif

#include "spec.h"

/*
 * Copyright 1996 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/09 05:14:59 $
*  $Revision: 1.10 $
*/

bool rivendell_guard (char_data* targ, char_data *ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
bool rivendell_gandalf (char_data* targ, char_data* ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);

bool weaponsmaster (char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);

bool nightmare (char_data* targ, char_data* ch,
               OccurType type, int cmd, const void *arg, SpecialProc *sp);

bool astral_cleric (char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool astral_ranger (char_data* targ, char_data* ch,
                   OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool astral_psionist (char_data* targ, char_data* ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
bool astral_beholder (char_data* targ, char_data* ch,
                     OccurType type, int cmd, const void *arg,
                     SpecialProc *sp);
bool astral_spy (char_data* targ, char_data* ch,
                OccurType type, int cmd, const void *arg, SpecialProc *sp);
bool githyanki_knight (char_data* targ, char_data* ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp);
bool githyanki_mage (char_data* targ, char_data* ch,
                    OccurType type, int cmd, const void *arg, SpecialProc *sp);

bool mage_guildmasters (char_data* targ, char_data *ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);
bool cleric_guildmasters (char_data* targ, char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp);
bool thief_guildmasters (char_data* targ, char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp);
bool warrior_guildmasters (char_data* targ, char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
bool paladin_guildmasters (char_data* targ, char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
bool druid_guildmasters (char_data* targ, char_data *ch,
                        OccurType type, int cmd, const void *arg,
                        SpecialProc *sp);
bool psi_guildmasters (char_data* targ, char_data *ch,
                      OccurType type, int cmd, const void *arg,
                      SpecialProc *sp);
bool ranger_guildmasters (char_data* targ, char_data *ch,
                         OccurType type, int cmd, const void *arg,
                         SpecialProc *sp);
bool shifter_guildmasters (char_data* targ, char_data *ch,
                          OccurType type, int cmd, const void *arg,
                          SpecialProc *sp);
bool bard_guildmasters (char_data* targ, char_data *ch,
                       OccurType type, int cmd, const void *arg,
                       SpecialProc *sp);

#endif



