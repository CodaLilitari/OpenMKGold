/* Endurance match settings and the two-player join screen.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {
    PAGE = 0x8C3375C0u, CHOOSE = 0x8C163D80u, BLINK = 0x8C164140u, JOIN = 0x8C164220u
};
#define choice          SELF->local[0]
#define prompt(side)    SELF->local[1 + (side)]
#define idle            REGISTER(0x8C337B00u)
#define ready(side)     REGISTER(0x8C337928u + 4u * (side))

static void play(kr_ctx *c, uint32_t id) {
    R2 = id;
    play_numbered(c);
}
static void drop(ref id) {
    AR0 = id;
    object_free(id);
}
static int pressed(kr_ctx *c, uint32_t test) {
    port_call(c, test);
    return c->r[0] != 0;
}
static void centre(kr_ctx *c, uint32_t label, float y) {
    c->r[4] = label;
    c->fr[4] = kr_f_bits(y);
    port_call(c, 0x8C158440u);
}
static int begin(kr_ctx *c) {
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 1;
    port_call(c, 0x8C0649A0u);
    return !LEAVE;
}
static void back(kr_ctx *c) {
    REGISTER(0x8C336340u) = 1;
    port_go_on(c, 0x8C159480u);
}

static ref *label_slot(unsigned i) {
    return EDIT(ref, AR7 + (uint32_t)GLOBAL(int8_t, PAGE + 36 * i + 16));
}
static void labels(kr_ctx *c) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 5; ++i) {
        if (i) spend(57);
        uint32_t item = PAGE + 36 * i;
        drop(*label_slot(i));
        R0 = REGISTER(item + 28);
        AR0 = REGISTER(item + 20);
        centre(c, AR0, F0);
        struct object *label = OBJECT(AR0);
        label->position.z = GLOBAL(float, item + 32);
        GLOBAL(float, item + 24) = label->position.x;
        R1 = (uint32_t)GLOBAL(int8_t, item + 16);
        *label_slot(i) = AR0;
    }
}
PORT(8c163ca0, 750000) { labels(c); }

static void choose_open(kr_ctx *c) {
    if (!begin(c)) return;
    port_call(c, 0x8C15CFC0u);
    play(c, 9);
    R5 = 0x1C20;
    for (unsigned i = 0; i < 5; ++i) {
        if (i) spend(28);
        uint32_t item = PAGE + 36 * i;
        c->r[4] = 0x8C5718CCu;
        c->fr[4] = 0;
        c->fr[5] = kr_f_bits(GLOBAL(float, item + 28) - 5.0f);
        c->fr[6] = REGISTER(item + 32);
        port_call(c, 0x8C1583A0u);
        *label_slot(i) = 0;
    }
    c->r[4] = 0x8C337DECu;
    port_call(c, 0x8C158280u);
    choice = 4;
}
static void choose_leave(kr_ctx *c, int exit) {
    play(c, exit ? 815 : 805);
    labels(c);
    R1 = 32;
    process_call(c, screen_gets_dark, CHOOSE, exit ? 3 : 2);
}
static int choose_row(kr_ctx *c) {
    labels(c);
    c->r[4] = PAGE;
    port_call(c, 0x8C15A3E0u);
    c->r[4] = PAGE;
    port_call(c, 0x8C15A460u);
    if (!pressed(c, 0x8C1580E0u)) return 0;
    AR5 = REGISTER(PAGE + 36 * choice + 12);
    if (!AR5) return (FLAGS & CARRY) != 0;
    if (AR5 == 0x8C159F00u) return 1;
    if (AR5 == 0x8C158B40u && (REGISTER(0x8C336200u) || REGISTER(0x8C336204u))) {
        play(c, 815);
        return 0;
    }
    choose_leave(c, 0);
    return 0;
}
PORT(8c163d80, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 2) { back(c); return; }
    int exit;
    if (step == 2) {
        port_call_at(c, AR5, 0x8C163F8Cu);
        if (LEAVE) { spend(21); return; }
        exit = (FLAGS & CARRY) != 0;
    } else {
        if (!step) {
            choose_open(c);
            if (LEAVE) return;
        }
        exit = choose_row(c);
        if (LEAVE) return;
    }
    if (exit || pressed(c, 0x8C158040u)) choose_leave(c, 1);
    else process_sleep(1, CHOOSE, 1);
}

/* The marker has its own eight-frame blink. */
PORT(8c164140, 24) {
    (void)c;
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) AR6 = OBJECT(AR6)->parts;
    PART(AR6)->mesh = R0 = step == 1 ? 0x15DBBA : 0x15DBB2;
    process_sleep(8, BLINK, step == 1 ? 2 : 1);
}
static void make_marker(kr_ctx *c) {
    for (unsigned side = 0; side < 2; ++side) {
        AR1 = side ? 0x15DC8A : 0x15DC82;
        port_call_at(c, 0x8C0685E0u, side ? 0x8C164346u : 0x8C1642F0u);
        if (LEAVE || (FLAGS & ZERO)) return;
        OBJECT(AR0)->position.x = F0 = side ? 100.0f : -99.0f;
        OBJECT(AR0)->kind = R0 = 31;
        show_flat(list_7180, AR0, 0xC2);
        if (LEAVE) return;
    }
    AR1 = 0x15DBB2;
    port_call_at(c, 0x8C0685E0u, 0x8C16438Eu);
    if (LEAVE || (FLAGS & ZERO)) return;
    OBJECT(AR0)->kind = 590;
    port_call_at(c, 0x8C067780u, 0x8C1643B6u);
    if (LEAVE) return;
    OBJECT(AR0)->position = (struct vector){-0.325f, 0.096f, -3.2f};
    AR6 = AR0;
    AR0 = the_camera;
    R0 = 0;
    OBJECT(AR0)->angles = (struct vector){0};
    OBJECT(AR0)->position = (struct vector){0, 0, -5};
    process_start(BLINK, 565);
}
static void join_label(kr_ctx *c, unsigned side, uint32_t text, float y) {
    centre(c, text, y);
    OBJECT(AR0)->position.z = 1.25f;
    OBJECT(AR0)->position.x += side ? 130.0f : -130.0f;
}
static void join_open(kr_ctx *c) {
    REGISTER(0x8C336340u) = 0;
    idle = 0;
    ready(0) = ready(1) = 0;
    ready(GLOBAL(uint8_t, 0x8C3378CFu) != 1) = 1;
    if (!begin(c)) return;
    AR0 = 0x15DBA7;
    model_read(c);
    if (LEAVE) return;
    play(c, 81);
    make_marker(c);
    if (LEAVE) return;
    choice = prompt(0) = prompt(1) = 0;
    join_label(c, 0, 0x8C321E90u, 130.0f);
    join_label(c, 1, 0x8C321E9Cu, 130.0f);
    process_sleep(1, JOIN, 3);
}
static void show_ready(kr_ctx *c) {
    drop(prompt(0));
    drop(prompt(1));
    for (unsigned i = 0; i < 2; ++i) {
        join_label(c, i, ready(i) ? 0x8C33767Cu : 0x8C337674u, 150.0f);
        prompt(i) = AR0;
    }
    if (!ready(0)) port_call(c, 0x8C15B7C0u);
    if (!ready(1)) port_call(c, 0x8C15B860u);
}
static void move_marker(kr_ctx *c) {
    if (choice < 2) OBJECT(AR6)->position.x = F0 = choice ? 0.32f : -0.325f;
    uint32_t held = REGISTER(0x8C2F3078u);
    if ((held & 0x404) != 0x404) {
        if (choice) { play(c, 800); choice = 0; }
        idle = 0;
    } else if ((held & 0x808) != 0x808) {
        if (choice != 1) { play(c, 800); choice = 1; }
        idle = 0;
    }
}
static void confirm(kr_ctx *c, unsigned side) {
    if (!pressed(c, side ? 0x8C1580A0u : 0x8C158060u)) return;
    idle = 0;
    if (ready(side)) {
        drop(AR6);
        AR6 = 0;
        play(c, 810);
        process_kill_all_of(565);
    } else {
        ready(side) = 1;
        play(c, 805);
    }
}
PORT(8c164220, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: join_open(c); return;
    case 1:
        port_call(c, 0x8C0649A0u);
        if (LEAVE) { spend(73); return; }
        if (ready(0) && ready(1)) port_go_on(c, choice ? 0x8C158D60u : 0x8C158A80u);
        else port_go_on(c, choice ? 0x8C158CC0u : 0x8C158940u);
        return;
    case 2: back(c); return;
    default: break;
    }
    show_ready(c);
    if (AR6) {
        move_marker(c);
        confirm(c, 0);
        confirm(c, 1);
        if ((int32_t)++idle > 1800) spend(169);
        else if (pressed(c, 0x8C158040u)) {
            play(c, 815);
            R1 = 32;
            process_call(c, screen_gets_dark, JOIN, 2);
            return;
        } else {
            spend(624);
            process_sleep(1, JOIN, 3);
            return;
        }
    }
    R1 = 32;
    process_call(c, screen_gets_dark, JOIN, 1);
}
