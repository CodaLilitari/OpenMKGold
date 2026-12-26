/* Native frame boundaries, input synchronisation and player callbacks.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef OPENMKGOLD_SESSION_H
#define OPENMKGOLD_SESSION_H

#include "game.h"
#include "kr/kr_overlay.h"

struct mkg_session {
    kr_online_launch_req room;
    int classic;
    int agent;
    int (*pump)(void);
    const char *hashes;
};

int mkg_connect(const struct mkg_session *options);
int mkg_session_start(kr_ctx *game);
int mkg_session_frame(kr_ctx *game, const uint32_t held[4], const int plugged[4]);
int mkg_session_end(kr_ctx *game);
int mkg_restart(kr_online_launch_req *request);
int mkg_replaying(void);
int mkg_ahead(void);
void mkg_observe(kr_ctx *game, char *out, unsigned size);

/* The overlay producer and consumer are both owned by the player. */
int kr_overlay_has_callbacks(void);
int kr_overlay_is_modal(void);
int kr_overlay_dispatch_event(const kr_overlay_event *event);
void kr_overlay_run_draw(void);

#endif
