/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: dwb $
 *  $Date: 1999/03/05 06:19:34 $
 *  $Revision: 1.101 $
 */

#include "config.h"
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
    {	"DoCommand",	"(Ljava/lang/String;)V",	MNAME(DoCommand) },
    {	"Name",		"()Ljava/lang/String;",		MNAME(Name) },
    {	"Title",	"()Ljava/lang/String;",		MNAME(Title) },
    {	"LongDesc",	"()Ljava/lang/String;",		MNAME(LongDesc) },
    {	"ShortDesc",	"()Ljava/lang/String;",		MNAME(ShortDesc) },
    {	"Keywords",	"()Ljava/lang/String;",		MNAME(Keywords) },
    {	"Send",		"(Ljava/lang/String;)V",	MNAME(Send) }
};

// how many methods there are
int gMobileNativeCount = sizeof(gMobileNatives) / sizeof(gMobileNatives[0]);

// given the mobile unique ID, fetch the internal char_data structure
static char_data*	FindMobile(JNIEnv* env, jobject obj)
{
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
    if(!mob)
    {
	char	buf[80];
	sprintf(buf, "Non-existent Mobile #c%ld", id);
	env->ThrowNew("com.greenwing.mud.MudException", buf);
    }

    // return whatever we found (or didn't...)
    return mob;
}


// void Send(String) - b
void Java_com_greenwing_mud_Mobile_Send(JNIEnv* env, jobject obj, jstring mesg)
{
    char_data*	mob = FindMobile(env, obj);

    if(!mob)
	return;

    jboolean	isCopy;
    const char*	smesg = env->GetStringUTFChars(mesg, &isCopy);

    send_to_char(smesg, mob);

    env->ReleaseStringUTFChars(mesg, smesg);
}

jstring Java_com_greenwing_mud_Mobile_Name(JNIEnv* env, jobject obj)
{
    char_data*	mob = FindMobile(env, obj);

    if(!mob)
	return NULL;

    return GET_NAME(mob) ? env->NewStringUTF(GET_NAME(mob)) : 0;
}

jstring Java_com_greenwing_mud_Mobile_Title(JNIEnv* env, jobject obj)
{
    char_data*	mob = FindMobile(env, obj);

    if(!mob)
	return NULL;

    return GET_TITLE(mob) ? env->NewStringUTF(GET_TITLE(mob)) : 0;
}

jstring Java_com_greenwing_mud_Mobile_LongDesc(JNIEnv* env, jobject obj)
{
    char_data*	mob = FindMobile(env, obj);

    if(!mob)
	return NULL;

    return mob->long_descr ? env->NewStringUTF(ss_data(mob->long_descr)) : 0;
}

jstring Java_com_greenwing_mud_Mobile_Keywords(JNIEnv* env, jobject obj)
{
    char_data*	mob = FindMobile(env, obj);

    if(!mob)
	return NULL;

    return GET_IDENT(mob) ? env->NewStringUTF(GET_IDENT(mob)) : 0;
}

jstring Java_com_greenwing_mud_Mobile_ShortDesc(JNIEnv* env, jobject obj)
{
    char_data*	mob = FindMobile(env, obj);

    if(!mob)
	return NULL;

    return mob->short_descr ? env->NewStringUTF(ss_data(mob->short_descr)) : 0;
}

#define HANDLE_PROTO \
"(Lcom/greenwing/mud/MudData;Lcom/greenwing/mud/Mobile;IILjava/lang/Object;)I"
#define INIT_PROTO	"(Lcom/greenwing/mud/MudData;Ljava/lang/String;I)V"

int java_char(struct char_data* targ, struct char_data *ch,
	      OccurType type, int cmd, const void *arg, SpecialProc *sp)
{
    jobject	obj = (jobject) sp->extra;
    jmethodID	method;
    jclass	clazz;
    char	buf[256];
    int		rval = 0;
    const char*	argument;
    jobject	extra = NULL;

    switch(type)
    {
    case occurInit:
	// get the class name
	strcpy(buf, "com.greenwing.mud.");
	argument = get_quoted((char*) arg, buf + strlen(buf));

	// find the actual class
	clazz = gJNI->FindClass(buf);
	if(gJNI->ExceptionOccurred())
	{
	exception:
	    print_exception(ch, gJNI);
	    return rval;
	}

	// find the init method
	method = gJNI->GetMethodID(clazz, "<init>", INIT_PROTO);
	if(gJNI->ExceptionOccurred())
	    goto exception;

	// create and initialize the new object
	obj = gJNI->NewObject(clazz, method, JavaMobile(targ),
			      gJNI->NewStringUTF(argument), sp);
	if(gJNI->ExceptionOccurred())
	    goto exception;
	
	// save it away for future reference
	sp->extra = (int) gJNI->NewGlobalRef(obj);
	break;

    case occurCommand:
    case occurHuh:
	extra = gJNI->NewStringUTF((const char*) arg);
	break;

#if 0
    case occurReceive:
	extra = JavaThing((obj_data*) arg);
	break;
#endif

    case occurPay:
	extra = JavaInteger((int) arg);
	break;

    case occurDamage:
	extra = JavaInteger((int) arg);
	break;
    }

    clazz = gJNI->GetObjectClass(obj);
    if(gJNI->ExceptionOccurred())
	goto exception;

    method = gJNI->GetMethodID(clazz, "Handle", HANDLE_PROTO);
    if(gJNI->ExceptionOccurred())
	goto exception;

    rval = gJNI->CallIntMethod(obj, method,
			       JavaMobile(targ), JavaMobile(ch),
			       type, cmd, extra);
    if(gJNI->ExceptionOccurred())
	goto exception;

    return rval;
}

void Java_com_greenwing_mud_Mobile_DoCommand(JNIEnv* env, jobject obj, 
					     jstring command)
{
    char_data*	mob = FindMobile(env, obj);
    if(!mob)
	return;

    jboolean	isCopy;
    const char*	com = env->GetStringUTFChars(command, &isCopy);
    if(!com)
	return;
    
    char	buf[256];
    strncpy(buf, com, sizeof(buf));
    buf[sizeof(buf)] = 0;

    env->ReleaseStringUTFChars(command, com);

    command_interpreter(mob, buf, FALSE);
}

