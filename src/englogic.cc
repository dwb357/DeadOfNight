/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/10/20 02:17:33 $
*  $Revision: 1.38 $
*/

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "constants.h"
#include "fight.h"
#include "engine.h"
#include "spell_util.h"
#include "spells.h"
#include "db.h"
#include "utility.h"
#include "multiclass.h"
#include "handler.h"
#include "race.h"
#include "utils.h"
#include "util_num.h"
/* --------------------------- SUPPORT ROUTINES ------------------------ */

int wilderness(char_data *ch);

int logic_damage(char_data* vict, int imm_bit) {
    if(IsImmune(vict, imm_bit))
        return 0;
    else if(IsResist(vict, imm_bit))
        return 1;
    else if(IsSusc(vict, imm_bit))
        return 3;
    return 2;
}

/* simulate the saves of the victim, return appropriate value */
int logic_saves (char_data *vict, word save_type, long immune_type) {
    int save;

    if(IsImmune(vict,immune_type))
        return(0);

    if(IsSusc(vict,immune_type))
        return (3);

    save = vict->apply_saving_throw[save_type] * 2;

    if(!IS_NPC(vict))
        save += saving_throws(vict, save_type);

    if(save < 1)
        return 0;

    if(save >= 20)
        return (3);

    if(IsResist(vict,immune_type))
        return ((save/5)-1);

    return (save/5);
}

/* simulate the skill saves of the victim, return appropriate value */
int logic_skill_saves(int clss, char_data *ch, char_data *vict) {
    int save;

    save=60;
    if(GET_LEVEL(ch, clss)>GET_MAX_LEVEL(vict))
        save=70;
    else if(GET_LEVEL(ch, clss)<GET_MAX_LEVEL(vict))
        save=40;

    if(GET_INT(ch)>GET_WIS(vict))
        save += 5;
    else if(GET_INT(ch)<GET_WIS(vict))
        save -= 10;

    if(GET_DEX(vict)>10)
        save -= 5;
    else if(GET_DEX(vict)<10)
        save += 5;

    return ((save-1)/25);
}

/* simulate the new skill saves of the victim, return appropriate value */
int logic_new_skill_saves(char_data *ch, char_data *vict,
                          int skill, int extra, long immune) {
    int chance;

    if(IsImmune(vict, immune))
        return(0);
    if(IsSusc(vict, immune))
        return (3);
    if(ch->skills.empty())
        return 0;
    chance = GET_MAX_LEVEL(ch) - (extra + GET_MAX_LEVEL(vict));
    chance = chance * 90 / 20 + 50;
    chance = chance * GET_SKILL(ch, skill) / 100;
    chance = bound(5, chance, 95);

    return (chance/25);
}

int can_cast(char_data* ch) {
    return ((GET_POS(ch) > POSITION_SITTING) &&
            (GET_CLASS(ch) &
             (CLASS_MAGIC_USER | CLASS_CLERIC | CLASS_DRUID | CLASS_PSI)));
}

/* ---------------------------- LOGIC ROUTINES ------------------------- */

int logic_acid_rain(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return(logic_damage(vict, IMM_ACID));
}

int logic_chill_touch(char_data *ch, char_data *vict) {
    return (logic_damage(vict,IMM_COLD));
}

int logic_burning_hands(char_data *ch, char_data *vict) {
    return(logic_damage(vict, IMM_FIRE));
}

int logic_shocking_grasp(char_data *ch, char_data *vict) {
    return (logic_damage(vict,IMM_ELEC));
}

int logic_earthquake(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return(2);
}

int logic_implode(char_data *ch, char_data *vict) {
    return (logic_damage(vict,IMM_ENERGY));
}

int logic_chain_electrocution(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return(logic_damage(vict, IMM_ELEC));
}

int logic_harmful_touch(char_data *ch, char_data *vict) {
    return (logic_damage(vict,IMM_ENERGY));
}

int logic_fireball(char_data *ch, char_data *vict) {
    return(logic_damage(vict, IMM_FIRE));
}

int logic_call_lightning(char_data *ch, char_data *vict) {
    if(weather_info.sky>=SKY_RAINING)
        return (logic_damage(vict,IMM_ELEC));
    return (0);
}

int logic_energy_drain(char_data *ch, char_data *vict) {
    return(logic_saves(vict,SAVING_SPELL,IMM_DRAIN));
}

int logic_rupture(char_data *ch, char_data *vict) {
    return (logic_damage(vict,IMM_ENERGY));
}

int logic_teleport(char_data *ch, char_data *vict) {
    return (logic_saves(vict,SAVING_SPELL,IMM_HOLD));
}

int logic_blindness(char_data *ch, char_data *vict) {
    if(!affected_by_spell(vict, SPELL_BLINDNESS))
        return (logic_saves(vict,SAVING_SPELL,0));
    return (0);
}

int logic_cure_blind(char_data *ch, char_data *vict) {
    if(GET_POS(ch)>=POSITION_STANDING &&
            affected_by_spell(ch, SPELL_BLINDNESS))
        return (2);
    return (0);
}

int logic_cure_critic(char_data *ch, char_data *vict) {
    if(GET_HIT(ch) < (GET_MAX_HIT(ch)-50))
        return (2);
    return (0);
}

int logic_cure_light(char_data *ch, char_data *vict) {
    if(GET_HIT(ch) < (GET_MAX_HIT(ch)-12))  /* 12 comes from 3d4 */
        return (1);
    return (0);
}

int logic_curse(char_data *ch, char_data *vict) {
    if(affected_by_spell(vict, SPELL_CURSE))
        return (0);
    return (logic_saves(vict,SAVING_SPELL,0));
}

int logic_fire_wind(char_data *ch, char_data *vict) {
    return(logic_damage(vict, IMM_FIRE));
}

int logic_frost_cloud(char_data *ch, char_data *vict) {
    return(logic_damage(vict, IMM_COLD));
}

int logic_heal(char_data *ch, char_data *vict) {
    if(GET_HIT(ch) < (GET_MAX_HIT(ch)-100))
        return (3);
    return (0);
}

int logic_invisibility(char_data *ch, char_data *vict) {
    if(GET_POS(ch)<POSITION_STANDING ||
            affected_by_spell(ch,SPELL_INVISIBLE) ||
            IS_AFFECTED(ch, AFF_INVISIBLE))
        return (0);
    return (2);
}

int logic_poison(char_data *ch, char_data *vict) {
    return (logic_saves(vict,SAVING_SPELL,IMM_POISON));
}

int logic_poison_gas(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return (logic_saves(vict,SAVING_SPELL,IMM_POISON));
}

int logic_remove_curse(char_data *ch, char_data *vict) {
    if((GET_POS(ch) >= POSITION_STANDING) &&
            affected_by_spell(ch, SPELL_CURSE))
        return (2);
    return (0);
}

int logic_sanctuary(char_data *ch, char_data *vict) {
    if(GET_POS(ch)>=POSITION_STANDING &&
            !affected_by_spell(ch, SPELL_SANCTUARY) &&
            !IS_AFFECTED(ch,AFF_SANCTUARY))
        return (3);
    return (0);
}

int logic_stone_fist(char_data *ch, char_data *vict) {
    if(GET_POS(ch)>=POSITION_STANDING &&
            !affected_by_spell(ch, SPELL_STONE_FIST))
        return (3);
    return (0);
}

int logic_electrocute(char_data *ch, char_data *vict) {
    return (logic_saves(vict,SAVING_SPELL,IMM_ELEC));
}

int logic_remove_poison(char_data *ch, char_data *vict) {
    if((GET_POS(ch)>=POSITION_STANDING) &&
            affected_by_spell(ch, SPELL_POISON))
        return (2);
    return (0);
}

int logic_flamestrike(char_data *ch, char_data *vict) {
    return (logic_saves(vict, SAVING_SPELL, IMM_FIRE));
}

int logic_electric_fire(char_data *ch, char_data *vict) {
    return (logic_saves(vict, SAVING_SPELL, IMM_ELEC));
}

int logic_weakness(char_data *ch, char_data *vict) {
    if(!affected_by_spell(vict, SPELL_WEAKNESS))
        return (logic_saves(vict, SAVING_SPELL, IMM_DRAIN));
    return (0);
}

int logic_dispel_magic(char_data *ch, char_data *vict) {
    if(GET_MAX_LEVEL(ch)>=GET_MAX_LEVEL(vict))
        if(IS_AFFECTED(vict, AFF_SANCTUARY) ||
                IS_AFFECTED(vict, AFF_FIRESHIELD) ||
                affected_by_spell(vict, SPELL_WARD_FIRE) ||
                affected_by_spell(vict, SPELL_WARD_COLD) ||
                affected_by_spell(vict, SPELL_WARD_ELEC) ||
                affected_by_spell(vict, SPELL_WARD_ENERGY) ||
                affected_by_spell(vict, SPELL_WARD_ACID) ||
                affected_by_spell(vict, SPELL_STONE_FIST) ||
                affected_by_spell(vict, SPELL_HASTE))
            return (3);
    return (0);
}

int logic_paralyze(char_data *ch, char_data *vict) {
    if(IS_AFFECTED(vict, AFF_PARALYSIS) ||
            (GET_MAX_LEVEL(ch)+3)<GET_MAX_LEVEL(vict))
        return (0);
    return (logic_new_skill_saves(ch, vict, SKILL_STUN, 0, IMM_HOLD));
}

int logic_fear(char_data *ch, char_data *vict) {
    if(GET_MAX_LEVEL(ch)<=GET_MAX_LEVEL(vict) || IsUndead(vict))
        return (0);
    return (logic_saves(vict, SAVING_SPELL, IMM_HOLD));
}

int logic_acid_blast(char_data *ch, char_data *vict) {
    return (logic_saves(vict, SAVING_SPELL, IMM_ACID));
}

int logic_decay(char_data *ch, char_data *vict) {
    return (logic_saves(vict, SAVING_SPELL, IMM_ENERGY));
}

int logic_wind_storm(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return (1);
}

int logic_ice_storm(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return (logic_damage(vict,IMM_COLD));
}

int logic_vampyric_touch(char_data *ch, char_data *vict) {
    return (logic_damage(vict,IMM_DRAIN));
}

int logic_monsum(char_data *ch, char_data *vict) {
    vict = FindVictim(ch, IS_SET(ch->mob_act, ACT_META_AGG));

    if(!CountFollowers(ch, NULL) || !vict)
        return (0);
    return (logic_damage(vict,IMM_BLUNT));
}

int logic_fireshield(char_data *ch, char_data *vict) {
    if(!IS_AFFECTED(ch, AFF_FIRESHIELD) &&
            !affected_by_spell(ch, SPELL_FIRESHIELD))
        return (3);
    return (0);
}

int logic_cure_serious(char_data *ch, char_data *vict) {
    if(GET_HIT(ch) < (GET_MAX_HIT(ch)-25))
        return (2);
    return (0);
}

int logic_refresh(char_data *ch, char_data *vict) {
    if(GET_MOVE(ch)<move_limit(ch))
        return (2);
    return (0);
}

int logic_turn(char_data *ch, char_data *vict) {
    if(GET_MAX_LEVEL(ch)<=GET_MAX_LEVEL(vict) || !IsUndead(vict))
        return (0);
    return (logic_saves(vict, SAVING_SPELL, IMM_HOLD));
}

int logic_faerie_fire(char_data *ch, char_data *vict) {
    if(affected_by_spell(vict, SPELL_FAERIE_FIRE))
        return (0);
    return (logic_saves(vict, SAVING_SPELL, 0));
}

bool travel_logic(char_data* ch, char_data* vict) {
    room_data* rp = 0;

    return (travel_check(ch, vict) &&
            (rp = real_roomp(vict->in_room)) &&
            !(IS_SET(rp->room_flags, PEACEFUL)));
}

int logic_astral_walk(char_data* ch, char_data* vict) {
    if(!(ch->hatefield & HATE_CHAR))
        return 0;

    vector<GAMEDATA, ptrfree>::iterator	it;

    for(it = ch->hates.clist.begin() ; it != ch->hates.clist.end() ; ++it) {
        char_data*	targ = FindChar(*it);

        if(targ && travel_logic(ch, targ))
            return 3;
    }

    return 0;
}

int logic_nature_walk(char_data* ch, char_data* vict) {
    if(!(ch->hatefield & HATE_CHAR))
        return 0;

    vector<GAMEDATA, ptrfree>::iterator	it;

    for(it = ch->hates.clist.begin() ; it != ch->hates.clist.end() ; ++it) {
        char_data*	targ = FindChar(*it);

        if(targ && travel_logic(ch, targ) &&
                wilderness(ch) &&
                wilderness(targ))
            return 3;
    }

    return 0;
}

int logic_lesser_gate(char_data* ch, char_data* vict) {
    if(!(ch->hatefield & HATE_CHAR))
        return 0;

    vector<GAMEDATA, ptrfree>::iterator	it;

    for(it = ch->hates.clist.begin() ; it != ch->hates.clist.end() ; ++it) {
        char_data*	targ = FindChar(*it);

        if(targ && travel_logic(ch, targ))
            return 3;
    }

    return 0;
}

int logic_web(char_data *ch, char_data *vict) {
    if(GET_MOVE(vict)>move_limit(vict)/4)
        return (logic_saves(vict, SAVING_PARA, IMM_HOLD));
    return (0);
}

int logic_disintegrate(char_data *ch, char_data *vict) {
    return (logic_damage(vict,IMM_ENERGY));
}

int logic_lava_storm(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return(logic_damage(vict, IMM_FIRE));
}

int logic_true_sight(char_data *ch, char_data *vict) {
    if(GET_POS(ch)>=POSITION_STANDING &&
            !affected_by_spell(ch, SPELL_TRUE_SIGHT) &&
            !IS_AFFECTED(ch,AFF_TRUE_SIGHT))
        return (3);
    return (0);
}

/* ------------------------------------------------------------------ */

int logic_sneak(char_data *ch, char_data *vict) {
    if(GET_POS(ch)<POSITION_STANDING || IS_AFFECTED(ch, AFF_SNEAK))
        return (0);

    return (3);
}

int logic_hide(char_data *ch, char_data *vict) {
    if(GET_POS(ch)<POSITION_STANDING || IS_AFFECTED(ch, AFF_HIDE) ||
            !IS_SET(ch->mob_act, ACT_SENTINEL))
        return (0);

    return (3);
}

int logic_trip(char_data *ch, char_data *vict) {
    int val;

    if(ch->attackers>3 ||
            vict->attackers>5 ||
            MOUNTED(vict) ||
            !can_cast(vict))
        return (0);

    val=50;
    val -= dex_app[GET_DEX(ch)].reaction*10;
    val += dex_app[GET_DEX(vict)].reaction*10;
    if(GET_MAX_LEVEL(vict)>12)
        val += ((GET_MAX_LEVEL(vict)-10)*5);

    val=min(75,100-val);
    return (val/25);
}

int logic_dirt_throw( char_data *ch, char_data *vict) {
    obj_data*   wpn = FindObject(ch->equipment[WEAR_ONHAND]);

    if( GET_POS(ch) < POSITION_STANDING ||
            !CAN_SEE(vict, ch ) ||
            !wpn )
        return 0;

    if(wpn->value[3] != 11 &&
            wpn->value[3] != 1  &&
            wpn->value[3] != 10)
        return 0;

    return(logic_new_skill_saves(ch, vict, SKILL_DIRT_THROW, 5, 0));
}

int logic_circle( char_data *ch, char_data *vict) {
    obj_data*	wpn = FindObject(ch->equipment[WEAR_ONHAND]);

    if(GET_POS(ch) < POSITION_STANDING)
        return 0;

    if( !wpn ||
            CAN_SEE(vict, ch) ||
            MOUNTED(vict) || IsImmune(vict, IMM_PIERCE) ||
            GET_MOVE(ch) < 15 ||
            vict->attackers >= 3 ||
            (IS_SET(vict->mob_act, ACT_HUGE) && !IS_AFFECTED(ch, AFF_FLYING)))
        return 0;

    if(wpn->value[3] != 11 &&
            wpn->value[3] != 1  &&
            wpn->value[3] != 10)
        return 0;

    return 3;
}

int logic_backstab(char_data *ch, char_data *vict) {
    obj_data*	wpn = FindObject(ch->equipment[WEAR_ONHAND]);

    if(GET_POS(ch)<POSITION_STANDING)
        return 0;

    if(IS_SET(vict->mob_act, ACT_HUGE) || !wpn ||
            ch->attackers || vict->attackers>=3 || ch->fighting ||
            MOUNTED (vict) || IsImmune(vict, IMM_PIERCE))
        return 0;

    if(wpn->value[3] != 11 &&
            wpn->value[3] != 1  &&
            wpn->value[3] != 10)
        return 0;

    return 3;
}

int logic_taunt( char_data *ch, char_data *vict ) {
    if( ch->attackers > 2 ||
            !CAN_SEE( ch, vict ) ||
            MOUNTED( vict ) )
        return (0);

    if( affected_by_spell(vict, SKILL_TAUNT))
        return (0);

    return( logic_new_skill_saves(ch, vict, SKILL_TAUNT, 0, IMM_SONIC ) );
}

int logic_riddle( char_data *ch, char_data *vict ) {
    if( ch->fighting )
        return (0);

    if( vict->attackers >= 3 ||
            !CAN_SEE( ch, vict ) ||
            MOUNTED( vict ) )
        return (0);

    return (logic_new_skill_saves( ch, vict, SKILL_RIDDLE, 0, IMM_SONIC)/2);
}

int logic_kick(char_data *ch, char_data *vict) {
    int val;

    if(ch->attackers>2 ||
            vict->attackers>2 ||
            MOUNTED(vict))
        return (0);

    val=((10-(GET_AC(vict)/10))<<1)+50;
    val=min(75,100-val);

    return (val/25)+1;
}

int logic_bash(char_data *ch, char_data *vict) {
    int val;

    if(ch->attackers>3 ||
            vict->attackers>5 ||
            MOUNTED(vict) ||
            !can_cast(vict))
        return (0);

    val=50;
    val -= dex_app[GET_DEX(ch)].reaction*10;
    val += dex_app[GET_DEX(vict)].reaction*10;
    if(GET_MAX_LEVEL(vict)>12)
        val += ((GET_MAX_LEVEL(vict)-10)*5);

    val=min(75,100-val);
    return (val/25);
}

int logic_sunray(char_data *ch, char_data *vict) {
    if(!OUTSIDE(ch) ||
            weather_info.sunlight==SUN_DARK ||
            affected_by_spell(vict,SPELL_BLINDNESS))
        return (0);

    return (logic_saves(vict, SAVING_SPELL, 0));
}

int logic_ansum(char_data *ch, char_data *vict) {
    if(!wilderness(ch))
        return (0);

    vict = FindVictim(ch, IS_SET(ch->mob_act, ACT_META_AGG));

    if(!CountFollowers(ch, NULL) || !vict)
        return (0);

    return (logic_damage(vict,IMM_BLUNT));
}

int logic_thorn(char_data *ch, char_data *vict) {
    if(!wilderness(ch))
        return (0);

    return (2);
}

int logic_vine(char_data *ch, char_data *vict) {
    if(!wilderness(ch))
        return (0);

    return (2);
}

int logic_creeping_doom(char_data *ch, char_data *vict) {
    if(!wilderness(ch))
        return (0);

    return (2);
}

int logic_camouflage(char_data *ch, char_data *vict) {
    if(!wilderness(ch))
        return (0);

    return (logic_hide(ch, vict));
}

int logic_geyser(char_data *ch, char_data *vict) {
    if(ch->attackers<2)
        return(0);
    return(2);
}

int logic_drain_mana(char_data* ch, char_data* vict) {
    double	need = (((double) (GET_MAX_MANA(ch) - GET_MANA(ch))) /
                   (double) GET_MAX_MANA(ch));

    // less important if they don't use mana
    if(!HasClass(vict, (CLASS_MAGIC_USER |
                        CLASS_CLERIC |
                        CLASS_PALADIN |
                        CLASS_DRUID |
                        CLASS_PSI |
                        CLASS_RANGER |
                        CLASS_SHIFTER)))
        need /= 2.;

    // more important if they LIVE on mana...
    if(HasClass(vict, (CLASS_MAGIC_USER |
                       CLASS_CLERIC |
                       CLASS_DRUID  |
                       CLASS_PSI |
                       CLASS_SHIFTER)))
        need *= 2.;

    // don't bother if they don't have mana
    if(GET_MANA(vict) < 50)
        return 0;

    // figure out how susceptible they are
    if(IsImmune(vict, IMM_PSIONIC))
        return 0;
    else if(IsResist(vict, IMM_PSIONIC))
        return (int) (2. * need);
    else if(IsSusc(vict, IMM_PSIONIC))
        return (int) (8. * need);

    return (int) (4. * need);
}

int logic_vanish(char_data *ch, char_data *vict) {
    if(GET_POS(ch)<POSITION_STANDING ||
            affected_by_spell(ch,SPELL_INVISIBLE) ||
            IS_AFFECTED(ch, AFF_INVISIBLE))
        return (0);

    return (3);
}

int logic_illusionary_shroud(char_data *ch, char_data *vict) {
    if(affected_by_spell(ch, SKILL_ILLUSIONARY_SHROUD))
        return (0);

    return (3);
}

int logic_phantasmal(char_data *ch, char_data *vict) {
    vict = FindVictim(ch, IS_SET(ch->mob_act, ACT_META_AGG));

    if(!CountFollowers(ch, NULL) || !vict)
        return (0);

    return (logic_damage(vict,IMM_BLUNT));
}

int logic_spell_shield(char_data *ch, char_data *vict) {
    if(affected_by_spell(ch,SKILL_SPELL_SHIELD) ||
            !IS_SET(ch->mob_act, ACT_SENTINEL))
        return (0);
    return (3);
}

int logic_thought_fortress(char_data *ch, char_data *vict) {
    if(IsImmune(ch, IMM_PSIONIC))
        return (0);
    return(3);
}

int logic_psionic_blast(char_data *ch, char_data *vict) {
    if(IsUndead(vict))
        return 0;
    return (logic_damage(vict, IMM_PSIONIC));
}

int logic_lay_on_hands(char_data *ch, char_data *vict) {
    if(ch->alignment<350)
        return (0);

    if((ch->max_hit - ch->hit) <
            (ch->level[PALADIN_LEVEL_IND]*3))
        return (0);
    return (3);
}

int logic_holy_warcry(char_data *ch, char_data *vict) {
    int diff;

    if(ch->alignment<350)
        return (0);

    if(vict->alignment > 950)
        return 0;

    diff=ch->level[PALADIN_LEVEL_IND]-GET_MAX_LEVEL(vict);
    if(diff>19)
        return (3);
    if(diff<=-11)
        return (0);

    if(diff>10)
        diff=1;
    else if(diff>-6)
        diff=0;
    else
        diff=-1;

    diff += logic_skill_saves(PALADIN_LEVEL_IND, ch, vict);
    diff = bound(0, diff, 3);

    if(IS_GOOD(vict) && diff > 0)
        diff -= 1;

    return (diff);
}

int logic_thrust(char_data *ch, char_data *vict) {
    return (logic_skill_saves(RANGER_LEVEL_IND, ch, vict));
}

int logic_stun(char_data *ch, char_data *vict) {
    if(ch->move<30 || IS_AFFECTED(vict,AFF_PARALYSIS))
        return (0);
    return (logic_new_skill_saves(ch, vict, SKILL_STUN, 0, IMM_HOLD));
}

int logic_disarm(char_data *ch, char_data *vict) {
    int mods;
    obj_data* wpn = 0;

    if(ch->attackers>3 ||
            !(wpn = FindObject(vict->equipment[WEAR_ONHAND])) ||
            GET_ITEM_TYPE(wpn) != ITEM_WEAPON)
        return 0;

    mods = dex_app[GET_DEX(vict)].reaction - dex_app[GET_DEX(ch)].reaction;

    return logic_new_skill_saves(ch, vict, SKILL_DISARM, mods, 0);
}

int logic_berserk(char_data *ch, char_data *vict) {
    if(!ch->fighting ||
            IS_AFFECTED(ch, AFF_BERSERK) ||
            GET_MANA(ch)<17 ||
            GET_MOVE(ch)<17)
        return (0);

    return (3);
}
