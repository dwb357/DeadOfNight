/*
*  $Author: dwb $
*  $Date: 1995/11/13 22:00:56 $
*  $Revision: 1.3 $
*/

int mana_gain(struct char_data* ch);
int hit_gain(struct char_data* ch);
int move_gain(struct char_data* ch);
void gain_condition(struct char_data* ch, int condition, int value);
void start_eating(struct char_data* ch);

enum {
    updateHP = 1,
    updateMana = 2,
    updateMove = 4,

    updateAll = updateHP + updateMana + updateMove
    };

void update_regens(struct char_data* ch, int which);

