/*
*  $Author: thrytis $
*  $Date: 1995/04/29 08:09:09 $
*  $Revision: 2.30 $
*/

int mana_gain(struct char_data* ch);
int hit_gain(struct char_data* ch);
int move_gain(struct char_data* ch);
void gain_condition(struct char_data* ch, int condition, int value);
void give_regens(int pulse);
