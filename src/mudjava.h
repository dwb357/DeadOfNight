/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: dwb $
 *  $Date: 1999/03/05 06:56:10 $
 *  $Revision: 1.3 $
 */

#ifndef __mudjava__
#define __mudjava__

#include "jni.h"
#include "occur.h"

// print an exception out and clear it as well
void print_exception(char_data* ch, JNIEnv* env);

// create and return a java object for the given data structures
jobject		JavaMobile(char_data* ch);
jobject		JavaInteger(int val);
jobject		JavaThing(obj_data* obj);

// the basic interpreter object
extern JNIEnv* gJNI;

// table of native methods for Mobile's and it's size
extern JNINativeMethod gMobileNatives[]; 
extern int gMobileNativeCount;
extern jclass gMobileClass;

// table of native methods for Thing's and it's size
extern JNINativeMethod gThingNatives[]; 
extern int gThingNativeCount;
extern jclass gThingClass;

// table of native methods for Specials's and it's size
extern JNINativeMethod gSpecialNatives[]; 
extern int gSpecialNativeCount;
extern jclass gSpecialClass;

// interface for java special procs
int java_char(char_data* targ, char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp);

#endif
