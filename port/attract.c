/* The title loop and the demonstrations between games.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define mode         REGISTER(0x8C2F3068u)
#define tours        REGISTER(0x8C2F301Cu)
#define seen_intro   REGISTER(0x8C32C180u)
#define screen(a)    do { port_call(c, (a)); if (LEAVE) return; } while (0)

/* Each entry on the tour is itself a process, often lasting many frames. */
static void next_screen(kr_ctx *c, uint32_t target, uint32_t back, unsigned step) {
    struct process *self = SELF;
    self->routine = back;
    AR0 = self->stack;
    *EDIT(uint32_t, AR0) = step << 24 | (back & 0xFFFFFF);
    self->stack = ++AR0;
    c->r[4] = 0xFFFFFF;
    port_call(c, target);
    LEAVE = 1;
}

#define TOUR 0x8C062260u
PORT(8c062260, 4000000) {
    spend(ROUTINE);
again:
    process_kill_others();
    process_forget_callers();
    unsigned step = step_now();
    switch (step) {
    case 0:
        R0 = 0;
        port_call(c, 0x8C166AA0u);
        process_sleep(1, TOUR, 1);
        return;
    case 1:
        R2 = 0;
        play_numbered(c);
        if (LEAVE) return;
        mode = 0;
        R0 = game_phase = 2;
        R2 = 0;
        play_numbered(c);
        if (LEAVE) return;
        screen(0x8C0654C0u);
        R0 = seen_intro = tours = REGISTER(0x8C33619Cu) = REGISTER(0x8C3361A0u) = 0;
        process_sleep(1, TOUR, 2);
        return;
    default:
        R0 = ++tours;
        if (R0 > 3) R0 = seen_intro = 1;
        spend(831);
        /* fall through */
    case 2:
        R0 = REGISTER(0x8C3162D4u) = REGISTER(0x8C3162D8u) = 0;
        REGISTER(0x8C3162DCu) = REGISTER(0x8C3162E0u) = 0;
        port_call(c, 0x8C0601C0u);
        next_screen(c, 0x8C159480u, TOUR, 3);
        return;
    case 3:
        c->r[4] = 2;
        c->r[5] = 1;
        port_call(c, 0x8C05E320u);
        if (c->r[0]) { spend(191); goto again; }
        /* fall through */
    case 4:
        R2 = 0;
        play_numbered(c);
        if (LEAVE) { spend(69); return; }
        port_call(c, 0x8C0601C0u);
        next_screen(c, 0x8C062A80u, TOUR, 5);
        return;
    case 5: case 6:
        next_screen(c, 0x8C063800u, TOUR, random_chance(100) ? 7 : 9);
        return;
    case 7: case 19: next_screen(c, 0x8C063E20u, TOUR, step + 1); return;
    case 8: case 10: case 15:
        if (step == 15) process_start(0x8C158720u, 0);
        port_call(c, 0x8C0601C0u);
        next_screen(c, 0x8C064A80u, TOUR, step == 15 ? 16 : 11);
        return;
    case 9: case 14: next_screen(c, 0x8C0639E0u, TOUR, step + 1); return;
    case 11: case 16: next_screen(c, 0x8C064320u, TOUR, step + 1); return;
    case 12: next_screen(c, 0x8C0635C0u, TOUR, 13); return;
    case 13: case 18: next_screen(c, 0x8C063800u, TOUR, step + 1); return;
    case 17: next_screen(c, 0x8C064240u, TOUR, 18); return;
    }
}

PORT(8c062a80, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        screen(0x8C093000u);
        mode = 3;
        process_start(0x8C158720u, 0);
        for (unsigned i = 0; i < 2; ++i) {
            AR0 = 0x15DBA4;
            screen(0x8C0EC600u);
        }
        for (unsigned i = 0; i < 2; ++i) {
            AR1 = 0x15DC72 + 8 * i;
            screen(0x8C0689E0u);
            F0 = OBJECT(AR0)->position.x = i ? 119.0f : -80.0f;
            R0 = OBJECT(AR0)->kind = 31;
            screen(0x8C0679E0u);
            screen(0x8C064900u);
        }
        process_sleep(480, 0x8C062A80u, 1);
        return;
    case 1:
        R1 = 4;
        next_screen(c, 0x8C092760u, 0x8C062A80u, 2);
        return;
    default: process_return(c); return;
    }
}

PORT(8c062ce0, 4000000) {
    spend(ROUTINE);
    if (!step_now()) { process_sleep(180, 0x8C062CE0u, 1); return; }
    screen(0x8C062D60u);
    process_end();
}

PORT(8c062d60, 4000000) {
    spend(ROUTINE);
    AR1 = 0x15C8EB;
    screen(0x8C0685E0u);
    if (FLAGS & ZERO) return;
    OBJECT(AR0)->position.x = -265.0f;
    F0 = OBJECT(AR0)->position.y = 115.0f;
    screen(0x8C0678A0u);
    F0 = OBJECT(AR0)->position.z = 1.3f;
}

PORT(8c062e20, 4000000) {
    spend(ROUTINE);
    unsigned step = step_now();
    if (step == 1) {
        F0 = 50.0f;
        OBJECT(AR4)->position = (struct vector){F0, F0, F0};
        process_sleep(3, 0x8C062E20u, 2);
    } else {
        if (step == 0) { AR5 = 4; AR4 = REGISTER(0x8C309A60u); }
        else {
            if (!--AR5) { process_return(c); return; }
            spend(78);
        }
        F0 = -1.0f;
        OBJECT(AR4)->position = (struct vector){0, -1.5f, F0};
        process_sleep(3, 0x8C062E20u, 1);
    }
}

PORT(8c065420, 200000) {
    spend(ROUTINE);
    if (!step_now()) { process_sleep(15, 0x8C065420u, 1); return; }
    R0 = AR6;
    screen(0x8C0DC300u);
    process_end();
}

PORT(8c062fa0, 4000000) {
    spend(ROUTINE);
    if (step_now()) { process_end(); return; }
    object_free_kind(c, 628);
    REGISTER(0x8C337930u) = 256;
    R1 = 2;
    next_screen(c, 0x8C092880u, 0x8C062FA0u, 1);
}

PORT(8c0630a0, 1000) {
    (void)c;
    spend(ROUTINE);
    unsigned step = step_now();
    if (step == 0) {
        AR6 = 0;
        AR4 = REGISTER(0x8C309A60u);
    }
    if (step == 1) {
        F0 = 50.0f;
        OBJECT(AR4)->position = (struct vector){F0, F0, F0};
    } else {
        F0 = -1.0f;
        OBJECT(AR4)->position = (struct vector){0, -1.5f, F0};
    }
    AR2 = GLOBAL(uint8_t, 0x8C2F2F84u + AR6);
    ++AR6;
    if (step == 1 && !AR2) process_end();
    else process_sleep(AR2, 0x8C0630A0u, step == 1 ? 2 : 1);
}

PORT(8c0631e0, 4000) {
    (void)c;
    spend(ROUTINE);
    stack_push(R2);
    process_look_for(608);
    R2 = stack_pop();
}

PORT(8c063240, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        screen(0x8C093000u);
        mode = 4;
        process_start(0x8C158720u, 0);
        AR1 = 0x15DC6A;
        screen(0x8C0689E0u);
        OBJECT(AR0)->position.x = 0;
        R0 = OBJECT(AR0)->kind = 31;
        screen(0x8C0679E0u);
        screen(0x8C064900u);
        R2 = 9;
        play_numbered(c);
        if (!LEAVE) process_sleep(480, 0x8C063240u, 1);
        return;
    case 1:
        R1 = 4;
        next_screen(c, 0x8C092760u, 0x8C063240u, 2);
        return;
    default: process_return(c); return;
    }
}

PORT(8c063400, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        R2 = 845;
        play_numbered(c);
        if (LEAVE) return;
        AR6 = 0xBCBE4;
    }
    R0 = *VIEW(uint32_t, AR6);
    ++AR6;
    if (!F0) { process_return(c); return; }
    F1 = OBJECT(AR4)->position.y + F0;
    OBJECT(AR4)->position.y = OBJECT(AR5)->position.y = F1;
    process_sleep(2, 0x8C063400u, 1);
}

static void shift_vertical(void) {
    spend(ROUTINE);
    F1 = (float)(int32_t)R1;
    F0 = OBJECT(AR0)->position.y += F1;
}
PORT(8c063500, 48) { (void)c; spend(ROUTINE); R1 = -400; shift_vertical(); }
PORT(8c063540, 48) { (void)c; spend(ROUTINE); R1 = 400; shift_vertical(); }
PORT(8c063580, 24) { (void)c; shift_vertical(); }

#define lamp REGISTER(0x8C309A60u)
static void fade_out(kr_ctx *c, unsigned speed, uint32_t back, unsigned step) {
    R1 = speed;
    next_screen(c, 0x8C092760u, back, step);
}

PORT(8c0635c0, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        screen(0x8C0649A0u);
        mode = 10;
        screen(0x8C0647E0u);
        AR0 = 0x15DB9E;
        screen(0x8C0EC600u);
        process_start(0x8C158720u, 0);
        AR1 = 0x15DBAA;
        screen(0x8C0685E0u);
        if (!(FLAGS & ZERO)) {
            OBJECT(AR0)->position = (struct vector){0};
            R0 = OBJECT(AR0)->kind = 9;
            object_show_world(c, AR0);
            if (LEAVE) return;
            AR6 = AR0;
            AR0 = lamp;
            OBJECT(AR0)->position = (struct vector){0, 0, -2.1f};
            OBJECT(AR6)->light = AR0;
            OBJECT(AR6)->flags |= 0x80000;
            F0 = OBJECT(AR6)->spin.y = 0.04909375f;
            process_sleep(384, 0x8C0635C0u, 1);
            return;
        }
        /* fall through */
    case 1: fade_out(c, 3, 0x8C0635C0u, 2); return;
    default: process_return(c); return;
    }
}

PORT(8c063800, 4000000) {
    spend(ROUTINE);
    if (step_now()) { process_return(c); return; }
    mode = 5;
    R0 = random_below(10) + 1;
    if (LEAVE) return;
    REGISTER(0x8C32E424u) = R0;
    screen(0x8C0952E0u);
    screen(0x8C063920u);
    next_screen(c, 0x8C13A7E0u, 0x8C063800u, 1);
}

PORT(8c063920, 4000000) {
    spend(ROUTINE);
    screen(0x8C0952E0u);
    GLOBAL(uint8_t, 0x8C33620Cu) = 1;
    for (unsigned side = 0; side < 2; ++side) {
        AR4 = 0xCD86C + side;
        R0 = side ? character_2 : character_1;
        R1 = side;
        screen(0x8C1328E0u);
    }
    GLOBAL(uint8_t, 0x8C33620Cu) = 0;
}

PORT(8c0639e0, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        mode = 7;
        REGISTER(0x8C31626Cu) = 1;
        R0 = REGISTER(0x8C316270u) = 0;
        next_screen(c, 0x8C063C60u, 0x8C0639E0u, 1);
        return;
    case 1: process_sleep(160, 0x8C0639E0u, 2); return;
    case 2:
        R0 = REGISTER(0x8C316218u) = 1;
        process_sleep(900, 0x8C0639E0u, 3);
        return;
    default: port_go_on(c, 0x8C063B20u); return;
    }
}

PORT(8c063b20, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R2 = 0;
        play_numbered(c);
        if (!LEAVE) process_sleep(1, 0x8C063B20u, 1);
        return;
    case 1:
        screen(0x8C08B3C0u);
        fade_out(c, 5, 0x8C063B20u, 2);
        return;
    default:
        screen(0x8C0649A0u);
        process_return(c);
        return;
    }
}

PORT(8c063c60, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: case 1:
        screen(0x8C093000u);
        port_call(c, 0x8C0EC4E0u);
        c->r[4] = character_1;
        c->r[5] = character_2;
        port_call(c, 0x8C060220u);
        screen(0x8C093000u);
        process_start(0x8C1585C0u, 0);
        process_start(0x8C158720u, 0);
        next_screen(c, 0x8C08BEC0u, 0x8C063C60u, 2);
        return;
    case 2:
        R0 = REGISTER(0x8C316218u) = 0;
        process_sleep(4, 0x8C063C60u, 3);
        return;
    default:
        screen(0x8C08B320u);
        R0 = 3;
        screen(0x8C06AAC0u);
        process_return(c);
    }
}

/* A second kind of demo waits for a finish. The three time limits also
 * let the tour go on when the computer cannot land the finishing hit. */
#define FINISH_DEMO 0x8C063E20u
PORT(8c063e20, 4000000) {
    spend(ROUTINE);
    unsigned step = step_now();
    switch (step) {
    case 0: next_screen(c, 0x8C063C60u, FINISH_DEMO, 1); return;
    case 1:
        mode = 6;
        REGISTER(0x8C31626Cu) = REGISTER(0x8C316270u) = 2;
        F0 = GLOBAL(float, 0x8C31624Cu) = GLOBAL(float, 0x8C316248u) = 0.01f;
        process_sleep(160, FINISH_DEMO, 2);
        return;
    case 2:
        R0 = REGISTER(0x8C316218u) = 1;
        R5 = 300;
        process_sleep(1, FINISH_DEMO, 3);
        return;
    case 3:
        if (!--R5) break;
        R0 = REGISTER(0x8C31622Cu);
        if (!R0) { spend(22); process_sleep(1, FINISH_DEMO, 3); return; }
        port_call(c, 0x8C08B2A0u);
        if (LEAVE) { spend(78); return; }
        R5 = 420;
        process_sleep(1, FINISH_DEMO, 4);
        return;
    case 4:
        R0 = REGISTER(0x8C31623Cu) = 0;
        if (!--R5) break;
        R0 = REGISTER(0x8C316240u);
        if (!R0) { spend(43); process_sleep(1, FINISH_DEMO, 4); return; }
        /* fall through */
    case 5:
        R5 = 240;
        process_sleep(1, FINISH_DEMO, 6);
        return;
    case 6:
        if (!--R5) break;
        R0 = REGISTER(0x8C3161F0u);
        if (!R0) { spend(24); process_sleep(1, FINISH_DEMO, 6); return; }
        next_screen(c, 0x8C063B20u, FINISH_DEMO, 7);
        return;
    case 7:
        AR1 = 0x15C983;
        screen(0x8C0689E0u);
        if (FLAGS & ZERO) { process_return(c); return; }
        F0 = OBJECT(AR0)->position.x = OBJECT(AR0)->position.y = 0;
        screen(0x8C0678A0u);
        R2 = 0;
        play_numbered(c);
        if (!LEAVE) process_sleep(1, FINISH_DEMO, 8);
        return;
    case 8: case 9:
        R2 = step == 8 ? 61 : 3090;
        play_numbered(c);
        if (!LEAVE) process_sleep(step == 8 ? 60 : 120, FINISH_DEMO, step + 1);
        return;
    default: process_return(c); return;
    }
    port_call(c, 0x8C063B20u);
}

/* Cycle through character movies. Interrupting one returns to the title. */
PORT(8c064240, 4000000) {
    spend(ROUTINE);
    if (step_now()) { process_return(c); return; }
    R0 = ++REGISTER(0x8C2F3028u);
    if ((int32_t)R0 > 21) R0 = REGISTER(0x8C2F3028u) = 0;
    c->r[4] = R0 + 3;
    c->r[5] = 1;
    port_call(c, 0x8C05E320u);
    if (c->r[0]) {
        process_kill_others();
        port_call(c, 0x8C093000u);
        port_call(c, 0x8C1586C0u);
    } else process_sleep(1, 0x8C064240u, 1);
}

PORT(8c0649a0, 4000000) {
    spend(ROUTINE);
    screen(0x8C093000u);
    port_call(c, 0x8C0601C0u);
    for (unsigned i = 0; i < 2; ++i) {
        AR0 = 0x15DBA1;
        screen(0x8C0EC600u);
    }
    screen(0x8C156240u);
    R0 = 0;
    screen(0x8C166AA0u);
    AR0 = REGISTER(0x8C309A54u);
    OBJECT(AR0)->angles = (struct vector){0};
    F0 = -7.5f;
    OBJECT(AR0)->position = (struct vector){0, 0, F0};
}

PORT(8c065540, 4000000) {
    spend(ROUTINE);
    struct process *self = SELF;
    if (!step_now()) {
        AR0 = self->stack;
        *EDIT(ref, AR0) = AR4;
        *EDIT(ref, AR0 + 1) = AR5;
        *EDIT(ref, AR0 + 2) = AR6;
        AR0 += 3;
        self->stack = AR0;
        screen(0x8C093120u);
        R2 = 300;
        play_numbered(c);
        if (!LEAVE) next_screen(c, 0x8C0A17E0u, 0x8C065540u, 1);
    } else {
        screen(0x8C0931C0u);
        AR0 = self->stack -= 3;
        AR6 = *VIEW(ref, AR0 + 2);
        AR5 = *VIEW(ref, AR0 + 1);
        AR4 = *VIEW(ref, AR0);
        process_return(c);
    }
}
PORT(8c065720, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        screen(0x8C093120u);
        process_sleep(REGISTER(0x8C2F3124u), 0x8C065720u, 1);
    } else {
        screen(0x8C0931C0u);
        process_return(c);
    }
}
PORT(8c065800, 24) {
    spend(ROUTINE);
    SELF->routine = c->r[4] & 0xFFFFFF;
    SELF->step = c->r[4] >> 24;
    LEAVE = 1;
}
PORT(8c065840, 4000000) {
    spend(ROUTINE);
    uint32_t back = c->r[4];
    SELF->routine = back & 0xFFFFFF;
    SELF->step = 0;
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = back;
    SELF->stack = ++AR0;
    port_call(c, c->r[5]);
    LEAVE = 1;
}

/* Best Kombatants and the three spinning initials share a heading. */
static void heading(kr_ctx *c, ref text) {
    screen(0x8C0DC0C0u);
    screen(0x8C094160u);
    AR1 = text;
    R0 = 10;
    R1 = 4;
    F3 = 0;
    F4 = -100;
    screen(0x8C0DA140u);
    port_call(c, 0x8C0941E0u);
}
static int rank_number(kr_ctx *c, float x) {
    R1 = 4;
    R2 = 10;
    F3 = x;
    R6 = 1;
    port_call(c, 0x8C092E80u);
    if (LEAVE || (FLAGS & ZERO)) return 0;
    OBJECT(AR0)->position.z = F5;
    return 1;
}
static int rank_text(kr_ctx *c, float x) {
    R0 = 10;
    R1 = 4;
    F3 = x;
    port_call(c, 0x8C0D9F40u);
    if (LEAVE || (FLAGS & ZERO)) return 0;
    OBJECT(AR0)->position.z = F5;
    return 1;
}

static void show_rankings(kr_ctx *c) {
    screen(0x8C093000u);
    mode = 9;
    process_start(0x8C158720u, 0);
    screen(0x8C0647E0u);
    heading(c, 0xBCBF5);
    if (LEAVE || (FLAGS & ZERO)) return;
    F5 = 1.5f;
    R0 = SELF->local[0] = 1;
    F4 = -125;
    AR2 = 0xC8852;
    for (;;) {
        R0 = SELF->local[0];
        if (!rank_number(c, -200)) return;
        /* The first six characters are a period, two spaces and the initials. */
        AR1 = 0xBCC0B;
        REGISTER(0x8C2F302Cu) = '.';
        ++AR1;
        R0 = ' ';
        for (RC = 1; (int32_t)RC >= 0; --RC) {
            if (!RC) spend(14);
            *EDIT(uint32_t, AR1) = R0;
            ++AR1;
        }
        for (RC = 2; (int32_t)RC >= 0; --RC) {
            if (RC != 2) spend(25);
            screen(0x8C10E760u);
            ++AR2;
            *EDIT(uint32_t, AR1) = R0;
            ++AR1;
        }
        R0 = *EDIT(uint32_t, AR1) = 0;
        AR0 = 0xBCC0B;
        AR1 = 0xBCC05;
        screen(0x8C092FA0u);
        if (!rank_text(c, -200)) return;
        screen(0x8C10E760u);
        ++AR2;
        if (!rank_number(c, -30)) return;
        AR1 = 0xBCBF9;
        if (!rank_text(c, 0)) return;
        F4 += 21;
        R0 = ++SELF->local[0];
        if (R0 > 15) break;
        spend(280);
    }
    process_sleep(260, 0x8C064320u, 1);
}
PORT(8c064320, 4000000) {
    spend(ROUTINE);
    unsigned step = step_now();
    if (step > 1) { process_return(c); return; }
    if (!step) show_rankings(c);
    if (!LEAVE) fade_out(c, 10, 0x8C064320u, 2);
}

#define INITIALS 0x8C064A80u
#define delay_word REGISTER(0x8C2F3124u)
static void wait_for_letters(kr_ctx *c, unsigned ticks, unsigned step) {
    delay_word = ticks;
    next_screen(c, 0x8C065720u, INITIALS, step);
}

static void start_initials(kr_ctx *c) {
    R0 = tours;
    REGISTER(0x8C2F3100u) = R0 & 1;
    if (R0 & 1) { process_return(c); return; }
    mode = 8;
    if (R0 <= 7) R0 = seen_intro = 0;
    screen(0x8C0DBC40u);
    process_start(0x8C158720u, 0);
    screen(0x8C0647E0u);
    R2 = 80;
    play_numbered(c);
    if (LEAVE) return;
    heading(c, 0xBCBFD);
    if (LEAVE) return;
    if (FLAGS & ZERO) { process_return(c); return; }
    F0 = OBJECT(AR0)->position.z = 1.1f;
    AR4 = 0xC888E;
    AR2 = 0xC8852;
    for (RC = 2; (int32_t)RC >= 0; --RC) {
        if (RC != 2) spend(27);
        screen(0x8C10E760u);
        *EDIT(uint32_t, AR4) = R0;
        ++AR4;
        ++AR2;
    }
    screen(0x8C10E760u);
    screen(0x8C0942A0u);
    R1 = 4;
    R2 = 10;
    F3 = -90;
    F4 = 100;
    R6 = 1;
    screen(0x8C092E80u);
    screen(0x8C094360u);
    if (!(FLAGS & ZERO)) {
        screen(0x8C094160u);
        AR1 = 0xBCBF9;
        R0 = 10;
        R1 = 4;
        F3 = -80;
        F4 = 100;
        screen(0x8C0D9F40u);
        screen(0x8C0941E0u);
    }
    if (random_chance(10)) {
        REGISTER(0x8C322238u) = 'M';
        REGISTER(0x8C32223Cu) = 'K';
        R0 = REGISTER(0x8C322240u) = '5';
    }
    if (LEAVE) return;
    screen(0x8C0DC3C0u);
    screen(0x8C0DB3A0u);
    AR4 = lamp;
    OBJECT(AR4)->position = (struct vector){-2, -2, -9};
    AR4 = REGISTER(0x8C309A54u);
    OBJECT(AR4)->position.y = -0.3f;
    F0 = OBJECT(AR4)->position.z = -11;
    AR5 = 0xBCBF2;
    AR6 = 0xC888E;
    AR4 = AR7 + 12;
    IR0 = 0;
    for (RC = 2; (int32_t)RC >= 0; --RC) {
        if (RC != 2) spend(168);
        R0 = *VIEW(uint32_t, AR5);
        ++AR5;
        /* 8C064A80 calls 8C067F00 directly on each initial. Going
         * through 8C0658E0 here would charge three extra calls. */
        find_kind(c);
        if (LEAVE) return;
        *EDIT(ref, AR4 + IR0) = AR0;
        ++IR0;
    }
    F6 = 0.07599999756f;
    F7 = 0.009f;
    IR0 = 0;
    for (RC = 2; (int32_t)RC >= 0; --RC) {
        if (RC != 2) spend(26);
        AR0 = *VIEW(ref, AR4 + IR0);
        F0 = OBJECT(AR0)->position.z = 8.25f;
        OBJECT(AR0)->spin.y = F6;
        ++IR0;
        F6 += F7;
        F7 = 0.005f;
    }
    wait_for_letters(c, 15, 1);
}

PORT(8c064a80, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: start_initials(c); return;
    case 1:
        play_sound(c, GLOBAL(int16_t, 0x8C31B660u));
        wait_for_letters(c, 90, 2);
        return;
    case 2:
        AR5 = 0xBCBEF;
        F6 = 0;
        F2 = -0.275f;
        AR0 = *VIEW(ref, AR4);
        OBJECT(AR0)->velocity.z = F2;
        IR0 = 0;
    wait_next:
        delay_word = *VIEW(uint32_t, AR5);
        ++AR5;
        next_screen(c, 0x8C065720u, INITIALS, 3);
        return;
    case 3:
        AR0 = *VIEW(ref, AR4 + IR0);
        OBJECT(AR0)->velocity.z = OBJECT(AR0)->angles.y = OBJECT(AR0)->spin.y = F6;
        IR1 = IR0 + 1;
        if ((int32_t)IR1 <= 2) {
            AR0 = *VIEW(ref, AR4 + IR1);
            OBJECT(AR0)->velocity.z = F2;
        }
        R0 = *VIEW(uint32_t, AR6 + IR0);
        stack_push(R2);
        screen(0x8C1660C0u);
        AR6 = R0;
        process_start(0x8C065420u, 0);
        screen(0x8C166160u);
        R2 = stack_pop();
        next_screen(c, 0x8C065540u, INITIALS, 4);
        return;
    case 4:
        ++IR0;
        if ((int32_t)IR0 <= 2) { spend(219); goto wait_next; }
        wait_for_letters(c, 80, 5);
        return;
    case 5:
        R2 = 24;
        play_numbered(c);
        if (LEAVE) return;
        R0 = tours;
        if (R0 > 3) {
            R0 = seen_intro = 1;
            process_sleep(180, INITIALS, 6);
            return;
        }
        /* fall through */
    case 6: fade_out(c, 4, INITIALS, 7); return;
    default: process_return(c); return;
    }
}
