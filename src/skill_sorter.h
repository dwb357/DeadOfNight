#ifndef __skill_sorter
#define __skill_sorter

/* ************************************************************************
 * Copyright 1998 - David W. Berry - All Rights Reserved
 *
*
*  $Author: smith $
*  $Date: 2001/12/09 14:23:27 $
*  $Revision: 1.9 $
************************************************************************* */

using namespace std;

//
// a couple of utility classes to enable you to get a list of skills
// sorted by level for a given class
//
#include <vector>
#include <stack>
#include <queue>

class skill_sorter : public less< spell_info* > {
public:
    skill_sorter(void) {
        mClss = 0;
        mType = true;
    }

    void set_class(int iClss)	{
        mClss = iClss;
    }
    void use_type(bool iType)	{
        mType = iType;
    }

    bool operator()(const spell_info*& a, const spell_info*& b) const {
        if(mType) {
            if(a->type() < b->type())
                return false;
            else if(a->type() > b->type())
                return true;
        }

        return a->min_level[mClss] > b->min_level[mClss];
    }

    bool operator()(spell_info*& a, spell_info*& b) {
        if(mType) {
            if(a->type() < b->type())
                return false;
            else if(a->type() > b->type())
                return true;
        }

        return a->min_level[mClss] > b->min_level[mClss];
    }

private:
    int mClss;
    bool mType;
};

class sorted_skills :
    public priority_queue< spell_info*, vector<spell_info*>, skill_sorter> {
public:
    sorted_skills(int clss, int max = -1, bool useType = true) {
        spell_info*		spell;
        spell_info::iterator	it;

        comp.set_class(clss);
        comp.use_type(useType);

        for(it = spell_info::begin() ; it != spell_info::end() ; ++it) {
            if((spell = *it) != NULL) {
                if(!spell->min_level[clss])
                    continue;

                if(max == -1 || spell->min_level[clss] <= max)
                    push(spell);
            }
        }
    }
};

#endif
