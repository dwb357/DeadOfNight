/*************************************************************************
*  Copyright (C) 1995-1999 - David W. Berry - All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/10/21 22:05:37 $
*  $Revision: 1.11 $
 ************************************************************************* */

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#ifdef HAVE_ERRNO_H
#include <cerrno>
#endif

#include <cctype>

#include "structs.h"
#include "spec.h"
#include "util_str.h"

bool base_special_procedure::parse_options(const char*& option, option_list* options) {
    set_defaults(options);

    if(!option)
        return true;

    do {
        while(isspace(*option))
            option++;

        if(*option != '-')
            break;

        char	buf[256];
        const char*	next = get_quoted(option, buf);

        if(!parse_option(buf, options))
            return false;

        while(isspace(*next))
            next++;
        option = next;
    } while(*option);

    return true;
}

void base_special_procedure::set_defaults(option_list* options) {
    for(option_list* o = options ; o->mOption ; ++o) {
        switch(o->mType) {
        case opt_bool:
            this->*o->mVar.mBool = o->mDef.mBool;
            break;

        case opt_int:
            this->*o->mVar.mInt = o->mDef.mInt;
            break;

        case opt_str:
            if(o->mDef.mStr) {
                this->*o->mVar.mStr = new char[strlen(o->mDef.mStr) + 1];
                strncpy(this->*o->mVar.mStr, o->mDef.mStr, strlen(o->mDef.mStr) + 1);
            } else
                this->*o->mVar.mStr = 0;
            break;

        case opt_sstr:
            if(o->mDef.mStr)
                this->*o->mVar.mSStr = o->mDef.mStr;
            else
                this->*o->mVar.mSStr = "";
            break;
        }
    }
}

void base_special_procedure::kill_options(option_list* options) {
    for(option_list* o = options ; o->mOption ; ++o) {
        if(o->mType == opt_str && this->*o->mVar.mStr)
            FREE(this->*o->mVar.mStr);
    }
}

bool base_special_procedure::parse_option(const char* option, option_list* options) {
    char*		arg = strchr(option, '=');
    if(arg)
        *arg++ = 0;

    option_list*	opt = find_option(option, options);
    if(!opt)
        return false;


    switch(opt->mType) {
    case opt_bool:
        return parse_bool(option, arg, opt);
    case opt_int:
        return parse_int(option, arg, opt);
    case opt_str:
        return parse_str(option, arg, opt);
    case opt_sstr:
        return parse_sstr(option, arg, opt);
    }

    return false;
}

bool base_special_procedure::parse_bool(const char* option, const char* arg, option_list* options) {
    bool value = true;

    if(arg) {
        if(!strcmp(arg, "no") || !strcmp(arg, "off") || !strcmp(arg, "false"))
            value = false;
    }

    if(!strncmp(option, "-no-", 4))
        value = !value;

    this->*options->mVar.mBool = value;

    return true;
}

bool base_special_procedure::parse_int(const char* option, const char* arg, option_list* options) {
    if (arg) {
        this->*options->mVar.mInt = atoi(arg);
    } else {
        return false;
    }

    return true;
}

bool base_special_procedure::parse_str(const char* option, const char* arg, option_list* o) {
    if (arg) {
        this->*o->mVar.mStr = new char[strlen(arg) + 1];
        strncpy(this->*o->mVar.mStr, arg, strlen(arg) + 1);
    } else {
        return false;
    }

    return true;
}
bool base_special_procedure::parse_sstr(const char* option, const char* arg, option_list* o) {
    if (arg) {
        this->*o->mVar.mSStr = arg;
    } else {
        return false;
    }
    return true;
}

base_special_procedure::option_list*
base_special_procedure::find_option(const char* option, option_list* options) {
    while(options->mOption) {
        if(!strcmp(option, options->mOption))
            return options;

        if((options->mType == opt_bool) &&
                !strncmp(option, "-no", 3) &&
                !strcmp(option + 3, options->mOption))
            return options;

        options++;
    }

    return NULL;
}

