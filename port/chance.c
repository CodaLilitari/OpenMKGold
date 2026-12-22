/* Chance. All of the game's random numbers come from two words, so a match that starts from the same two goes the same
 * way. Online play stands on that: whoever draws one more number than the other side ends up in another fight.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define random_state  GLOBAL(uint32_t, 0x8C337B30u)
#define random_growth GLOBAL(uint32_t, 0x8C337B34u)

static uint32_t draw(void) {
    random_state += random_growth;
    random_growth += random_state - (random_state >> 31);
    return R0 = random_state;
}
static uint32_t random_word(void) { spend(ROUTINE); return draw(); }

/* A whole number from 0 up, smaller than n. */
uint32_t random_below(uint32_t n) {
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C337B40u) = n;
    return R0 = n * (random_word() & 0xFFFF) >> 16;
}

/* True that many times out of a thousand: carry, and R0 is 0 if not. */
int random_chance(uint32_t in_a_thousand) {
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C337B44u) = in_a_thousand;
    R0 = 1000 * (random_word() & 0xFFFF) >> 16;
    int yes = (int32_t)R0 < (int32_t)in_a_thousand;
    if (!yes) R0 = 0;
    set_flag(CARRY, yes);
    return yes;
}

/* From 0 up to the limit. */
float random_float(float limit) {
    spend(ROUTINE);
    GLOBAL(float, 0x8C337B44u) = limit;
    return F0 = limit * ((float)(draw() & 0xFFFF) * (1.0f / 65535.0f));
}

/* From -limit up to limit. */
float random_around(float limit) {
    spend(ROUTINE);
    GLOBAL(float, 0x8C337B48u) = limit;
    float twice = limit + limit;
    return F0 = random_float(0.0f > twice ? -twice : twice) - limit;
}

PORT(8c165ea0, 24) { (void)c; random_word(); }
PORT(8c165ee0, 48) { (void)c; random_below(R0); }
PORT(8c165f40, 72) { (void)c; spend(ROUTINE); R0 = random_below(R0) + 1; }
PORT(8c165f80, 48) { (void)c; random_chance(R0); }
PORT(8c166000, 24) { (void)c; random_float(F0); }
PORT(8c166060, 48) { (void)c; random_around(F0); }
