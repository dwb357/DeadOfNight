/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/10/20 02:17:53 $
*  $Revision: 1.26 $
*/
#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif

#include "structs.h"
#include "config.h"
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
#include "magicutils.h"

/*** paladin skills ***/

void do_heroic_rescue(COMMAND_ARGS) {
    char_data *enemy;
    char_data* dude;

    if (!can_do(ch, SKILL_HEROIC_RESCUE, false))
        return;

    enemy = 0;
    CHAR_IN_GDLIST(dude, real_roomp(ch->in_room)->people)
        if(dude->fighting && dude->fighting != ch->Ident()) {
            enemy = dude;
            break;
        }
    END;

    if (!enemy) {
        send_to_char("But there is no battle here!?!?\n\r",ch);
        return;
    }

    if (GET_MOVE(ch)<10) {
        send_to_char("You are too low on mobility to attempt a rescue.\n\r", ch);
        return;
    }

    WAIT_STATE(ch, 4);

    if (GET_SKILL(ch, SKILL_HEROIC_RESCUE)<number(1,101)) {
        use_move(ch, 5);
        send_to_char ("You try to plow your way to the front of the battle but fall flat on your ass.\n\r",ch);
        LearnFromMistake(ch, SKILL_HEROIC_RESCUE, 0);
    } else {
        use_move(ch, 10);
        act("$n leaps heroically to the front of the battle!",false,ch,0,0,TO_ROOM);
        send_to_char("You heroically leap to the front of the battle!\n\r", ch);

        CHAR_IN_GDLIST(enemy, real_roomp(ch->in_room)->people)
            if(enemy != ch && 			/* if it isn't me */
                    (dude = FindChar(enemy->fighting)) &&	/* is fighting */
                    (dude != ch) &&			/* isn't fighting me */
                    !in_group(ch, enemy) &&		/* not in my group */
                   in_group(dude, ch))		/* fighting my group */
            {
                int align;

                act("$n leaps to your rescue, you are confused!",
                    true,ch,0,dude,TO_VICT);
                act("You rescue $N!",true,ch,0,dude,TO_CHAR);
                act("$n rescues $N!",true,ch,0,dude,TO_NOTVICT);
                stop_fighting(dude);
                stop_fighting(enemy);
                StartFight(ch, enemy, 0, false);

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

    if (!can_do(ch, SKILL_BLESSING, false))
        return;

    if (!(dude=set_target(ch, argument, SKILL_BLESSING)))
        return;

    mana = min(50, GET_MAX_LEVEL(ch));

    if (ch->alignment<350) 
    {
        send_to_char ("You are despised by your deity.\n\r",ch);
        return;
    }

    if (dude->alignment<0) 
    {
        send_to_char ("That person is too evil to deserve blessing.\n\r",ch);
        return;
    }

    if (GET_MANA(ch) < mana) 
    {
        send_to_char("You haven't the spiritual resources to do that now.\n\r",
		     ch);
        return;
    }

    level = GET_MAX_LEVEL(ch);
    rating = level * ch->alignment / 1000;
    rating = bound(0, rating, 50);

    WAIT_STATE(ch,PULSE_VIOLENCE*2);

    if (number(1,101)>GET_SKILL(ch, SKILL_BLESSING) || rating == 0) 
    {
        send_to_char ("You fail in the bestowal of your blessing\n\r",ch);
        use_mana(ch, mana / 2);
        LearnFromMistake(ch, SKILL_BLESSING, 1);
	return;
    }

    affected_type::raw_affect	affects[4];
    int				aff_count = 0;
    int				leech = 0;

    use_mana(ch, mana);

    if (rating>=10)
	spell_refresh(level,ch,SPELL_TYPE_SPELL, dude);

    if (rating>=40 && ch == dude && GET_HIT(ch) < GET_MAX_HIT(ch) / 2)
	spell_cure_critic(level,ch,SPELL_TYPE_SPELL,dude);

    if (rating>=50)
	if (ch == dude && GET_HIT(ch) < GET_MAX_HIT(ch)/5)
	    spell_heal(level,ch,SPELL_TYPE_SPELL,dude);

    if(!affected_by_spell(dude, SKILL_BLESSING))
    {
	if (!affected_by_spell(dude, SPELL_BLESS))
	{
	    leech += 1;
	    affects[aff_count].m_location = APPLY_SAVING_SPELL;
	    affects[aff_count].m_modifier = -(max(1, level / 10));
	    affects[aff_count++].m_bitvector = 0;
	}

	if (rating>=20 && !affected_by_spell(dude,SPELL_ARMOR))
	{
	    leech += 2;
	    affects[aff_count].m_location = APPLY_AC;
	    affects[aff_count].m_modifier = -10 - level;
	    affects[aff_count++].m_bitvector = 0;
	}	    

	if (rating>=30 && !affected_by_spell(dude,SPELL_STRENGTH))
	{
	    leech += 2;
	    affects[aff_count].m_location = APPLY_STR;
	    if(HasClass(dude, CLASS_WARRIOR | CLASS_PALADIN | CLASS_RANGER))
		affects[aff_count].m_modifier = max(level / 6, 1);
	    else
		affects[aff_count].m_modifier = max(level / 11, 1);
	    affects[aff_count++].m_bitvector = 0;
	}	    

	if(rating >= 40 && !IS_AFFECTED(dude, AFF_SANCTUARY))
	{
	    leech += 10;
	    affects[aff_count].m_location = APPLY_NONE;
	    affects[aff_count].m_modifier = 0;
	    affects[aff_count++].m_bitvector = AFF_SANCTUARY;
	}
    }

    if(aff_count > 0)
    {
	if (ch == dude) 
	{
	    send_to_char("You bless yourself.\n\r", ch);
	    act("$n blesses $mself.",true,ch,0,0,TO_ROOM);
	}
	else 
	{
	    act ("$n blesses $N!",true,ch,0,dude,TO_ROOM);
	    act ("You bless $N!",true,ch,0,dude,TO_CHAR);
	    act ("$n blesses you!",true,ch,0,dude,TO_VICT);
	}

	// we tell a little white lie to the affect system and call
	// this a spell even though it's really a skill so that
	// ongoing/leech mana will be charged instead of a fixed
	// duration
	MakeAffect(ch,			// char_data* caster,
		   dude,		// char_data* target,
		   SPELL_TYPE_SPELL,	// int spell_type,
		   SKILL_BLESSING,	// int aff_type,
		   (level + 9) / 10,	// int duration,
		   leech,		// int mana_cost,
		   aff_count,		// int affect_count,
		   affects		// affected_type::raw_affect* affects
	    );

	send_to_char ("An awesome feeling of holy power overcomes you!\n\r",
		      dude);
    }

    update_pos (dude);
}

void do_lay_on_hands (COMMAND_ARGS) {
    char_data *victim;
    int level = GET_MAX_LEVEL(ch);

    if (!can_do(ch, SKILL_LAY_ON_HANDS, false))
        return;

    if (!(victim=set_target(ch, argument, SKILL_LAY_ON_HANDS)))
        return;

    if (ch->alignment < 350) {
        send_to_char("You better shape up or no help from your diety.\n\r",ch);
        return;
    }

    if (GET_HIT(victim) >= GET_MAX_HIT(victim)) {
        send_to_char("Don't try to heal what ain't hurt!\n\r",ch);
        return;
    }

    if(GET_MANA(ch) < level) {
        send_to_char("You don't have enough mana for that.\n\r", ch);
        return;
    }

    if (GET_SKILL(ch, SKILL_LAY_ON_HANDS)<number(1,101)) {
        use_mana(ch, level / 2);

        send_to_char("You never did get First Aid Merit Badge did you?\n\r",
                     ch);

        LearnFromMistake(ch, SKILL_LAY_ON_HANDS, 0);
    } else {
        use_mana(ch, level);

        if (ch == victim) {
            send_to_char ("You lay hands on yourself.\n\r", ch);
            act ("$n lays hands on $mself.",true, ch, 0, 0, TO_ROOM);
        } else {
            act ("$n lays hands on $N.",false,ch,0,victim, TO_ROOM);
            act ("You lay hands on $N.",false,ch,0,victim,TO_CHAR);
            act ("$n lays hands on you.",false,ch,0,victim,TO_VICT);
        }

        if (victim->alignment < 0) {
            act("You are too evil to benefit from this treatment.",
                false,ch,0,victim,TO_VICT);
            act("$n is too evil to benefit from this treatment.",
                false,victim,0,0,TO_ROOM);
            return;
        }

        int healing = level * 2 * ch->alignment / 1000;

        if(IsUndead(victim))
            healing /= 2;

        if(HowManyClasses(ch) > 1)
            healing = healing * 2 / 3;

        use_hp(victim, -healing);
        update_pos(victim);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*2);
}

void do_holy_warcry (COMMAND_ARGS) {
    int dam;
    char_data *dude;

    if (!can_do(ch, SKILL_HOLY_WARCRY, false))
        return;

    if (!(dude=set_target(ch, argument, SKILL_HOLY_WARCRY)))
        return;

    if (apply_soundproof(ch))
        return;

    if(GET_ALIGNMENT(ch) < 350) {
        send_to_char("You're too ashamed of your behavior to warcry.\n\r",ch);
        return;
    }

    if(NewSkillSave(ch, dude, SKILL_HOLY_WARCRY, 0, IMM_SONIC)) {
        charge_mana(ch, SKILL_HOLY_WARCRY, false);
        send_to_char(
            "Your mighty warcry emerges from your throat as a tiny squeak.\n\r",ch);
        act("$n squeaks like a little mouse...how cute!",true,ch,0,0,TO_ROOM);
        if(IS_PC(ch))
            LearnFromMistake(ch, SKILL_HOLY_WARCRY, 0);
    } else {
        charge_mana(ch, SKILL_HOLY_WARCRY, true);

        /* dam has a range of 0 to 200 depending on level and aligns */
        dam = GET_MAX_LEVEL(ch) * 2 * GET_ALIGNMENT(ch) / 1000;
        dam -= GET_ALIGNMENT(dude) / 10;
        dam =  max(0, dam);

        act ("You are blasted by $n's warcry!",true,ch,0,dude,TO_VICT);
        act ("$n hammers $N with a tremendous war cry!",
             true,ch,0,dude,TO_ROOM);
        act ("You blast $n with your cry of holy fury!",
             true,dude,0,ch,TO_VICT);
        damage(ch, dude, dam, SKILL_HOLY_WARCRY, NULL);
    }
}

