#ifndef SITEBAN_H
#define SITEBAN_H

void do_wizlock(struct char_data *ch, char *argument, int cmd);
void boot_bans(void);
void kill_bans(void);
bool BanCheck(struct descriptor_data* data);

#endif
