#ifndef CRAFT_H
#define CRAFT_H

/*
 * Copr. 1997-9 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:57 $
*  $Revision: 1.12 $
 */

#include "db.h"
#include "events.h"

struct craft_stage {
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

class craft_event : public event_t {
public:
    craft_event(char_data* player, craft_stage* stage);
    virtual		~craft_event(void);

    void		process(int when);
    virtual void	complete(bool success) = 0;
    void		requeue(void);

    char_data*		player(void) const	{
        return FindChar(m_player);
    }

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

// things that can be created with the "craft" command
struct craft_types_t {
    char*	name;
    void	(*proc)(char_data* ch, const craft_types_t* details);
    dword	object;
};

void	craft_bow(char_data* ch, const craft_types_t* details);
void	craft_arrow(char_data* ch, const craft_types_t* details);
void	craft_instrument(char_data* ch, const craft_types_t* details);

#endif
