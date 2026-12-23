/* What the effects have in common (effects.c, effects_moves.c).
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_EFFECTS_H
#define MKG_EFFECTS_H

#include "mkg_game.h"

#define BURSTS 0x8C151E40u                          /* the process that sets off bursts of particles by a script */
#define PLAIN  0x8C167BA0u                          /* the routine that draws a picture as bright as its motion says */
enum { ALONE = 0x40, CLOSE = 0x600, EACH = 0x4000 };       /* flags of a part that is a picture. EACH: once a particle */

/* The arcade asked whether it was busy, and left things out. */
static inline void not_busy(void) { spend(ROUTINE); never_busy(); }

static inline void glow(uint32_t colour) {
    glow_add(colour);
    glow_from(AR6);
}

/* Bursts by a script: AR0 is their process. 0, with carry set, if there was none left. */
static inline int bursts(ref script) {
    AR5 = script;
    R4 = 193;
    process_start(BURSTS, 192);
    return !(FLAGS & CARRY);
}
static inline void many(uint32_t wanted) {         /* particles for the part AR0 */
    R0 = wanted;
    spend(ROUTINE);
    part_add_particles(AR0, wanted);
}

/* A picture is drawn after the world, in the order of the list. */
static inline void show_picture(void) {
    AR0 = AR6;
    object_show(list_7174, AR0);
}
static inline void show_picture_last(void) {
    AR0 = AR6;
    spend(ROUTINE);
    list_append(list_7174, AR0);
}
static inline void show_plain(uint32_t shade) {
    AR0 = AR6;
    R0 = shade;
    object_plain();
    object_show(list_7174, AR0);
}
/* The first part of AR6 gets a size. */
static inline void sized(float size) {
    object_sized();
    F0 = MOTION(AR1)->size = size;
}
/* The first part gets some flags, and its motion more and a size. */
static inline struct motion *picture(uint32_t flags, uint32_t motion_flags, float size) {
    AR0 = OBJECT(AR6)->parts;
    if (flags) PART(AR0)->flags |= flags;
    AR1 = PART(AR0)->motion;
    struct motion *m = MOTION(AR1);
    m->flags |= motion_flags;
    m->size = size;
    return m;
}

/* The direction from this fighter to the other one. */
static inline const struct flat *way_from(ref fighter) { return &towards[fighter == fighter_2]; }

/* A picture that is drawn with this shrinks or grows, and gets darker as its shade does. */
static inline void shrinks(float by) {
    spend(ROUTINE);
    if (!paused_by) {
        MOTION(AR1)->size = MOTION(AR1)->size + by;
        part_step_particles(AR0);
    }
    part_shade(AR1);
}

void shade_from_process(void);                     /* the picture AR6 is as bright as the running process says, */
void fades(uint32_t by);                           /* and gets darker */
void step_particles(void);                         /* those of its first part */

static inline void place_at_ar4(void) {            /* the process AR0 */
    spend(ROUTINE);
    process_place(AR0, AR4);
}

#endif
