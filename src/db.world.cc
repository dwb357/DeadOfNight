/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 1997/06/25 06:21:54 $
*  $Revision: 1.35 $
 */

#include "config.h"

#include <stdio.h>
#if USE_stdlib
#include <stdlib.h>
#endif
#include <ctype.h>

#include "structs.h"
#include "db.h"
#include "comm.h"
#include "hash.h"
#include "handler.h"
#include "find.h"
#include "utility.h"
#include "opinion.h"
#include "spell_util.h"
#include "actor.h"
#include "util_mem.h"
#include "utils.h"
#include "util_str.h"
#include "occur.h"
#include "vnum.h"

#define QUEUE_RESETS	1

int top_of_world = 0;                 /* ref to the top element of world */
#if HASH
struct hash_header	room_db;
#else
struct room_data        *room_db[WORLD_SIZE];
#endif

list_head reset_q;

struct zone_data *zone_table;         /* table of reset data             */
int top_of_zone_table = 0;
long total_bc = 0;

long room_count=0;

int setup_dir(FILE *fl, int room, int dir);
int is_empty(int zone_nr);
void SetObjectLevel(struct obj_data* obj, int level);

/* for queueing zones for update   */
typedef struct
{
  event_t		event;
  int			zone_to_reset; /* ref to zone_data */
} reset_q_element;
int zone_update_proc(reset_q_element* element, int now);

/* for setting zone flags */
struct zone_flag
{
    FLAGS	add_flags;	// flags to add
    FLAGS	del_flags;	// flags to remove
    word	zone;		// zone to operate
};
void zone_room_flags(int rnum, room_data *rp, void *data);

void cleanout_room(struct room_data *rp)
{
    int	i;
    struct extra_descr_data *exptr, *nptr;
    
    OccurToRoom(rp, 0, occurDelete, 0, NULL);
    
    FREE(rp->name);
    if(rp->description)
	FREE(rp->description);
    for (i=0; i<6; i++)
	if (rp->dir_option[i]) {
	    if(rp->dir_option[i]->general_description)
		FREE(rp->dir_option[i]->general_description);
	    if(rp->dir_option[i]->keyword)
		FREE(rp->dir_option[i]->keyword);
	    FREE(rp->dir_option[i]);
	    rp->dir_option[i] = NULL;
	}
    
    for (exptr=rp->ex_description; exptr; exptr = nptr) {
	nptr = exptr->next;
	ss_free(exptr->keyword);
	ss_free(exptr->description);
	FREE(exptr);
    }
    rp->ex_description = NULL;

    /* no dangling events */
    event_cancel(rp->tele_event, 1);
    rp->tele_event = 0;
    event_cancel(rp->river_event, 1);
    rp->river_event = 0;
}

void completely_cleanout_room(struct room_data *rp)
{
    struct char_data	*ch;
    struct obj_data	*obj;
    mob_death*		md;
    
    while ((ch = rp->people) != NULL)
    {
	act("The hand of god sweeps across the land and you are swept into the Void.", FALSE, NULL, NULL, NULL, TO_VICT);
	char_from_room(ch);
	char_to_room(ch, ROOM_NULL);	/* send character to the void */
    }
    
    while((ch = rp->lurkers) != NULL)
	extract_char(ch);
    
    while((md = rp->deaths) != NULL)
    {
	rp->deaths = md->next;
	FREE(md);
    }
    
    while ((obj = rp->contents) != NULL)
    {
	obj_from_room(obj);
	obj_to_room(obj, ROOM_NULL);	/* send item to the void */
    }
    
    cleanout_room(rp);
}

#define GETN(fld) \
{ \
    long tmp; \
	  if(!parse_number("room file", #fld, \
			   rp->number, (const char**) &ptr, &tmp)) \
			       return 0; \
				   fld = tmp; \
				   }

int load_one_room(FILE *fl, struct room_data *rp)
{
    char chk[50];
    int dir;
    int   bc=0;
    int	tmp;
    char buf[256];
    char* ptr;
    
    struct extra_descr_data *new_descr;
    
    bc = sizeof(struct room_data);
    
    rp->name = fread_string(fl);
    if (rp->name && *rp->name)
	bc += strlen(rp->name);
    rp->description = fread_string(fl);
    if (rp->description && *rp->description)
	bc += strlen(rp->description);
    
    ptr = fgets(buf, sizeof(buf), fl);
    
    if (top_of_zone_table >= 0)
    {
	int	zone;
	
	GETN(tmp);
	
	/* OBS: Assumes ordering of input rooms */
	
	for (zone=0;
	     rp->number > zone_table[zone].top && zone<=top_of_zone_table;
	     zone++)
	    ;
	if (zone > top_of_zone_table) {
	    fprintf(stderr, "Room %ld is outside of any zone.\n", rp->number);
	    return 0;
	}
	rp->zone = zone;
    }
    
    GETN(rp->room_flags);
    GETN(rp->sector_type);
    
    if (rp->sector_type == -1)
    {
	GETN(rp->tele_time);
	GETN(rp->tele_targ);
	GETN(rp->tele_mask);
	if (IS_SET(TELE_COUNT, rp->tele_mask))
	{
	    GETN(rp->tele_cnt);
	}
	else
	    rp->tele_cnt = 0;
	GETN(rp->sector_type);
    }
    else
    {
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
    rp->specials = 0;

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
    
    rp->ex_description = 0;
    
    while((ptr = fgets(buf, sizeof(buf), fl)) != 0 && *ptr != 'S')
    {
	switch (*ptr++)
	{
	case 'D':
	    GETN(dir);
	    setup_dir(fl, rp->number, dir);
	    bc += sizeof(struct room_direction_data);
	    break;
	    
	case 'E':		/* extra description field */
	    CREATE(new_descr,struct extra_descr_data,1);
	    bc += sizeof(struct extra_descr_data);
	    
	    new_descr->keyword = ss_fread(fl);
	    bc += ss_length(new_descr->keyword);
	    new_descr->description = ss_fread(fl);
	    bc += ss_length(new_descr->description);
	    new_descr->next = rp->ex_description;
	    rp->ex_description = new_descr;
	    break;

	case 'P':		// assign special proc
	    fgets(buf, sizeof(buf), fl);
	    if((ptr = strrchr(buf, '\n')) != 0)
		*ptr = 0;
	    if(!AddRoomProc(rp, buf))
		print_log("Room %d has unknown proc: %s", rp->number, buf);
	    break;

	default:
	    print_log("unknown auxiliary code `%s' in room load of #%d",
		      buf, rp->number);
	    break;
	}
    }

#if BYTE_COUNT
    if (bc >= 1000)
	fprintf(stderr, "Byte count for this room[%d]: %d\n",rp->number,  bc);
#endif
    total_bc += bc;

    OccurToRoom(rp, 0, occurCreate, 0, NULL);
    
    return 1;
}
  
  

/* load the rooms */
void boot_world(const char* file)
{
    FILE *fl;
    long virtual_nr;
    struct room_data	*rp;
    char* ptr, buf[256];
  
    init_world();

    if (!(fl = fopen(file, "r")))	{
	perror(file);
	log("boot_world: could not open world file.");
	exit(0);
    }
  
    while(!feof(fl))
    {
	if(!(ptr = fgets(buf, sizeof(buf), fl)))
	    break;

	if(*ptr == '#')
	{
	    ptr++;
	    if(!parse_number("room file", "vnum", virtual_nr,
			     (const char**) &ptr, &virtual_nr))
	    {
		log("while looking for next room");
		continue;
	    }
	    rp = room_find_or_create(virtual_nr);
	    rp->number = virtual_nr;
	    load_one_room(fl, rp);
	}
	else if(!strncmp(ptr, "$~", 2))
	    break;
	else
	{
	    if((ptr = strchr(buf, '\n')) != 0)
		*ptr = 0;
	    print_log("after #%ld, skipping: \"%s\"", virtual_nr, buf);
	}
    }
  
    fclose(fl);
}

/* read direction data */
int setup_dir(FILE *fl, int room, int dir)
{
    struct room_data	*rp, dummy;
    char* ptr;
    char buf[256];
    struct room_direction_data*	exit;
    
    rp = real_roomp(room);

    if (!rp) {
	print_log("setup_dir(%d, %d): no such room!\n", room, dir);
	
	rp = &dummy;            /* this is a quick fix to make the game */
	dummy.number = room;	/* stop crashing   */
    }

    CREATE(exit, struct room_direction_data, 1);
    rp->dir_option[dir] = exit;

    exit->general_description = fread_string(fl);
    exit->keyword = fread_string(fl);

    ptr = fgets(buf, sizeof(buf), fl);
    
    GETN(exit->exit_info);
    
    GETN(exit->key);
    GETN(exit->to_room);

    if(exit->keyword && isname("secret", exit->keyword))
	exit->exit_info |= EX_SECRET;
    
    return 1;
}


#define LOG_ZONE_ERROR(type, zone, cmd) \
	print_log(\
		"error resolving %s number: zone %s: cmd (%c %d %d %d)", \
		type, zone_table[zone].name, \
		cmd->command, cmd->arg1, cmd->arg2, cmd->arg3)
void renum_zone_table(void)
{
    int zone, comm, rnum, rnum2;
    struct reset_com *cmd;

    for (zone = 0; zone <= top_of_zone_table; zone++)
	for (comm = 0; zone_table[zone].cmd[comm].command != 'S'; comm++)
	    switch((cmd = zone_table[zone].cmd +comm)->command) {
	    case 'M':
		rnum = real_mobile(cmd->arg1);
		if (rnum<0)
		    LOG_ZONE_ERROR("mobile", zone, cmd);
		else
		{
		    if(cmd->arg3<0)
			LOG_ZONE_ERROR("room", zone, cmd);
		    if(cmd->arg2 > mob_index[rnum].limit)
			mob_index[rnum].limit = cmd->arg2;
		}
		cmd->arg1 = rnum;
		break;
	    case 'C':
		rnum = real_mobile(cmd->arg1);
		if(rnum<0)
		    LOG_ZONE_ERROR("mobile", zone, cmd);
		else
		{
		    if(cmd->arg3<0)
			LOG_ZONE_ERROR("room", zone, cmd);
		}
		cmd->arg1 = rnum;
		break;
	    case 'L':
		rnum = real_object(cmd->arg1);
		if(rnum < 0)
		    LOG_ZONE_ERROR("object", zone, cmd);
		else if(cmd->arg2 > obj_index[rnum].limit)
		    obj_index[rnum].limit = cmd->arg2;
		cmd->arg1 = rnum;
		break;
	    case 'O':
		rnum = real_object(cmd->arg1);
		if(rnum<0)
		    LOG_ZONE_ERROR("object", zone, cmd);
		else
		{
		    if((cmd->arg3 != NOWHERE) && (cmd->arg3<0))
			LOG_ZONE_ERROR("room", zone, cmd);
		    if(cmd->arg2 > obj_index[rnum].limit)
			obj_index[rnum].limit = cmd->arg2;
		}
		cmd->arg1 = rnum;
		break;
	    case 'G':
		rnum = real_object(cmd->arg1);
		if(rnum<0)
		    LOG_ZONE_ERROR("object", zone, cmd);
		else
		{
		    if(cmd->arg2 > obj_index[rnum].limit)
			obj_index[rnum].limit = cmd->arg2;
		}
		cmd->arg1 = rnum;
		break;
	    case 'E':
		rnum = real_object(cmd->arg1);
		if(rnum<0)
		    LOG_ZONE_ERROR("object", zone, cmd);
		else
		{
		    if(cmd->arg2 > obj_index[rnum].limit)
			obj_index[rnum].limit = cmd->arg2;
		}
		cmd->arg1 = rnum;
		break;
	    case 'P':
		rnum = real_object(cmd->arg1);
		rnum2 = 0;
		if(rnum<0)
		    LOG_ZONE_ERROR("object", zone, cmd);
		else
		{
		    rnum2 = real_object(cmd->arg3);
		    if(rnum2<0)
			LOG_ZONE_ERROR("object", zone, cmd);
		    if(cmd->arg2 > obj_index[rnum].limit)
			obj_index[rnum].limit = cmd->arg2;
		}
		
		cmd->arg1 = rnum;
		cmd->arg3 = rnum2;
		break;					
	    case 'D':
		if(cmd->arg1<0)
		    LOG_ZONE_ERROR("room", zone, cmd);
		break;
	    case 'X':
		if(cmd->arg2<0)
		    LOG_ZONE_ERROR("room", zone, cmd);
		break;
		rnum = real_object(cmd->arg1);
		if(rnum<0)
		    LOG_ZONE_ERROR("object", zone, cmd);
		cmd->arg1 = rnum;
		break;
	    case 'Z':
		struct zone_flag zflag;

		zflag.add_flags = cmd->arg1;
		zflag.del_flags = cmd->arg2;
		zflag.zone = zone;
		
		room_iterate((room_iterate_func) zone_room_flags, &zflag);
		break;
	    }
}


/* load the zone table and command tables */
#undef GETN
#define GETN(fld) \
{ \
    long tmp; \
    if(!parse_number("zone file", #fld, zon, (const char**) &ptr, &tmp)) \
	break; \
    fld = tmp; \
}

void boot_zones(const char* file)
{
    FILE *fl;
    int zon, zc;
    int cmd_no, cc, ignored;
    char *ptr, buf[256];
  
    if (!(fl = fopen(file, "r")))	{
	perror(file);
	exit(0);
    }
  
    for(zon = 0, zc = 0 ; ; )
    {
	if(!(ptr = fgets(buf, sizeof(buf), fl)))
	    break;

	if(*ptr == '$')
	    break;

	if(*ptr++ != '#')
	    continue;
	
	GETN(ignored);
	
	/* alloc a new zone */
	if (!zon)
	{
	    zc = 100;
	    CREATE(zone_table, struct zone_data, zc);
	}
	else if (zon >= zc) {
	    zc += 10;
	    RECREATE(zone_table, struct zone_data, zc);
	}
    
	zone_table[zon].name = fread_string(fl);
	if(!(ptr = fgets(buf, sizeof(buf), fl)))
	    break;

	GETN(zone_table[zon].top);
	GETN(zone_table[zon].lifespan);
	GETN(zone_table[zon].reset_mode);

	zone_table[zon].cmd = 0;
	
	/* read the command table */
	for(cmd_no = 0, cc = 0 ; ; )
	{
	    if(!(ptr = fgets(buf, sizeof(buf), fl)))
		break;
      
	    while(isspace(*ptr))
		ptr++;
	    
	    if(*ptr == '*')
		continue;
      
	    if (!zone_table[zon].cmd)
	    {
		cc = 50;
		CREATE(zone_table[zon].cmd, struct reset_com, cc);
	    }
	    else if (cmd_no >= cc)
	    {
		cc += 20;
		RECREATE(zone_table[zon].cmd, struct reset_com, cc);
	    }

	    zone_table[zon].cmd[cmd_no].command = *ptr;

	    if(*ptr++ == 'S')
		break;
      
	    GETN(zone_table[zon].cmd[cmd_no].if_flag);
	    GETN(zone_table[zon].cmd[cmd_no].arg1);
	    GETN(zone_table[zon].cmd[cmd_no].arg2);
      
	    if(zone_table[zon].cmd[cmd_no].command == 'M' ||
	       zone_table[zon].cmd[cmd_no].command == 'O' ||
	       zone_table[zon].cmd[cmd_no].command == 'C' ||
	       zone_table[zon].cmd[cmd_no].command == 'E' ||
	       zone_table[zon].cmd[cmd_no].command == 'P' ||
	       zone_table[zon].cmd[cmd_no].command == 'D')
		GETN(zone_table[zon].cmd[cmd_no].arg3);

	    cmd_no++;
	}
	zon++;
    }

    top_of_zone_table = --zon;

    fclose(fl);

    
}


/*************************************************************************
*  procedures for resetting, both play-time and boot-time	 	 *
*********************************************************************** */



#define ZO_DEAD  999

/* update zone ages, queue for reset if necessary, and dequeue when possible */
void zone_update(void)
{
    int i;
    /* enqueue zones */
  
    for (i = 0; i <= top_of_zone_table; i++)
    {
	if(!zone_table[i].reset_mode)
	    continue;

	if((zone_table[i].age != ZO_DEAD) &&
	   (zone_table[i].age++ > zone_table[i].lifespan))
	{
#if QUEUE_RESETS
	    reset_q_element *update_u;

	    /* enqueue zone */
	    CREATE(update_u, reset_q_element, 1);
	
	    update_u->zone_to_reset = i;
	    zone_table[i].age = ZO_DEAD;

	    event_queue_pulse((event_t*) update_u,
			      next_pulse(number(0, PULSE_PER_MUD_HOUR)),
			      (event_func) zone_update_proc,
			      "zone update");
#else
	    if(zone_table[i].reset_mode == 2 || is_empty(i))
		reset_zone(i, 0);
#endif
	}
    }
}

void kill_zones(void)
{
    int			zone;
    struct zone_data*	z;
    
    for(zone = top_of_zone_table, z = zone_table ; zone >= 0 ; --zone, ++z)
    {
	FREE(z->cmd);
	FREE(z->name);
    }
    FREE(zone_table);
}

int zone_update_proc(reset_q_element* update_u, int)
{
  if (zone_table[update_u->zone_to_reset].reset_mode == 2 ||
      is_empty(update_u->zone_to_reset))
  {
    reset_zone(update_u->zone_to_reset, 0);

    event_free((event_t*) update_u);
  }
  else
    event_queue_pulse((event_t*) update_u,
		      next_pulse(30),
		      (event_func) zone_update_proc,
		      NULL);
  return 0;
}

/* execute the reset command table of a given zone */
void reset_zone(int zone, int init)
{
    struct char_data *mob;
    struct char_data *master;
    struct obj_data *obj, *obj_to;
    struct room_data	*rp;
    int low, high;
    struct zone_data*	z = zone_table + zone;
    struct reset_com*	cmd;
    
    low = zone > 0 ? zone_table[zone - 1].top + 1 : 0;
    high = zone_table[zone].top;
    
    mob = 0;
    master = 0;
    
    for (cmd = z->cmd ; cmd->command != 'S' ; cmd++) 
    {
	cmd->succ = 0;		// assume failure

	if(cmd->if_flag && !cmd[-cmd->if_flag].succ)
	    continue;
	
	switch(cmd->command) 
	{
	case 'M':		/* read a mobile */
	    if(cmd->arg3 < low || cmd->arg3 > high)
	    {
		print_log("Loading mob out of zone: #%d: #%d",
			  zone, cmd->arg3);
	    }
	    if(!real_roomp(cmd->arg3))
	    {
		print_log("Loading mob in non-existent room: #%d",
			  cmd->arg3);
	    }
	    else if((mob_index[cmd->arg1].number < cmd->arg2) &&
		    (mob = make_mobile(cmd->arg1, REAL)))
	    {
		char_to_room(mob, cmd->arg3);
		cmd->succ = 1;
		master = mob;
	    }
	    break;

	case 'C':		/* read a mobile.  Charm them to follow prev. */
	    if(!master)
	    {
		print_log("Loading charmed with no master: #%d",
			  virt_mobile(cmd->arg1));
	    }
	    else if((mob_index[cmd->arg1].number < cmd->arg2) &&
		    (mob = make_mobile(cmd->arg1, REAL)))
	    {
		char_to_room(mob, master->in_room);
		/*
		   add the charm bit to the dude.
		   */
		add_follower(mob, master);
		SET_BIT(mob->affected_by, AFF_CHARM);
		SET_BIT(mob->mob_act, cmd->arg3);
		cmd->succ = 1;
	    }
	    break;
	    
	case 'L':		/* set limit, we did this already so ignore */
	case 'Z':		// set roomflags, already done
	    cmd->succ = 1;
	    break;
		
	case 'O':		/* read an object */
	    if(cmd->arg3 < low || cmd->arg3 > high)
	    {
		print_log("Loading obj out of zone: #%d: #%d",
			  zone, cmd->arg3);
	    }
	    if(!real_roomp(cmd->arg3))
	    {
		print_log("Loading object in nonexistent room #%d",
			  cmd->arg3);
	    }
	    else if(UnderLimit(cmd->arg1, cmd->arg2, init))
	    {
		if((obj = make_object(cmd->arg1, REAL)) == NULL)
		{
		    print_log("Problem loading object %d",
			      virt_object(cmd->arg1));
		}
		else
		{
		    obj_to_room(obj, cmd->arg3);
		    cmd->succ = 1;
		}
	    }
	    break;
	    
	case 'P':		/* object to object */
	    if(UnderLimit(cmd->arg1, cmd->arg2, init))
	    {
		if((obj = make_object(cmd->arg1, REAL)) == NULL)
		{
		    print_log("Problem loading object %d",
			      virt_object(cmd->arg1));
		}
		else if((obj_to = get_obj_num(cmd->arg3)) == NULL)
		{
		    print_log("No object #%d for new object",
			      virt_object(cmd->arg3));
		}
		else
		{
		    obj_to_obj(obj, obj_to);
		    cmd->succ = 1;

		    SetObjectLevel(obj, obj_to->level);
		}
	    }
	    break;
	    
	case 'G':		/* obj_to_char */
	    if(!mob)
	    {
		print_log("No mob to give #%d to", 
			  virt_object(cmd->arg1));
	    }
	    else if(UnderLimit(cmd->arg1, cmd->arg2, init))
	    {
		if((obj = make_object(cmd->arg1, REAL)) == NULL)
		{
		    print_log("Problem loading object: %d",
			      virt_object(cmd->arg1));
		}
		else
		{
		    obj_to_char(obj, mob);
		    cmd->succ = 1;

		    SetObjectLevel(obj, GET_MAX_LEVEL(mob));
		}
	    }
	    break;
	    
	case 'H':		/* hatred to char */
	    if(!mob)
	    {
		print_log("Nobody gets a hatred! (%d, %d)",
			  cmd->arg1, cmd->arg2);
	    }
	    else
	    {
		AddHatred(mob, cmd->arg1, cmd->arg2);
		cmd->succ = 1;
	    }
	    break;
	    
	case 'F':		/* fear to char */
	    if(!mob)
	    {
		print_log("Nobody gets a fear! (%d, %d)",
			  cmd->arg1, cmd->arg2);
	    }
	    else
	    {
		AddFears(mob, cmd->arg1, cmd->arg2);
		cmd->succ = 1;
	    }
	    break;
	    
	case 'E':		/* object to equipment list */
	    if(!mob)
	    {
		print_log("Nobody equipped with %d (%d)",
			  virt_object(cmd->arg1), cmd->arg3);
	    }
	    else if(UnderLimit(cmd->arg1, cmd->arg2, init))
	    {
		if(mob->equipment[cmd->arg3])
		{
		    print_log(
			      "Error in zone file: mob %d equips location %d more than once",
			      virt_mobile(mob->nr), cmd->arg3);
		}
		else if(!(obj = make_object(cmd->arg1, REAL)))
		{
		    print_log("Problem making object: %d",
			      virt_object(cmd->arg1));
		}
		else
		{
		    equip_char(mob, obj, cmd->arg3);
		    cmd->succ = 1;
		    
		    SetObjectLevel(obj, GET_MAX_LEVEL(mob));
		}
	    }
	    break;
	    
	case 'D':		/* set state of door */
	    if(cmd->arg1 < low || cmd->arg1 > high)
	    {
		print_log("Door command out of zone: #%d: #%d",
			  zone, cmd->arg1);
	    }
	    if((rp = real_roomp(cmd->arg1)) == NULL)
	    {
		print_log("Setting door in non-existent room: %d",
			  cmd->arg1);
	    }
	    else if(rp->dir_option[cmd->arg2] == NULL)
	    {
		print_log("Setting non existent door in room: %d,%d",
			  cmd->arg1, cmd->arg2);
	    }
	    else
	    {
		switch (cmd->arg3) 
		{
		case 0:
		    REMOVE_BIT(rp->dir_option[cmd->arg2]->exit_info,
			       EX_LOCKED);
		    REMOVE_BIT(rp->dir_option[cmd->arg2]->exit_info,
			       EX_CLOSED);
		    break;
		case 1:
		    SET_BIT(rp->dir_option[cmd->arg2]->exit_info,
			    EX_CLOSED);
		    REMOVE_BIT(rp->dir_option[cmd->arg2]->exit_info,
			       EX_LOCKED);
		    break;
		case 2:
		    SET_BIT(rp->dir_option[cmd->arg2]->exit_info,
			    EX_LOCKED);
		    SET_BIT(rp->dir_option[cmd->arg2]->exit_info,
			    EX_CLOSED);
		    break;
		}
		cmd->succ = 1;
	    }
	    break;

	case 'R':
	    cmd->succ = number(1, cmd->arg1) < cmd->arg2;
	    break;

	case 'X': /* rem obj from room */
	    if(cmd->arg2 < low || cmd->arg2 > high)
	    {
		print_log("Remove command out of zone: #%d: #%d",
			  zone, cmd->arg2);
	    }
	    if((rp = real_roomp(cmd->arg2)) == NULL)
	    {
		print_log("Removing object in non-existent room: %d",
			  cmd->arg2);
	    }
	    else if ((obj = get_obj_in_list_num(cmd->arg1,
						rp->contents)) != NULL)
	    {
		obj_from_room(obj);
		extract_obj(obj);
		cmd->succ = 1;
	    }
	    break;
	    
	default:
	    print_log("Undefd cmd in reset table; zone %d cmd %d.",
		      zone, cmd - z->cmd);
	    break;
	}
    }
  
    z->age = 0;
}

/* for use in reset_zone; return TRUE if zone 'nr' is free of PC's  */
int is_empty(int zone_nr)
{
    return zone_table[zone_nr].pcs_in_zone == 0;
}

void Zwrite (FILE *fp, char cmd, int tf, int arg1, int arg2, int arg3, 
	     const char *desc)
{
   if (*desc) {
     fprintf(fp, "%c %d %d %d %d   ; %s\n", cmd, tf, arg1, arg2, arg3, desc);
   } else {
     fprintf(fp, "%c %d %d %d %d\n", cmd, tf, arg1, arg2, arg3); 
   }
}

void RecZwriteObj(FILE *fp, struct obj_data *o)
{
   struct obj_data *t;

   if (ITEM_TYPE(o) == ITEM_CONTAINER) {
     for (t = o->contains; t; t=t->next_content) {
       Zwrite(fp, 'P', 1, ObjVnum(t), obj_index[t->item_number].number,
	      ObjVnum(o), OBJ_SHORT(t));
       RecZwriteObj(fp, t);
     }
   } else {
     return;
   }
}

FILE *MakeZoneFile( struct char_data *c)
{
  char buf[256];
  FILE *fp;

  sprintf(buf, "zone/%s.zon", GET_NAME(c));

  if ((fp = fopen(buf, "w")) != NULL)
    return(fp);
  else
    return(0);

}

void init_world(void)
{
#if HASH
  init_hash_table(&room_db, sizeof(int), 2047);
#endif
}

struct room_data *room_find_or_create(int key)
{
  struct room_data *rv;

  rv = real_roomp(key);
  if (rv)
    return rv;

  rv = new room_data;

  room_enter(key, rv);

  return rv;
}

int room_enter(int key, struct room_data* rv)
{
  if((key < 0) || (key >= WORLD_SIZE))
  {
    print_log("room_enter: Illegal room #%d", key);
    return 0;
  }

#if HASH
  return hash_enter(&room_db, key, rv);
#else
  
  if(room_db[key])
    return 0;
  
  room_db[key] = rv;
  if(key > top_of_world)
    top_of_world = key;
  return 1;
#endif
}

int room_remove(int key)
{
   struct room_data *tmp;

#if HASH
   tmp = hash_remove(&room_db, key);
#else
   tmp = room_db[key];
   room_db[key] = 0;
#endif

   delete tmp;

   return(0);
}

void room_iterate(room_iterate_func func, void *cdata)
{
#if HASH
  hash_iterate(&room_db, func, data);
#else
  register int	i;

  for (i=0; i<=top_of_world; i++)
  {
    struct room_data  *temp;
  
    if((temp = room_db[i]) != 0)
       (func)(i, temp, cdata);
  }
#endif
}


void zone_room_flags(int rnum, room_data *rp, void *data)
{
    struct zone_flag *zflags = (struct zone_flag *) data;

    if (zflags->zone == rp->zone)
    {
	SET_BIT(rp->room_flags, zflags->add_flags);
	REMOVE_BIT(rp->room_flags, zflags->del_flags);
    }
}

/*
**  this duplicates the code in room_find, because it is much quicker this way.
*/
struct room_data *real_roomp(int virt)
{
#if HASH
  return hash_find(&room_db, virt);
#else
  return((virt<=top_of_world&&virt>-1)?room_db[virt]:0);
#endif
}

int same_zone(struct char_data* ch, struct char_data* vict)
{
    struct room_data*	cr;
    struct room_data*	vr;

    if(!ch || !vict)
	return 0;
    
    cr = real_roomp(ch->in_room);
    vr = real_roomp(vict->in_room);

    return cr && vr && (cr->zone == vr->zone);
}

void purge_rooms(void)
{
    volatile int	i;
    
    for(i = 0 ; i < WORLD_SIZE ; ++i)
    {
	struct room_data*	rp =  room_db[i];

	if(rp)
	{
	    struct char_data*	ch;
	    
	    while((ch = rp->people))
	    {
		BEGIN_ACTOR(ch)
		{
		    extract_char(ch);
		}
		END_ACTOR;
	    }
	    
	    while(rp->contents)
		extract_obj(rp->contents);
	    delete rp;
	}
    }
}

void SetObjectLevel(struct obj_data* obj, int level)
{
    struct obj_data*	proto;
    
    proto = (struct obj_data*) obj_index[obj->item_number].proto;
    
    if(proto && proto->level && proto->level < level)
	level = proto->level;

    if(obj->level && obj->level < level)
	level = obj->level;
    
    obj->level = level;
   
    if(proto)
	proto->level = level;
}


void free_dir(struct room_direction_data *dir)
{
    if(dir->general_description)
	FREE(dir->general_description);
    if(dir->keyword)
	FREE(dir->keyword);

    FREE(dir);
}


void free_extra_descr(struct extra_descr_data *extra)
{
    ss_free(extra->keyword);
    ss_free(extra->description);

    FREE(extra);
}


room_data::room_data(void)
{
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
    tele_event = NULL;
    river_event = NULL;
    
    name = NULL;
    description = NULL;
    ex_description = NULL;
    for(i = 0; i < 6; i++)
	dir_option[i] = NULL;
    room_flags = 0;

    specials = NULL;

    contents = NULL;
    people = NULL;
    mob_count = 0;
    pcs_in_room = 0;
    
    lurkers = 0;
    deaths = NULL;

    room_count++;
}


room_data::~room_data(void)
{
    int i;
    struct extra_descr_data *ptr, *next_one;
    mob_death *md;
    
    if(tele_event)
	event_cancel(tele_event, 1);
    if(river_event)
	event_cancel(river_event, 1);
    
    if(name)
	FREE(name);
    if(description)
	FREE(description);

    for(ptr = ex_description ; ptr ; ptr = next_one)
    {
	next_one = ptr->next;
	free_extra_descr(ptr);
    }

    for(i = 0; i < 6; i++)
	if(dir_option[i])
	    free_dir(dir_option[i]);

    /* free the special proc structures */
    while(SpecialProc* proc = specials)
    {
	specials = proc->next;
	FREE(proc);
    }

    while((md = deaths) != NULL)
    {
	deaths = md->next;
	FREE(md);
    }

    room_count--;
}
