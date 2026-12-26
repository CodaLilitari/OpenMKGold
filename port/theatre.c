/* Movie theatre. Each face has a biography and can earn the ending
 * for that fighter. The bottom row also holds the intro and the exit.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { THEATRE = 0x8C165000u };
#define column       REGISTER(0x8C337B24u)
#define row          REGISTER(0x8C337B28u)
#define held_for     REGISTER(0x8C337B2Cu)
#define keys         REGISTER(0x8C2F3088u)
#define extra        GLOBAL(uint8_t, 0x8C336213u)
#define unlocked(i)  GLOBAL(int8_t, 0x8C3376CCu + (i))
#define fighter(i)   GLOBAL(int8_t, 0x8C3371F8u + (i))
#define cursor       SELF->local[19]
#define exit_dim     SELF->local[1]
#define exit_lit     SELF->local[2]

PORT(8c165a00, 184) {
    spend(ROUTINE);
    for (unsigned i = 0; i <= 20; ++i) {
        if (i) spend(8);
        if ((uint32_t)fighter(i) == c->r[4]) unlocked(i) = 1;
    }
    if (extra && c->r[4] == 22) unlocked(21) = 1;
}

static void sound(kr_ctx *c, uint32_t n) {
    R2 = n;
    play_numbered(c);
}
static int pressed(kr_ctx *c, uint32_t test) {
    port_call(c, test);
    return c->r[0] != 0;
}
static int picture(kr_ctx *c, ref model, uint32_t back, unsigned branch) {
    AR1 = model;
    port_call_at(c, 0x8C0689E0u, back);
    if (LEAVE) { if (branch) spend(branch); return 0; }
    show_flat(list_7178, AR0, 0xA2);
    if (LEAVE) { if (branch) spend(branch + 6); return 0; }
    return 1;
}
static float x(uint32_t place) { return (float)(int32_t)place * 69.0f - 138.0f; }
static float y(uint32_t place) { return (float)(int32_t)place * 44.0f - 44.0f - 30.0f; }
static uint32_t slot(void) { return 5 * row + column; }

static int open_theatre(kr_ctx *c) {
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 14;
    port_call(c, 0x8C0649A0u);
    if (LEAVE) { spend(42); return 0; }
    SELF->local[0] = 0;
    port_call(c, 0x8C15CFC0u);
    AR0 = 0x15DCB6;
    model_read(c);
    if (LEAVE) { spend(65); return 0; }
    if (!picture(c, 0x15DE59, 0x8C165118u, 76)) return 0;
    OBJECT(AR0)->position.y = -110.0f;
    if (!picture(c, 0x15DE49, 0x8C16514Au, 101)) return 0;
    OBJECT(AR0)->position.x = 145.0f;
    OBJECT(AR0)->position.y = 105.0f;
    exit_dim = AR0;
    if (!picture(c, 0x15DE51, 0x8C16518Eu, 0)) return 0;
    OBJECT(AR0)->position.x = 145.0f;
    OBJECT(AR0)->position.y = 105.0f;
    exit_lit = AR0;
    object_unseen();

    if (extra && unlocked(21) == -1) unlocked(21) = 0;
    for (unsigned col = 0; col < 5; ++col) {
        if (col) spend(82);
        for (unsigned line = 0; line < 5; ++line) {
            if (line) spend(66);
            unsigned n = 5 * line + col;
            if (unlocked(n) == -1) continue;
            uint32_t image = REGISTER(0x8C3376E8u + 8 * n + (unlocked(n) ? 4 : 0));
            if (!picture(c, HALVED(image), 0x8C165242u, 0)) return 0;
            OBJECT(AR0)->position = (struct vector){x(col), y(line), 1.0f};
        }
    }
    AR1 = 0x15DE61;
    port_call_at(c, 0x8C0685E0u, 0x8C16529Cu);
    if (LEAVE) return 0;
    show_flat(list_717c, AR0, 0xA2);
    if (LEAVE) return 0;
    OBJECT(AR0)->position.z = 1.0f;
    cursor = AR0;
    sound(c, 33);
    held_for = 0;
    return 1;
}
static void reopen(void) { process_sleep(1, THEATRE, 1); }
static int secret(kr_ctx *c) {
    if (column != 3 || row != 2 || !GLOBAL(uint8_t, 0x8C33620Eu)) return 0;
    if (REGISTER(0x8C2F3078u) & 0x70) { held_for = 0; return 0; }
    if (++held_for == 300) sound(c, 0x18BF);
    if ((int32_t)held_for <= 600) return 0;
    for (unsigned i = 0; i <= 20; ++i) {
        if (i) spend(5);
        unlocked(i) = 1;
    }
    unlocked(21) = 1;
    spend(398);
    sound(c, 810);
    reopen();
    return 1;
}
static void highlight(kr_ctx *c) {
    if (unlocked(slot()) != -1) {
        OBJECT(AR0)->position.x = x(column);
        OBJECT(AR0)->position.y = y(row);
        AR0 = exit_dim;
        port_call(c, 0x8C06ABA0u);
        AR0 = exit_lit;
        object_unseen();
    } else {
        object_unseen();
        AR0 = exit_dim;
        object_unseen();
        AR0 = exit_lit;
        port_call(c, 0x8C06ABA0u);
        column = row = 4;
    }
}
static void to_column(kr_ctx *c, uint32_t next) {
    column = next;
    sound(c, 800);
}
static void move(kr_ctx *c) {
    if ((keys & 0x101) && (int32_t)row > 0) { --row; sound(c, 800); }
    if ((keys & 0x202) && (int32_t)row < 4) { ++row; sound(c, 800); }
    if (row != 4) {
        if ((keys & 0x404) && (int32_t)column > 0) to_column(c, column - 1);
        if ((keys & 0x808) && (int32_t)column < 4) to_column(c, column + 1);
        return;
    }
    if (keys & 0x404) {
        if (column == 4) to_column(c, extra ? 1 : 0);
        else if (extra && (int32_t)column > 0) to_column(c, column - 1);
    }
    if (keys & 0x808) {
        if (column == (extra ? 1u : 0u)) to_column(c, 4);
        else if (extra && (int32_t)column < 4) to_column(c, column + 1);
    }
}
static void movie(kr_ctx *c, uint32_t number, uint32_t back, unsigned cycles) {
    c->r[4] = number;
    c->r[5] = 1;
    port_call_at(c, 0x8C05E320u, back);
    spend(cycles);
    reopen();
}
static void leave(kr_ctx *c) {
    R1 = 6;
    process_call(c, screen_gets_dark, THEATRE, 4);
}
static void choose(kr_ctx *c) {
    if ((REGISTER(0x8C2F308Cu) & 0x44) && !(row == 4 && column == 4)) {
        sound(c, 800);
        scene_clear();
        if (row != 4) R0 = (uint32_t)fighter(slot());
        else if (!column) R0 = 15;
        else if (column == 1) R0 = 22;
        movie(c, R0 + 3, 0x8C1656F8u, 836);
        return;
    }
    if (pressed(c, 0x8C158040u)) { leave(c); return; }
    if (pressed(c, 0x8C1580E0u)) {
        if (row == 4 && !column) {
            scene_clear();
            movie(c, 2, 0x8C1657F6u, 963);
            return;
        }
        if (row == 4 && column == 4) {
            sound(c, 800);
            leave(c);
            return;
        }
        if (row != 4 || column == 1) {
            if (unlocked(slot())) {
                sound(c, 800);
                int last = row == 4;
                R4 = last ? 22u : (uint32_t)fighter(slot());
                scene_clear();
                process_call(c, film_of_end, THEATRE, last ? 3 : 2);
                return;
            }
            sound(c, 815);
        }
    }
    process_sleep(1, THEATRE, 5);
}
PORT(8c165000, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        column = row = 4;
        sound(c, 810);
        reopen();
        return;
    case 1: if (!open_theatre(c)) return; break;
    case 2: case 3: reopen(); return;
    case 4: port_go_on(c, 0x8C15D060u); return;
    default: break;
    }
    AR0 = cursor;
    if (frames_passed & 8) port_call(c, 0x8C06ABA0u);
    else object_unseen();
    if (secret(c)) return;
    highlight(c);
    move(c);
    choose(c);
}
