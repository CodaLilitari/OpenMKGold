/* SDL player options. All paths from the installation are relative to the
 * executable. Explicit command-line paths are relative to the caller.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef OPENMKGOLD_PLAYER_H
#define OPENMKGOLD_PLAYER_H
#ifndef MKG_HEADLESS
#include "session.h"
#include "kr_hifi.h"
#include <SDL3/SDL.h>

enum { MAX_SHOTS = 96, MAX_BINDINGS = 8, PATH_BYTES = 4096 };
struct mkg_options {
    struct mkg_session session;
    const char *disc, *bindings[MAX_BINDINGS], *cards, *states, *load, *save;
    const char *textures, *dump, *cdda, *sound_pack, *preview;
    unsigned binding_count, scale, msaa, ramp, limit, save_at;
    enum kr_hifi_mode hd_sound;
    int fullscreen, wide, refined, mute, vsync, fast, print, wait, hidden;
    struct { unsigned at; const char *path; int taken; } shots[MAX_SHOTS];
    unsigned shot_count;
};

int mkg_options_read(struct mkg_options *opt, int argc, char **argv);
int mkg_player_restart(const char *program, struct mkg_options *opt, const kr_online_launch_req *room);
int mkg_picture(const char *filename);
int mkg_snapshot(kr_ctx *game, const char *path, int save);
void mkg_textures_finish(void);
int mkg_textures_start(const struct mkg_options *opt);
void mkg_textures_tick(void);

#endif
#endif
