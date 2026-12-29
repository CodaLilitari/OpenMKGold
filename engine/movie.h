/* Playback from the original game disc.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef OPENMKGOLD_MOVIE_H
#define OPENMKGOLD_MOVIE_H

#include "game.h"

/* r4 selects an entry in the movie table, r5 enables Start to skip.
 * A skip returns 1 in r0. Completion or an absent entry returns 0. */
void mkg_play_movie(kr_ctx *c);
#ifndef MKG_HEADLESS
int mkg_preview_intro(const char *profile);
#endif

#endif
