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

	// our identifying key 
	private int					mIdent;
}
