/*
 * Copyright 1995-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2000/01/14 18:50:05 $
*  $Revision: 1.32 $
*/

#ifndef VNUM_H
#define VNUM_H

#define NEWBIE_LANTERN		471
#define	NEWBIE_HELM		405
#define	NEWBIE_DAGGER		406
#define NEWBIE_S_SWORD		472
#define NEWBIE_L_SWORD		473
#define	NEWBIE_CLUB		474
#define	NEWBIE_HAMMER		475
#define	NEWBIE_SHIELD		407
#define	NEWBIE_JACKET		476
#define	NEWBIE_STUDDED		477
#define	NEWBIE_SCALE		408
#define	NEWBIE_BREAD		409
#define	NEWBIE_CUP		410
#define	NEWBIE_BAG		411
#define PANGAEA_MAP		3727
#define NEWBIE_FAQ		494

/********************
  Used in hero.h
  *******************/

#define HERO_RING		435
#define HEROHUNTER_HOME 	1408

/********************
  Used in magic.c
  *******************/

#define BALL_OF_LIGHT   	415
#define BALL_OF_DARK		503
#define MUSHROOM        	478
#define WATER_BARREL    	479
#define LONG_SWORD   		486
#define SHIELD       		487
#define BAG          		488
#define SCROLL_RECALL   	483
#define SCROLL_IDENTIFY 	480
#define MOONBEAM_LIGHT  	484
#define GOODBERRY       	470

#define MOUNT_ONE		434
#define MOUNT_GOOD		438
#define MOUNT_EVIL		439
#define MOUNT_NEUT		440

#define ZOMBIE_PET		415
#define POSSESS_PET		423
#define GOLEM			432

/********************
  Used in skills.c
  *******************/

#define MOB_KILLER		431	/* PHANTASMAL KILLER */

/********************
  Used in board.cc
  *******************/

#define BOARD_IMP		400
#define BOARD_PC		401
#define BOARD_QUEST		402
#define BOARD_WIZ		403
#define BOARD_MORTAL		404

/* spec_mobs.c */
/* new thalos */
#define NTMOFFICE  		1863
#define NTMNGATE   		1622
#define NTMEGATE   		1631
#define NTMSGATE		1613
#define NTMWGATE   		1623

/* chessboard */
#define Elf_Home		1120
#define Bakery			3758
#define Dump			3780
#define Ivory_Gate		1173

#define SWORD_ANCIENTS 		5501

#define ONE_RING		4154

/* lattimore */
#undef	LATTIMORE
#ifdef LATTIMORE
#define Kitchen   21310
#define Barracks  21277
#define Storeroom 21319
#define Conf      21322
#define Trap      21335
#define EarthQ    21334
#define CrowBar   21114
#define PostKey   21150
#endif

/* trogolodytes */
#undef TROG_SHAMAN
#ifdef TROG_SHAMAN
#define DEITY 21124
#define DEITY_NAME "golgar"
#define SHAMAN_NAME "shaman"

#define START_ROOM      21276
#define END_ROOM        21333
#define GhostSoldier    21138
#define GhostLieutenant 21139

#define Necklace 21122

#endif

#define	ROOM_NULL		0
#define	ROOM_VOID      		1
#define	ROOM_STORAGE		3
#define	ROOM_COMBAT_STORAGE	4
#define ROOM_PORTAL		5
#define ROOM_WOMB		6
#define	ROOM_IMMORT_HOME	100
#define ROOM_RECALL		3815
#define DONATION_ROOM		3798

#define	MOB_UNDEAD		444

#define GATE_MOB 		441
#define	MOB_MELT		442
#define	MOB_COCOON		443

#define MOB_TREE_POLY		433

#define	MOB_FIRST_POLY		404
#define	MOB_FIRST_MONSUM	416
#define	MOB_FIRST_ANSUM		424
#define	MOB_FIRST_HUNTER	446
#define HUNTER_COUNT		10

#define FIRE_ELEMENTAL  	400
#define WATER_ELEMENTAL 	401
#define EARTH_ELEMENTAL		402
#define AIR_ELEMENTAL   	403
#define RED_STONE       	2267
#define PALE_BLUE_STONE 	2264
#define CLEAR_STONE     	2277
#define GREY_STONE      	2273

#define	OBJ_REIMB_SHIELD	418
#define	OBJ_REIMB_DAGGER	419
#define	OBJ_REIMB_LIGHT		420
#define	OBJ_REIMB_GLOVES	421
#define	OBJ_REIMB_RING		422
#define	OBJ_REIMB_CROWN		423
#define	OBJ_REIMB_BOOTS		429
#define	OBJ_REIMB_ARMOR		417
#define	OBJ_REIMB_SLEEVES	425
#define	OBJ_REIMB_CLOAK		426
#define	OBJ_REIMB_BELT		428
#define	OBJ_REIMB_TUNIC		431
#define	OBJ_REIMB_LEGGINGS	424
#define	OBJ_REIMB_BRACELET	427
#define	OBJ_REIMB_THROW		430
#define	OBJ_REIMB_CRYSTAL	432

#define OBJ_FEATHERS		453
#define	OBJ_HEAD		412
#define	OBJ_SCRAPS		416

#define	OBJ_FIRST_PLANT		455
#define	OBJ_REAGENT_CL		457
#define	OBJ_REAGENT_CS		458
#define	OBJ_REAGENT_CB		460
#define	OBJ_REAGENT_STR		461
#define	OBJ_REAGENT_REFR	463
#define	OBJ_REAGENT_CC		466
#define	OBJ_REAGENT_HEAL	468
#define	OBJ_REAGENT_CP		469

#define OBJ_MISTLETOE		461

#define	OBJ_POTION_CL		444
#define	OBJ_POTION_CS		446
#define	OBJ_POTION_CC		445
#define	OBJ_POTION_HEAL		447
#define	OBJ_POTION_CP		448
#define	OBJ_POTION_CB		449
#define	OBJ_POTION_STR		450
#define	OBJ_POTION_REFR		451

#define OBJ_TANNED_LEGGINGS	436
#define OBJ_TANNED_SLEEVES	437
#define OBJ_TANNED_HELM		438
#define OBJ_TANNED_GAUNTLETS	439
#define OBJ_TANNED_BOOTS	440
#define OBJ_TANNED_HAUBERK	441
#define OBJ_TANNED_SHIELD	442
#define	OBJ_TANNED_WHIP		443
#define OBJ_TANNED_BACKPACK	505
#define OBJ_TANNED_BRACER	506
#define OBJ_TANNED_GORGET	507

#define	OBJ_RATION		485

// things to craft
#define	OBJ_ARROW		454
#define	OBJ_BOW			452
#define OBJ_VIOLIN		513
#define OBJ_PIPES		514
#define OBJ_LUTE		515
#define OBJ_FLUTE		516
#define OBJ_HARP		517
#define OBJ_DRUM		520

#define	OBJ_LOAF		1108
#define	OBJ_BISCUIT		1109

#define GUARD_HALL		3707

#define	ROOM_ASTRAL_ENTRY	7350
#define FIRST_POOL_MOB		7350

#define VNUM_SUGAR_PLUM		445

// things to forge
#define VNUM_FORGE_ORE		10793
#define VNUM_FORGE_FIRST	498
#define VNUM_FORGE_DAGGER	498
#define VNUM_FORGE_MACE		499
#define VNUM_FORGE_SWORD	500
#define VNUM_FORGE_SPEAR	501
#define VNUM_FORGE_AXE		502

// vampire shapeshifts
#define VAMPIRE_BAT		459
#define VAMPIRE_WOLF		460
#define VAMPIRE_MIST		461

#endif /* VNUM_H */
