/* The standalone host and the C game. See docs/port.md.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef OPENMKGOLD_GAME_H
#define OPENMKGOLD_GAME_H

#include "mkg_game.h"
#include "kr_raster.h"

#include <stddef.h>

/* Script entry points whose implementation is specific to the native player.
 * The address is a stable identifier from a file, never an executable pointer. */
#define GAME(address, name) void name(kr_ctx *c)

int mkg_load(const char *disc);
void mkg_start(kr_ctx *c);
int mkg_step(kr_ctx *c);
void mkg_report(void);
_Noreturn void mkg_error(const char *why, uint32_t address);
void mkg_render(kr_ctx *c, const kr_scene *scene, const kr_raster_state *state);
int mkg_read_file(const char *name, void *out, uint32_t capacity, uint32_t *size);
void mkg_rumble(unsigned player, int on);
void mkg_poll(kr_ctx *c);
uint32_t mkg_pad_held(unsigned player);
void mkg_advance_clock(void);
void mkg_audio_output(const int16_t *stereo, unsigned count);
void mkg_sound_frame(void);
void mkg_sound_skip(void);
int mkg_movie_headless(void);
#ifdef MKG_HEADLESS
static inline int mkg_movie_refined(void) { return 0; }
#else
int mkg_movie_refined(void);
#endif
int mkg_movie_present(const uint32_t *argb, unsigned width, unsigned height,
                      const int16_t *stereo, unsigned samples);
unsigned mkg_frame_number(void);
int mkg_graphics_call(kr_ctx *c, uint32_t address);
void mkg_graphics_reset(void);
void mkg_material_header(kr_ctx *c);
void mkg_card_frame(kr_ctx *c);
void mkg_sound_reset(void);
void mkg_buttons(unsigned player, uint32_t buttons, int plugged);

#endif
