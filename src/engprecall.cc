/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: smith $
*  $Date: 2002/11/24 11:23:39 $
*  $Revision: 1.30 $
*/

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "fight.h"
#include "spells.h"
#include "comm.h"
#include "engine.h"
#include "utils.h"
#include "utility.h"
#include "spell_proc.h"
#include "multiclass.h"
#include "act.h"
#include "handler.h"
#include "magicutils.h"
#include "interp.h"
#include "channels.h"

/*** ----------------------------- SPELLS ----------------------------- ***/

void pre_acid_rain (char_data *ch, char_data *vict) {
    act("The skies darken as $n utters the words 'acid rain'.",
        true, ch, 0, 0, TO_ROOM);
    spell_acid_rain(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_chill_touch (char_data *ch, char_data *vict) {
    act("The fingers of $n turn ice blue with an invocation of 'chill touch'.",
        true, ch, 0, 0, TO_ROOM);
    spell_chill_touch(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_burning_hands (char_data *ch, char_data *vict) {
    act("The hands of $n blast searing flames with the words 'burning hands'.",
        true, ch, 0, 0, TO_ROOM);
    spell_burning_hands(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_shocking_grasp (char_data *ch, char_data *vict) {
    act("Electricity crackles from the hands of $n with the words 'shocking grasp'.",
        true, ch, 0, 0, TO_ROOM);
    spell_shocking_grasp(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_earthquake (char_data *ch, char_data *vict) {
    act("The ground trembles as $n calls upon natural forces with 'earthquake'.",
        true, ch, 0, 0, TO_ROOM);
    spell_earthquake(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_implode (char_data *ch, char_data *vict) {
    act("$n conjure crushing forces with the words 'implode'.",
        true, ch, 0, 0, TO_ROOM);
    spell_implode(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_chain_electrocution (char_data *ch, char_data *vict) {
    act("Sparks fly as $n utters the words 'chain electrocution'.",
        true, ch, 0, 0, TO_ROOM);
    spell_chain_electrocution(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_harmful_touch (char_data *ch, char_data *vict) {
    act("$n reaches out with a black hand after uttering 'harmful touch'.",
        true, ch, 0, 0, TO_ROOM);
    spell_harmful_touch(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_stone_fist (char_data *ch, char_data *vict) {
    act("$n's fists turn rock hard and deadly upon uttering 'stone fist'.",
        true, ch, 0, 0, TO_ROOM);
    spell_stone_fist(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_fireball (char_data *ch, char_data *vict) {
    act("With power of mind and hand, $n lets fly a massive 'fireball'.",
        true, ch, 0, 0, TO_ROOM);
    spell_fireball(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_call_lightning (char_data *ch, char_data *vict) {
    act("Electricity flies as $n beckons to the skies with 'call lightning'.",
        true, ch, 0, 0, TO_ROOM);
    spell_call_lightning(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_energy_drain (char_data *ch, char_data *vict) {
    act("The eyes of $n become dark and sinister with the words 'energy drain'.",
        true, ch, 0, 0, TO_ROOM);
    spell_energy_drain(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_rupture (char_data *ch, char_data *vict) {
    act("$n conjure explosive force with the word 'rupture'.",
        true, ch, 0, 0, TO_ROOM);
    spell_rupture(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_teleport (char_data *ch, char_data *vict) {
    act("$n creates a rip in the fabric of space with the word 'teleport'.",
        true, ch, 0, 0, TO_ROOM);
    spell_teleport(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_blindness (char_data *ch, char_data *vict) {
    act("$n conjures a blast of intense light with an utterance of 'blindness'.",
        true, ch, 0, 0, TO_ROOM);
    spell_blindness(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_cure_blind (char_data *ch, char_data *vict) {
    act("Clarity returns to the vision of $n with the words 'cure blindness'.",
        true, ch, 0, 0, TO_ROOM);
    spell_cure_blind(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_cure_critic (char_data *ch, char_data *vict) {
    act("The life force of $n rejuvenates with the words 'cure critic'.",
        true, ch, 0, 0, TO_ROOM);
    spell_cure_critic(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_cure_light (char_data *ch, char_data *vict) {
    act("The life force of $n rejuvenates with the words 'cure light'.",
        true, ch, 0, 0, TO_ROOM);
    spell_cure_light(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_curse (char_data *ch, char_data *vict) {
    act("$n spits and froths while screaming the word 'curse'.",
        true, ch, 0, 0, TO_ROOM);
    spell_curse(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_fire_wind (char_data *ch, char_data *vict) {
    act("$n creates a blast of flaming wind with the words 'fire wind'.",
        true, ch, 0, 0, TO_ROOM);
    spell_fire_wind(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_frost_cloud (char_data *ch, char_data *vict) {
    act("$n creates a cloud of searing cold with the words 'frost cloud'.",
        true, ch, 0, 0, TO_ROOM);
    spell_frost_cloud(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_heal (char_data *ch, char_data *vict) {
    act("The life force of $n rapidly rejuvenates with the word 'heal'.",
        true, ch, 0, 0, TO_ROOM);
    spell_heal(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_invisibility (char_data *ch, char_data *vict) {
    act("$n fades out of existance with the word 'invisibility'.",
        true, ch, 0, 0, TO_ROOM);
    spell_invisibility(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_poison (char_data *ch, char_data *vict) {
    act("$n calls upon all that is noxious with an utterance of 'poison'.",
        true, ch, 0, 0, TO_ROOM);
    spell_poison(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_poison_gas (char_data *ch, char_data *vict) {
    act("$n exhales a thick noxious fog with an utterance of 'poison gas'.",
        true, ch, 0, 0, TO_ROOM);
    spell_poison_gas(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_remove_curse (char_data *ch, char_data *vict) {
    act("$n recovers with the words 'remove curse'.",
        true, ch, 0, 0, TO_ROOM);
    spell_remove_curse(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_sanctuary (char_data *ch, char_data *vict) {
    act("Drawing upon inner strength, $n is now protected by 'sanctuary'.",
        true, ch, 0, 0, TO_ROOM);
    spell_sanctuary(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_electrocute (char_data *ch, char_data *vict) {
    act("$n builds up a great charge of electricity with the word 'electrocute'.",
        true, ch, 0, 0, TO_ROOM);
    spell_electrocute(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_remove_poison (char_data *ch, char_data *vict) {
    act("$n drives off the impurities within with the words 'remove poison'.",
        true, ch, 0, 0, TO_ROOM);
    spell_remove_poison(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_flamestrike (char_data *ch, char_data *vict) {
    act("$n brings forth a blast of fire with an utterance of 'flamestrike'.",
        true, ch, 0, 0, TO_ROOM);
    spell_flamestrike(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_electric_fire (char_data *ch, char_data *vict) {
    act("$n creates a mass of crackling flame with an utterance of 'electric fire'.",
        true, ch, 0, 0, TO_ROOM);
    spell_electric_fire(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_weakness (char_data *ch, char_data *vict) {
    act("$n drains the strength of others with an utterance of 'weakness'.",
        true, ch, 0, 0, TO_ROOM);
    spell_weakness(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_dispel_magic (char_data *ch, char_data *vict) {
    act("$n dissolves some magic with an invocation of 'dispel magic'.",
        true, ch, 0, 0, TO_ROOM);
    spell_dispel_magic(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_paralyze (char_data *ch, char_data *vict) {
    act("The air seems to thicken and solidify as $n utters the word 'paralyze'.",
        true, ch, 0, 0, TO_ROOM);
    spell_paralyze(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_acid_blast (char_data *ch, char_data *vict) {
    act("The air reeks with noxious fumes as $n utters the words 'acid blast'.",
        true, ch, 0, 0, TO_ROOM);
    spell_acid_blast(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_decay (char_data *ch, char_data *vict) {
    act("$n attacks the living flesh with the word 'decay'.",
        true, ch, 0, 0, TO_ROOM);
    spell_decay(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_wind_storm (char_data *ch, char_data *vict) {
    act("The winds reach hurricane proportions as $n utters the words 'wind storm'.",
        true, ch, 0, 0, TO_ROOM);
    spell_wind_storm(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_ice_storm (char_data *ch, char_data *vict) {
    act("The air freezes with flying ice as $n utters the words 'ice storm'.",
        true, ch, 0, 0, TO_ROOM);
    spell_ice_storm(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_vampyric_touch (char_data *ch, char_data *vict) {
    act("$n grins evilly and reaches out with clawed hands after uttering 'vampyric touch'.",
        true, ch, 0, 0, TO_ROOM);
    spell_vampyric_touch(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_monsum (char_data *ch, char_data *vict) {
    act("$n conjures assistance with an utterance of 'monsum'.",
        true, ch, 0, 0, TO_ROOM);

    spell_info* spell = spell_by_number(SPELL_MONSUM);
    spell->cast(GET_MAX_LEVEL(ch), ch, "", SPELL_TYPE_SPELL, vict);

    EACH_FOLLOWER(ch, dude) {
        if (IS_AFFECTED(dude, AFF_CHARM)) {
            if (!IS_SET(dude->mob_act, ACT_GUARDIAN))
                do_order(ch, "followers guard on", cmd_fake);
        }
    } END;
}

void pre_fireshield (char_data *ch, char_data *vict) {
    act("$n throws up a wall of flame, and is now protected by a 'fireshield'.",
        true, ch, 0, 0, TO_ROOM);
    spell_fireshield(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_cure_serious (char_data *ch, char_data *vict) {
    act("The life force of $n rejuvenates with the words 'cure serious'.",
        true, ch, 0, 0, TO_ROOM);
    spell_cure_serious(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_refresh (char_data *ch, char_data *vict) {
    act("$n grows livelier with an utterance of 'refresh'.",
        true, ch, 0, 0, TO_ROOM);
    spell_refresh(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, ch);
}

void pre_fear (char_data *ch, char_data *vict) {
    act("$n exploits hidden terrors with the word 'fear'.",
        true, ch, 0, 0, TO_ROOM);
    spell_fear(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_turn (char_data *ch, char_data *vict) {
    act("$n repels the undead with the word 'turn'.",
        true, ch, 0, 0, TO_ROOM);
    spell_turn(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_faerie_fire (char_data *ch, char_data *vict) {
    act("$n calls upon magical faeries for aid with the words 'faerie fire'.",
        true, ch, 0, 0, TO_ROOM);
    spell_faerie_fire(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_astral_walk(char_data* ch, char_data* vict) {
    sstring_t buf(GET_NAME(vict));

    buf += ", YOU are history!";

    do_comm(ch, buf, cmdRumor);

    spell_astral_walk(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);

    StartFight(ch, vict, true, true);
}

void pre_nature_walk(char_data* ch, char_data* vict)
{
    sstring_t buf(GET_NAME(vict));
    buf +=  ", you shall return the dirt!";

    do_comm(ch, buf, cmdRumor);

    spell_nature_walk(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
    StartFight(ch, vict, true, true);
}

void pre_lesser_gate(char_data* ch, char_data* vict)
{
    {
	sstring_t buf(GET_NAME(vict));
	buf += ", prepare to meet your maker!";
	do_comm(ch, buf, cmdRumor);
    }

    do_gateway(ch, vict->StrIdent(), cmdLgate);

    command_interpreter(ch, "enter gate", false);

    if(ch->in_room == vict->in_room)
        StartFight(ch, vict, true, true);
}

void pre_web (char_data *ch, char_data *vict) {
    act("Fine sticky strands fly outward as $n utters the word 'web'.",
        true, ch, 0, 0, TO_ROOM);
    spell_web(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_disintegrate (char_data *ch, char_data *vict) {
    act("$n wreaks havoc at the molecular level with the word 'disintegrate'.",
        true, ch, 0, 0, TO_ROOM);
    spell_disintegrate(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_lava_storm (char_data *ch, char_data *vict) {
    act("The skies rain molten rock as $n utters the words 'lava storm'.",
        true, ch, 0, 0, TO_ROOM);
    spell_lava_storm(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_true_sight (char_data *ch, char_data *vict) {
    act("$N's eyes fill with a ghostly glow as $n utters the words 'true sight'.",
        true, ch, 0, vict, TO_ROOM);
    spell_true_seeing(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}


/*** ----------------------------- SKILLS ----------------------------- ***/


void pre_sneak (char_data *ch, char_data *vict) {
    do_sneak (ch, "", cmd_fake);
}

void pre_hide (char_data *ch, char_data *vict) {
    act("$n quietly slips into the shadows...",
        true, ch, 0, 0, TO_ROOM);
    do_hide (ch, "", cmd_fake);
}

void pre_circle (char_data *ch, char_data *vict) {
    do_backstab (ch, GET_REAL_NAME(vict), cmdCircle);
}

void pre_taunt (char_data *ch, char_data *vict) {
    do_taunt (ch, GET_REAL_NAME( vict ), cmd_fake);
}

void pre_riddle (char_data *ch, char_data *vict) {
    do_riddle (ch, GET_REAL_NAME( vict ), cmd_fake);
}

void pre_backstab (char_data *ch, char_data *vict) {
    do_backstab (ch, GET_REAL_NAME(vict), cmd_fake);
}

void pre_dirt_throw (char_data *ch, char_data *vict) {
    if( ch->fighting )
        do_dirt_throw (ch, "", cmd_fake);
    else
        do_dirt_throw (ch, GET_REAL_NAME(vict), cmd_fake);
}

void pre_trip (char_data *ch, char_data *vict) {
    if(ch->fighting)
        do_bash (ch, "", cmdTrip);
    else
        do_bash (ch, GET_REAL_NAME(vict), cmdTrip);
}

void pre_kick (char_data *ch, char_data *vict) {
    if(ch->fighting)    /* looks redundant, but is needed because */
        do_kick (ch, "", cmd_fake);      /* of poly's having the same name */
    else
        do_kick (ch, GET_REAL_NAME(vict), cmd_fake);
}

void pre_bash (char_data *ch, char_data *vict) {
    if(ch->fighting)
        do_bash (ch, "", cmdBash);
    else
        do_bash (ch, GET_REAL_NAME(vict), cmdBash);
}

void pre_sunray (char_data *ch, char_data *vict) {
    spell_sunray(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_ansum (char_data *ch, char_data *vict) {
    act("$n conjures assistance from the wilds with an utterance of 'ansum'.",
        true, ch, 0, 0, TO_ROOM);


    cast_spell(SPELL_ANSUM, GET_MAX_LEVEL(ch), ch, "",
               SPELL_TYPE_SPELL, vict);

    EACH_FOLLOWER(ch, dude) {
        if (IS_AFFECTED(dude, AFF_CHARM)) {
            if (!IS_SET(dude->mob_act, ACT_GUARDIAN))
                do_order(ch, "followers guard on", cmd_fake);
        }
    } END;
}

void pre_thorn (char_data *ch, char_data *vict) {
    act("$n calls to the plants for aid with the word 'thorn'.",
        true, ch, 0, 0, TO_ROOM);
    spell_thorn(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_vine (char_data *ch, char_data *vict) {
    act("The ground rumbles as $n utters the word 'vine'.",
        true, ch, 0, 0, TO_ROOM);
    spell_vine(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_creeping_doom (char_data *ch, char_data *vict) {
    spell_creep(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_camouflage (char_data *ch, char_data *vict) {
    act("$n camouflages $mself and fades into the foliage.",
        true, ch, 0, 0, TO_ROOM);
    do_camouflage(ch, "", cmd_fake);
}

void pre_geyser (char_data* ch, char_data* vict) {
    spell_geyser(GET_MAX_LEVEL(ch), ch, SPELL_TYPE_SPELL, vict);
}

void pre_drain_mana(char_data* ch, char_data* vict) {
    do_drain_mana(ch, "", cmd_fake);
}

void pre_vanish (char_data *ch, char_data *vict) {
    do_invisibility(ch, "", cmd_fake);
}

void pre_illusionary_shroud(char_data *ch, char_data *vict) {
    do_illusionary_shroud(ch, "", cmd_fake);
}

void pre_thought_fortress(char_data *ch, char_data *vict) {
    do_thought_fortress(ch, "",cmd_fake);
}

void pre_phantasmal (char_data *ch, char_data *vict) {
    do_phantasmal_killer (ch, "", cmd_fake);
    do_order(ch, "followers guard on", cmd_fake);
}

void pre_spell_shield (char_data *ch, char_data *vict) {
    do_spell_shield(ch, "", cmd_fake);
}

void pre_psionic_blast (char_data *ch, char_data *vict) {
    if(ch->fighting)
        do_psi_attack (ch, "", cmdBlast);
    else
        do_psi_attack (ch, GET_REAL_NAME(vict), cmdBlast);
}

void pre_lay_on_hands (char_data *ch, char_data *vict) {
    do_lay_on_hands (ch, GET_REAL_NAME(ch), cmd_fake);
}

void pre_holy_warcry (char_data *ch, char_data *vict) {
    if(ch->fighting)
        do_holy_warcry (ch, "", cmd_fake);
    else
        do_holy_warcry (ch, GET_REAL_NAME(vict), cmd_fake);
}

void pre_thrust (char_data *ch, char_data *vict) {
    if(ch->fighting)
        do_thrust (ch, "", cmd_fake);
    else
        do_thrust (ch, GET_REAL_NAME(vict), cmd_fake);
}

void pre_stun (char_data *ch, char_data *vict) {
    if(ch->fighting)
        do_stun (ch, "", cmd_fake);
    else
        do_stun (ch, GET_REAL_NAME(vict), cmd_fake);
}

void pre_disarm (char_data *ch, char_data *vict) {
    if(ch->fighting)
        do_disarm (ch, "", cmd_fake);
    else
        do_disarm (ch, GET_REAL_NAME(vict), cmd_fake);
}

void pre_berserk (char_data *ch, char_data *vict) {
    do_berserk (ch, "", cmd_fake);
}
