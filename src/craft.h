#ifndef CRAFT_H
#define CRAFT_H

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
    void		(*proc)(craft_event* event, int success);
    void*		extra;
};

void start_craft(craft_event*	event,
		 struct char_data* ch, 
		 craft_stage* stage, 
		 void (*proc)(craft_event* event, int success),
		 void* extra);
void abort_craft(struct char_data* ch);

#endif
