//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

//
// Slapper - just a sample of what a simple special proc can do.  This
// CharSpecial intercepts any "say" commands in the room and spouts
// off.
//
class Slapper extends CharSpecial {
	public Slapper(MudData iOwner, String iArgs, int iPointer) {
		super(iOwner, iArgs, iPointer);

		// we only want to see commands
		SetInterest(1 << occurCommand);
	}

	public int Command(MudData iTarg,
					   Mobile iActor,
					   int iCmd,
					   Object iArg) {
		// Make sure we're not interrupting ourselves
		if(iTarg.equals(iActor))
			return 0;

		// Check for a Say command
		if(iCmd == 17) {
			// mouth off
			Owner().DoCommand("say WHO ASKED YOU?");

			// slap the offender
			Owner().DoCommand("slap " + iActor);

			// and don't let them continue
			return 1;
		}

		// if it's not a say command go ahead and let them do it
		return 0;
	}
}
