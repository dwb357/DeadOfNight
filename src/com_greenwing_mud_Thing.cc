/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: dwb $
 *  $Date: 1999/03/05 06:56:04 $
 *  $Revision: 1.3 $
 */

#include "config.h"
#include "structs.h"
#include "db.h"
#include "comm.h"
#include "occur.h"
#include "util_str.h"
#include "interp.h"

#include "mudjava.h"

#include "com_greenwing_mud_Thing.h"

#define MNAME(foo) Java_com_greenwing_mud_Thing_##foo

// table of all our native methods, unfortunately there's problems
// with .so's calling back into the main program so we have to do it
// the manual way.
JNINativeMethod gThingNatives[] = {
    {	"Keywords",	"()Ljava/lang/String;",		MNAME(Keywords) },
    {	"Name",		"()Ljava/lang/String;",		MNAME(Name) },
    {	"LongName",	"()Ljava/lang/String;",		MNAME(LongName) },
    {	"Action",	"()Ljava/lang/String;",		MNAME(Action) }
};

// how many methods there are
int gThingNativeCount = sizeof(gThingNatives) / sizeof(gThingNatives[0]);

// given the Thing unique ID, fetch the internal char_data structure
static obj_data*	FindThing(JNIEnv* env, jobject thing)
{
    // lookup the ident field
    jfieldID	fld = env->GetFieldID(gThingClass, "mIdent", "I");
    if(env->ExceptionOccurred())
	return NULL;

    // fetch the ident value
    CHARACTER	id = env->GetIntField(thing, fld);
    if(env->ExceptionOccurred())
	return NULL;

    // lookup the character given the id
    obj_data*	obj = FindObject(id);

    // if we didn't find the character throw an exception
    if(!obj)
    {
	char	buf[80];
	sprintf(buf, "Non-existent Thing #m%ld", id);
	env->ThrowNew("com.greenwing.mud.MudException", buf);
    }

    // return whatever we found (or didn't...)
    return obj;
}

// return the Name of an object, or the string that will be used when
// the item is worn, etc.
jstring Java_com_greenwing_mud_Thing_Name(JNIEnv* env, jobject thing) 
{
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
	return NULL;

    // create and return the string
    return OBJ_SHORT(obj) ? env->NewStringUTF(OBJ_SHORT(obj)) : NULL;
}

// return the Action string of an object.  The action string is used
// when the item is "used"
jstring Java_com_greenwing_mud_Thing_Action(JNIEnv* env, jobject thing) 
{
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
	return NULL;

    // create and return the string
    return OBJ_ACTION(obj) ? env->NewStringUTF(OBJ_ACTION(obj)) : NULL;
}

// the long name of this object, used when the object is seen in a room.
jstring Java_com_greenwing_mud_Thing_LongName(JNIEnv* env, jobject thing)
{
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
	return NULL;

    // create and return the string
    return OBJ_DESC(obj) ? env->NewStringUTF(OBJ_DESC(obj)) : NULL;
}

// the keywords of the object
jstring Java_com_greenwing_mud_Thing_Keywords(JNIEnv* env, jobject thing) 
{
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
	return NULL;

    // create and return the string
    return OBJ_NAME(obj) ? env->NewStringUTF(OBJ_NAME(obj)) : NULL;
}
