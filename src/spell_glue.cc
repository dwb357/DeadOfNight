/*
 * Copr. 1998 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:52 $
*  $Revision: 1.6 $
 */

#include "config.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>

#include "structs.h"
#include "spells.h"
#include "parse.h"
#include "spelltab.h"
#include "spell_proc.h"
#include "eng_procs.h"
#include "multiclass.h"

typedef  void (*spell_proc)(byte level, struct char_data *ch,
                            int type, struct char_data *tar_ch,
                            struct obj_data *tar_obj);
typedef int  (*logic_proc)(struct char_data *ch, struct char_data *vict);
typedef void (*pre_call_proc)(struct char_data *ch, struct char_data *vict);

class GlueSpell_t : public spell_info {
public:
    GlueSpell_t(const char* iName,
                int iNumber,
                int iBeats,
                int iMana,
                int iMinPos,
                int iFlags,
                spell_proc iSpell,
                logic_proc iLogic,
                pre_call_proc iPreCall,
                byte* iLevels)
            : spell_info(iName, iNumber, iBeats, iMana, iMinPos,
                 iFlags, iLevels) {
        mSpell = iSpell;
        mLogic = iLogic;
        mPreCall = iPreCall;
    }

    void spell(byte level, char_data *ch,
               int type, char_data *tar_ch,
               obj_data *tar_obj) {
        if(mSpell)
            (*mSpell)(level, ch, type, tar_ch, tar_obj);
        else
            spell_info::spell(level, ch, type, tar_ch, tar_obj);
    }

    int logic(char_data *ch, char_data *vict) {
        if(mLogic)
            return (*mLogic)(ch, vict);
        else
            return spell_info::logic(ch, vict);
    }

    void pre_call(char_data *ch, char_data *vict) {
        if(mPreCall)
            (*mPreCall)(ch, vict);
        else
            spell_info::pre_call(ch, vict);
    }

private:
    spell_proc mSpell;
    logic_proc mLogic;
    pre_call_proc mPreCall;
};

#include "spell_glue.inc"
