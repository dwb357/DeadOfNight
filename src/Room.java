//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

//
// Rooms's correspond to obj_data, but Object is already taken...
//
class Room extends MudData {
	// Initialize a Mobile -- In reality I don't think Mobile's can
	// ever be created from java...  They should probably have to be
	// created by the VM and returned, most likely through the
	// "Find" static methods.
	public Room(int iIdent) {
		mIdent = iIdent;
	}

	// what type of object are we
	public String				Type() {
		return "#ROOM";
	}

	// comparison
	public boolean				equals(Object foo) {
		// must be same class
		if(getClass() != foo.getClass())
			return false;

		// and the magic # gotta match too
		return mIdent == ((Room) foo).mIdent;
	}

	// create and return the universal accessor, this is also used by
	// the toString function in MudData.
	public String				UID() {
		return "#r" + mIdent;
	}

	//
	// simple accessors
	//

	// The name of the room
	public native String		Name();

	// The rooms description
	public native String		Description();

	// the vnum of this room
	public native int			Number();

	// Zone this room is a part of (Note that this is NOT a persistent
	// value and hence may very well be useless)
	public native int			Zone();

	// terrain type and valid values
	public native int			Terrain();
	public final static int			SECT_INSIDE = 0;
	public final static int		    SECT_CITY = 1;
	public final static int		    SECT_FIELD = 2;
	public final static int		    SECT_FOREST = 3;
	public final static int		    SECT_HILLS = 4;
	public final static int		    SECT_MOUNTAIN = 5;
	public final static int		    SECT_WATER_SWIM = 6;
	public final static int		    SECT_WATER_NOSWIM = 7;
	public final static int		    SECT_AIR = 8;
	public final static int		    SECT_UNDERWATER = 9;
	public final static int		    SECT_DESERT = 10;

	// how well lit the room currently is
	public native int			Light();

	// miscellaneous flags affecting the room and the possible values
	public native int			Flags();
    public final static int		    DARK = 1;
    public final static int			DEATH = 2;
    public final static int		    NO_MOB = 4;
    public final static int		    INDOORS	= 8;
    public final static int		    PEACEFUL = 16;
    public final static int		    NOSTEAL	= 32;
    public final static int		    NO_TRAVEL_OUT = 64;
    public final static int		    NO_MAGIC = 128;
    public final static int		    TUNNEL = 256;
    public final static int		    NO_TRAVEL_IN = 512;
    public final static int		    SILENCE = 1024;
    public final static int		    NO_PUSH = 2048;
    public final static int		    IMMORT_RM = 4096;
    public final static int		    GOD_RM = 8192;
    public final static int		    NO_RECALL = 16384;
	public final static int		    HOSPITAL = 32768;
    public final static int		    LARGE_RM = (1 << 16);
    public final static int		    NO_DEATH = (1 << 17);
    public final static int		    SACRED = (1 << 18);
    public final static int		    CIVILIZED = (1 << 19);
    public final static int		    NO_SUMMON = (1 << 20);

	// a vector of all the objects in the room
	public native Thing[]		Contents();

	// move a Thing from wherever it currently is to this room
	public native void			AddThing(Thing iThing);

	// a vector of all the people in the room
	public native Mobile[]		People();

	// move a Mobile from wherever it currently is to this room
	public native void			AddMobile(Mobile iMobile);

	// our room number
	private int mIdent;
}
