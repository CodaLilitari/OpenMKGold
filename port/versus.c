/* The screen before a match of two players: who fights whom, how many matches there have been, and the six digits with which
 * the two can enter a kode.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { VERSUS = 0x8C13A840u, CURTAIN_OPENS = 0x8C13AAE0u, WAVES_LEFT = 0x8C13BC20u, WAVES_RIGHT = 0x8C13BE00u };      /* processes */
enum { LOGO = 27, BATTLE, BATTLE_NUMBER, DIGIT, HALF, WAVE, CURTAIN };                    /* kinds of objects */

#define matches_played GLOBAL(int32_t, 0x8C32E424u)
#define digits         GLOBAL(uint32_t, 0x8C32E428u)       /* six of them, four bits each */
#define kode_is_in     GLOBAL(uint32_t, 0x8C32E42Cu)       /* no more digits are taken */
#define kode_given     GLOBAL(int32_t, 0x8C33622Cu)        /* the number of one that is on without being entered (guess), or 0 */
#define place_next     GLOBAL(int32_t, 0x8C2F219Cu)        /* where the next model goes */

/* ---- pictures ----------------------------------------------------------------------------------------------------------- */

static int picture(kr_ctx *c, ref mesh, float x, float y, uint32_t kind) {
    AR1 = mesh;
    if (!flat_from_mesh(c)) return 0;
    struct object *it = OBJECT(AR0);
    it->position.x = F0 = x;
    if (y != 0.0f) it->position.y = F0 = y;
    it->kind = R0 = kind;
    return 1;
}
/* The two halves of the background. */
static void halves_show(kr_ctx *c) {
    spend(ROUTINE);
    if (!picture(c, 0x0015EB1F, -100.0f, 0.0f, HALF)) return;
    show_flat(list_7180, AR0, 0xC2);
    lit_from_camera();
    if (!picture(c, 0x0015EB27, 99.0f, 0.0f, HALF)) return;
    show_flat(list_7180, AR0, 0xC2);
    lit_from_camera();
}
PORT(8c13afe0, 30000) { halves_show(c); }
static void logo_show(kr_ctx *c) {
    spend(ROUTINE);
    if (picture(c, 0x0015EB2F, 0.0f, 118.0f, LOGO)) show_flat(list_7178, AR0, 0xA2);
}
PORT(8c13b100, 15000) { logo_show(c); }
static void battle_show(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0;
    stack_push(ar0);
    if (picture(c, 0x0015EB6F, 0.0f, -110.0f, BATTLE)) {
        show_flat(list_7178, AR0, 0xA2);
        R0 = (uint32_t)matches_played;
        put_aside_for_text();
        R1 = 1;
        R2 = BATTLE_NUMBER;
        F3 = 0.0f;
        F4 = -75.0f;
        R6 = 0;
        number_centred(c);
        if (LEAVE) return;
        take_back_after_text();
    }
    if (LEAVE) return;
    AR0 = stack_pop();
}
PORT(8c13b4e0, 100000) { battle_show(c); }

/* The curtain opens: two pictures that change every five frames, in the order of a list with a 0 at its end. */
#define CURTAINS 0x8C32E374u
PORT(8c13aae0, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = REF(CURTAINS);
        AR1 = *VIEW(uint32_t, AR4);
        AR4++;
        AR1 = (ref)((int32_t)AR1 >> 2);
        if (!flat_from_mesh(c)) {
            if (!LEAVE) process_end();
            return;
        }
        AR5 = AR0;
        flat_from_mesh(c);
        if (LEAVE) return;
        AR6 = AR0;
        struct object *one = OBJECT(AR5), *other = OBJECT(AR6);
        one->position.x = one->position.y = other->position.x = other->position.y = 0.0f;
        one->kind = other->kind = R0 = CURTAIN;
        AR0 = AR5;
        show_flat(list_7178, AR0, 0xA2);
        one->position.z = 1.25f;
        AR0 = AR6;
        show_flat(list_7178, AR0, 0xA2);
        other->position.z = F0 = 1.25f;
        AR5 = one->parts;
        AR6 = other->parts;
    } else {
        registers_back();
        AR1 = *VIEW(uint32_t, AR4);
        AR4++;
        AR1 = (ref)((int32_t)AR1 >> 2);
        int last = !AR1;
        if (last) AR1 = 0x0015EAA7;
        PART(AR5)->mesh = PART(AR6)->mesh = AR1;
        if (last) {
            process_end();
            return;
        }
        spend(56);
    }
    registers_aside();
    process_sleep(5, CURTAIN_OPENS, 1);
}
/* Something waves on each side for as long as the screen stands. */
#define WAVES 0x8C32E3B0u
static void waves(kr_ctx *c, uint32_t routine, float x, uint32_t flags, unsigned back) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(2, routine, 1);
        return;
    }
    if (step == 1) {
        AR4 = REF(WAVES);
        AR1 = *VIEW(uint32_t, AR4);
        AR4++;
        AR1 = (ref)((int32_t)AR1 >> 2);
        if (!picture(c, AR1, x, -128.0f, WAVE)) {
            if (!LEAVE) process_end();
            return;
        }
        show_flat(list_7178, AR0, 0xA2);
        if (flags) OBJECT(AR0)->flags = R0 = OBJECT(AR0)->flags | flags;
        AR6 = OBJECT(AR0)->parts;
    } else {
        while (AR1 = (ref)(*VIEW(int32_t, AR4) >> 2), AR4++, !AR1) {
            AR4 = REF(WAVES);
            spend(22);
        }
        PART(AR6)->mesh = AR1;
        spend(back);
    }
    process_sleep(5, routine, 2);
}
PORT(8c13bc20, 15000) { waves(c, WAVES_LEFT, -200.0f, 0, 45); }
PORT(8c13be00, 15000) { waves(c, WAVES_RIGHT, 200.0f, MIRRORED, 54); }

/* Both characters' portraits are models that are read now. */
#define PORTRAITS 0x000CB8C5
static void portrait_read(kr_ctx *c, uint32_t character, int32_t place, ref model) {
    AR2 = PORTRAITS;
    R0 = character;
    AR2 = R0 + PORTRAITS;
    place_next = place;
    AR0 = *VIEW(uint32_t, AR2);
    AR2++;
    AR0 = (ref)((int32_t)AR0 >> 2);
    AR1 = model;
    port_call_at(c, 0x8C0EC620u, place ? 0x8C13C094u : 0x8C13C058u);                     /* an enhancement stands here */
}
static void scene_ready(kr_ctx *c) {
    spend(ROUTINE);
    scene_clear();
    AR0 = 0x0015E2B9;
    model_read(c);
    if (LEAVE) return;
    portrait_read(c, character_1, 0, 0x07E00000);
    if (LEAVE) return;
    portrait_read(c, character_2, 1, 0x07E10000);
    if (LEAVE) return;
    AR0 = the_camera;
    struct object *camera = OBJECT(AR0);
    spend(ROUTINE);
    camera->angles = (struct vector){0.0f, 0.0f, 0.0f};
    camera->position = (struct vector){0.0f, 0.1000000014901161194f, -7.5f};
    F0 = -7.5f;
}
PORT(8c13bfe0, 4000000) { scene_ready(c); }
static void portrait_show(kr_ctx *c, uint32_t character, int left) {
    spend(ROUTINE);
    R0 = character;
    R1 = (uint32_t)left;
    F2 = left ? -1.0f : 1.0f;
    port_call_at(c, 0x8C13ADC0u, left ? 0x8C13AD60u : 0x8C13AD9Eu);                     /* an enhancement stands here */
}
PORT(8c13ad40, 60000) { portrait_show(c, character_1, 1); }
PORT(8c13ad80, 60000) { portrait_show(c, character_2, 0); }

/* ---- the kode ------------------------------------------------------------------------------------------------------------- */

/* The digit number R0, from the right. */
static void digit_get(void) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    int32_t which = (int32_t)--R0;
    if (which >= 0) R0 = kr_shld(digits, 0u - 4u * (uint32_t)which) & 15;
    R1 = r1;
}
PORT(8c13b300, 24) { (void)c; digit_get(); }
static void digits_show(kr_ctx *c) {
    spend(ROUTINE);
    F2 = -60.0f;
    F3 = 118.0f;
    for (R0 = 6;; spend(77)) {
        stack_push(R0);
        digit_get();
        IR0 = R0;
        AR0 = REF(0x8C32E404u);
        AR1 = (ref)(VIEW(int32_t, AR0)[(int32_t)IR0] >> 2);
        if (!flat_from_mesh(c)) return;            /* the original leaves the number on its stack then */
        struct object *it = OBJECT(AR0);
        it->position.x = F2;
        it->position.y = F3;
        it->kind = R0 = DIGIT;
        show_flat(list_717c, AR0, 0xA2);
        F2 = F2 + 24.0f;
        R0 = stack_pop() - 1;
        if (!R0) return;
    }
}
PORT(8c13b1a0, 90000) { digits_show(c); }
static void digits_gone(kr_ctx *c) {
    spend(ROUTINE);
    for (;;) {
        object_free_kind(c, DIGIT);
        object_find_kind(c, DIGIT);
        if (FLAGS & ZERO) return;
        spend(11);
    }
}
PORT(8c13b2c0, 120000) { digits_gone(c); }

static void digit_put(uint32_t digit) {            /* number R1 */
    uint32_t shift = 4 * (R1 - 1);
    R0 = kr_shld(digit, shift);
    digits = (digits & ~kr_shld(15, shift)) | R0;
}
static void digit_up(void) {                       /* number R0: from 0 to 6, and then again 0 */
    spend(ROUTINE);
    uint32_t r1 = R1;
    R1 = R0;
    digit_get();
    digit_put(R0 + 1 > 6 ? 0 : R0 + 1);
    R1 = r1;
}
PORT(8c13b360, 48) { (void)c; digit_up(); }
static void digit_down(void) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    R1 = R0;
    digit_get();
    digit_put((int32_t)(R0 - 1) < 0 ? 6 : R0 - 1);
    R1 = r1;
}
PORT(8c13b420, 48) { (void)c; digit_down(); }
static void digit_changes(kr_ctx *c) {             /* number R0, down if R1 is set */
    spend(ROUTINE);
    if (R1) digit_down();
    else digit_up();
    digits_gone(c);
    if (LEAVE) return;
    digits_show(c);
    if (LEAVE) return;
    play_sound(c, GLOBAL(int16_t, 0x8C31B680u));
}
PORT(8c13b920, 270000) { digit_changes(c); }

/* The three buttons of each player: every one turns a digit, and down while he presses the stick. */
enum { STICK_1 = 1, STICK_2 = 256 };
static void presses(uint32_t bit) {                /* carry */
    spend(ROUTINE);
    uint32_t r0 = R0, r1 = R1, r2 = R2;
    read_buttons();
    TESTED = R0 & bit;
    set_flag(CARRY, TESTED != 0);
    R2 = r2;
    R1 = r1;
    R0 = r0;
}
PORT(8c13b9a0, 48) { (void)c; presses(STICK_1); }
PORT(8c13ba60, 48) { (void)c; presses(STICK_2); }
static void digit_button(kr_ctx *c, uint32_t digit) {
    spend(ROUTINE);
    if (GLOBAL(uint32_t, 0x8C3377BCu)) return;
    R0 = kode_is_in;
    if (kode_is_in) return;
    R1 = 0;
    presses(digit > 3 ? STICK_1 : STICK_2);
    if (FLAGS & CARRY) R1 = 1;
    R0 = digit;
    digit_changes(c);
}
PORT(8c13b620, 270000) { digit_button(c, 6); }
PORT(8c13b6a0, 270000) { digit_button(c, 5); }
PORT(8c13b720, 270000) { digit_button(c, 4); }
PORT(8c13b7a0, 270000) { digit_button(c, 3); }
PORT(8c13b820, 270000) { digit_button(c, 2); }
PORT(8c13b8a0, 270000) { digit_button(c, 1); }

/* What was entered: a list of digits and the routine for them, up to -1. */
#define KODES REF(0x8C324640u)
static void kode_does(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    ref ar0 = AR0;
    R0 = digits;
    AR0 = KODES;
    if (kode_given > 0) {
        AR0 = KODES - 2 + 2 * (uint32_t)kode_given;
    } else {
        while ((R1 = *VIEW(uint32_t, AR0)) != R0 && R1 != 0xFFFFFFFFu) {
            AR0 += 2;
            spend(16);
        }
    }
    if (kode_given > 0 || R1 != 0xFFFFFFFFu) {
        R0 = VIEW(uint32_t, AR0)[1];
        port_call(c, R0);
        if (LEAVE) return;
    }
    AR0 = ar0;
    R1 = r1;
}
PORT(8c13bb20, 60000) { kode_does(c); }

/* ---- the screen ------------------------------------------------------------------------------------------------------------- */

static void begins(kr_ctx *c) {
    spend(ROUTINE);
    digits = kode_is_in = R0 = 0;
    scene_ready(c);
}
PORT(8c13ad00, 4000000) { begins(c); }
static void versus(kr_ctx *c) {
    spend(ROUTINE);
    unsigned back;                                 /* how far the original jumps back when the process gives up the CPU here */
    switch (step_now()) {
    case 0:
        begins(c);
        if (LEAVE) return;
        halves_show(c);
        if (LEAVE) return;
        process_start(CURTAIN_OPENS, 607);
        process_sleep(1, VERSUS, 1);
        return;
    case 1:
        back = 8;
        portrait_show(c, character_1, 1);
        if (LEAVE) break;
        AR4 = AR1;
        back = 18;
        portrait_show(c, character_2, 0);
        if (LEAVE) break;
        AR5 = AR1;
        back = 27;
        logo_show(c);
        if (LEAVE) break;
        back = 33;
        digits_show(c);
        if (LEAVE) break;
        back = 39;
        battle_show(c);
        if (LEAVE) break;
        process_start(WAVES_LEFT, 26);
        process_start(WAVES_RIGHT, 26);
        back = 56;
        R2 = 72;
        play_numbered(c);
        if (LEAVE) break;
        OBJECT(AR4)->velocity.x = F0 = 6.18200016021728515625f;                /* the portraits come in from the sides */
        OBJECT(AR5)->velocity.x = F0 = -6.18200016021728515625f;
        process_sleep(37, VERSUS, 2);
        return;
    case 2:
        OBJECT(AR4)->velocity.x = OBJECT(AR5)->velocity.x = F0 = 0.0f;
        process_sleep(140, VERSUS, 3);
        return;
    case 3:
        kode_is_in = R0 = 1;
        kode_does(c);
        if (LEAVE) return;
        R1 = 10;
        process_call(c, screen_gets_dark, VERSUS, 4);
        return;
    default:
        scene_clear();
        process_return(c);
        return;
    }
    spend(back);
}
PORT(8c13a840, 4000000) { versus(c); }

static void one_more_match(void) {
    enum { MOST = 999 };
    spend(ROUTINE);
    int32_t played = matches_played + 1;
    matches_played = (int32_t)(R0 = (uint32_t)(played > MOST ? MOST : played));
}
PORT(8c13a740, 24) { (void)c; one_more_match(); }
void versus_if_two(kr_ctx *c) {
    spend(ROUTINE);
    game_phase = R0 = 5;
    both_are_players();
    if (FLAGS & CARRY) {
        one_more_match();
        versus(c);
    } else {
        process_return(c);
    }
}
PORT(8c13a780, 4000000) { versus_if_two(c); }
PORT(8c13a7e0, 4000000) {
    spend(ROUTINE);
    arena_next();
    R0 = (uint32_t)the_arena;
    port_call(c, 0x8C099320u);                     /* the arena is read (guess) */
    if (!LEAVE) versus(c);
}
