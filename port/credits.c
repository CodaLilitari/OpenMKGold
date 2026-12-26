/* What is shown between matches and at the end of the game: pictures and names that come and go, and how the screen gets
 * dark and light again.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {                                             /* processes, and routines they go on in */
    CREDITS = 0x8C08D480u, MORE_CREDITS = 0x8C08DB60u, NAMES_PASS = 0x8C08D160u, NAME_RISES = 0x8C08D340u,
    PAGES_TURN = 0x8C08D760u, FILM_OF_END = 0x8C08DC40u, GETS_DARK = 0x8C092760u, GETS_LIGHT = 0x8C092880u,
};
enum { TITLE_TEXT = 10, PICTURE = 31, PAGE_TEXT = 95, CURTAIN = 628 };         /* kinds of objects */

/* ---- dark and light ------------------------------------------------------------------------------------------------- */

#define light_step  GLOBAL(uint32_t, 0x8C31B730u)      /* how fast, the higher the faster */
#define dark_step   GLOBAL(uint32_t, 0x8C31B734u)
#define all_colours GLOBAL(uint32_t, 0x8C337930u)      /* how bright everything is: 256 as it should be */
enum { CURTAIN_FALLS = 0x8C092AA0u, CURTAIN_RISES = 0x8C092B20u, HALF = 128 };

/* A plane in front of everything. AR1 is its motion; zero is set if there is no room. */
static void curtain(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = REF(0x8C571AECu);
    port_call(c, 0x8C0685E0u);                     /* an object from a model; an enhancement stands here */
    if (LEAVE || FLAGS & ZERO) return;
    struct object *it = OBJECT(AR0);
    it->position.x = F0 = -2000.0f;
    it->kind = CURTAIN;
    AR2 = it->parts;
    PART(AR2)->number = R0 = 1;
    if (!object_number_parts(AR0) || !object_add_motions(AR0)) return;
    AR1 = PART(AR2)->motion;
    show_flat(list_7178, AR0, 0xA2);
}
PORT(8c0929a0, 60000) { curtain(c); }
static void divide(void) {                         /* the whole number R0 by R1 */
    spend(ROUTINE);
    if (R1) {
        spend(ROUTINE);
        R0 = (uint32_t)((int32_t)R0 / (int32_t)R1);
    } else {
        R0 = 0;
    }
}
PORT(8c165aa0, 48) { (void)c; divide(); }

/* For process_call: it gets dark, by R1 every frame. */
void screen_gets_dark(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        dark_step = R1;
        curtain(c);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            MOTION(AR1)->draw = R0 = CURTAIN_FALLS;
            MOTION(AR1)->shade = R0 = HALF;
            R1 = dark_step;
            R0 = HALF;
            divide();
            R0 = R0 + 6;
            process_sleep(R0, GETS_DARK, 1);
            return;
        }
    }
    all_colours = 0;
    process_return(c);
}
PORT(8c092760, 62000) { screen_gets_dark(c); }
/* And it gets light again. */
static void screen_gets_light(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        all_colours = 0;
        light_step = R1;
        curtain(c);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            MOTION(AR1)->draw = R0 = CURTAIN_RISES;
            MOTION(AR1)->shade = R0 = 0;
            R1 = light_step;
            R0 = HALF;
            divide();
            R0 = R0 + 4;
            process_sleep(R0, GETS_LIGHT, 1);
            return;
        }
    } else {
        object_free_kind(c, CURTAIN);
    }
    all_colours = 256;
    process_return(c);
}
PORT(8c092880, 62000) { screen_gets_light(c); }
PORT(8c092b20, 48) {
    (void)c;
    spend(ROUTINE);
    struct motion *m = MOTION(AR1);
    R0 = light_step + m->shade;
    if ((int32_t)R0 > (int32_t)HALF) R0 = HALF;
    all_colours = R0 + R0;
    m->shade = R0;
    part_shade(AR1);
}

/* ---- the buttons ------------------------------------------------------------------------------------------------------ */

/* What everybody presses: R0 has the first player's and R1 the second one's, a bit for each. */
#define pressed (&GLOBAL(uint32_t, 0x8C2F3078u))       /* three words of the arcade's inputs, in which a 0 is a button */
void read_buttons(void) {
    spend(ROUTINE);
    R0 = ~pressed[0] & 0xFFFF;
    R1 = ~pressed[1];
    R2 = ~pressed[3];
}
PORT(8c092c20, 24) { (void)c; read_buttons(); }
static void any_button(void) {                     /* carry: somebody presses one that is not for a direction */
    spend(ROUTINE);
    read_buttons();
    R2 = 0xFFFF;
    R0 = R0 & 0xFFFF & 0x7070;
    int held = R0 != 0;
    if (!held) {
        R1 = R1 & 0x77;
        held = R1 != 0;
    }
    set_flag(CARRY, held);
}
PORT(8c092ba0, 48) { (void)c; any_button(); }

/* ---- names ------------------------------------------------------------------------------------------------------------------ */

static int text_in_middle(kr_ctx *c, ref text, uint32_t kind, float x, float y, float z) {
    AR1 = text;
    R0 = kind;
    R1 = 4;
    F3 = x;
    F4 = y;
    port_call(c, 0x8C0DA140u);                     /* an enhancement stands here */
    if (LEAVE) return 0;
    OBJECT(AR0)->position.z = F0 = z;
    return 1;
}
static void model_is_read(kr_ctx *c, ref model) { AR0 = model; port_call(c, 0x8C0EC600u); }
static int picture_at(kr_ctx *c, ref mesh, float x) {
    AR1 = mesh;
    port_call(c, 0x8C0689E0u);                     /* an enhancement stands here */
    if (LEAVE) return 0;
    struct object *it = OBJECT(AR0);
    it->position.x = x;
    it->kind = R0 = PICTURE;
    show_flat(list_7180, AR0, 0xC2);
    lit_from_camera();
    return 1;
}
/* The picture behind them, in two halves. */
static void picture_makes(kr_ctx *c) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 2; i++) {
        model_is_read(c, 0x0015DB98);
        if (LEAVE) return;
    }
    if (picture_at(c, REF(0x8C576F28u), 98.489997863769531f)) picture_at(c, REF(0x8C576F08u), -100.5f);
}
PORT(8c0647e0, 4000000) { picture_makes(c); }

/* A page after the other: AR5 is a list of commands, up to a negative one. */
enum { A_PICTURE = 1, A_TEXT, WAITS, A_SOUND };
static void page_sound(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r0 = R0;
    R2 = *VIEW(uint32_t, AR5);
    AR5++;
    play_numbered(c);
    if (!LEAVE) R0 = r0;
}
PORT(8c08d920, 100000) { page_sound(c); }
static void page_picture(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r0 = R0;
    AR1 = *VIEW(uint32_t, AR5);
    AR5++;
    port_call(c, 0x8C0689E0u);
    if (LEAVE) return;
    show_flat(list_7178, AR0, 0xA2);
    struct object *it = OBJECT(AR0);
    const uint32_t *at = VIEW(uint32_t, AR5);
    it->position.x = (float)(int32_t)at[0];
    it->position.y = (float)(int32_t)at[1];
    *EDIT(uint32_t, AR0 + 0x5C / 4) = at[2];
    AR5 += 3;
    R0 = r0;
}
PORT(8c08d9a0, 40000) { page_picture(c); }
static void page_text(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = *VIEW(uint32_t, AR5);
    AR5++;
    const int32_t *at = VIEW(int32_t, AR5);
    AR5 += 2;
    text_in_middle(c, AR1, PAGE_TEXT, (float)at[0], (float)at[1], 1.6000000238418579102f);
}
PORT(8c08daa0, 60000) { page_text(c); }
static void pages_turn(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        process_return(c);
        return;
    }
    if (step == 1) {
        for (int i = 0; i < 3; i++) object_free_kind(c, PAGE_TEXT);
        spend(57);
    }
    for (;;) {
        R0 = *VIEW(uint32_t, AR5);
        AR5++;
        uint32_t what = R0;
        if ((int32_t)what < 0) break;
        if (what == WAITS) {
            AR2 = *VIEW(uint32_t, AR5);
            AR5++;
            process_sleep(AR2, PAGES_TURN, 1);
            return;
        }
        if (what == A_SOUND) {
            page_sound(c);
            if (LEAVE) return;
        }
        if (R0 == A_PICTURE) {
            page_picture(c);
            if (LEAVE) return;
        }
        if (R0 == A_TEXT) {
            page_text(c);
            if (LEAVE) return;
            spend(89);
        } else {
            spend(82);
        }
    }
    R1 = 4;
    process_call(c, screen_gets_dark, PAGES_TURN, 2);
}
PORT(8c08d760, 2000000) { pages_turn(c); }

/* The arcade game's people, and then those who made this version. */
void credits(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        scene_clear();
        R0 = 0;
        scene_is_plain();
        process_sleep(8, CREDITS, 1);
    } else if (step == 1) {
        model_is_read(c, 0x0015DB98);
        if (!LEAVE) model_is_read(c, 0x0015DB9B);
        if (!LEAVE && picture_at(c, REF(0x8C576F48u), 0.0f)) process_sleep(240, CREDITS, 2);
    } else if (step == 2) {
        R1 = 4;
        process_call(c, screen_gets_dark, CREDITS, 3);
    } else {
        scene_clear();
        model_is_read(c, 0x0015DB98);
        if (LEAVE) return;
        R2 = 37;
        play_numbered(c);
        if (LEAVE) return;
        R0 = 0;
        scene_is_plain();
        if (!text_in_middle(c, 0x000C5577, TITLE_TEXT, 0.0f, -100.0f, 1.1000000238418579102f)) return;
        AR5 = 0x000C574F;
        pages_turn(c);
    }
}
PORT(8c08d480, 4000000) { credits(c); }
void more_credits(kr_ctx *c) {
    spend(ROUTINE);
    scene_clear();
    R0 = 0;
    scene_is_plain();
    if (!text_in_middle(c, 0x000C557F, TITLE_TEXT, 0.0f, -100.0f, 1.1000000238418579102f)) return;
    AR5 = 0x000C57D2;
    pages_turn(c);
}
PORT(8c08db60, 4000000) { more_credits(c); }

/* The film of character R4's end, if he has one. */
void film_of_end(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    if (R4 != GORO && R4 != NOOB_SAIBOT && R4 != 23) {
        all_colours = 256;
        c->r[4] = R4 + 26;
        c->r[5] = 1;
        port_call_at(c, 0x8C05E320u, 0x8C08DC84u);                 /* it is played */
    }
    process_sleep(1, FILM_OF_END, 1);
}
PORT(8c08dc40, 4000000) { film_of_end(c); }

/* Names that rise from below, one after the other: on the list there is a text, a 1 for a pause, or something negative. */
void names_pass(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        scene_clear();
        first_human = second_human = R0 = 0;
        picture_makes(c);
        if (LEAVE) return;
        AR5 = 0x000C56D8;
        break;
    case 1:
        break;
    case 2:
        AR5++;
        spend(43);
        break;
    case 3:
        R1 = 4;
        process_call(c, screen_gets_dark, NAMES_PASS, 4);
        return;
    default:
        process_return(c);
        return;
    }
    R0 = *VIEW(uint32_t, AR5);
    if ((int32_t)R0 < 0) {
        process_sleep(360, NAMES_PASS, 3);
    } else if (R0 == 1) {
        AR5++;
        process_sleep(50, NAMES_PASS, 1);
    } else {
        process_start(NAME_RISES, 23);
        process_sleep(18, NAMES_PASS, 2);
    }
}
PORT(8c08d160, 4000000) { names_pass(c); }
PORT(8c08d340, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        if (!text_in_middle(c, *VIEW(uint32_t, AR5), TITLE_TEXT, 0.0f, 250.0f, 1.0f)) return;
        AR6 = AR0;
        OBJECT(AR0)->velocity.y = F0 = -1.9375f;
    } else {
        F0 = OBJECT(AR6)->position.y;
        if (!(F0 > -250.0f)) {
            object_free_quietly(AR6);
            process_end();
            return;
        }
        spend(26);
    }
    process_sleep(1, NAME_RISES, 1);
}
