/*************************************************************************
*  file: act.java.cc
*  Usage : java special proc interface
*  Copyright (C) 1999 - David W. Berry - All Rights Reserved
*
*  $Author: smith $
*  $Date: 2002/01/18 15:54:48 $
*  $Revision: 1.6 $
************************************************************************* */

#include "system.h"
#include "structs.h"
#include "config.h"
#include "utils.h"
#include "utility.h"
#include "util_str.h"
#include "comm.h"
#include "occur.h"

#include <jni.h>

#include "mudjava.h"

JNIEnv*			gJNI;

static JavaVM*		gJVM;
static JavaVMInitArgs	gVMArgs;
static char_data*	gJavaActor = 0;

jclass			gMobileClass;
jfieldID		gMobileInit;

jclass			gThingClass;
jfieldID		gThingInit;

jclass			gRoomClass;
jfieldID		gRoomInit;

jclass			gSpecialClass;

#define MAIN_PROTO	"(Lcom/greenwing/mud/Mobile;[Ljava/lang/String;)V"

void print_exception(char_data* ch, JNIEnv* env) {
    env->ExceptionDescribe();
    env->ExceptionClear();
}

int java_vfprintf(FILE* fp, const char* fmt, va_list args) {
    // format it up
    char buf[256];
    int len = vsnprintf(buf, sizeof(buf), fmt, args);

    // print it to the log
    log(buf);

    // print it to the char
    if(gJavaActor)
        send_to_char(buf, gJavaActor);

    return len;
}

void start_java(void) {
    print_log("Starting JVM");

    // we use 1.1 of the interface
    gVMArgs.version = 0x00010001;
    JNI_GetDefaultJavaVMInitArgs(&gVMArgs);

    // where to find classes
    gVMArgs.classpath = "classes:classes.zip:/usr/local/share/kaffe/Klasses.jar";

    // where to find .dll's
    gVMArgs.libraryhome = ".:/usr/local/lib/kaffe:/lib:/usr/lib:/usr/local/lib";

    // hook vfprintf for ourselves
    gVMArgs.vfprintf = java_vfprintf;

    // create the JVM
    JNI_CreateJavaVM(&gJVM, &gJNI, &gVMArgs);

    // define the Mobile call-backs
    gMobileClass = gJNI->FindClass("com.greenwing.mud.Mobile");
    gJNI->RegisterNatives(gMobileClass, gMobileNatives, gMobileNativeCount);

    // define the Thing call-backs
    gThingClass = gJNI->FindClass("com.greenwing.mud.Thing");
    gJNI->RegisterNatives(gThingClass, gThingNatives, gThingNativeCount);

    // define the Room call-backs
    gRoomClass = gJNI->FindClass("com.greenwing.mud.Room");
    gJNI->RegisterNatives(gRoomClass, gRoomNatives, gRoomNativeCount);

    // define the Special call-backs
    gSpecialClass = gJNI->FindClass("com.greenwing.mud.Special");
    gJNI->RegisterNatives(gSpecialClass, gSpecialNatives, gSpecialNativeCount);

    // prefetch a few key methods
    gMobileInit = gJNI->GetMethodID(gMobileClass, "<init>", "(I)V");
    gThingInit = gJNI->GetMethodID(gThingClass, "<init>", "(I)V");
    gRoomInit = gJNI->GetMethodID(gRoomClass, "<init>", "(I)V");
}

void kill_java(void) {
    print_log("Killing JVM");

    (gJVM->functions->DestroyJavaVM)(gJVM);
}

void do_java(char_data *ch, char *argument, int cmd) {
    char	buf[256] = "com.greenwing.mud.";
    jthrowable	error;

    gJavaActor = ch;

    // get the class name
    argument = get_quoted(argument, buf + strlen(buf));

    // find the actual class
    jclass	clazz = gJNI->FindClass(buf);
    if((error = gJNI->ExceptionOccurred()) != NULL) {
exception:
        print_exception(ch, gJNI);
        gJavaActor = NULL;
        return;
    }

    // get the main method to invoke
    jmethodID	method = gJNI->GetStaticMethodID(clazz, "main", MAIN_PROTO);
    if((error = gJNI->ExceptionOccurred()) != NULL)
        goto exception;

    // count arguments
    int		argc;
    char*	arg;
    for(argc = 0, arg = argument ; *arg ; arg = get_quoted(arg, buf))
        argc++;

    // create the string vector
    jclass	string = gJNI->FindClass("java.lang.String");
    jobject	args = gJNI->NewObjectArray(argc, string, 0);
    if((error = gJNI->ExceptionOccurred()) != NULL)
        goto exception;

    // create the individual strings
    for(int i = 0 ; i < argc ; ++i) {
        // parse the next string
        argument = get_quoted(argument, buf);

        // create the actual string
        jobject string = gJNI->NewStringUTF(buf);
        if((error = gJNI->ExceptionOccurred()) != NULL)
            goto exception;

        // stuff the string into the array
        gJNI->SetObjectArrayElement(args, i, string);
        if((error = gJNI->ExceptionOccurred()) != NULL)
            goto exception;
    }

    // create the Mobile
    jobject	mob = JavaMobile(ch);
    if((error = gJNI->ExceptionOccurred()) != NULL)
        goto exception;

    // call the target method
    gJNI->CallStaticVoidMethod(clazz, method, mob, args);
    if((error = gJNI->ExceptionOccurred()) != NULL)
        goto exception;

    gJavaActor = NULL;
}

// create a java object for a game_data, pick an appropriate java
// object depending on the actual object type
jobject JavaObject(game_data* gd) {
    switch(gd->type()) {
    case DATATYPE_OBJ:
        return JavaThing((obj_data*) gd);
    case DATATYPE_CHAR:
        return JavaMobile((char_data*) gd);
    case DATATYPE_ROOM:
        return JavaRoom((room_data*) gd);
    default:
        return NULL;
    }
}

// create a java object corresponding to a mobile
jobject JavaMobile(char_data* ch) {
    if(!ch)
        return NULL;

    return gJNI->NewObject(gMobileClass, gMobileInit, ch->Ident());
}

// create a java object corresponding to an object
jobject JavaThing(obj_data* obj) {
    if(!obj)
        return NULL;

    return gJNI->NewObject(gThingClass, gThingInit, obj->Ident());
}

// create a java object corresponding to an object
jobject JavaRoom(room_data* rp) {
    if(!rp)
        return NULL;

    return gJNI->NewObject(gThingClass, gThingInit, rp->number);
}

// create a java integer object corresponding to a mobile
jobject JavaInteger(int value) {
    jclass	clazz = gJNI->FindClass("java/lang/Integer");
    jmethodID	init = gJNI->GetMethodID(clazz, "<init>", "(I)V");

    return gJNI->NewObject(clazz, init, value);
}



//
// java - the actual special proc glue that passes the special proc
// requests on to the java routine
//

// proto-type for the Handle routine
#define HANDLE_PROTO \
"(Lcom/greenwing/mud/MudData;Lcom/greenwing/mud/Mobile;IILjava/lang/Object;)I"

// proto-type for the <init> (constructor) routine
#define INIT_PROTO	"(Lcom/greenwing/mud/MudData;Ljava/lang/String;I)V"

int java(game_data* targ, char_data *ch,
         OccurType type, int cmd, const void *arg,
         SpecialProc *sp) {
    // extract the actual java object
    jmethodID	method;
    jclass	clazz;
    char	buf[256];
    int		rval = 0;
    char*	argument = (char*) arg;
    jobject	obj = (jobject) sp->extra;
    jobject	extra = NULL;

    if(type == occurInit) {
        // on an Init event we need to find and instantiate the java
        // object itself

        // get the class name
        strncpy(buf, "com.greenwing.mud.",sizeof(buf));
        argument = get_quoted((char*) arg, buf + strlen(buf));

        // find the actual class
        clazz = gJNI->FindClass(buf);
        if(gJNI->ExceptionOccurred()) {
exception:
            print_exception(ch, gJNI);
            sp->extra = 0;
            return rval;
        }

        // find the init method
        method = gJNI->GetMethodID(clazz, "<init>", INIT_PROTO);
        if(gJNI->ExceptionOccurred())
            goto exception;

        // create and initialize the new object
        obj = gJNI->NewObject(clazz, method, JavaObject(targ),
                              gJNI->NewStringUTF(argument), sp);
        if(gJNI->ExceptionOccurred())
            goto exception;

        // save it away for future reference
        sp->extra = (int) gJNI->NewGlobalRef(obj);
    }

    // if there's no attached object (probably because the class
    // wasn't found) then don't try anything else.  What we should
    // really do is nuke the special proc so we don't keep getting
    // called.
    if(!sp->extra)
        return 0;

    // handle events which have extra arguments
    switch(type) {
    case occurCommand:
    case occurHuh:
        // Command and Huh have a string argument to be passed
        extra = gJNI->NewStringUTF(argument);
        break;

    case occurReceive:
    case occurDropped:
    case occurPicked:
        // Receive has a java object to be passed.  We call JavaThing
        // to create the java object and pass it on.
        extra = JavaThing((obj_data*) arg);
        break;

    case occurPay:
    case occurDamage:
        // Pay and Damage have an extra integer parameter
        extra = JavaInteger((int) arg);
        break;
    }

    // get the class from the object
    clazz = gJNI->GetObjectClass(obj);
    if(gJNI->ExceptionOccurred())
        goto exception;

    // get it's Handle method
    method = gJNI->GetMethodID(clazz, "Handle", HANDLE_PROTO);
    if(gJNI->ExceptionOccurred())
        goto exception;

    // invoke the Handle method
    rval = gJNI->CallIntMethod(obj, method,
                               JavaObject(targ), JavaMobile(ch),
                               type, cmd, extra);
    if(gJNI->ExceptionOccurred())
        goto exception;

    // return the result of the Handle method
    return rval;
}
