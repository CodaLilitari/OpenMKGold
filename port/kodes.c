/* The kodes two players can enter before a match: which bit each sets, what it is called on the screen, and the few that do
 * something by themselves.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { ONE_WEAPON_SOON = 0x8C0E8900u, WEAPON_SOON = 0x8C0E8840u, WEAPON_DROPS = 0x8C0E8980u, NAME_IS_SHOWN = 0x8C0E8B40u,
       HEALTH_COMES_BACK = 0x8C0E8DE0u };          /* processes */
#define shown_kode  GLOBAL(uint32_t, 0x8C316214u)      /* the name that is to be shown, from 1 on, or 0 */
#define kode_arena  GLOBAL(uint32_t, 0x8C3161F4u)      /* the arena a kode has chosen, from 1 on (guess: or 0) */

/* ---- entering one --------------------------------------------------------------------------------------------------- */

static void kode_on(uint32_t kode) {
    spend(ROUTINE);
    R0 = kode;
    spend(ROUTINE);
    kodes = R1 = R0 | kodes;
}
PORT(8c1364c0, 24) { (void)c; spend(ROUTINE); kodes = R1 = R0 | kodes; }
PORT(8c0e7cc0, 48) { (void)c; kode_on(KODE_ENDLESS_RUN); }
PORT(8c0e7d00, 48) { (void)c; kode_on(KODE_NO_MAXIMUM); }
PORT(8c0e7d40, 48) { (void)c; kode_arena = R1 = 5; kode_on(KODE_RED_RAIN); }
PORT(8c0e7d80, 48) { (void)c; GLOBAL(uint8_t, 0x8C336212u) = 1; kode_on(KODE_NOOB_SAIBOT); }
PORT(8c0e7dc0, 96) { (void)c; spend(ROUTINE); kode_on(KODE_ARMED); R0 = KODE_WEAPONS_ONLY; spend(ROUTINE); kodes = R1 = R0 | kodes; }
PORT(8c0e7e00, 48) { (void)c; kode_on(KODE_NO_RAIN); }
PORT(8c0e7e40, 48) {                               /* not when they fight in pairs */
    (void)c;
    R0 = GLOBAL(uint32_t, 0x8C21F044u);
    if (R0) spend(ROUTINE);
    else kode_on(KODE_CHANGELINGS);
}
PORT(8c0e7e80, 48) { (void)c; kode_on(KODE_NO_POWER); }
PORT(8c0e7ea0, 96) { (void)c; kode_on(KODE_NO_MAXIMUM); kode_on(KODE_NO_THROWS); }
PORT(8c0e7ee0, 48) { (void)c; kode_on(KODE_NO_THROWS); }
PORT(8c0e7f00, 48) { (void)c; kode_on(KODE_FREE_WEAPON); }
PORT(8c0e7f20, 48) { (void)c; kode_on(KODE_ARMED); }
PORT(8c0e7f40, 48) { (void)c; kode_on(KODE_SILENT); }
PORT(8c0e7f60, 48) { (void)c; kode_on(KODE_EXPLOSIVE); }
PORT(8c0e7f80, 48) { (void)c; kode_on(KODE_RANDOM_WEAPONS); }
PORT(8c0e7fa0, 48) { (void)c; kode_on(KODE_MANY_WEAPONS); }
PORT(8c0e7fe0, 48) { (void)c; kode_on(R0); }

/* And those that lead to an arena. */
static void arena_kode(uint32_t name, uint32_t arena) { spend(2 * ROUTINE); shown_kode = R0 = name; kode_arena = R1 = arena; }
PORT(8c0e8600, 24) { (void)c; spend(ROUTINE); kode_arena = R1; shown_kode = R0; }
PORT(8c0e8380, 48) { (void)c; arena_kode(17, 1); }
PORT(8c0e83c0, 48) { (void)c; arena_kode(18, 2); }
PORT(8c0e8400, 48) { (void)c; arena_kode(19, 3); }
PORT(8c0e8440, 48) { (void)c; arena_kode(20, 4); }
PORT(8c0e8480, 48) { (void)c; arena_kode(21, 5); }
PORT(8c0e84c0, 48) { (void)c; arena_kode(22, 6); }
PORT(8c0e8500, 48) { (void)c; arena_kode(23, 7); }
PORT(8c0e8540, 48) { (void)c; arena_kode(24, 8); }
PORT(8c0e8580, 48) { (void)c; arena_kode(25, 9); }
PORT(8c0e85c0, 48) { (void)c; arena_kode(27, 10); }
PORT(8c0e8ca0, 48) { (void)c; arena_kode(28, 11); }
PORT(8c0e8ce0, 48) { (void)c; arena_kode(29, 12); }
PORT(8c0e8d20, 48) { (void)c; arena_kode(30, 13); }
PORT(8c0e8d60, 48) { (void)c; arena_kode(31, 14); }

/* ---- which name is shown ------------------------------------------------------------------------------------------------ */

static void name_is(uint32_t name) { spend(ROUTINE); shown_kode = R0 = name; }
PORT(8c0e8640, 24) { (void)c; name_is(26); }
PORT(8c0e8660, 24) { (void)c; name_is(16); }
PORT(8c0e8680, 24) { (void)c; name_is(15); }
PORT(8c0e86a0, 24) { (void)c; name_is(14); }
PORT(8c0e86c0, 24) { (void)c; name_is(12); }
PORT(8c0e86e0, 24) { (void)c; name_is(11); }
PORT(8c0e8700, 24) { (void)c; name_is(9); }
PORT(8c0e8720, 24) { (void)c; name_is(7); }
PORT(8c0e8740, 24) { (void)c; name_is(6); }
PORT(8c0e8760, 24) { (void)c; name_is(5); }
PORT(8c0e8780, 24) { (void)c; name_is(4); }
PORT(8c0e87a0, 24) { (void)c; name_is(3); }
PORT(8c0e87c0, 24) { (void)c; name_is(2); }
PORT(8c0e8c60, 24) { (void)c; name_is(33); GLOBAL(uint8_t, 0x8C33620Du) = 1; }         /* big heads */
static void no_rain(void) {                        /* it only rains in the fifth arena */
    spend(ROUTINE);
    R0 = (uint32_t)the_arena;
    if (the_arena == 4) shown_kode = R0 = 10;
}
PORT(8c0e8340, 24) { (void)c; no_rain(); }

/* ---- weapons that fall from the sky ----------------------------------------------------------------------------------------- */

/* The weapon number R0 comes down at F6 and F7 and lies there. */
struct weapon_model { uint32_t kind; ref model; };
#define WEAPON_MODELS REF(0x8C32F204u)             /* pointers to them */
static void weapon_falls_down(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        if (R0 == 2) R0 = 6;                       /* there is no number 2 */
        AR0 = R0 + WEAPON_MODELS;
        AR0 = *VIEW(uint32_t, AR0);
        const struct weapon_model *it = VIEW(struct weapon_model, AR0);
        R0 = it->kind;
        AR1 = it->model;
        port_call(c, 0x8C13C140u);                 /* a weapon with that model */
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            AR4 = AR6;
            OBJECT(AR4)->position.y = F0 = -5.0f;
            process_call(c, weapon_comes_down, WEAPON_DROPS, 1);
            return;
        }
    }
    process_end();
}
PORT(8c0e8980, 600000) { weapon_falls_down(c); }
PORT(8c0e8840, 600000) {
    spend(ROUTINE);
    if (!step_now()) {
        spend(ROUTINE);
        R0 = random_below(R0 = 20) + 1;
        R0 = R0 + 120;
        process_sleep(R0, WEAPON_SOON, 1);
        return;
    }
    R0 = R4;
    weapon_falls_down(c);
}
PORT(8c0e8900, 600000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(120, ONE_WEAPON_SOON, 1);
        return;
    }
    random_below(R0 = 15);
    weapon_falls_down(c);
}
static void one_weapon(void) {
    spend(ROUTINE);
    process_start(ONE_WEAPON_SOON, 48);
    struct process *it = EDIT(struct process, AR0);
    it->r6 = it->r7 = 0;                           /* in the middle of the arena */
    shown_kode = R0 = 1;
}
PORT(8c0e87e0, 8000) { (void)c; one_weapon(); }
#define MANY_PLACES REF(0x8C324164u)               /* three words for each: number, x and z, up to a negative number */
static void many_weapons(void) {
    spend(ROUTINE);
    for (R5 = 0;; spend(36)) {
        R0 = 3 * R5;
        AR1 = R0 + MANY_PLACES;
        const uint32_t *it = VIEW(uint32_t, AR1);
        R4 = it[0];
        if ((int32_t)R4 < 0) break;
        R6 = it[1];
        R7 = it[2];
        process_start(WEAPON_SOON, 48);
        R5++;
    }
    shown_kode = R0 = 8;
}
PORT(8c0e8260, 66000) { (void)c; many_weapons(); }

/* ---- before a match ------------------------------------------------------------------------------------------------------------ */

/* The names of the kodes that are on, and the weapons for two of them. Only the last name is shown. */
PORT(8c0e8000, 76000) {
    (void)c;
    spend(ROUTINE);
    static const struct { uint32_t kode, name; } names[] = {
        {KODE_ENDLESS_RUN, 26}, {KODE_RED_RAIN, 14}, {KODE_NOOB_SAIBOT, 12}, {KODE_NO_RAIN, 10}, {KODE_CHANGELINGS, 9},
        {KODE_FREE_WEAPON, 1}, {KODE_ARMED, 3}, {KODE_WEAPONS_ONLY, 11}, {KODE_SILENT, 4}, {KODE_EXPLOSIVE, 5},
        {KODE_RANDOM_WEAPONS, 6}, {KODE_NO_POWER, 7}, {KODE_MANY_WEAPONS, 8}};
    for (unsigned i = 0; i < sizeof names / sizeof *names; i++) {
        R0 = kodes;
        if (!(kodes & names[i].kode)) continue;
        if (names[i].kode == KODE_NO_RAIN) no_rain();
        else if (names[i].kode == KODE_FREE_WEAPON) one_weapon();
        else if (names[i].kode == KODE_MANY_WEAPONS) many_weapons();
        else name_is(names[i].name);
    }
    R0 = kodes & (KODE_NO_MAXIMUM | KODE_NO_THROWS);
    if (R0 == (KODE_NO_MAXIMUM | KODE_NO_THROWS)) {
        name_is(16);
        return;
    }
    R0 = kodes;
    if (kodes & KODE_NO_THROWS) name_is(2);
    R0 = kodes;
    if (kodes & KODE_NO_MAXIMUM) name_is(15);
}
#define KODE_NAMES REF(0x8C3245BCu)                /* addresses of the texts */
PORT(8c0e8ae0, 8000) {
    (void)c;
    spend(ROUTINE);
    R4 = shown_kode;
    if (!R4) return;
    R4 = R4 - 1;
    process_start(NAME_IS_SHOWN, 38);
    EDIT(struct process, AR0)->r4 = R4;
}
PORT(8c0e8b40, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR0 = R4 + KODE_NAMES;
        AR1 = HALVED(*VIEW(uint32_t, AR0));
        R0 = 95;
        R1 = 4;
        F3 = 0.0f;
        F4 = 200.0f;
        port_call(c, 0x8C0DA140u);                 /* a text with its middle there; an enhancement stands here */
        if (LEAVE) return;
        OBJECT(AR0)->position.z = F0 = 1.7000000476837158203f;
        AR6 = AR0;
        process_sleep(180, NAME_IS_SHOWN, 1);
        return;
    }
    object_free_quietly(AR6);
    process_end();
}

/* Kode 32: twice a second everybody gets a twentieth of his health back. Gold has added it, and the big heads. */
PORT(8c0e8da0, 8000) {
    (void)c;
    spend(ROUTINE);
    shown_kode = R0 = 32;
    process_start(HEALTH_COMES_BACK, 545);
}
static float a_bit_more(float health) {
    F0 = health;
    if (1.0f > F0) F0 = F0 + 0.05000000074505805969f;
    if (F0 > 1.0f) F0 = 1.0f;
    return F0;
}
PORT(8c0e8de0, 200) {
    (void)c;
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0 || (step == 1 && !GLOBAL(uint32_t, 0x8C316218u))) {          /* until the round has begun */
        if (step) spend(21);
        process_sleep(1, HEALTH_COMES_BACK, 1);
        return;
    }
    if (health_1 != 0.0f && health_2 != 0.0f && first_human) {
        spend(62);
        if (second_human) {
            health_1 = a_bit_more(health_1);
            health_2 = a_bit_more(health_2);
            process_sleep(30, HEALTH_COMES_BACK, 2);
            return;
        }
    }
    process_end();
}
