#ifndef HANDLER_H
#define HANDLER_H

/* ************************************************************************
*  file: handler.h , Handler module.                      Part of DIKUMUD *
*  Usage: Various routines for moving about objects/players               *
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/22 06:23:25 $
*  $Revision: 1.25.4.1 $
************************************************************************* */

#include "events.h"
#include "db.h"
#include "structs.h"

/* handling the affected-structures */
void AddAffects(char_data* ch, obj_data* o);

void affect_from_char( char_data *ch, short skill);

void bit_affect_from_char(char_data* ch, long bits);
void bit_affect_from_room(room_data* ch, long bits);
bool affected_by_spell(game_data *ch, short skill );
void affect_remove_all(game_data* ch);
void enable_affects(game_data* ch, bool enable);

affected_type* find_affect(game_data* ch, short skill);

class affected_type : public event_t {
public:
    struct raw_affect {
        byte m_location;	/* Tells which ability to change(APPLY_XXX)*/
        dword m_modifier;	/* This is added to apropriate ability     */
        FLAGS m_bitvector;	/* Tells which bits to set (AFF_XXX)       */
    };

    // constructor
    affected_type(game_data* holder, game_data* caster,
                  int spell_type, word aff_type,
                  dword duration, int mana_cost,
                  ...);  //byte location, dword modifier, FLAGS bitvector,
    affected_type(game_data* holder, game_data* caster,
                  int spell_type, word aff_type,
                  dword duration, int mana_cost,
                  va_list affects);
    affected_type(game_data* holder, game_data* caster,
                  int spell_type, word aff_type,
                  dword duration, int mana_cost,
                  int count, raw_affect* affs);

    ~affected_type(void);

    // (un)apply us to a character
    void			apply(game_data* ch);
    void			remove(void);
    void			transfer(game_data* to, game_data* from = 0);

    // only for saving/restoring, unaffect us but don't take
    // us out of the list
    void			unaffect(void);
    void			affect(void);

    // stop paying mana
    void			abandon(void);

    // do periodic processing
    virtual void		process(int when);
    virtual void		pay_costs(void);
    virtual void		expire(void);

    // call-back routine for user notification and any custom
    // updates necessary
    virtual void		do_expire(void);
    virtual void		show_expire(void);

    // put us back in the queue at an appropriate time
    virtual void		requeue(void);

    word type() const		{
        return m_type;
    }
    dword duration() const	{
        return m_duration;
    }
    int count(void) const	{
        return m_count;
    }
    byte location(int i) const	{
        return m_affs[i].m_location;
    }
    dword modifier(int i) const	{
        return m_affs[i].m_modifier;
    }
    void modifier(int i, dword nval);
    FLAGS bitvector(int i) const {
        return m_affs[i].m_bitvector;
    }
    int mana_cost() const	{
        return m_mana_cost;
    }
    game_data* caster() const	{
        return game_data::FindGame(m_caster);
    }
    game_data* holder() const	{
        return game_data::FindGame(m_holder);
    }
    GAMEDATA caster_id() const	{
        return m_caster;
    }
    GAMEDATA holder_id() const	{
        return m_holder;
    }

private:
    void init(game_data* holder, game_data* caster,
              int spell_type, word aff_type,
              dword duration, int mana_cost);

protected:
    void set_affects(int count, raw_affect* affects);
    void set_affects(va_list affects);

    word m_type;		/* The type of spell that caused this      */
    dword m_duration;		/* For how long its effects will last      */

    int m_count;		// # of affects to apply
    raw_affect* m_affs;		// real affects
    int m_mana_cost;		/* cost per tick to maintain */
    GAMEDATA m_caster;		/* payer of said mana... */
    GAMEDATA m_holder;	/* who the affect is on */
};

/* ******** objects *********** */

void equip_char(char_data *ch, obj_data *obj, int pos);

void extract_char(char_data *ch);

int GiveMinStrToWield(obj_data* obj, char_data*ch);
int apply_ac(obj_data* obj);
void equip_align_update(char_data *ch);
int equip_align_fail(char_data *ch, obj_data *obj);
void update_speed(char_data* ch);

void disable_equipment(char_data* ch, obj_data** objects);
void enable_equipment(char_data* ch, obj_data** objects);

#endif /* HANDLER_H */
