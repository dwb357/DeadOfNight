//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

//
// Things's correspond to obj_data, but Object is already taken...
//
class Thing extends MudData {
	// Initialize a Mobile -- In reality I don't think Mobile's can
	// ever be created from java...  They should probably have to be
	// created by the VM and returned, most likely through the
	// "Find" static methods.
	public Thing(int iIdent) {
		mIdent = iIdent;
	}

	// what type of thing are we
	public String				Type() {
		return "#OBJECT";
	}

	// comparison
	public boolean				equals(Object foo) {
		// must be same class
		if(getClass() != foo.getClass())
			return false;

		// and the magic # gotta match too
		return mIdent == ((Thing) foo).mIdent;
	}

	// create and return the universal accessor, this is also used by
	// the toString function in MudData.
	public String				UID() {
		return "#o" + mIdent;
	}

	// accessors for some common fields, no sets for now, I'm really
	// not sure how good an idea that is yet.

	// the names to which this object responds
	native public String		Keywords();

	// the short name of this object, used when the object is
	// equipped, worn, picked up, dropped, etc.
	native public String		Name();

	// the long name of this object, used when the object is seen in a
	// room.
	native public String		LongName();

	// the action string of this object for when the object is "use"d
	native public String		Action();

	// fetch the vnum
	native public int			VNum();

	// type specific values of this object (0..3 valid)
	native public int			Value(int index);

	// fetch the type and valid values
	native public int			ObjType();
	public final static int			ITEM_LIGHT = 1;
	public final static int			ITEM_SCROLL = 2;
	public final static int			ITEM_WAND = 3;
	public final static int			ITEM_STAFF = 4;
	public final static int			ITEM_WEAPON = 5;
	public final static int			ITEM_FIREWEAPON = 6;
	public final static int			ITEM_MISSILE = 7;
	public final static int			ITEM_TREASURE = 8;
	public final static int			ITEM_ARMOR = 9;
	public final static int			ITEM_POTION = 10;
	public final static int			ITEM_WORN = 11;
	public final static int			ITEM_OTHER = 12;
	public final static int			ITEM_TRASH = 13;
	public final static int			ITEM_TRAP = 14;
	public final static int			ITEM_CONTAINER = 15;
	public final static int			ITEM_NOTE = 16;
	public final static int			ITEM_DRINKCON = 17;
	public final static int			ITEM_KEY = 18;
	public final static int			ITEM_FOOD = 19;
	public final static int			ITEM_MONEY = 20;
	public final static int			ITEM_PEN = 21;
	public final static int			ITEM_BOAT = 22;
	public final static int			ITEM_AUDIO = 23;
	public final static int			ITEM_BOARD = 24;
	public final static int			ITEM_INSTRUMENT = 25;

	// where is the item currently worn and valid values
	native public int			Worn();
	public final static int			NOT_WORN = -1;
	public final static int			WEAR_FINGER_R = 1;
	public final static int			WEAR_FINGER_L = 2;
	public final static int			WEAR_NECK_1 = 3;
	public final static int			WEAR_NECK_2 = 4;
	public final static int			WEAR_BODY = 5;
	public final static int			WEAR_HEAD = 6;
	public final static int			WEAR_LEGS = 7;
	public final static int			WEAR_FEET = 8;
	public final static int			WEAR_HANDS = 9;
	public final static int			WEAR_ARMS = 10;
	public final static int			WEAR_BACK = 11;
	public final static int			WEAR_ABOUT = 12;
	public final static int			WEAR_WAISTE = 13;
	public final static int			WEAR_WRIST_R = 14;
	public final static int			WEAR_WRIST_L = 15;
	public final static int			WEAR_ONHAND = 16;
	public final static int			WEAR_OFFHAND = 17;
	public final static int			LOADED = 18;
	public final static int			WEAR_EAR_R = 19;
	public final static int			WEAR_EAR_L = 20;
	public final static int			WEAR_EYES = 21;
	public final static int			WEAR_HOVER = 22;

	// level of the item
	native public int			Level();

	// bit-map of where the item can be worn and it's valid flags
	native public int			WearFlags();
	public final static int			ITEM_TAKE = 1; 
	public final static int			ITEM_WEAR_FINGER = 2;
	public final static int			ITEM_WEAR_NECK = 4;
	public final static int			ITEM_WEAR_BODY = 8;
	public final static int			ITEM_WEAR_HEAD = 16;
	public final static int			ITEM_WEAR_LEGS = 32;
	public final static int			ITEM_WEAR_FEET = 64;
	public final static int			ITEM_WEAR_HANDS = 128; 
	public final static int			ITEM_WEAR_ARMS = 256;
	public final static int			ITEM_WEAR_ABOUT = 1024; 
	public final static int			ITEM_WEAR_WAISTE = 2048;
	public final static int			ITEM_WEAR_WRIST = 4096;
	public final static int			ITEM_WEAR_ONHAND = 8192;
	public final static int			ITEM_WEAR_OFFHAND = 16384;
	public final static int			ITEM_THROW = 32768;
	public final static int			ITEM_WEAR_BACK = 131072;
	public final static int			ITEM_WEAR_EAR	 = 262144;
	public final static int			ITEM_WEAR_EYE = 524288;
	public final static int			ITEM_WEAR_HOVER = 1048576;

	// flags on the object and the valid values
	public native int			Flags();
	public final static int			ITEM_GLOW = (1<<0);
	public final static int			ITEM_HUM = (1<<1);
	public final static int			ITEM_METAL = (1<<2);
	public final static int			ITEM_MINERAL = (1<<3);
	public final static int			ITEM_ORGANIC = (1<<4);
	public final static int			ITEM_INVISIBLE = (1<<5);
	public final static int			ITEM_MAGIC = (1<<6);
	public final static int			ITEM_NODROP = (1<<7);
	public final static int			ITEM_BLESS = (1<<8);
	public final static int			ITEM_NOPURGE = (1<<9);
	public final static int			ITEM_BRITTLE = (1<<16);
	public final static int			ITEM_RARE = (1<<25);
	public final static int			ITEM_RESISTANT = (1<<26);
	public final static int			ITEM_IMMUNE	= (1<<27);
	public final static int			ITEM_NO_LOCATE = (1<<28);
	public final static int			ITEM_TWO_HANDED = (1<<29);
	public final static int			ITEM_PLAYER_MADE = (1<<30);

	// miscellaneous information about the object
	native public int			Weight();
	native public int			ContWeight();
	native public int			Cost();
	native public int			Rent();

	// restrictions and valid values
	native public int			Restrictions();
	public final static int			REST_ANTI_MAGE = 1;
	public final static int			REST_ANTI_CLERIC = 2;
	public final static int			REST_ANTI_WARRIOR = 4;
	public final static int			REST_ANTI_THIEF = 8;
	public final static int			REST_ANTI_PALADIN = 16;
	public final static int			REST_ANTI_DRUID = 32;
	public final static int			REST_ANTI_PSI = 64;
	public final static int			REST_ANTI_RANGER = 128;
	public final static int			REST_ANTI_SHIFTER = 256;
	public final static int			REST_ANTI_BARD = 512;
	public final static int			REST_ONLY_CLASS = (1 << 21);
	public final static int			REST_ANTI_MEN = (1 << 22);
	public final static int			REST_ANTI_WOMEN = (1 << 23);
	public final static int			REST_GREATER10 = (1 << 24);
	public final static int			REST_GREATER20 = (1 << 25);
	public final static int			REST_GREATER30 = (1 << 26);
	public final static int			REST_GREATER40 = (1 << 27);
	public final static int			REST_GREATER50 = (1 << 28);
	public final static int			REST_ANTI_NEUTRAL = (1 << 29);
	public final static int			REST_ANTI_EVIL = (1 << 30);
	public final static int			REST_ANTI_GOOD = (1 << 31);

	// what room we're in, only set if the object is on the floor
	native public Room			InRoom();

	// who's carrying us if we're being carried
	native public Mobile		Carried();

	// what object we're contained in, if any
	native public Thing			Container();

	// our contents
	native public Thing[]		Contents();

	//
	// actions
	//

	// remove this object from wherever it currently is
	native public void			Extract();

	// put an object into this object, an exception will result if
	// this thing is not a container
	native public void			AddThing(Thing thing);

	// create a new item from a template
	native public static Thing	Create(int vnum);

	// our identifying key 
	private int					mIdent;
}
