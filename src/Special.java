//
// Copr. 1999 - David W. Berry -- All rights reserved.
//

package com.greenwing.mud;

import java.lang.String;
import java.lang.Object;

//
// a generic special proc that can be attached to a room, mobile, or
// character, much of the processing is common between the 3 and since
// there's no way to have a template class a super class is used
// instead.  Note that it's an abstract class so we can't actually
// create a "Special" but have to create one of the type-specific
// sub-classes instead.
//
abstract class Special {
	// create a new special proc object attached to iOwner and with
	// the attached argument string
	public Special(MudData iOwner, String iArgs, int iPointer) {
		owner = iOwner;
		pointer = iPointer;
		DefaultArguments();
		ParseArguments(iArgs);
	}

	// set default values for any options
	public void DefaultArguments() {
	}

	// parse the argument string
	public void ParseArguments(String iArgs) {
	}

	// define the types of occurrence, copied from and must remain in
	// sync with occur.h

	// generic occurrences
	static final int occurCommand = 0;		// interpret commands
	static final int occurCreate = 1;		// created
    static final int occurDelete = 2;		// deleted
    static final int occurHuh = 3;			// undefined command
    static final int occurInit = 4;			// one-time initialization
    static final int occurFree = 5;			// released from memory
    static final int occurClone = 6;		// copied
    static final int occurEnter = 7;		// somebody entered the room
    static final int occurLeft = 8;			// somebody left the room
    static final int occurDropped = 9;		// something dropped
											// something in the room
    static final int occurPicked = 10;		// something picked up in
											// the room

	// room specific selectors

	// mob specific selectors
    static final int occurIdle = 11;		// twiddle your thumbs dood
    static final int occurCombat = 12;		// hit him again sam
    static final int occurDeath = 13;		// killed by another
    static final int occurKill = 14;		// mob killed another
    static final int occurReceive = 15;		// somebody gave you something
    static final int occurPay = 16;			// somebody paid you gold
    static final int occurFume = 17;		// aggr mob about to attack
    static final int occurAbandon = 18;		// not following no more
    static final int occurDamage = 19;		// mob takes damage

	// object specific selectors
    static final int occurGive = 20;		// about to be given away
    static final int occurSteal = 21;		// about to be stolen
    static final int occurDrop = 22;		// about to be dropped

	//
	// basic interface, all occurences come through here to be parsed
	// out into the individual event handlers.  If Handle returns 0
	// the event passing will terminate with this call.  If it returns
	// anything other than 0 the passing will continue as normal.  For
	// most things 0 should be returned.
	//
	public int Handle(MudData iTarg,
					  Mobile iActor,
					  int iType,
					  int iCmd,
					  Object iArg) throws MudException {

		// just switch out into one of the more specific event types
		switch(iType)
		{
			// generic events
		case occurCommand:	return Command(iTarg, iActor, iCmd, iArg);
		case occurCreate:	return Create(iTarg, iActor, iCmd, iArg);
		case occurDelete:	return Delete(iTarg, iActor, iCmd, iArg);
		case occurHuh:		return Huh(iTarg, iActor, iCmd, iArg);
		case occurInit:	    return Init(iTarg, iActor, iCmd, iArg);
		case occurFree:	    return Free(iTarg, iActor, iCmd, iArg);
		case occurClone:	return Clone(iTarg, iActor, iCmd, iArg);
		case occurEnter:	return Enter(iTarg, iActor, iCmd, iArg);
		case occurLeft:	    return Left(iTarg, iActor, iCmd, iArg);
		case occurDropped:	return Dropped(iTarg, iActor, iCmd, iArg);
		case occurPicked:	return Picked(iTarg, iActor, iCmd, iArg);

			// mobile specific events
		case occurIdle:	    return Idle(iTarg, iActor, iCmd, iArg);
		case occurCombat:	return Combat(iTarg, iActor, iCmd, iArg);
		case occurDeath:	return Death(iTarg, iActor, iCmd, iArg);
		case occurKill:	    return Kill(iTarg, iActor, iCmd, iArg);
		case occurReceive:	return Receive(iTarg, iActor, iCmd, iArg);
		case occurPay:	    return Pay(iTarg, iActor, iCmd, iArg);
		case occurFume:	    return Fume(iTarg, iActor, iCmd, iArg);
		case occurAbandon:	return Abandon(iTarg, iActor, iCmd, iArg);
		case occurDamage:	return Damage(iTarg, iActor, iCmd, iArg);

			// object specific events
		case occurGive:	    return Give(iTarg, iActor, iCmd, iArg);
		case occurSteal:	return Steal(iTarg, iActor, iCmd, iArg);
		case occurDrop:	    return Drop(iTarg, iActor, iCmd, iArg);

		default:
			throw new MudException("Unknown event type: " + iType);
		}
	}

	//
	// each of the event handlers is defined below.  None of them does
	// anything by default.
	// iTarg	- the MudData that this special proc is attached to.
	// iActor	- the Mobile that's actually taking some action
	// iCmd		- the cmd no for Command or other data for other types
	//			of events.
	// iArg		- More information, very depending on the actual event
	//			type being processed
	//

	// Command - a player has issued a command recognized by the
	// interpreter.  If 0 is returned the interpreter will actually
	// continue to execute the command.  If a non-zero value is
	// returned the command will be aborted and NOT processed.
	// On input iArg is a String containing the rest of the command
	// line (after the actual command itself)
	public int Command(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Create - an instance of this special proc has been created.
	// This should not be used except by Malice.
	public int Create(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Delete - this instance is about to be deleted.  This should not
	// be used except by Malice.
	public int Delete(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Huh - similar to Command, but Huh is called if the command is
	// NOT recognized by the interpreter.  This allows a special proc
	// to respond to commands which are not in the normal command
	// table.  On entry iArg is a String containing the entire command
	// line as typed by the user.
	public int Huh(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Init - initialize the special proc.  iArg is the String
	// containing the proc specification after the actual proc name.
	// This can be used to specify options to customize the operation
	// of the proc.
	public int Init(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Free - the memory associated with the owner is about to be
	// freed.  This should not be used accept by Malice.
	public int Free(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Clone - the MudData this object is attached to is being
	// cloned.  Special procs are normally attached to the "prototype"
	// which is cloned and placed in the game.  When the prototype is
	// cloned a "Clone" message get's sent to each of the new
	// instances.  Pending further clarification this should not be
	// used except by Malice.
	public int Clone(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Enter - iActor has just entered this room.  Only applicable if
	// iTarg is a Room.
	public int Enter(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Left - iActor has about to leave this room.  Only applicable if
	// iTarg is a Room.
	public int Left(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Dropped - iActor has just dropped iArg in this room.  Only
	// applicable if iTarg is a Room
	public int Dropped(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Picked - iActor has just picked up iArg in this room.  Only
	// applicable if iTarg is a Room.
	public int Picked(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Idle - Mobs with occurIdle in their interests will periodically
	// receive a Idle message.
	public int Idle(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Combat - A mob in combat will receive a combat message when
	// it's time for it to take some combat action.
	public int Combat(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Death - This mob has been killed.  iActor will be the mob that
	// struck the fatal blow.
	public int Death(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Kill - This mob has killed another.  iActor is the unfortunate
	// victim.
	public int Kill(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Receive - This mob has been give iArg by iActor.
	public int Receive(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Pay - This mob has received gold from iActor.  The exact amount
	// is in the java/lang/Integer iArg
	public int Pay(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Fume - This mob is about to attack somebody and needs a good
	// first-strike.  What a time for a thief to backstab :)
	public int Fume(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Abandon - This mob has become uncharmed.
	public int Abandon(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Damage - This mob has suffered damage at the hands of iActor.
	// The actual type of damage is specified by iCmd:
	//	1 - Hitpoints was lost
	//	2 - Mana was lost
	//	3 - Movement was lost
	// The amount of the loss is specified by the java/lang/Integer
	// iArg.  Note that if iArg is < 0 then victim was actually healed.
	public int Damage(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Give - This Thing has been given to iActor.
	public int Give(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Steal - This Thing has been stolen by iActor
	public int Steal(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// Drop - This thing has been dropped by iActor
	public int Drop(MudData iTarg, Mobile iActor, int iCmd, Object iArg) {
		return 0;
	}

	// manipulate the interest list.  The interest list determines
	// what events will be forwarded to this special proc.  Interest
	// is a bit vector of occur* values specified above.  The easiest
	// way to manipulate these values is probably to use the
	// AddInterest and RemoveInterest routines.
	native public int GetInterest();
	native public void SetInterest(int iInterest);
	public void AddInterest(int iInterest) {
		SetInterest(GetInterest() | (1 << iInterest));
	}
	public void RemoveInterest(int iInterest) {
		SetInterest(GetInterest() & ~(1 << iInterest));
	}

	protected MudData owner;	// the thing (room, mob, object) to
								// which we're attached
	private int	pointer;		// pointer to the underlying
								// SpecialProc structure.  Note that
								// this isn't REALLY an integer so it
								// needs no accessors and really
								// shouldn't be mucked with.
}


