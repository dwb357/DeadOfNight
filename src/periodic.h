/*
*  $Author: dwb $
*  $Date: 1995/05/02 19:39:48 $
*  $Revision: 1.2 $
*/

int mana_gain(struct char_data* ch);
int hit_gain(struct char_data* ch);
int move_gain(struct char_data* ch);
void gain_condition(struct char_data* ch, int condition, int value);
void give_regens(int pulse);
void start_eating(struct char_data* ch);
