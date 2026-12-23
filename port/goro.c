/* Goro, whom only the computer plays. He thinks for himself and has blows of his own.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drone.h"

/* ---- the ground shakes ---------------------------------------------------------------------------------------------- */

/* A weapon that lies there hops, a high time and a low one: AR4. For process_call: R3 is how fast it goes up. */
#define HOPS 0x8C0B3A60u
static void hop(kr_ctx *c) {
    enum { AT_REST = 11 };                         /* where the process keeps its height */
    spend(ROUTINE);
    if (!step_now()) {
        F0 = SELF->number[AT_REST] = OBJECT(AR4)->position.y;
        OBJECT(AR4)->velocity.y = F3;
    } else {
        F0 = OBJECT(AR4)->velocity.y + 0.015f;
        OBJECT(AR4)->velocity.y = F0;
        F0 = OBJECT(AR4)->position.y;
        F1 = SELF->number[AT_REST];
        if (!(F1 > F0)) {
            F0 = 0.0f;
            OBJECT(AR4)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
            F0 = OBJECT(AR4)->position.y = SELF->number[AT_REST];
            process_return(c);
            return;
        }
        spend(54);
    }
    process_sleep(1, HOPS, 1);
}
PORT(8c0b3a60, 1000) { hop(c); }
#define HOPS_TWICE 0x8C0B38E0u
PORT(8c0b38e0, 1100) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        F0 = -(random_float(0.05f) + 0.15f);
        F3 = F0;
        process_call(c, hop, HOPS_TWICE, 1);
        break;
    case 1:
        F3 = -0.08f;
        process_call(c, hop, HOPS_TWICE, 2);
        break;
    default:
        process_end();
    }
}

/* All that lie still, from AR0 on. */
static void hop_if_still(void) {
    enum { LYING = 220 };                          /* its kind */
    spend(ROUTINE);
    const struct object *o = VIEW(struct object, AR0);
    R1 = o->kind;
    if (R1 != LYING) return;
    F0 = o->velocity.x;
    if (F0 != 0.0f) return;
    F0 = o->velocity.y;
    if (F0 != 0.0f) return;
    F0 = o->velocity.z;
    if (F0 != 0.0f) return;
    ref weapon = AR0;
    AR4 = AR0;
    R2 = 50;
    AR2 = HOPS_TWICE;
    spend(ROUTINE);
    process_create(AR2);
    AR0 = weapon;
}
static void hop_from_next(void) {
    for (;;) {
        spend(ROUTINE);
        AR0 = VIEW(struct object, AR0)->shown.previous;
        set_flag(ZERO, !AR0);
        if (!AR0) return;
        hop_if_still();
    }
}
PORT(8c0b37a0, 200000) { (void)c; hop_from_next(); }
PORT(8c0b3800, 200000) { (void)c; hop_if_still(); hop_from_next(); }
void weapons_hop(void) {
    spend(ROUTINE);
    AR0 = GLOBAL(ref, 0x8C309A7Cu);
    hop_if_still();
    hop_from_next();
}
PORT(8c0b3760, 200000) { (void)c; weapons_hop(); }

/* ---- he thinks ---------------------------------------------------------------------------------------------------------- */

static void goro_thinks(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        AR1 = 0x000CD867;                          /* first_human, second_human */
        AR2 = 0x000CD868;
        if (AR6 != fighter_1) AR1 = 0x000CD868;
        R0 = *VIEW(uint32_t, AR1);
        if (R0) {
            port_hold(c, fighter_free);
            if (!LEAVE) stand_anew(c);
            return;
        }
        R0 = GLOBAL(uint32_t, 0x8C3161ECu);
        if ((int32_t)R0 <= 120) {
            sway();
            process_sleep(5, GORO_THINKS, 1);
            return;
        }
    }
    if (round_is_over(c)) return;
    process_forget_callers();
    face_opponent();
    float far = F0 = apart;
    if (1.0f > far) {
        spend(ROUTINE);
        one_of(c, 0x8C31E174u);
    } else if (2.0f > far) {
        spend(ROUTINE);
        one_of(c, 0x8C31E18Cu);
    } else if (3.0f > far) {
        spend(ROUTINE);
        one_of(c, 0x8C31E1A8u);
    } else {
        one_of(c, 0x8C31E158u);
    }
}
PORT(8c0b3de0, 410000) { goro_thinks(c); }
PORT(8c0b3fc0, 210000) { spend(ROUTINE); one_of(c, 0x8C31E174u); }
PORT(8c0b3fe0, 210000) { spend(ROUTINE); one_of(c, 0x8C31E18Cu); }
PORT(8c0b4000, 210000) { spend(ROUTINE); one_of(c, 0x8C31E1A8u); }
static void turn_and_think(kr_ctx *c) { spend(ROUTINE); stack_push(GORO_THINKS); go_through(c, 5); }
PORT(8c0b3da0, 210000) { turn_and_think(c); }

/* He stands and looks, like the others (for process_call), but turns round and thinks again when he has to. */
#define GORO_LOOKS 0x8C0B55E0u
static void goro_looks(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, GORO_LOOKS, 1);
        return;
    }
    if (round_is_over(c)) return;
    stack_push(0x8C0B5680u);
    look_and_go_on(c);
}
PORT(8c0b55e0, 210000) { goro_looks(c); }
static void turn_instead(kr_ctx *c) {              /* and does not come back to where he was */
    spend(ROUTINE);
    AR0 = SELF->stack - 1;
    R0 = *VIEW(uint32_t, AR0);
    SELF->stack = AR0;
    turn_and_think(c);
}
PORT(8c0b5500, 210000) { turn_instead(c); }
PORT(8c0b5680, 210000) {
    spend(ROUTINE);
    uint32_t r5 = R5;
    int looks = looks_at_opponent();
    R5 = r5;
    if (!looks) turn_instead(c);
    else if (--R5) goro_looks(c);
    else process_return(c);
}
static void goro_waits(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r5 = R5;
    face_opponent();
    fighter_stop(AR6);
    sway();
    R5 = r5;
    goro_looks(c);
}
PORT(8c0b5560, 210000) { goro_waits(c); }

PORT(8c0b42a0, 410000) {
    spend(ROUTINE);
    if (step_now()) {
        goro_thinks(c);
        return;
    }
    spend(ROUTINE);
    R0 = random_below(60) + 1 + 60;
    R5 = R0;
    process_call(c, goro_waits, 0x8C0B42A0u, 1);
}
PORT(8c0b4020, 410000) {
    spend(ROUTINE);
    if (step_now()) {
        goro_thinks(c);
        return;
    }
    face_opponent();
    walk_up(c, 0x8C0B4020u, 1, 1.2f, 120);
}
#define BACK_AND_WAIT 0x8C0B4120u
PORT(8c0b4120, 410000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        face_opponent();
        go_back(c, BACK_AND_WAIT, 1, 3.0f, 120);
        break;
    case 1:
        R5 = 60;
        process_call(c, goro_waits, BACK_AND_WAIT, 2);
        break;
    default:
        goro_thinks(c);
    }
}

/* ---- his blows ---------------------------------------------------------------------------------------------------------------- */

/* R4 pictures that can hit, with blow R5 of the fourth list. Once it has landed the rest is only played (for process_call). */
#define GORO_HAS_HIT 0x8C0B5440u
static void has_hit(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        uint32_t r4 = R4;
        frame_play(c);
        if (LEAVE) return;
        R4 = r4 - 1;
        if (!R4) {
            process_return(c);
            return;
        }
        spend(36);
    }
    process_sleep(1, GORO_HAS_HIT, 1);
}
PORT(8c0b5440, 100000) { has_hit(c); }
#define GORO_MAY_HIT 0x8C0B5320u
static void may_hit(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (!--R4) {
            process_return(c);
            return;
        }
        spend(79);
    }
    frame_play(c);
    if (LEAVE) return;
    uint32_t r4 = R4, r5 = R5;
    R0 = R5;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    R5 = r5;
    R4 = r4;
    if (FLAGS & CARRY) has_hit(c);
    else process_sleep(1, GORO_MAY_HIT, 1);
}
PORT(8c0b5320, 300000) { may_hit(c); }

/* He shouts, and a script has the rest. */
static void with_voice(kr_ctx *c, uint32_t script) {
    spend(ROUTINE);
    R2 = 1530;
    play_numbered(c);
    fighter_ready();
    do_script(c, script);
}
static void ready_script(kr_ctx *c, uint32_t script) { spend(ROUTINE); fighter_ready(); do_script(c, script); }
static void goro_punch(kr_ctx *c) { with_voice(c, 0x8C31E258u); }
static void goro_low_punch(kr_ctx *c) { with_voice(c, 0x8C31E268u); }
static void goro_sweep(kr_ctx *c) { ready_script(c, 0x8C31E23Cu); }
PORT(8c0b4580, 110000) { goro_punch(c); }
PORT(8c0b4840, 110000) { goro_low_punch(c); }
PORT(8c0b43e0, 110000) { goro_sweep(c); }
PORT(8c0b43a0, 110000) { ready_script(c, 0x8C31E1D0u); }
PORT(8c0b4a00, 110000) { ready_script(c, 0x8C31E278u); }
PORT(8c0b4b00, 110000) {                           /* 0x409: he leaps up, out of sight */
    spend(ROUTINE);
    R2 = 1615;
    play_numbered(c);
    doing(1033);
    fighter_ready();
    do_script(c, 0x8C31E2B0u);
}
PORT(8c0b4ac0, 110000) { spend(ROUTINE); R4 = 0x2001A; do_move(c); }

/* What those scripts go on in: a few pictures that can hit, back again, and the next thought. */
static void hit_and_back(kr_ctx *c, uint32_t routine, uint32_t pictures, uint32_t blow, uint32_t first) {
    uint32_t step = step_now();
    if (step == first) {
        R4 = pictures;
        R5 = blow;
        process_call(c, may_hit, routine, first + 1);
    } else if (step == first + 1) {
        process_call(c, play_from_next, routine, first + 2);
    } else {
        goro_thinks(c);
    }
}
PORT(8c0b4420, 410000) { spend(ROUTINE); hit_and_back(c, 0x8C0B4420u, 10, 31, 0); }
PORT(8c0b45e0, 410000) { spend(ROUTINE); hit_and_back(c, 0x8C0B45E0u, 3, 32, 0); }
PORT(8c0b48a0, 410000) { spend(ROUTINE); hit_and_back(c, 0x8C0B48A0u, 8, 33, 0); }
#define GORO_UPPERCUT 0x8C0B4F00u
PORT(8c0b4f00, 410000) {
    spend(ROUTINE);
    if (SELF->step) {
        hit_and_back(c, GORO_UPPERCUT, 5, 35, 1);
        return;
    }
    R2 = 1530;
    play_numbered(c);
    fighter_ready();
    if (LEAVE) return;
    animation_waits(0x0014D324);
    R5 = 9;
    process_call(c, play_frames, GORO_UPPERCUT, 1);
}

static void run_and_low_punch(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        goro_low_punch(c);
        return;
    }
    face_opponent();
    walk_up(c, 0x8C0B4740u, 1, 1.5f, 120);
}
PORT(8c0b4740, 210000) { run_and_low_punch(c); }
PORT(8c0b3c40, 210000) {
    spend(ROUTINE);
    if (step_now()) {
        goro_sweep(c);
        return;
    }
    process_forget_callers();
    run_up(c, 0x8C0B3C40u, 1, 2.0f, 60);
}
PORT(8c0b3d40, 210000) {
    spend(ROUTINE);
    opponent_in_air();
    if (FLAGS & CARRY) goro_low_punch(c);
    else port_go_on(c, 0x8C09CA40u);
}
PORT(8c0b4a40, 410000) {                           /* after a leap at the opponent */
    spend(ROUTINE);
    F0 = apart;
    if (F0 > 1.5f) goro_thinks(c);
    else if (random_chance(500)) throw_or_punch(c);
    else goro_punch(c);
}

/* A stamp on the ground: whoever stands on it falls. */
PORT(8c0b5120, 210000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C31E340u);
        return;
    }
    R2 = 1540;
    play_numbered(c);
    fighter_ready();
    if (LEAVE) return;
    F6 = 0.2f;
    R4 = 0;
    AR4 = 0x0014D32A;
    process_call(c, blend_to, 0x8C0B5120u, 1);
}
static void after_stamp(kr_ctx *c) { spend(ROUTINE); weapons_hop(); do_script(c, 0x8C31E350u); }
PORT(8c0b52e0, 200000) { after_stamp(c); }
PORT(8c0b5260, 300000) {
    spend(ROUTINE);
    opponent_in_air();
    if (!(FLAGS & CARRY)) {
        F0 = 0.24f;
        take_health(c);
        if (LEAVE) return;
        R0 = 136;
        opponent_reacts(c);
        if (LEAVE) return;
    }
    after_stamp(c);
}

/* He goes straight up, and comes down where the opponent stood. */
#define COMES_DOWN 0x8C0B4B80u
static void missed_him(kr_ctx *c) { spend(ROUTINE); weapons_hop(); do_script(c, 0x8C31E32Cu); }
PORT(8c0b4ec0, 200000) { missed_him(c); }
PORT(8c0b4b80, 400000) {
    enum { TARGET_X = 11, TARGET_Z = 12 };
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        AR0 = SELF->opponent;
        const struct vector *his = &VIEW(struct object, AR0)->position;
        F0 = his->x;
        F1 = his->z;
        SELF->number[TARGET_X] = F0;
        SELF->number[TARGET_Z] = F1;
        F0 = OBJECT(AR6)->velocity.y = -0.22f;
        process_sleep(1, COMES_DOWN, 1);
        return;
    }
    if (step == 1) {
        frame_run(c);
        if (LEAVE) return;
        F0 = OBJECT(AR6)->position.y;
        if (F0 > -3.8f) {
            spend(40);
            process_sleep(1, COMES_DOWN, 1);
            return;
        }
        AR0 = fighter_1_process;
        if (AR6 != fighter_1) AR0 = fighter_2_process;
        const struct process *mine = VIEW(struct process, AR0);
        F0 = mine->number[TARGET_X];
        F1 = mine->number[TARGET_Z];
        struct object *me = OBJECT(AR6);
        me->position.x = F0;
        me->position.z = F1;
        me->velocity.y = 0.1f;
        me->position.y = -4.0f;
        F0 = me->fall = 0.04f;
    } else {
        F0 = OBJECT(AR6)->fall;
        if (F0 == 0.0f) {                          /* he is down */
            missed_him(c);
            return;
        }
        R0 = 34;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            weapons_hop();
            F0 = 0.3f;
            take_health(c);
            if (!LEAVE) do_script(c, 0x8C31E2C4u);
            return;
        }
        spend(58);
    }
    process_sleep(1, COMES_DOWN, 2);
}
PORT(8c0b4e00, 210000) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
        return;
    }
    R5 = 80;
    process_call(c, goro_waits, 0x8C0B4E00u, 1);
}

/* ---- his answers --------------------------------------------------------------------------------------------------------------------- */

PORT(8c0b3c20, 210000) { spend(ROUTINE); one_of(c, 0x8C31E144u); }
static void from_far(kr_ctx *c) { spend(ROUTINE); one_of(c, 0x8C31E35Cu); }
PORT(8c0b58a0, 210000) { from_far(c); }
static void block_or_from_far(kr_ctx *c) {
    spend(ROUTINE);
    F0 = apart;
    if (2.0f > F0) block_it(c);
    else from_far(c);
}
PORT(8c0b5720, 210000) { block_or_from_far(c); }
PORT(8c0b5860, 210000) { block_or_from_far(c); }
PORT(8c0b5760, 410000) {
    spend(ROUTINE);
    if (!step_now()) {
        port_hold(c, may_miss_it);
        if (!LEAVE) process_sleep(1, 0x8C0B5760u, 1);
        return;
    }
    opponent_moves();
    if (!(FLAGS & CARRY)) {
        block_or_from_far(c);
        return;
    }
    F0 = apart;
    if (F0 > 4.0f) from_far(c);
    else block_it(c);
}
PORT(8c0b58c0, 410000) {
    spend(ROUTINE);
    port_hold(c, may_miss_it);
    if (!LEAVE) one_of(c, 0x8C31E36Cu);
}
PORT(8c0b5900, 410000) {
    spend(ROUTINE);
    port_hold(c, may_miss_it);
    if (LEAVE) return;
    F0 = apart;
    if (F0 > 3.0f) take_up_and_go_on(c);
    else block_it(c);
}
PORT(8c0b5960, 210000) {
    spend(ROUTINE);
    F0 = apart;
    if (1.5f > F0) throw_or_punch(c);
    else block_it(c);
}
