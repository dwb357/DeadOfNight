/*
 * Copr. 2000 David W. Berry -- All Rights Reserved
*
*  $Author: dwb $
*  $Date: 2002/05/22 06:23:27 $
*  $Revision: 1.6.2.1 $
*/

#include "system.h"

#include <cstdio>

#include "structs.h"
#include "config.h"
#include "comm.h"
#include "sstring.h"
#include "utils.h"
#include "utility.h"
#include "interp.h"
#include "siteban.h"
#include "security.h"

#ifdef HAVE_GDBM_H
#include <gdbm.h>
#include "gdbm_helper.h"
#endif

bool track_bad_password(descriptor_data* d, const char* guess) {
    // log all bad attempts to detect patterns, probably shouldn't log
    // the attempts to protect from legitimate mistakes.  At least
    // this just goes to the log-file and NOT to all logged in immortals...
    char_data* tmp_char = FindChar(d->character);
    print_slog("Bad Password Attempt: site=%s, name=%s, password=%s",
               d->hostname.data(),
               tmp_char? GET_REAL_NAME(tmp_char) : "<NULL>",
               guess);

    // give them 3 shots to get the right password
    if(++d->pwd_attempt < 3) {
        set_connected(d, CON_NAME);
        return true;
    }

    // let immortals know what's happening
    print_log("Excessive Password Failures: site=%s, name=%s",
              d->hostname.data(),
              tmp_char?GET_REAL_NAME(tmp_char):"<NULL>");

    // drop them for excessive failures
    set_connected(d, CON_DISCONNECT);

#ifdef HAVE_GDBM_H
    // track how often this site has been dumped for bad attempts
    GDBM_FILE	file = gdbm_open(BAD_PASSWORDS,
                               2048,
                               GDBM_WRCREAT,
                               0666,
                               0);

    // search for an existing entry
    GDBM_Datum	key(d->hostname.data());
    GDBM_Datum	content(gdbm_fetch(file, key));
    int		attempts = content;

    // update the failure count
    attempts += 1;

    // store the new value
    content = attempts;
    gdbm_store(file, key, content, GDBM_REPLACE);

    // now that we're done with the database file, close it
    gdbm_close(file);

    // bump the attempt count and check for excessive failures
    if(attempts > 4) {
        // ban the site if warranted
        add_ban(FALSE, d->hostname, NULL, -1, "Excessive bad passwords");

        // let imms know what's up
        print_log("Site banned for excessive bad passwords:  site=%s",
                  d->hostname.data());
    }
#endif

    // not ok to proceed in any case
    return false;
}


