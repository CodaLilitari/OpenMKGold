/* Practice counters, the end of a match and the endurance rating page.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { TEXT = 0x8C3377D0u, VERSUS_OVER = 0x8C15AF80u, ARCADE_OVER = 0x8C15B220u, RATING = 0x8C15E600u };
#define hits(i)         REGISTER(0x8C3378F0u + 4u * (i))
#define damage_now(i)   GLOBAL(float, 0x8C3378E0u + 8u * (i))
#define damage_total(i) GLOBAL(float, 0x8C3378E4u + 8u * (i))
#define body_count      REGISTER(0x8C3377A0u)

static void centred(kr_ctx *c, uint32_t text, float y) {
    c->r[4] = text;
    c->fr[4] = kr_f_bits(y);
    port_call(c, 0x8C158440u);
}

/* Damage is reported for the opponent of the player struck. Round to the
 * nearest percent by adding half a percent before the conversion. */
PORT(8c159e40, 120) {
    spend(5 * ROUTINE);                           /* address and number registers are kept */
    unsigned side = c->r[4] != fighter_2_process;
    hits(side) = c->r[5] + 1;
    damage_now(side) = kr_bits_f(c->fr[4]) + 0.005f;
    damage_total(side) = kr_bits_f(c->fr[5]) + 0.005f;
}

static void combo(kr_ctx *c, unsigned side) {
    spend(ROUTINE);
    if (!step_now()) SELF->local[10] = 0;
    else {
        AR0 = SELF->local[10];
        object_free(AR0);
        AR0 = 0;
        R0 = kr_ftrc_f(damage_now(side) * 100.0f);
        R1 = kr_ftrc_f(damage_total(side) * 100.0f);

        /* The game's variadic text helper takes all but the destination
         * on the argument stack. Keep the game's own format string. */
        c->r[15] -= 16;
        uint32_t *args = port_edit(c->r[15], 16);
        args[0] = 0x8C17BD6Cu;
        args[1] = hits(side);
        args[2] = R0;
        args[3] = R1;
        c->r[4] = TEXT;
        port_call(c, 0x8C061D00u);
        c->r[15] += 16;
        centred(c, TEXT, 180.0f);
        struct vector *at = &OBJECT(AR0)->position;
        at->x += side ? 140.0f : -160.0f;
        at->z = 1.5f;
        SELF->local[10] = AR0;
        spend(78);
    }
    process_sleep(1, side ? 0x8C159CE0u : 0x8C159B80u, 1);
}
PORT(8c159b80, 160000) { combo(c, 0); }
PORT(8c159ce0, 160000) { combo(c, 1); }

static void losing_side(kr_ctx *c) {
    spend(ROUTINE);
    R0 = 91;
    port_call(c, 0x8C12FDE0u);
    if (LEAVE) return;
    R0 = 0;
    port_call(c, 0x8C12FDE0u);
    if (LEAVE) return;
    R2 = 38;
    AR2 = 0x8C08A560u;
    if (round_winner == 2) {
        R4 = 1;
        spend(ROUTINE);
        process_create(AR2);
        if (LEAVE) return;
    }
    AR2 = 0x8C08A5C0u;
    if (round_winner == 1) {
        R5 = 1;
        spend(ROUTINE);
        process_create(AR2);
    }
}
PORT(8c15aee0, 220000) { losing_side(c); }

/* Both pages bring the first line forward for 36 frames. In Versus the
 * winner's line is already present, well out of sight until its turn. */
static void game_over(kr_ctx *c, int versus) {
    centred(c, 0x8C17BF84u, -20.0f);
    SELF->local[0] = AR0;
    if (versus) {
        AR0 = round_winner == 1 ? 0x8C17BF90u : 0x8C17BFA0u;
        centred(c, AR0, 20.0f);
        SELF->local[1] = AR0;
        OBJECT(AR0)->position.y = -4000.0f;
        OBJECT(AR0)->position.z = 10.0f;
    }
    struct object *title = OBJECT(SELF->local[0]);
    title->position.z = 10.0f;
    title->velocity.z = -0.25f;
    process_sleep(36, versus ? VERSUS_OVER : ARCADE_OVER, 1);
}
static int wait_for_loser(kr_ctx *c, int versus) {
    OBJECT(SELF->local[0])->velocity.z = 0.0f;
    if (finishing_move) return 0;
    losing_side(c);
    if (!LEAVE) process_sleep(versus ? 30 : 60, versus ? VERSUS_OVER : ARCADE_OVER, 2);
    return 1;
}
PORT(8c15af80, 800000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        game_over(c, 1);
        return;
    case 1:
        if (wait_for_loser(c, 1)) return;
        /* fall through */
    case 2:
        OBJECT(SELF->local[1])->position.y = 20.0f;
        OBJECT(SELF->local[1])->velocity.z = -0.25f;
        process_sleep(36, VERSUS_OVER, 3);
        return;
    case 3:
        OBJECT(SELF->local[1])->velocity.z = 0.0f;
        process_sleep(60, VERSUS_OVER, 4);
        return;
    case 4: process_sleep(60, VERSUS_OVER, 5); return;
    case 5: process_sleep(240, VERSUS_OVER, 6); return;
    }
    scene_clear();
    port_go_on(c, 0x8C1586C0u);
}
static void show_rating(kr_ctx *c) { port_call(c, RATING); }
PORT(8c15b220, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        game_over(c, 0);
        return;
    case 1:
        if (wait_for_loser(c, 0)) return;
        /* fall through */
    case 2: process_sleep(60, ARCADE_OVER, 3); return;
    case 3: process_sleep(240, ARCADE_OVER, 4); return;
    case 4:
        R0 = 0;
        scene_is_plain();
        scene_clear();
        if (REGISTER(0x8C3377BCu)) {
            c->r[4] = 0xFFFFFF;
            process_call(c, show_rating, ARCADE_OVER, 5);
            return;
        }
        break;
    }
    port_go_on(c, 0x8C1586C0u);
}

static void rating_row(kr_ctx *c, uint32_t format, uint32_t number, float y) {
    c->r[4] = TEXT;
    c->r[5] = format;
    c->r[6] = number;
    port_call(c, 0x8C061E60u);
    centred(c, TEXT, y);
}
static void rating_page(kr_ctx *c) {
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 1;
    R2 = 9;
    play_numbered(c);
    port_call(c, 0x8C0649A0u);
    if (LEAVE) return;
    port_call(c, 0x8C15CFC0u);
    centred(c, 0x8C17C27Cu, -100.0f);
    centred(c, 0x8C17C294u, 100.0f);
    rating_row(c, 0x8C17C2A8u, body_count, -60.0f);
    rating_row(c, 0x8C17C2B8u, REGISTER(0x8C3377B4u), -30.0f);
    rating_row(c, 0x8C17C2CCu, REGISTER(0x8C3377B8u), 0.0f);
    int rating = (int32_t)body_count / 2;
    R0 = rating < 0 ? 0 : rating > 7 ? 7 : rating;
    centred(c, REGISTER(0x8C336FFCu + R0 * 4), 62.0f);
    centred(c, 0x8C17C2DCu, 40.0f);
    process_sleep(1, RATING, 1);
}
PORT(8c15e600, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        rating_page(c);
        break;
    case 1:
        port_call(c, 0x8C1580E0u);
        if (!c->r[0]) {
            spend(31);
            process_sleep(1, RATING, 1);
        } else {
            R2 = 805;
            play_numbered(c);
            R1 = 8;
            process_call(c, screen_gets_dark, RATING, 2);
        }
        break;
    default:
        process_return(c);
    }
}
