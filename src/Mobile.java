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

	public String				Type() {
		return "#MOBILE";
	}

	// create and return the universal accessor
	public String				UID() {
		return "#c" + mIdent;
	}

	// send a message to this character
	native public void			Send(String str);

	// accessors for some common fields
	native public String		Keywords();
	native public String		Name();
	native public String		Title();
	native public String		ShortDesc();
	native public String		LongDesc();

	// our identifying key 
	private int					mIdent;
}


