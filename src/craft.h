#ifndef CRAFT_H
#define CRAFT_H

/*
 * Copr. 1997-9 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/14 05:02:43 $
*  $Revision: 1.15.4.1 $
 */

#include "db.h"
#include "events.h"

class craft_stage {
public:
    int			duration;
    int			skill;
    int			mana;
    const char*		start_to_char;
    const char*		start_to_room;
    const char*		fail_to_char;
    const char*		fail_to_room;
    const char*		succ_to_char;
    const char*		succ_to_room;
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
    GAMEDATA		m_player;
    craft_stage*	m_stage;
};

void start_craft(craft_event*	event,
                 char_data* ch,
                 craft_stage* stage,
                 void (*proc)(craft_event* event, int success),
                 void* extra);
void abort_craft(char_data* ch);

// things that can be created with the "craft" command
class craft_types_t {
public:
    const char*	name;
    void	(*proc)(char_data* ch, const craft_types_t* details);
    dword	object;
};

void	craft_bow(char_data* ch, const craft_types_t* details);
void	craft_arrow(char_data* ch, const craft_types_t* details);
void	craft_instrument(char_data* ch, const craft_types_t* details);

#endif
