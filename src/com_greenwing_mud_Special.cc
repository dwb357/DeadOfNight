/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: smith $
 *  $Date: 2002/01/18 15:54:46 $
 *  $Revision: 1.4 $
 */

#include "system.h"
#include "structs.h"
#include "mudjava.h"

#include "com_greenwing_mud_Special.h"

#define MNAME(foo) Java_com_greenwing_mud_Special_##foo

// table of all our native methods, unfortunately there's problems
// with .so's calling back into the main program so we have to do it
// the manual way.
JNINativeMethod gSpecialNatives[] = {
                                        {	"GetInterest",	"()I",				MNAME(GetInterest) },
                                        {	"SetInterest",	"(I)V",				MNAME(SetInterest) },
                                    };

// how many methods there are
int gSpecialNativeCount = sizeof(gSpecialNatives) / sizeof(gSpecialNatives[0]);

// lookup the backing SpecialProc structure given the java object
SpecialProc*	FindProc(JNIEnv* env, jobject obj) {
    // lookup the pointer field
    jfieldID	fld = env->GetFieldID(gSpecialClass, "pointer", "I");
    if(env->ExceptionOccurred())
        return NULL;

    // get the value and return it
    return (SpecialProc*) env->GetIntField(obj, fld);
}

jint Java_com_greenwing_mud_Special_GetInterest(JNIEnv* env, jobject obj) {
    SpecialProc*	proc = FindProc(env, obj);
    if(env->ExceptionOccurred()) {
exception:
        print_exception(NULL, env);
        return 0;
    }

    return proc->interest;
}

void Java_com_greenwing_mud_Special_SetInterest(JNIEnv* env, jobject obj,
        jint interest) {
    SpecialProc*	proc = FindProc(env, obj);
    if(env->ExceptionOccurred()) {
exception:
        print_exception(NULL, env);
        return;
    }

    proc->interest = interest;
}
