/*
*  $Author: egreen $
*  $Date: 1995/11/21 05:15:54 $
*  $Revision: 1.7 $
*/
#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <strings.h>

#include "structs.h"
#include "race.h"
#include "spells.h"
#include "skills.h"
#include "comm.h"
#include "utils.h"
#include "util_str.h"
#include "find.h"
#include "db.h"
#include "track.h"
#include "util_num.h"
#include "constants.h"
#include "newsaves.h"
#include "fight.h"
#include "utility.h"
#include "handler.h"
#include "magicutils.h"
#include "multiclass.h"
#include "act.h"
#include "opinion.h"
#include "spell_util.h"
#include "timers.h"
#include "util_mem.h"

/*** ranger skills ***/ 
struct craft_stage
{
    int			duration;
    int			skill;
    int			mana;
    char*		start_to_char;
    char*		start_to_room;
    char*		fail_to_char;
    char*		fail_to_room;
    char*		succ_to_char;
    char*		succ_to_room;
};

struct craft_event
{
    event_t		event;
    CHARACTER		player;
    craft_stage*	stage;
    struct obj_data*	result;
};

void start_craft(craft_event*	event,
		 struct char_data* ch, 
		 craft_stage* stage, 
		 struct obj_data* result);
 
void do_hunt (struct char_data *ch, char *argument, int command)
{
  char name[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH];
  int dist;
 
  if(NOTRACK)
  {
      send_to_char("Sorry, tracking is disabled. Try again after reboot.\n\r",
		   ch);
      return;
  }

  if (!can_do(ch, SKILL_HUNT, FALSE))
    return;

  only_argument(argument, name);
  if(!get_char(name)) {
    send_to_char("You are unable to find traces of one.\n\r", ch);
    return;
  }
 
  if (!IS_LIGHT(ch->in_room) && !IS_AFFECTED(ch, AFF_TRUE_SIGHT) && !IS_AFFECTED(ch, AFF_GREAT_SIGHT))
  {
      path_kill(ch->hunt_info);
      ch->hunt_info = NULL;
      send_to_char("It's too dark in here to track...\n\r",ch);
      return;
  }

  if(number(1,101) > ch->skills[SKILL_HUNT].learned && IS_PC(ch)) {
    send_to_char("You are unable to find traces of one.\n\r",ch);
  }

  if (GET_MAX_LEVEL(ch) >= IMMORTAL)
    dist = MAX_ROOMS;
  else
  {
      dist = ch->level[RANGER_LEVEL_IND]*15;
 
      switch(GET_RACE(ch))
      {
      case RACE_HALFELF:
	  dist = dist * 3 / 2;
	  break;
      case RACE_ELF:
	  dist *= 2;		/* even better */
	  break;
      case RACE_UNDERWORLD:
	  dist = MAX_ROOMS;	/* as good as can be */
	  break;
      default:
	  break;
      }
  } 

  if(OUTSIDE(ch) && weather_info.sky >=SKY_RAINING && IS_PC(ch)) {
    switch(weather_info.sky) {
      case SKY_RAINING:
        dist /= 5;
        break;
      case SKY_LIGHTNING:
        dist /= 10;
        break;
      default:
        break;
      }
      send_to_char("The horrible weather blurs the marks on the ground.\n\r", ch);
   } 

  ch->hunt_info =
      path_to_name(ch->in_room, name, dist, HUNT_THRU_DOORS | HUNT_GLOBAL);
  
  WAIT_STATE(ch, PULSE_VIOLENCE*1);

  if (ch->hunt_info && IS_AFFECTED(ch->hunt_info->victim, AFF_SNEAK) &&
     !IS_IMMORTAL(ch))
  {
      path_kill (ch->hunt_info);
      ch->hunt_info = NULL;
  }
 
  if(!ch->hunt_info)
  {
    send_to_char("You are unable to find traces of one.\n\r", ch);
  }
  else
  {
      sprintf(buf, "You see traces of your quarry to the %s\n\r",
	      dirs[path_dir(ch->in_room, ch->hunt_info)]);
      send_to_char(buf,ch);
  }
}
 
void do_thrust (struct char_data *ch, char *argument, int command)
{
    struct char_data *target;
    int dam,w_type;
    struct obj_data *wielded;

    if (!can_do(ch, SKILL_THRUST, FALSE))
	return;

    if (!(target=set_target(ch, argument, SKILL_THRUST)))
	return;

    if(ch->in_room != target->in_room)
    {
	send_to_char("They aren't here any more.\n\r", ch);
	return;
    }
  
    if(NewSkillSave(ch, target, SKILL_THRUST, 0, 0))
    {
	send_to_char ("You've botched the thrust, watch out!\n\r",ch);
	act ("$n takes a wild lunge at $N but falls on $s face!",TRUE,ch,0,target,TO_NOTVICT);
	act ("$n lunges at you but falls on $s face!",TRUE,ch,0,target,TO_VICT);
	GET_POS(ch)=POSITION_SITTING;
	if (GET_POS(target)>POSITION_SLEEPING) {
	    act ("$n returns the attack!",TRUE,target,0,ch,TO_ROOM);
	    w_type = GetWeaponType (target,&wielded);
	    dam = GetWeaponDam (target,ch,wielded,w_type);
	    damage(target, ch, dam, w_type, wielded);
	}
	if(IS_PC(ch))
	    LearnFromMistake(ch, SKILL_THRUST, 0);
    }
    else
    {
	act ("You take a wild lunge at $N!",TRUE,ch,0,target,TO_CHAR);
	act ("$n takes a wild lunge at $N!",TRUE,ch,0,target,TO_ROOM);
	act ("$n lunges at you!",TRUE,ch,0,target,TO_VICT);
	w_type = GetWeaponType (ch,&wielded);
	dam = GetWeaponDam (ch,target,wielded,w_type) * 2;
	damage(ch, target, dam, w_type, wielded);
    }
}
 
void do_ration(struct char_data *ch, char *argument, int cmd)
{
  char arg1[MAX_INPUT_LENGTH];
  char arg2[MAX_INPUT_LENGTH];
  char buffer[MAX_STRING_LENGTH];
  struct obj_data *corpse;
  struct obj_data *food;
  int i;

  if (!can_do(ch, SKILL_RATION, FALSE))
    return;
  
  half_chop(argument,arg1,arg2);
  corpse=get_obj_in_list_vis(ch,arg1,(real_roomp(ch->in_room)->contents));
  if(!corpse)
  {
    send_to_char("That's not here.\n\r",ch);
    return;
  }
  if (!IS_CORPSE(corpse))
  {
    send_to_char("You can't carve that!\n\r",ch);
    return;
  }
  if(corpse->weight<70)
  {
    send_to_char("There is no good meat left on it.\n\r",ch);
    return;
  }
  
  if (ch->skills[SKILL_RATION].learned < dice(1,101)) {
    send_to_char ("You can't seem to locate the choicest parts of the corpse.\n\r",ch);
    charge_mana(ch, SKILL_RATION, FALSE);
    LearnFromMistake(ch, SKILL_RATION, 0);
  } else {
    charge_mana(ch, SKILL_RATION, TRUE);
    act("$n carves up the $p and creates a healthy ration.",FALSE,ch,corpse,0,TO_ROOM);
    send_to_char("You carve up a fat ration.\n\r",ch);
    if(!(food=make_object(544,1))) {
	send_to_char("Sorry, I can't create a ration\n\r", ch);
	return;
    }
    
    ss_free(food->name);
    food->name = ss_make("ration slice filet");
    sprintf(buffer,"a Ration%s",OBJ_SHORT(corpse)+10);
    ss_free(food->short_description);
    food->short_description=ss_make(buffer);
    ss_free(food->action_description);
    food->action_description=ss_make(buffer);
    sprintf(arg2,"A %s is lying on the ground.",buffer);
    ss_free(food->description);
    food->description=ss_make(arg2);
    corpse->weight=corpse->weight-50;
    i=number(1,12);
    if(i==6)
      food->value[3]=1;
  
    obj_to_room(food,ch->in_room);
  }
 
  WAIT_STATE(ch,PULSE_VIOLENCE);
}  
 
void do_fire(struct char_data *ch, char *argument, int cmd)
{
  struct obj_data *weapon, *missile;
  char arg[MAX_INPUT_LENGTH];
  int rng, dr;
  struct char_data *targ;

  if (!can_do(ch, SKILL_ARCHERY, FALSE))
    return;

  only_argument(argument, arg);
  if (!*arg) {
    send_to_char("Fire at whom?\n\r", ch);
    return;
  }

  weapon=ch->equipment[WEAR_ONHAND];
  if (!weapon || weapon->type_flag!=ITEM_FIREWEAPON) {
    send_to_char("You must be using a projectile weapon to fire.\n\r",ch);
    return;
  }

  if (!ch->equipment[LOADED]) {
    act("$p is not loaded.",TRUE,ch,weapon,0,TO_CHAR);
    return;
  }

  if(!(targ=get_char_linear(ch, arg, &rng, &dr))) {
    send_to_char("There's nobody around by that name.\n\r", ch);
    return;
  }

  if(rng==0) {
    send_to_char("You can only fire at distant targets.\n\r", ch);
    return;
  }

  if(check_peaceful(targ,"")) {
    send_to_char("You can't fire into a peaceful room.\n\r", ch);
    return;
  }

  missile=unequip_char(ch, LOADED);

  if (number(1,101) < ch->skills[SKILL_ARCHERY].learned) {
    act("You fire $p!",FALSE,ch,weapon,0,TO_CHAR);
    act("$n fires $p!",TRUE,ch,weapon,0,TO_ROOM);
    throw_weapon(missile,dr,targ,ch, SKILL_ARCHERY);
  } else {
    act("You try to fire but clumsily drop $p.",FALSE,ch,missile,0,TO_CHAR);
    act("$n tries to fire but clumsily drops $p.",TRUE,ch,missile,0,TO_ROOM);
    obj_to_room(missile, ch->in_room);
    if(IS_PC(ch))
    LearnFromMistake(ch, SKILL_ARCHERY, 0);
  }

  WAIT_STATE(ch,PULSE_VIOLENCE);
}

int stun_event(AffectTimer* timer, int now)
{
    struct affected_type* aff = timer->affect;
    struct char_data *t;
    struct char_data*	caster = FindChar(aff->caster);
    
    if(!aff->caster || TRUE || /* always recover for now */
       NewSkillSave(caster, aff->holder, aff->type,
		    aff->save_bonus, IMM_HOLD))
    {
	struct char_data* opp;
	
	send_to_char("You shake off your inaction.\n\r", aff->holder);
	act("$n shakes $s head and looks around furiously.",
	    TRUE, aff->holder, NULL, NULL, TO_ROOM);

        t = aff->holder;

        if ((opp = FindAnAttacker(aff->holder)) != 0)
            set_fighting(aff->holder, opp);

        affect_remove(aff->holder, aff);

	update_pos(t);
    }
    else
    {
      aff->save_bonus++;
      event_queue_pulse(aff->timer,
			next_pulse(PULSE_VIOLENCE),
			(event_func) stun_event,
			NULL);
    }

    return 0;
}

void stun_opponent(struct char_data* ch,
		   struct char_data* victim,
		   int skill,
		   int bonus)
{
    struct affected_type *af;

    /* if already paralyzed, ignore all this */
    if(IS_SET(victim->affected_by, AFF_PARALYSIS))
    {
	/* slapping around at this point only wakes him up... */
	for(af = victim->affected ; af ; af = af->next)
	{
	    if(af->bitvector & AFF_PARALYSIS)
		af->duration--;
	}
	return;
    }
    
    /* create and initialize the affect */
    af = MakeAffect(ch, victim, SPELL_TYPE_SPELL,
		    skill, APPLY_NONE, 0, AFF_PARALYSIS,
		    0, 0, FALSE, FALSE, FALSE,
		    NULL, (event_func) stun_event);
}

void do_camouflage(struct char_data *ch, char *argument, int cmd)
{
  
  int hmod, gmod;
  
  hmod = 0;
  gmod = 0;
  if (!argument || affected_by_spell(ch, SKILL_CAMOUFLAGE)) {
    send_to_char("You remove your camouflage and step into view.\n\r", ch);
    act("Suddenly, a plant falls to the ground and $n appears!",
	TRUE,ch,0,0,TO_ROOM);
    affect_from_char(ch, SKILL_CAMOUFLAGE);
    return;
  }

  if (!wilderness(ch)) {
      send_to_char ("With what foliage in what wilderness do you intend to blend into?\n\r",ch);
      return;
  }
  
  if (!can_do(ch, SKILL_CAMOUFLAGE, FALSE))
    return;

  CountChBits(ch, ITEM_HUM, CAMO_NOISE_LIMIT, &hmod);
  if(hmod >= CAMO_NOISE_LIMIT) {
    send_to_char("You are making so much noise that you dont think you can camouflage yourself.\n\r", ch);
    return;
  }
  
  CountChBits(ch, ITEM_GLOW, CAMO_GLOW_LIMIT, &gmod);
  if(gmod >= CAMO_GLOW_LIMIT) {
    send_to_char("You are giving off so much light that you dont think you can camouflage yourself.\n\r", ch);
    return;
  }
  
  hmod *=CAMO_NOISE_PENALTY;
  gmod *=CAMO_GLOW_PENALTY;

  act("$n suddenly disappears into the wilderness in an attempt to camouflage $mself.",TRUE,ch,0,0,TO_ROOM);
  send_to_char("You step off the beaten path and attempt to camouflage yourself...",ch);
  charge_mana(ch, SKILL_CAMOUFLAGE, TRUE);
  
  if (number(1,101) > (ch->skills[SKILL_CAMOUFLAGE].learned - gmod - hmod)) {
    LearnFromMistake(ch, SKILL_CAMOUFLAGE, 1); 
    return;
  }

  MakeAffect(ch, ch, SPELL_TYPE_SPELL,
	     SKILL_CAMOUFLAGE, 0, APPLY_NONE, AFF_HIDE,
	     0, 4, FALSE, FALSE, FALSE, do_camouflage, NULL);

}

void do_craft(struct char_data *ch, char *arg, int cmd)
{
  char buf[40];

  one_argument(arg,buf);

  if(!buf) {
    send_to_char("What craft? Have you been neglecting your thorazine lately?\n\r",ch);
    return;
  }

  if (!str_cmp(buf, "arrow")) 
    do_fletchery(ch,arg,cmd);
  else if (!str_cmp(buf, "bow"))
    do_bowyery(ch,arg,cmd);
  else {
    send_to_char("C'mon chief, select between: arrow & bow.\n\r",ch);
    return;
  }

}   



void craft_proc(event_t* e, long now)
{
    craft_event*	event = (craft_event*) e;
    craft_stage*	stage = event->stage;
    struct char_data*	ch;

    if(!(ch = FindChar(event->player)))
    {
	extract_obj(event->result);
	event_free(e);
	return;
    }
    
    if(now)			// called from event code
    {
	if(number(1, 100) < ch->skills[stage->skill].learned)
	{
	    send_to_char(stage->succ_to_char, ch);
	    act(stage->succ_to_room, TRUE, ch, 0, 0, TO_ROOM);

	    stage = ++event->stage; // next stage
	    
	    if(!stage->skill)	// done?
	    {
		obj_to_char(event->result, ch);
		return;
	    }
	}
	else
	{
	    send_to_char(stage->fail_to_char, ch);
	    act(stage->fail_to_room, TRUE, ch, 0, 0, TO_ROOM);
	    LearnFromMistake(ch, stage->skill, 0);

	    ch->timers[CRAFT_TIMER] = 0;
	    extract_obj(event->result);
	    event_free(e);
	}
    }

    start_craft(event, ch, stage, event->result);
}

void start_craft(craft_event*	event,
		 struct char_data* ch, 
		 craft_stage* stage, 
		 struct obj_data* result)
{
    if(!event)
    {
	CREATE(event, craft_event, 1);
	event->player = ch->myIdent;
	event->stage = stage;
	event->result = result;
	ch->timers[CRAFT_TIMER] = (event_t*) event;
    }
    
    if(stage->mana)
    {
	if(stage->mana > GET_MANA(ch))
	{
	    send_to_char("You don't have the energy to finish", ch);

	    ch->timers[CRAFT_TIMER] = 0;
	    extract_obj(event->result);
	    event_free((event_t*) event);
	}
	use_mana(ch, stage->mana);
    }

    send_to_char(stage->start_to_char, ch);
    act(stage->start_to_room, TRUE, ch, 0, 0, TO_ROOM);
    
    WAIT_STATE(ch, stage->duration + 1);
    event_queue_pulse((event_t*) event, next_pulse(stage->duration),
		      craft_proc, NULL);
}


void do_fletchery(struct char_data *ch, char *argument, int command)
{
    static craft_stage	fletchery_stages[] =
    {
	{
	    PULSE_VIOLENCE * 2,	SKILL_FLETCHERY,	10,

	    "You look for something sturdy with which to make arrows.\n\r",
	    "$n begins looking carefully at the surrounding trees",

	    "You can't seem to find anything sturdy enough.\n\r",
	    "$n grunts and places $s hands on $s hips in exasperation.",

	    "You find an acceptable branch and begin crafting your arrow.\n\r",
	    "$n picks a long, slender branch and begins crafting $s arrow."
	    },
	{
	    PULSE_VIOLENCE,		SKILL_FLETCHERY,	10,

	    "You try to attach the fletching to the shaft...\n\r",
	    "$n begins binding the fletching to the shaft...",

	    "You break your carefully picked shaft.\n\r",
	    "$n breaks the shaft, and throws the broken stick to the ground.",

	    "You craft a fine arrow.\n\r",
	    "$n smoothes the feathers and inspects $s newly made arrow."
	    },
	{
	    0,			0,			0
	    }
    };

    struct obj_data *obj;

    if (!can_do(ch, SKILL_FLETCHERY, FALSE))
	return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) 
    {
	send_to_char("You think you'd have better luck in a forest.\n\r", ch);
	return;
    }

    /* Let's force the people to have "components" for the arrow */
    if (!(obj = ch->equipment[WEAR_OFFHAND]) || ObjVnum(obj) != 6658)
    {
	send_to_char("You need to hold some feathers to make arrows.\n\r",ch);
	return;
    }
  
    extract_obj(obj);

    /* build the final result */
    if(!(obj = make_object(6659, VIRTUAL)))
    {
	log("Serious screwup in do_fletchery");
	return; 
    }

    obj->cost_per_day = GET_MAX_LEVEL(ch);
    obj->cost = GET_MAX_LEVEL(ch);
    obj->value[0] = 70 - 
	GET_MAX_LEVEL(ch) * ch->skills[SKILL_FLETCHERY].learned / 100;
    obj->value[1] = 3 +
	GET_MAX_LEVEL(ch) * ch->skills[SKILL_FLETCHERY].learned / 1000;
    obj->value[2] = obj->value[1];
    obj->value[3] = 1;

    // drag out the actual construction
    start_craft(0, ch, fletchery_stages, obj);
}

void do_bowyery(struct char_data *ch, char *argument, int command)
{
    static craft_stage	bow_stages[] = 
    {
	{
	    PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

	    "You begin to search for an appropriate tree.\n\r",
	    "$n begins searching through the woods for something.",

	    "You can't seem to find an appropriate tree.\n\r",
	    "$n stomps around in disgust.",

	    "You carefully look around and pick out an appropriate limb.\n\r",
	    "$n slides $s hands carefully cuts a long limb from its trunk."
	},

	{
	    PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

	    "You begin bending the wood into the proper shape...\n\r",
	    "$n carefully wets the wood and begins bending it.",

	    "The wood shatters into splinters!\n\r",
	    "$n gasps in suprise as the limb suddenly shatters!",
	    
	    "You slowly bend the limb into the proper shape.\n\r",
	    "$n smiles broadly as they bend the limb into the proper shape."
	    },
      
	{
	    PULSE_VIOLENCE,	SKILL_BOWYERY,		10,

	    "You take a length of catgut and begin stringing the bow...\n\r",
	    "$n takes a length of catgut and begins stringing the bow.",

	    "The string snaps and the bow is ruined!\n\r",
	    "The string suddenly snaps and the bow is ruined!",

	    "You carefully string the bow and admire your craftsmanship!\n\r",
	    "$n slowly runs $s hands over the bow, feeling its quality."
	},
	{
	    0,			0,			0
	    }
    };
    struct obj_data *obj;

    if (!can_do(ch, SKILL_BOWYERY, FALSE))
	return;

    if (real_roomp(ch->in_room)->sector_type != SECT_FOREST) 
    {
	send_to_char("What are you going to do, make a bow out of stone?\n\r", 
		     ch);
	return;
    }

    if(!(obj = make_object(6657, VIRTUAL)))
    {
	log("Serious screwup in do_bowyery.");
	return;
    }

    obj->cost_per_day = GET_MAX_LEVEL(ch) * 100;
    obj->value[0] = GET_STR(ch);
    obj->value[1] = MIN(GET_STR(ch),
			GET_MAX_LEVEL(ch) * ch->skills[SKILL_BOWYERY].learned
			/ 500);
    obj->value[2] = obj->value[1];
    obj->value[3] = 1;

    obj->weight = 7 + number(1, 3);

    start_craft(0, ch, bow_stages, obj);
}  


void do_stun(struct char_data *ch, char *argument, int command)
{
  struct char_data *target;
  int x,num;

  if (!can_do(ch, SKILL_STUN, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_STUN)))
    return;

  if (GET_MOVE(ch) < 20)
  {
    send_to_char ("You're too exhausted to attempt stunning anyone.\n\r",ch);
    return;
  }

  use_move(ch, 20);

  if(NewSkillSave(ch, target, SKILL_STUN, 0, IMM_HOLD))
  {
    act("You fail to stun $N.",
	TRUE,ch,0,target,TO_CHAR);
    act("$n tries to stun $N!",TRUE,ch,0,target,TO_ROOM);
    if(IS_PC(target))
      act ("$n tries to stun you!",TRUE,ch,0,target,TO_VICT);
    LearnFromMistake(ch, SKILL_STUN, 0);
  } else {
    x = number (1,3);

    if (!ch->equipment[WEAR_ONHAND])
    {
       act("You drive your fists into $N's head, stunning $M!",TRUE,ch,0,target,TO_CHAR);
       act("$n drives $s fists into $N's head, stunning $M!",TRUE,ch,0,target,TO_ROOM);
       act("$n smashes your face in with a wicked blow to the head, stunning you!",TRUE,ch,0,target,TO_VICT);
    }
    else if ( (ch->equipment[WEAR_ONHAND]->value[3]==11) ||
              (ch->equipment[WEAR_ONHAND]->value[3]==1)  ||
              (ch->equipment[WEAR_ONHAND]->value[3]==10)  )
    {
      switch (x)
      {
        case 1:
          act("You lunge forward and stun $N by stabbing $M in the eye!",TRUE,ch,0,target,TO_CHAR);
          act("$n lunges forward and stuns $N by stabbing $M in the eye!",TRUE,ch,0,target,TO_ROOM);
          act("$n lunges forward and stuns you by stabbing you in the eye!",TRUE,ch,0,target,TO_VICT);
          if(number(1, 2) == 1) {
            SET_BIT(target->affected_by, AFF_BLIND);
            act("$N was blinded by your strike!",TRUE,ch,0,target,TO_CHAR);
            act("$N suddenly grabs $S now bleeding eye!",TRUE,ch,0,target,TO_ROOM);
            do_action(target,"",32);
          }
          break;
        case 2:
          act("With a lightning fast strike, you stun $N with a stab to their groin!",TRUE,ch,0,target,TO_CHAR);
          act("$n suddenly lashes out at $N's groin and stuns $M with a wicked strike!",TRUE,ch,0,target,TO_ROOM);
          act("Suddenly your mind is filled with pain as $n delivers a wicked strike to your groin!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",32);
          break;
        default:
          act("You deliver a nasty strike to $N's torso, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$n delivers a wicked strike to $N's torso, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("Your mind is filled with pain as $n delivers you a wicked strike!",TRUE,ch,0,target,TO_VICT);
          break;
      }
    }
    else if ( (ch->equipment[WEAR_ONHAND]->value[3]==2) ||
              (ch->equipment[WEAR_ONHAND]->value[3]==3) ||
              (ch->equipment[WEAR_ONHAND]->value[3]==5) ||
              (ch->equipment[WEAR_ONHAND]->value[3]==8) ||
              (ch->equipment[WEAR_ONHAND]->value[3]==9) )
    {
      switch (x)
      {
        case 1:
          act("You smash $N with the flat of your weapon, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$n smashes $N with the flat of their weapon, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("$n smashes you with the flat of their weapon, stunning you!",TRUE,ch,0,target,TO_VICT);
          break;
        case 2:
          
          act("$N is stunned by your wicked slash to $S face!",TRUE,ch,0,target,TO_CHAR);
          act("$n suddenly delivers a wicked slash to $N face!",TRUE,ch,0,target,TO_ROOM);
          act("Your mind is filled with pain as $n delivers a wicked slash to your face!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",32);
          break;
        default:
          act("$N writhes in pain as $n stuns them with a slash to the knee!",TRUE,ch,0,target,TO_ROOM);
          act("$N writhes in pain as you stun them with a slash to the knee!",TRUE,ch,0,target,TO_CHAR);
          act("$n slashes at your knee, stunning you in pain!",TRUE,ch,0,target,TO_VICT);
          break;
      }
    }
    else
    {
      switch (x)
      {
        case 1:
          act("You bring your weapon down on $N's head, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$n suddenly smashes $N over the head, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("$n smashes you over the head, stunning you!",TRUE,ch,0,target,TO_VICT);
          break;
        case 2:
          act("$N's eyes flare with pain as you crush their leg, stunning $M!",TRUE,ch,0,target,TO_CHAR);
          act("$N's eyes widen in pain as $n crushes their leg, stunning $M!",TRUE,ch,0,target,TO_ROOM);
          act("Your eyes widen in pain as $n crushes your leg!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",272);
          break;
        default:
          act("$N staggers as you deliver a tremendous blow to $S torso!",TRUE,ch,0,target,TO_CHAR);
          act("$n hammers $N's torso with a tremendous blow, stunning $S!",TRUE,ch,0,target,TO_ROOM);
          act("$n spanks you so hard that you are stunned in ectasy!",TRUE,ch,0,target,TO_VICT);
          do_action(target,"",274);
          break;
      }
    }

    stop_fighting(target);
    if(!IS_PC(target))
      AddHated(target, ch);
    stun_opponent(ch, target, SKILL_STUN, -4);
    GET_POS(target) = POSITION_STUNNED;
  }

  if(!ch->fighting )
    set_fighting (ch,target);
}
 
void do_animal_friendship(struct char_data *ch, char *argument,int command)
{
  struct char_data *target;

  if (!can_do(ch, SKILL_ANIMAL_FRIENDSHIP, FALSE))
    return;

  if (!(target=set_target(ch, argument, SKILL_ANIMAL_FRIENDSHIP)))
    return;

  if (circle_follow(target, ch)) {
    send_to_char("Sorry, following in circles can not be allowed.\n\r", ch);
    return;
  }

  if(!CountFollowers(ch))
    return;

  if (!IsAnimal(target))
  {
    send_to_char ("Sorry, that's not an animal.\n\r",ch);
    return;
  }

  if (GET_POS(target)<=POSITION_SLEEPING) {
    send_to_char("They are not paying any attention to you.\n\r", ch);
    return;
  }

  if (GET_MAX_LEVEL(ch)<GET_MAX_LEVEL(target)) {
    send_to_char ("This beast is too powerful for you to befriend!\n\r",ch);
    return;
  }

  if (IS_AFFECTED(target,AFF_CHARM)) {
    send_to_char ("That creature is already someone's friend!\n\r",ch);
    return;
  }
 
  if(NewSkillSave(ch, target, SKILL_ANIMAL_FRIENDSHIP, 0, IMM_CHARM))
  {
    charge_mana(ch, SKILL_ANIMAL_FRIENDSHIP, FALSE);
    if(!NewSkillSave(target, ch, 0, 0, 0))
    {
      act ("You try to make friends with $N but get attacked for your efforts!",TRUE,ch,0,target,TO_CHAR);
      act ("$n puts out $s hands to make friends with $N but gets attacked!",TRUE,ch,0,target,TO_ROOM);
      AddHated(target, ch);
      if (!target->fighting)
      {
	  SetCharFighting(ch, target);
	  SetVictFighting(ch, target);
      }
    } else {
      act ("You try to make friends with $N but are unsuccesful.",TRUE,ch,0,target,TO_CHAR);
      act ("$n puts out $s hands to make friends with $N but is unsuccesful.",TRUE,ch,0,target,TO_ROOM);
    }
    LearnFromMistake(ch, SKILL_ANIMAL_FRIENDSHIP, 0); /* No pain...heh */
    WAIT_STATE(ch, PULSE_VIOLENCE*2);
    return;
  }  

  charge_mana(ch, SKILL_ANIMAL_FRIENDSHIP, TRUE);
  act ("You make friends with $N!",TRUE,ch,0,target,TO_CHAR);
  act ("$n puts out $s hands to make friends with $N and is successful!",TRUE,ch,0,target,TO_ROOM);
 
  if (target->master)
    stop_follower(target, NULL, 0);

  add_follower (target,ch);
  fix_mob_bits (target);
  SET_BIT(target->affected_by, AFF_CHARM);

  WAIT_STATE(ch,PULSE_VIOLENCE*2);
}

void do_track(struct char_data *ch, char *argument, int cmd)
{
    char name[MAX_INPUT_LENGTH], buf[MAX_INPUT_LENGTH];
    int dist;
    int flags;
    
    if(NOTRACK)
    {
	send_to_char("Sorry, tracking is disabled. Try again after reboot.\n\r",ch);
	return;
    }

    only_argument(argument, name);

    if(!get_char(name))
    {
	send_to_char("You are unable to find traces of one.\n\r", ch);
	return;
    }

    if(!IS_LIGHT(ch->in_room) && !IS_AFFECTED(ch, AFF_TRUE_SIGHT) && !IS_AFFECTED(ch, AFF_GREAT_SIGHT))
    {
	send_to_char("It's much too dark in here to track...\n\r", ch);
	return;
    }
    
    if (GET_MAX_LEVEL(ch) >= IMMORTAL)
	dist = MAX_ROOMS;
    else if (affected_by_spell(ch, SPELL_MINOR_TRACK))
	dist = GET_MAX_LEVEL(ch) * 50;
    else if (affected_by_spell(ch, SPELL_MAJOR_TRACK))
	dist = GET_MAX_LEVEL(ch) * 100;
    else
    {
	if (!ch->skills)
	    dist = 10;
	else
	    dist = ch->skills[SKILL_HUNT].learned;

	if (IS_SET(ch->clss, CLASS_THIEF))
	    dist *= 3;
	else if (IS_SET(ch->clss, CLASS_RANGER))
	    dist *= 10;
	else if (IS_SET(ch->clss, CLASS_WARRIOR))
	    dist *= 2;
	else if (IS_SET(ch->clss, CLASS_MAGIC_USER))
	    dist += GET_LEVEL(ch, MAGE_LEVEL_IND);
	else if (IS_SET(ch->clss, CLASS_DRUID))
	    dist *= 2;
	
	switch(GET_RACE(ch)){
	case RACE_HALFELF:
	    dist = dist * 3 / 2;
	    break;
	case RACE_ELF:
	    dist *= 2;		/* even better */
	    break;
	case RACE_UNDERWORLD:
	    dist = MAX_ROOMS;	/* as good as can be */
	    break;
	default:
	    break;
	}
    }
  
    /* Lets give them penalties for bad weather - Rob */
    if(OUTSIDE(ch) && weather_info.sky >= SKY_RAINING && IS_PC(ch)) {
      switch(weather_info.sky) {
      case SKY_RAINING:
        dist /= 5;
        break;
      case SKY_LIGHTNING:
        dist /= 10;
        break;
      default:
        break;
      }
      send_to_char("The horrible weather blurs the marks on the ground.\n\r", ch);
    } 

    flags = ((GET_MAX_LEVEL(ch) >= MIN_GLOB_TRACK_LEV) ||
	     affected_by_spell(ch, SPELL_MINOR_TRACK) ||
	     affected_by_spell(ch, SPELL_MAJOR_TRACK)) & HUNT_GLOBAL;
    
    ch->hunt_info =
	path_to_name(ch->in_room, name, dist, flags | HUNT_THRU_DOORS);

    if (ch->hunt_info && IS_AFFECTED(ch->hunt_info->victim, AFF_SNEAK) &&
       !IS_IMMORTAL(ch))
    {
        path_kill (ch->hunt_info);
        ch->hunt_info = NULL;
    }

    if(!ch->hunt_info)
    {
	send_to_char("You are unable to find traces of one.\n\r", ch);
	LearnFromMistake(ch, SKILL_HUNT, 0);
    }
    else
    {
       if(IsHumanoid(ch->hunt_info->victim))
	sprintf(buf, "You see a faint trail of footprints leading %s\n\r",
		dirs[path_dir(ch->in_room, ch->hunt_info)]);
       else if(IsOoze(ch->hunt_info->victim))
              sprintf(buf, "You notice a faint slime trail leading %s\n\r",
                      dirs[path_dir(ch->in_room, ch->hunt_info)]);
       else
           sprintf(buf, "You notice a faint trail leading %s\n\r",
                   dirs[path_dir(ch->in_room, ch->hunt_info)]);
	send_to_char(buf,ch);
    }

    WAIT_STATE(ch, PULSE_VIOLENCE*1);
}

int track(struct char_data *ch)
{
    char buf[256];
    struct char_data* vict;
    int code;
    
    if(!ch)
	return -1;

    if(!ch->hunt_info)
	return -1;

    vict = ch->hunt_info->victim;
    
    if (vict ? ch->in_room == vict->in_room
	: ch->in_room == ch->hunt_info->dest)
    {
	send_to_char("##You have found your target!\n\r",ch);
    killtrack:
	if(ch->hunt_info)
	{
	    path_kill(ch->hunt_info);
	    ch->hunt_info = 0;
	}
	return -1;
    }

    if((code = path_dir(ch->in_room, ch->hunt_info)) == -1)
    {
	send_to_char("##You have lost the trail.\n\r",ch);
	goto killtrack;
    }

    if(vict)
    {
	if(IsHumanoid(vict))
	    sprintf(buf, "##You see a faint trail of footprints to the %s\n\r",
		    dirs[code]);
	else if(IsOoze(vict))
	    sprintf(buf, "##You see a faint slime trail to the %s\n\r",
		    dirs[code]);
	else
	    sprintf(buf, "##You see a faint trail to the %s\n\r",
		    dirs[code]);
	send_to_char(buf, ch);
    }

    return code;
}


int go_direction(struct char_data *ch, int dir, int tracking)
{
    struct room_data *rp = real_roomp(ch->in_room);
    struct room_data *new_room;
    
    if (ch->fighting)
	return 0;
    if (!IS_PC(ch))
    {
	new_room=real_roomp(rp->dir_option[dir]->to_room);
	if(!tracking)
	{
	    if(IS_SET(new_room->room_flags, NO_MOB))
		return 0;
	}
	if(IS_SET(ch->mob_act, ACT_STAY_ZONE) &&
	   new_room->zone != rp->zone)
	    return 0;
    }
    if (!IS_SET(EXIT(rp,dir)->exit_info, EX_CLOSED))
    {
	do_move(ch, "", dir+1);
	return 1;
    }
    else if ( IsHumanoid(ch) && !IS_SET(EXIT(rp,dir)->exit_info, EX_LOCKED) )
    {
	open_door(ch, dir);
	return 1;
    }
    return 0;
}


