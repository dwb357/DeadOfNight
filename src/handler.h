/* ************************************************************************
*  file: handler.h , Handler module.                      Part of DIKUMUD *
*  Usage: Various routines for moving about objects/players               *
*
*  $Author: dwb $
*  $Date: 1996/02/22 03:28:45 $
*  $Revision: 1.5 $
************************************************************************* */

/* handling the affected-structures */
void AddAffects(struct char_data* ch, struct obj_data* o);

void affect_modify(struct char_data *ch, byte loc, long mod, long bitv, bool add);
struct affected_type* affect_to_char(struct char_data *ch,
				     struct affected_type *af,
				     event_func func);
void affect_remove( struct char_data *ch, struct affected_type *af );
void affect_from_char( struct char_data *ch, short skill);
void bit_affect_from_char(struct char_data* ch, long bits);
bool affected_by_spell( struct char_data *ch, short skill );
struct affected_type* affect_join(struct char_data *ch,
				  struct affected_type *af,
				  bool avg_dur, bool avg_mod );
void affect_remove_all(struct char_data* ch);

/* ******** objects *********** */

void equip_char(struct char_data *ch, struct obj_data *obj, int pos);

void extract_char(struct char_data *ch);

int GiveMinStrToWield(struct obj_data* obj, struct char_data*ch);
int apply_ac(struct char_data *ch, int eq_pos);
void equip_align_update(struct char_data *ch);
int equip_align_fail(struct char_data *ch, struct obj_data *obj);
void update_speed(struct char_data* ch);

typedef struct
{
    event_t			event;
    struct affected_type*	affect;
} AffectTimer;
