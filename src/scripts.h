/**************************************************************************
*  File: scripts.h                                                        *
*  Usage: header file for script structures and contstants, and           *
*         function prototypes for scripts.c                               *
*                                                                         *
*  $Author: dwb $
*  $Date: 1997/09/30 01:34:05 $
*  $Revision: 1.8 $
**************************************************************************/


#define    SCRIPT_MOB	(1 << 0)
#define    SCRIPT_OBJ	(1 << 1)
#define    SCRIPT_WLD	(1 << 2)


struct trig_var_data {
    char *name;				/* name of variable  */
    char *value;			/* value of variable */
  
    struct trig_var_data *next;
};


/* one line of the trigger */
struct cmdlist_element {
    sstring_t *cmd;			/* one line of a trigger */
    struct cmdlist_element *next;
};


/* structure for triggers */
struct trigger_data {
    dword interest;			/* type of trigger (for bitvector) */
    struct cmdlist_element *cmdlist;	/* top of command list             */
    struct cmdlist_element *curr_state;	/* ptr to current line of trigger  */
    int narg;				/* numerical argument              */
    sstring_t *sarg;			/* string format argument          */
    int depth;				/* depth into nest ifs/whiles/etc  */
    event_t *wait_event;	        /* event to pause the trigger      */
    struct trig_var_data *var_list;	/* list of local vars for trigger  */

    struct trigger_data *next;  
};


/* a complete script (composed of several triggers) */
class script_data : public game_data {
public:
    script_data(void);
    script_data(script_data* src);
    ~script_data(void);

    byte type(void) { return DATATYPE_SCRIPT; }
    char* GetName(void) { return ss_data(name); }

    sstring_t *name;			/* Name of script           */
    word nr;				/* rnum of script	    */
    byte stype;				/* type of script (m/o/w)   */
    long interest;			/* bitvector of script ints */
    struct trigger_data *trig_list;	/* list of triggers         */
    struct trig_var_data *global_vars;	/* list of global variables */
};


struct trig_type_table {
    char *name;
    byte narg;
    byte sarg;
};


#define SCRIPT_NAME(scr)	((scr)->name ? ss_data((scr)->name) : 0)
#define SCRIPT_VNUM(scr)	(virt_script(scr->nr))

#define TRIG_SARG(trg)		((trg)->sarg ? ss_data((trg)->sarg) : 0)
#define TRIG_NARG(trg)		((trg)->narg)
#define TRIG_VARS(trg)		((trg)->var_list)
#define TRIG_DEPTH(trg)		((trg)->depth)
#define TRIG_WAIT(trg)		((trg)->wait_event)

#define VAR_NAME(var)		((var)->name)
#define VAR_VALUE(var)		((var)->value)


/* modes for script_driver */
#define TRIG_NEW                0	     /* trigger starts from top  */
#define TRIG_RESTART            1	     /* trigger restarting       */

#define MAX_SCRIPT_DEPTH      10          /* maximum depth triggers can
					     recurse into each other */

/* function protos from scripts.cc */
void add_var(struct trig_var_data **var_list, char *name, char *value);
int script_driver(game_data *go, struct script_data *script,
		  struct trigger_data *trig, int mode);

void assign_script_cmd_ptrs(void);
void assign_obj_cmd_ptrs(void);
void kill_obj_cmd_ptrs(void);

extern struct trig_type_table trig_types[];
