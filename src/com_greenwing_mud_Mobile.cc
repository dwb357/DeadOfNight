#include "config.h"
#include "structs.h"
#include "db.h"
#include "comm.h"

#include "com_greenwing_mud_Mobile.h"

#include "mudjava.h"

#define MNAME(foo) Java_com_greenwing_mud_Mobile_##foo

// table of all our native methods, unfortunately there's problems
// with .so's calling back into the main program so we have to do it
// the manual way.
JNINativeMethod gMobileNatives[] = {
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

    // fetch the ident value
    CHARACTER	id = env->GetIntField(obj, fld);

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
