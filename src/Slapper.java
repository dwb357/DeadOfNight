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

		SetInterest(0);					// turn off all interests
		AddInterest(occurCommand);		// we want commands
		AddInterest(occurReceive);		// and receive
	}

	// if somebody tries to say something we interrupt them and slap them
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

	// if somebody gives us something mouth off and throw it on the floor
	public int Receive(MudData iTarg,
					   Mobile iActor,
					   int iCmd,
					   Object iArg) {
		Owner().DoCommand("say You can't buy me off with cheap trinkets!");
		Owner().DoCommand("drop " + iArg);

		return 1;
	}
}
