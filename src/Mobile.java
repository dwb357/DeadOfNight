//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

//
// Mobile's including players, polymorphs, and non-players
//
class Mobile extends MudData {
	// Initialize a Mobile -- In reality I don't think Mobile's can
	// ever be created from java...  They should probably have to be
	// created by the VM and returned, most likely through the
	// "FindChar" static methods.
	public Mobile(int iIdent) {
		mIdent = iIdent;
	}

	// what type of thing are we
	public String				Type() {
		return "#MOBILE";
	}

	// comparison
	public boolean				equals(Object foo) {
		// must be same class
		if(getClass() != foo.getClass())
			return false;

		// and the magic # gotta match too
		return mIdent == ((Mobile) foo).mIdent;
	}

	// create and return the universal accessor, this is also used by
	// the toString function in MudData.
	public String				UID() {
		return "#c" + mIdent;
	}

	//
	// accessors for some common fields, no sets for now, I'm really
	// not sure how good an idea that is yet.
	//

	// the mobiles keywords
	native public String		Keywords();

	// the mobile's name, or what get's used when the mob takes an action
	native public String		Name();

	// the title, only valid for players
	native public String		Title();

	// the long description which is used when the room is displayed
	native public String		LongName();
	
	// the description, used when somebody "look at <mobile>"
	native public String		Description();

	//
	// actions
	//

	// send a message to this character
	native public void			Send(String str);

	// have this character execute a command
	native public void			DoCommand(String str);

	// give this character an item
	native public void			AddThing(Thing item);

	// create a new mobile given a vnum
	native static public Mobile	Create(int vnum);

	// our identifying key 
	private int					mIdent;
}

