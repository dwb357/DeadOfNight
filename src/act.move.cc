/* ************************************************************************
 *  file: act.movement.c , Implementation of commands      Part of DIKUMUD *
 *  Usage : Movement commands, close/open & lock/unlock doors.             *
 *  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
 * Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/12/12 13:30:39 $
*  $Revision: 1.84 $
 ************************************************************************* */

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "interp.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "trap.h"
#include "act.h"
#include "spell_util.h"
#include "utility.h"
#include "constants.h"
#include "multiclass.h"
#include "util_str.h"
#include "find.h"
#include "race.h"
#include "magicutils.h"
#include "utils.h"
#include "periodic.h"
#include "constants.h"
#include "vnum.h"
#include "track.h"
#include "skills.h"
#include "util_num.h"
#include "ringlog.h"

/* forward declarations */
bool CanFollow(char_data* ch, char_data* leader);

/*
  Some new movement commands for diku-mud.. a bit more object oriented.
  */

void NotLegalMove(char_data *ch) {
    send_to_char("Alas, you cannot go that way...\n\r", ch);
}


bool ValidMove(char_data *ch, int dir) {
    room_direction_data	*exitp;

    exitp = EXIT(real_roomp(ch->in_room), dir);

    if (affected_by_spell(ch, SPELL_WEB)) {
        if (!saves_spell(ch, SAVING_PARA, 0)) {
            send_to_char("You are entrapped in sticky webs!\n\r", ch);
            WAIT_STATE(ch, PULSE_VIOLENCE);
            return false;
        } else {
            affect_from_char(ch, SPELL_WEB);
            send_to_char("You pull free from the sticky webbing!\n\r", ch);
        }
    }
    char_data* horse;
    if ( (horse = FindChar(MOUNTED(ch)))) {
        if (GET_POS(horse) < POSITION_STANDING) {
            send_to_char("Your mount must be standing.\n\r", ch);
            return false;
        }
        if (ch->in_room != horse->in_room) {
            Dismount(ch, POSITION_STANDING);
        }
    }

    if (!exit_ok(exitp,NULL)) {
        NotLegalMove(ch);
        return false;
    }

    if (IS_SET(exitp->exit_info, EX_CLOSED) &&
            (!IS_SET(ch->mob_act, ACT_LIQUID) ||
             IS_SET(exitp->exit_info, EX_SECRET))) {
        if(IS_SET(exitp->exit_info, EX_SECRET))
            NotLegalMove(ch);
        else if(exitp->keyword)
            print_ch(ch, "The %s seems to be closed.\n\r",
                     fname(exitp->keyword));
        else
            send_to_char("The door seems to be closed.\n\r", ch);

        return false;
    }

    room_data *rp = real_roomp(exitp->to_room);

    if(!rp) {
        print_log("bogus exit %s from %ld to %ld",
                  (const char*) dirs[dir], ch->in_room, exitp->to_room);
        return false;
    }

    if((IsUndead(ch) || IsVampire(ch)) && IS_SET(rp->room_flags, SACRED)) {
        send_to_char("You shrink away from the holy ground\n\r", ch);
        return false;
    }

    if (IS_SET(rp->room_flags, IMMORT_RM) && !IS_GOD(ch)) {
        send_to_char("Who do you think you are, an Immortal?\n\r", ch);
        return false;
    }

    if (IS_SET(rp->room_flags, GOD_RM) && (GET_TRUST(ch) < TRUST_LORD)) {
        send_to_char("Who do you think you are, a Lord?\n\r", ch);
        return false;
    }

    if (IS_SET(rp->room_flags, TUNNEL) &&
            MobCountInRoom(rp) > rp->moblim &&
            !IS_IMMORTAL(ch)) {
        send_to_char("Sorry, there is no room to get in there.\n\r", ch);
        return false;
    }

    if(MOUNTED(ch) && (IS_SET(rp->room_flags, INDOORS) ||
                       IS_SET(rp->room_flags, DEATH))) {
        send_to_char("Your mount refuses to go that way.\n\r", ch);
        return false;
    }

    if (IS_SET(ch->mob_act, ACT_HUGE) &&
            IS_SET(rp->room_flags, INDOORS) &&
            !IS_SET(rp->room_flags, LARGE_RM)) {
        send_to_char("Sorry, but you are much too big to fit in there.\n\r",
                     ch);
        return false;
    }

    return true;
}

bool RawMove(char_data *ch, int dir)
{
    int need_movement, new_r, x;
    bool has_boat;
    room_data *from_here, *to_here;
    char_data* mount;

    ring_log(NULL, "RawMove(%s, %d)\n", GET_NAME(ch).c_str(), dir);

    if(IS_SET(ch->mob_act, ACT_IMMOBILE))
    {
	ring_log(NULL, "~RawMove(%s, %d): IMMOBILE\n", GET_NAME(ch).c_str(), dir);
        return false;
    }

    ring_log(NULL, "special(%s, %d)\n", GET_NAME(ch).c_str(), dir + 1);
    if (special(ch,(CmdType) (dir+1), ""))	/* Check for special routines(North is 1)*/
    {
	ring_log(NULL, "~RawMove(%s, %d): special\n", GET_NAME(ch).c_str(), dir);
        return false;
    }

    ring_log(NULL, "ValidMove(%s, %d)\n", GET_NAME(ch).c_str(), dir);
    if (!ValidMove(ch, dir))
    {
	ring_log(NULL, "~RawMove(%s, %d): !ValidMove\n", GET_NAME(ch).c_str(), dir);
        return false;
    }

    ring_log(NULL, "charm check\n");
    {
	char_data* master;
	if (IS_AFFECTED(ch, AFF_CHARM) &&
	    NULL != (master = FindChar(ch->master)) &&
            (ch->in_room == master->in_room))
	{
	    act("$n bursts into tears.", false, ch, 0, 0, TO_ROOM);
	    act("You burst into tears at the thought of leaving $N",
		false, ch, 0, master, TO_CHAR);
	    ring_log(NULL, "~RawMove(%s, %d): !Charmed\n", GET_NAME(ch).c_str(), dir);
	    return false;
	}
    }

    if(NULL == (from_here = real_roomp(ch->in_room)))
    {
	ring_log(NULL, "~RawMove(%s, %d): bad from room: %ld\n",
		 GET_NAME(ch).c_str(), dir, ch->in_room);
	return false;
    }
    if(NULL == (from_here->dir_option[dir]))
    {
	ring_log(NULL, "~RawMove(%s, %d): illegal exit\n",
		 GET_NAME(ch).c_str(), dir);
	return false;
    }
    new_r = from_here->dir_option[dir]->to_room;
    if(NULL == (to_here = real_roomp(new_r)))
    {
	ring_log(NULL, "~RawMove(%s, %d): bad to room: %d\n",
		 GET_NAME(ch).c_str(), dir, new_r);
	return false;
    }

    /* Allow mounts to cross stay_zone and no_mob */
    /* Keep out charging monsters from no_mob and stay_zoned */
    if(!IS_PC(ch) &&
       !IS_AFFECTED(ch, AFF_CHARM) &&
       IS_SET(ch->mob_act, ACT_STAY_ZONE) &&
       (to_here->zone != from_here->zone))
    {
	ring_log(NULL, "~RawMove(%s, %d): stay_zone\n",
		 GET_NAME(ch).c_str(), dir);
	return false;
    }

    ring_log(NULL, "spell shield check\n");
    if(affected_by_spell(ch, SKILL_SPELL_SHIELD))
    {
        affect_from_char(ch, SKILL_SPELL_SHIELD);
        act("As $n moves, the globe around $m flares and dies.",
            true, ch, NULL, NULL, TO_NOTVICT);
        send_to_char("As you move, the globe around you flares and dies!\n\r",
		     ch);
    }

    ring_log(NULL, "movement calcs\n");
    if (IS_AFFECTED(ch,AFF_FLYING))
    {
        need_movement = 1;
        if (IS_SET(to_here->room_flags, INDOORS))
            need_movement += 2;
    }
    else
    {
        need_movement = (movement_loss[from_here->sector_type]+
                         movement_loss[to_here->sector_type]) / 2;
    }

    if(!IS_IMMORTAL(ch))
    {
        /*
         *  Movement in water_nowswim
         */
        if((from_here->sector_type == SECT_WATER_NOSWIM) ||
                (to_here->sector_type == SECT_WATER_NOSWIM))
	{
	    ring_log(NULL, "water movement\n");
            if((mount = FindChar(MOUNTED(ch))) != 0)
	    {
                if(!IS_AFFECTED(mount, AFF_FLYING))
		{
                    if(Breaths(mount) && !IS_AFFECTED(mount,AFF_WATERBREATH))
		    {
			ring_log(NULL, "~RawMove(%s, %d): mount !WATERBREATH\n",
				 GET_NAME(ch).c_str(), dir);
                        send_to_char(
"Your mount would have to fly or swim to go there.\n\r", ch);
                        return false;
                    }
                    if(Breaths(ch) && !IS_AFFECTED(ch, AFF_WATERBREATH))
		    {
			ring_log(NULL, "~RawMove(%s, %d): !WATERBREATH\n",
				 GET_NAME(ch).c_str(), dir);
                        send_to_char(
"You would need to swim to go there.\n\r", ch);
                        return false;
                    }
                }
            }
	    else if(!IS_AFFECTED(ch, AFF_FLYING))
	    {
                has_boat = false;
                /* See if char is carrying a boat */

                OBJ_IN_GDLIST(obj, ch->carrying) {
                    if (obj->type_flag == ITEM_BOAT)
                        has_boat = true;
		} END;

                if (Breaths(ch) && !has_boat && !IS_AFFECTED(ch, AFF_WATERBREATH))
		{
		    ring_log(NULL, "~RawMove(%s, %d): no boat\n",
			     GET_NAME(ch).c_str(), dir);
                    send_to_char("You need a boat to go there.\n\r", ch);
                    return false;
                }
                if (has_boat)
                    need_movement = 1;
            }
        }

        /*
          Movement in SECT_AIR
        */
        if ((from_here->sector_type == SECT_AIR) ||
	    (to_here->sector_type == SECT_AIR))
	{
	    ring_log(NULL, "air movement\n");
            if((mount = FindChar(MOUNTED(ch))) != 0)
	    {
                if(!IS_AFFECTED(mount, AFF_FLYING))
		{
		    ring_log(NULL, "~RawMove(%s, %d): mount !FLY\n",
			     GET_NAME(ch).c_str(), dir);
                    send_to_char(
                        "Your mount would have to fly to go there!\n\r", ch);
                    return false;
                }
            }
	    else if (!IS_AFFECTED(ch,AFF_FLYING))
	    {
		ring_log(NULL, "~RawMove(%s, %d): !FLY\n",
			 GET_NAME(ch).c_str(), dir);
                send_to_char("You would have to fly to go there!\n\r",ch);
                return false;
            }
        }


        /*
          Movement in SECT_UNDERWATER
        */
        if ((from_here->sector_type == SECT_UNDERWATER) ||
	    (to_here->sector_type == SECT_UNDERWATER))
	{
	    ring_log(NULL, "underwater movement\n");
            if (Breaths(ch) && !IS_AFFECTED(ch,AFF_WATERBREATH))
	    {
		ring_log(NULL, "~RawMove(%s, %d): !gills\n",
			 GET_NAME(ch).c_str(), dir);
                send_to_char("You would need gills to go there!\n\r",ch);
                return false;
            }

            if ((mount = FindChar(MOUNTED(ch))) && Breaths(mount) &&
		!IS_AFFECTED(mount, AFF_WATERBREATH))
	    {
		ring_log(NULL, "~RawMove(%s, %d): mount !gills\n",
			 GET_NAME(ch).c_str(), dir);
                send_to_char("Your mount would need gills to go there!\n\r",
                             ch);
                return false;
            }
        }
    }

    ring_log(NULL, "encumberance check\n");
    if(IsEncumbered(ch, &x))
    {
        x += 1;
        need_movement *= x;
        if (number(1, 3) == 1)
            send_to_char("You tire quickly from being so overburdened.\n\r",
			 ch);
    }
    else if(IS_AFFECTED(ch, AFF_FREEACTION))
        need_movement = 0;

    if (IS_SET(ch->mob_act, ACT_LIQUID))
        need_movement *= 15; /* very expensive to move in this form */

    ring_log(NULL, "movement check\n");
    if(NULL == (mount = FindChar(MOUNTED(ch))))
    {
        if (GET_MOVE(ch)<need_movement)
	{
	    ring_log(NULL, "~RawMove(%s, %d): exhausted\n",
		     GET_NAME(ch).c_str(), dir);
            send_to_char("You are too exhausted.\n\r",ch);
            return false;
        }
    }
    else
    {
        if (GET_MOVE(mount)<need_movement)
	{
	    ring_log(NULL, "~RawMove(%s, %d): mount exhausted\n",
		     GET_NAME(ch).c_str(), dir);
            send_to_char("Your mount is too exhausted.\n\r", ch);
            return false;
        }
    }

    ring_log(NULL, "use_move(%s, %d)\n",
	     GET_NAME(mount ? mount : ch).c_str(), need_movement);
    if (!IS_IMMORTAL(ch))
	use_move(mount ? mount : ch, need_movement);

    // if they're sneaking and hiding, see if they were successful
    ring_log(NULL, "hide check\n");
    if(IS_AFFECTED(ch, AFF_SNEAK) && IS_AFFECTED(ch, AFF_HIDE))
    {
	if(IS_PC(ch)		// mobs always succeed
	   && !IS_IMMORTAL(ch)	// immortals always succeed
	   && (number(1, 101) > GET_SKILL(ch, SKILL_SNEAK)))
	    unhide(ch);
    }

    ring_log(NULL, "Racial check\n");
    if(IsRacialEnviro(ch,from_here,to_here,SECT_HILLS)    ||
       IsRacialEnviro(ch,from_here,to_here,SECT_MOUNTAIN) ||
       IsRacialEnviro(ch,from_here,to_here,SECT_FOREST))
    {
        need_movement/=2; /* some races move better in their innate enviro */
        if (number(1, 10) > 7)
            send_to_char(
"You take a deep breath and revel in your native surroundings.\n\r", ch);
    }

    /*
     *  nail the unlucky with traps.
     */
    ring_log(NULL, "trap check: %s\n", GET_NAME(mount ? mount : ch).c_str());
    if (CheckForMoveTrap(mount ? mount : ch, dir))
    {
	ring_log(NULL, "~RawMove(%s, %d): trap\n",
		 GET_NAME(ch).c_str(), dir);
	return false;
    }

    if (IS_SET(real_roomp(ch->in_room)->dir_option[dir]->exit_info, EX_CLOSED)
	&& IS_SET(ch->mob_act, ACT_LIQUID))
        send_to_char("You seep through the cracks and crevices...\n\r", ch);

    ring_log(NULL, "moving chars\n");
    if(NULL != mount)
    {
        char_from_room(ch);
        char_to_room(ch, new_r);
        char_from_room(mount);
        char_to_room(mount, new_r);
    }
    else
    {
        char_from_room(ch);
        char_to_room(ch, new_r);
    }

    ring_log(NULL, "do_look\n");
    do_look(ch, "\0", cmdLook);

    ring_log(NULL, "environment check\n");
    if(wilderness(ch) &&
       (HasClass(ch, CLASS_DRUID) || HasClass(ch, CLASS_RANGER)))
        send_to_char("Your natural environment causes you to feel stronger.\n\r", ch);

    if (IS_SET(to_here->room_flags, DEATH) && !IS_IMMORTAL(ch))
    {
	ring_log(NULL, "do_death_trap\n");
        do_death_trap(ch);
	ring_log(NULL, "~RawMove(%s, %d): death trap\n",
		 GET_NAME(ch).c_str(), dir);
        return false;
    }

    /*
    **  do something with track
    */

    if (ch->hunt_info && ch->desc)
    {
	ring_log(NULL, "track\n");
        if(IS_PC(ch))
            send_to_char("You search for a trail.\n\r", ch);
        track(ch);
        WAIT_STATE(ch, PULSE_VIOLENCE);
    }

    ring_log(NULL, "~RawMove(%s, %d): success\n",
	     GET_NAME(ch).c_str(), dir);

    return true;
}



bool MoveOne(char_data *ch, int dir) {
    int was_in;

    ring_log(NULL, "MoveOne(%s, %d)\n", GET_NAME(ch).c_str(), dir);

    was_in = ch->in_room;
    if (RawMove(ch, dir)) {	/* no error */
        DisplayOneMove(ch, dir, was_in);
        return true;
    } else
        return false;

}

void MoveGroup(char_data *ch, int dir) {
    char_data* heap_ptr[50];
    int was_in, i, heap_top, heap_tot[50];

    ring_log(NULL, "MoveGroup(%s, %d)\n", GET_NAME(ch).c_str(), dir);

    /*
     *   move the leader. (leader never duplicates)
     */
    was_in = ch->in_room;
    if (RawMove(ch, dir)) {	/* no error */
        DisplayOneMove(ch, dir, was_in);
        if (!ch->followers.empty()) {
            heap_top = 0;
            EACH_FOLLOWER(ch, dude) {
                /*
                 *  compose a list of followers, w/heaping
                 */
                if (was_in == dude->in_room &&
                        GET_POS(dude) >= POSITION_STANDING &&
                        !dude->fighting &&
                        !IS_SET(dude->mob_act, ACT_TRAILING)) {
                    act("You follow $N.", false, dude, 0, ch, TO_CHAR);

                    if (!dude->followers.empty()) {
                        MoveGroup(dude, dir);
                    } else {
                        if (RawMove(dude, dir) &&
                                !AddToCharHeap(heap_ptr, &heap_top,
                                               heap_tot, dude)) {
                            DisplayOneMove(dude, dir, was_in);
                        }
                    }
                }
	    } END;

            /*
             *  now, print out the heaped display message
             */
            for (i=0;i<heap_top;i++) {
                if (heap_tot[i] > 1) {
                    DisplayGroupMove(heap_ptr[i], dir, was_in, heap_tot[i]);
                } else {
                    DisplayOneMove(heap_ptr[i], dir, was_in);
                }
            }

            // drag along the trailers
            EACH_FOLLOWER(ch, dude) {
                room_data*	rp;

                if(IS_SET(dude->mob_act, ACT_TRAILING) &&
                        !dude->fighting &&
                        !IS_SET(dude->mob_act, ACT_IMMOBILE) &&
                        (dude->in_room != ch->in_room) &&
                        (rp = real_roomp(dude->in_room))) {
                    for(i = 0 ; i < 6 ; ++i) {
                        room_direction_data* exit = EXIT(rp, i);
                        if(exit && exit->to_room == was_in) {
                            send_to_char("You trail your prey.\n\r", dude);
                            MoveGroup(dude, i);
                            break;
                        }
                    }
                }
            } END;
        }
    }
}

void DisplayOneMove(char_data *ch, int dir, int was_in) {
    DisplayMove(ch, dir, was_in, 1);
}

void DisplayGroupMove(char_data *ch, int dir, int was_in, int total) {
    DisplayMove(ch, dir, was_in, total);
}


void do_move(COMMAND_ARGS) {
    char_data* tmp;

    ring_log(NULL, "do_move(%s, %s, %d)\n", GET_NAME(ch).c_str(), argument, cmd);

    if(NULL != (tmp = FindChar(RIDDEN(ch))))
    {
	ring_log(NULL, "mount moving: mount:%s rider:%s\n",
		 GET_NAME(ch).c_str(), GET_NAME(tmp).c_str());
        if (RideCheck(tmp, 0))
	{
            do_move(tmp, argument, cmd);
	    goto done;
        }
	else
	{
	    ring_log(NULL, "FallOffMount(%s, %s)\n",
		     GET_NAME(tmp).c_str(), GET_NAME(ch).c_str());
            FallOffMount(tmp, ch);

	    ring_log(NULL, "ThrowRider(%s)\n", GET_NAME(ch).c_str());
            ThrowRider(ch, POSITION_SITTING);
        }
    }

    /*
     ** the move is valid, check for follower/master conflicts.
     */

    if(!ch->followers.empty())
    {
        MoveGroup(ch, cmd - 1);
    }
    else
    {
        MoveOne(ch, cmd - 1);
    }

 done:

    ring_log(NULL, "~do_move(%s, %s, %d)\n", GET_NAME(ch).c_str(), argument, cmd);
}

void liquid_move(char_data *ch, int was_in, int dir) {
    bool flag;

    if (IS_SET((real_roomp(was_in)->dir_option[dir])->exit_info, EX_CLOSED))
        flag=true;
    else
        flag=false;

    CHAR_IN_GDLIST(tmp_ch, real_roomp(was_in)->people) {
        if (ch!=tmp_ch && AWAKE(tmp_ch) && CAN_SEE(tmp_ch, ch)) {
            if (flag)
                print_ch(tmp_ch,"%s seeps between the cracks %s.\n\r",
                         PERS(ch, tmp_ch).c_str(), dir_desc[dir]);
            else {
                if( MobVnum(ch) != VAMPIRE_MIST )
                    print_ch(tmp_ch, "%s slithers off %s.\n\r",
                             PERS(ch, tmp_ch).c_str(), dir_desc[dir]);
                else
                    print_ch( tmp_ch, "%s drifts off %s.\n\r",
                              PERS(ch, tmp_ch).c_str(), dir_desc[dir]);
            }
        }
    } END;

    CHAR_IN_GDLIST(tmp_ch, real_roomp(ch->in_room)->people) {
        if (ch!=tmp_ch && AWAKE(tmp_ch) && CAN_SEE(tmp_ch, ch)) {
            if (flag)
                print_ch(tmp_ch,"%s seeps between the cracks %s.\n\r",
                         PERS(ch, tmp_ch).c_str(), dir_from[dir]);
            else {
                if( MobVnum(ch) != VAMPIRE_MIST )
                    print_ch(tmp_ch, "%s slithers in %s.\n\r",
                             PERS(ch, tmp_ch).c_str(), dir_from[dir]);
                else
                    print_ch(tmp_ch, "%s drifts in %s.\n\r",
                             PERS(ch, tmp_ch).c_str(), dir_from[dir]);
            }
        }
    } END;
}


/*
  MoveOne and MoveGroup print messages.  Raw move sends success or failure.
*/

void DisplayMove(char_data *ch, int dir, int was_in, int total) {
    char_data* mount;
    char buf[4][256];

    if (!(real_roomp(was_in))) {
        print_log("Trying to display move with invalid was_in.");
        return;
    }

    if (IS_SET(ch->mob_act, ACT_LIQUID)) {
        liquid_move(ch, was_in, dir);
        return;
    }

    if((mount = FindChar(MOUNTED(ch))) != NULL) {
        snprintf(buf[0], sizeof(buf[0]), "Someone leaves %s, riding on someone.\n\r",
                 (const char*) dirs[dir]);
        snprintf(buf[1], sizeof(buf[1]), "%s leaves %s, riding on someone.\n\r",
                 capitalize(ch->short_descr.c_str()), (const char*) dirs[dir]);
        snprintf(buf[2], sizeof(buf[2]), "Someone leaves %s, riding on %s.\n\r",
                 (const char*) dirs[dir], mount->short_descr.c_str());
        snprintf(buf[3], sizeof(buf[3]), "%s leaves %s, riding on %s.\n\r",
                 capitalize(ch->short_descr.c_str()), (const char*) dirs[dir],
                 mount->short_descr.c_str());
    } else {
        snprintf(buf[0], sizeof(buf[0]), "Someone leaves %s.\n\r", (const char*) dirs[dir]);
        snprintf(buf[1], sizeof(buf[1]), "%s leaves %s.\n\r",
                 capitalize(ch->short_descr.c_str()), (const char*) dirs[dir]);
    }

    CHAR_IN_GDLIST(tmp_ch, real_roomp(was_in)->people) {
        if (ch!=tmp_ch && AWAKE(tmp_ch) &&
                (CAN_SEE(tmp_ch, ch) || (mount && CAN_SEE(tmp_ch, mount))) &&
                (!IS_AFFECTED(ch, AFF_SNEAK) || IS_IMMORTAL(tmp_ch)) &&
                !is_stealthy(tmp_ch, ch)) {
            int	mesg;

            mesg = CAN_SEE(tmp_ch, ch) ? 1 : 0;
            mesg |= (mount && CAN_SEE(tmp_ch, mount)) ? 2 : 0;

            send_to_char(buf[mesg], tmp_ch);
        }
    } END;

    if((mount = FindChar(MOUNTED(ch))) != NULL) {
        snprintf(buf[0], sizeof(buf[0]), "Someone arrives %s, riding on someone.\n\r",
                 (const char*) dir_from[dir]);
        snprintf(buf[1], sizeof(buf[1]), "%s arrives %s, riding on someone.\n\r",
                 capitalize(ch->short_descr.c_str()), (const char*) dir_from[dir]);
        snprintf(buf[2], sizeof(buf[2]), "Someone arrives %s, riding on %s.\n\r",
                 (const char*) dir_from[dir], mount->short_descr.c_str());
        snprintf(buf[3], sizeof(buf[3]), "%s arrives %s, riding on %s.\n\r",
                 capitalize(ch->short_descr.c_str()), (const char*) dir_from[dir],
                 mount->short_descr.c_str());
    } else {
        snprintf(buf[0], sizeof(buf[0]), "Someone arrives %s.\n\r", (const char*) dir_from[dir]);
        snprintf(buf[1], sizeof(buf[1]), "%s arrives %s.\n\r",
                 capitalize(ch->short_descr.c_str()), (const char*) dir_from[dir]);
    }

    CHAR_IN_GDLIST(tmp_ch, real_roomp(ch->in_room)->people) {
        if (ch!=tmp_ch && AWAKE(tmp_ch) &&
	    (CAN_SEE(tmp_ch, ch) || (mount && CAN_SEE(tmp_ch, mount))) &&
	    (!IS_AFFECTED(ch, AFF_SNEAK) || IS_IMMORTAL(tmp_ch)) &&
	    !is_stealthy(tmp_ch, ch)) {
            int	mesg;

            mesg = CAN_SEE(tmp_ch, ch) ? 1 : 0;
            mesg |= (mount && CAN_SEE(tmp_ch, mount)) ? 2 : 0;

            send_to_char(buf[mesg], tmp_ch);
        }
    } END;
}

bool AddToCharHeap(char_data *heap[50], int *top, int total[50],
		   char_data *k) {
    bool found;
    int i;

    if (*top > 50) {
        return false;
    } else {
        found = false;
        for (i=0;(i<*top&& !found);i++) {
            if (*top>0) {
                if ((IS_NPC(k)) &&
                        (k->nr == heap[i]->nr) &&
                        (!strcmp(GET_NAME(k), GET_NAME(heap[i])))) {
                    total[i] += 1;
                    found=true;
                }
            }
        }
        if (!found) {
            heap[*top] = k;
            total[*top] = 1;
            *top+=1;
        }
    }
    return true;
}


void open_door(char_data *ch, int dir)
/* remove all necessary bits and send messages */
{
    room_direction_data *exitp, *back = 0;
    room_data	*rp;
    char	buf[MAX_INPUT_LENGTH];

    rp = real_roomp(ch->in_room);
    if (rp==NULL) {
        print_log("NULL rp in open_door() for %s.", PERS(ch,ch).c_str());
    }

    exitp = rp->dir_option[dir];

    REMOVE_BIT(exitp->exit_info, EX_CLOSED);
    if (exitp->keyword) {
        if (!IS_SET(exitp->exit_info, EX_SECRET)) {
            snprintf(buf, sizeof(buf), "$n opens the %s", fname(exitp->keyword));
            act(buf, false, ch, 0, 0, TO_ROOM);
        } else {
            act("$n reveals a hidden passage!", false, ch, 0, 0, TO_ROOM);
        }
    } else
        act("$n opens the door.", false, ch, 0, 0, TO_ROOM);

    /* now for opening the OTHER side of the door! */
    if (exit_ok(exitp, &rp) &&
            (back = rp->dir_option[rev_dir[dir]]) &&
            (back->to_room == ch->in_room)) {
        REMOVE_BIT(back->exit_info, EX_CLOSED);
        if(!rp->people.empty()) {
            if(back->keyword) {
                act("The $T is opened from the other side.\n\r",
                    false, FindChar(rp->people.back()), 0, fname(back->keyword),
                    ACT_TO_ROOM|ACT_TO_CHAR);
            } else
                act("The door is opened from the other side.\n\r",
                    false, FindChar(rp->people.back()), 0, 0, ACT_TO_ROOM|ACT_TO_CHAR);
        }
    }
}

void do_run(COMMAND_ARGS) {
    char buf[MAX_STRING_LENGTH];
    int keyno;
    room_direction_data *exitdata;
    room_data* rp;

    only_argument(argument, buf);

    if (!*buf) {
        send_to_char("The proper format for this command is RUN <DIRECTION>.\n\r", ch);
        return;
    }

    keyno = search_block(buf, dirs, false);

    if (keyno == -1) {
        send_to_char("Sorry, but that isn't a valid direction to run in.\n\r", ch);
        return;
    }

    if (GET_MOVE(ch) <= 20) {
        send_to_char("You feel too tired to run at this moment.\n\r", ch);
        return;
    }

    char_data* master = FindChar(ch->master);
    if (IS_AFFECTED(ch, AFF_CHARM) && (master) &&
            (ch->in_room == master->in_room)) {
        act("$n bursts into tears.", false, ch, 0, 0, TO_ROOM);
        act("You burst into tears at the thought of running away from $N",
            false, ch, 0, master, TO_CHAR);
        return;
    }

    rp = real_roomp(ch->in_room);

    if (!CAN_GO(rp, keyno)) {
        send_to_char("Do you like to run into things doofus?  Please pick an open direction!", ch);
        return;
    }
    if (!clearpath(ch,ch->in_room,keyno)) {
        send_to_char("To run in that direction seems futile.\n\r", ch);
        return;
    }
    exitdata = rp->dir_option[keyno];
    if((exitdata->to_room)==(ch->in_room)) {
        send_to_char("To run in that direction seems futile.\n\r", ch);
        return;
    }

    send_to_char("You take off, running as fast as you can!\n\r", ch);
    act("$n suddenly takes off, running as fast as they can!",
        true,ch,0,0,TO_ROOM);
    while (CAN_GO(rp, keyno) && (GET_MOVE(ch) > 20) && RawMove(ch, keyno)) {
        DisplayOneMove(ch, keyno, rp->number);
        use_move(ch, 1);
        rp = real_roomp(ch->in_room);
    }

    if (GET_MOVE(ch) > 25) {
        act("$n slows down to a screeching halt, exhausted from their run.",
            true,ch,0,0,TO_ROOM);
        send_to_char("Sorry, but you can not run in this direction any further.\n\r", ch);
    } else {
        act("$n slows down to a screeching halt, panting heavily from their run.",
            true,ch,0,0,TO_ROOM);
        send_to_char("You feel too tired to run any further.\n\r", ch);
    }

}

const char* find_container(char_data* ch,
                           const char* argument,
                           obj_data** objP,
                           int* dirP) {
    char_data*		victim;
    room_direction_data* exit;
    room_data*		rp;
    char			word[256];
    int				dir;

    if(objP)
        *objP = 0;
    if(dirP)
        *dirP = -1;

    argument = one_argument(argument, word);

    if(!*word)
        return "to what?";

    /* first, look for an object in the room */
    if(objP && generic_find(word,
                            FIND_OBJ_INV | FIND_OBJ_ROOM,
                            ch, &victim, objP))
        return NULL;

    if(!dirP)
        return "can't find it";

    /* are they really in a room? */
    if((rp = real_roomp(ch->in_room)) == NULL)
        return "can't find it";

    if((dir = find_exit(ch, word)) >= 0 && EXIT(rp, dir)) {
        *dirP = dir;
        return NULL;
    }

    /* last shot, support anachronistic "open door east"
       NOTE:  SHOULD MOVE THIS INTO find_exit */
    if(*word && !strcmp(word, "door")) {
        argument = one_argument(argument, word);

        if((dir = search_block(argument, dirs, false)) >= 0 &&
                (exit = EXIT(rp, dir)) != NULL) {
            *dirP = dir;
            return NULL;
        }
    }

    return "can't find it";
}

void do_open(COMMAND_ARGS) {
    int door;
    obj_data *obj;
    room_direction_data	*exitp;
    const char*	error;

    if((error = find_container(ch, argument, &obj, &door)) != NULL) {
        send_to_char(error, ch);
        return;
    }

    if(obj) {
        /* this is an object */

        if (obj->type_flag != ITEM_CONTAINER)
            send_to_char("That's not a container.\n\r", ch);
        else if (!IS_SET(obj->value[1], CONT_CLOSED))
            send_to_char("But it's already open!\n\r", ch);
        else if (!IS_SET(obj->value[1], CONT_CLOSEABLE))
            send_to_char("You can't do that.\n\r", ch);
        else if (IS_SET(obj->value[1], CONT_LOCKED))
            send_to_char("It seems to be locked.\n\r", ch);
        else   	{
            REMOVE_BIT(obj->value[1], CONT_CLOSED);
            send_to_char("Ok.\n\r", ch);
            act("$n opens $p.", false, ch, obj, 0, TO_ROOM);
        }
    } else if(door >= 0) {
        /* perhaps it is a door */
        exitp = EXIT(real_roomp(ch->in_room), door);
        if (!IS_SET(exitp->exit_info, EX_ISDOOR))
            send_to_char("That's impossible, I'm afraid.\n\r", ch);
        else if (!IS_SET(exitp->exit_info, EX_CLOSED))
            send_to_char("It's already open!\n\r", ch);
        else if (IS_SET(exitp->exit_info, EX_LOCKED))
            send_to_char("It seems to be locked.\n\r", ch);
        else {
            open_door(ch, door);
            send_to_char("Ok.\n\r", ch);
        }
    } else {
        print_ch(ch, "Ack!  error here\n\r");
        print_log("find_container returned unexpected success");
    }
}


void do_close(COMMAND_ARGS) {
    int door;
    room_direction_data *back = 0, *exitp;
    obj_data *obj;
    room_data	*rp;
    const char* error = NULL;

    if((error = find_container(ch, argument, &obj, &door)) != NULL) {
        send_to_char(error, ch);
        return;
    }

    if(obj) {
        /* this is an object */
        if (obj->type_flag != ITEM_CONTAINER)
            send_to_char("That's not a container.\n\r", ch);
        else if (IS_SET(obj->value[1], CONT_CLOSED))
            send_to_char("But it's already closed!\n\r", ch);
        else if (!IS_SET(obj->value[1], CONT_CLOSEABLE))
            send_to_char("That's impossible.\n\r", ch);
        else {
            SET_BIT(obj->value[1], CONT_CLOSED);
            send_to_char("Ok.\n\r", ch);
            act("$n closes $p.", false, ch, obj, 0, TO_ROOM);
        }
    } else if(door >= 0) {
        /* Or a door */
        rp = real_roomp(ch->in_room);
        exitp = EXIT(rp, door);
        if (!IS_SET(exitp->exit_info, EX_ISDOOR))
            send_to_char("That's absurd.\n\r", ch);
        else if (IS_SET(exitp->exit_info, EX_CLOSED))
            send_to_char("It's already closed!\n\r", ch);
        else {
            SET_BIT(exitp->exit_info, EX_CLOSED);
            if (exitp->keyword)
                act("$n closes the $F.", 0, ch, 0, exitp->keyword,
                    TO_ROOM);
            else
                act("$n closes the door.", false, ch, 0, 0, TO_ROOM);
            send_to_char("Ok.\n\r", ch);
            /* now for closing the other side, too */
            if (exit_ok(exitp,&rp) &&
                    (back = rp->dir_option[rev_dir[door]]) &&
                    (back->to_room == ch->in_room) ) {
                char buf[256];

                SET_BIT(back->exit_info, EX_CLOSED);

                snprintf(buf, sizeof(buf), "The %s closes quietly.\n\r",
                         back->keyword ? fname(back->keyword) : "door");
                send_to_room(buf, exitp->to_room);
            }
        }
    } else {
        print_ch(ch, "Ack!  error here\n\r");
        print_log("find_container returned unexpected success");
    }
}


bool has_key(char_data *ch, int key) {

    OBJ_IN_GDLIST(obj, ch->carrying) {
        if(ObjVnum(obj) == key)
            return true;
    } END;

    obj_data* obj;
    if ((obj=FindObject(ch->equipment[WEAR_OFFHAND])))
        if(ObjVnum(obj) == key)
            return true;

    return false;
}


void do_lock(COMMAND_ARGS) {
    int door;
    room_direction_data *back = 0, *exitp;
    obj_data *obj;
    room_data *rp;
    const char* error;

    if((error = find_container(ch, argument, &obj, &door)) != NULL)
        send_to_char(error, ch);
    else if(obj) {
        /* this is an object */
        if (obj->type_flag != ITEM_CONTAINER)
            send_to_char("That's not a container.\n\r", ch);
        else if (!IS_SET(obj->value[1], CONT_CLOSED))
            send_to_char("Maybe you should close it first...\n\r", ch);
        else if (obj->value[2] < 0)
            send_to_char("That thing can't be locked.\n\r", ch);
        else if (!has_key(ch, obj->value[2]))
            send_to_char("You don't seem to have the proper key.\n\r", ch);
        else if (IS_SET(obj->value[1], CONT_LOCKED))
            send_to_char("It is locked already.\n\r", ch);
        else {
            SET_BIT(obj->value[1], CONT_LOCKED);
            send_to_char("*Click*\n\r", ch);
            act("$n locks $p - 'click', it says.", false, ch, obj, 0, TO_ROOM);
        }
    } else if(door >= 0) {
        /* a door, perhaps */
        exitp = EXIT(real_roomp(ch->in_room), door);

        if (!IS_SET(exitp->exit_info, EX_ISDOOR))
            send_to_char("That's absurd.\n\r", ch);
        else if (!IS_SET(exitp->exit_info, EX_CLOSED))
            send_to_char("You have to close it first, I'm afraid.\n\r", ch);
        else if (exitp->key < 0)
            send_to_char("There does not seem to be any keyholes.\n\r", ch);
        else if (!has_key(ch, exitp->key))
            send_to_char("You don't have the proper key.\n\r", ch);
        else if (IS_SET(exitp->exit_info, EX_LOCKED))
            send_to_char("It's already locked!\n\r", ch);
        else {
            SET_BIT(exitp->exit_info, EX_LOCKED);
            if (exitp->keyword)
                act("$n locks the $F.", 0, ch, 0,  exitp->keyword,
                    TO_ROOM);
            else
                act("$n locks the door.", false, ch, 0, 0, TO_ROOM);
            send_to_char("*Click*\n\r", ch);
            /* now for locking the other side, too */
            rp = real_roomp(exitp->to_room);
            if (rp &&
                    (back = rp->dir_option[rev_dir[door]]) &&
                    back->to_room == ch->in_room)
                SET_BIT(back->exit_info, EX_LOCKED);
        }
    } else {
        print_ch(ch, "Ack!  error here\n\r");
        print_log("find_container returned unexpected success");
    }
}


void do_unlock(COMMAND_ARGS) {
    int door;
    room_direction_data *back = 0, *exitp;
    obj_data *obj;
    room_data *rp;
    const char* error;

    if((error = find_container(ch, argument, &obj, &door)) != NULL)
        send_to_char(error, ch);
    else if(obj) {
        /* this is an object */
        if (obj->type_flag != ITEM_CONTAINER)
            send_to_char("That's not a container.\n\r", ch);
        else if (obj->value[2] < 0)
            send_to_char("Odd - you can't seem to find a keyhole.\n\r", ch);
        else if (!has_key(ch, obj->value[2]))
            send_to_char("You don't seem to have the proper key.\n\r", ch);
        else if (!IS_SET(obj->value[1], CONT_LOCKED))
            send_to_char("Oh.. it wasn't locked, after all.\n\r", ch);
        else {
            REMOVE_BIT(obj->value[1], CONT_LOCKED);
            send_to_char("*Click*\n\r", ch);
            act("$n unlocks $p.", false, ch, obj, 0, TO_ROOM);
        }
    } else if(door >= 0) {
        /* it is a door */
        exitp = EXIT(real_roomp(ch->in_room), door);

        if (!IS_SET(exitp->exit_info, EX_ISDOOR))
            send_to_char("That's absurd.\n\r", ch);
        else if (!IS_SET(exitp->exit_info, EX_CLOSED))
            send_to_char("Heck.. it ain't even closed!\n\r", ch);
        else if (exitp->key < 0)
            send_to_char("You can't seem to spot any keyholes.\n\r", ch);
        else if (!has_key(ch, exitp->key))
            send_to_char("You do not have the proper key for that.\n\r", ch);
        else if (!IS_SET(exitp->exit_info, EX_LOCKED))
            send_to_char("It's already unlocked, it seems.\n\r", ch);
        else {
            REMOVE_BIT(exitp->exit_info, EX_LOCKED);
            if (exitp->keyword)
                act("$n unlocks the $F.", 0, ch, 0, exitp->keyword,
                    TO_ROOM);
            else
                act("$n unlocks the door.", false, ch, 0, 0, TO_ROOM);
            send_to_char("*click*\n\r", ch);
            /* now for unlocking the other side, too */
            rp = real_roomp(exitp->to_room);
            if (rp &&
                    (back = rp->dir_option[rev_dir[door]]) &&
                    back->to_room == ch->in_room)
                REMOVE_BIT(back->exit_info, EX_LOCKED);
        }
    } else {
        print_ch(ch, "Ack!  error here\n\r");
        print_log("find_container returned unexpected success");
    }
}

void do_enter(COMMAND_ARGS) {
    int door;
    char buf[MAX_INPUT_LENGTH];
    room_direction_data	*exitp;
    room_data	*rp;
    room_data	*to;

    one_argument(argument, buf);
    rp = real_roomp(ch->in_room);

    if (*buf) { /* an argument was supplied, search for door keyword */
        for (door = 0; door <= 5; door++)
            if (exit_ok(exitp=EXIT(rp, door), NULL) && exitp->keyword &&
                    0==str_cmp(exitp->keyword, buf)) {
                do_move(ch, "", (CmdType) ++door);
                return;
            }
        print_ch(ch, "There is no %s here.\n\r", buf);
    } else if (IS_SET(rp->room_flags, INDOORS)) {
        send_to_char("You are already indoors.\n\r", ch);
    } else {
        /* try to locate an entrance */
        for (door = 0; door <= 5; door++)
            if (exit_ok(exitp=EXIT(rp, door), &to) &&
                    !IS_SET(exitp->exit_info, EX_CLOSED) &&
                    IS_SET(to->room_flags, INDOORS)) {
                do_move(ch, "", (CmdType) ++door);
                return;
            }
        send_to_char("You can't seem to find anything to enter.\n\r", ch);
    }
}


void do_leave(COMMAND_ARGS) {
    int door;
    room_direction_data	*exitp;
    room_data	*rp;
    room_data	*to;

    rp = real_roomp(ch->in_room);

    if (!IS_SET(rp->room_flags, INDOORS))
        send_to_char("You are outside.. where do you want to go?\n\r", ch);
    else    {
        for (door = 0; door <= 5; door++)
            if (exit_ok(exitp=EXIT(rp, door), &to) &&
                    !IS_SET(exitp->exit_info, EX_CLOSED) &&
                    !IS_SET(to->room_flags, INDOORS)) {
                do_move(ch, "", (CmdType) ++door);
                return;
            }
        send_to_char("I see no obvious exits to the outside.\n\r", ch);
    }
}


void do_stand(COMMAND_ARGS) {
    switch(GET_POS(ch)) {
    case POSITION_STANDING : {
            act("You are already standing.",false, ch,0,0,TO_CHAR);
        }
        break;
    case POSITION_SITTING	: {
            unmeditate(ch);
            act("You stand up.", false, ch,0,0,TO_CHAR);
            act("$n clambers to $s feet.",true, ch, 0, 0, TO_ROOM);
            SET_POS(ch, POSITION_STANDING);
        }
        break;
    case POSITION_RESTING	: {
            unmeditate(ch);
            act("You stand up.", false, ch,0,0,TO_CHAR);
            act("$n clambers to $s feet.", true, ch, 0, 0, TO_ROOM);
            SET_POS(ch, POSITION_STANDING);
        }
        break;
    case POSITION_SLEEPING : {
            act("You have to wake up first!", false, ch, 0,0,TO_CHAR);
        }
        break;
    default : {
            act("You stop floating around, and put your feet on the ground.",
                false, ch, 0, 0, TO_CHAR);
            act("$n stops floating around, and puts $s feet on the ground.",
                true, ch, 0, 0, TO_ROOM);
        }
        break;
    }
    update_regens(ch, updateAll);
}


void do_sit(COMMAND_ARGS) {
    switch(GET_POS(ch)) {
    case POSITION_STANDING : {
            act("You sit down.", false, ch, 0,0, TO_CHAR);
            act("$n sits down.", false, ch, 0,0, TO_ROOM);
            SET_POS(ch, POSITION_SITTING);
        }
        break;
    case POSITION_SITTING	: {
            send_to_char("You're sitting already.\n\r", ch);
        }
        break;
    case POSITION_RESTING	: {
            act("You sit up.", false, ch,0,0,TO_CHAR);
            act("$n sits up.", true, ch, 0,0,TO_ROOM);
            SET_POS(ch, POSITION_SITTING);
        }
        break;
    case POSITION_SLEEPING : {
            act("You have to wake up first.", false, ch, 0, 0, TO_CHAR);
        }
        break;
    default : {
            act("You stop floating around, and sit down.", false, ch,0,0,TO_CHAR);
            act("$n stops floating around, and sits down.", true, ch,0,0,TO_ROOM);
            SET_POS(ch, POSITION_SITTING);
        }
        break;
    }
    update_regens(ch, updateAll);
}


void do_rest(COMMAND_ARGS) {
    switch(GET_POS(ch)) {
    case POSITION_STANDING : {
            act("You sit down and rest your tired bones.", false, ch, 0, 0, TO_CHAR);
            act("$n sits down and rests.", true, ch, 0, 0, TO_ROOM);
            SET_POS(ch, POSITION_RESTING);
        }
        break;
    case POSITION_SITTING : {
            act("You rest your tired bones.", false, ch, 0, 0, TO_CHAR);
            act("$n rests.", true, ch, 0, 0, TO_ROOM);
            SET_POS(ch, POSITION_RESTING);
        }
        break;
    case POSITION_RESTING : {
            act("You are already resting.", false, ch, 0, 0, TO_CHAR);
        }
        break;
    case POSITION_SLEEPING : {
            act("You have to wake up first.", false, ch, 0, 0, TO_CHAR);
        }
        break;
    default : {
            act("You stop floating around, and stop to rest your tired bones.",
                false, ch, 0, 0, TO_CHAR);
            act("$n stops floating around, and rests.", false, ch, 0,0, TO_ROOM);
            SET_POS(ch, POSITION_SITTING);
        }
        break;
    }
    update_regens(ch, updateAll);
}


void do_sleep(COMMAND_ARGS) {

    switch(GET_POS(ch)) {
    case POSITION_STANDING :
    case POSITION_SITTING  :
    case POSITION_RESTING  : {
            send_to_char("You go to sleep.\n\r", ch);
            act("$n lies down and falls asleep.", true, ch, 0, 0, TO_ROOM);
            SET_POS(ch, POSITION_SLEEPING);
        }
        break;
    case POSITION_SLEEPING : {
            send_to_char("You are already sound asleep.\n\r", ch);
        }
        break;
    default : {
            act("You stop floating around, and lie down to sleep.",
                false, ch, 0, 0, TO_CHAR);
            act("$n stops floating around, and lie down to sleep.",
                true, ch, 0, 0, TO_ROOM);
            SET_POS(ch, POSITION_SLEEPING);
        }
        break;
    }
    update_regens(ch, updateAll);
}


void do_wake(COMMAND_ARGS) {
    char_data *tmp_char;
    char targ[MAX_STRING_LENGTH];


    one_argument(argument,targ);
    if (*targ) {
        if (GET_POS(ch) == POSITION_SLEEPING) {
            act("You can't wake people up if you are asleep yourself!",
                false, ch,0,0,TO_CHAR);
        } else {
            tmp_char = get_char_room_vis(ch, targ);
            if (tmp_char) {
                if (tmp_char == ch) {
                    act("If you want to wake yourself up, just type 'wake'",
                        false, ch,0,0,TO_CHAR);
                } else {
                    if (GET_POS(tmp_char) == POSITION_SLEEPING) {
                        if (IS_AFFECTED(tmp_char, AFF_SLEEP)) {
                            act("You can not wake $M up!", false, ch, 0, tmp_char, TO_CHAR);
                        } else {
                            act("You wake $M up.", false, ch, 0, tmp_char, TO_CHAR);
                            SET_POS(tmp_char, POSITION_SITTING);
                            act("You are awakened by $n.", false, ch, 0, tmp_char, TO_VICT);
                        }
                    } else {
                        act("$N is already awake.",false,ch,0,tmp_char, TO_CHAR);
                    }
                }
            } else {
                send_to_char("You do not see that person here.\n\r", ch);
            }
        }
    } else {
        if (IS_AFFECTED(ch,AFF_SLEEP)) {
            send_to_char("You can't wake up!\n\r", ch);
        } else {
            if (GET_POS(ch) > POSITION_SLEEPING)
                send_to_char("You are already awake...\n\r", ch);
            else {
                send_to_char("You wake, and sit up.\n\r", ch);
                act("$n awakens.", true, ch, 0, 0, TO_ROOM);
                SET_POS(ch, POSITION_SITTING);
            }
        }
    }
    update_regens(ch, updateAll);
}


void do_follow(COMMAND_ARGS) {
    char name[MAX_STRING_LENGTH];
    char_data *leader;
    bool quiet = false;

    only_argument(argument, name);

    if(!*name) {
        leader = FindChar(ch->master);
        print_ch(ch, "You are currently following: %s.\n\r",
                 ch->master ? GET_REAL_NAME(leader).c_str() : "yourself");
    } else if (!(leader = get_char_room_vis(ch, name))) {
        send_to_char("I see no person by that name here!\n\r", ch);
    } else if (IS_AFFECTED(ch, AFF_CHARM) && (ch->master)) {
        leader = FindChar(ch->master);
        act("But you only feel like following $N!",
            false, ch, 0, leader, TO_CHAR);

    } else if (leader == ch) {
        if (!ch->master)
            send_to_char("You are already following yourself.\n\r", ch);
        else
            stop_follower(ch, false);
    } else if(!CountFollowers(leader, NULL)) {
        send_to_char("That person already has way too many followers.\n\r",
                     ch);
    } else if (circle_follow(ch, leader)) {
        send_to_char("Sorry, but following in 'loops' is not allowed.\n\r",
                     ch);
    } else if(CanFollow(ch, leader)) {
        if (ch->master)
            stop_follower(ch, false);

        if(cmd == cmdTrail && can_do(ch, SKILL_TRAIL, true)) {
            if(number(1, 100) < GET_SKILL(ch, SKILL_TRAIL)) {
                quiet = true;
                SET_BIT(ch->mob_act, ACT_TRAILING);
            } else if(ch != leader)
                LearnFromMistake(ch, SKILL_TRAIL, true);
        }

        add_follower(ch, leader, quiet);
    }
}

bool CanFollow(char_data* ch, char_data* leader) {
    int cl, ll;

    if(IS_GOD(ch))	/* gods can follow anyone */
        return true;

    if (!IS_PC(leader)) {
        send_to_char("You may only follow other players!!\n\r", ch);
        return false;
    }
    cl = get_average_level(ch);
    ll = get_average_level(leader);
    if(!MAX_GROUP_RANGE || cl < MAX_FREE_GROUP)
        return true;
    if(cl > (ll + MAX_GROUP_RANGE)) {
        send_to_char("You don't wanna follow that wimp.\n\r", ch);
        return false;
    }
    if(cl < (ll - MAX_GROUP_RANGE)) {
        send_to_char("They probably go to areas that would get you killed.\n\r", ch);
        return false;
    }
    return true;
}
