/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: smith $
 *  $Date: 2002/01/18 15:54:46 $
 *  $Revision: 1.9 $
 */

#include "system.h"
#include "structs.h"
#include "db.h"
#include "comm.h"
#include "occur.h"
#include "util_str.h"
#include "interp.h"

#include "mudjava.h"

#include "com_greenwing_mud_Mobile.h"

#define MNAME(foo) Java_com_greenwing_mud_Mobile_##foo

// table of all our native methods, unfortunately there's problems
// with .so's calling back into the main program so we have to do it
// the manual way.
JNINativeMethod gMobileNatives[] = {
                                       {	"Name",		"()Ljava/lang/String;",		MNAME(Name) },
                                       {	"Title",	"()Ljava/lang/String;",		MNAME(Title) },
                                       {	"LongName",	"()Ljava/lang/String;",		MNAME(LongName) },
                                       {	"Description",	"()Ljava/lang/String;",		MNAME(Description) },
                                       {	"Keywords",	"()Ljava/lang/String;",		MNAME(Keywords) },

                                       {	"DoCommand",	"(Ljava/lang/String;)V",	MNAME(DoCommand) },
                                       {	"Send",		"(Ljava/lang/String;)V",	MNAME(Send) },
                                       {	"AddThing",	"(Lcom/greenwing/mud/Thing;)V",	MNAME(AddThing) },

                                       {	"Create",	"(I)Lcom/greenwing/mud/Mobile;",MNAME(Create) },
                                   };

// how many methods there are
int gMobileNativeCount = sizeof(gMobileNatives) / sizeof(gMobileNatives[0]);

// given the mobile unique ID, fetch the internal char_data structure
char_data*	FindMobile(JNIEnv* env, jobject obj) {
    // lookup the ident field
    jfieldID	fld = env->GetFieldID(gMobileClass, "mIdent", "I");
    if(env->ExceptionOccurred())
        return NULL;

    // fetch the ident value
    CHARACTER	id = env->GetIntField(obj, fld);
    if(env->ExceptionOccurred())
        return NULL;

    // lookup the character given the id
    char_data*	mob = FindChar(id);

    // if we didn't find the character throw an exception
    if(!mob) {
        char	buf[80];
        snprintf(buf, sizeof(buf), "Non-existent Mobile #c%ld", id);
        env->ThrowNew("com.greenwing.mud.MudException", buf);
    }

    // return whatever we found (or didn't...)
    return mob;
}


// void Send(String) - send a string to a this mobile
void JNICALL Java_com_greenwing_mud_Mobile_Send(JNIEnv* env, jobject obj, jstring mesg) {
    // find 'em
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
        return;

    // get the ascii text out of the string
    jboolean	isCopy;
    const char*	smesg = env->GetStringUTFChars(mesg, &isCopy);

    // call the core to send it
    send_to_char(smesg, mob);

    // release the ascii text
    env->ReleaseStringUTFChars(mesg, smesg);
}

// return the name of the mobile as a java string
jstring JNICALL Java_com_greenwing_mud_Mobile_Name(JNIEnv* env, jobject obj) {
    // find 'em
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
        return NULL;

    // if they have a name create a java.lang.String from the ascii
    return GET_NAME(mob) ? env->NewStringUTF(GET_NAME(mob)) : 0;
}

// return the title of this mobile
jstring JNICALL Java_com_greenwing_mud_Mobile_Title(JNIEnv* env, jobject obj) {
    // find 'em
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
        return NULL;

    // if they have a title return it
    return GET_TITLE(mob) ? env->NewStringUTF(GET_TITLE(mob)) : 0;
}

// return the long description (what you see when you look at the room)
jstring JNICALL Java_com_greenwing_mud_Mobile_LongName(JNIEnv* env, jobject obj) {
    // find 'em
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
        return NULL;

    // make a string from the long description if they have one
    return mob->long_descr.length() ? env->NewStringUTF(mob->long_descr) : 0;
}

// return the keywords for the mobile
jstring JNICALL Java_com_greenwing_mud_Mobile_Keywords(JNIEnv* env, jobject obj) {
    // find 'em
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
        return NULL;

    // return a java string for the keywords
    return GET_IDENT(mob) ? env->NewStringUTF(GET_IDENT(mob)) : 0;
}

// return the short desc (what you see when the mobile does something)
jstring JNICALL Java_com_greenwing_mud_Mobile_Description(JNIEnv* env, jobject obj) {
    // find 'em
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
        return NULL;

    // make a java string and return it
    return mob->description.length() ? env->NewStringUTF(mob->description) : 0;
}

//
// DoCommand - have this mobile execute a command
//
void JNICALL Java_com_greenwing_mud_Mobile_DoCommand(JNIEnv* env, jobject obj,
        jstring command) {
    // find our real data
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
        return;

    // fetch the text of the command itself
    jboolean	isCopy;
    const char*	com = env->GetStringUTFChars(command, &isCopy);
    if(!com)
        return;

    // get a mutable copy
    char	buf[256];
    strncpy(buf, com, sizeof(buf));
    buf[sizeof(buf)] = 0;

    // release the text
    env->ReleaseStringUTFChars(command, com);

    // actually execute the command
    command_interpreter(mob, buf, FALSE);
}

void JNICALL Java_com_greenwing_mud_Mobile_AddThing(JNIEnv* env, jobject mob,
        jobject thing) {
    char_data* cp = FindMobile(env, mob);	// find the room
    if(!cp)
        return;

    obj_data* obj = FindThing(env, thing);	// find the object
    if(!obj)
        return;

    // make sure the object isn't anywhere right now
    if(obj->in_obj)
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Mobile.AddThing: Object is contained");
    else if(obj->carried_by)
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Mobile.AddThing: Object is carried");
    else if(obj->equipped_by)
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Mobile.AddThing: Object is equipped");
    else
        obj_to_char(obj, cp);
}

jobject JNICALL  Java_com_greenwing_mud_Mobile_Create(JNIEnv* env, jclass cls, jint vnum) {
    char_data*	ch = make_mobile(vnum, VIRTUAL);
    if(!ch) {
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Mobile.Create: non-existent vnum");
        return NULL;
    } else
        return JavaMobile(ch);
}
