#ifndef ACT_H
#define ACT_H

/*
*  $Author: dwb $
*  $Date: 1998/03/03 03:16:10 $
*  $Revision: 1.23 $
*/

int shifter_form_test(int position);
int shifter_plate_test(int position);
void trans_affects(struct char_data *from, struct char_data *to);
void stop_all_followers(struct char_data *ch);
void hide_test(struct char_data *ch, int cmd);

void do_abort(struct char_data *ch, char *arg, int cmd);
void do_action(struct char_data *ch, char *arg, int cmd);
void do_adrenalize(struct char_data *ch, char *arg, int cmd);
void do_advance(struct char_data *ch, char *arg, int cmd);
void do_afk(struct char_data *ch, char *arg, int cmd);
void do_aggressive(struct char_data *ch, char *arg, int cmd);
void do_alias(struct char_data *ch, char *arg, int cmd);
void do_animal_friendship(struct char_data *ch, char *arg, int cmd);
void do_ansum(struct char_data* ch, char* argument, int cmd);
void do_ask(struct char_data *ch, char *arg, int cmd);
void do_assist(struct char_data *ch, char *arg, int cmd);
void do_at(struct char_data *ch, char *arg, int cmd);
void do_attach(struct char_data *ch, char *argument, int cmd);
void do_attribute(struct char_data *ch, char *arg, int cmd); /* jdb 11-6 */
void do_auth(struct char_data *ch, char *arg, int cmd); /* jdb 3-1 */
void do_autoexit(struct char_data *ch, char *arg, int cmd);
void do_backstab(struct char_data *ch, char *arg, int cmd);
void do_bash(struct char_data* ch, char* argument, int cmd);
void do_beep(struct char_data *ch, char *arg, int cmd);
void do_berserk(struct char_data *ch, char *arg, int cmd);
void do_bet(struct char_data *ch, char *arg, int cmd);
void do_bind(struct char_data *ch, char *arg, int cmd);
void do_blessing(struct char_data *ch, char *arg, int cmd);
void do_bowyery(struct char_data *ch, char *argument, int command);
void do_brainstorm(struct char_data *ch, char *arg, int cmd);
void do_breath(struct char_data *ch, char *arg, int cmd);
void do_brew(struct char_data *ch, char *arg, int cmd);
void do_brief(struct char_data *ch, char *arg, int cmd);
void do_bug(struct char_data *ch, char *arg, int cmd);
void do_camouflage(struct char_data *ch, char *argument, int cmd);
void do_canibalize(struct char_data *ch, char *arg, int cmd);
void do_cast(struct char_data *ch, char *arg, int cmd);
void do_chameleon(struct char_data *ch, char *argument, int cmd);
void do_circle(struct char_data *ch, char *arg, int cmd);
void do_clan(struct char_data* ch, char* arg, int cmd);
void do_clans(struct char_data* ch, char* arg, int cmd);
void do_close(struct char_data *ch, char *arg, int cmd);
void do_cls(struct char_data *ch, char *arg, int cmd);
void do_cocoon(struct char_data *ch, char *argument, int cmd);
void do_color(struct char_data *ch, char *arg, int cmd);
void do_commands(struct char_data *ch, char *arg, int cmd);
void do_compact(struct char_data *ch, char *argument, int cmd);
void do_consecrate(struct char_data* ch, char* argument, int cmd);
void do_consider(struct char_data *ch, char *arg, int cmd);
void do_contract(struct char_data *ch, char *arg, int cmd);
void do_craft(struct char_data *ch, char *arg, int cmd);
void do_create(struct char_data *ch, char *arg, int cmd); /* smg 6-7 */
void do_credits(struct char_data *ch, char *argument, int cmd);
void do_creeping_doom(struct char_data* ch, char* argument, int cmd);
void do_csocket(struct char_data *ch, char *arg, int cmd);
void do_debug(struct char_data *ch, char *arg, int cmd);
void do_delete(struct char_data* ch, char* arg, int cmd);
void do_describe(struct char_data* ch, char* arg, int cmd);
void do_desecrate(struct char_data* ch, char* arg, int cmd);
void do_diagnose(struct char_data* ch, char *arg, int cmd);
void do_disarm(struct char_data* ch, char* argument, int cmd);
void do_dispel(struct char_data* ch, char* arg, int cmd);
void do_display(struct char_data *ch, char *arg, int cmd);
void do_donate(struct char_data *ch, char *arg, int cmd);
void do_doorbash(struct char_data *ch, char *arg, int cmd);
void do_drain_mana(struct char_data *ch, char *arg, int cmd);
void do_drink(struct char_data *ch, char *arg, int cmd);
void do_drop(struct char_data* ch, char* argument, int cmd);
void do_eat(struct char_data* ch, char* argument, int cmd);
void do_echo(struct char_data *ch, char *argument, int cmd);
void do_edit(struct char_data *ch, char *arg, int cmd); /* jdb 9-29 */
void do_emote(struct char_data* ch, char* argument, int cmd);
void do_enter(struct char_data *ch, char *arg, int cmd);
void do_equipment(struct char_data *ch, char *argument, int cmd);
void do_events(struct char_data *ch, char *argument, int cmd);
void do_examine(struct char_data *ch, char *arg, int cmd);
void do_exit(struct char_data *ch, char *argument, int cmd);
void do_exits(struct char_data *ch, char *arg, int cmd);
void do_expset(struct char_data *ch, char *arg, int cmd);
void do_farlook(struct char_data *ch, char *arg, int cmd);
void do_fill(struct char_data *ch, char *arg, int cmd); /* jdb 2-9 */
void do_finger(struct char_data* ch, char* arg, int cmd);
void do_fire(struct char_data* ch, char* argument, int cmd);
void do_flags(struct char_data *ch, char *arg, int cmd);
void do_flee(struct char_data* ch, char* argument, int cmd);
void do_fletchery(struct char_data *ch, char *argument, int command);
void do_follow(struct char_data *ch, char *arg, int cmd);
void do_force(struct char_data* ch, char* argument, int cmd);
void do_form(struct char_data* ch, char* argument, int cmd);
void do_freeze(struct char_data *ch, char *arg, int cmd);
void do_gain(struct char_data *ch, char *arg, int cmd); /* jdb 1-19 */
void do_gateway(struct char_data *ch, char *arg, int cmd);
void do_gateway(struct char_data *ch, char *arg, int cmd);
void do_get(struct char_data* ch, char* argument, int cmd);
void do_gills(struct char_data *ch, char *argument, int cmd);
void do_give(struct char_data *ch, char *arg, int cmd);
void do_goto(struct char_data *ch, char *arg, int cmd);
void do_grab(struct char_data *ch, char *argument, int cmd);
void do_great_sight(struct char_data *ch, char *arg, int cmd);
void do_group(struct char_data *ch, char *arg, int cmd);
void do_guard(struct char_data *ch, char *arg, int cmd);
void do_help(struct char_data *ch, char *argument, int cmd);
void do_helptopics(struct char_data *ch, char *arg, int cmd);
void do_heroic_rescue(struct char_data *ch, char *arg, int cmd);
void do_herolist(struct char_data *ch, char *arg, int cmd);
void do_hi(struct char_data *ch, char *arg, int cmd);
void do_hide(struct char_data* ch, char* argument, int cmd);
void do_highfive(struct char_data *ch, char *arg, int cmd); /* jdb 10-30 */
void do_hit(struct char_data *ch, char *argument, int cmd);
void do_holy_warcry(struct char_data* ch, char* argument, int cmd);
void do_home(struct char_data *ch, char *arg, int cmd);
void do_hunt(struct char_data *ch, char *arg, int cmd);
void do_hypnosis(struct char_data *ch, char *arg, int cmd);
void do_idea(struct char_data *ch, char *arg, int cmd);
void do_illusionary_shroud(struct char_data* ch, char* argument, int cmd);
void do_imotd(struct char_data *ch, char *arg, int cmd);
void do_info(struct char_data *ch, char *arg, int cmd);
void do_instazone(struct char_data *ch, char *arg, int cmd); /* jdb 12-3 */
void do_insult(struct char_data *ch, char *argument, int cmd);
void do_inventory(struct char_data *ch, char *argument, int cmd);
void do_invis(struct char_data *ch, char *arg, int cmd);
void do_invisibility(struct char_data *ch, char *arg, int cmd);
void do_invoke(struct char_data *ch, char *arg, int cmd);
void do_judge(struct char_data *ch, char *arg, int cmd);
void do_junk(struct char_data *ch, char *arg, int cmd); /* jdb 12-17 */
void do_kick(struct char_data* ch, char* argument, int cmd);
void do_kil(struct char_data *ch, char *arg, int cmd);
void do_kill(struct char_data *ch, char *argument, int cmd);
void do_last(struct char_data *ch, char *argument, int cmd);
void do_last_rite(struct char_data* ch, char* argument, int cmd);
void do_lay_on_hands(struct char_data* ch, char* argument, int cmd);
void do_leave(struct char_data *ch, char *arg, int cmd);
void do_levels(struct char_data *ch, char *arg, int cmd);
void do_levitate(struct char_data *ch, char *arg, int cmd);
void do_load(struct char_data* ch, char* argument, int cmd);
void do_lock(struct char_data* ch, char* argument, int cmd);
void do_look(struct char_data* ch, char* argument, int cmd);
void do_make(struct char_data *ch, char *arg, int cmd);
void do_meditation(struct char_data *ch, char *arg, int cmd);
void do_melt(struct char_data *ch, char *arg, int cmd);
void do_more(struct char_data* ch, char* arg, int cmd);
void do_mortal_set(struct char_data* ch, char* arg, int cmd);
void do_mount(struct char_data *ch, char *arg, int cmd);
void do_move(struct char_data* ch, char* argument, int cmd);
void do_myspells(struct char_data *ch, char *arg, int cmd);
void do_name(struct char_data* ch, char* argument, int cmd);
void do_news(struct char_data *ch, char *argument, int cmd);
void do_nohassle(struct char_data *ch, char *argument, int cmd);  /* jdb 9-6 */
void do_noshout(struct char_data *ch, char *argument, int cmd);
void do_not_here(struct char_data *ch, char *argument, int cmd);
void do_notell(struct char_data *ch, char *arg, int cmd);
void do_offer(struct char_data *ch, char *arg, int cmd);
void do_ongoing_mana(struct char_data* ch, char* arg, int cmd);
void do_open(struct char_data *ch, char *arg, int cmd);
void do_order(struct char_data *ch, char *arg, int cmd);
void do_page(struct char_data *ch, char *arg, int cmd);
void do_passwd(struct char_data *ch, char *arg, int cmd); /* jdb 2-6 */
void do_peek(struct char_data *ch, char *arg, int cmd);
void do_phantasmal_killer(struct char_data *ch, char *arg, int cmd);
void do_pick(struct char_data *ch, char *arg, int cmd);
void do_plate(struct char_data *ch, char *arg, int cmd);
void do_policy(struct char_data *ch, char *argument, int cmd);
void do_poofin(struct char_data *ch, char *arg, int cmd);
void do_poofout(struct char_data *ch, char *arg, int cmd);
void do_pose(struct char_data *ch, char *argument, int cmd);
void do_pour(struct char_data *ch, char *arg, int cmd);
void do_practice(struct char_data *ch, char *arg, int cmd);
void do_prayer(struct char_data* ch, char* argument, int cmd);
void do_proc(struct char_data* ch, char* argument, int cmd);
void do_profile(struct char_data *ch, char *arg, int cmd);
void do_psi_attack(struct char_data* ch, char* argument, int cmd);
void do_pull(struct char_data *ch, char *argument, int cmd);  /* jdb 9-16 */
void do_purge(struct char_data *ch, char *arg, int cmd);
void do_push(struct char_data *ch, char *arg, int cmd);
void do_put(struct char_data *ch, char *argument, int cmd);
void do_quaff(struct char_data *ch, char *argument, int cmd);
void do_qui(struct char_data *ch, char *argument, int cmd);
void do_quick_draw(struct char_data *ch, char *argument, int cmd);
void do_quit(struct char_data *ch, char *argument, int cmd);
void do_ration(struct char_data *ch, char *arg, int cmd);
void do_read(struct char_data *ch, char *argument, int cmd);
void do_read_motd(struct char_data *ch, char *arg, int cmd);
void do_recite(struct char_data *ch, char *argument, int cmd);
void do_reimburse(struct char_data *ch, char *argument, int cmd);
void do_remove(struct char_data* ch, char* argument, int cmd);
void do_rent(struct char_data *ch, char *arg, int cmd);
void do_report(struct char_data *ch, char *arg, int cmd);
void do_reroll(struct char_data *ch, char *arg, int cmd);
void do_rescue(struct char_data* ch, char* argument, int cmd);
void do_rest(struct char_data* ch, char* argument, int cmd);
void do_restore(struct char_data* ch, char* argument, int cmd);
void do_retreat(struct char_data *ch, char *argument, int cmd);
void do_return(struct char_data* ch, char* argument, int cmd);
void do_rload(struct char_data *ch, char *arg, int cmd); /* jdb 10-5 */
void do_rsave(struct char_data *ch, char *arg, int cmd); /* jdb 10-5 */
void do_run(struct char_data *ch, char *arg, int cmd);
void do_save(struct char_data *ch, char *argument, int cmd);
void do_say(struct char_data* ch, char* argument, int cmd);
void do_scan(struct char_data *ch, char *arg, int cmd);
void do_score(struct char_data *ch, char *argument, int cmd);
void do_scry(struct char_data *ch, char *arg, int cmd);
void do_search(struct char_data *ch, char *arg, int cmd);
void do_set(struct char_data *ch, char *arg, int cmd); /* jdb 9-29 */
void do_shift(struct char_data *ch, char *argument, int cmd);
void do_shout(struct char_data* ch, char* argument, int cmd);
void do_show(struct char_data *ch, char *arg, int cmd);
void do_shutdow(struct char_data *ch, char *arg, int cmd);
void do_shutdown(struct char_data *ch, char *argument, int cmd);
void do_sing(struct char_data *ch, char *arg, int cmd);
void do_sip(struct char_data *ch, char *arg, int cmd);
void do_sit(struct char_data *ch, char *argument, int cmd);
void do_siteban(struct char_data *ch, char *argument, int cmd);
void do_sleep(struct char_data *ch, char *argument, int cmd);
void do_skills(struct char_data *ch, char *argument, int cmd);
void do_sneak(struct char_data *ch, char *arg, int cmd);
void do_snoop(struct char_data *ch, char *argument, int cmd);
void do_songs(struct char_data *ch, char *argument, int cmd);
void do_spell_shield(struct char_data *ch, char *arg, int cmd);
void do_spells(struct char_data *ch, char *arg, int cmd); /* jdb 11-6 */
void do_split(struct char_data *ch, char *arg, int cmd);
void do_sstat(char_data *ch, char *argument, int cmd);
void do_stand(struct char_data* ch, char* argument, int cmd);
void do_stat(struct char_data *ch, char *arg, int cmd);
void do_stats(struct char_data* ch, char* arg, int cmd);
void do_stay(struct char_data *ch, char *arg, int cmd);
void do_steal(struct char_data *ch, char *arg, int cmd);
void do_stealth(struct char_data *ch, char *argument, int cmd); /* jdb 9-17 */
void do_string(struct char_data *ch, char *arg, int cmd);
void do_stun(struct char_data* ch, char* argument, int cmd);
void do_sunray(struct char_data* ch, char* argument, int cmd);
void do_switch(struct char_data *ch, char *argument, int cmd);
void do_system(struct char_data *ch, char *argument, int cmd);  /* jdb 9-16 */
void do_tag(struct char_data *ch, char *arg, int cmd);
void do_tan(struct char_data *ch, char *arg, int cmd);
void do_taste(struct char_data *ch, char *arg, int cmd);
void do_tell(struct char_data* ch, char* argument, int cmd);
void do_tell_group(struct char_data* ch, char* argument, int cmd);
void do_terrain(struct char_data *ch, char *arg, int cmd);
void do_thorn(struct char_data* ch, char* argument, int cmd);
void do_thought_fortress(struct char_data *ch, char *argument, int cmd);
void do_throw(struct char_data* ch, char* argument, int cmd);
void do_thrust(struct char_data *ch, char *arg, int cmd);
void do_time(struct char_data *ch, char *arg, int cmd);
void do_title(struct char_data *ch, char *arg, int cmd); /* jdb 11-3 */
void do_track(struct char_data *ch, char *arg, int cmd); /* jdb 10-9 */
void do_trans(struct char_data *ch, char *argument, int cmd);
void do_trip(struct char_data *ch, char *argument, int cmd);
void do_typo(struct char_data *ch, char *arg, int cmd);
void do_unalias(struct char_data *ch, char *arg, int cmd);
void do_ungroup(struct char_data *ch, char *arg, int cmd);
void do_unlock(struct char_data* ch, char* argument, int cmd);
void do_uptime(struct char_data *ch, char *arg, int cmd); /* jdb 12-3 */
void do_use(struct char_data *ch, char *argument, int cmd);
void do_users(struct char_data *ch, char *arg, int cmd);
void do_viewfile(struct char_data *ch, char *arg, int cmd);
void do_wake(struct char_data* ch, char* argument, int cmd);
void do_wear(struct char_data* ch, char* argument, int cmd);
void do_weather(struct char_data *ch, char *arg, int cmd);
void do_where(struct char_data *ch, char *arg, int cmd);
void do_whisper(struct char_data *ch, char *arg, int cmd);
void do_who(struct char_data *ch, char *argument, int cmd);
void do_wield(struct char_data* ch, char* argument, int cmd);
void do_wimp(struct char_data *ch, char *argument, int cmd);   /* jdb -8-16 */
void do_wings(struct char_data *ch, char *argument, int cmd);
void do_wizhelp(struct char_data *ch, char *argument, int cmd);
void do_wizlist(struct char_data *ch, char *arg, int cmd);
void do_wizlock(struct char_data *ch, char *arg, int cmd); /* jdb 10-15 */
void do_world(struct char_data *ch, char *arg, int cmd); /* jdb 11-6 */
void do_write(struct char_data *ch, char *arg, int cmd);
void do_zreset(struct char_data *ch, char *arg, int cmd);

int clearpath(struct char_data* ch, int room, int direc);
void Dismount(struct char_data* ch, struct char_data* h, int pos);

void DisplayOneMove(struct char_data* ch, int dir, int was_in);
void DisplayGroupMove(struct char_data* ch, int dir, int was_in, int total);
void DisplayMove(struct char_data* ch, int dir, int was_in, int total);

int MoveOne(struct char_data* ch, int dir);

int AddToCharHeap(struct char_data* heap[], int *top,
		  int total[], struct char_data* k);

struct char_data* get_char_linear(struct char_data* ch, const char* arg,
				  int* rf, int* df);
struct obj_data* get_object_in_equip_vis(struct char_data* ch, const char* arg,
					 struct obj_data *equipment[], int *j);
int can_see_linear(struct char_data* ch, struct char_data* targ,
		   int* rng, int* dir);

void do_start(struct char_data* ch);
void boot_social_messages(void);
void kill_social_messages(void);
void boot_pose_messages(void);
void kill_pose_messages(void);
const char* find_container(struct char_data* ch, 
			   const char* argument,
			   struct obj_data** obj,
			   int* dir);
void open_door(struct char_data* ch, int dir);

void name_from_drinkcon(struct obj_data* obj);
void name_to_drinkcon(struct obj_data* obj);
void weight_change_object(struct obj_data* obj, int weight);

int ValidMove( struct char_data *ch, int cmd);
void throw_weapon(struct obj_data *o, int dir, struct char_data *targ, 
                  struct char_data *ch, int att_type);
void list_char_in_room(struct char_data *list, struct char_data *ch);
void roll_abilities(struct char_data *ch);

void give_reimb_items(struct char_data* ch, int level);

bool use_breath(struct char_data* ch, char* argument, int cmd);

social_messg* find_action(int cmd);
social_messg* find_action(const char* name);

#endif
