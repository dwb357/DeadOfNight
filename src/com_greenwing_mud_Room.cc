/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: smith $
 *  $Date: 2002/01/18 15:54:46 $
 *  $Revision: 1.3 $
 */

#include "system.h"
#include "structs.h"
#include "db.h"
#include "comm.h"
#include "occur.h"
#include "util_str.h"
#include "interp.h"

#include "mudjava.h"

#include "com_greenwing_mud_Room.h"

#define MNAME(foo) Java_com_greenwing_mud_Room_##foo

// table of all our native methods, unfortunately there's problems
// with .so's calling back into the main program so we have to do it
// the manual way.
JNINativeMethod gRoomNatives[] = {
                                     {	"Number",	"()I",				MNAME(Number) },
                                     {	"Zone",		"()I",				MNAME(Zone) },
                                     {	"Flags",	"()I",				MNAME(Flags) },
                                     {	"Light",	"()I",				MNAME(Light) },
                                     {	"Terrain",	"()I",				MNAME(Terrain) },
                                     {	"Name",		"()Ljava/lang/String;",		MNAME(Name) },
                                     {	"Description",	"()Ljava/lang/String;",		MNAME(Description) },
                                     {	"AddThing",	"(Lcom/greenwing/mud/Thing;)V",	MNAME(AddThing) },
                                     {	"AddMobile",	"(Lcom/greenwing/mud/Mobile;)V",MNAME(AddMobile) },
                                     {	"Contents",	"()[Lcom/greenwing/mud/Thing;",	MNAME(Contents) },
                                     {	"People",	"()[Lcom/greenwing/mud/Mobile;",MNAME(People) }
                                 };

// how many methods there are
int gRoomNativeCount = sizeof(gRoomNatives) / sizeof(gRoomNatives[0]);

// given the Room unique ID, fetch the internal char_data structure
room_data*	FindRoom(JNIEnv* env, jobject room) {
    // lookup the ident field
    jfieldID	fld = env->GetFieldID(gRoomClass, "mIdent", "I");
    if(env->ExceptionOccurred())
        return NULL;

    // fetch the ident value
    CHARACTER	id = env->GetIntField(room, fld);
    if(env->ExceptionOccurred())
        return NULL;

    // lookup the character given the id
    room_data*	rp = real_roomp(id);

    // if we didn't find the character throw an exception
    if(!rp) {
        char	buf[80];
        snprintf(buf, sizeof(buf), "Non-existent Room #m%ld", id);
        env->ThrowNew("com.greenwing.mud.MudException", buf);
    }

    // return whatever we found (or didn't...)
    return rp;
}

jint Java_com_greenwing_mud_Room_Zone(JNIEnv* env, jobject room) {
    room_data*	rp = FindRoom(env, room);
    return rp ? rp->zone : 0;
}

jint Java_com_greenwing_mud_Room_Flags(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);
    return rp ? rp->room_flags : 0;
}

jint Java_com_greenwing_mud_Room_Light(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);
    return rp ? rp->light : 0;
}

jint Java_com_greenwing_mud_Room_Number(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);
    return rp ? rp->number : 0;
}

jint Java_com_greenwing_mud_Room_Terrain(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);
    return rp ? rp->sector_type : 0;
}

jstring Java_com_greenwing_mud_Room_Name(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);
    return (rp && rp->name) ? env->NewStringUTF(rp->name) : 0;
}

jstring Java_com_greenwing_mud_Room_Description(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);
    return (rp && rp->description) ? env->NewStringUTF(rp->description) : 0;
}

void Java_com_greenwing_mud_Room_AddThing(JNIEnv* env, jobject room,
        jobject thing) {
    room_data* rp = FindRoom(env, room);	// find the room
    obj_data* obj = FindThing(env, thing);	// find the object

    // make sure the object isn't anywhere right now
    if(!obj)
        return;
    else if(obj->in_obj)
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Room.AddThing: Object is contained");
    else if(obj->carried_by)
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Room.AddThing: Object is carried");
    else if(obj->equipped_by)
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Room.AddThing: Object is equipped");
    else
        obj_to_room(obj, rp->number);
}

void Java_com_greenwing_mud_Room_AddMobile(JNIEnv* env, jobject room, jobject mob) {
    room_data* rp = FindRoom(env, room);
    char_data* ch = FindMobile(env, mob);

    if(ch->in_room)
        env->ThrowNew("com.greenwing.mud.MudException",
                      "Room.AddMobile: Mobile is already placed");
    else
        char_to_room(ch, rp->number);
}

jarray Java_com_greenwing_mud_Room_Contents(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);

    // how big will the result need to be
    int		size = rp->contents.size();

    // create the result array
    jarray	array = env->NewObjectArray(size, gThingClass, NULL);

    // standard indexes
    int		i;
    obj_list::iterator j;

    // iterate over the contents creating and assigning each element
    // to the result array
    for(i = 0, j = rp->contents.begin() ; j != rp->contents.end() ; ++j, ++i)
        env->SetObjectArrayElement(array, i, JavaThing(*j));

    return array;
}

jarray Java_com_greenwing_mud_Room_People(JNIEnv* env, jobject room) {
    room_data* rp = FindRoom(env, room);

    // how big will the result need to be
    int		size = rp->people.size();

    // create the result array
    jarray	array = env->NewObjectArray(size, gThingClass, NULL);

    // standard indexes
    int		i;
    char_list::iterator j;

    // iterate over the people creating and assigning each element
    // to the result array
    for(i = 0, j = rp->people.begin() ; j != rp->people.end() ; ++j, ++i)
        env->SetObjectArrayElement(array, i, JavaMobile(*j));

    return array;
}


