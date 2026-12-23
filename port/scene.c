/* Everything on the screen: clearing it for the next scene, and the text that is not part of one.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- the menus' lines of text --------------------------------------------------------------------------------- */

#define line_count GLOBAL(int32_t, 0x8C336298u)
#define line(i)    GLOBAL(ref, 0x8C33629Cu + 4 * (uint32_t)(i))
#define cursor     GLOBAL(ref, 0x8C33633Cu)
static void lines_free(void) {
    spend(ROUTINE);
    for (int32_t i = 0; i < line_count; i++) {
        AR0 = line(i);
        object_free(AR0);
        line(i) = 0;
        if (i + 1 < line_count) spend(11);
    }
    AR0 = cursor;
    cursor = 0;
    object_free(AR0);
    line_count = 0;
}
PORT(8c158320, 400000) { (void)c; lines_free(); }

/* ---- the next scene ----------------------------------------------------------------------------------------------- */

void objects_reset(void) {
    spend(ROUTINE);
    objects_init();
    R0 = fighter_1 = fighter_2 = 0;
    heap_init();
    lights_init();
    camera_begin();
}
PORT(8c095260, 61000) { (void)c; objects_reset(); }

/* Ends everything but the running process, which goes on to show something else. */
void scene_clear(void) {
    spend(ROUTINE);
    lines_free();
    buttons_reset();
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C337B5Cu) = 0;
    glow_reset();
    process_kill_others();
    objects_reset();
    uint32_t r1 = R1;
    sounds_let_go();
    R1 = r1;
    R0 = 0;
    GLOBAL(uint32_t, 0x8C337930u) = 256;           /* all of the light */
}
PORT(8c093000, 500000) { (void)c; scene_clear(); }
void scene_is_plain(void) { spend(ROUTINE); GLOBAL(uint32_t, 0x8C337B5Cu) = R0; }
PORT(8c166aa0, 24) { (void)c; scene_is_plain(); }

/* A picture that fades: as much as the scene says off its light in each frame. */
PORT(8c092aa0, 48) {
    (void)c;
    spend(ROUTINE);
    int32_t left = (int32_t)(MOTION(AR1)->shade - GLOBAL(uint32_t, 0x8C31B734u));
    R0 = left < 0 ? 0 : (uint32_t)left;
    GLOBAL(uint32_t, 0x8C337930u) = 2 * R0;
    MOTION(AR1)->shade = R0;
    part_shade(AR1);
}
