//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

import java.lang.String;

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

	// send a message to this character
	native public void			Send(String str);

	// have this character execute a command
	native public void			DoCommand(String str);

	// accessors for some common fields, no sets for now, I'm really
	// not sure how good an idea that is yet.
	native public String		Keywords();
	native public String		Name();
	native public String		Title();
	native public String		ShortDesc();
	native public String		LongDesc();

	// our identifying key 
	private int					mIdent;
}
