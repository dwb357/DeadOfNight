#ifndef CRAFT_H
#define CRAFT_H

#include "db.h"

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
    int			hide;
};

class craft_event : public event_t
{
public:
    craft_event(char_data* player, craft_stage* stage);
    ~craft_event(void);

    void		process(int when);
    virtual void	complete(bool success) = 0;
    void		requeue(void);

    char_data*		player(void) const	{ return FindChar(m_player); }

protected:
    CHARACTER		m_player;
    craft_stage*	m_stage;
};

void start_craft(craft_event*	event,
		 struct char_data* ch, 
		 craft_stage* stage, 
		 void (*proc)(craft_event* event, int success),
		 void* extra);
void abort_craft(struct char_data* ch);

#endif
