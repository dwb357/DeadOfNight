#ifndef __mudjava__
#define __mudjava__

/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: smith $
 *  $Date: 2002/12/12 13:30:45 $
 *  $Revision: 1.10 $
 */

#include "jni.h"
#include "occur.h"

// print an exception out and clear it as well
void print_exception(char_data* ch, JNIEnv* env);

// create and return a java object for the given data structures
jobject		JavaObject(game_data* gd);
jobject		JavaMobile(char_data* ch);
jobject		JavaThing(obj_data* obj);
jobject		JavaRoom(room_data* rp);

// wrap an integer in a java/lang/Integer so it can be passed as a
// java/lang/Object
jobject		JavaInteger(int val);

// undo the mapping above by returning the internal object which
// corresponds to a java object
char_data*	FindMobile(JNIEnv* jni, jobject mob);
obj_data*	FindThing(JNIEnv* jni, jobject thing);
room_data*	FindRoom(JNIEnv* jni, jobject room);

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

// table of native methods for Room's and it's size
extern JNINativeMethod gRoomNatives[];
extern int gRoomNativeCount;
extern jclass gRoomClass;

// table of native methods for Specials's and it's size
extern JNINativeMethod gSpecialNatives[];
extern int gSpecialNativeCount;
extern jclass gSpecialClass;

// interface for java special procs
int java(game_data* targ, char_data *ch,
         OccurType type, CmdType cmd, const void *arg,
         SpecialProc<game_data>* sp);

#endif
