//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

//
// CharSpecial - a Special proc to be attached to a Mobile.
//
class CharSpecial extends Special {
	public CharSpecial(MudData iOwner, String iArgs, int iPointer) {
		// cast iOwner to Mobile even though it's unnecessary to get
		// type-checking.  If it's not really a Mobile then we'll get
		// an exception (IllegalTypeCast)
		super((Mobile) iOwner, iArgs, iPointer);
	}

	// for simplicity cast and return the owner field
	public Mobile Owner() {
		return (Mobile) owner;
	}
}





