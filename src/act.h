#ifndef ACT_H
#define ACT_H

/*
 * Copyright 1998-9 - David W. Berry - All Rights Reserved
 *
*  $Author: dwb $
*  $Date: 2002/05/22 06:23:24 $
*  $Revision: 1.51.4.1 $
*/

#include "structs.h"

int shifter_form_test(int position);
int shifter_plate_test(int position);
void trans_affects(char_data *from, char_data *to);
void stop_all_followers(char_data *ch);
void hide_test(char_data *ch, int cmd);

#define COMMAND_ARGS	char_data* ch, const char* argument, int cmd
#define ADD_COMMAND(name)	\
void do_##name(COMMAND_ARGS)

ADD_COMMAND(abort);
ADD_COMMAND(action);
ADD_COMMAND(adrenalize);
ADD_COMMAND(advance);
ADD_COMMAND(afk);
ADD_COMMAND(aggressive);
ADD_COMMAND(alias);
ADD_COMMAND(animal_friendship);
ADD_COMMAND(ansum);
ADD_COMMAND(appraise);
ADD_COMMAND(ask);
ADD_COMMAND(assist);
ADD_COMMAND(at);
ADD_COMMAND(attach);
ADD_COMMAND(attribute);
ADD_COMMAND(auth);
ADD_COMMAND(autoexit);
ADD_COMMAND(backstab);
ADD_COMMAND(bash);
ADD_COMMAND(beep);
ADD_COMMAND(berserk);
ADD_COMMAND(bind);
ADD_COMMAND(blacklist);
ADD_COMMAND(bleed);
ADD_COMMAND(blessing);
ADD_COMMAND(bolt);
ADD_COMMAND(bowyery);
ADD_COMMAND(brainstorm);
ADD_COMMAND(breath);
ADD_COMMAND(brew);
ADD_COMMAND(brief);
ADD_COMMAND(bug);
ADD_COMMAND(camouflage);
ADD_COMMAND(canibalize);
ADD_COMMAND(cast);
ADD_COMMAND(chameleon);
ADD_COMMAND(channels);
ADD_COMMAND(charge);
ADD_COMMAND(circle);
ADD_COMMAND(clan);
ADD_COMMAND(clans);
ADD_COMMAND(climb);
ADD_COMMAND(close);
ADD_COMMAND(cls);
ADD_COMMAND(cocoon);
ADD_COMMAND(color);
ADD_COMMAND(comm);
ADD_COMMAND(commands);
ADD_COMMAND(compact);
ADD_COMMAND(compare);
ADD_COMMAND(consecrate);
ADD_COMMAND(consider);
ADD_COMMAND(contract);
ADD_COMMAND(craft);
ADD_COMMAND(create);
ADD_COMMAND(credits);
ADD_COMMAND(creeping_doom);
ADD_COMMAND(csocket);
ADD_COMMAND(deafen);
ADD_COMMAND(debug);
ADD_COMMAND(delete);
ADD_COMMAND(describe);
ADD_COMMAND(desecrate);
ADD_COMMAND(diagnose);
ADD_COMMAND(dirt_throw);
ADD_COMMAND(disarm);
ADD_COMMAND(dispel);
ADD_COMMAND(display);
ADD_COMMAND(donate);
ADD_COMMAND(doorbash);
ADD_COMMAND(drain_mana);
ADD_COMMAND(drink);
ADD_COMMAND(drop);
ADD_COMMAND(eat);
ADD_COMMAND(echo);
ADD_COMMAND(edit);
ADD_COMMAND(emote);
ADD_COMMAND(empty);
ADD_COMMAND(enter);
ADD_COMMAND(equipment);
ADD_COMMAND(events);
ADD_COMMAND(examine);
ADD_COMMAND(exit);
ADD_COMMAND(exits);
ADD_COMMAND(expset);
ADD_COMMAND(farlook);
ADD_COMMAND(fill);
ADD_COMMAND(finger);
ADD_COMMAND(fire);
ADD_COMMAND(flags);
ADD_COMMAND(flee);
ADD_COMMAND(fletchery);
ADD_COMMAND(follow);
ADD_COMMAND(force);
ADD_COMMAND(form);
ADD_COMMAND(freeze);
ADD_COMMAND(gain);
ADD_COMMAND(gateway);
ADD_COMMAND(gateway);
ADD_COMMAND(get);
ADD_COMMAND(gills);
ADD_COMMAND(give);
ADD_COMMAND(goto);
ADD_COMMAND(grab);
ADD_COMMAND(great_sight);
ADD_COMMAND(group);
ADD_COMMAND(guard);
ADD_COMMAND(help);
ADD_COMMAND(helptopics);
ADD_COMMAND(heroic_rescue);
ADD_COMMAND(herolist);
ADD_COMMAND(hi);
ADD_COMMAND(hide);
ADD_COMMAND(highfive);
ADD_COMMAND(hit);
ADD_COMMAND(holy_warcry);
ADD_COMMAND(home);
ADD_COMMAND(hypnosis);
ADD_COMMAND(idea);
ADD_COMMAND(illusionary_shroud);
ADD_COMMAND(imotd);
ADD_COMMAND(info);
ADD_COMMAND(instazone);
ADD_COMMAND(insult);
ADD_COMMAND(inventory);
ADD_COMMAND(invis);
ADD_COMMAND(invisibility);
ADD_COMMAND(invoke);
ADD_COMMAND(java);
ADD_COMMAND(judge);
ADD_COMMAND(junk);
ADD_COMMAND(keywords);
ADD_COMMAND(kick);
ADD_COMMAND(kil);
ADD_COMMAND(kill);
ADD_COMMAND(last);
ADD_COMMAND(last_rite);
ADD_COMMAND(lay_on_hands);
ADD_COMMAND(leave);
ADD_COMMAND(legendlist);
ADD_COMMAND(levels);
ADD_COMMAND(levitate);
ADD_COMMAND(load);
ADD_COMMAND(lock);
ADD_COMMAND(look);
ADD_COMMAND(lore);
ADD_COMMAND(make);
ADD_COMMAND(meditation);
ADD_COMMAND(melt);
ADD_COMMAND(more);
ADD_COMMAND(mortal_set);
ADD_COMMAND(mount);
ADD_COMMAND(move);
ADD_COMMAND(myspells);
ADD_COMMAND(name);
ADD_COMMAND(news);
ADD_COMMAND(nohassle);
ADD_COMMAND(noshout);
ADD_COMMAND(not_here);
ADD_COMMAND(notell);
ADD_COMMAND(offer);
ADD_COMMAND(ongoing_mana);
ADD_COMMAND(open);
ADD_COMMAND(order);
ADD_COMMAND(page);
ADD_COMMAND(palm);
ADD_COMMAND(passwd);
ADD_COMMAND(phantasmal_killer);
ADD_COMMAND(pick);
ADD_COMMAND(place);
ADD_COMMAND(plate);
ADD_COMMAND(policy);
ADD_COMMAND(poofin);
ADD_COMMAND(poofout);
ADD_COMMAND(pose);
ADD_COMMAND(pour);
ADD_COMMAND(practice);
ADD_COMMAND(prayer);
ADD_COMMAND(proc);
ADD_COMMAND(profile);
ADD_COMMAND(psi_attack);
ADD_COMMAND(pull);
ADD_COMMAND(purge);
ADD_COMMAND(push);
ADD_COMMAND(put);
ADD_COMMAND(quaff);
ADD_COMMAND(qui);
ADD_COMMAND(quick_draw);
ADD_COMMAND(quit);
ADD_COMMAND(ration);
ADD_COMMAND(read);
ADD_COMMAND(read_motd);
ADD_COMMAND(recite);
ADD_COMMAND(reimburse);
ADD_COMMAND(remove);
ADD_COMMAND(rent);
ADD_COMMAND(report);
ADD_COMMAND(reroll);
ADD_COMMAND(rescue);
ADD_COMMAND(rest);
ADD_COMMAND(restore);
ADD_COMMAND(retreat);
ADD_COMMAND(return);
ADD_COMMAND(riddle);
ADD_COMMAND(rload);
ADD_COMMAND(rsave);
ADD_COMMAND(run);
ADD_COMMAND(save);
ADD_COMMAND(say);
ADD_COMMAND(scan);
ADD_COMMAND(score);
ADD_COMMAND(scry);
ADD_COMMAND(search);
ADD_COMMAND(set);
ADD_COMMAND(shapeshift);
ADD_COMMAND(shift);
ADD_COMMAND(shout);
ADD_COMMAND(show);
ADD_COMMAND(shutdow);
ADD_COMMAND(shutdown);
ADD_COMMAND(sing);
ADD_COMMAND(sip);
ADD_COMMAND(sit);
ADD_COMMAND(siteban);
ADD_COMMAND(skills);
ADD_COMMAND(sleep);
ADD_COMMAND(sneak);
ADD_COMMAND(snoop);
ADD_COMMAND(songs);
ADD_COMMAND(spell_shield);
ADD_COMMAND(spells);
ADD_COMMAND(split);
ADD_COMMAND(sstat);
ADD_COMMAND(stand);
ADD_COMMAND(stat);
ADD_COMMAND(stats);
ADD_COMMAND(steal);
ADD_COMMAND(stealth);
ADD_COMMAND(string);
ADD_COMMAND(stun);
ADD_COMMAND(sunray);
ADD_COMMAND(swindle);
ADD_COMMAND(switch)
;
ADD_COMMAND(system);
ADD_COMMAND(tag);
ADD_COMMAND(tan);
ADD_COMMAND(taste);
ADD_COMMAND(taunt);
ADD_COMMAND(tell);
ADD_COMMAND(tell_group);
ADD_COMMAND(terrain);
ADD_COMMAND(thorn);
ADD_COMMAND(thought_fortress);
ADD_COMMAND(throw);
ADD_COMMAND(thrust);
ADD_COMMAND(time);
ADD_COMMAND(title);
ADD_COMMAND(track);
ADD_COMMAND(trans);
ADD_COMMAND(trip);
ADD_COMMAND(tune);
ADD_COMMAND(typo);
ADD_COMMAND(unalias);
ADD_COMMAND(ungroup);
ADD_COMMAND(unlock);
ADD_COMMAND(uptime);
ADD_COMMAND(use);
ADD_COMMAND(users);
ADD_COMMAND(viewfile);
ADD_COMMAND(wake);
ADD_COMMAND(wear);
ADD_COMMAND(weather);
ADD_COMMAND(where);
ADD_COMMAND(whisper);
ADD_COMMAND(who);
ADD_COMMAND(wield);
ADD_COMMAND(wimp);
ADD_COMMAND(wings);
ADD_COMMAND(wizhelp);
ADD_COMMAND(wizlist);
ADD_COMMAND(wizlock);
ADD_COMMAND(world);
ADD_COMMAND(write);
ADD_COMMAND(zreset);


int clearpath(char_data* ch, int room, int direc);
void Dismount(char_data* rider, int pos);
void ThrowRider(char_data* horse, int pos);

void DisplayOneMove(char_data* ch, int dir, int was_in);
void DisplayGroupMove(char_data* ch, int dir, int was_in, int total);
void DisplayMove(char_data* ch, int dir, int was_in, int total);

int MoveOne(char_data* ch, int dir);

int AddToCharHeap(char_data* heap[], int *top,
                  int total[], char_data* k);

char_data* get_char_linear(char_data* ch, const char* arg,
                           int* rf, int* df);
obj_data* get_object_in_equip_vis(char_data* ch, const char* arg,
                                  GAMEDATA equipment[], int *j);
int can_see_linear(char_data* ch, char_data* targ,
                   int* rng, int* dir);

void do_start(char_data *ch);
void boot_social_messages(void);
void kill_social_messages(void);
void boot_pose_messages(void);
void kill_pose_messages(void);
const char* find_container(char_data* ch,
                           const char* argument,
                           obj_data** obj,
                           int* dir);
void open_door(char_data* ch, int dir);

void name_from_drinkcon(obj_data* obj);
void name_to_drinkcon(obj_data* obj);
void weight_change_object(obj_data* obj, int weight);

int ValidMove( char_data *ch, int cmd);
int RawMove(char_data *ch, int dir);
void throw_weapon(obj_data *o, int dir, char_data *targ,
                  char_data *ch, int att_type);
void list_char_in_room(GDLIST& list, char_data *ch);
void roll_abilities(char_data *ch);

void give_reimb_items(char_data* ch, int level);

bool use_breath(char_data* ch, const char* argument, int cmd);

social_messg* find_action(int cmd);
social_messg* find_action(const char* name);

bool get_object(char_data* ch, obj_data* obj,
                obj_data* cont, bool hide);
bool drop_object(char_data* ch, obj_data* obj, bool hide);
bool give_object(char_data* ch, obj_data* obj, char_data* vict, bool hide);
bool put_object(char_data* ch, obj_data* obj, obj_data* cont, bool hide);
void look_room(char_data* ch, room_data* rp);

#endif
