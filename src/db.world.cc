/*
 * Copr. 1994-9 David W. Berry -- All Rights Reserved
*
*  $Author: smith $
*  $Date: 2003/02/07 20:13:44 $
*  $Revision: 1.86 $
 */

#include "system.h"

#include <cstdio>
#ifdef HAVE_STDLIB_H
#include <cstdlib>
#endif
#include <cctype>

#include "structs.h"
#include "config.h"
#include "db.h"
#include "comm.h"
#include "handler.h"
#include "find.h"
#include "utility.h"
#include "opinion.h"
#include "spell_util.h"
#include "util_mem.h"
#include "utils.h"
#include "util_str.h"
#include "occur.h"
#include "vnum.h"
#include "util_num.h"
#include "multiclass.h"
#include "smart_mobs.h"
#include "spec.h"
#include "ringlog.h"

int top_of_world = 0;                 /* ref to the top element of world */
#if HASH
hash_header	room_db;
#else
room_data        *room_db[WORLD_SIZE];
#endif

vector<zone_data, collectable>	zone_table;

long room_count=0;

bool setup_dir(FILE *fl, room_data* rp, int dir);
void randomize_mob(char_data* ch);

/* for setting zone flags */
class zone_flag : public RoomIterator
{
public:
    zone_flag(word zone, FLAGS add, FLAGS del)
	: mZone(zone), mAddFlags(add), mDelFlags(del)
    {
    }

    bool operator()(room_data* rp);

private:
    word	mZone;
    FLAGS	mAddFlags, mDelFlags;
};

room_data*      FindRoom(GAMEDATA id) {
    return dynamic_cast<room_data*>(game_data::FindGame(id));
}

void cleanout_room(room_data *rp) {
    int	i;

    OccurToRoom(rp, 0, occurDelete, cmd_fake, NULL);

    for (i=0; i<6; i++)
        if (rp->dir_option[i]) {
            delete rp->dir_option[i];
            rp->dir_option[i] = NULL;
        }

    /* no dangling events */
    if(rp->tele_event) {
        event_t* temp = FindTypedEvent(rp->tele_event, temp);
        if (temp)
            delete temp;
        rp->tele_event = 0;
    }
    if(rp->river_event) {
        event_t* temp = FindTypedEvent(rp->river_event, temp);
        if (temp)
            delete temp;
        rp->river_event = 0;
    }
}

void completely_cleanout_room(room_data *rp) {
    char_data	*ch;
    obj_data	*obj;

    while(!rp->people.empty()) {
        ch = FindChar(rp->people.back());
        rp->people.pop_back();
        if (ch) {
            act("The hand of god sweeps across the land and you are swept into the Void.", false, NULL, NULL, NULL, TO_VICT);
            char_from_room(ch);
            char_to_room(ch, ROOM_NULL);	/* send character to the void */
        }
    }

    while(!rp->lurkers.empty()) {
        ch = FindChar(rp->lurkers.back());
        rp->people.pop_back();
        if (ch)
            extract_char(ch);
    }

    while(!rp->contents.empty()) {
        obj = FindObject(rp->contents.back());
        if (obj) {
            obj_from_room(obj);
            obj_to_room(obj, ROOM_NULL);	/* send item to the void */
        } else {
            print_log("Bad stuff happening in completely_clean_out_room with room contents");
            rp->contents.pop_back();
        }
    }

    cleanout_room(rp);
}

#define GETN(fld)							\
{									\
    long __tmp;								\
    if(!parse_number("room file", #fld,  rp->number, &ptr, &__tmp))	\
	return false;							\
    fld = __tmp;							\
}

bool load_one_room(FILE *fl, room_data *rp) {
    int dir;
    int	tmp;
    char buf[256];
    const char* ptr;

    extra_descr_data new_descr;

    rp->name.fread(fl);
    rp->description.fread(fl);

    ptr = fgets(buf, sizeof(buf), fl);

    if(zone_table.size()) {
        vector<zone_data, collectable>::iterator it;

        GETN(tmp);

        /* OBS: Assumes ordering of input rooms */

        for(it = zone_table.begin() ;
                it != zone_table.end() && rp->number > (*it).top ;
                ++it)
            ;

        if(it == zone_table.end()) {
            fprintf(stderr, "Room %ld is outside of any zone.\n", rp->number);
            return 0;
        }

        rp->zone = it - zone_table.begin();
    }

    GETN(rp->room_flags);
    GETN(rp->sector_type);

    if (rp->sector_type == -1) {
        GETN(rp->tele_time);
        GETN(rp->tele_targ);
        GETN(rp->tele_mask);
        if (IS_SET(TELE_COUNT, rp->tele_mask)) {
            GETN(rp->tele_cnt);
            if(rp->tele_cnt == 0) {
                print_log("room %ld has TELE_COUNT with count == 0", rp->number);
                rp->tele_cnt = rp->tele_time;
            }
        } else
            rp->tele_cnt = 0;
        GETN(rp->sector_type);
    } else {
        rp->tele_time = 0;
        rp->tele_targ = 0;
        rp->tele_mask = 0;
        rp->tele_cnt  = 0;
    }

    if (rp->sector_type == SECT_WATER_NOSWIM ||
            rp->sector_type == SECT_UNDERWATER)  { /* river */
        /* read direction and rate of flow */
        GETN(rp->river_speed);
        GETN(rp->river_dir);
    }

    if (rp->room_flags & TUNNEL) { /* read in mobile limit on tunnel */
        GETN(rp->moblim);
    }

    rp->river_event = 0;
    rp->tele_event = 0;

    /* set up lightness of room */
    if(IS_SET(rp->room_flags, DARK))
        rp->light = -99;
    else if(IS_SET(rp->room_flags, INDOORS) ||
            IS_SET(rp->room_flags, CIVILIZED))
        rp->light = 10;
    else
        rp->light = 0;

    for (tmp = 0; tmp <= 5; tmp++)
        rp->dir_option[tmp] = 0;

    while((ptr = fgets(buf, sizeof(buf), fl)) != 0 && *ptr != 'S') {
        switch (*ptr++) {
        case 'D':
            GETN(dir);
            setup_dir(fl, rp, dir);
            break;

        case 'E':		/* extra description field */
            new_descr.keyword.fread(fl);
            new_descr.description.fread(fl);
            rp->ex_descriptions.push_back(new_descr);
            break;

        case 'P':		// assign special proc
            fgets(buf, sizeof(buf), fl);
            if((ptr = strrchr(buf, '\n')) != 0)
                * const_cast<char*>(ptr) = 0;
            if(!AddRoomProc(rp, buf))
                print_log("Room %ld has unknown proc: %s", rp->number, buf);
            break;

        default:
            print_log("unknown auxiliary code `%s' in room load of #%ld",
                      buf, rp->number);
            break;
        }
    }

    OccurToRoom(rp, 0, occurCreate, cmd_fake, NULL);

    return true;
}



/* load the rooms */
void boot_world(const char* file) {
    FILE *fl;
    long virtual_nr;
    room_data	*rp;
    const char* ptr;
    char buf[256];

    ring_log(NULL, "init_world\n");
    init_world();

    if (!(fl = fopen(file, "r")))	{
        perror(file);
        log("boot_world: could not open world file.");
        exit(0);
    }

    while(!feof(fl)) {
        if(!(ptr = fgets(buf, sizeof(buf), fl)))
            break;

        if(*ptr == '#') {
            ptr++;
            if(!parse_number("room file", "vnum", virtual_nr,
                             &ptr, &virtual_nr)) {
                log("while looking for next room");
                continue;
            }
            ring_log(NULL, "room_find_create %ld\n", virtual_nr);
            rp = room_find_or_create(virtual_nr);
            rp->number = virtual_nr;
            ring_log(NULL, "load_one_room\n");
            load_one_room(fl, rp);
        } else if(!strncmp(ptr, "$~", 2))
            break;
        else {
            if((ptr = strchr(buf, '\n')) != 0)
                *const_cast<char*>(ptr) = 0;
            print_log("after #%ld, skipping: \"%s\"", virtual_nr, buf);
        }
    }

    fclose(fl);
}

/* read direction data */
bool setup_dir(FILE *fl, room_data* rp, int dir) {
    const char* ptr;
    char buf[256];
    room_direction_data* exit;

    exit = new room_direction_data;
    rp->dir_option[dir] = exit;

    exit->general_description.fread(fl);
    exit->keyword.fread(fl);

    ptr = fgets(buf, sizeof(buf), fl);

    GETN(exit->exit_info);

    GETN(exit->key);
    GETN(exit->to_room);

    if(exit->keyword && isname("secret", exit->keyword))
        exit->exit_info |= EX_SECRET;

    return true;
}


#define LOG_ZONE_ERROR(type, zone, cmd)					 \
	print_log(							 \
		"error resolving %s number: zone %s: cmd (%c %d %d %d)", \
		type, (*zone).name.c_str(),				 \
		(*cmd).command, (*cmd).arg1, (*cmd).arg2, (*cmd).arg3)

void renum_zone_table(void) {
    int rnum, rnum2;
    vector<zone_data, collectable>::iterator	zone;
    vector<reset_com, ptrfree>::iterator	comm;

    for(zone = zone_table.begin() ; zone != zone_table.end() ; ++zone) {
        for(comm = (*zone).cmd.begin() ; comm != (*zone).cmd.end() ; ++comm) {
            switch((*comm).command) {
            case 'M':
                rnum = real_mobile((*comm).arg1);
                if (rnum<0)
                    LOG_ZONE_ERROR("mobile", zone, comm);
                else {
                    if((*comm).arg3<0)
                        LOG_ZONE_ERROR("room", zone, comm);
                    if((*comm).arg2 > mob_index[rnum].limit)
                        mob_index[rnum].limit = (*comm).arg2;
                }
                (*comm).arg1 = rnum;
                break;
            case 'C':
                rnum = real_mobile((*comm).arg1);
                if(rnum<0)
                    LOG_ZONE_ERROR("mobile", zone, comm);
                else {
                    if((*comm).arg3<0)
                        LOG_ZONE_ERROR("room", zone, comm);
                }
                (*comm).arg1 = rnum;
                break;
            case 'L':
                rnum = real_object((*comm).arg1);
                if(rnum < 0)
                    LOG_ZONE_ERROR("object", zone, comm);
                else if((*comm).arg2 > obj_index[rnum].limit)
                    obj_index[rnum].limit = (*comm).arg2;
                (*comm).arg1 = rnum;
                break;
            case 'O':
                rnum = real_object((*comm).arg1);
                if(rnum<0)
                    LOG_ZONE_ERROR("object", zone, comm);
                else {
                    if(((*comm).arg3 != NOWHERE) && ((*comm).arg3<0))
                        LOG_ZONE_ERROR("room", zone, comm);
                    if((*comm).arg2 > obj_index[rnum].limit)
                        obj_index[rnum].limit = (*comm).arg2;
                }
                (*comm).arg1 = rnum;
                break;
            case 'G':
                rnum = real_object((*comm).arg1);
                if(rnum<0)
                    LOG_ZONE_ERROR("object", zone, comm);
                else {
                    if((*comm).arg2 > obj_index[rnum].limit)
                        obj_index[rnum].limit = (*comm).arg2;
                }
                (*comm).arg1 = rnum;
                break;
            case 'E':
                rnum = real_object((*comm).arg1);
                if(rnum<0)
                    LOG_ZONE_ERROR("object", zone, comm);
                else {
                    if((*comm).arg2 > obj_index[rnum].limit)
                        obj_index[rnum].limit = (*comm).arg2;
                }
                (*comm).arg1 = rnum;
                break;
            case 'P':
                rnum = real_object((*comm).arg1);
                rnum2 = 0;
                if(rnum<0)
                    LOG_ZONE_ERROR("object", zone, comm);
                else {
                    rnum2 = real_object((*comm).arg3);
                    if(rnum2<0)
                        LOG_ZONE_ERROR("object", zone, comm);
                    if((*comm).arg2 > obj_index[rnum].limit)
                        obj_index[rnum].limit = (*comm).arg2;
                }

                (*comm).arg1 = rnum;
                (*comm).arg3 = rnum2;
                break;
            case 'D':
                if((*comm).arg1<0)
                    LOG_ZONE_ERROR("room", zone, comm);
                break;
            case 'X':
                if((*comm).arg2<0)
                    LOG_ZONE_ERROR("room", zone, comm);
                break;
                rnum = real_object((*comm).arg1);
                if(rnum<0)
                    LOG_ZONE_ERROR("object", zone, comm);
                (*comm).arg1 = rnum;
                break;
            case 'Z':
                zone_flag zflag((*comm).arg1,
				(*comm).arg2,
				zone - zone_table.begin());
		zflag.iterate();
                break;
            }
        }
    }
}


/* load the zone table and command tables */
#undef GETN
#define GETN(fld) \
{ \
    long tmp; \
    if(!parse_number("zone file", #fld, zon, &ptr, &tmp)) \
	break; \
    fld = tmp; \
}

void boot_zones(const char* file) {
    FILE *fl;
    int zon, zc;
    int cmd_no, cc, ignored;
    const char *ptr;
    char buf[256];

    if (!(fl = fopen(file, "r")))	{
        perror(file);
        exit(0);
    }

    for(zon = 0, zc = 0 ; ; ) {
        zone_data	zone;

        if(!(ptr = fgets(buf, sizeof(buf), fl)))
            break;

        if(*ptr == '$')
            break;

        if(*ptr++ != '#')
            continue;

        GETN(ignored);

        /* alloc a new zone */
        zone.name.fread(fl);
        if(!(ptr = fgets(buf, sizeof(buf), fl)))
            break;

        GETN(zone.top);
        GETN(zone.lifespan);
        GETN(zone.reset_mode);

        zone.pcs_in_zone = 0;
        zone.age = 0;

        /* read the command table */
        for(cmd_no = 0, cc = 0 ; ; ) {
            reset_com	cmd;

            if(!(ptr = fgets(buf, sizeof(buf), fl)))
                break;

            while(isspace(*ptr))
                ptr++;

            if(*ptr == '*')
                continue;

            cmd.command = *ptr;

            if(*ptr++ == 'S')
                break;

            GETN(cmd.if_flag);
            GETN(cmd.arg1);
            GETN(cmd.arg2);

            if(cmd.command == 'M' ||
                    cmd.command == 'O' ||
                    cmd.command == 'C' ||
                    cmd.command == 'E' ||
                    cmd.command == 'P' ||
                    cmd.command == 'D')
                GETN(cmd.arg3);

            zone.cmd.push_back(cmd);
        }

        zone_table.push_back(zone);
    }

    fclose(fl);
}


/*************************************************************************
*  procedures for resetting, both play-time and boot-time	 	 *
*********************************************************************** */



void kill_zones(void) {
    zone_table.erase(zone_table.begin(), zone_table.end());
}

/* execute the reset command table of a given zone */
void reset_zone(int zone) {
    char_data *mob;
    char_data *master;
    room_data	*rp;
    int low, high;
    zone_data*	z = &zone_table[zone];
    obj_data* obj;
    vector<reset_com, ptrfree>::iterator cmd;

    low = zone > 0 ? zone_table[zone - 1].top + 1 : 0;
    high = z->top;

    mob = 0;
    master = 0;

    for(cmd = z->cmd.begin() ;
            cmd != z->cmd.end() && (*cmd).command != 'S' ;
            cmd++) {
        (*cmd).succ = 0;		// assume failure

        if((*cmd).if_flag && !cmd[-(*cmd).if_flag].succ)
            continue;

        ring_log(NULL,"Reset command begins; zone %d cmd %d.\n",
                      zone, (cmd - z->cmd.begin()));
        ring_log(NULL,"Command; %c Args: %d %d %d %d.\n",
                      (*cmd).command, (*cmd).if_flag, 
                      (*cmd).arg1, (*cmd).arg2, (*cmd).arg3);

        switch((*cmd).command) {
        case 'M':		/* read a mobile */
            if((*cmd).arg3 < low || (*cmd).arg3 > high) {
                print_log("Loading mob out of zone: #%d: #%d",
                          zone, (*cmd).arg3);
            }
            if(!real_roomp((*cmd).arg3)) {
                print_log("Loading mob in non-existent room: #%d",
                          (*cmd).arg3);
            } else if((mob_index[(*cmd).arg1].number < (*cmd).arg2) &&
                      (mob = make_mobile((*cmd).arg1, REAL))) {
		randomize_mob(mob);
                char_to_room(mob, (*cmd).arg3);
                (*cmd).succ = 1;
                master = mob;
            }
            break;

        case 'C':		/* read a mobile.  Charm them to follow prev. */
            if(!master) {
                print_log("Loading charmed with no master: #%d",
                          virt_mobile((*cmd).arg1));
            } else if((mob_index[(*cmd).arg1].number < (*cmd).arg2) &&
                      (mob = make_mobile((*cmd).arg1, REAL))) {
		randomize_mob(mob);
                char_to_room(mob, master->in_room);
                /*
                   add the charm bit to the dude.
                   */
                add_follower(mob, master, false);
                SET_BIT(mob->affected_by, AFF_CHARM);
                SET_BIT(mob->mob_act, (*cmd).arg3);
                (*cmd).succ = 1;
            }
            break;

        case 'L':		/* set limit, we did this already so ignore */
        case 'Z':		// set roomflags, already done
            (*cmd).succ = 1;
            break;

        case 'O':		/* read an object */
            if((*cmd).arg3 < low || (*cmd).arg3 > high) {
                print_log("Loading obj out of zone: #%d: #%d",
                          zone, (*cmd).arg3);
            }
            if(!real_roomp((*cmd).arg3)) {
                print_log("Loading object in nonexistent room #%d",
                          (*cmd).arg3);
            } else if(UnderLimit((*cmd).arg1, (*cmd).arg2)) {

                if((obj = make_object((*cmd).arg1, REAL)) == NULL) {
                    print_log("Problem loading object %d",
                              virt_object((*cmd).arg1));
                } else {
                    if (obj->cost_per_day!=-1&&obj_index[(*cmd).arg1].limit==1)
                        print_log("Item %s, has load limit 1 and is rentable",OBJ_NAME(obj).c_str());
                    obj_to_room(obj, (*cmd).arg3);
                    (*cmd).succ = 1;
                }
            }
            break;

        case 'P':		/* object to object */
            if(UnderLimit((*cmd).arg1, (*cmd).arg2)) {
                obj_data* obj_to;

                if((obj = make_object((*cmd).arg1, REAL)) == NULL) {
                    print_log("Problem loading object %d",
                              virt_object((*cmd).arg1));
                } else if((obj_to = get_obj_num((*cmd).arg3)) == NULL) {
                    print_log("No object #%d for new object",
                              virt_object((*cmd).arg3));
                    extract_obj(obj); // clean up.
                } else {
                    obj_to_obj(obj, obj_to);
                    (*cmd).succ = 1;

                    SetObjectLevel(obj, obj_to->level);
                }
            }
            break;

        case 'G':		/* obj_to_char */
            if(!mob) {
                print_log("No mob to give #%d to",
                          virt_object((*cmd).arg1));
            } else if(UnderLimit((*cmd).arg1, (*cmd).arg2)) {

                if((obj = make_object((*cmd).arg1, REAL)) == NULL) {
                    print_log("Problem loading object: %d",
                              virt_object((*cmd).arg1));
                } else {
                    obj_to_char(obj, mob);
                    (*cmd).succ = 1;

                    SetObjectLevel(obj, GET_MAX_LEVEL(mob) - OBJ_LEVEL_SLOP);
                }
            }
            break;

        case 'H':		/* hatred to char */
            if(!mob) {
                print_log("Nobody gets a hatred! (%d, %d)",
                          (*cmd).arg1, (*cmd).arg2);
            } else {
                AddHatred(mob, (*cmd).arg1, (*cmd).arg2);
                (*cmd).succ = 1;
            }
            break;

        case 'F':		/* fear to char */
            if(!mob) {
                print_log("Nobody gets a fear! (%d, %d)",
                          (*cmd).arg1, (*cmd).arg2);
            } else {
                AddFears(mob, (*cmd).arg1, (*cmd).arg2);
                (*cmd).succ = 1;
            }
            break;

        case 'E':		/* object to equipment list */
            if(!mob) {
                print_log("Nobody equipped with %d (%d)",
                          virt_object((*cmd).arg1), (*cmd).arg3);
            } else if(UnderLimit((*cmd).arg1, (*cmd).arg2)) {
                if(mob->equipment[(*cmd).arg3]) {
                    print_log(
                        "Error in zone file: mob %d equips location %d more than once",
                        virt_mobile(mob->nr), (*cmd).arg3);
                } else if((*cmd).arg3 < 1 || (*cmd).arg3 >= MAX_WEAR) {
                    print_log("Object %d equipped illegal pos #%d",
                              (*cmd).arg1, (*cmd).arg3);
                } else if(!(obj = make_object((*cmd).arg1, REAL))) {
                    print_log("Problem making object: %d",
                              virt_object((*cmd).arg1));
                } else {
                    equip_char(mob, obj, (*cmd).arg3);
                    (*cmd).succ = 1;

                    SetObjectLevel(obj, GET_MAX_LEVEL(mob) - OBJ_LEVEL_SLOP);
                }
            }
            break;

        case 'D':		/* set state of door */
            if((*cmd).arg1 < low || (*cmd).arg1 > high) {
                print_log("Door command out of zone: #%d: #%d",
                          zone, (*cmd).arg1);
            }
            if((*cmd).arg2 < 0 || (*cmd).arg2 > 5) {
                print_log("Illegal door value in D command: %d, %d",
                          (*cmd).arg1, (*cmd).arg2);
            } else if((rp = real_roomp((*cmd).arg1)) == NULL) {
                print_log("Setting door in non-existent room: %d",
                          (*cmd).arg1);
            } else if(rp->dir_option[(*cmd).arg2] == NULL) {
                print_log("Setting non existent door in room: %d,%d",
                          (*cmd).arg1, (*cmd).arg2);
            } else {
		room_data *rpt;
		room_direction_data *back=NULL;
		bool b=false;
/* make sure that return exit exists, and it exists to here, and its a door */
		if( (rpt=real_roomp(rp->dir_option[(*cmd).arg2]->to_room))
			 != NULL ) {
		  if( (back = rpt->dir_option[rev_dir[(*cmd).arg2]]) != NULL ) {
			if( IS_SET(back->exit_info, EX_ISDOOR) ) {
			  if( back->to_room == (*cmd).arg1 ) {
 			    b = true;
			  }
			}
		  }
		}
                switch ((*cmd).arg3) {
                case 0:
                    REMOVE_BIT(rp->dir_option[(*cmd).arg2]->exit_info,
                               EX_LOCKED);
                    REMOVE_BIT(rp->dir_option[(*cmd).arg2]->exit_info,
                               EX_CLOSED);
		    if(b) {
			REMOVE_BIT(back->exit_info, EX_LOCKED);
			REMOVE_BIT(back->exit_info, EX_CLOSED);
		    }
                    break;
                case 1:
                    SET_BIT(rp->dir_option[(*cmd).arg2]->exit_info,
                            EX_CLOSED);
                    REMOVE_BIT(rp->dir_option[(*cmd).arg2]->exit_info,
                               EX_LOCKED);
		    if(b) {
			REMOVE_BIT(back->exit_info, EX_LOCKED);
			SET_BIT(back->exit_info, EX_CLOSED);
		    }
                    break;
                case 2:
                    SET_BIT(rp->dir_option[(*cmd).arg2]->exit_info,
                            EX_LOCKED);
                    SET_BIT(rp->dir_option[(*cmd).arg2]->exit_info,
                            EX_CLOSED);
		    if(b) {
			SET_BIT(back->exit_info, EX_LOCKED);
			SET_BIT(back->exit_info, EX_CLOSED);
		    }
                    break;
                }
                (*cmd).succ = 1;
            }
            break;

        case 'R':
            (*cmd).succ = number(1, (*cmd).arg1) <= (*cmd).arg2;
            break;

        case 'X': /* rem obj from room */
            if((*cmd).arg2 < low || (*cmd).arg2 > high) {
                print_log("Remove command out of zone: #%d: #%d",
                          zone, (*cmd).arg2);
            }
            if((rp = real_roomp((*cmd).arg2)) == NULL) {
                print_log("Removing object in non-existent room: %d",
                          (*cmd).arg2);
            } else if ((obj = get_obj_in_list_num((*cmd).arg1,
                                                  rp->contents)) != NULL) {
                obj_from_room(obj);
                extract_obj(obj);
                (*cmd).succ = 1;
            }
            break;

        default:
            print_log("Undefd cmd in reset table; zone %d cmd %d.",
                      zone, (cmd - z->cmd.begin()));
            break;
        }
    }

    z->age = 0;
}

/* for use in reset_zone; return true if zone 'nr' is free of PC's  */
bool is_empty(int zone_nr) {
    return zone_table[zone_nr].pcs_in_zone == 0;
}

void Zwrite (FILE *fp, char cmd, int tf, int arg1, int arg2, int arg3,
             const char *desc) {
    if (*desc) {
        fprintf(fp, "%c %d %d %d %d   ; %s\n", cmd, tf, arg1, arg2, arg3, desc);
    } else {
        fprintf(fp, "%c %d %d %d %d\n", cmd, tf, arg1, arg2, arg3);
    }
}

void RecZwriteObj(FILE *fp, obj_data *o) {
    if (ITEM_TYPE(o) == ITEM_CONTAINER) {

        OBJ_IN_GDLIST(obj, o->contains) {
            Zwrite(fp, 'P', 1,
                   ObjVnum(obj),
                   obj_index[obj->item_number].number,
                   ObjVnum(obj), OBJ_SHORT(obj));
            RecZwriteObj(fp, obj);
	} END;
    }
}

FILE *MakeZoneFile( char_data *c) {
    char buf[256];
    FILE *fp;

    snprintf(buf, sizeof(buf), "zone/%s.zon", GET_NAME(c).c_str());

    if ((fp = fopen(buf, "w")) != NULL)
        return fp;
    else
        return NULL;

}

void init_world(void) {
#if HASH
    init_hash_table(&room_db, sizeof(int), 2047);
#else
    for (int i=0;i<WORLD_SIZE;i++)
         room_db[i]=NULL;
#endif
}

room_data *room_find_or_create(int key) {
    room_data *rv;

    rv = real_roomp(key);
    if (rv)
        return rv;

    rv = new room_data;

    room_enter(key, rv);

    return rv;
}

bool room_enter(int key, room_data* rv) {
    if((key < 0) || (key >= WORLD_SIZE)) {
        print_log("room_enter: Illegal room #%d", key);
        return false;
    }

#if HASH
    return hash_enter(&room_db, key, rv);
#else
    if(room_db[key])
        return false;

    room_db[key] = rv;
    if(key > top_of_world)
        top_of_world = key;
    return true;
#endif
}

void room_remove(int key) {
    room_data *tmp;

#if HASH
    tmp = hash_remove(&room_db, key);
#else
    tmp = room_db[key];
    room_db[key] = 0;
#endif

    delete tmp;

}

bool RoomIterator::iterate(void)
{
#if HASH
    hash_iterate(&room_db, func, data);
#else
    register int	i;

    for(i = 0 ; i <= top_of_world ; i++)
    {
        room_data  *temp;

        if((temp = room_db[i]) != 0)
	    if(operator()(temp))
		return true;
    }

    return false;
#endif
}


bool zone_flag::operator()(room_data* rp)
{
    if (mZone == rp->zone)
    {
        SET_BIT(rp->room_flags, mAddFlags);
        REMOVE_BIT(rp->room_flags, mDelFlags);
    }

    return false;
}

/*
**  this duplicates the code in room_find, because it is much quicker this way.
*/
room_data *real_roomp(int virt)
{
#if HASH
    return hash_find(&room_db, virt);
#else

    return (virt<=top_of_world && virt>-1) ? room_db[virt] : 0;
#endif
}

bool same_zone(const char_data* ch, const char_data* vict) {
    room_data*	cr;
    room_data*	vr;

    if(!ch || !vict)
        return false;

    cr = real_roomp(ch->in_room);
    vr = real_roomp(vict->in_room);

    return cr && vr && (cr->zone == vr->zone);
}

void purge_rooms(void) {
    volatile int	i;

    for(i = 0 ; i < WORLD_SIZE ; ++i) {
        room_data*	rp =  room_db[i];

        if(rp) {
            while(!rp->people.empty()) {
                char_data*	ch = FindChar(rp->people.back());

                extract_char(ch);
            }

            while(!rp->lurkers.empty()) {
                char_data*	ch = FindChar(rp->lurkers.back());

                extract_char(ch);
            }
            obj_data* item;
            while(!rp->contents.empty())
                if ((item=FindObject(rp->contents.back())))
                    extract_obj(item);
                else {
                    print_log("Bad stuff happening with room contents in purge_rooms");
                    rp->contents.pop_back();
                }
            affect_remove_all(rp);

            rp->kill();

            room_db[i] = 0;
        }
    }
}

room_data::room_data(bool stack_in)
        : game_data(stack_in) {
    int i;


    number = -1;
    zone = -1;
    sector_type = 0;

    river_dir = 0;
    river_speed = 0;

    light = 0;

    moblim = 0;

    tele_mask = 0;

    tele_time = 0;
    tele_targ = 0;
    tele_cnt = 0;
    tele_event = 0;
    river_event = 0;

    name = "";
    description = "";
    for(i = 0; i < 6; i++)
        dir_option[i] = NULL;
    room_flags = 0;

    mob_count = 0;
    pcs_in_room = 0;

    room_count++;
}


room_data::~room_data(void) {
    int i;

    if(tele_event) {
        event_t* temp = FindTypedEvent(tele_event, temp);
        if (temp)
            delete temp;
        tele_event = 0;
    }
    if(river_event) {
        event_t* temp = FindTypedEvent(river_event, temp);
        if (temp)
            delete temp;
        river_event = 0;
    }

    for(i = 0; i < 6; i++)
        if(dir_option[i])
            delete dir_option[i];

    /* release characters */
    while(!people.empty()) {
        char_data* temp=FindChar(people.back());
        people.pop_back();
        if (temp)
            extract_char(temp);
    }

    /* and lurkers */
    while(!lurkers.empty()) {
        char_data* temp=FindChar(lurkers.back());
        lurkers.pop_back();
        if (temp)
            extract_char(temp);
    }

    /* free up memory */
    if(!specials.empty()) {
        OccurToRoom(this, NULL, occurDelete, cmd_fake, NULL);
        OccurToRoom(this, NULL, occurFree, cmd_fake, NULL);
    }
    specials.erase(specials.begin(),specials.end());

    room_count--;
}
