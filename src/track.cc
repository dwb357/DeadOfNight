/*
 * Copr. 1994 David W. Berry -- All Rights Reserved
*									  *
*  $Author: smith $							  *
*  $Date: 2002/12/12 13:30:49 $						  *
*  $Revision: 1.22 $							  *
 */

#include "system.h"
#include "structs.h"
#include "config.h"
#include "track.h"
#include "db.h"
#include "constants.h"
#include "util_str.h"
#include "comm.h"
#include "utils.h"
#include "util_mem.h"
#include "utility.h"

#include <map>

/* build a path to the nearest character answering to name */
class ncir_data {
public:
    sstring_t	name;
    GAMEDATA	victim;
};

static bool named_char_in_room(int room_nr, void* c_data) {
    ncir_data*		ncir = reinterpret_cast<ncir_data*>(c_data);
    room_data*	roomp;

    if((roomp = real_roomp(room_nr)) != 0) {
        CHAR_IN_GDLIST(ch, roomp->people) {
            if(isname(ncir->name, GET_IDENT(ch))) {
                ncir->victim = ch->Ident();
                return true;
            }
        } END;
    }

    return false;
}

track_path* path_to_name(int in_room, char* name, int depth, int flags) {
    ncir_data	ncir = { name, 0 };
    track_path*	path;

    if((path = path_build(in_room, named_char_in_room,
                          &ncir, depth, flags)) != 0)
        path->victim = ncir.victim;

    return path;
}


/* build a path to the nearest character with the exact name */
class fnir_data {
public:
    sstring_t	name;
    GAMEDATA	victim;
};

static bool full_name_in_room(int room_nr, void* c_data) {
    fnir_data*		fnir = reinterpret_cast<fnir_data*>(c_data);
    room_data*	roomp;

    if((roomp = real_roomp(room_nr)) != 0) {
        CHAR_IN_GDLIST(ch, roomp->people) {
            if(ch->name == fnir->name) {
                fnir->victim = ch->Ident();
                return true;
            }
        } END;
    }

    return false;
}

track_path* path_to_full_name(int in_room, char* name,
                              int depth, int flags) {
    fnir_data		fnir;
    track_path*		path;

    fnir.name = name;
    fnir.victim = 0;

    if((path = path_build(in_room, full_name_in_room, &fnir,
                          depth, flags)) != 0)
        path->victim = fnir.victim;

    return path;
}


/* build a path to a specific character */
static bool char_in_room(int room_nr, void* c_data) {
    room_data*	roomp;

    if((roomp = real_roomp(room_nr)) != 0) {
        CHAR_IN_GDLIST(ch, roomp->people) {
            if(ch == reinterpret_cast<char_data*>(c_data))
                return true;
        } END;
    }

    return false;
}

track_path* path_to_char(int in_room, char_data* ch,
                         int depth, int flags) {
    track_path* path;

    if((path = path_build(in_room, char_in_room, ch, depth, flags)) != 0)
        path->victim = ch->Ident();

    return path;
}


/* build a path to a given room */
static bool same_room_nr(int room_nr, void* c_data) {
    return room_nr == reinterpret_cast<int>(c_data);
}

track_path* path_to_room(int in_room, int to_room, int depth, int flags) {
    return path_build(in_room, same_room_nr,
		      reinterpret_cast<void*>(to_room), depth, flags);
}

/* return the next step to take to get us to the target room */
int path_dir(int room_nr, track_path* path) {
    int		i, retry;

    char_data* tmp_ch = FindChar(path->victim);
    if(tmp_ch) {
        if(tmp_ch->mob_act & ACT_LURKER)
            return -1;

        if(tmp_ch->in_room == room_nr)
            return -1;

        if(tmp_ch->in_room != path->dest) {			/* make sure victim hasn't moved */
            for(i = 0 ; i < path->count ; ++i)
                if(path->moves[i].room_nr == tmp_ch->in_room)
                    break;	/* it's ok, they're still on our path */

            if((i >= path->count) && !path_rebuild(room_nr, path))
                return -1;
        }
    }

    for(retry = 1 ; retry > 0 ; retry--) {
        for(i = 0 ; i < path->count ; ++i)
            if(path->moves[i].room_nr == room_nr)
                return path->moves[i].dir;

        /* we aren't on the path any more, build it again if possible */
        if(!tmp_ch || !path_rebuild(room_nr, path))
            break;
    }

    return -1;
}


/* kill a path and associated */
void path_kill(track_path* path) {
    if(path) {
        if(!path->moves.empty())
            path->moves.erase(path->moves.begin(),path->moves.end());
        delete path;
    }
}

/* build a path to the nearest room for which predicate
   returns true */

#define GO_OK(exit)  (!IS_SET(exit->exit_info,EX_CLOSED)\
                 && (exit->to_room != NOWHERE))
#define GO_OK_SMARTER(exit)  (!IS_SET(exit->exit_info,EX_LOCKED)\
                 && (exit->to_room != NOWHERE))

class bp_elem {
public:
    bp_elem(void) {
        room_nr = -1;
        dir = -1;
    }
    bp_elem(int r, int d) {
        room_nr = r;
        dir = d;
    }

    int		room_nr;
    int		dir;
};



track_path* path_build(int in_room, build_path_func predicate,
                       void* c_data, int depth, int flags) {
    int			dir;
    int			count = 0;
    int			tmp_room = 0;
    room_data*		herep;
    room_data*		therep;
    room_data*		startp;
    room_direction_data*exitp;
    track_path*		path = 0;

    list<int, ptrfree>	queue;
    map<int, bp_elem, less<int>, ptrfree>	visited;
    map<int, bp_elem, less<int>, ptrfree>	it;
    bp_elem			elem;

    /* If start = destination we are done */
    if ((predicate)(in_room, c_data))
        return NULL;

    startp = real_roomp(in_room);

    visited[in_room] = bp_elem(in_room, -1);

    queue.push_back(in_room);

    while(!path && !queue.empty()) {
        int room_nr = queue.front();
        queue.erase(queue.begin());

        herep = real_roomp(room_nr);

        for(dir = 0 ; !path && dir <= 5 ; ++dir) {
            exitp = herep->dir_option[dir];
            if (exit_ok(exitp, &therep) &&
                    !IS_SET(therep->room_flags, DEATH) &&
                    (IS_SET(flags, HUNT_GLOBAL)
                     || (startp->zone == therep->zone)) &&
                    (IS_SET(flags, HUNT_THRU_DOORS)
                     ? GO_OK_SMARTER(exitp) : GO_OK(exitp)) &&
                    visited.find(tmp_room = exitp->to_room) == visited.end()) {
                /* next room */
                if((predicate)(tmp_room, c_data)) {
                    /* create the path itself */
                    path = new track_path;
                    path->moves.resize(count + 1);
                    path->dest = tmp_room;
                    path->flags = flags;
                    path->depth = depth;
                    path->search = count;

                    path->moves[0].dir = dir;
                    path->moves[0].room_nr = room_nr;
                    path->count = 1;

                    /* walk the hash table chain of directions */
                    while(room_nr != in_room) {
                        elem = visited[room_nr];

                        if(elem.room_nr == -1)
                            break;
                        path->moves[path->count].dir = elem.dir;
                        path->moves[path->count++].room_nr = elem.room_nr;
                        room_nr = elem.room_nr;
                    }
                } else if(++count < depth) {
                    /* put room on queue */
                    queue.push_back(tmp_room);

                    /* mark the room as visited */
                    visited[tmp_room] = bp_elem(room_nr, dir);
                }
            }
        }
    }

    return path;
}

track_path* path_rebuild(int from_room, track_path* path) {
    track_path*	new_path;

    if(!path)
        return NULL;
    char_data* tmp_ch = FindChar(path->victim);
    if(!tmp_ch)
        return NULL;

    new_path = path_to_char(from_room, tmp_ch, path->depth, path->flags);
    if(!new_path)
        return NULL;

    path->moves = new_path->moves;

    path->count = new_path->count;

    path_kill(new_path);

    return path;
}

void do_path(COMMAND_ARGS) {
    char		name[MAX_INPUT_LENGTH];
    track_path*		path;
    char		directs[MAX_INPUT_LENGTH];
    char*		dir;
    int			next;

    only_argument(argument, name);

    if(!name[0]) {
        send_to_char("find path to who?\n\r", ch);
        return;
    }

    if(!(path = path_to_name(ch->in_room, name,
                             GET_TRUST(ch) * 5000,
                             HUNT_GLOBAL | HUNT_THRU_DOORS))) {
        send_to_char("can't find 'em\n\r", ch);
        return;
    }

    dir = directs;

    if(path->count > (MAX_INPUT_LENGTH - 4))
        send_to_char("Path too long\n\r", ch);
    else {
        for(next = path->count - 1 ; next >= 0 ; next--)
            *dir++ = dirs[path->moves[next].dir][0];

        *dir++ = '\n';
        *dir++ = '\r';
        *dir = 0;

        print_ch(ch, "path count:     %d\n\r", path->count);
        print_ch(ch, "rooms searched: %d\n\r", path->search);
        char_data* tmp_ch = FindChar(path->victim);
        print_ch(ch, "shortest route to %s\n\r", tmp_ch ? GET_NAME(tmp_ch).c_str():"unknown");
        send_to_char(directs, ch);
    }

    path_kill(path);
}
