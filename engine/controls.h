/* Native player input. The host owns SDL initialization and its event loop.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef OPENMKGOLD_CONTROLS_H
#define OPENMKGOLD_CONTROLS_H

#ifndef MKG_HEADLESS
#include <SDL3/SDL.h>
#include <stdint.h>

/* Initialize after SDL_INIT_GAMEPAD. An empty list keeps the game's defaults. */
int mkg_controls_start(const char *const *paths, unsigned count_paths, int online);
void mkg_controls_close(void);

/* Forward events even while suppressed. Modal buttons and sticks are ignored
 * until released or centred, and controllers can be unplugged at any time. */
void mkg_controls_event(const SDL_Event *event);
void mkg_controls_suppress(int active);

/* Read once per new frame. Online the peer contributes A, and its assigned
 * player number (zero based) identifies whose rumble to send to the pad. */
void mkg_controls_read(uint32_t held[4], int connected[4]);
void mkg_controls_local_port(unsigned port);
void mkg_rumble(unsigned player, int on);
#endif

#endif
