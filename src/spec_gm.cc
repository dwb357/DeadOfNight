/*
 * Copr. 1995 David W. Berry -- All Rights Reserved
 *
 *  $Author: dwb $
 *  $Date: 1998/08/04 05:07:13 $
 *  $Revision: 1.22 $
 */

#include "config.h"

#include "structs.h"
#include "db.h"
#include "comm.h"
#include "find.h"
#include "spec.h"
#include "spells.h"
#include "util_str.h"
#include "constants.h"
#include "utility.h"
#include "multiclass.h"
#include "act.h"
#include "util_num.h"
#include "utils.h"
#include "util_mem.h"
#include "engine.h"
#include "hero.h"
#include "channels.h"
#include "sblock.h"

#include <vector>
#include <stack.h>

void ShowPracs(struct char_data* ch, int max, int clss);
void PracSpell(struct char_data* ch, int max, int clss, char* arg);
int GainLevel(struct char_data *ch, int clss, struct char_data* mast);

class skill_sorter
{
public:
    skill_sorter(void)		{ mClss = 0;    }

    void set_class(int iClss)	{ mClss = iClss; }

    bool operator()(const spell_info*& a, const spell_info*& b) const {
	if(a->type() < b->type())
	    return false;
	else if(a->type() > b->type())
	    return true;
	else
	    return a->min_level[mClss] > b->min_level[mClss];
    }

private:
    int mClss;
};

class sorted_skills :
    public priority_queue< vector<spell_info*>, skill_sorter>
{
public:
    sorted_skills(int clss, int max = -1) {
	spell_info*		spell;
	spell_info::iterator	it;

	comp.set_class(clss);

	for(it = spell_info::begin() ; it != spell_info::end() ; ++it)
	{
	    spell = (*it).second;
	
	    if(!spell->min_level[clss])
		continue;

	    if(max == -1 || spell->min_level[clss] <= max)
		push(spell);
	}
    }
};

/*************************/
/*** Guildmaster procs ***/
/*************************/

int GuildMaster(struct char_data* mast, struct char_data* ch,
		OccurType type, int cmd, char* arg, int clss,
		int fight[][MAX_SET_SIZE], int peace[][MAX_SET_SIZE])
{
    switch(type)
    {
    case occurCreate:
	init_atts(mast, 100, 100);
	init_skills(mast, clss);
	return TRUE;

    case occurIdle:
	return do_abilities(mast, NULL, fight, peace);

    case occurCombat:
    case occurFume:
	return do_abilities(mast, ch, fight, peace);
	
    case occurCommand:
	{
	    int	mask = 1 << clss;
	    int max = GET_LEVEL(mast, clss);

	    if(cmd != 243 && cmd != 170 && cmd != 164)
		return FALSE;
    
	    if(!mast ||
	       check_soundproof(ch) ||
	       !ch->skills ||
	       !HasClass(ch, mask))
		return FALSE;

	    if(!HasClass(mast, mask))
		max = GET_MAX_LEVEL(mast);

	    if(max < 50)
		max -= 10;
	    else
		max = 127;
	    
	    switch(cmd)
	    {
	    case 243:		/* gain */
		if(GET_LEVEL(ch, clss) <= max)
		    GainLevel(ch, clss, mast);
		else
		    send_to_char("I cannot train you.\n\r", ch);
		break;

	    case 170:
	    case 164:		/* practice */
		while(*arg && *arg == ' ')
		    arg++;
		if(!*arg)
		    ShowPracs(ch, max, clss);
		else
		    PracSpell(ch, max, clss, arg);
		break;
	    }
	    return TRUE;
	}
	break;
    }
    
    return FALSE;
}

int GainLevel(struct char_data *ch, int clss, struct char_data* mast)
{
    int temp;
    
    if (IS_NPC(ch)) {
        send_to_char("Perhaps you should return to your original form first.\n\r", ch);
	return (FALSE);
    }

    temp = GET_LEVEL(ch, clss) + 1;
    temp = EXP_TO_LEVEL(ch, temp);

    if (GET_EXP(ch) < temp)
    {
	send_to_char("You haven't got enough experience!\n\r",ch);
	return FALSE;
    }
    
    GET_EXP(ch) -= temp;

    send_to_char("You raise a level\n\r", ch);
    advance_level(ch, clss);

    {
	char	buf[256];
	sprintf(buf, "%s, congratulations on your advancement!",
		GET_NAME(ch));
	do_comm(mast, buf, 416);
    }
    
    add_char_to_hero_list(ch);

    do_save(ch, "", 0);

    return TRUE;
}

void ShowPracs(struct char_data* ch, int max, int clss)
{
    int told;
    int level = GET_LEVEL(ch, clss);

    if(level < max)
	max = level;

    print_ch(ch, "You have got %d practice sessions left.\n\r\n\r",
	     ch->spells_to_learn);
    
    sorted_skills	skills(clss, max);
    spell_info*		spell;

    if(!skills.empty() && skills.top()->type() == SPELL_TYPE_SPELL)
    {
	send_to_char("You can practice the following spells:\n\r", ch);
	do
	{
	    spell = skills.top();
	    skills.pop();
	    print_ch(ch,"[%d] %s (%s)\n\r",
		     spell->min_level[clss], spell->name,
		     how_good(ch->skills[spell->skill].learned));
	} while(!skills.empty() && skills.top()->type() == SPELL_TYPE_SPELL);
	send_to_char("\n\r", ch);
    }
    if(!skills.empty() && skills.top()->type() == SPELL_TYPE_SKILL)
    {
	send_to_char("You can practice the following skills:\n\r", ch);
	do
	{
	    spell = skills.top();
	    skills.pop();

	    print_ch(ch,"[%d] %s (%s)\n\r",
		     spell->min_level[clss], spell->name,
		     how_good(ch->skills[spell->skill].learned));
	} while(!skills.empty() && skills.top()->type() == SPELL_TYPE_SKILL);
	send_to_char("\n\r", ch);
    }
    if(!skills.empty() && skills.top()->type() == SPELL_TYPE_SONG)
    {
	send_to_char("You can practice the following skills:\n\r", ch);
	do
	{
	    spell = skills.top();
	    skills.pop();

	    print_ch(ch,"[%d] %s (%s)\n\r",
		     spell->min_level[clss], spell->name,
		     how_good(ch->skills[spell->skill].learned));
	} while(!skills.empty() && skills.top()->type() == SPELL_TYPE_SONG);
	send_to_char("\n\r", ch);
    }
}

void PracSpell(struct char_data* ch, int max, int clss, char* arg)
{
    struct spell_info* spell;
    int percent, number;
    
    if(IS_NPC(ch))
    {
	send_to_char("I don't teach monsters.\n\r", ch);
	return;
    }
    
    if(!(spell = locate_spell(arg, FALSE)) ||
       (spell->min_level[clss] > max) ||
       (spell->targets & TAR_NOTEACH))
    {
	send_to_char("I don't know of that skill\n\r", ch);
	return;
    }
    
    if(!spell->min_level[clss] ||
       spell->min_level[clss] > GET_LEVEL(ch, clss))
    {
	send_to_char("You don't know of that skill\n\r", ch);
	return;
    }

    if(ch->spells_to_learn <= 0)
    {
	send_to_char("You don't seem to be able to practice now.\n\r", ch);
	return;
    }

    number = spell->skill;
    
    /* Certain skills and spells may only be learned in the guild */
    max = (spell->targets & TAR_SKILL) ? MaxSkill : MaxSpell;
    max -= RacialLearnModifier(ch, number);

    if(ch->skills[number].learned >= max)
    { 
        send_to_char("I can teach you no more, you are as learned as can be.\n\r", ch);
        return;
    }

    send_to_char("You practice a while...\n\r", ch);
    ch->spells_to_learn--;

    percent = ch->skills[number].learned + int_app[GET_INT(ch)].learn;
    ch->skills[number].learned = min(max, percent);
    
    if (ch->skills[number].learned >= max)
	send_to_char("You are now learned in this area.\n\r", ch);
}

/*** smart procs for guildmasters ***/

int mage_guildmasters(struct char_data *targ, struct char_data *ch, 
		      OccurType type, int cmd, const void *arg,
		      SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = { 
	{SPELL_ICE_STORM, SPELL_CHAIN_ELECTROCUTION, SPELL_ACID_RAIN,
	 SPELL_LAVA_STORM, 0},
	{SPELL_DISPEL_MAGIC, 0},
	{SPELL_ELECTRIC_FIRE, SPELL_ACID_BLAST, SPELL_FIREBALL,
	 SPELL_FROST_CLOUD, 0},
	{SPELL_CHILL_TOUCH, SPELL_BURNING_HANDS, SPELL_SHOCKING_GRASP,
	 SPELL_ENERGY_DRAIN, SPELL_ELECTROCUTE, SPELL_FIRE_WIND,
	 SPELL_FLAMESTRIKE, 0},
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{SPELL_FIRESHIELD, SPELL_STONE_FIST, 0},
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       MAGE_LEVEL_IND, fight, peace);
}

int cleric_guildmasters(struct char_data *targ, struct char_data *ch,
			OccurType type, int cmd, const void *arg,
			SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = { 
	{SPELL_POISON_GAS, 0},
	{SPELL_DISPEL_MAGIC, 0},
	{SPELL_HARMFUL_TOUCH, SPELL_WITHER, SPELL_RUPTURE, SPELL_IMPLODE,
	 SPELL_DISINTEGRATE, 0}, 
	{SPELL_PARALYSIS, SPELL_WEAKNESS, SPELL_BLINDNESS, SPELL_POISON,
	 SPELL_CURSE, 0},
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{SPELL_SANCTUARY, 0},
	{SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS,
	 SPELL_CURE_CRITIC, SPELL_HEAL, SPELL_REMOVE_CURSE, 0},
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       CLERIC_LEVEL_IND, fight, peace);
}

int thief_guildmasters (struct char_data *targ, struct char_data *ch,
			OccurType type, int cmd, const void *arg,
			SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = {
	{SKILL_BACKSTAB, SKILL_CIRCLE, 0},
	{SKILL_DISARM, SKILL_KICK, 0},
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{SKILL_HIDE, SKILL_SNEAK, 0},
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       THIEF_LEVEL_IND, fight, peace);
}

int warrior_guildmasters (struct char_data *targ, struct char_data *ch,
			  OccurType type, int cmd, const void *arg,
			  SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = {
	{SKILL_BERSERK, 0},
	{SKILL_BASH, SKILL_KICK, SKILL_DISARM, 0}, 
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       WARRIOR_LEVEL_IND, fight, peace);
}

int paladin_guildmasters(struct char_data *targ, struct char_data *ch,
			 OccurType type, int cmd, const void *arg,
			 SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = {
	{SKILL_BASH, SKILL_KICK, SKILL_HOLY_WARCRY, SKILL_DISARM, 0},
	{SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_CRITIC,
	 SPELL_CURE_SERIOUS, SKILL_LAY_ON_HANDS, 0},  
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{SPELL_REMOVE_POISON, SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS,
	 SPELL_CURE_CRITIC, SKILL_LAY_ON_HANDS, 0}, 
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       PALADIN_LEVEL_IND, fight, peace);
}

int druid_guildmasters (struct char_data *targ, struct char_data *ch,
			OccurType type, int cmd, const void *arg,
			SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = {
	{SPELL_CREEPING_DOOM, SPELL_GEYSER, SPELL_EARTHQUAKE,
	 SPELL_WIND_STORM, 0}, 
	{SPELL_CALL_LIGHTNING, SPELL_THORN, SPELL_VINE, SPELL_SUNRAY,
	 SPELL_FAERIE_FIRE, SPELL_ANSUM, 0},  
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{SKILL_CAMOUFLAGE, 0},
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       DRUID_LEVEL_IND, fight, peace);
}

int psi_guildmasters (struct char_data *targ, struct char_data *ch,
		      OccurType type, int cmd, const void *arg,
		      SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = {
	{SKILL_PSIONIC_BLAST, SKILL_THOUGHT_THROW,
	 SPELL_FEAR, SKILL_PHANTASMAL, 0},  
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{SKILL_THOUGHT_FORTRESS, SKILL_SPELL_SHIELD,
	 SKILL_ILLUSIONARY_SHROUD, SKILL_INVIS, 0},
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       PSI_LEVEL_IND, fight, peace);
}

int ranger_guildmasters (struct char_data *targ, struct char_data *ch,
			 OccurType type, int cmd, const void *arg,
			 SpecialProc *sp)
{
    static int fight[][MAX_SET_SIZE] = {
	{SKILL_THRUST, SKILL_KICK, SPELL_WEB, SPELL_FAERIE_FIRE, 0},
	{0}
    };
    static int peace[][MAX_SET_SIZE] = {
	{SKILL_CAMOUFLAGE, 0},
	{0}
    };

    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       RANGER_LEVEL_IND, fight, peace);
}

int shifter_guildmasters (struct char_data *targ, struct char_data *ch,
			  OccurType type, int cmd, const void *arg,
			  SpecialProc *sp)
{
    return GuildMaster(targ, ch, type, cmd, (char *) arg,
		       SHIFTER_LEVEL_IND, NULL, NULL);
}


void do_practice(struct char_data *ch, char *arg, int cmd) 
{
    int clss;
    string_block sb;

    for ( ; isspace(*arg); arg++);
  
    if (!arg || (clss = WhichClass(*arg)) < 0)
    {
	send_to_char("Which class? Try <m|c|w|t|p|d|s|r|h>\n\r",ch);
	return;
    }
  
    sorted_skills	skills(clss);
    spell_info*		spell;

    if(!skills.empty() && skills.top()->type() == SPELL_TYPE_SPELL)
    {
	sb.printf("%ss have the following spells:\n", pc_class_types[clss]);
	sb.append("Level  Spell\n");

	do
	{
	    spell = skills.top();
	    skills.pop();

	    if (GET_LEVEL(ch, clss) && ch->skills)
		sb.printf("[%2d]   %-20s (%s)\n\r",
			  spell->min_level[clss], spell->name,
			  how_good(ch->skills[spell->skill].learned));
	    else
		sb.printf("[%2d]   %-20s\n\r",
			  spell->min_level[clss], spell->name);
	} while(!skills.empty() && skills.top()->type() == SPELL_TYPE_SPELL);

	sb.append("\n\r");
    }

    if(!skills.empty() && skills.top()->type() == SPELL_TYPE_SKILL)
    {
	sb.printf("%ss have the following skills:\n", pc_class_types[clss]);
	sb.append("Level  Skill\n");

	do
	{
	    spell = skills.top();
	    skills.pop();

	    if (GET_LEVEL(ch, clss) && ch->skills)
		sb.printf("[%2d]   %-20s (%s)\n\r",
			  spell->min_level[clss], spell->name,
			  how_good(ch->skills[spell->skill].learned));
	    else
		sb.printf("[%2d]   %-20s\n\r",
			  spell->min_level[clss], spell->name);
	} while(!skills.empty() && skills.top()->type() == SPELL_TYPE_SKILL);

	sb.append("\n\r");
    }

    if(!skills.empty() && skills.top()->type() == SPELL_TYPE_SONG)
    {
	sb.printf("%ss have the following songs:\n", pc_class_types[clss]);
	sb.append("Level  Song\n");

	do
	{
	    spell = skills.top();
	    skills.pop();

	    if (GET_LEVEL(ch, clss) && ch->skills)
		sb.printf("[%2d]   %-20s (%s)\n\r",
			  spell->min_level[clss], spell->name,
			  how_good(ch->skills[spell->skill].learned));
	    else
		sb.printf("[%2d]   %-20s\n\r",
			  spell->min_level[clss], spell->name);
	} while(!skills.empty() && skills.top()->type() == SPELL_TYPE_SONG);

	sb.append("\n\r");
    }

    sb.page_string(ch);
}

