/*************************************************************************
*  file: actwiz.c , Implementation of commands.           Part of DIKUMUD *
*  Usage : Wizard Commands.                                               *
*  Copyright (C) 1990, 1991 - see 'license.doc' for complete information. *
*
*  $Author: dwb $
*  $Date: 1999/02/11 00:12:35 $
*  $Revision: 1.152 $
************************************************************************* */

#include "config.h"
#include "structs.h"
#include "utility.h"
#include "util_str.h"
#include "comm.h"

#include <jni.h>

#include "mudjava.h"

static JavaVM*		gJVM;
static JNIEnv*		gJNI;
static JavaVMInitArgs	gVMArgs;
static char_data*	gJavaActor = 0;
jclass			gJavaLangString;
jclass			gMobileClass;
jfieldID		gMobileInit;

void print_exception(char_data* ch, jthrowable error)
{
    gJNI->ExceptionDescribe();
    gJNI->ExceptionClear();
}

int java_vfprintf(FILE* fp, const char* fmt, va_list args)
{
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

void start_java(void)
{
    print_log("Starting JVM\n");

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

    // locate the string class
    gJavaLangString = gJNI->FindClass("java.lang.String");

    // define the call-backs
    gMobileClass = gJNI->FindClass("com.greenwing.mud.Mobile");
    gJNI->RegisterNatives(gMobileClass, gMobileNatives, gMobileNativeCount);

    // prefetch a few key classes
    fprintf(stderr, "<init>\n");
    gMobileInit = gJNI->GetMethodID(gMobileClass, "<init>", "(I)V");
}

void kill_java(void)
{
    print_log("Killing JVM\n");

    (gJVM->functions->DestroyJavaVM)(gJVM);
}

void do_java(char_data *ch, char *argument, int cmd)
{
    char	buf[256];
    jthrowable	error;

    gJavaActor = ch;

    // get the class name
    argument = get_quoted(argument, buf);

    // find the actual class
    jclass	clazz = gJNI->FindClass(buf);
    if((error = gJNI->ExceptionOccurred()) != NULL)
    {
    exception:
	print_exception(ch, error);
	gJavaActor = NULL;
	return;
    }

    // get the main method to invoke
    jmethodID	method = gJNI->GetStaticMethodID(clazz, 
						 "main",
						 "(Lcom/greenwing/mud/Mobile;"
						 "[Ljava/lang/String;)V");
    if((error = gJNI->ExceptionOccurred()) != NULL)
	goto exception;

    // count arguments
    int		argc;
    char*	arg;
    for(argc = 0, arg = argument ; *arg ; arg = get_quoted(arg, buf))
	argc++;

    // create the string vector
    jobject	args = gJNI->NewObjectArray(argc, gJavaLangString, 0);
    if((error = gJNI->ExceptionOccurred()) != NULL)
	goto exception;

    // create the individual strings
    for(int i = 0 ; i < argc ; ++i)
    {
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
    jobject	mob = gJNI->NewObject(gMobileClass, 
				      gMobileInit, 
				      ch->Ident());
    if((error = gJNI->ExceptionOccurred()) != NULL)
	goto exception;

    // call the target method
    gJNI->CallStaticVoidMethod(clazz, method, mob, args);
    if((error = gJNI->ExceptionOccurred()) != NULL)
	goto exception;

    gJavaActor = NULL;
}
