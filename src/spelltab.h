#ifndef SPELLTAB_H
#define SPELLTAB_H

/*
*  $Author: dwb $
*  $Date: 1995/11/16 23:36:57 $
*  $Revision: 1.3 $
*/

typedef  void (*spell_proc)(byte level, struct char_data *ch, char *arg,
			    int type, struct char_data *tar_ch,
			    struct obj_data *tar_obj);

/* for Brian's ability engine */
typedef int  (*logic_proc)(struct char_data *ch, struct char_data *vict);
typedef void (*pre_call_proc)(struct char_data *ch, struct char_data *vict);

struct spell_info
{
    char*	name;
    short	number;
    byte	beats;
    dword	minimum_position;
    short	min_usesmana;
    spell_proc	spell_pointer;
    logic_proc	logic_pointer;
    pre_call_proc pre_call_pointer;
    int		targets;
    byte	min_level[MAX_LEVEL_IND + 1];
};

extern struct spell_info spell_list[];
extern struct spell_info* *spell_index;
extern short spell_count;

void assign_spell_pointers(void);
void kill_spell_pointers(void);
struct spell_info* locate_spell(char* name, int exact);
struct spell_info* spell_by_number(int);
char* spell_name(int);
bool spell_target(struct char_data* ch,
		  int bits, char* args,
		  struct char_data** tar_char, struct obj_data** tar_obj);
int CanLearn(struct char_data* ch, struct spell_info* spell);
#endif
