#ifndef __RACE_H
#define __RACE_H

/*
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 1999/12/08 08:57:17 $
*  $Revision: 1.8 $
*/

#include "structs.h"

/* player (and mob) races */
#define RACE_HUMAN	0
#define RACE_ELF	1
#define RACE_DWARF	2
#define RACE_HOBBIT	3
#define RACE_GNOME	4
#define RACE_LYCANTH	5
#define RACE_HALFELF	6
#define RACE_HALFORC	7

/* other mob races */
#define RACE_REPTILE	8
#define RACE_INSECT	9
#define RACE_AVIAN	10
#define RACE_MARINE	11
#define RACE_AMPHIBIAN	12
#define RACE_CARNIVORE	13
#define RACE_HERBIVORE	14
#define RACE_OMNIVORE	15
#define RACE_FLORA	16
#define RACE_ELEMENTAL	17
#define RACE_PLANAR	18
#define RACE_OGRE	19
#define RACE_GIANT	20
#define RACE_TROLL	21
#define RACE_ORC	22
#define RACE_GOBLIN	23
#define RACE_DRAGON	24
#define RACE_UNDEAD	25
#define RACE_UNDERWORLD	26
#define RACE_HEAVEN	27
#define RACE_GHOST	28
#define RACE_DROW	29
#define RACE_GOLEM	30
#define RACE_ENFAN	31
#define RACE_MINOTAUR	32
#define RACE_CYCLOPS	33
#define RACE_MINDFLAYER	34
#define RACE_GARGOYLE	35
#define RACE_SKEXIE	36
#define RACE_TROGLODYTE	37
#define RACE_GNOLL	38
#define RACE_SLIME	39
#define RACE_QUICKLING	40
#define RACE_PATRYN	41
#define RACE_SARTAN	42
#define RACE_TYTAN	43
#define RACE_HALFBREED	44
#define RACE_KOBOLD	45
#define RACE_RODENT	46
#define RACE_GITHYANKI	47
#define RACE_TREANT	48
#define RACE_HUMAAN     49
#define RACE_SERPENT    50
#define RACE_VAMPIRE	51
#define RACE_HALFOGRE   52

#define MAX_RACE	52

void StartVampire(room_data* rp);
void StartVampire(char_data* ch);

#endif
