#ifndef __LIBDB__
#define __LIBDB__

int			db_arg(int opt);
void			db_init(void);		/* note: call AFTER db_arg */
void			db_path(std::string& path, 
				const std::string& dir,
				const std::string& file);
void			db_boot_mobiles(void);
void			db_boot_objects(void);
void			db_boot_spells(void);
struct char_data*	db_load_player(const char* name);
PlayerDir*		db_open_players(void);

#define	DBARGS		"L:d:fo:m:w:z:"

extern std::string	lib_dir;
extern std::string	player_dir;
extern std::string	obj_file;
extern std::string	mob_file;
extern std::string	wld_file;
extern std::string	zon_file;

#endif
