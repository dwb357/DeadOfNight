/*
 *  Copyright (C) 1999 - David W. Berry - All Rights Reserved
 *
 *  $Author: dwb $
 *  $Date: 2002/05/20 22:20:22 $
 *  $Revision: 1.7 $
 */

#include "system.h"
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
                                      {	"VNum",		"()I",				MNAME(VNum) },
                                      {	"Value",	"(I)I",				MNAME(Value) },
                                      {	"Rent",		"()I",				MNAME(Rent) },
                                      {	"Cost",		"()I",				MNAME(Cost) },
                                      {	"Worn",		"()I",				MNAME(Worn) },
                                      {	"Flags",	"()I",				MNAME(Flags) },
                                      {	"Level",	"()I",				MNAME(Level) },
                                      {	"Weight",	"()I",				MNAME(Weight) },
                                      {	"ObjType",	"()I",				MNAME(ObjType) },
                                      {	"WearFlags",	"()I",				MNAME(WearFlags) },
                                      {	"ContWeight",	"()I",				MNAME(ContWeight) },
                                      {	"Restrictions",	"()I",				MNAME(Restrictions) },
                                      {	"Keywords",	"()Ljava/lang/String;",		MNAME(Keywords) },
                                      {	"Name",		"()Ljava/lang/String;",		MNAME(Name) },
                                      {	"LongName",	"()Ljava/lang/String;",		MNAME(LongName) },
                                      {	"Action",	"()Ljava/lang/String;",		MNAME(Action) },
                                      {	"InRoom",	"()Lcom/greenwing/mud/Room;",	MNAME(InRoom) },
                                      {	"Carried",	"()Lcom/greenwing/mud/Mobile;",	MNAME(Carried) },
                                      {	"Container",	"()Lcom/greenwing/mud/Thing;",	MNAME(Container) },
                                      {	"Contents",	"()[Lcom/greenwing/mud/Thing;",	MNAME(Contents) },
                                      {	"Extract",	"()V",				MNAME(Extract) },
                                      {	"AddThing",	"(Lcom/greenwing/mud/Thing;)V",	MNAME(AddThing) },

                                      {	"Create",	"(I)Lcom/greenwing/mud/Thing;",	MNAME(Create) }
                                  };

// how many methods there are
int gThingNativeCount = sizeof(gThingNatives) / sizeof(gThingNatives[0]);

// given the Thing unique ID, fetch the internal char_data structure
obj_data*	FindThing(JNIEnv* env, jobject thing) {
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
    if(!obj) {
        char	buf[80];
        snprintf(buf, sizeof(buf), "Non-existent Thing #m%ld", id);
        env->ThrowNew("com.greenwing.mud.MudException", buf);
    }

    // return whatever we found (or didn't...)
    return obj;
}

// return the Name of an object, or the string that will be used when
// the item is worn, etc.
jstring JNICALL Java_com_greenwing_mud_Thing_Name(JNIEnv* env, jobject thing) {
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
        return NULL;

    // create and return the string
    return OBJ_SHORT(obj) ? env->NewStringUTF(OBJ_SHORT(obj)) : NULL;
}

// return the Action string of an object.  The action string is used
// when the item is "used"
jstring JNICALL Java_com_greenwing_mud_Thing_Action(JNIEnv* env, jobject thing) {
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
        return NULL;

    // create and return the string
    return OBJ_ACTION(obj) ? env->NewStringUTF(OBJ_ACTION(obj)) : NULL;
}

// the long name of this object, used when the object is seen in a room.
jstring JNICALL Java_com_greenwing_mud_Thing_LongName(JNIEnv* env, jobject thing) {
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
        return NULL;

    // create and return the string
    return OBJ_DESC(obj) ? env->NewStringUTF(OBJ_DESC(obj)) : NULL;
}

// the keywords of the object
jstring JNICALL Java_com_greenwing_mud_Thing_Keywords(JNIEnv* env, jobject thing) {
    // find it
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
        return NULL;

    // create and return the string
    return OBJ_NAME(obj) ? env->NewStringUTF(OBJ_NAME(obj)) : NULL;
}

jint JNICALL Java_com_greenwing_mud_Thing_VNum(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->item_number : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Value(JNIEnv* env, jobject thing, int index) {
    obj_data*	obj = FindThing(env, thing);
    return (obj && index >= 0 && index <= 3) ? obj->value[index] : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Rent(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->cost_per_day : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Cost(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->cost: 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Worn(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->eq_pos : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Flags(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->extra_flags : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Level(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? GetObjectLevel(obj) : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Weight(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->weight : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_ObjType(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->type_flag : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_WearFlags(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->wear_flags : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_ContWeight(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->cont_weight : 0;
}

jint JNICALL Java_com_greenwing_mud_Thing_Restrictions(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    return obj ? obj->rest_flags : 0;
}

jobject JNICALL Java_com_greenwing_mud_Thing_Carried(JNIEnv* env, jobject thing) {
    obj_data*	obj = FindThing(env, thing);
    if(!obj)
        return NULL;

    char_data* carrier;
    if((carrier=FindChar(obj->carried_by)))
        return JavaMobile(carrier);

    if((carrier=FindChar(obj->equipped_by))
            return JavaMobile(carrier);

            return NULL;
        }

        jobject JNICALL Java_com_greenwing_mud_Thing_InRoom(JNIEnv* env, jobject thing) {
            obj_data*	obj = FindThing(env, thing);
            if(!obj)
                return NULL;

            if(obj->in_room != -1)
                return JavaRoom(real_roomp(obj->in_room));

            return NULL;
        }

        jobject JNICALL Java_com_greenwing_mud_Thing_Container(JNIEnv* env, jobject thing) {
            obj_data*	obj = FindThing(env, thing);
            if (!obj)
                return 0;
            obj_data* container;
            if ((container = FindObject(obj->in_obj)))
                return JavaThing(container);
            return 0;
        }

        jarray JNICALL Java_com_greenwing_mud_Thing_Contents(JNIEnv* env, jobject thing) {
            // find us
            obj_data*	obj = FindThing(env, thing);
            if(!obj)
                return NULL;

            // how big will the result need to be
            int		size = obj->contains.size();

            // create the result array
            jarray	array = env->NewObjectArray(size, gThingClass, NULL);

            // standard indexes
            int		i;
            obj_list::iterator j;

            // iterate over the contents creating and assigning each element
            // to the result array
            for(i = 0, j = obj->contains.begin() ; j != obj->contains.end() ; ++j, ++i)
                env->SetObjectArrayElement(array, i, JavaThing(*j));

            return array;
        }

        void JNICALL Java_com_greenwing_mud_Thing_AddThing(JNIEnv* env, jobject cont,
                jobject thing) {
            obj_data* cp = FindThing(env, cont);	// find the container
            if(!cp)
                return;

            obj_data* op = FindThing(env, thing);	// find the subject
            if(!op)
                return;

            // make sure the object isn't anywhere right now
            if(op->in_obj)
                env->ThrowNew("com.greenwing.mud.MudException",
                              "Thing.AddThing: Object is contained");
            else if(op->carried_by)
                env->ThrowNew("com.greenwing.mud.MudException",
                              "Thing.AddThing: Object is carried");
            else if(op->equipped_by)
                env->ThrowNew("com.greenwing.mud.MudException",
                              "Thing.AddThing: Object is equipped");
            else if(cp->type_flag != ITEM_CONTAINER)
                env->ThrowNew("com.greenwing.mud.MudException",
                              "Thing.AddThing: Not a container");
            else
                obj_to_obj(op, cp);
        }

        void JNICALL Java_com_greenwing_mud_Thing_Extract(JNIEnv* env, jobject thing) {
            obj_data*	obj = FindThing(env, thing);
            char_data* carrier;

            if(!obj)
                return;
            else if(obj->carried_by)
                obj_from_char(obj);
            else if((carrier=FindChar(obj->equipped_by)))
                unequip_char(carrier, obj->eq_pos);
            else if(obj->in_obj)
                obj_from_obj(obj);
            else if(obj->in_room != -1)
                obj_from_room(obj);
        }

        jobject JNICALL Java_com_greenwing_mud_Thing_Create(JNIEnv* env, jclass cls, jint vnum) {
            obj_data*	obj = make_object(vnum, VIRTUAL);
            if(!obj) {
                env->ThrowNew("com.greenwing.mud.MudException",
                              "Thing.Create: non-existent vnum");
                return NULL;
            } else
                return JavaThing(obj);
        }
