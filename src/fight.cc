/*
*  $Author: dwb $
*  $Date: 1997/08/12 02:14:55 $
*  $Revision: 1.103 $
*/

#include "config.h"

#include <stdio.h>
#include <assert.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#if USE_unistd
#include <unistd.h>
#endif
    
#include "structs.h"
#include "comm.h"
#include "handler.h"
#include "db.h"
#include "spells.h"
#include "fight.h"
#include "utility.h"
#include "recept.h"
#include "magicutils.h"
#include "opinion.h"
#include "multiclass.h"
#include "limits.h"
#include "act.h"
#include "spec.h"
#include "spell_util.h"
#include "constants.h"
#include "mobact.h"
#include "spelltab.h"
#include "channels.h"
#include "util_str.h"
#include "interp.h"
#include "race.h"
#include "hero.h"
#include "ringlog.h"
#include "newsaves.h"
#include "actor.h"
#include "skills.h"
#include "util_mem.h"
#include "utils.h"
#include "occur.h"
#include "timers.h"
#include "periodic.h"
#include "newsaves.h"
#include "vnum.h"
#include "craft.h"

typedef struct
{
    event_t		event;
    struct char_data*	ch;
}	CombatEvent;

typedef struct
{
    event_t		event;
    struct char_data*	charac;
    struct char_data*	charging;
    int			charge_dir;
}	ChargeEvent;

/* forward declarations */
void DamageStuff(struct char_data *v, int type, int dam);
void BreakLifeSaverObj( struct char_data *ch);
int BrittleCheck(struct char_data *ch, int dam);
int SkipImmortals(struct char_data *v, int amnt);
int Getw_type(struct obj_data *wielded);
void MakeScrap( struct char_data *ch, struct obj_data *obj, int dam_type);
int WeaponSpell(struct char_data *c, struct char_data *v,
		 int type, struct obj_data* w);
int DamagedByAttack(struct char_data* ch, struct obj_data *i, int dam_type);
int DamageItem(struct char_data *ch, struct obj_data *o, int num);
int GetItemDamageType(int type);
void FireShieldCheck(struct char_data* ch, struct char_data* v,
		     int type, int dam);
void death_exp(struct char_data* ch, struct char_data* victim);
void death_cries(struct char_data* ch, struct char_data* victim);
int IsWeaponTooHeavy(struct char_data *ch, struct obj_data* wpn);
int combat_func(CombatEvent* event, long now);
int charge_func(ChargeEvent* event, long now);
int get_speed(struct char_data* ch);
void deal_bound(struct char_data* attacker);
void deal_binding(struct char_data* attacker);
void set_charging(struct char_data* ch, struct char_data* targ, int dir);
void player_attack(char_data* ch, char_data* vict);
void player_kill(char_data* vict, char_data* killer);
    
/* Structures */
typedef int (*damage_func)(struct char_data *ch, struct char_data *v,
			   int dam, int type, struct obj_data* wpn);

char PeacefulFlag = 1;

/* Weapon attack texts */
struct attack_hit_type attack_hit_text[] =
{
  {"punch",  "punches"},         /* TYPE_HIT      */
  {"pound",  "pounds"},          /* TYPE_BLUDGEON */
  {"pierce", "pierces"},         /* TYPE_PIERCE   */
  {"slash",  "slashes"},         /* TYPE_SLASH    */
  {"whip",   "whips"},           /* TYPE_WHIP     */
  {"claw",   "claws"},           /* TYPE_CLAW     */
  {"bite",   "bites"},           /* TYPE_BITE     */
  {"sting",  "stings"},          /* TYPE_STING    */
  {"crush",  "crushes"},         /* TYPE_CRUSH    */
  {"cleave", "cleaves"},
  {"stab",   "stabs"},
  {"smash",  "smashes"},
  {"smite",  "smites"},
  {"impale", "impales"}          /* TYPE_RANGEWEAPON */
};




/* The Fight related routines */


void appear(struct char_data *ch)
{
    bit_affect_from_char(ch, AFF_INVISIBLE);
  
    REMOVE_BIT(ch->affected_by, AFF_INVISIBLE);

    act("$n suddenly fades into existence.", TRUE, ch,0,0,TO_ROOM);
}



void load_messages(void)
{
  FILE *f1;
  int i,type;
  struct message_type *messages;
  char chk[100];
  
  if (!(f1 = fopen(MESS_FILE, "r"))){
    perror("read messages");
    exit(0);
  }
  
  /*
    find the memset way of doing this...
    */
  
  for (i = 0; i < MAX_MESSAGES; i++)	{ 
    fight_messages[i].a_type = 0;
    fight_messages[i].number_of_attacks=0;
    fight_messages[i].msg = 0;
  }
  
  fscanf(f1, " %s \n", chk);
  
  i = 0;
  
  while(*chk == 'M')	{
    fscanf(f1," %d\n", &type);
    
    if(i>=MAX_MESSAGES){
      log("Too many combat messages.");
      exit(0);
    }
    
    CREATE(messages,struct message_type,1);
    fight_messages[i].number_of_attacks++;
    fight_messages[i].a_type=type;
    messages->next=fight_messages[i].msg;
    fight_messages[i].msg=messages;
    
    messages->die_msg.attacker_msg      = fread_string(f1);
    messages->die_msg.victim_msg        = fread_string(f1);
    messages->die_msg.room_msg          = fread_string(f1);
    messages->miss_msg.attacker_msg     = fread_string(f1);
    messages->miss_msg.victim_msg       = fread_string(f1);
    messages->miss_msg.room_msg         = fread_string(f1);
    messages->hit_msg.attacker_msg      = fread_string(f1);
    messages->hit_msg.victim_msg        = fread_string(f1);
    messages->hit_msg.room_msg          = fread_string(f1);
    messages->god_msg.attacker_msg      = fread_string(f1);
    messages->god_msg.victim_msg        = fread_string(f1);
    messages->god_msg.room_msg          = fread_string(f1);
    fscanf(f1, " %s \n", chk);
    i++;
  }
  
  fclose(f1);
}

void kill_messages(void)
{
    int				i;
    struct message_list*	list;

    for(list = fight_messages, i = MAX_MESSAGES ; i > 0 ; --i, ++list)
    {
	struct message_type*	msg = list->msg;
	
	if(msg)
	{
	    FREE(msg->die_msg.attacker_msg);
	    FREE(msg->die_msg.victim_msg);
	    FREE(msg->die_msg.room_msg);
	    FREE(msg->miss_msg.attacker_msg);
	    FREE(msg->miss_msg.victim_msg);
	    FREE(msg->miss_msg.room_msg);
	    FREE(msg->hit_msg.attacker_msg);
	    FREE(msg->hit_msg.victim_msg);
	    FREE(msg->hit_msg.room_msg);
	    FREE(msg->god_msg.attacker_msg);
	    FREE(msg->god_msg.victim_msg);
	    FREE(msg->god_msg.room_msg);
	    FREE(list->msg);
	}
    }
}

struct suffer_event
{
    event		header;
    CHARACTER		target;
};

void suffer_proc(event_t* evt, long now)
{
    suffer_event*	event = (suffer_event*) evt;
    struct char_data*	victim;
    CHARACTER		targ = event->target;
    
    if((victim = FindChar(targ)) != NULL)
    {
	BEGIN_ACTOR(victim)
	{
	    damage(victim, victim, 1, TYPE_SUFFERING, NULL);
	    event_queue_pulse(evt,
			      next_pulse(PULSE_PER_MUD_HOUR - 50 +
					 number(0, 100)),
			      suffer_proc,
			      NULL);
	}
	END_ACTOR;
    }
    else
	event_free(evt);
}

void update_pos( struct char_data *victim )
{
    bool			suffering = true;
    
    if (GET_HIT(victim) > 0 ) 
    {
	suffering = false;
	
	if (IS_AFFECTED(victim, AFF_PARALYSIS)) 
	    GET_POS(victim) = POSITION_STUNNED;
	else if(GET_POS(victim) < POSITION_SLEEPING)
	    GET_POS(victim) = POSITION_RESTING;
    }
    else if (GET_HIT(victim) <= -10)
    {
	suffering = false;
	GET_POS(victim) = POSITION_DEAD;
    }
    else if (GET_HIT(victim) <= -6) 
	GET_POS(victim) = POSITION_MORTALLYW;
    else if (GET_HIT(victim) <= -3) 
	GET_POS(victim) = POSITION_INCAP;
    else
    {
	suffering = false;
	GET_POS(victim) = POSITION_STUNNED;
    }

    if(suffering)
    {
	if(!victim->timers[SUFFER_TIMER])
	{
	    suffer_event*	event;
	    char		tag[256];
	    
	    CREATE(event, suffer_event, 1);
	    event->target = victim->myIdent;
	    
	    sprintf(tag, "suffer %s", GET_REAL_NAME(victim));
	    
	    victim->timers[SUFFER_TIMER] = 
		event_queue_pulse((event_t*) event,
				  next_pulse(PULSE_PER_MUD_HOUR - 50 +
					     number(0, 100)),
				  suffer_proc,
				  tag);
	}
    }
    else
    {
	if(victim->timers[SUFFER_TIMER])
	{
	    event_cancel(victim->timers[SUFFER_TIMER], 1);
	    victim->timers[SUFFER_TIMER] = 0;
	}
    }
}


int check_peaceful(struct char_data *ch, const char *msg)
{
    struct room_data *rp;

    if (!PeacefulFlag) return 0;
    rp = real_roomp(ch->in_room);
    if (rp && rp->room_flags&PEACEFUL) {
	send_to_char(msg, ch);
	return 1;
    }
    return 0;
}


int first_combat(struct char_data* ch)
{
    int	delay = number(1, PULSE_VIOLENCE) - dex_app[GET_DEX(ch)].reaction;
    
    if(delay < 0)
	delay = 0;

    if(delay > PULSE_VIOLENCE)
	delay = PULSE_VIOLENCE;
    
    if(ch->desc && delay < ch->desc->wait)
	delay = ch->desc->wait;
    
    return delay;
}
    
int next_combat(struct char_data* ch)
{
    int	delays[12][12] = 
    {
	/* 1   2   3   4   5   6   7   8   9  10  11  12 */
	{ 11, 10,  9,  8,  7,  6,  5,  4,  3,  2,  1, 12 },	/*  1 */
	{  5,  4,  3,  2,  1,  6,  5,  4,  3,  2,  1,  6 },	/*  2 */
	{  3,  2,  1,  4,  3,  2,  1,  4,  3,  2,  1,  4 },	/*  3 */
	{  2,  1,  3,  2,  1,  3,  2,  1,  3,  2,  1,  3 },	/*  4 */
	{  2,  1,  2,  1,  3,  2,  1,  2,  1,  2,  1,  3 },	/*  5 */
	{  1,  2,  1,  2,  1,  2,  1,  2,  1,  2,  1,  2 },	/*  6 */
	{  1,  2,  1,  2,  1,  1,  2,  1,  2,  1,  1,  2 },	/*  7 */
	{  1,  1,  2,  1,  1,  2,  1,  1,  2,  1,  1,  2 },	/*  8 */
	{  1,  1,  1,  2,  1,  1,  1,  2,  1,  1,  1,  2 },	/*  9 */
	{  1,  1,  1,  1,  1,  2,  1,  1,  1,  1,  1,  2 },	/* 10 */
	{  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  2 },	/* 11 */
	{  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1,  1 }	/* 12 */
    };
    int speed = ch->mult_att;
    int	delay;

    speed = MIN(MAX(speed, 1), PULSE_VIOLENCE) - 1;
    delay = pulse % PULSE_VIOLENCE;
    delay = delays[speed][delay];

    assert(delay > 0);
    
    if(ch->desc && delay < ch->desc->wait)
	delay = ch->desc->wait;
    
    return delay;
}


byte backstab_mult(int level)
{
    return MAX(2, MIN(12, level / 5));
}


int thaco(struct char_data *ch)
{
    int thaco = 35;

    if (HasClass(ch, CLASS_MAGIC_USER))
	thaco = MIN(thaco, 35 - ((2 * GET_LEVEL(ch, CLASS_MAGIC_USER)) / 9));
    if (HasClass(ch, CLASS_CLERIC))
	thaco = MIN(thaco, 35 - (GET_LEVEL(ch, CLASS_CLERIC) / 3));
    if (HasClass(ch, CLASS_WARRIOR))
	thaco = MIN(thaco, 35 - ((2 * GET_LEVEL(ch, CLASS_WARRIOR)) / 3));
    if (HasClass(ch, CLASS_THIEF))
	thaco = MIN(thaco, 35 - ((4 * GET_LEVEL(ch, CLASS_THIEF)) / 9));
    if (HasClass(ch, CLASS_PALADIN))
	thaco = MIN(thaco, 35 - (GET_LEVEL(ch, CLASS_PALADIN) / 2));
    if (HasClass(ch, CLASS_DRUID))
	thaco = MIN(thaco, 35 - (GET_LEVEL(ch, CLASS_DRUID) / 3));
    if (HasClass(ch, CLASS_PSI))
	thaco = MIN(thaco, 35 - ((2 * GET_LEVEL(ch, CLASS_PSI)) / 9));
    if (HasClass(ch, CLASS_RANGER))
	thaco = MIN(thaco, 35 - (GET_LEVEL(ch, CLASS_RANGER) / 2));
    if (HasClass(ch, CLASS_SHIFTER))
	thaco = MIN(thaco, 35 - (GET_LEVEL(ch, CLASS_SHIFTER) / 2));

    return MAX(0, thaco);
}


int StartFight(struct char_data* ch, struct char_data* opp, int verbose)
{
    if(opp == ch)
    {
	print_log("StartFight: %s hitting themselves",
		  GET_NAME(ch));
	return 0;
    }
    
    if(opp->attackers > 5 && (ch->fighting != opp->myIdent))
    {
	if(verbose)
	    send_to_char("You can't find room.\n\r", ch);
	return 0;
    }
    
    if(ch->attackers > 5 && (opp->fighting != ch->myIdent))
    {
	if(verbose)
	    send_to_char("You're way to busy with your own problems.\n\r", ch);
	return 0;
    }
    
    if(!ch->fighting)
	set_fighting(ch, opp);
    
    if(!opp->fighting)
	set_fighting(opp, ch);

    return 1;
}

/* start one char fighting another (yes, it is horrible, I know... )  */
void set_fighting(struct char_data *ch, struct char_data *vict)
{
    CombatEvent*	event;
    char buf[256];
    room_data*		rp;
    
    if(!ch || !vict)
	return;
   
    if(ch->in_room != vict->in_room)
	return;
    
    if (affected_by_spell(ch, SKILL_CHAMELEON)) {
      affect_from_char(ch, SKILL_CHAMELEON);
      send_to_char("You reveal yourself...\n\r", ch);
      act("$n reveals $mself...",TRUE,ch,0,0,TO_ROOM);
    }

    if (affected_by_spell(vict, SKILL_CHAMELEON)) {
      affect_from_char(vict, SKILL_CHAMELEON);
      send_to_char("You reveal yourself...\n\r", vict);
      act("$n reveals $mself...",TRUE,vict,0,0,TO_ROOM);
    }

    if (affected_by_spell(ch, SKILL_CAMOUFLAGE)) {
      affect_from_char(ch, SKILL_CAMOUFLAGE);
      send_to_char("You reveal yourself...\n\r", ch);
      act("$n reveals $mself...",TRUE,ch,0,0,TO_ROOM);
    }

    if (affected_by_spell(vict, SKILL_CAMOUFLAGE)) {
      affect_from_char(vict, SKILL_CAMOUFLAGE);
      send_to_char("You reveal yourself...\n\r", vict);
      act("$n reveals $mself...",TRUE,vict,0,0,TO_ROOM);
    }

    if (IS_AFFECTED(ch, AFF_HIDE)) {
      REMOVE_BIT(ch->affected_by, AFF_HIDE);
      send_to_char("You come out of hiding...\n\r", ch);
      act("$n comes out of hiding...",TRUE,ch,0,0,TO_ROOM);
    }

    if (IS_AFFECTED(vict, AFF_HIDE)) {
      REMOVE_BIT(vict->affected_by, AFF_HIDE);
      send_to_char("You come out of hiding...\n\r", vict);
      act("$n comes out of hiding...",TRUE,vict,0,0,TO_ROOM);
    }

    if (IS_AFFECTED(ch, AFF_SNEAK)) {
      REMOVE_BIT(ch->affected_by, AFF_SNEAK);
      send_to_char("You stop sneaking...\n\r", ch);
      act("$n stops sneaking...",TRUE,ch,0,0,TO_ROOM);
    }

    if (IS_AFFECTED(vict, AFF_SNEAK)) {
      REMOVE_BIT(vict->affected_by, AFF_SNEAK);
      send_to_char("You stop sneaking...\n\r", vict);
      act("$n stops sneaking...",TRUE,vict,0,0,TO_ROOM);
    }

    if(IS_SET(ch->mob_act, ACT_INTERRUPTIBLE))
    {
	send_to_char("Your concentration is broken.\n\r", ch);
	abort_craft(ch);
    }
	
    if (ch->fighting) {
	print_log("Fighting %s set to fighting another.",
		GET_NAME(ch));
	return;
    }
  
    if(vict->attackers > 5)
	return;
    vict->attackers++;
    
    if(IS_AFFECTED(ch,AFF_SLEEP))
	affect_from_char(ch,SPELL_SLEEP);
  
    if(GET_POS(ch) == POSITION_SLEEPING)
	GET_POS(ch) = POSITION_RESTING;
    
    ch->fighting = vict->myIdent;

    player_attack(ch, vict);
    
    if(!ch->timers[COMBAT_TIMER])
    {
	CREATE(event, CombatEvent, 1);
	event->ch = ch;
	ch->timers[COMBAT_TIMER] = (event_t*) event;

	sprintf(buf, "combat: %s", GET_NAME(ch));
	ch->timers[COMBAT_TIMER]->tag = str_dup(buf);
    }
    
    if(!ch->timers[COMBAT_TIMER]->list.list)
    {
	int wait = first_combat(ch);
	
	if(ch->desc)
	    ch->desc->wait = wait;

	event_queue_pulse(ch->timers[COMBAT_TIMER],
			  next_pulse(wait),
			  (event_func) combat_func,
			  NULL);
    }

    update_regens(ch, updateAll);
}

int combat_func(CombatEvent* event, long now)
{
    struct char_data*	attacker = event->ch;
    struct char_data*	victim;
    
    BEGIN_ACTOR(attacker)
    {
	struct room_data*	rp = real_roomp(attacker->in_room);

	if(!rp)
	{
	    print_log("combat_func: %s fighting in NULL room.",
		      GET_IDENT(attacker));
	    stop_fighting(attacker);
	}
	else if(rp->room_flags & PEACEFUL)
	{
	    print_log("combat_func: %s fighting in PEACEFUL room.",
		      GET_IDENT(attacker));
	    stop_fighting(attacker);
	}
	else if(attacker->binded_by)
	    deal_bound(attacker);
	else if(!AWAKE(attacker) || IS_AFFECTED(attacker, AFF_PARALYSIS))
	    stop_fighting(attacker);
	else if(attacker->binding)
	    deal_binding(attacker);
	else if((victim = FindChar(attacker->fighting)))
	{
	    if(!IS_PC(attacker))
		DevelopHatred(attacker, victim);

	    if(attacker->in_room != victim->in_room)
	    {
		print_log("%s: found fighting absent opponent %s",
			  GET_IDENT(attacker),
			  GET_IDENT(victim));
		stop_fighting(attacker);
	    }
	    else if(GET_POS(attacker) < POSITION_STANDING)
	    {
		StandUp(attacker);
	    }
	    else if(!OccurToMob(attacker, victim, occurCombat, 0, NULL))
	    {
		int			skill = 0;
		struct obj_data*	weapon = 0;

		hit(attacker, victim, TYPE_MELEE);

		if((victim = FindChar(attacker->fighting)) &&
		   (weapon = attacker->equipment[WEAR_OFFHAND]) &&
		   (weapon->type_flag == ITEM_WEAPON) &&
		   can_do(attacker, SKILL_DUAL_WIELD, TRUE) &&
		   (skill = attacker->skills[SKILL_DUAL_WIELD].learned))
		{
		    if(number(0, MAX_STAT) < (GET_DEX(attacker) * skill / 100))
		    {
			hit(attacker, victim, SKILL_DUAL_WIELD);
		    }
		    else
		    {
			LearnFromMistake(attacker, SKILL_DUAL_WIELD, 0);
		    }
		}
	    }
	}
	else if((victim = FindAHatee(attacker)) && victim->attackers < 6)
	    hit(attacker, victim, TYPE_MELEE);
	else if((victim = FindAnAttacker(attacker)) && victim->attackers < 6)
	    hit(attacker, victim, TYPE_MELEE);
	else			/* nobody left to fight */
	    stop_fighting(attacker);
    }
    ACTOR_FAILED		/* attacker died, clear it out */
    {
	attacker = 0;
    }
    END_ACTOR;
    
    /* if we're still alive and kicking, schedule us to come back soon */
    if(attacker && (event = (CombatEvent*) attacker->timers[COMBAT_TIMER]))
    {
	int		  next = next_combat(attacker);

	if(attacker->desc)
	    attacker->desc->wait = next;

	if(!event->event.list.list)
	{
	    event_queue_pulse((event_t*) event,
			      next_pulse(next),
			      (event_func) combat_func,
			      NULL);
	}
    }
    
    return 1;
}

void deal_binding(struct char_data* attacker)
{
    struct char_data*	victim = attacker->binding;
    
    if(attacker->in_room != victim->in_room ||
       attacker->fighting != attacker->binding->myIdent ||
       victim->binded_by != attacker)
    {
	victim->binded_by = 0;
	attacker->binding = 0;
    }
}

void deal_bound(struct char_data* attacker)
{
    struct char_data*	victim = attacker->binded_by;
    
    if(attacker->in_room != victim->in_room ||
       attacker->fighting != attacker->binded_by->myIdent ||
       victim->binding != attacker)
    {
	victim->binding = 0;
	attacker->binded_by = 0;
    }
    else if(IS_AFFECTED(attacker, AFF_PARALYSIS) || !AWAKE(attacker))
    {
    }
    else if (NewSkillSave(victim,attacker,
			  SKILL_BIND,0,IMM_HOLD))
    {
	act("You are thrown to the ground as $N struggles free!",
	    FALSE,victim,0,attacker,TO_CHAR);
	act("$n is thrown to the ground as you struggle free!",
	    FALSE,victim,0,attacker,TO_VICT);
	act("$n is thrown to the ground as $N struggles free!",
	    TRUE,victim,0,attacker,TO_ROOM);
	GET_POS(victim) = POSITION_SITTING;
	victim->binding=0;
	attacker->binded_by=0;
    }
    else
    {
	act("$N thrashes violently to free $Mself from you...",
	    FALSE,victim,0,attacker,TO_CHAR);
	act("You thrash violently to free yourself from $n...",
	    FALSE,victim,0,attacker,TO_VICT);
	act("$N thrashes violently to free $Mself from $n...",
	    TRUE,victim,0,attacker,TO_ROOM);
	damage(attacker, victim,
	       dice(3, GET_MAX_LEVEL(attacker)), TYPE_MELEE, NULL);
    }
}

/* stop_opponents - stop anybody that's fighting this character */
void stop_opponents(struct char_data* ch, int was_room)
{
    struct room_data* rp;
    struct char_data* pers;

    if(!(rp = real_roomp(was_room)))
	return;

    for(pers = rp->people ; pers ; pers = pers->next_in_room)
    {
	if(pers->fighting == ch->myIdent)
	    stop_fighting(pers);
    }
}

/* remove a char from the list of fighting chars */
void stop_fighting(struct char_data *ch)
{
    struct char_data*	victim;
    
    if(IS_AFFECTED(ch, AFF_BERSERK))
    {
	REMOVE_BIT(ch->affected_by, AFF_BERSERK);
	if(GET_POS(ch) > POSITION_INCAP)
	{
	  send_to_char("You come to your senses.\n\r", ch);
	  if(ch->in_room > 0)
	    act("$n comes to $s senses.", FALSE, ch, 0, 0, TO_ROOM);
	}
    }

    if((victim = FindChar(ch->fighting)))
    {
	if (--victim->attackers < 0)
	{
	    log("too few people attacking");
	    victim->attackers = 0;
	}
    }
    ch->fighting = 0;
    
    if((victim = ch->binding))
    {
	victim->binded_by=0;
	ch->binding=0;
    }

    if((victim = ch->binded_by))
    {
	victim->binding=0;
	ch->binded_by=0;
    }

    event_cancel(ch->timers[COMBAT_TIMER], 1);
    ch->timers[COMBAT_TIMER] = 0;

    if(ch->desc)
	ch->desc->wait = 0;
    
    if(GET_POS(ch) == POSITION_SITTING)
	GET_POS(ch) = POSITION_STANDING;
    if(GET_POS(ch) == POSITION_STUNNED)
	GET_POS(ch) = POSITION_STANDING;
    
    update_pos(ch);

    if(GET_POS(ch) != POSITION_DEAD)
	REMOVE_BIT(ch->mob_act, ACT_PATTACK);
    
    update_regens(ch, updateAll);
}



#define MAX_NPC_CORPSE_TIME 5
#define MAX_PC_CORPSE_TIME 15

int corpse_timer(object_event* event, long now)
{
    struct obj_data* j = event->object;

    if(--j->timer <= 0)
    {
	if (j->carried_by)
	    act("$p dissolves.", 
		FALSE, j->carried_by, j, 0, TO_CHAR);
	else if ((j->in_room != NOWHERE) && 
		 (real_roomp(j->in_room)->people))
	{
	    act("$p dissolves.",
		TRUE, real_roomp(j->in_room)->people, j, 0, TO_ROOM);
	    act("$p dissolves.",
		TRUE, real_roomp(j->in_room)->people, j, 0, TO_CHAR);
	}
	j->corpse_timer = 0;
	event_free((event_t*) event);
	ObjFromCorpse(j);
	return 1;
    }
    else
    {
	event_queue_pulse((event_t*) event,
			  next_pulse(PULSE_PER_MUD_HOUR),
			  (event_func) corpse_timer,
			  NULL);

	return 1;
    }
}

void make_corpse(struct char_data *ch)
{
    struct obj_data *corpse, *o;
    struct obj_data *money, *misc;
    object_event* event;
    char buf[MAX_INPUT_LENGTH];
    int i, ADeadBody=FALSE;
  
    corpse = new obj_data;
  
    corpse->item_number = NOWHERE;
    corpse->in_room = NOWHERE;
  
    if (!IS_NPC(ch) || (!IsUndead(ch) && !IsOoze(ch))) {
	ss_free(corpse->name);
	ss_free(corpse->description);
	ss_free(corpse->short_description);
      
	sprintf(buf, "corpse %s",GET_REAL_NAME(ch));
	corpse->name = ss_make(buf);
    
	sprintf(buf, "The corpse of %s is lying here.", GET_NAME(ch));
	corpse->description = ss_make(buf);
    
	sprintf(buf, "the corpse of %s", GET_NAME(ch));
	corpse->short_description = ss_make(buf);
    
	ADeadBody = TRUE;

	corpse->char_name = ss_share(ch->name);
    } else if (IsUndead(ch)) {
	ss_free(corpse->name);
	ss_free(corpse->description);
	ss_free(corpse->short_description);
      
	corpse->name = ss_make("dust pile");
	corpse->description = ss_make("A pile of dust is here.");
	corpse->short_description = ss_make("a pile of dust");	   
    } else if (IsOoze(ch)) {
	ss_free(corpse->name);
	ss_free(corpse->description);
	ss_free(corpse->short_description);
      
	corpse->name = ss_make("slime slimey ooze");
	corpse->description = ss_make("A strange slimey ooze covers the ground.");
	corpse->short_description = ss_make("a pile of goopy ooze");
    }
  
    if(GET_GOLD(ch)>0) {
	money = create_money(GET_GOLD(ch));
	GET_GOLD(ch)=0;
	obj_to_obj(money,corpse);
    }
  
    if(IsFeathered(ch)) {
	misc = make_object(OBJ_FEATHERS, VIRTUAL);
	obj_to_obj(misc, corpse);
    }

    corpse->type_flag = ITEM_CONTAINER;
    corpse->wear_flags = ITEM_TAKE;
    corpse->value[0] = 0;	/* You can't store stuff in a corpse */
    corpse->value[3] = 1;	/* corpse identifyer */
    corpse->weight = ADeadBody ? GET_WEIGHT(ch) : 1;
    corpse->cost_per_day = -1;
    if (IS_NPC(ch))
	corpse->timer = MAX_NPC_CORPSE_TIME;
    else
	corpse->timer = MAX_PC_CORPSE_TIME;
  
    for (i=0; i<MAX_WEAR; i++)
	if (ch->equipment[i])
	    obj_to_obj(unequip_char(ch, i), corpse);

    while((o = ch->carrying) != 0)
    {
	obj_from_char(o);
	obj_to_obj(o, corpse);
    }
  
    corpse->char_vnum = MobVnum(ch);
    corpse->carried_by = 0;
    corpse->equipped_by = 0;
  
    obj_to_world(corpse);
    
    obj_to_room(corpse, ch->in_room);

    CREATE(event, object_event, 1);
    event->object = corpse;

    sprintf(buf, "corpse %s", OBJ_NAME(corpse));
    corpse->corpse_timer = event_queue_pulse((event_t*) event,
					     next_pulse(PULSE_PER_MUD_HOUR),
					     (event_func) corpse_timer,
					     buf);
}


/* When ch kills victim */
void change_alignment(struct char_data *ch, struct char_data *victim)
{
    int  align;

    if(!IS_PC(ch) || !GET_MAX_LEVEL(ch)) return;
   
    align = (GET_ALIGNMENT(victim) * GET_MAX_LEVEL(victim) /
	     GET_MAX_LEVEL(ch) / 100);

    if((IS_EVIL(ch) && IS_GOOD(victim)) ||
       (IS_GOOD(ch) && IS_EVIL(victim)))
	align /= 2;

    if(IS_GOOD(victim) && HasClass(ch, CLASS_PALADIN))
	align = align * 3 / 2;
 
    GET_ALIGNMENT(ch) -= align;
    if(GET_ALIGNMENT(ch) < -1000)
	GET_ALIGNMENT(ch) = -1000;
    else if(GET_ALIGNMENT(ch) > 1000)
	GET_ALIGNMENT(ch) = 1000;
}


void death_cry(struct char_data *ch)
{
  int door, was_in;
  char brett1[MAX_STRING_LENGTH];
  char brett2[MAX_STRING_LENGTH];
  struct obj_data *o;
  struct room_data* rp;
  
  if (ch->in_room == -1)
    return;
  switch (number(0, 13)) {
    case 0:
     act("$n falls to the ground, splattering blood on your armor.", FALSE, ch,0,0,TO_ROOM);
     break;
    case 1:
     act("You freezes as $n wails a death cry.", FALSE, ch,0,0,TO_ROOM);
     break;
    case 2:
     act("Your blood becomes cold as $n dies.", FALSE, ch,0,0,TO_ROOM);
     break;
    case 3:
     act("Your heart races as you see $n fall to the ground... dead.", FALSE, ch,0,0,TO_ROOM);
     break;
    case 4:
     act("Blood spurts out of $n's chest as they hit the ground... dead.", FALSE, ch,0,0,TO_ROOM);
     break;
    case 5:
     act("$n's head is severed and falls to the ground with a clunk.  $n is dead.",FALSE,ch,0,0,TO_ROOM);
     /* make a head! */
     if(!(o=make_object(OBJ_HEAD,VIRTUAL)))
	 break;
     sprintf(brett1,"the bloody head of %s",GET_NAME(ch));
     ss_free(o->short_description);
     o->short_description = ss_make(brett1);
     ss_free(o->action_description);
     o->action_description = ss_make(brett1);
     ss_free(o->description);
     sprintf(brett2,"%s is lying on the ground.",brett1);
     o->description = ss_make(brett2);
     o->value[3]=1; /* triggers it to decompose-be a corpse */
     o->timer=15;
     obj_to_room(o,ch->in_room);
     break;
    case 6:
     act("Death carries $n to the afterlife!",FALSE,ch,0,0,TO_ROOM);
     break;
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
     act("Your blood freezes as you hear $n's death cry.",FALSE,ch,0,0,TO_ROOM);
     break;
  }
  was_in = ch->in_room;
  rp = real_roomp(was_in);
  
  for (door = 0; door <= 5; door++) {
    if (CAN_GO(rp, door))	{
      ch->in_room = rp->dir_option[door]->to_room;
      switch (number(0, 13)) {
        case 0:
         act("Blood splatters into the room.", FALSE, ch,0,0,TO_ROOM);
         break;
        case 1:
         act("Death cackles with glee... nearby!!", FALSE, ch,0,0,TO_ROOM);
         break;
        case 2:
         act("What was that...a death scream?", FALSE, ch,0,0,TO_ROOM);
         break;
        case 3:
         act("Death claims another victim...", FALSE, ch,0,0,TO_ROOM);
         break;
        case 4:
         act("Nearby...a body falls to the ground!", FALSE, ch,0,0,TO_ROOM);
         break;
        case 5:
         act("You hear a loud thud, nearby!",FALSE,ch,0,0,TO_ROOM);
         break;
        case 6:
         act("You hear a fierce struggle, nearby.",FALSE,ch,0,0,TO_ROOM);
         break;
        case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
         act("Your blood freezes as someone dies!",FALSE,ch,0,0,TO_ROOM);
         break;
      }
      ch->in_room = was_in;
    }
  }
}



void raw_kill(struct char_data *ch)
{
    if (ch->fighting)
	stop_fighting(ch);
  
    death_cry(ch);

    if(IS_PC(ch))
    {
	struct char_data*	pud;
    
	EACH_CHARACTER(iter, pud)
	{
	    RemHated(pud, ch);
	    RemFeared(pud, ch);
	}
	END_AITER(iter);
    }
    
    /*
      remove the problem with poison, and other spells
      */
    affect_remove_all(ch);

    if(CHAOS==1)
    {
	GET_HIT(ch) = GET_MAX_HIT(ch);
	GET_MANA(ch) = GET_MAX_MANA(ch);
	GET_MOVE(ch) = GET_MAX_MOVE(ch);
    }
    else
	GET_HIT(ch) = 1;
    update_pos(ch);
    update_regens(ch, updateAll);
    
    /*
      give them some food and water so they don't whine.
      */
    if (GET_COND(ch,THIRST) != -1)
	GET_COND(ch,THIRST) = 1;
    if (GET_COND(ch,FULL) != -1)
	GET_COND(ch,FULL) = 1;
 
    /*
     *   return them from polymorph
     */
  
    make_corpse(ch);

    StuffToRoom(ch, ch->in_room);
    SaveChar(NULL, ch, AUTO_RENT, TRUE);

    if(IS_PC(ch))
    {
	char_from_room(ch);
	char_to_room(ch, ROOM_PORTAL);
	act("$n appears in a puff of greasy smoke.", TRUE, ch, 0, 0, TO_ROOM);
	send_to_char("Your soul is wrenched away as reality shifts.\n\r", ch);
	REMOVE_BIT(ch->mob_act, ACT_PATTACK);
    }
    else
	extract_char(ch);
}

void die(struct char_data *ch)
{
    struct char_data *pers;
    int i, clss, lev;

    act("$n is dead! R.I.P.", TRUE, ch, 0, 0, TO_ROOM);
    act("You are dead!  Sorry...", FALSE, ch, 0, 0, TO_CHAR);

    if((pers = pop_character(ch)) != 0)
    {
	if (IS_SET(ch->mob_act, ACT_POLYSELF))
	{
	    char_from_room(pers);
	    char_to_room(pers, ch->in_room);
	    SwitchStuff(ch, pers);
	    extract_char(ch);
	    ch = pers;
	}
    }
    
    for(i = 0, clss = -1, lev = 0 ; i <= MAX_LEVEL_IND ; ++i)
    {
	if(GET_LEVEL(ch, i) > lev)
	{
	    clss = i;
	    lev = GET_LEVEL(ch, i);
	}
    }

    if(IS_PC(ch) && (lev > 1) && !IS_IMMORTAL(ch))
    {
	/* store away info for a res */
	ch->res_info.valid = 1;
	ch->res_info.clss = clss;
	ch->res_info.level = lev;
	ch->res_info.exp = GET_EXP(ch);
	
	/* lose a level */
	GET_LEVEL(ch, clss) = lev - 1;
	GET_MAX_LEVEL(ch) = GetMaxLevel(ch);
	
	/* if we could gain before, set exp to 1 shy of gaining, otherwise 0 */
	if(GET_EXP(ch) > EXP_TO_LEVEL(ch, lev))
	    GET_EXP(ch) = EXP_TO_LEVEL(ch, lev) - 1;
	else
	    GET_EXP(ch) = 0;

	/* reset title */
	add_char_to_hero_list(ch);

	update_speed(ch);
    }
    
    raw_kill(ch);
}

void group_gain(struct char_data *ch, struct char_data *victim)
{
    int no_members;
    double share;
    struct char_data *k;
    struct follow_type *f;
  
    if (!(k=ch->master))
	k = ch;
  
    /* can't get exp for killing players */
    if (IS_AFFECTED(k, AFF_GROUP) &&
	(k->in_room == ch->in_room))
	no_members = GET_MAX_LEVEL(k) * GET_MAX_LEVEL(k);
    else
	no_members = 0;
  
    for (f=k->followers; f; f=f->next)
	if (IS_AFFECTED(f->follower, AFF_GROUP) &&
	    (f->follower->in_room == ch->in_room))
	    no_members += GET_MAX_LEVEL(f->follower) * 
		GET_MAX_LEVEL(f->follower);
  
    if (no_members >= 1)
	share = (double) GET_EXP(victim) / (double) no_members / 2.;
    else
	share = 0.;
  
    if (IS_AFFECTED(k, AFF_GROUP) && (k->in_room == ch->in_room))
    {
	gain_exp(k, (int)
		 ((double) (GET_MAX_LEVEL(k) * GET_MAX_LEVEL(k)) * share),
		 FALSE);
	
	change_alignment(k, victim);
    }
  
    for (f=k->followers; f; f=f->next) 
    {
	if (IS_AFFECTED(f->follower, AFF_GROUP) &&
	    (f->follower->in_room == ch->in_room)) 
	{
	    gain_exp(f->follower, (int)
		     ((double) (GET_MAX_LEVEL(f->follower) *
			       GET_MAX_LEVEL(f->follower)) * share),
		     FALSE);
	    change_alignment(f->follower, victim);
	}
    }
}

char *replace_string(char *str, char *weapon, char *weapon_s)
{
  static char buf[256];
  char *cp;
  
  cp = buf;
  
  for (; *str; str++) {
    if (*str == '#') {
      switch(*(++str)) {
      case 'W' : 
	for (; *weapon; *(cp++) = *(weapon++));
	break;
      case 'w' : 
	for (; *weapon_s; *(cp++) = *(weapon_s++));
	break;
	default :
	  *(cp++) = '#';
	break;
      }
    } else {
      *(cp++) = *str;
    }
    
    *cp = 0;
  } /* For */
  
  return(buf);
}



void dam_message(int dam, struct char_data *ch, struct char_data *victim,
                 int w_type)
{
    struct obj_data *wield;
    char *buf;
    int factor;

    static struct dam_weapon_type {
	int max_dam;		/* max damage for which to use this message */
	char *to_room;
	char *to_char;
	char *to_victim;
    } dam_weapons[] = {

	{
	    1,
	    "$n bruises $N with $s #w.",
	    "You bruise $N as you #w $M.",
	    "$n bruises you as $e #W you." },
       
	{
	    2,
	    "$N flinches as $n #W $M.",
	    "$N flinches as you #w $M.",
	    "You flinch as $n #W you."},
       
	{
	    4,
	    "$n #W $N.",
	    "You #w $N.",
	    "$n #W you."}, 
       
	{
	    8,
	    "$n #W $N hard.",
	    "You #w $N hard.",
	    "$n #W you hard."},
       
	{
	    16,
	    "$n #W $N extremely well.",
	    "You #w $N extremely well.",
	    "$n #W you extremely well."},
       
	{
	    32,
	    "$n massacres $N with $s #w.",
	    "You massacre $N with your #w.",
	    "$n massacres you with $s #w."},
       
	{
	    64,
	    "$n pulverizes $N with an amazing #w.",
	    "You pulverize $N with your amazing #w.",
	    "$n pulverizes you with an amazing #w."},
       
	{
	    72,
	    "$n annhilates $N with an astounding #w.",
	    "You annhilate $N with your astounding #w.",
	    "$n annhilates you with an astounding #w."},
       
	{
	    80,
	    "$n obliterates $N.",
	    "You obliterate $N.",
	    "$n obliterates you!"},
       
	{
	    88,
	    "$N staggers under $n's powerful #w!",
	    "You stagger $N with your powerful #w!",
	    "You stagger from $n's powerful #w!"},
       
	{
	    96,
	    "$n brutally mauls $N!",
	    "You brutally maul $N!",
	    "$n brutally mauls you!"},
       
	{
	    100,
	    "$n destroys $N with $s #w!",
	    "You destroy $N with your #w!",
	    "$n #W you and you cry out from the pain!"},

        {
            101,
            "$n #W through $N's head in a horrific spray of blood!!",
            "You #w through $N's head in a horrific spray of blood!!",
            "The last thing you see is $n deliver a horrific #w to your head.."}

    };
    struct dam_weapon_type misses[] = 
    {
	{
	    0,
	    "$n misses $N.",
	    "You miss $N.",
	    "$n misses you."	},

	{
	    0,
	    "$n swings in the direction of $N.",
	    "You swing at $N.",
	    "$n swings at you."	},

        {
            0,
            "$n aims for $N but misses!",
            "You aim for $N but miss!",
            "$n aims for you but misses!."   },

        {
            0,
            "$n tries to #w $N, but just misses.",
            "You try to #w $N, but just miss $M.",
            "You feel a slight breeze as $n barely misses you."    }

    };	
    struct dam_weapon_type *ptr;

    w_type -= TYPE_HIT;		/* Change to base of table with text */
    wield = ch->equipment[WEAR_ONHAND];

    if(dam == 0)
	ptr = &misses[number(0, (sizeof(misses) / sizeof(*misses)) - 1)];
    else
    {  
      if (GET_HIT(victim) <= -9)
         factor = 101;
      else if (GET_HIT(victim) <= 0)
         factor = 100;
      else
         factor = MIN(100, dam * 100/GET_HIT(victim));
      ptr=dam_weapons;
      while (factor > ptr->max_dam)
        ptr++;
    }

    buf = replace_string(ptr->to_room,
			 attack_hit_text[w_type].plural,
			 attack_hit_text[w_type].singular);
    act(buf, FALSE, ch, wield, victim, TO_NOTVICT);
    buf = replace_string(ptr->to_char,
			 attack_hit_text[w_type].plural,
			 attack_hit_text[w_type].singular);
    act(buf, FALSE, ch, wield, victim, TO_CHAR);
    buf = replace_string(ptr->to_victim,
			 attack_hit_text[w_type].plural,
			 attack_hit_text[w_type].singular);
    act(buf, FALSE, ch, wield, victim, TO_VICT);
}

int DamCheckDeny(struct char_data *ch, struct char_data *victim, int type)
{
  struct room_data *rp;

#if 0
  if(GET_POS(victim) <= POSITION_DEAD)
  {
      print_log("DamCheckDeny called for dead victim: %s",
	    GET_NAME(victim));
    return(TRUE);
  }
#endif
  
  rp = real_roomp(ch->in_room);
  if (rp &&
      (rp->room_flags&PEACEFUL) && 
      type != SPELL_POISON &&
      type != TYPE_SUFFERING)
  {
    print_log("damage(%d) to %s from %s called in PEACEFUL room", 
	      type, GET_REAL_NAME(victim), GET_REAL_NAME(ch));
    return(TRUE); /* true, they are denied from fighting */
  }
  return(FALSE);

}

int DamDetailsOk( struct char_data *ch, struct char_data *v, int dam, int type)
{

  if (dam < 0)
      return(FALSE);

  if (type != TYPE_RANGEWEAPON && ch->in_room != v->in_room)
      return(FALSE);

  if (type != TYPE_SUFFERING && ch == v)
      return(FALSE);

  if (MOUNTED(ch)) {
    if (MOUNTED(ch) == v) {
      FallOffMount(ch, v);
      Dismount(ch, MOUNTED(ch), POSITION_SITTING);
    }
  }

  return(TRUE);

}


int SetCharFighting(struct char_data *ch, struct char_data *v)
{
    player_attack(ch, v);
    
    if (GET_POS(ch) > POSITION_STUNNED) 
    {	
	if (!(ch->fighting)) 
	    set_fighting(ch, v);
	else
	    return(FALSE);
    }
    return(TRUE);

}


int SetVictFighting(struct char_data *ch, struct char_data *v)
{
    player_attack(ch, v);

    if (v == ch || 
	GET_POS(v) <= POSITION_STUNNED || 
	v->fighting ||
	ch->attackers >= 6 ||
	ch->in_room != v->in_room)
	return FALSE;
    
    set_fighting(v, ch);

    return(TRUE);
}

int DamageTrivia(struct char_data *ch, struct char_data *v,
		 int dam, int type, struct obj_data* wpn)
{
    int exp, lvls;

    if (v->master == ch)
	stop_follower(v, NULL, 0);

    if (IS_AFFECTED(ch, AFF_MEDITATE)) {
	bit_affect_from_char(ch, AFF_MEDITATE);
	REMOVE_BIT(ch->affected_by, AFF_MEDITATE);
    }  

    if (IS_AFFECTED(ch, AFF_INVISIBLE))
	appear(ch);

    if (IS_AFFECTED(ch, AFF_SNEAK)) 
	affect_from_char(ch, SKILL_SNEAK);

    if (v->parry < pulse &&
	v->equipment[WEAR_OFFHAND] && 
	((ITEM_TYPE(v->equipment[WEAR_OFFHAND]) == ITEM_ARMOR) ||
	 (ITEM_TYPE(v->equipment[WEAR_OFFHAND]) == ITEM_WEAPON)) &&
	v->skills && v->skills[SKILL_PARRY].learned > 0)
    {
	int		mod;
	
	mod = dex_app[GET_DEX(v)].reaction - dex_app[GET_DEX(ch)].reaction;
	
	if(!NewSkillSave(v, ch, SKILL_PARRY, mod, 0))
	{
	    send_to_char("You parry the attack.\n\r", v);
	    dam = 0;
	}
	else if(number(1, 6) == 1)
	    LearnFromMistake(v, SKILL_PARRY, 0);

	v->parry = pulse + ParryLag;
    }
   
    if (IS_AFFECTED(v, AFF_SANCTUARY))
	dam = MAX((int)(dam/2), 0); /* sanc = 1/2 damage */

    if(IsWeaponTooHeavy(ch, wpn))
	dam = MAX((int)(dam * 2 / 3), 0); 

    if (GET_MOVE(ch)<(GET_MAX_MOVE(ch)*15/100)) {
	dam = dam * 2 / 3;	/* low mv = 2/3's normal damage */
	if(number(1,2)==2)
	    send_to_char("You're exhausted! You don't hit as hard.\n\r", ch);
    }
    if ((GET_HIT(ch)<(GET_MAX_HIT(ch)*15/100)) && (GET_HIT(ch)<100)){
	dam = dam * 3 / 2;	/* low HPs = 3/2's damage */
	if(number(1,2)==2)
	    send_to_char("You feel a rush of adrenaline as you realize you might die!\n\r", ch);
    }

    if(IS_PC(v) &&
       ((!v->desc) && !IS_IMMORTAL(v))) {
	act("$n is rescued by divine forces.", FALSE, v, 0, 0, TO_ROOM);
	v->was_in_room = v->in_room;
	if (v->in_room != NOWHERE)
	    char_from_room(v);
	char_to_room(v, ROOM_COMBAT_STORAGE);
	if (IS_NPC(v)) {
	    do_return(v, "", 0);
	}
	exp = GET_MAX_LEVEL(v)*30000;
	if(GET_MAX_LEVEL(v)<6) exp =1000;
	if((lvls = HowManyClasses(v)) != 0)
	    exp /= lvls;
	GET_EXP(v)-=exp;
	if(GET_EXP(v)<0) GET_EXP(v)=0;
	return(0);
    }

    dam = PreProcDam(v,type,dam);
  
    dam = WeaponCheck(ch, v, type, dam, wpn);

    DamageStuff(v, type, dam);
  
    dam=MAX(dam,0);
  
    if (MOUNTED(v)) {
	if (!RideCheck(v, -(dam/2))) {
	    FallOffMount(v, MOUNTED(v));
	    WAIT_STATE(v, PULSE_VIOLENCE*2);
	    Dismount(v, MOUNTED(v), POSITION_SITTING);
	}
    } else if (RIDDEN(v)) {
	if (!RideCheck(RIDDEN(v), -dam)) {
	    FallOffMount(RIDDEN(v), v);
	    WAIT_STATE(RIDDEN(v), PULSE_VIOLENCE*2);
	    Dismount(RIDDEN(v), v, POSITION_SITTING);
	}
    }

    return(dam);
}


int DoDamage(struct char_data *ch, struct char_data *v, int dam, int type)
{
    double	exp;
    
    if((number(1, 20) == 20) && dam > 0)
	dam *= 2;

    if(ch && IS_PC(ch) && GET_MAX_HIT(v) && !IS_PC(v))
	gain_exp(ch, GET_EXP(v) * dam / 2 / GET_MAX_HIT(v), TRUE);

    use_hp(v, dam);
    update_pos(v); 

    if(GET_POS(v) == POSITION_DEAD)
    {
	ring_log(0, "%s: killed by %s (attype = %d)\n",
		GET_NAME(v), GET_NAME(ch), type);
    }
  
    FireShieldCheck(v, ch, type, dam);
  
    return FALSE;
}

void FireShieldCheck(struct char_data* ch, struct char_data* v,
		     int type, int dam)
{
    switch(type)
    {
    case TYPE_RANGEWEAPON:
    case TYPE_SUFFERING:
	return;

    default:
	if(type < TYPE_HIT)
	    return;

    case SKILL_BACKSTAB:
    case SKILL_BASH:
    case SKILL_THROW:
    case SKILL_STUN:
    case SKILL_CONSTRICT:
    case SKILL_BIND:
    case SKILL_CONTRACT:
    case SKILL_DUAL_WIELD:
    case SKILL_TRIP:
    case SKILL_KICK:
    case SKILL_THRUST:
	break;
    }
  
    if(!IS_AFFECTED(ch, AFF_FIRESHIELD) || !dam)
	return;

    dam = SkipImmortals(v, dam);
    
    dam = PreProcDam(v, SPELL_FIRESHIELD, dam);

    if(!dam)
    {
	act("You laugh as $n's shield of fire engulfs you!",
	    FALSE, ch, 0, v, TO_VICT);
	act("$N laughs as $n's fireshield envelops $M.",
	    FALSE, ch, 0, v, TO_NOTVICT);
	act("Your shield of fire activates and $N laughs.",
	    FALSE, ch, 0, v, TO_CHAR);
	return;
    }
    else
    {
	act("$n's shield of fire engulfs you!",
	    FALSE, ch, 0, v, TO_VICT);
	act("$n's fireshield envelops $N.",
	    FALSE, ch, 0, v, TO_NOTVICT);
	act("Your shield of fire activates.",
	    FALSE, ch, 0, v, TO_CHAR);
    }
    
    DamageStuff(v, SPELL_FIRESHIELD, dam);

    use_hp(v, dam);
    update_pos(v);
    if(GET_POS(v) == POSITION_DEAD)
    {
	ring_log(0, "%s: killed by fireshield on %s\n",
		 GET_NAME(v), GET_NAME(ch));
    }
}


void DamageMessages( struct char_data *ch, struct char_data *v, int dam,
		    int attacktype)
{
    int nr, max_hit, i, j;
    struct message_type *messages;

    if(attacktype == 0)
	attacktype = TYPE_HIT;
    
    if ((attacktype >= TYPE_HIT) && (attacktype <= TYPE_RANGEWEAPON)) 
    {
	dam_message(dam, ch, v, attacktype);
	if (ch->equipment[WEAR_ONHAND])
	    BrittleCheck(ch, dam);
    }
    else
    {				/* spell attack */
	for(i = 0; i < MAX_MESSAGES; i++)
	    if (fight_messages[i].a_type == attacktype)
		break;
      
	if(i < MAX_MESSAGES)
	{
	    nr=dice(1,fight_messages[i].number_of_attacks);

	    for(j=1,messages=fight_messages[i].msg;(j<nr)&&(messages);j++)
		messages=messages->next;
	
	    if (!IS_NPC(v) && IS_IMMORTAL(v)) {
		if(v != ch)
		    act(messages->god_msg.attacker_msg, 
			FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_CHAR);
		act(messages->god_msg.victim_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_VICT);
		act(messages->god_msg.room_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_NOTVICT);
	    } else if (dam == 0) {
		if(v != ch)
		    act(messages->miss_msg.attacker_msg, 
			FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_CHAR);
		act(messages->miss_msg.victim_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_VICT);
		act(messages->miss_msg.room_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_NOTVICT);
	    } else if (GET_POS(v) == POSITION_DEAD) {
		if(v != ch)
		    act(messages->die_msg.attacker_msg, 
			FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_CHAR);
		act(messages->die_msg.victim_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_VICT);
		act(messages->die_msg.room_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_NOTVICT);
	    } else {
		if(v != ch)
		    act(messages->hit_msg.attacker_msg, 
			FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_CHAR);
		act(messages->hit_msg.victim_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_VICT);
		act(messages->hit_msg.room_msg, 
		    FALSE, ch, ch->equipment[WEAR_ONHAND], v, TO_NOTVICT);
	    }
	}
    }
    
    switch (GET_POS(v)) {
    case POSITION_MORTALLYW:
	act("$n is mortally wounded.", 
	    TRUE, v, 0, 0, TO_ROOM);
	act("You are mortally wounded.", 
	    FALSE, v, 0, 0, TO_CHAR);
	break;
    case POSITION_INCAP:
	act("$n is incapacitated.", 
	    TRUE, v, 0, 0, TO_ROOM);
	act("You are incapacitated.", 
	    FALSE, v, 0, 0, TO_CHAR);
	break;
    case POSITION_STUNNED:
	act("$n is stunned.", 
	    TRUE, v, 0, 0, TO_ROOM);
	act("You're stunned.", 
	    FALSE, v, 0, 0, TO_CHAR);
	break;
    case POSITION_DEAD:
	break;
    
    default:			/* >= POSITION SLEEPING */
    
	max_hit=hit_limit(v);
    
	if (dam > (max_hit/5)) {
	    act("That Really HURT!",FALSE, v, 0, 0, TO_CHAR);  
	}
	if (GET_HIT(v) < GET_FLEE(v) && GET_HIT(v) > 0) {
	    if(number(1,2)==2)
		act("You wish that your wounds would stop BLEEDING so much!",
		    FALSE,v,0,0,TO_CHAR);
      
	    if(IS_SET(v->mob_act, ACT_WIMPY) ||
	       (IS_SET(v->flags, PLR_WIMPY) &&
		!IS_AFFECTED(v, AFF_BERSERK)))
		do_flee(v, "", 0);
	}
	if (MOUNTED(v)) {
	    /* chance they fall off */
	    RideCheck(v, -dam/2);
	}
	if (RIDDEN(v)) {
	    /* chance the rider falls off */
	    RideCheck(RIDDEN(v), -dam);
	}
	break;
    }
}

int LifeSavers(struct char_data* ch)
{
    struct room_data* rp = real_roomp(ch->in_room);

    if (IS_AFFECTED(ch, AFF_LIFE_PROT)) 
    {
	BreakLifeSaverObj(ch);
    }
    else if(rp && IS_SET(rp->room_flags, NO_DEATH))
    {
	int	location;
	    
	GET_HIT(ch) = 1;
	update_pos(ch);

	act("$n disappears in a searing burst of flame.",
	    TRUE, ch, NULL, NULL, TO_ROOM);
	send_to_char("Your world shifts in a burst of flame.\n\r", ch);
	    
	if(!(location = GET_HOME(ch)))
	    location = ROOM_RECALL;
	if(!real_roomp(location))
	{
	    print_log("NO_DEATH recall %s to %d\n",
		      GET_NAME(ch), location);
	}
	else
	{
	    char_from_room(ch);
	    char_to_room(ch, location);
	    act("$n suddenly appears in a puff of smoke!",
		TRUE, ch, 0, 0, TO_ROOM);
	    do_look(ch, "", 15);
	}
    }
    else 
	return 0;

    return 1;
}

int DamageEpilog(struct char_data *ch, struct char_data *victim)
{
    int dead = 0;
    
    if (!AWAKE(victim))
	if (victim->fighting)
	    stop_fighting(victim);
  
    if(GET_POS(victim) == POSITION_DEAD)
	LifeSavers(victim);

    if(GET_POS(ch) == POSITION_DEAD)
	LifeSavers(ch);

    if(ch && (ch != victim))
    {
	if(GET_POS(victim) == POSITION_DEAD)
	{
	    if(!IS_PC(victim))
	    {
		OccurToMob(victim, ch, occurDeath, 0, NULL);
		OccurToMob(ch, victim, occurKill, 0, NULL);
	    
		death_exp(ch, victim);
	    }
	    else
		death_cries(ch, victim);
	}

	if(GET_POS(ch) == POSITION_DEAD)
	{
	    if(!IS_PC(ch))
	    {
		OccurToMob(ch, victim, occurDeath, 0, NULL);
		OccurToMob(victim, ch, occurKill, 0, NULL);

		death_exp(victim, ch);
	    }
	    else
		death_cries(victim, ch);
	}
    }

    if(GET_POS(victim) == POSITION_DEAD)
    {
	die(victim);
	dead = 1;
    }
    
    if(ch && GET_POS(ch) == POSITION_DEAD)
	die(ch);

    return dead;
}

void death_exp(struct char_data* ch, struct char_data* victim)
{
    int exp;
    
    if (IS_PC(victim)) {
	return;
    }

    if (IS_AFFECTED(ch, AFF_GROUP))
    {
	group_gain(ch, victim);
    }
    else
    {
	/* Calculate level-difference bonus */
	exp = GET_EXP(victim) / 2;
	
	exp = MAX(exp, 1);
	exp = MIN(exp, MaxExpPerKill);
	/*
	   exp = LevelMod(ch, victim);
	   */
	gain_exp(ch, exp, FALSE);
	change_alignment(ch, victim);
    }
}

void death_cries(struct char_data* ch, struct char_data* victim)
{
    struct room_data* room = real_roomp(victim->in_room);
    char* name, namebuf[256], buf[256];
    char* pkill;
    char* where = room ? room->name : "nowhere";
    char* vict, victbuf[256];
    struct descriptor_data* i;
    
    static char* death_messages[] = 
    {
	"### %s was just killed by %s in cold blood.\n\r",
	"### %s was just killed by %s mercilessly.\n\r",
	"### %s was just killed by %s mercilessly in cold blood.\n\r",
	"### %s was just massacred to death by %s.\n\r",
	"### %s just became vitality impaired.\n\r"
	};
    
    player_kill(victim, ch);
	
    if(ch != victim && IS_PC(ch))
    {
	pkill = " -- <Player kill>";
	
	if(IS_NPC(ch))
	    sprintf(name = namebuf, "%s (%s)",
		    GET_NAME(ch), GET_NAME(real_character(ch)));
	else
	    name = GET_NAME(ch);
    }
    else
    {
	pkill = "";
	name = GET_NAME(ch);
    }
      
    REMOVE_BIT(victim->flags, PLR_PKILLER);
    REMOVE_BIT(victim->flags, PLR_THIEF);
	    
    if(IS_NPC(victim))
	sprintf(vict = victbuf, "%s (%s)",
		GET_NAME(victim),
		GET_NAME(real_character(victim)));
    else
	vict = GET_NAME(victim);
      
    print_log("%s killed by %s at %s%s", vict, name, where, pkill);

    if(ch == victim)
	sprintf(buf, "### %s passed away in their sleep", vict);
    else
	sprintf(buf, death_messages[number(0, sizeof(death_messages) /
					   sizeof(*death_messages) - 1)],
		vict, name);

    EACH_DESCRIPTOR(d_iter, i)
    {
	if (i->character != ch && i->character != victim &&
	    i->connected == CON_PLAYING &&
	    !IS_SET(i->character->channels, COM_SHOUT) &&
	    !check_soundproof(i->character)) {
	    if(CheckColor(i->character))
		send_to_char(ANSI_RED, i->character);
	    send_to_char(buf, i->character);
	    if(CheckColor(i->character))
		send_to_char(ANSI_NORMAL, i->character);
	}
    }
    END_ITER(d_iter);
}

int MissileDamage(struct char_data *ch, struct char_data *victim,
	          int dam, int attacktype, struct obj_data* wpn)
{

   if (DamCheckDeny(ch, victim, attacktype))
     return(FALSE);

   dam = SkipImmortals(victim, dam);

   if (!DamDetailsOk(ch, victim, dam, attacktype))
     return(FALSE);

   dam = DamageTrivia(ch, victim, dam, attacktype, wpn);

   if (DoDamage(ch, victim, dam, attacktype))
     return(TRUE);

   DamageMessages(ch, victim, dam, attacktype);

   if (DamageEpilog(ch, victim)) return(TRUE);

   SetVictFighting(ch, victim);

   return(FALSE);  /* not dead */
}

int damage(struct char_data *ch, struct char_data *victim,
	          int dam, int attacktype, struct obj_data* wpn)
{
    if (DamCheckDeny(ch, victim, attacktype))
	return(FALSE);

    dam = SkipImmortals(victim, dam);

    if (!DamDetailsOk(ch, victim, dam, attacktype))
	return(FALSE);
 
    dam = DamageTrivia(ch, victim, dam, attacktype, wpn);

    if (DoDamage(ch, victim, dam, attacktype)) {
	return(TRUE);
    }

    DamageMessages(ch, victim, dam, attacktype);

    if(WeaponSpell(ch, victim, attacktype, wpn))
	return TRUE;
    
    if (DamageEpilog(ch, victim)) return(TRUE);

    if (attacktype != TYPE_RANGEWEAPON) {
	SetVictFighting(ch, victim);
	SetCharFighting(ch, victim);
    }

    return(FALSE);		/* not dead */
}

int GetWeaponType(struct char_data *ch, struct obj_data **wielded) 
{
  int w_type;

  if (ch->equipment[WEAR_ONHAND] &&
      (ch->equipment[WEAR_ONHAND]->type_flag == ITEM_WEAPON)) {

    *wielded = ch->equipment[WEAR_ONHAND];
    w_type = Getw_type(*wielded);

  } else {
    if (ch->attack_type > TYPE_HIT)
      w_type = ch->attack_type;
    else
      w_type = RacialAttackType(ch);

    *wielded = 0;  /* no weapon */

  }
  return(w_type);

}

int Getw_type(struct obj_data *wielded) 
{
  int w_type;

  if(!wielded)
      return TYPE_HIT;
  
  switch (wielded->value[3]) {
    case 0  : w_type = TYPE_SMITE; break;
    case 1  : w_type = TYPE_STAB;  break;
    case 2  : w_type = TYPE_WHIP; break;
    case 3  : w_type = TYPE_SLASH; break;
    case 4  : w_type = TYPE_SMASH; break;
    case 5  : w_type = TYPE_CLEAVE; break;
    case 6  : w_type = TYPE_CRUSH; break;
    case 7  : w_type = TYPE_BLUDGEON; break;
    case 8  : w_type = TYPE_CLAW; break;
    case 9  : w_type = TYPE_BITE; break;
    case 10 : w_type = TYPE_STING; break;
    case 11 : w_type = TYPE_PIERCE; break;
    case 12 : w_type = TYPE_RANGEWEAPON; break;
      
    default : w_type = TYPE_HIT; break;
  }
  return(w_type);
}

int HitCheckDeny(struct char_data *ch, struct char_data *victim, int type)
{
    struct room_data *rp;

    rp = real_roomp(ch->in_room);
    if (rp && rp->room_flags&PEACEFUL)
    {
	print_log("hit() called in PEACEFUL room [%ld]", ch->in_room);
	stop_fighting(ch);
	return(TRUE);
    }
  
    if (ch->in_room != victim->in_room)
    {
	print_log("NOT in same room when fighting : %s, %s, [%ld, %ld]",
		  GET_NAME(ch), GET_NAME(victim), 
		  ch->in_room, victim->in_room);
	stop_fighting(ch);
	return(TRUE);
    }
  
    if (victim->attackers >= 6 && ch->fighting != victim->myIdent)
    {
	send_to_char("You can't attack them,  no room!\n\r", ch);
	return(TRUE);
    }

    /*
       if the character is already fighting several opponents, and he wants
       to hit someone who is not currently attacking him, then deny them.
       if he is already attacking that person, he can continue, even if they
       stop fighting him.
       */  
    if ((ch->attackers >= 6) && (victim->fighting != ch->myIdent) &&
	ch->fighting != victim->myIdent) {
	send_to_char("There are too many other people in the way.\n\r", ch);
	return(TRUE);
    }

    if (victim == ch) {
	if (Hates(ch,victim)) {
	    RemHated(ch, victim);
	}
	return(TRUE);
    }

#if 0
    if (GET_POS(victim) == POSITION_DEAD)
	return(TRUE);
#endif

    if (MOUNTED(ch)) {
	if (!RideCheck(ch, -5)) {
	    FallOffMount(ch, MOUNTED(ch));
	    Dismount(ch, MOUNTED(ch), POSITION_SITTING);
	    return(TRUE);
	}
    } else {
	if (RIDDEN(ch)) {
	    if (!RideCheck(RIDDEN(ch),-10)) {
		FallOffMount(RIDDEN(ch), ch);
		Dismount(RIDDEN(ch), ch, POSITION_SITTING);
		return(TRUE);
	    }
	}
    }
  
    if(!IS_AFFECTED(ch, AFF_BERSERK)) {
	if((GET_RACE(ch) != RACE_HALFORC && !IsLarge(ch)) && 
	   (GET_MAX_MOVE(ch) < -10 || GET_MOVE(ch) < -10)) {
	    send_to_char("You are too exhausted to fight any more.\n\r",ch);
	    stop_fighting(ch);
	    return(TRUE);
	} else if (GET_MOVE(ch) < -30 || GET_MAX_MOVE(ch) < -30) {
	    send_to_char("You are too exhausted to fight any more.\n\r",ch);
	    stop_fighting(ch);
	    return(TRUE);
	}
    }

    return(FALSE);

}

int IsWeaponTooHeavy(struct char_data *ch, struct obj_data* wpn)
{
    return wpn && (GET_OBJ_WEIGHT(wpn) > str_app[GET_STR(ch)].wield_w);
}

/* calculate thaco. the lower the better */

int CalcThaco(struct char_data *ch, struct obj_data* wpn)
{  
    int calc_thaco;
  
    if (!IS_NPC(ch))
	calc_thaco=thaco(ch);
    else
	calc_thaco = 30;	/* mob thaco is in their hitroll */
  
    if(IsWeaponTooHeavy(ch, wpn)) {
	calc_thaco += 3*(GET_OBJ_WEIGHT(wpn) - str_app[GET_STR(ch)].wield_w);
	if(number(1,2) == 1)
	    send_to_char(
"You grunt with effort as you try to manage that overbearing weapon.\n\r",ch);
    }
  
    calc_thaco -= str_app[GET_STR(ch)].tohit;
    calc_thaco -= GET_HITROLL(ch);

    if(GET_POS(ch) != POSITION_STANDING)
	calc_thaco += 4;

    if(IS_SET(ch->affected_by, AFF_BLIND))
	calc_thaco += 4;
  
    return(calc_thaco);
}

/*
 * return: 0 for a miss with a miss message
 *         1 for a miss with no miss message
 *         2 for a hit
 */
int HitOrMiss(struct char_data *ch, struct char_data *victim, int calc_thaco) 
{
  int diceroll, victim_ac, scoot;
  double dodge;

  if (!AWAKE(victim) || IS_AFFECTED(victim, AFF_PARALYSIS) ||
      affected_by_spell(victim, SPELL_WEB))
    return (2);

  if (IS_AFFECTED(victim,AFF_ILLUSION) && number(1,8-(GET_MAX_LEVEL(victim)/10))==1) {
    act("$N's blow lands on an illusion of $n.",FALSE,victim,0,ch,TO_NOTVICT);
    act("$N's blow lands on an illusion.",FALSE,victim,0,ch,TO_CHAR);
    act("Your blow lands on an illusion of $n.",FALSE,victim,0,ch,TO_VICT);
    return (1);
  }

  scoot = (number(0, 20) + GET_DEX(victim)/6);

  if (IS_SET(ch->mob_act, ACT_HUGE) 
         && (GET_RACE(victim) == RACE_GNOME)) 
     if (number(0, 100) < scoot) {
       act("$n squirts around $N's big, clumsy attack!",FALSE,victim,0,ch,TO_NOTVICT);
       act("You quickly scoot out of the way of $N's big, clumsy swipe!",FALSE,victim,0,ch,TO_CHAR);
       act("That little shit $n quickly scoots out of the way of your swing!",FALSE,victim,0,ch,TO_VICT);
       return (1);
     }

  if(IS_SET(victim->affected_by, AFF_BLIND))
      calc_thaco -= 4;
  
  diceroll  = number(1,40 /*30*/); /* a little more random */
  victim_ac = (GET_AC(victim)+dex_app[GET_DEX(victim)].defensive)/10;
  if(GET_POS(victim) != POSITION_STANDING)
      victim_ac += 4;
  victim_ac = MAX(-20, MIN(20, victim_ac));  /* -20 to +20 */
  if (diceroll<30 && (diceroll==1 || (calc_thaco-diceroll)>victim_ac))
    return(0); /* missed */
  else {
    if (!victim->skills && !IS_AFFECTED(victim, AFF_DODGE))
      return (2);

    if (!victim->skills || victim->binded_by || GET_POS(victim) <= POSITION_SLEEPING)
      dodge=1.0;
    else
      dodge= (double)(victim->skills[SKILL_DODGE].learned) / 100.0;
    dodge = (double)(GET_DEX(victim)-GET_DEX(ch)+15) * dodge;

    if (number(1, 40) < (int)(dodge)) {
      if (GET_POS(victim)>POSITION_SITTING) {
        act("$n dodges $N's blow.", FALSE, victim, 0, ch, TO_NOTVICT);
        act("You dodge $N's blow.", FALSE, victim, 0, ch, TO_CHAR);
        act("$n dodges your blow.", FALSE, victim, 0, ch, TO_VICT);
        return(1);
      }
    }
    else if(number(1,10) <= 3)
	LearnFromMistake(victim, SKILL_DODGE, 0);
   }
  return(2);
}

void MissVictim(struct char_data *ch, struct char_data *v, int type,
	       int w_type, struct obj_data* w, damage_func dam_func)
{
  if (type <= 0) type = w_type;
  (*dam_func)(ch, v, 0, w_type, NULL);
}


int GetWeaponDam(struct char_data *ch, struct char_data *v, 
		 struct obj_data *wielded, int w_type)
{
   struct affected_type *aff;
   int dam, typemod;
   struct obj_data *obj;

    typemod = 0;

    if (!wielded) { 
      if(affected_by_spell(ch, SPELL_STONE_FIST) &&
         !affected_by_spell(ch, SKILL_FORM)      &&
         (w_type == TYPE_BITE || w_type == TYPE_STING    ||
          w_type == TYPE_PIERCE || w_type == TYPE_CLEAVE ||
          w_type == TYPE_STAB || w_type == TYPE_WHIP ||
          w_type == TYPE_SLASH)  ) {
        for(aff = ch->affected; aff; aff = aff->next) 
          if(aff->type == SPELL_STONE_FIST) 
            typemod = aff->modifier;
        }
   }
    
    dam  = str_app[GET_STR(ch)].todam;
    dam += GET_DAMROLL(ch);
    
    if (!wielded) {
	dam += dice( (ch->damnodice) - typemod, 
                     (ch->damsizedice) - typemod);
    } else { 
      if (wielded->value[2] > 0) {
	  int wdam = dice(wielded->value[1], wielded->value[2]);
	  for(int i = 0 ; i < MAX_OBJ_AFFECT ; ++i)
	  {
	      switch(wielded->affected[i].location)
	      {
	      case APPLY_RACE_SLAYER:
		  if(wielded->affected[i].modifier == GET_RACE(v))
		      wdam *= 2;
		  break;
		  
	      case APPLY_ALIGN_SLAYER:
		  switch(wielded->affected[i].modifier)
		  {
		  case 2:	if(IS_GOOD(v))	       	wdam *= 2;	break;
		  case 1:	if(IS_NEUTRAL(v))	wdam *= 2;	break;
		  case 0:	if(IS_EVIL(v))		wdam *= 2;	break;
		  }
		  break;
	      }
	  }	
	  
	  dam += wdam;
      } else {
        act("$p snaps into pieces!", TRUE, ch, wielded, 0, TO_CHAR);
	act("$p snaps into pieces!", TRUE, ch, wielded, 0, TO_ROOM);
	if ((obj = unequip_char(ch, WEAR_ONHAND))!=NULL) {
	  MakeScrap(ch, obj, BLOW_DAMAGE);
	  dam += 1;
	}
      }
    }

   if(IS_AFFECTED(ch, AFF_BERSERK) && ch->skills)
     dam += dam * ch->skills[SKILL_BERSERK].learned / 250;
/* Gimhael made the above / 100 at first, this could mean DOUBLE damage! */

   dam *= 1 + (POSITION_STANDING - GET_POS(v)) / 3;
    /* Position  sitting  x 1.33 */
    /* Position  resting  x 1.66 */
    /* Position  sleeping x 2.00 */
    /* Position  stunned  x 2.33 */
    /* Position  incap    x 2.66 */
    /* Position  mortally x 3.00 */
    
    if (GET_POS(v) <= POSITION_DEAD)
      return(0);
    
    dam = MAX(1, dam);  /* Not less than 0 damage */
 
    return(dam);
    
}

void HitVictim(struct char_data *ch, struct char_data *v, int dam, 
	       int type, int w_type, struct obj_data* w, damage_func dam_func)
{
    int dead;

    if (type == SKILL_BACKSTAB)
    {
        dam -= GET_DAMROLL(ch);
        dam *= backstab_mult(GET_LEVEL(ch, THIEF_LEVEL_IND));
        dam += GET_DAMROLL(ch);
	dead = (*dam_func)(ch, v, dam, type, w);
    }
    else
    {
	dead = (*dam_func)(ch, v, dam, w_type, w);
    }
}


void root_hit(struct char_data *ch, struct char_data *victim, int type, 
	      damage_func dam_func)
{
    int w_type, thaco = 0, dam;
    struct obj_data *wielded;	/* this is rather important. */

    if(HasClass(ch, CLASS_WARRIOR) || 
       HasClass(ch, CLASS_PALADIN) ||
       HasClass(ch, CLASS_RANGER))
    {
	if(number(1,101) >
	   (GET_MAX_LEVEL(ch) / 2 + GET_CON(ch) * 2 + number(1,10)))
	    use_move(ch, 1);
    } else
	use_move(ch, 1);
  

    if (HitCheckDeny(ch, victim, type)) return;

    wielded = ch->equipment[WEAR_ONHAND];
    if(type == SKILL_DUAL_WIELD)
    {
	wielded = ch->equipment[WEAR_OFFHAND];
	if(!wielded || (wielded->type_flag != ITEM_WEAPON))
	{
	    print_log("%s: using dual wield without a weapon...",
		    GET_REAL_NAME(ch));
	    return;
	}
	if (!HasClass(ch, CLASS_RANGER))
	    thaco = +5;		/* offhand has a -5 penalty */
    }

    if(!wielded)
	w_type = ch->attack_type;
    else
    {
	w_type = Getw_type(wielded);
	thaco += CalcThaco(ch, wielded);
    }

    switch (HitOrMiss(ch, victim, thaco))
    {
    case 0:
	MissVictim(ch, victim, type, w_type, wielded, dam_func);
	break;
    case 1:
	StartFight(ch, victim, 0);
	break;
    default:
	if ((dam = GetWeaponDam(ch, victim, wielded, w_type)) > 0) {
	    HitVictim(ch, victim, dam, type, w_type, wielded, dam_func);
	}
	else 
	    MissVictim(ch, victim, type, w_type, wielded, dam_func);

	break;
    }
}

void MissileHit(struct char_data *ch, struct char_data *victim, int type)
{
  root_hit(ch, victim, type, MissileDamage); 
}

void hit(struct char_data *ch, struct char_data *victim, int type)
{
  root_hit(ch, victim, type, damage); 
}

void range_hit(struct char_data *ch, struct char_data *targ,
               struct obj_data *missile, int dir, int range)
{
   int calc_thaco, victim_ac, dam, cdir, cdr, rng;
   char buf[MAX_STRING_LENGTH];
   
   calc_thaco = CalcThaco(ch, missile);
   calc_thaco -= GET_HITROLL(ch);
   calc_thaco += 2*range;
   if (GET_POS(targ)<=POSITION_SITTING)
     calc_thaco += 5;

   victim_ac  = GET_AC(targ);
   if (AWAKE(targ))
     victim_ac += dex_app[GET_DEX(targ)].defensive;
   victim_ac  = MAX(-20, MIN(20, victim_ac/10)); /* -20 to +20 */

   if ((calc_thaco-number(1,20))>victim_ac || IsImmune(ch,IMM_PIERCE)) {
     obj_to_room(missile, targ->in_room);
     act("You missed $N!", TRUE,ch,0,targ,TO_CHAR);
     act("$n narrowly misses $N!", TRUE,ch,0,targ,TO_ROOM);
     sprintf(buf,"$p from %s narrowly misses you!\n\r",dir_from[dir]);
     act(buf, TRUE,targ,missile,0,TO_CHAR);
     sprintf(buf,"$p from %s narrowly misses $n!",dir_from[dir]);
     act(buf, TRUE,targ,missile,0,TO_ROOM);

     if (!IS_PC(targ)) {
       AddHated(targ,ch);
       cdir = can_see_linear(targ,ch,&rng,&cdr);
       if (cdir!=-1 && GET_POS(targ)>POSITION_SLEEPING && !targ->fighting) {
         StandUp(targ);
         act("$n roars angrily and charges!",TRUE,targ,0,0,TO_ROOM);
	 set_charging(targ, ch, cdir);
       }
     }
     return;
   }

   obj_to_char(missile, targ);
   dam = dice(missile->value[1],missile->value[2]);
   sprintf(buf,"$p %s hits you!\n\r",dir_from[dir]);
   act(buf, TRUE,targ,missile,0,TO_CHAR);
   sprintf(buf,"$p %s hits $n!",dir_from[dir]);
   act(buf, TRUE,targ,missile,0,TO_ROOM);
   sprintf(buf,"%s is dead! R.I.P.\n\r", GET_NAME(targ));

   if (!damage(ch, targ, dam, TYPE_RANGEWEAPON, missile)) {
     if (!IS_PC(targ)) {
       AddHated(targ,ch);
       cdir = can_see_linear(targ,ch,&rng,&cdr);
       if (cdir!=-1 && GET_POS(targ)>POSITION_SLEEPING && !targ->fighting) {
         StandUp(targ);
         act("$n roars angrily and charges!",TRUE,targ,0,0,TO_ROOM);
	 set_charging(targ, ch, cdir);
       }
     }
   } else {
     send_to_room(buf, ch->in_room);
   }

   return;
}

void set_charging(struct char_data* ch, struct char_data* targ, int dir)
{
    char buf[256];
    
    if(!ch->timers[CHARGE_TIMER])
    {
	ChargeEvent*	event;

	CREATE(event, ChargeEvent, 1);
	event->charac = ch;
	event->charging = targ;
	event->charge_dir = dir;

	ch->timers[CHARGE_TIMER] = (event_t*) event;

	sprintf(buf, "charge: %s->%s", GET_NAME(ch), GET_NAME(targ));
	event_queue_pulse(ch->timers[CHARGE_TIMER],
			  next_pulse(first_combat(ch)),
			  (event_func) charge_func,
			  buf);
    }
}

void stop_charging(struct char_data* charger)
{
    if(charger->timers[CHARGE_TIMER])
    {
	event_cancel(charger->timers[CHARGE_TIMER], 1);
	charger->timers[CHARGE_TIMER] = 0;
    }
}

int is_charging(struct char_data* charger, struct char_data* chargee)
{
    return (charger->timers[CHARGE_TIMER] &&
	    ((ChargeEvent*) charger->timers[CHARGE_TIMER])->charging == chargee);
}

int charge_func(ChargeEvent* event, long now)
{
    struct char_data*	charger = event->charac;
    struct char_data*	victim = event->charging;
    
    BEGIN_ACTOR(charger)
    {
	if(charger->in_room == victim->in_room)
	{
	    stop_charging(charger);
	    act("$n sees $N, and attacks!",
		TRUE,charger,0,victim,TO_NOTVICT);
	    act("$n sees you, and attacks!",
		TRUE,charger,0,victim,TO_VICT);
	    hit(charger, victim, TYPE_MELEE);
	}
	else if (clearpath(charger, charger->in_room, event->charge_dir))
	{
	    do_move(charger, "\0", event->charge_dir+1);
	}
	else
	{
	    stop_charging(charger);
	    act("$n growls and starts searching for $N.",
		TRUE, charger, 0, victim, TO_ROOM);
	    SetHunting(charger, victim);
	}
    }
    ACTOR_FAILED
    {
	charger = 0;
    }
    END_ACTOR;

    if(charger && charger->timers[CHARGE_TIMER])
    {
	assert(charger->timers[CHARGE_TIMER] == (event_t*) event);
	
	event_queue_pulse((event_t*) event,
			  next_pulse(next_combat(charger)),
			  (event_func) charge_func,
			  NULL);
    }
    
    return 1;
}

/* control the fights going on */
struct attack_counts
{
    int clss, level, count;
}
attack_counts[] = 
{
    {	WARRIOR_LEVEL_IND,	50,	5 },
    {	WARRIOR_LEVEL_IND,	33,	4 },
    {	WARRIOR_LEVEL_IND,	22,	3 },
    {	WARRIOR_LEVEL_IND,	11,	2 },
    
    {	RANGER_LEVEL_IND,	50,	4 },
    {	RANGER_LEVEL_IND,	32,	3 },
    {	RANGER_LEVEL_IND,	16,	2 },

    {	PALADIN_LEVEL_IND,	50,	4 },
    {	PALADIN_LEVEL_IND,	32,	3 },
    {	PALADIN_LEVEL_IND,	16,	2 },

    {	THIEF_LEVEL_IND,	50,	3 },
    {	THIEF_LEVEL_IND,	25,	2 },

    {	SHIFTER_LEVEL_IND,	50,	4 },
    {	SHIFTER_LEVEL_IND,	32,	3 },
    {	SHIFTER_LEVEL_IND,	16,	2 },

    {	-1 }
};

int get_speed(struct char_data* ch)
{
    struct attack_counts *ptr;

    if(IS_NPC(ch))
	return ch->mult_att;
    
    if(GET_TRUST(ch) >= TRUST_IMP)
	return PULSE_VIOLENCE;
    
    for(ptr = attack_counts ; ptr->clss != -1 ; ptr++)
    {
	if(HasClass(ch, 1 << ptr->clss) &&
	   (GET_LEVEL(ch, ptr->clss) >= ptr->level))
	{
	    return ptr->count;
	}
    }

    return (GET_MAX_LEVEL(ch) > 49) ? 2 : 1;
}

void BreakLifeSaverObj( struct char_data *ch)
{

    int found=FALSE, i, j;
    struct obj_data *o;
    int location;

    /*
     *  check eq for object with the effect
     */
    for (i = 0; i< MAX_WEAR && !found; i++) {
	if (ch->equipment[i]) {
	    o = ch->equipment[i];
	    for (j=0; j<MAX_OBJ_AFFECT; j++) {
		if (o->affected[j].location == APPLY_SPELL) {
		    if (IS_SET(o->affected[j].modifier, AFF_LIFE_PROT)) {
			found = i;		 
		    }
		}
	    }
	}
    }
    if (found) 
    {
	/*
	 *  break the fucker.
	 */

	act("$N disappears as $p shatters with a blinding flash of light!",
	    TRUE, ch, ch->equipment[found], ch, TO_NOTVICT);
	act("Your world shifts as $p shatters with a blinding flash of light!",
	    TRUE, ch, ch->equipment[found], ch, TO_CHAR);
	  
	if ((o = unequip_char(ch, found)) != NULL) {
	    MakeScrap(ch, o, BLOW_DAMAGE);
	}

	/* now recall them */
	if (GET_HOME(ch))
	    location = GET_HOME(ch);
	else
	    location = ROOM_RECALL;

	if (!real_roomp(location))
	{
	    print_log("Recalling %s to non-exist room %d\n\r",
		      GET_NAME(ch), location);
	    location = ROOM_RECALL;
	}

	/* zap 'em */
	GET_HIT(ch) = 1;
	update_pos(ch);

	/* a location has been found. */

	char_from_room(ch);
	char_to_room(ch, location);
	act("$n appears in the middle of the room.", TRUE, ch, 0, 0, TO_ROOM);
	do_look(ch, "",15);
    }
    else
    {
	print_log("%s has AFF_LIFE_PROT but no life saver", GET_NAME(ch));
    }
}

int BrittleCheck(struct char_data *ch, int dam)
{
    struct obj_data *obj;

    if (dam <= 0)
	return(FALSE);

    if (ch->equipment[WEAR_ONHAND]) {
	if (IS_OBJ_STAT(ch->equipment[WEAR_ONHAND], ITEM_BRITTLE)) {
	    if ((obj = unequip_char(ch,WEAR_ONHAND))!=NULL) {
		print_ch(ch, "%s shatters and falls to pieces.\n\r", 
			 OBJ_SHORT(obj));
		MakeScrap(ch, obj, BLOW_DAMAGE);
		return(TRUE);
	    }
	}
    }

    return FALSE;
}

int PreProcDam(struct char_data *ch, int type, int dam)
{
    bool	can_save = false;  
    unsigned	Our_Bit;
  
    /*
       long, intricate list, with the various bits and the various spells and
       such determined
       */
  
    switch (type) {
    case SPELL_FEAR:
	Our_Bit = IMM_FEAR;
	break;

    case SKILL_COMBUSTION:
    case SKILL_DRAIN_MANA:
    case SKILL_CONSTRICT:
    case SKILL_PSIONIC_BLAST:
    case SKILL_BRAINSTORM:
    case SKILL_THOUGHT_THROW:
	Our_Bit = IMM_PSIONIC;
	can_save = true;
	break;

    case SPELL_FIRESHIELD:
    case SPELL_BURNING_HANDS:
    case SPELL_FIRE_WIND:
    case SPELL_FLAMESTRIKE:
    case SPELL_FIREBALL:
    case SPELL_LAVA_STORM:
    case SPELL_FIRE_BREATH:
	Our_Bit = IMM_FIRE;
	can_save = true;
	break;
    
    case SPELL_CALL_LIGHTNING:
    case SPELL_SHOCKING_GRASP:
    case SPELL_ELECTROCUTE:
    case SPELL_ELECTRIC_FIRE:
    case SPELL_CHAIN_ELECTROCUTION:
    case SPELL_LIGHTNING_BREATH:
	Our_Bit = IMM_ELEC;
	can_save = true;
	break;

    case SPELL_CHILL_TOUCH: 
    case SPELL_FROST_CLOUD:
    case SPELL_ICE_STORM:		     
    case SPELL_FROST_BREATH:
	Our_Bit = IMM_COLD;
	can_save = true;
	break;
    
    case SPELL_SUNRAY:
    case SPELL_HARMFUL_TOUCH:
    case SPELL_WITHER:
    case SPELL_RUPTURE:
    case SPELL_IMPLODE:
    case SPELL_DISINTEGRATE:
	Our_Bit = IMM_ENERGY;
	can_save = true;
	break;
    
    case SPELL_ENERGY_DRAIN:
    case SPELL_VAMPYRIC_TOUCH:
	Our_Bit = IMM_DRAIN;
	can_save = true;
	break;
    
    case SPELL_ACID_BLAST:
    case SPELL_ACID_RAIN:
    case SPELL_ACID_BREATH:
	Our_Bit = IMM_ACID;
	can_save = true;
	break;

    case SPELL_THORN:
    case SPELL_CREEPING_DOOM:
	can_save = true;
	// fall through

    case SKILL_BACKSTAB:				     
    case TYPE_PIERCE:
    case TYPE_STING:
    case TYPE_RANGEWEAPON:
    case TYPE_STAB:
	Our_Bit = IMM_PIERCE;
	break;

    case TYPE_SLASH:
    case TYPE_WHIP:
    case TYPE_CLEAVE:
    case TYPE_CLAW:
	Our_Bit = IMM_SLASH;
	break;

    case TYPE_BLUDGEON:
    case TYPE_HIT:
    case SKILL_KICK:
    case TYPE_CRUSH:
    case TYPE_BITE:
    case TYPE_SMASH:
    case TYPE_SMITE:
	Our_Bit = IMM_BLUNT;
	break;

    case SPELL_POISON:
    case SPELL_POISON_GAS:
	can_save = true;
	Our_Bit = IMM_POISON;
	break;

    default:
	return(dam);
	break;
    }
  
    if(IsSusc(ch, Our_Bit))
    {
	dam *= 2;
	can_save = false;
    }
    
    if(IsResist(ch, Our_Bit))
    {
	can_save = false;
	dam /= 2;
    }
  
    if(IsImmune(ch, Our_Bit))
    {
	can_save = false;
	dam = IMMUNE_DAMAGE(dam);
    }
  
    if(can_save && saves_spell(ch, SAVING_SPELL, Our_Bit))
	dam /= 2;
    
    return(dam);
}


int DamageOneItem( struct char_data *ch, int dam_type, struct obj_data *obj)
{
    int num;
  
    num = DamagedByAttack(ch, obj, dam_type);
    if (num != 0) 
    {
	print_ch(ch, "%s is %s.\n\r",OBJ_SHORT(obj), 
		 ItemDamType[dam_type-1]);
	if (num == -1)		/* destroy object*/
	    return(TRUE);
	else if (DamageItem(ch, obj, num))
	    return(TRUE);
    }
    return(FALSE);
  
}


void MakeScrap( struct char_data *ch, struct obj_data *obj, int dam_type)
{
  struct obj_data *t, *obj2, *next;
  char buf[256];

  if (GET_ITEM_TYPE(obj)==ITEM_CONTAINER) {
    if (obj->contains) {
      act("The contents of $p spill out.",TRUE,ch,obj,0,TO_CHAR);
      act("The contents of $p spill out.",TRUE,ch,obj,0,TO_ROOM);
      for(obj2=obj->contains; obj2; obj2=next) {
	next=obj2->next_content;
	obj_from_obj(obj2);
	obj_to_char(obj2, ch);
	if (DamageOneItem(ch, dam_type, obj2))
	  MakeScrap(ch, obj2, dam_type);
	else {
	  act("$p falls to the ground.",TRUE,ch,obj2,0,TO_CHAR);
	  act("$p falls to the ground.",TRUE,ch,obj2,0,TO_ROOM);
	  obj_from_char(obj2);
	  obj_to_room(obj2, ch->in_room);
	}
      }
    }
  }

  act("$p falls to the ground in scraps.", TRUE, ch, obj, 0, TO_CHAR);
  act("$p falls to the ground in scraps.", TRUE, ch, obj, 0, TO_ROOM);
  
  if(!(t = make_object(OBJ_SCRAPS, VIRTUAL)))
    return;
  
  ss_free(t->description);
  sprintf(buf, "%s scraps lie here.", OBJ_SHORT(obj));
  t->description = ss_make(buf);

  obj_to_room(t, ch->in_room);
  if (obj->carried_by) {
    obj_from_char(obj);
  } else if (obj->equipped_by) {
    obj = unequip_char(ch, obj->eq_pos);
  }
  extract_obj(obj);
}

void DamageAllStuff( struct char_data *ch, int dam_type)
{
  int j;
  struct obj_data *obj, *next;
  
  /* this procedure takes all of the items in equipment and inventory
     and damages the ones that should be damaged */
  
  /* equipment */
  for (j = 0; j < MAX_WEAR; j++) {
    if (ch->equipment[j] && ch->equipment[j]->item_number>=0) {
      obj = ch->equipment[j];
      if (DamageOneItem(ch, dam_type, obj)) { /* TRUE == destroyed */
	if ((obj = unequip_char(ch,j))!=NULL) {
	  MakeScrap(ch, obj, dam_type);
	} else {
	  log("hmm, really wierd!");
	}
      }
    }
  }
  
  /* inventory */
  obj=ch->carrying;
  while (obj) {
    next=obj->next_content;
    if (obj->item_number >= 0) {
      if (DamageOneItem(ch, dam_type, obj)) {
	MakeScrap(ch, obj, dam_type);
      }
    }
    obj = next;
  }
}

int DamageItem(struct char_data *ch, struct obj_data *o, int num)
{
  /*  damage weapons or armor */
  
  if (ITEM_TYPE(o) == ITEM_ARMOR) {
    o->value[0] -= num;
    if (o->value[0] < 0) {
      return(TRUE);
    }    
  } else if (ITEM_TYPE(o) == ITEM_WEAPON) {
    o->value[2] -= num;
    if (o->value[2] <= 0) {
      return(TRUE);
    }
  }
  return(FALSE);
}

int ItemSave(struct char_data* ch, struct obj_data *i, int dam_type) 
{
    int num, j, tries;

    if(IsImmune(ch, damage_immunities[dam_type]))
	return TRUE;

    if (IS_OBJ_STAT(i,ITEM_BRITTLE)) {
	return(FALSE);
    }
  
    tries = 1;
    if(IsResist(ch, damage_immunities[dam_type]))
	tries++;
#if 0
    if(IsSusc(ch, damage_immunities[dam_type]))
	tries--;
#endif

    while(tries-- > 0) {
	num = number(1,20);

	if (num <= 1) continue;
	if (num >= 20) return(TRUE);
  
	for(j=0; j<MAX_OBJ_AFFECT; j++)
	    if ((i->affected[j].location == APPLY_SAVING_SPELL) || 
		(i->affected[j].location == APPLY_SAVE_ALL)) {
		num -= i->affected[j].modifier;
	    }
	if (i->affected[j].location != APPLY_NONE) {
	    num += 1;
	}
	if (i->affected[j].location == APPLY_HITROLL) {
	    num += i->affected[j].modifier;
	}
  
	if (ITEM_TYPE(i) != ITEM_ARMOR)
	    num += 1;
  
	if (num <= 1) continue;
	if (num >= 20) return(TRUE);
  
	if (num >= ItemSaveThrows[(int)GET_ITEM_TYPE(i)-1][dam_type-1])
	    return(TRUE);
    }

    return FALSE;
}



int DamagedByAttack(struct char_data* ch, struct obj_data *i, int dam_type)
{
  int num = 0;
  
  if ((ITEM_TYPE(i) == ITEM_ARMOR) || (ITEM_TYPE(i) == ITEM_WEAPON)){
    while (!ItemSave(ch, i, dam_type)) {
      num+=1;
      if (num > 75)
	return(num);  /* 10+ ac points = !destroyed */ 
    }
    return(num);
  } else {
    if (ItemSave(ch, i, dam_type)) {
      return(0);
    } else {
      return(-1);
    }
  }
}

int WeaponCheck(struct char_data *ch, struct char_data *v,
		int type, int dam, struct obj_data* wpn)
{
  int Immunity, total, j;
  
  Immunity = -1;
  if (IS_SET(v->M_immune, IMM_NONMAG)) {
    Immunity = 0;
  }
  if (IS_SET(v->M_immune, IMM_PLUS1)) {
    Immunity = 1;
  }
  if (IS_SET(v->M_immune, IMM_PLUS2)) {
    Immunity = 2;
  }
  if (IS_SET(v->M_immune, IMM_PLUS3)) {
    Immunity = 3;
  }
  if (IS_SET(v->M_immune, IMM_PLUS4)) {
    Immunity = 4;
  }
  
  if (Immunity < 0)
    return(dam);
  
  if ((type < TYPE_HIT) || (type > TYPE_RANGEWEAPON))  {
    return(dam);
  } else {
    if (IS_NPC(ch)) {
      return (GET_MAX_LEVEL(ch) > (10*Immunity)+1) ? dam : IMMUNE_DAMAGE(dam);
    } else {
      total = 0;
      if (!wpn)
	return(0);
      for(j=0; j<MAX_OBJ_AFFECT; j++)
	if ((wpn->affected[j].location == APPLY_HITROLL) ||
	    (wpn->affected[j].location == APPLY_HITNDAM)) {
	  total += wpn->affected[j].modifier;
	}
      if (total > Immunity) {
	return(dam);
      } else {
	return IMMUNE_DAMAGE(dam);
      }     
    }
  }
}


void DamageStuff(struct char_data *v, int type, int dam)
{
  int num, dam_type;
  struct obj_data *obj;
  
  if(dam <= 0)
    return;
  
  if (type >= TYPE_HIT && type <= TYPE_SMITE) {
    num = number(3,17);/* wear_neck through hold */
    if (v->equipment[num]) {
      if ((type == TYPE_BLUDGEON && dam > 10) ||
	  (type == TYPE_CRUSH && dam > 10) ||
	  (type == TYPE_SMASH && dam > 15) ||
	  (type == TYPE_BITE && dam > 20) ||
	  (type == TYPE_CLAW && dam > 25) ||
	  (type == TYPE_SLASH && dam > 40) ||
	  (type == TYPE_SMITE && dam > 5) ||
	  (type == TYPE_HIT && dam > 30)) {
	if (DamageOneItem(v, BLOW_DAMAGE, v->equipment[num])) {
	  if ((obj = unequip_char(v,num))!=NULL) {
	    MakeScrap(v, obj, BLOW_DAMAGE);
	  }
	}
      }
    }
  }
  else
  {
    dam_type = GetItemDamageType(type);
    if (dam_type && !IsImmune(v, damage_immunities[dam_type])) {
      DamageAllStuff(v, dam_type);
    }
  }
}


int GetItemDamageType( int type)
{
  switch(type) {
  case SPELL_BURNING_HANDS:
  case SPELL_FIRE_WIND:
  case SPELL_FLAMESTRIKE:
  case SPELL_FIREBALL:
  case SPELL_LAVA_STORM:
  case SPELL_FIRE_BREATH:
    return(FIRE_DAMAGE);
    break;
    
  case SPELL_CALL_LIGHTNING:
  case SPELL_SHOCKING_GRASP:
  case SPELL_ELECTROCUTE:
  case SPELL_ELECTRIC_FIRE:
  case SPELL_CHAIN_ELECTROCUTION:
  case SPELL_LIGHTNING_BREATH:
    return(ELEC_DAMAGE);
    break;

  case SPELL_ACID_BLAST:
  case SPELL_ACID_RAIN:    
  case SPELL_ACID_BREATH:
    return(ACID_DAMAGE);
  default:
    return(0);
    break;  
  }
  
}

int SkipImmortals(struct char_data *v, int amnt)
{
  /* You can't damage an immortal! */
  
  if (IS_IMMORTAL(v) && !IS_NPC(v)) 
    amnt = 0;
  
  /* special type of monster */		
  if (IS_SET(v->mob_act, ACT_IMMORTAL)) {
    amnt = -1;
  }
  return(amnt);
  
}


int WeaponSpell(struct char_data *c, struct char_data *v,
		 int type, struct obj_data* w)
{
    int j, num;
  
    if(!w)
	w = c->equipment[WEAR_ONHAND];

    if ((c->in_room != v->in_room) ||
	(GET_POS(v) == POSITION_DEAD) ||
	!w ||
	(type < TYPE_BLUDGEON) ||
	(type > TYPE_RANGEWEAPON))
	return FALSE;
    
    for(j=0; j<MAX_OBJ_AFFECT ; j++) {
	if(w->affected[j].location == APPLY_WEAPON_SPELL) {
	    struct spell_info* spell;
	  
	    num = w->affected[j].modifier;

	    if(!(spell = spell_by_number(num)))
	    {
		print_log("Illegal weapon spell: %d on %s",
			  num, OBJ_NAME(w));
		continue;
	    }

	    if(check_nomagic(c))
		continue;

	    if(number(0, 100) < PercentWeaponSpell)
	    {
		CHARACTER	id = v->myIdent;

		(*spell->spell_pointer)(6, c, "", SPELL_TYPE_WAND, v, 0);

		if(!FindChar(id))		// if they aren't around
		    return TRUE;		// they must be dead
	    }
	}
    }

    return FALSE;
}

void shoot( struct char_data *ch, struct char_data *victim)
{
  struct obj_data *bow, *arrow;
  int tohit=0, todam=0;
  
  /*
  **  check for bow and arrow.
  */

  bow = ch->equipment[WEAR_OFFHAND];
  arrow = ch->equipment[WEAR_ONHAND];

  if (!bow) {
    send_to_char("You need a missile weapon (like a bow)\n\r", ch);
    return;
  } else if (!arrow) {
    send_to_char("You need a projectile to shoot!\n\r", ch);
  } else if (!bow && !arrow) {
    send_to_char("You need a bow-like item, and a projectile to shoot!\n\r",ch);
  } else {
    /*
    **  for bows:  value[0] = arror type
    **             value[1] = strength required
    **             value[2] = + to hit
    **             value[3] = + to damage
    */

    if (bow->value[0] != ObjVnum(arrow)) {
      send_to_char("That projectile does not fit in that projector.\n\r", ch);
      return;
    }
    /*
    **  check for str problem:  same as wield, but with bow.
    */
    if (bow->value[1] > str_app[GET_STR(ch)].wield_w) {
      send_to_char("That bow is too heavy for you to use!\n\r", ch);
      return;
    }

    /*
    **  check for bonuses on the bow.
    */
    tohit = bow->value[2];
    todam = bow->value[3];

    /*
    **   temporarily add those bonuses.
    */
    GET_HITROLL(ch)+=tohit;
    GET_DAMROLL(ch)+=todam;

    /*
    **   fire the weapon.
    */
    MissileHit(ch, victim, TYPE_UNDEFINED);

    GET_HITROLL(ch)-=tohit;
    GET_DAMROLL(ch)-=todam;

  }
}

/* returns FALSE if the looker has seen the sneaker   */
/*         TRUE  if the sneaker has eluded the looker */
int sneak_test (struct char_data *looker, struct char_data *ch)
{
  int i; 

  if (!IS_AFFECTED(ch, AFF_SNEAK))
    return (FALSE);

  if (IS_AFFECTED(looker, AFF_GREAT_SIGHT))
    return (FALSE);

  if (!ch->skills)
    i = number (50, 90); 
  else
    i = ch->skills[SKILL_SNEAK].learned;

  if (i < number(1,101)) 
    return (FALSE);

  return (TRUE);
}

struct char_data *FindVictim(struct char_data *ch)
{
    struct char_data *tmp_ch, *vict;
    int total=0, tmp_total;
    int fjump, cjump, mjump, tjump;
    struct room_data* rp;
    
    /* if we're already fighting somebody use them */
    if ((vict = FindChar(ch->fighting)))
	return vict;

    /* if we aren't in a room, obviously no other victims */
    if(!(rp = real_roomp(ch->in_room)))
	return (NULL);

    /* if we're the only one in the room, don't bother */
    if(rp->mob_count <= 1)
	return NULL;
    
    /* if we're blind, don't bother */
    if(IS_AFFECTED(ch, AFF_BLIND))
	return NULL;
    
    /* if we aren't aggressive punt */
    if (IS_PC(ch) || !IS_SET(ch->mob_act, ACT_AGGRESSIVE) ||
        IS_AFFECTED(ch, AFF_CHARM))
	return (NULL);

    /* if we don't have special vision and rooms dark, punt */
    if(!IS_AFFECTED(ch, AFF_TRUE_SIGHT | AFF_GREAT_SIGHT) && is_dark(rp))
	return NULL;
    
    /* choose best target based on int and multipliers */
    if (ch->abilities.intel <= 3) {
	fjump=6; cjump=1; tjump=4; mjump=1;
    } else if (ch->abilities.intel <= 9) {
	fjump=5; cjump=2; tjump=3; mjump=2;
    } else if (ch->abilities.intel <= 12) {
	fjump=3; cjump=3; tjump=3; mjump=3;
    } else if (ch->abilities.intel <= 15) {
	fjump=2; cjump=4; tjump=2; mjump=4;
    } else {
	fjump=1; cjump=5; tjump=1; mjump=5;
    }
    
    for(tmp_ch = rp->people ; tmp_ch ; tmp_ch = tmp_ch->next_in_room)
    {
	if(tmp_ch == ch ||
	   ch->master == tmp_ch ||
	   IS_SET(tmp_ch->flags, PLR_NOHASSLE) ||
	   IS_SET(tmp_ch->mob_act, ACT_LIQUID) ||
	   sneak_test(ch, tmp_ch) ||
	   in_group(ch, tmp_ch) ||
	   !CAN_SEE(ch, tmp_ch)
	   )
	    continue;
	
	/* beat on the annoying guy first */
	if (IS_SET(tmp_ch->mob_act, ACT_ANNOYING))
	    return (tmp_ch);
	    
	/* priority to those with agg set AND READY */
	if (IS_SET(tmp_ch->flags, PLR_AGGR) &&
	    GET_POS(tmp_ch) >= POSITION_STANDING)
	    return tmp_ch;

	/* leave mobs/polys alone */
	if (IS_NPC(tmp_ch))
	    continue;
	    
	/* pick the easy fight */
	if (IS_SET(ch->mob_act, ACT_WIMPY) && !AWAKE(tmp_ch))
	    return tmp_ch;

	/* pick whoever's hitting us */
	if (tmp_ch->fighting == ch->myIdent)
	    return tmp_ch;
	
	/* set up vals for our victim to compare to
	   others in the room */
	tmp_total = 0;
	if(HasClass(tmp_ch, CLASS_WARRIOR))
	    tmp_total += fjump;
	if(HasClass(tmp_ch, CLASS_PALADIN))
	    tmp_total += fjump;
	if(HasClass(tmp_ch, CLASS_RANGER))
	    tmp_total += fjump;
	if(HasClass(tmp_ch, CLASS_CLERIC))
	    tmp_total += cjump;
	if(HasClass(tmp_ch,CLASS_MAGIC_USER))
	    tmp_total += mjump;
	if(HasClass(tmp_ch,CLASS_PSI))
	    tmp_total += mjump;
	if(HasClass(tmp_ch,CLASS_SHIFTER))
	    tmp_total += mjump;
	if(HasClass(tmp_ch,CLASS_DRUID))
	    tmp_total += mjump;
	if (HasClass(tmp_ch, CLASS_THIEF))
	    tmp_total += tjump;

	/* do we have a better candidate? */
	if (tmp_total>=total) 
	{
	    total=tmp_total;
	    vict=tmp_ch;
	}
    }

    return IS_SET(ch->mob_act, ACT_WIMPY) ? 0 : vict;
}

struct char_data *FindMetaVictim(struct char_data *ch)
{
    struct char_data *tmp_ch, *vict=NULL;
    int ftot, ttot, ctot, mtot;
    int total=0, tmp_total;
    int fjump, cjump, mjump, tjump;
  
    if (ch->in_room<0)
      return (NULL);

    /* if we're already fighting somebody use them */
    if ((vict = FindChar(ch->fighting)))
      return vict;

    if (IS_PC(ch) || !IS_SET(ch->mob_act, ACT_META_AGG) ||
        IS_AFFECTED(ch, AFF_CHARM))
      return (NULL);

    /* choose best target based on int and multipliers */
    if (ch->abilities.intel <= 3) {
      fjump=6; cjump=1; tjump=4; mjump=1; }
    else if (ch->abilities.intel <= 9) {
      fjump=5; cjump=2; tjump=3; mjump=2; }
    else if (ch->abilities.intel <= 12) {
      fjump=3; cjump=3; tjump=3; mjump=3; }
    else if (ch->abilities.intel <= 15) {
      fjump=2; cjump=4; tjump=2; mjump=4; }
    else {
      fjump=1; cjump=5; tjump=1; mjump=5; }

    for (tmp_ch=(real_roomp(ch->in_room))->people; tmp_ch;
	 tmp_ch=tmp_ch->next_in_room) {

      if (CAN_SEE(ch, tmp_ch) && !SameRace(ch, tmp_ch) &&
         ch->master!=tmp_ch && !in_group(ch, tmp_ch) &&
         !IS_SET(tmp_ch->flags, PLR_NOHASSLE) &&
         !sneak_test(ch, tmp_ch) &&
         !IS_SET(tmp_ch->mob_act, ACT_LIQUID)) {
    
        /* pick the easy fight */
        if (IS_SET(ch->mob_act, ACT_WIMPY) && !AWAKE(tmp_ch))
          return (tmp_ch);

        /* priority to those with aggressive set */
        if (IS_SET(tmp_ch->flags, PLR_AGGR))
          return(tmp_ch);

        ftot=ttot=ctot=mtot=0;

        /* set up vals for our victim to compare to others in the room */
        if (HasClass(tmp_ch, CLASS_WARRIOR) ||
	    HasClass(tmp_ch, CLASS_PALADIN))
          ftot=2;
        else if (HasClass(tmp_ch, CLASS_RANGER))
	  ftot=1;

	if (HasClass(tmp_ch, CLASS_CLERIC))
	  ctot=1;

        if (HasClass(tmp_ch,CLASS_MAGIC_USER) ||
            HasClass(tmp_ch,CLASS_PSI))
          mtot=2;
        else if (HasClass(tmp_ch,CLASS_SHIFTER) ||
	         HasClass(tmp_ch,CLASS_DRUID))
	  mtot=1;

	if (HasClass(tmp_ch, CLASS_THIEF))
	  ttot=1;

        tmp_total=(fjump*ftot)+(cjump*ctot)+(tjump*ttot)+(mjump*mtot);

        /* do we have a better candidate? */
        if (tmp_total>=total) {
          total=tmp_total;
          vict=tmp_ch;
        }
      }
    }

    return (vict);
}

struct char_data *FindAnAttacker(struct char_data *ch)
{
    struct char_data *tmp_ch, *vict=NULL;
    int ftot, ttot, ctot, mtot;
    int total=0, tmp_total;
    int fjump, cjump, mjump, tjump=0;
  
    if (ch->in_room<0)
      return (NULL);

    /* if we're already fighting somebody use them */
    if ((vict = FindChar(ch->fighting)))
      return vict;

    /* choose best target based on int and multipliers */
    if (ch->abilities.intel <= 3) {
      fjump=6; cjump=1; tjump=4; mjump=1; }
    else if (ch->abilities.intel <= 9) {
      fjump=5; cjump=2; tjump=3; mjump=2; }
    else if (ch->abilities.intel <= 12) {
      fjump=3; cjump=3; tjump=3; mjump=3; }
    else if (ch->abilities.intel <= 15) {
      fjump=2; cjump=4; tjump=2; mjump=4; }
    else {
      fjump=1; cjump=5; tjump=1; mjump=5; }

    /* loop through those in the room */
    for (tmp_ch=(real_roomp(ch->in_room))->people; tmp_ch;
	 tmp_ch=tmp_ch->next_in_room) {

      if (tmp_ch->fighting==ch->myIdent && tmp_ch!=ch) {

        /* priority to those with aggressive set */
        if (IS_SET(tmp_ch->flags, PLR_AGGR))
          return(tmp_ch);

        ftot=ttot=ctot=mtot=0;

        /* set up vals for our victim to compare to others in the room */
        vict=tmp_ch;
        if (HasClass(tmp_ch, CLASS_WARRIOR) ||
	    HasClass(tmp_ch, CLASS_PALADIN))
          ftot=2;
        else if (HasClass(tmp_ch, CLASS_RANGER))
	  ftot=1;

	if (HasClass(tmp_ch, CLASS_CLERIC))
	  ctot=1;

        if (HasClass(tmp_ch,CLASS_MAGIC_USER) ||
            HasClass(tmp_ch,CLASS_PSI))
          mtot=2;
        else if (HasClass(tmp_ch,CLASS_SHIFTER) ||
	         HasClass(tmp_ch,CLASS_DRUID))
	  mtot=1;

	if (HasClass(tmp_ch, CLASS_THIEF))
	  ttot=1;

        tmp_total=(fjump*ftot)+(cjump*ctot)+(tjump*ttot)+(mjump*mtot);

        /* do we have a better candidate? */
        if (tmp_total>=total) {
          total=tmp_total;
          vict=tmp_ch;
        }
      }
    }

    return(vict);
}

void player_attack(char_data* ch, char_data* vict)
{
    if(IS_PC(vict) && !IS_SET(vict->mob_act, ACT_PATTACK))
    {
	if(IS_PC(ch))
	    SET_BIT(ch->mob_act, ACT_PATTACK);
	else if(ch->master && IS_PC(ch->master))
	    SET_BIT(ch->master->mob_act, ACT_PATTACK);
    }
}

void player_kill(char_data* vict, char_data* killer)
{
    room_data*	rp = real_roomp(vict->in_room);
    
    // who cares if the room isn't civilized
    if(!IS_SET(rp->room_flags, CIVILIZED))
	return;
    
    // criminals don't got no rights
    if(vict->flags & (PLR_PKILLER | PLR_LOSER | PLR_THIEF))
	return;
    
    // victim started it?
    if(IS_SET(vict->mob_act, ACT_PATTACK))
	return;
    
    if(IS_PC(killer))
	SET_BIT(killer->flags, PLR_PKILLER);
    else if(killer->master && IS_PC(killer->master))
	SET_BIT(killer->master->flags, PLR_PKILLER);
}

