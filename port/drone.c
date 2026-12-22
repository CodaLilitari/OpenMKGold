/* The fighter the computer plays; the arcade calls him a drone.
 *
 * He looks at what the opponent does. When that is something new he may answer it, and otherwise he goes on with what he
 * was about to do.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define skill_1 GLOBAL(float, 0x8C316248u)             /* 0: this one answers nothing */
#define skill_2 GLOBAL(float, 0x8C31624Cu)

/* ---- what he remembers: a set for each side ----------------------------------------------------------------- */

struct plan { uint32_t r[4]; ref ar4, ar5; uint32_t unused; };      /* the registers of what he was about to do */
enum { PLAN_1 = 0x000C78E7, PLAN_2 = 0x000C78EE, SEEN_1 = 0x000C78F5, SEEN_2 = 0x000C78F6 };

/* AR0 for his side, and AR1 for the second. */
static ref for_side(ref first, ref second) {
    AR1 = second;
    return AR0 = AR6 == fighter_1 ? first : second;
}

static void plan_keep(void) {
    *EDIT(struct plan, for_side(PLAN_1, PLAN_2)) = (struct plan){{R4, R5, R6, R7}, AR4, AR5,
                                                                 VIEW(struct plan, AR0)->unused};
}
static void plan_take_up(void) {
    spend(ROUTINE);
    const struct plan *plan = VIEW(struct plan, for_side(PLAN_1, PLAN_2));
    R4 = plan->r[0];
    R5 = plan->r[1];
    R6 = plan->r[2];
    R7 = plan->r[3];
    AR4 = plan->ar4;
    AR5 = plan->ar5;
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing;
}

/* What he saw the opponent do. */
static void note(uint32_t doing) {
    spend(ROUTINE);
    *EDIT(uint32_t, for_side(SEEN_1, SEEN_2)) = doing;
}
PORT(8c0a8ea0, 24) { (void)c; note(R0); }
PORT(8c0a8d20, 24) { (void)c; R0 = 0; note(0); }
PORT(8c0a8da0, 24) { (void)c; plan_take_up(); }

/* ---- what to do ------------------------------------------------------------------------------------------------ */

static void go_on(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = SELF->otherwise;
    port_go_on(c, AR0);
}
static void note_and_go_on(kr_ctx *c) {
    spend(ROUTINE);
    note(R0);
    go_on(c);
}
static void take_up_and_go_on(kr_ctx *c) {
    spend(ROUTINE);
    plan_take_up();
    note_and_go_on(c);
}
PORT(8c0a8c80, 24) { go_on(c); }
PORT(8c0a8c40, 72) { note_and_go_on(c); }
PORT(8c0a8c00, 120) { take_up_and_go_on(c); }

/* The top of the arcade's stack is the routine to go on with. */
PORT(8c0a89e0, 170) {
    spend(ROUTINE);
    F0 = AR6 == fighter_1 ? skill_1 : skill_2;
    if (F0 == 0.0f) {
        AR0 = stack_pop();
        port_go_on(c, AR0);
        return;
    }
    SELF->otherwise = stack_pop();
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing;
    if (!R0) {
        note_and_go_on(c);
        return;
    }
    R1 = *VIEW(uint32_t, for_side(SEEN_1, SEEN_2));
    if (R1 == R0) {
        go_on(c);
        return;
    }
    plan_keep();
    note(R0);
    R1 = R0 & 0xF000;
    if (R1 == 0x2000) port_go_on(c, 0x8C0A8F20u);
    else if (R1 == 0x1000) port_go_on(c, 0x8C0A90C0u);
    else if ((R1 = R0 & 0xF00)) port_go_on(c, 0x8C0A9040u);
    else take_up_and_go_on(c);
}

/* ---- how good he is ---------------------------------------------------------------------------------------------- */

/* Does he answer? Carry says so. The odds grow with each fight a player has won, and with the difficulty set. */
static void drone_answers(void) {
    spend(ROUTINE);
    int32_t step = GLOBAL(int32_t, 0x8C336B98u);
    int32_t odds = GLOBAL(int32_t, 0x8C3249D4u) * GLOBAL(int32_t, 0x8C336B9Cu) + GLOBAL(int32_t, 0x8C336B94u);
    if (GLOBAL(uint32_t, 0x8C3377C0u))
        odds += (AR7 == fighter_1_process ? GLOBAL(int32_t, 0x8C3377C4u) : GLOBAL(int32_t, 0x8C3377C8u)) * step;
    odds += GLOBAL(int32_t, 0x8C324734u) * step;
    odds += GLOBAL(int32_t, 0x8C316204u) * GLOBAL(int32_t, 0x8C336BA0u);
    random_chance((uint32_t)(odds > 975 ? 975 : odds));
}
PORT(8c0b2460, 72) { (void)c; drone_answers(); }

/* Does the computer, as the opponent, see through a player? */
PORT(8c09df40, 200) {
    (void)c;
    spend(ROUTINE);
    opponent_doing();
    if (R0 != 0x1003 && is_human(AR6) && !is_human(AR0 = SELF->opponent)) {
        F0 = AR6 == fighter_1 ? skill_2 : skill_1;
        if (F0 != 0.0f) {
            drone_answers();
            return;
        }
    }
    set_flag(CARRY, 0);
}
