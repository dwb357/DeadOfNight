/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2001/12/27 15:49:13 $
*  $Revision: 1.19.2.1.2.2 $
*/
#include "config.h"

#include <cstdio>
#if USE_stdlib
#include <cstdlib>
#endif

#include "structs.h"
#include "race.h"
#include "skills.h"
#include "spells.h"
#include "utils.h"
#include "db.h"
#include "comm.h"
#include "util_num.h"
#include "utility.h"
#include "spell_proc.h"
#include "fight.h"
#include "handler.h"
#include "newsaves.h"
#include "multiclass.h"
#include "act.h"

/*** paladin skills ***/

void do_heroic_rescue(COMMAND_ARGS)
{
    char_data *enemy;
    char_data* dude;

    if (!ch->can_do(SKILL_HEROIC_RESCUE, FALSE))
      return;

    enemy = 0;
    CHAR_IN_CHARLIST(dude, real_roomp(ch->in_room)->people)
	if(dude->fighting && dude->fighting != ch->Ident())
	{
	    enemy = dude;
	    break;
	}
    END;

    if (!enemy)
    {
	ch->send_to_char("But there is no battle here!?!?\n\r");
	return;
    }
 
    if (GET_MOVE(ch)<10) {
      ch->send_to_char("You are too low on mobility to attempt a rescue.\n\r");
      return;
    }
 
    WAIT_STATE(ch, 4);

    if (ch->skills[SKILL_HEROIC_RESCUE].learned<number(1,101)) {
	ch->use_move(5);
	ch->send_to_char("You try to plow your way to the front of the battle but fall flat on your ass.\n\r");
        LearnFromMistake(ch, SKILL_HEROIC_RESCUE, 0);
    } else {
	ch->use_move(10);
	act("$n leaps heroically to the front of the battle!",FALSE,ch,0,0,TO_ROOM);
	ch->send_to_char("You heroically leap to the front of the battle!\n\r");
 
	CHAR_IN_CHARLIST(enemy, real_roomp(ch->in_room)->people)
	    if(enemy != ch && 			/* if it isn't me */
	       (dude = FindChar(enemy->fighting)) &&	/* is fighting */
	       (dude != ch) &&			/* isn't fighting me */
	       !in_group(ch, enemy) &&		/* not in my group */
	       in_group(dude, ch))		/* fighting my group */
	    {
		int align;
		
		act("$n leaps to your rescue, you are confused!",
		    TRUE,ch,0,dude,TO_VICT);
		act("You rescue $N!",TRUE,ch,0,dude,TO_CHAR);
		act("$n rescues $N!",TRUE,ch,0,dude,TO_NOTVICT);
		dude->stop_fighting();
		enemy->stop_fighting();
		ch->StartFight(enemy, 0, false);

		/* figure relative alignments */
		align = GET_ALIGNMENT(dude) - GET_ALIGNMENT(enemy) / 2;
		GET_ALIGNMENT(ch) = bound(-1000,
					  GET_ALIGNMENT(ch) + (align / 50),
					  1000);

		WAIT_STATE (dude,PULSE_VIOLENCE);
	    }
	END;
    }
}

void do_blessing(COMMAND_ARGS)
{
    int rating,level,mana;
    char_data *dude;

    if (!ch->can_do(SKILL_BLESSING, FALSE))
      return;

    if (!(dude=ch->set_target(argument, SKILL_BLESSING)))
      return;

    mana = min(50, GET_MAX_LEVEL(ch));

    if (ch->alignment<350) {
        ch->send_to_char("You are despised by your deity.\n\r");
        return;
    }

    if (dude->alignment<0) {
        ch->send_to_char("That person is too evil to deserve blessing.\n\r");
        return;
    }

    if (GET_MANA(ch) < mana) {
        ch->send_to_char("You haven't the spiritual resources to do that now.\n\r");
        return;
    }

    level = GET_MAX_LEVEL(ch);
    rating = level * ch->alignment / 1000;
    rating = bound(0, rating, 50);

    if (number(1,101)>ch->skills[SKILL_BLESSING].learned || rating == 0)
    {
        ch->send_to_char("You fail in the bestowal of your blessing\n\r");
	ch->use_mana(mana / 2);
        LearnFromMistake(ch, SKILL_BLESSING, 1);
    }
    else
    {
	ch->use_mana(mana);

	if (!(dude->affected_by_spell(SPELL_BLESS)))
	    spell_bless(level,ch,SPELL_TYPE_SPELL,dude,0);

	if (rating>=10)
	    spell_refresh(level,ch,SPELL_TYPE_SPELL, dude,0);

	if (rating>=20)
	    if (!(dude->affected_by_spell(SPELL_ARMOR)))
		spell_armor(level,ch,SPELL_TYPE_SPELL,dude,0);

	if (rating>=30)
	    if (!(dude->affected_by_spell(SPELL_STRENGTH)))
		spell_strength(level,ch,SPELL_TYPE_SPELL,dude,0);

	if (rating>=40) {
	    if (!(dude->affected_by_spell(SPELL_SANCTUARY)))
		spell_sanctuary(level,ch,SPELL_TYPE_SPELL,dude,0);
	    if (ch == dude && GET_HIT(ch) < GET_MAX_HIT(ch)/2)
		spell_cure_critic(level,ch,SPELL_TYPE_SPELL,dude,0);
	}
  
	if (rating>=50)
	    if (ch == dude && GET_HIT(ch) < GET_MAX_HIT(ch)/5)
		spell_heal(level,ch,SPELL_TYPE_SPELL,dude,0);

	if (ch == dude)
	{
	    ch->send_to_char("You bless yourself.\n\r");
	    act("$n blesses $mself.",TRUE,ch,0,0,TO_ROOM);
	}
	else
	{
	    act ("$n blesses $N!",TRUE,ch,0,dude,TO_ROOM);
	    act ("You bless $N!",TRUE,ch,0,dude,TO_CHAR);
	    act ("$n blesses you!",TRUE,ch,0,dude,TO_VICT);
	}

	dude->send_to_char("An awesome feeling of holy power overcomes you!\n\r");
	dude->update_pos();
    }

     WAIT_STATE(ch,PULSE_VIOLENCE*2);
}
 
void do_lay_on_hands (COMMAND_ARGS)
{
    char_data *victim;
    int level = GET_MAX_LEVEL(ch);

    if (!ch->can_do(SKILL_LAY_ON_HANDS, FALSE))
	return;

    if (!(victim=ch->set_target(argument, SKILL_LAY_ON_HANDS)))
	return;

    if (ch->alignment < 350) 
    {
	ch->send_to_char("You better shape up or no help from your diety.\n\r");
	return;
    }
  
    if (GET_HIT(victim) >= GET_MAX_HIT(victim)) 
    {
	ch->send_to_char("Don't try to heal what ain't hurt!\n\r");
	return;
    }
  
    if(GET_MANA(ch) < level)
    {
	ch->send_to_char("You don't have enough mana for that.\n\r");
	return;
    }

    if (ch->skills[SKILL_LAY_ON_HANDS].learned<number(1,101)) 
    {
	ch->use_mana(level / 2);

	ch->send_to_char("You never did get First Aid Merit Badge did you?\n\r");

	LearnFromMistake(ch, SKILL_LAY_ON_HANDS, 0);
    }
    else 
    {
	ch->use_mana(level);

	if (ch == victim)
	{
	    ch->send_to_char("You lay hands on yourself.\n\r");
	    act ("$n lays hands on $mself.",TRUE, ch, 0, 0, TO_ROOM);
	}
	else
	{
	    act ("$n lays hands on $N.",FALSE,ch,0,victim, TO_ROOM);
	    act ("You lay hands on $N.",FALSE,ch,0,victim,TO_CHAR);
	    act ("$n lays hands on you.",FALSE,ch,0,victim,TO_VICT);
	}
  
	if (victim->alignment < 0)
	{
	    act("You are too evil to benefit from this treatment.",
		FALSE,ch,0,victim,TO_VICT);
	    act("$n is too evil to benefit from this treatment.",
		FALSE,victim,0,0,TO_ROOM);
	    return;
	}

	int healing = level * 2 * ch->alignment / 1000;

	if(IsUndead(victim))
	    healing /= 2;

	if(ch->HowManyClasses() > 1)
	    healing = healing * 2 / 3;

	victim->use_hp(-healing);
	victim->update_pos();
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_holy_warcry (COMMAND_ARGS)
{
    int dam;
    char_data *dude;

    if (!ch->can_do(SKILL_HOLY_WARCRY, FALSE))
	return;

    if (!(dude=ch->set_target(argument, SKILL_HOLY_WARCRY)))
	return;

    if (apply_soundproof(ch)) 
	return;

    if(GET_ALIGNMENT(ch) < 350) {
	ch->send_to_char("You're too ashamed of your behavior to warcry.\n\r");
	return;
    }

    if(ch->NewSkillSave(dude, SKILL_HOLY_WARCRY, 0, IMM_SONIC))
    {
	ch->charge_mana(SKILL_HOLY_WARCRY, FALSE);
	ch->send_to_char("Your mighty warcry emerges from your throat as a tiny squeak.\n\r");
	act("$n squeaks like a little mouse...how cute!",TRUE,ch,0,0,TO_ROOM);
	if(IS_PC(ch))
	    LearnFromMistake(ch, SKILL_HOLY_WARCRY, 0);
    }
    else
    {
	ch->charge_mana(SKILL_HOLY_WARCRY, TRUE);

	/* dam has a range of 0 to 200 depending on level and aligns */
	dam = GET_MAX_LEVEL(ch) * 2 * GET_ALIGNMENT(ch) / 1000;
	dam -= GET_ALIGNMENT(dude) / 10;
	dam =  max(0, dam);

	act ("You are blasted by $n's warcry!",TRUE,ch,0,dude,TO_VICT);
	act ("$n hammers $N with a tremendous war cry!",
	     TRUE,ch,0,dude,TO_ROOM);
	act ("You blast $n with your cry of holy fury!",
	     TRUE,dude,0,ch,TO_VICT);
	ch->damage(dude, dam, SKILL_HOLY_WARCRY, NULL);
    }
}

