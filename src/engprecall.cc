/*
*  $Author: dwb $
*  $Date: 1997/05/01 21:59:38 $
*  $Revision: 1.4 $
*/

#include <stdio.h>

#include "config.h"

#include "structs.h"
#include "fight.h"
#include "spells.h"
#include "comm.h"
#include "engine.h"
#include "utility.h"
#include "spell_proc.h"
#include "multiclass.h"
#include "act.h"
#include "handler.h"
#include "magicutils.h"
#include "utils.h"

/*** ----------------------------- SPELLS ----------------------------- ***/

void pre_acid_rain (struct char_data *ch, struct char_data *vict)
{
   act("The skies darken as $n utters the words 'acid rain'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_acid_rain(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_chill_touch (struct char_data *ch, struct char_data *vict)
{
   act("The fingers of $n turn ice blue with an invocation of 'chill touch'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_chill_touch(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_burning_hands (struct char_data *ch, struct char_data *vict)
{
   act("The hands of $n blast searing flames with the words 'burning hands'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_burning_hands(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_shocking_grasp (struct char_data *ch, struct char_data *vict)
{
   act("Electricity crackles from the hands of $n with the words 'shocking grasp'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_shocking_grasp(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_earthquake (struct char_data *ch, struct char_data *vict)
{
   act("The ground trembles as $n calls upon natural forces with 'earthquake'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_earthquake(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_implode (struct char_data *ch, struct char_data *vict)
{
   act("$n conjure crushing forces with the words 'implode'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_implode(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_chain_electrocution (struct char_data *ch, struct char_data *vict)
{
   act("Sparks fly as $n utters the words 'chain electrocution'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_chain_electrocution(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_harmful_touch (struct char_data *ch, struct char_data *vict)
{
   act("$n reaches out with a black hand after uttering 'harmful touch'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_harmful_touch(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_stone_fist (struct char_data *ch, struct char_data *vict)
{
   act("$n's fists turn rock hard and deadly upon uttering 'stone fist'.",
       TRUE, ch, 0, 0, TO_ROOM);
   cast_stone_fist(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_fireball (struct char_data *ch, struct char_data *vict)
{
   act("With power of mind and hand, $n lets fly a massive 'fireball'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_fireball(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_call_lightning (struct char_data *ch, struct char_data *vict)
{
   act("Electricity flies as $n beckons to the skies with 'call lightning'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_call_lightning(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_energy_drain (struct char_data *ch, struct char_data *vict)
{
   act("The eyes of $n become dark and sinister with the words 'energy drain'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_energy_drain(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_rupture (struct char_data *ch, struct char_data *vict)
{
   act("$n conjure explosive force with the word 'rupture'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_rupture(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_teleport (struct char_data *ch, struct char_data *vict)
{
   act("$n creates a rip in the fabric of space with the word 'teleport'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_teleport(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_blindness (struct char_data *ch, struct char_data *vict)
{
   act("$n conjures a blast of intense light with an utterance of 'blindness'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_blindness(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_cure_blind (struct char_data *ch, struct char_data *vict)
{
   act("Clarity returns to the vision of $n with the words 'cure blindness'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_cure_blind(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_cure_critic (struct char_data *ch, struct char_data *vict)
{
   act("The life force of $n rejuvenates with the words 'cure critic'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_cure_critic(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_cure_light (struct char_data *ch, struct char_data *vict)
{
   act("The life force of $n rejuvenates with the words 'cure light'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_cure_light(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_curse (struct char_data *ch, struct char_data *vict)
{
   act("$n spits and froths while screaming the word 'curse'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_curse(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_fire_wind (struct char_data *ch, struct char_data *vict)
{
   act("$n creates a blast of flaming wind with the words 'fire wind'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_fire_wind(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_frost_cloud (struct char_data *ch, struct char_data *vict)
{
   act("$n creates a cloud of searing cold with the words 'frost cloud'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_frost_cloud(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_heal (struct char_data *ch, struct char_data *vict)
{
   act("The life force of $n rapidly rejuvenates with the word 'heal'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_heal(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_invisibility (struct char_data *ch, struct char_data *vict)
{
   act("$n fades out of existance with the word 'invisibility'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_invisibility(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_poison (struct char_data *ch, struct char_data *vict)
{
   act("$n calls upon all that is noxious with an utterance of 'poison'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_poison(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_poison_gas (struct char_data *ch, struct char_data *vict)
{
   act("$n exhales a thick noxious fog with an utterance of 'poison gas'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_poison_gas(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_remove_curse (struct char_data *ch, struct char_data *vict)
{
   act("$n recovers with the words 'remove curse'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_remove_curse(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_sanctuary (struct char_data *ch, struct char_data *vict)
{
   act("Drawing upon inner strength, $n is now protected by 'sanctuary'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_sanctuary(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_sleep (struct char_data *ch, struct char_data *vict)
{
   act("With a soothing and relaxed voice, $n softly utters the word 'sleep'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_sleep(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_electrocute (struct char_data *ch, struct char_data *vict)
{
   act("$n builds up a great charge of electricity with the word 'electrocute'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_electrocute(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_remove_poison (struct char_data *ch, struct char_data *vict)
{
   act("$n drives off the impurities within with the words 'remove poison'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_remove_poison(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_flamestrike (struct char_data *ch, struct char_data *vict)
{
   act("$n brings forth a blast of fire with an utterance of 'flamestrike'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_flamestrike(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_electric_fire (struct char_data *ch, struct char_data *vict)
{
   act("$n creates a mass of crackling flame with an utterance of 'electric fire'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_electric_fire(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_weakness (struct char_data *ch, struct char_data *vict)
{
   act("$n drains the strength of others with an utterance of 'weakness'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_weakness(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_dispel_magic (struct char_data *ch, struct char_data *vict)
{
   act("$n dissolves some magic with an invocation of 'dispel magic'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_dispel_magic(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_paralyze (struct char_data *ch, struct char_data *vict)
{
   act("The air seems to thicken and solidify as $n utters the word 'paralyze'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_paralyze(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_acid_blast (struct char_data *ch, struct char_data *vict)
{
   act("The air reeks with noxious fumes as $n utters the words 'acid blast'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_acid_blast(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_decay (struct char_data *ch, struct char_data *vict)
{
   act("$n attacks the living flesh with the word 'decay'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_decay(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_wind_storm (struct char_data *ch, struct char_data *vict)
{
   act("The winds reach hurricane proportions as $n utters the words 'wind storm'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_wind_storm(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_ice_storm (struct char_data *ch, struct char_data *vict)
{
   act("The air freezes with flying ice as $n utters the words 'ice storm'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_ice_storm(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_vampyric_touch (struct char_data *ch, struct char_data *vict)
{
   act("$n grins evilly and reaches out with clawed hands after uttering 'vampyric touch'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_vampyric_touch(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_monsum (struct char_data *ch, struct char_data *vict)
{
   struct follow_type *t;

   act("$n conjures assistance from another plane with an utterance of 'monsum'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_monsum(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);

   for (t=ch->followers; t; t=t->next)
   {
      if (IS_AFFECTED(t->follower, AFF_CHARM))
      {
         if (!IS_SET(t->follower->mob_act, ACT_GUARDIAN))
            do_order(ch, "followers guard on", 0);
      }
   }
}

void pre_fireshield (struct char_data *ch, struct char_data *vict)
{
   act("$n throws up a wall of flame, and is now protected by a 'fireshield'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_fireshield(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_cure_serious (struct char_data *ch, struct char_data *vict)
{
   act("The life force of $n rejuvenates with the words 'cure serious'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_cure_serious(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_refresh (struct char_data *ch, struct char_data *vict)
{
   act("$n grows livelier with an utterance of 'refresh'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_refresh(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, ch, 0);
}

void pre_fear (struct char_data *ch, struct char_data *vict)
{
   act("$n exploits hidden terrors with the word 'fear'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_fear(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_turn (struct char_data *ch, struct char_data *vict)
{
   act("$n repels the undead with the word 'turn'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_turn(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_faerie_fire (struct char_data *ch, struct char_data *vict)
{
   act("$n calls upon magical faeries for aid with the words 'faerie fire'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_faerie_fire(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_web (struct char_data *ch, struct char_data *vict)
{
   act("Fine sticky strands fly outward as $n utters the word 'web'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_web(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_disintegrate (struct char_data *ch, struct char_data *vict)
{
   act("$n wreaks havoc at the molecular level with the word 'disintegrate'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_disintegrate(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_lava_storm (struct char_data *ch, struct char_data *vict)
{
   act("The skies rain molten rock as $n utters the words 'lava storm'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_lava_storm(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_true_sight (struct char_data *ch, struct char_data *vict)
{
   act("$N's eyes fill with a ghostly glow as $n utters the words 'true sight'.",
      TRUE, ch, 0, vict, TO_ROOM);
   cast_true_seeing(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}


/*** ----------------------------- SKILLS ----------------------------- ***/


void pre_sneak (struct char_data *ch, struct char_data *vict)
{
   do_sneak (ch, "", 0);
}

void pre_hide (struct char_data *ch, struct char_data *vict)
{
   act("$n quietly slips into the shadows...",
      TRUE, ch, 0, 0, TO_ROOM);
   do_hide (ch, "", 0);
}

void pre_backstab (struct char_data *ch, struct char_data *vict)
{
   do_backstab (ch, GET_REAL_NAME(vict), 0);
}

void pre_trip (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)
      do_bash (ch, "", 375);
   else
      do_bash (ch, GET_REAL_NAME(vict), 375);
}

void pre_kick (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)    /* looks redundant, but is needed because */
      do_kick (ch, "", 0);      /* of poly's having the same name */
   else
      do_kick (ch, GET_REAL_NAME(vict), 0);
}

void pre_bash (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)
      do_bash (ch, "", 157);
   else
      do_bash (ch, GET_REAL_NAME(vict), 157);
}

void pre_sunray (struct char_data *ch, struct char_data *vict)
{
   cast_sunray(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_ansum (struct char_data *ch, struct char_data *vict)
{
   struct follow_type *t;

   act("$n conjures assistance from the wilds with an utterance of 'ansum'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_ansum(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);

   for (t=ch->followers; t; t=t->next)
   {
      if (IS_AFFECTED(t->follower, AFF_CHARM))
      {
         if (!IS_SET(t->follower->mob_act, ACT_GUARDIAN))
            do_order(ch, "followers guard on", 0);
      }
   }
}

void pre_thorn (struct char_data *ch, struct char_data *vict)
{
   act("$n calls to the plants for aid with the word 'thorn'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_thorn(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_vine (struct char_data *ch, struct char_data *vict)
{
   act("The ground rumbles as $n utters the word 'vine'.",
      TRUE, ch, 0, 0, TO_ROOM);
   cast_vine(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_creeping_doom (struct char_data *ch, struct char_data *vict)
{
   cast_creep(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_camouflage (struct char_data *ch, struct char_data *vict)
{
   act("$n camouflages $mself and fades into the foliage.",
      TRUE, ch, 0, 0, TO_ROOM);
   do_camouflage(ch, "", 0);
}

void pre_geyser (struct char_data* ch, struct char_data* vict)
{
    cast_geyser(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict, 0);
}

void pre_vanish (struct char_data *ch, struct char_data *vict)
{
#if 1
    do_invisibility(ch, "", 0);
#else
   if (ch->skills[SKILL_INVIS].learned<number(1,101))
      ch->mana-=5;
   else {
      ch->mana -=10;
      act ("$n suddenly disappears!",TRUE,ch,0,0,TO_ROOM);
      SET_BIT(ch->affected_by, AFF_INVISIBLE); /* perm invis */
   }
   WAIT_STATE(ch,PULSE_VIOLENCE*2);
#endif
}

void pre_illusionary_shroud(struct char_data *ch, struct char_data *vict)
{
   do_illusionary_shroud(ch, "", 0);
}

void pre_thought_fortress(struct char_data *ch, struct char_data *vict)
{
   do_thought_fortress(ch, "",0);
}

void pre_phantasmal (struct char_data *ch, struct char_data *vict)
{
   struct follow_type *t;

   do_phantasmal_killer (ch, "", 0);

   for (t=ch->followers; t; t=t->next)
   {
      if (IS_AFFECTED(t->follower, AFF_CHARM))
      {
         if (!IS_SET(t->follower->mob_act, ACT_GUARDIAN))
            do_order(ch, "followers guard on", 0);
      }
   }
}

void pre_spell_shield (struct char_data *ch, struct char_data *vict)
{
#if 1
    do_spell_shield(ch, "", 0);
#else
   if (ch->skills[SKILL_SPELL_SHIELD].learned < dice (1,101))
      ch->mana -= 15;
   else {
      act ("$n is surounded by a magical globe which is tranparent.",TRUE,ch,0,0,TO_ROOM);
      ch->mana -= 30;
 
    MakeAffect(ch, ch, 
	       SPELL_TYPE_SPELL, SKILL_SPELL_SHIELD, 0, 5,
	       APPLY_IMMUNE, (IMM_FIRE | IMM_ELEC | IMM_DRAIN | IMM_SLEEP |
			      IMM_HOLD | IMM_COLD | IMM_ACID | IMM_ENERGY), 0
	       APPLY_LAST);
   }
   WAIT_STATE(ch,PULSE_VIOLENCE*2);
#endif
}

void pre_psionic_blast (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)
      do_psi_attack (ch, "", 389);
   else
      do_psi_attack (ch, GET_REAL_NAME(vict), 389);
}

void pre_lay_on_hands (struct char_data *ch, struct char_data *vict)
{
   do_lay_on_hands (ch, GET_REAL_NAME(ch), 0);
}

void pre_holy_warcry (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)
      do_holy_warcry (ch, "", 0);
   else
      do_holy_warcry (ch, GET_REAL_NAME(vict), 0);
}

void pre_thrust (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)
      do_thrust (ch, "", 0);
   else
      do_thrust (ch, GET_REAL_NAME(vict), 0);
}

void pre_stun (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)
      do_stun (ch, "", 0);
   else
      do_stun (ch, GET_REAL_NAME(vict), 0);
}

void pre_disarm (struct char_data *ch, struct char_data *vict)
{
   if(ch->fighting)
      do_disarm (ch, "", 0);
   else
      do_disarm (ch, GET_REAL_NAME(vict), 0);
}

void pre_berserk (struct char_data *ch, struct char_data *vict)
{
   do_berserk (ch, "", 0);
}
