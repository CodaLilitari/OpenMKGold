/* Optional, offline video replacements. Neither player changes the game clock.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_CINEMA_H
#define MKG_CINEMA_H

#include <stdint.h>

#define MKG_CINEMA_DIR "movies-v1"
#define MKG_CINEMA_MODE "movie-mode.txt"
#define MKG_CINEMA_WIDTH 960
#define MKG_CINEMA_HEIGHT 720

struct mkg_cinema;
#ifndef MKG_HEADLESS
/* Use NULL for path and profile to follow Setup. Explicit paths are for
 * the build verification and intro preview, never read from a movie file. */
struct mkg_cinema *mkg_cinema_open(const char *name, unsigned bytes, unsigned frames,
                                    const char *path, const char *profile);
const uint32_t *mkg_cinema_picture(struct mkg_cinema *film, unsigned frame);
void mkg_cinema_close(struct mkg_cinema *film);
int mkg_cinema_check(const char *name, const char *path, const char *profile);
#endif
#ifdef MKG_RECOMP_CINEMA
int mkg_cinema_draw(void);
#endif
#endif
