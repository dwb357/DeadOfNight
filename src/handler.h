#ifndef HANDLER_H
#define HANDLER_H

/* ************************************************************************
*  file: handler.h , Handler module.                      Part of DIKUMUD *
*  Usage: Various routines for moving about objects/players               *
* Copyright 1998 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2001/12/03 20:42:57 $
*  $Revision: 1.24 $
************************************************************************* */

#include "events.h"
#include "db.h"

class affected_type : public event_t
{
public:
    struct raw_affect 
    {
	byte m_location;	/* Tells which ability to change(APPLY_XXX)*/
	dword m_modifier;	/* This is added to apropriate ability     */
	FLAGS m_bitvector;	/* Tells which bits to set (AFF_XXX)       */
    };

    // constructor
    affected_type(char_data* holder, char_data* caster,
		  int spell_type, word aff_type, 
		  dword duration, int mana_cost,
		  ...);  //byte location, dword modifier, FLAGS bitvector,
    affected_type(char_data* holder, char_data* caster,
		  int spell_type, word aff_type, 
		  dword duration, int mana_cost,
		  va_list affects);
    affected_type(char_data* holder, char_data* caster,
		  int spell_type, word aff_type, 
		  dword duration, int mana_cost,
		  int count, raw_affect* affs);

    ~affected_type(void);

    // (un)apply us to a character
    void			apply(char_data* ch);
    void			remove(void);
    void			transfer(char_data* to, char_data* from = 0);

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

    // common accessors
    affected_type* next() const { return m_next; }
    word type() const		{ return m_type; }
    dword duration() const	{ return m_duration; }
    int count(void) const	{ return m_count; }
    byte location(int i) const	{ return m_affs[i].m_location; }
    dword modifier(int i) const	{ return m_affs[i].m_modifier; }
    void modifier(int i, dword nval);
    FLAGS bitvector(int i) const{ return m_affs[i].m_bitvector; }
    int mana_cost() const	{ return m_mana_cost; }
    char_data* caster() const	{ return FindChar(m_caster); }
    char_data* holder() const	{ return m_holder; }
    CHARACTER caster_id() const	{ return m_caster; }
    CHARACTER holder_id() const	{ return m_holder->Ident(); }

private:
    void init(char_data* holder, char_data* caster,
		  int spell_type, word aff_type, 
		  dword duration, int mana_cost);

protected:
    void set_affects(int count, raw_affect* affects);
    void set_affects(va_list affects);

    affected_type* m_next;	// should use a list<affected_type*>...
    word m_type;		/* The type of spell that caused this      */
    dword m_duration;		/* For how long its effects will last      */

    int m_count;		// # of affects to apply
    raw_affect* m_affs;		// real affects
    int m_mana_cost;		/* cost per tick to maintain */
    CHARACTER m_caster;		/* payer of said mana... */
    char_data* m_holder;	/* who the affect is on */
};

int apply_ac(obj_data* obj);

#endif /* HANDLER_H */
