//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

import java.lang.String;

// common ancestor to all mud-sourced objects.  Mostly this is
// involved in saving the common type for inherited classes.  While we
// store the Identifier we're really doing that for the sub-class
// since they identifiers are sub-class specific

abstract class MudData {

	// Initialize the only fields we care about.  Almost everything in
	// all of these classes are virtual functions.
	public MudData() {
	}

	// standard operator so string + MudData will work
	public String toString() {
		return UID();
	}

	// what type of thing are we
	public String				Type() {
		return "#undef";
	}

	// a universal accessor for how to do things to us in commands
	public String				UID() {
		return "#undef";
	}

	// accessors for the only common field these things really have,
	// the name
	public abstract String		Name();
}
