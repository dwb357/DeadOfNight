#ifndef SITEBAN_H
#define SITEBAN_H

void do_siteban(struct char_data *ch, char *argument, int cmd);
void boot_bans(void);
void kill_bans(void);

enum CheckBans {
    checkConnect,		// can site connect
    checkCreate,		// can site create new chars
    checkLogin			// can site login old chars
};

bool BanCheck(struct descriptor_data* data, CheckBans check);

#endif
