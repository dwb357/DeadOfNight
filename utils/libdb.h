int			db_arg(int opt);
void			db_init(void);		/* note: call AFTER db_arg */
void			db_path(char** path, 
				const char* dir,
				const char* file);
void			db_boot_mobiles(void);
void			db_boot_objects(void);
void			db_boot_spells(void);
struct char_data*	db_load_player(const char* name, int parts);
PlayerDir*		db_open_players(void);

extern const char*	lib_dir;
extern char*	player_dir;
extern char*	obj_file;
extern char*	mob_file;
extern char*	wld_file;
extern char*	zon_file;
