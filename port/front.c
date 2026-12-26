/* From the opening film and title to the main menu.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { OPENING = 0x8C15D340u, TITLE = 0x8C159240u, MAIN_MENU = 0x8C159480u };
#define screen          REGISTER(0x8C2F3068u)
#define keys            REGISTER(0x8C2F3088u)
#define skip_title      REGISTER(0x8C336340u)
#define full_light      REGISTER(0x8C337930u)
#define cheats_enabled  GLOBAL(uint8_t, 0x8C33620Eu)
#define chosen_action   REGISTER(0x8C595E30u)
#define cursor          REGISTER(0x8C33633Cu)
#define selected        SELF->local[0]

/* A simple list of actions uses a 28-byte record. Settings (options.c) also carry
 * pointers to the two actions on Left/Right. The title has six actions and four hints. */
struct menu_action {
    int8_t up, down;
    uint8_t pad[2];
    uint32_t action;
    int8_t slot;
    uint8_t more[3];
    uint32_t text;
    float x, y, z;
};
_Static_assert(sizeof(struct menu_action) == 28, "menu action layout");

#define ACTIONS 0x8C336368u
static const struct menu_action *action(uint32_t base, uint32_t i) {
    return port_view(base + 28 * i);
}
static ref label(ref process, const struct menu_action *a) {
    return *VIEW(ref, process + (uint32_t)a->slot);
}

PORT(8c158ee0, 1500000) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 6; ++i) {
        if (i) spend(12);
        c->r[4] = 0x8C57186Cu;
        c->fr[4] = 0;
        c->fr[5] = kr_f_bits(action(ACTIONS, i)->y - 5.0f);
        c->fr[6] = kr_f_bits(1.0f);
        port_call(c, 0x8C1583A0u);
    }
    spend(4 * 12);                                /* four hints without bars */
    c->r[4] = 0x8C337D98u;
    port_call(c, 0x8C158280u);

    for (unsigned i = 0; i < 10; ++i) {
        if (i) spend(92);
        struct menu_action *a = &GLOBAL(struct menu_action, ACTIONS + 28 * i);
        AR0 = c->r[4] = a->text;
        R0 = c->fr[4] = kr_f_bits(a->y);
        port_call(c, 0x8C158440u);
        struct vector *p = &OBJECT(AR0)->position;
        if (i >= 6) p->x += i < 8 ? -240.0f : 240.0f;
        p->z = a->z;
        a->x = p->x;
        R1 = (uint32_t)a->slot;
        *EDIT(ref, AR7 + R1) = AR0;
    }
}

/* Restore the menu labels. The title keeps their current y for the fade. */
PORT(8c159040, 249) {
    (void)c;
    spend(ROUTINE);
    ref process = AR7;
    for (unsigned i = 0; i < 10; ++i) {
        if (i) spend(25);
        const struct menu_action *a = action(ACTIONS, i);
        AR0 = label(process, a);
        struct object *o = OBJECT(AR0);
        R0 = kr_f_bits(o->position.y);
        o->position.x = a->x;
        o->position.z = a->z;
        o->velocity.x = o->velocity.y = 0.0f;
    }
}
PORT(8c15b620, 2000) {
    spend(ROUTINE);
    uint32_t base = c->r[4];
    ref process = AR7;
    for (int32_t i = 0; i < (int32_t)c->r[5]; ++i) {
        if (i) spend(49);
        const struct menu_action *a = action(base, (unsigned)i);
        AR0 = label(process, a);
        struct object *o = OBJECT(AR0);
        o->position = (struct vector){a->x, a->y, a->z};
        if (i && base == 0x8C3368ACu) o->position.y += 42.0f;
        o->velocity = (struct vector){0};
    }
}
static void highlight(ref text) {
    spend(ROUTINE);
    const struct vector *at = &VIEW(struct object, text)->position;
    OBJECT(cursor)->position.y = at->y - 5.0f;
    OBJECT(cursor)->position.z = at->z;
}
PORT(8c1590e0, 24) { (void)c; AR0 = label(AR7, action(ACTIONS, selected)); highlight(AR0); }
PORT(8c15b740, 24) { highlight(label(AR7, action(c->r[4], selected))); }

static void navigate(kr_ctx *c, uint32_t base, int title) {
    spend(ROUTINE);
    for (unsigned down = 0; down < 2; ++down) {
        if (!(keys & (0x101u << down))) continue;
        if (!title) {
            REGISTER(0x8C336484u) = 0;
            full_light = REGISTER(0x8C337934u);
        }
        const struct menu_action *a = action(base, selected);
        R0 = (uint32_t)(down ? a->down : a->up);
        if (R0 != UINT32_MAX) {
            selected = R0;
            R2 = 800;
            play_numbered(c);
        }
        if (title) R5 = 1800;
    }
}
PORT(8c159160, 200000) { navigate(c, ACTIONS, 1); }
PORT(8c15b940, 200000) { navigate(c, c->r[4], 0); }

/* ---- opening and title ------------------------------------------------------------------------- */

static void play(kr_ctx *c, uint32_t number) {
    R2 = number;
    play_numbered(c);
}

/* Maps and menu decorations are flat objects. Some pictures are split down the middle. */
static void picture(kr_ctx *c, ref model, uint32_t back, float x) {
    AR1 = model;
    port_call_at(c, 0x8C0689E0u, back);
    if (LEAVE || (FLAGS & ZERO)) return;
    R0 = kr_f_bits(x);
    OBJECT(AR0)->position.x = x;
    show_flat(list_7180, AR0, 0xC2);
}

static void opening(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        game_phase = 2;
        screen = 16;
        selected = 0;
        scene_clear();
        if (LEAVE) return;
        AR0 = 0x15BCEC;
        model_read(c);
        if (LEAVE) return;
        AR1 = REF(REGISTER(0x8C336B90u + 4 * selected));
        port_call_at(c, 0x8C0689E0u, 0x8C15D404u);
        if (LEAVE) return;
        OBJECT(AR0)->position.x = 0.0f;
        OBJECT(AR0)->kind = R0 = 31;
        show_flat(list_7178, AR0, 0xA2);
        if (LEAVE) return;
        AR5 = AR0;
        full_light = 256;
        process_sleep(240, OPENING, 1);
        return;
    }
    if (step <= 2) {
        AR0 = AR5;
        object_free(AR0);
        full_light = 256;
    }
    if (step <= 3) {
        c->r[4] = c->r[5] = 0;
        port_call_at(c, 0x8C05E320u, 0x8C15D47Cu);
    }
    if (step <= 4) {
        c->r[4] = 1;
        c->r[5] = 0;
        port_call_at(c, 0x8C05E320u, 0x8C15D484u);
        REGISTER(0x8C337B84u) = 1;
        AR0 = 0x163D00;
        model_read(c);
        if (LEAVE) { spend(42); return; }
        picture(c, 0x163D03, 0x8C15D4B0u, -160.0f);
        if (LEAVE) return;
        AR4 = AR0;
        picture(c, 0x163D0B, 0x8C15D4F4u, 160.0f);
        if (LEAVE) return;
        AR5 = AR0;
        process_sleep(240, OPENING, 5);
        return;
    }
    if (step == 5) {
        AR0 = AR5;
        object_free(AR0);
        AR0 = AR4;
        object_free(AR0);
        REGISTER(0x8C337B84u) = 0;
        full_light = 256;
        port_call(c, 0x8C0649A0u);
        if (LEAVE) return;
    }
    game_phase = 2;
    screen = 1;
    process_return(c);
}
PORT(8c15d340, 4000000) { opening(c); }

#define sequence_pos   REGISTER(0x8C336490u)
#define sequence_time  REGISTER(0x8C336494u)
static void title(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        skip_title = 0;
        game_phase = 2;
        screen = 17;
        sequence_pos = 0;
        sequence_time = 20;
        scene_clear();
        if (LEAVE) return;
        AR0 = 0x15DBA1;
        model_read(c);
        if (LEAVE) return;
        AR1 = 0x15DC6A;
        port_call_at(c, 0x8C0689E0u, 0x8C1592CEu);
        if (LEAVE) return;
        OBJECT(AR0)->position.x = 0.0f;
        OBJECT(AR0)->kind = R0 = 31;
        show_flat(list_7180, AR0, 0xC2);
        if (LEAVE) return;
        lit_from_camera();
        if (!LEAVE) process_sleep(5, TITLE, 1);
        return;
    case 1:
        play(c, 9);
        if (LEAVE) return;
        full_light = 256;
        process_start(0x8C158720u, 0);             /* also watches Start in a demonstration */
        R5 = 1800;
        break;
    default:
        if (keys & REGISTER(0x8C336498u + 4 * sequence_pos)) {
            sequence_time = 15;
            if (++sequence_pos == 4) play(c, 0x18BF);
            if ((int32_t)sequence_pos > 7) {
                play(c, 3270);
                cheats_enabled = 1;
            }
        }
        if (!--sequence_time) sequence_pos = 0;
        if ((int32_t)--R5 <= 0) {
            port_call(c, 0x8C0649A0u);
            if (LEAVE) return;
            game_phase = 2;
            screen = 1;
            process_return(c);
            return;
        }
        spend(62);
        break;
    }
    process_sleep(1, TITLE, 2);
}
PORT(8c159240, 4000000) { title(c); }

/* ---- the main menu process ---------------------------------------------------------------------- */

static void reset_modes(void) {
    R0 = REGISTER(0x8C21F044u) = frames_passed = 0;
    scene_is_plain();
    GLOBAL(uint8_t, 0x8C33620Du) = 0;
    REGISTER(0x8C3377A8u) = REGISTER(0x8C3377B0u) = REGISTER(0x8C3377BCu) = 0;
    practising = REGISTER(0x8C3377C0u) = REGISTER(0x8C3377CCu) = 0;
    REGISTER(0x8C337560u) = 0;
    for (unsigned i = 0; i < 6; ++i) REGISTER(0x8C3378E0u + 4 * i) = 0;
    REGISTER(0x8C315474u) = REGISTER(0x8C315478u) = kodes = REGISTER(0x8C3377A0u) = 0;
    REGISTER(0x8C337798u) = REGISTER(0x8C33779Cu) = REGISTER(0x8C3369ACu);
}

static void prepare_menu(kr_ctx *c) {
    skip_title = 0;
    port_call(c, 0x8C0649A0u);
    if (LEAVE) { spend(14); return; }
    if (GLOBAL(uint8_t, 0x8C33648Cu)) GLOBAL(uint8_t, 0x8C33648Cu) = 0;
    port_call(c, 0x8C0649A0u);
    if (LEAVE) { spend(24); return; }
    AR0 = REF(0x8C5772CCu);
    model_read(c);
    if (LEAVE) { spend(35); return; }
    AR0 = REF(0x8C578AC0u);
    model_read(c);
    if (LEAVE) { spend(44); return; }
    process_sleep(1, MAIN_MENU, 3);
}

static void next_menu_frame(void) {
    random_word();
    process_sleep(1, MAIN_MENU, 4);
}
static void begin_menu(kr_ctx *c) {
    AR0 = c->r[4] = the_camera;
    c->r[5] = 0x8C33635Cu;
    port_call(c, 0x8C158580u);
    OBJECT(AR0)->angles.x = -0.125f;
    AR0 = c->r[4] = effect_light;
    OBJECT(AR0)->light = R0 = kr_f_bits(0.95f);
    c->r[5] = 0x8C336344u;
    port_call(c, 0x8C158580u);

    picture(c, 0x15DCE1, 0x8C159710u, -100.0f);
    if (LEAVE) { spend(49); return; }
    picture(c, 0x15DCE9, 0x8C159752u, 100.0f);
    if (LEAVE) { spend(82); return; }
    play(c, 81);
    port_call_at(c, 0x8C158EE0u, 0x8C159798u);
    port_call_at(c, 0x8C159040u, 0x8C15979Eu);
    selected = 0;
    R5 = 1800;
    next_menu_frame();
}
static void fade_from_menu(kr_ctx *c, unsigned step) {
    R1 = 32;
    process_call(c, screen_gets_dark, MAIN_MENU, step);
}

/* All four calls for layout, navigation and highlighting stay on the dispatch path.
 * Enhanced play adds Online, then maps the cursor back onto the six retail actions. */
static int choose_action(kr_ctx *c) {
    port_call_at(c, 0x8C159040u, 0x8C1597E6u);
    port_call_at(c, 0x8C159160u, 0x8C1597ECu);
    port_call_at(c, 0x8C1590E0u, 0x8C1597F2u);
    if (!(REGISTER(0x8C2F3078u) & 32) && !(REGISTER(0x8C2F307Cu) & 4)
        && !selected && cheats_enabled) {
        port_go_on(c, 0x8C15D920u);
        return 1;
    }
    port_call(c, 0x8C1580E0u);
    if (!c->r[0]) return 0;
    AR0 = action(ACTIONS, selected)->action;
    if (!AR0) return 0;
    play(c, 810);
    chosen_action = AR0;
    if (chosen_action == 0x8C158B40u && (REGISTER(0x8C336200u) || REGISTER(0x8C336204u))) {
        play(c, 815);
        return 0;
    }
    port_call_at(c, 0x8C159040u, 0x8C1599E4u);
    fade_from_menu(c, 5);
    return 1;
}

PORT(8c159480, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        reset_modes();
        if (REGISTER(0x8C336208u)) {
            REGISTER(0x8C336208u) = 0;
            GLOBAL(uint8_t, 0x8C3378CFu) = GLOBAL(uint8_t, 0x8C3378F8u);
            port_go_on(c, 0x8C158E40u);
            return;
        }
        game_phase = 2;
        screen = 1;
        if (REGISTER(0x8C336480u)) {
            REGISTER(0x8C336480u) = 0;
            process_call(c, opening, MAIN_MENU, 1);
            return;
        }
        /* fall through */
    case 1:
        port_call(c, 0x8C0649A0u);
        if (LEAVE) { spend(18); return; }
        port_call(c, 0x8C05E400u);
        if (skip_title) prepare_menu(c);
        else process_call(c, title, MAIN_MENU, 2);
        return;
    case 2:
        fade_from_menu(c, 8);
        return;
    case 3:
        begin_menu(c);
        return;
    case 4:
        if (choose_action(c)) return;
        break;
    case 5: case 6: case 7:
        port_call_at(c, chosen_action, 0x8C159A50u);
        if (LEAVE) return;
        break;
    default:
        play(c, 0);
        scene_clear();
        process_return(c);
        return;
    }
    if ((int32_t)--R5 > 0) {
        spend(348);
        next_menu_frame();
    } else {
        R5 = 60;
        port_call_at(c, 0x8C159040u, 0x8C159A72u);
        fade_from_menu(c, 8);
    }
}

/* Both pause pages share the bars, whose positions come from the full
 * page even when some of its actions are absent. */
static void pause_bar(kr_ctx *c, uint32_t picture, unsigned i, float offset) {
    const struct menu_action *a = action(0x8C336804u, i);
    TESTED = c->r[4] = picture;
    c->fr[4] = 0;
    c->fr[5] = kr_f_bits(a->y + offset - 16.0f);
    c->fr[6] = kr_f_bits(a->z);
    port_call(c, 0x8C1583A0u);
}
PORT(8c15b480, 1800000) {
    spend(ROUTINE);
    uint32_t page = c->r[4];
    int32_t count = (int32_t)c->r[5];
    for (unsigned i = 1; i <= 5; i++) {
        if (i > 1) spend(20);
        pause_bar(c, i == 1 ? 0x8C57194Cu : 0x8C57190Cu, i, 0.0f);
    }
    pause_bar(c, 0x8C57192Cu, 5, 21.0f);
    c->r[4] = 0x8C5718ECu;
    port_call(c, 0x8C158280u);
    for (int32_t i = 0; i < count; i++) {
        if (i) spend(60);
        struct menu_action *a = &GLOBAL(struct menu_action, page + 28u * i);
        F0 = a->y;
        if (i && page == 0x8C3368ACu) F0 += 42.0f;
        AR0 = c->r[4] = a->text;
        c->fr[4] = R0;
        port_call(c, 0x8C158440u);
        struct vector *at = &OBJECT(AR0)->position;
        at->z = a->z;
        a->x = at->x;
        R1 = (uint32_t)a->slot;
        *EDIT(ref, AR7 + R1) = AR0;
    }
}
