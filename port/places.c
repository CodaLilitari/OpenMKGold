/* The four places for models that are read from the disc while a match goes on: weapons, what a fatality needs, the arena
 * of another fight. Reading itself (0x8C0617E0) is still the original's.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { PLACES = 4 };
#define place_whose (&GLOBAL(ref, 0x8C2F21A4u))     /* the fighter whose model is in it */
#define place_model (&GLOBAL(uint32_t, 0x8C2F21B4u))   /* which model, or 0 */
#define place_kept  (&GLOBAL(uint32_t, 0x8C32CEE0u))   /* it stays */
#define place_next  GLOBAL(int32_t, 0x8C2F219Cu)       /* where the next one goes, or -1 */

static void places_none_kept(void) {
    spend(ROUTINE);
    for (int i = PLACES - 1; i >= 0; i--) place_kept[i] = 0;
}
PORT(8c132d20, 24) { (void)c; places_none_kept(); }
void place_keep(void) {                            /* number R0 */
    spend(ROUTINE);
    if ((int32_t)R0 >= 0) place_kept[R0] = 1;
}
PORT(8c132d40, 24) { (void)c; place_keep(); }
static void place_is_kept(void) {
    spend(ROUTINE);
    R1 = place_kept[(int32_t)R0];                  /* -1 as well: that is the word before them */
    set_flag(ZERO, !R1);
}
PORT(8c132d80, 24) { (void)c; place_is_kept(); }

/* R0 is a place for a model: one that is empty, or else one that is not kept, or -1. */
void place_find(void) {
    spend(ROUTINE);
    for (uint32_t i = 0; i < PLACES; i++) {
        if (!place_model[i]) {
            place_next = (int32_t)(R0 = i);
            return;
        }
        if (i < PLACES - 1) spend(7);
    }
    for (uint32_t i = 0; i < PLACES; i++) {
        R0 = i;
        place_is_kept();
        if (FLAGS & ZERO) {
            place_next = (int32_t)i;
            return;
        }
    }
    R0 = 0xFFFFFFFFu;
}
PORT(8c132dc0, 150) { (void)c; place_find(); }

/* Only the two fighters' own models are to stay. */
void places_for_two(void) {
    spend(ROUTINE);
    ref ar0 = AR0, ar6 = AR6;
    places_none_kept();
    for (unsigned second = 0; second < 2; second++) {
        AR6 = second ? fighter_2 : fighter_1;
        if (!AR6) continue;
        if (AR6 == place_whose[second]) R0 = second;
        else if (AR6 == place_whose[2 + second]) R0 = 2 + second;
        place_keep();
    }
    AR6 = ar6;
    AR0 = ar0;
}
PORT(8c132f40, 200) { (void)c; places_for_two(); }

/* The model AR0 is read into the place that was found last. */
void model_read(kr_ctx *c) {
    spend(ROUTINE);
    c->r[4] = AR0;
    port_call(c, 0x8C0617E0u);
}
PORT(8c0ec600, 32000000) { model_read(c); }
PORT(8c0ec640, 4000000) { spend(ROUTINE); model_read(c); }
PORT(8c0ec660, 4000000) { spend(ROUTINE); model_read(c); }
void model_read_and_tell(kr_ctx *c) {
    spend(ROUTINE);
    if (AR4) *EDIT(uint32_t, AR4) = 1;
    model_read(c);
}
PORT(8c132c60, 4000000) { model_read_and_tell(c); }
/* The textures of the model AR0 go into place R1. */
void model_read_into(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    AR1 = 0xA000;
    AR1 = (R1 * 0xA000u + 0x98000u) << 7;
    port_call(c, 0x8C0EC620u);                     /* it is read; an enhancement stands here */
    if (!LEAVE) R1 = r1;
}
PORT(8c132ca0, 32000000) { model_read_into(c); }
static void models_read(kr_ctx *c, const uint32_t *models, unsigned count) {
    spend(ROUTINE);
    for (unsigned i = 0; i < count; i++) {
        AR0 = models[i];
        model_read(c);
        if (LEAVE) return;
    }
}
PORT(8c0ec4e0, 4000000) {
    static const uint32_t models[] = {0x00162870, 0x00162873, 0x00162876};
    models_read(c, models, 3);
}
PORT(8c0ec560, 4000000) {
    static const uint32_t models[] = {0x0015C9B0, 0x0015C930, 0x0015C668, 0x0015C578, 0x0015C030};
    models_read(c, models, 5);
}
