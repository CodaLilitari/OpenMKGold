/* What is done to a fighter, and how he gets over it.
 *
 * A blow names reactions by number (blows.c): one for a man who stands, one for a man in the air and one for a man who
 * blocks. There are 216, and the numbers stand behind the routines here. Most let go of the weapon, push the attacker
 * away if it happens at the edge of the arena, and begin a script (moves.c). That goes on in a routine which makes him
 * get up again, or lie there if it was the last blow.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- what most of them begin with ------------------------------------------------------------------------------------ */

/* He lets go of his weapon, unless a kode says that he keeps it. */
static void drop_weapon(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->weapon;
    if (!R0) return;
    AR0 = R0;
    R0 = *VIEW(uint32_t, AR0);
    if (R0 != 220) {
        R0 = kodes;
        if (R0 & 1024) return;
    }
    port_call(c, 0x8C13C5C0u);                     /* it is an object of its own now */
    if (LEAVE) return;
    AR4 = AR0;
    process_start(0x8C13D980u, 96);
}
PORT(8c13d8e0, 20000) { drop_weapon(c); }

/* Who hits somebody at the edge of the arena is pushed back himself. */
static void pushed_back(kr_ctx *c) { spend(ROUTINE); R0 = 2; opponent_suffers(c); }
static void edge_pushes_back(kr_ctx *c) {
    spend(ROUTINE);
    F0 = from_centre_1;
    AR0 = fighter_1;
    if (AR6 != AR0) F0 = from_centre_2;
    F1 = edge - 10.0f;
    if (F1 > F0) return;
    opponent_in_air();
    if (FLAGS & CARRY) return;
    R1 = OBJECT(AR6)->state;
    if (R1 & 16) return;
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->character;
    if (R0 == REPTILE) {
        AR0 = SELF->opponent;
        R0 = OBJECT(AR0)->flags;
        if (R0 & HIDDEN) {                         /* and stays unseen */
            pushed_back(c);
            if (LEAVE) return;
            AR0 = SELF->opponent;
            R0 = OBJECT(AR0)->flags |= HIDDEN;
            return;
        }
    }
    R0 = 2;
    opponent_suffers(c);
}
static void edge_pushes_back_from(kr_ctx *c, uint32_t blows) {     /* once he has taken so many in a row */
    spend(ROUTINE);
    R0 = blows;
    R1 = SELF->blows;
    if ((int32_t)R1 >= (int32_t)R0) edge_pushes_back(c);
}
PORT(8c12a6a0, 62000) { pushed_back(c); }
PORT(8c12a540, 63000) { edge_pushes_back(c); }
PORT(8c12a4e0, 63000) { edge_pushes_back_from(c, R0); }

/* The blows that follow take only this part of what they would. */
static void hurts_less(float part) {
    spend(ROUTINE);
    F0 = part;
    AR1 = REF(0x8C316210u);
    AR0 = AR6 == fighter_1 ? REF(0x8C31620Cu) : AR1;
    *EDIT(uint32_t, AR0) = R0;
}
PORT(8c121280, 24) { (void)c; hurts_less(F0); }

static void opponent_out_of_breath(void) {
    spend(ROUTINE);
    AR2 = AR6;
    AR6 = SELF->opponent;
    F0 = 1.0f;
    R1 = 60;
    empty_run_meter();
    AR6 = AR2;
}
PORT(8c12a6c0, 100) { (void)c; opponent_out_of_breath(); }

static void one_blow_less(void) {
    spend(ROUTINE);
    int32_t left = (int32_t)SELF->blows - 1;
    SELF->blows = R0 = left < 0 ? 0 : (uint32_t)left;
}
static void one_blow_more(void) { spend(ROUTINE); R0 = ++SELF->blows; }
PORT(8c122de0, 24) { (void)c; one_blow_less(); }
PORT(8c122e40, 24) { (void)c; one_blow_more(); }

static void was_ducked(void) {                     /* when he was hit */
    spend(ROUTINE);
    R0 = SELF->spare[WAS_DOING];
    set_flag(CARRY, R0 == 0x2001 || R0 == 0x2002);
}
PORT(8c1210e0, 24) { (void)c; was_ducked(); }
static void does_one_of_these(void) { spend(ROUTINE); one_of_these(R0 = SELF->doing); }
PORT(8c136700, 48) { (void)c; does_one_of_these(); }

static void slides(void) { spend(ROUTINE); set_hook(SLIDE); }
static void script(kr_ctx *c, uint32_t address) { spend(ROUTINE); do_script(c, address); }
static void drops(kr_ctx *c, uint32_t address) {
    spend(ROUTINE);
    drop_weapon(c);
    if (!LEAVE) do_script(c, address);
}
static void pushes(kr_ctx *c, uint32_t address) {
    spend(ROUTINE);
    edge_pushes_back(c);
    if (!LEAVE) do_script(c, address);
}
static int pushes_and_drops(kr_ctx *c) {           /* two calls; and may it go on? */
    edge_pushes_back(c);
    if (!LEAVE) drop_weapon(c);
    return !LEAVE;
}
static void pushes_drops(kr_ctx *c, uint32_t address) {
    spend(ROUTINE);
    if (pushes_and_drops(c)) do_script(c, address);
}
static void hurts_less_from_now(kr_ctx *c, float part, uint32_t address) {
    spend(ROUTINE);
    hurts_less(part);
    if (pushes_and_drops(c)) do_script(c, address);
}
static void opponent_ahead(kr_ctx *c, float ahead, float up) {     /* he is put there */
    spend(ROUTINE);
    F0 = ahead;
    F1 = up;
    opponent_calls(c, 0x8C138780u);
}

/* ---- on the ground --------------------------------------------------------------------------------------------------------- */

/* Has he lost, so that he stays there? Carry. Not while a finishing move goes on. */
static void has_been_hit(void) {
    spend(ROUTINE);
    if (R0 != 1) {
        R0 = struck;
        if (!R0) {
            set_flag(CARRY, 0);
            return;
        }
    }
    set_flag(CARRY, 1);
}
PORT(8c12a4a0, 24) { (void)c; has_been_hit(); }
static void has_lost(void) {
    spend(ROUTINE);
    R0 = game_phase;
    if (R0 == 2 || !(R0 = round_winner)) {
        set_flag(CARRY, 0);
        return;
    }
    find_winner();
    if (AR6 != AR2) {
        has_been_hit();
        return;
    }
    process_find_id(0x1000);
    if (AR0) {
        AR1 = VIEW(struct process, AR0)->routine;
        AR2 = 0x8C08B100u;
        if (AR1 == AR2) {
            set_flag(CARRY, 0);
            return;
        }
    }
    set_flag(CARRY, 1);
}
PORT(8c12a3a0, 2600) { (void)c; has_lost(); }
static void stays_if_lost(void) { spend(ROUTINE); has_lost(); if (FLAGS & CARRY) wait_forever(); }
PORT(8c12a360, 2700) { (void)c; stays_if_lost(); }

/* He gets up, or into the crouch if the player holds down. A list says how: speed and animation for the one, then for
 * the other. */
static void ducks_up(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        fighter_free(c);
        if (LEAVE) return;
        fighter_stop(AR6);
        ducked_at_once(c);
        return;
    }
    F0 = VIEW(float, AR4)[2];
    go_towards(F0);
    AR1 = VIEW(ref, AR4)[3];
    OBJECT(AR6)->animation = AR1;
    process_call(c, play_from_first, 0x8C13A480u, 1);
}
PORT(8c13a480, 100000) { ducks_up(c); }
#define GETS_UP 0x8C13A3C0u
static void goes_up(kr_ctx *c);
static void one_up(kr_ctx *c) {                    /* picture R0; the stick, or the computer, may do something else */
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)R0;
    frame_show(c);
    if (LEAVE) return;
    if (is_human(AR6)) {
        by_stick(c, 0x8C32E02Cu);
        if (!LEAVE) goes_up(c);
    } else {
        stack_push(GETS_UP);
        look_and_go_on(c);
    }
}
PORT(8c13a300, 110000) { one_up(c); }
static void goes_up(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, GETS_UP, 1);
        return;
    }
    AR0 = OBJECT(AR6)->animation;
    R0 = (uint32_t)OBJECT(AR6)->frame + 1;
    if ((int32_t)R0 < (int32_t)VIEW(uint32_t, AR0)[1]) {
        one_up(c);
        return;
    }
    fighter_free(c);
    if (LEAVE) return;
    fighter_stop(AR6);
    next_move(c);
}
PORT(8c13a3c0, 120000) { goes_up(c); }
static void gets_up(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    fighter_stand(AR6);
    AR4 = HALVED(list);
    stays_if_lost();
    if (LEAVE) return;
    if (is_human(AR6)) {
        test_down_held();
        if (FLAGS & CARRY) {
            ducks_up(c);
            return;
        }
    }
    doing(0x200E);
    F0 = *VIEW(float, AR4);
    go_towards(F0);
    AR1 = VIEW(ref, AR4)[1];
    OBJECT(AR6)->animation = AR1;
    R0 = 0;
    one_up(c);
}
PORT(8c13a1e0, 120000) { gets_up(c, c->r[4]); }

static void up_1(kr_ctx *c) { spend(ROUTINE); gets_up(c, 0x8C32AC54u); }
static void up_2(kr_ctx *c) { spend(ROUTINE); AR1 = 0x0014D16Bu; R0 = 0; gets_up(c, 0x8C32AC64u); }
static void up_3(kr_ctx *c) { spend(ROUTINE); gets_up(c, 0x8C32AC74u); }
static void turned_up_2(kr_ctx *c) { spend(ROUTINE); turn_over(); up_2(c); }
static void turned_up_3(kr_ctx *c) { spend(ROUTINE); turn_over(); AR1 = 0x0014CFD0u; R0 = 0; up_3(c); }
PORT(8c12a040, 120000) { up_1(c); }
PORT(8c12a0a0, 120000) { up_2(c); }
PORT(8c12a140, 120000) { up_3(c); }
PORT(8c12a060, 120000) { turned_up_2(c); }
PORT(8c12a0e0, 120000) { turned_up_3(c); }
PORT(8c125940, 120000) { turned_up_2(c); }
PORT(8c1259e0, 120000) { turned_up_2(c); }
PORT(8c125a60, 120000) { spend(ROUTINE); turn_over(); up_3(c); }
PORT(8c125ae0, 120000) { spend(ROUTINE); turn_over(); turned_up_3(c); }
PORT(8c1209c0, 120000) { spend(ROUTINE); forget_seen(); up_2(c); }

/* The same for one who may have lost: he rolls over, and lies there. */
#define LIES 0x8C12A1E0u
static void lies(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        wait_forever();
        return;
    }
    fighter_stop(AR6);
    animation_waits(0x0014CF1F);
    R0 = 20;
    OBJECT(AR6)->frame = 20;
    process_call(c, play_from_here, LIES, 1);
}
PORT(8c12a1e0, 9600) { lies(c); }
static void lies_or_up(kr_ctx *c) {
    spend(ROUTINE);
    has_lost();
    if (FLAGS & CARRY) lies(c);
    else gets_up(c, 0x8C32AC84u);
}
PORT(8c12a160, 130000) { lies_or_up(c); }
static void falls_or_up(kr_ctx *c) {
    spend(ROUTINE);
    has_lost();
    if (!(FLAGS & CARRY)) up_1(c);
    else do_script(c, 0x8C32AC40u);
}
PORT(8c129fc0, 130000) { falls_or_up(c); }

static void picture_and(kr_ctx *c, uint32_t routine) {     /* the rest of the animation, in which the computer may act */
    R1 = (uint32_t)OBJECT(AR6)->frame;
    process_call(c, play_or_think, routine, 1);
}
static void rest_and_up(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) up_2(c);
    else picture_and(c, routine);
}
static void rest_and_over(kr_ctx *c, uint32_t routine) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else picture_and(c, routine);
}
PORT(8c120de0, 120000) { rest_and_up(c, 0x8C120DE0u); }
PORT(8c121be0, 120000) { rest_and_up(c, 0x8C121BE0u); }
PORT(8c122580, 100000) { rest_and_over(c, 0x8C122580u); }
PORT(8c129f00, 100000) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_or_think, 0x8C129F00u, 1);
}

/* ---- who is hit ---------------------------------------------------------------------------------------------------------- */

/* Before any of them: whatever he was doing is over. */
static void undo_freeze(kr_ctx *c);
static void forgets_all(kr_ctx *c) {
    spend(2 * ROUTINE);
    OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
    AR0 = SELF->weapon;
    if (AR0) {
        R0 = *VIEW(uint32_t, AR0);
        if (R0 == 220) {
            drop_weapon(c);
            if (LEAVE) return;
        }
    }
    no_moves();
    state_clear(0x20);
    state_clear(0x40);
    state_clear(0x80);
    state_clear(1);
    state_clear(8);
    state_set(4);
    if (LEAVE) return;
    if (!GLOBAL(uint32_t, 0x8C3375ACu)) face_opponent();       /* unless the blow says that he need not */
    GLOBAL(uint32_t, 0x8C3375ACu) = 0;
    undo_freeze(c);
    if (LEAVE) return;
    R0 = SELF->character;
    switch (R0) {                                  /* what some of them have about them */
    case SCORPION:
        port_call(c, 0x8C11EE00u);
        if (LEAVE) return;
        break;
    case BARAKA:
        port_call(c, 0x8C14F6C0u);
        if (LEAVE) return;
        break;
    case CYRAX:
    case SEKTOR:
        port_call(c, 0x8C14B100u);
        break;
    case KUNG_LAO:
        port_call(c, 0x8C14B2A0u);
        port_call(c, 0x8C14C080u);
        break;
    case KITANA:
    case MILEENA:
        port_call(c, 0x8C14C080u);
        break;
    }
    struct process *self = SELF;
    self->spare[WAS_DOING] = self->doing;
    self->spare[3] = self->doing = self->on_landing = 0;
    struct object *me = OBJECT(AR6);
    me->hook = 0;
    F0 = 0.0f;
    me->spin.x = me->spin.z = me->angles.x = me->angles.z = 0.0f;
    settle_height();
    if (LEAVE) return;
    R0 = AR6 == fighter_1 ? character_1 : character_2;
    if (R0 == REPTILE) {
        port_call(c, 0x8C070DC0u);
        if (LEAVE) return;
    }
    R0 = kodes;
    if (R0 & 0x2000) return;
    F0 = SELF->damage;
    if (!(F0 > 0.4f)) return;
    port_call(c, 0x8C094BA0u);                     /* a row of blows that took much off */
    if (LEAVE) return;
    R0 = SELF->blows;
    if ((int32_t)R0 > 2) {
        port_call(c, 0x8C1361A0u);
        if (LEAVE) return;
    }
    SELF->damage = 0.0f;
    SELF->blows = R0 = 0;
    process_start(0x8C11EDC0u, 49);
    AR1 = SELF->opponent_process;
    EDIT(struct process, AR0)->opponent_process = AR1;
    AR1 = SELF->opponent;
    EDIT(struct process, AR0)->opponent = AR1;
}
static void is_hit(kr_ctx *c) {
    uint32_t kept = c->fr[12];                     /* the matrix code spoils it, and this can come to that */
    forgets_all(c);
    c->fr[12] = kept;
}
PORT(8c11ea00, 90000) { is_hit(c); }
PORT(8c11edc0, 62000) { spend(ROUTINE); R0 = 46; opponent_reacts(c); if (!LEAVE) process_end(); }

/* Frozen: he shows himself in other colours, shivers and comes to again. A second time it is the other one who freezes. */
enum { FROZEN = 0x1003 };
static void undo_freeze(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->doing;
    if (R0 != FROZEN) return;
    port_call(c, 0x8C133DA0u);
    if (LEAVE) return;
    port_call(c, 0x8C06F0E0u);
    if (LEAVE) return;
    play_from_list(c, SOUNDS_2, R0 = 59);
}
PORT(8c126960, 50000) { undo_freeze(c); }
#define SHIVER 0x8C126AC0u
static void shiver(kr_ctx *c) {                    /* there and back; then on in the routine on the arcade's stack */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step >= 2) {
        port_go_on(c, AR4);
        return;
    }
    if (step == 0) AR4 = stack_pop();
    else F6 = -F6;
    F0 = F6;
    R1 = R0;
    shift_towards();
    process_sleep(3, SHIVER, step + 1);
}
PORT(8c126ac0, 400) { shiver(c); }
static void shivers(kr_ctx *c, uint32_t then) {
    spend(ROUTINE);
    F6 = 0.05f;
    stack_push(then);
    shiver(c);
}
PORT(8c1266c0, 400) { shivers(c, 0x8C126700u); }
PORT(8c1267a0, 400) { shivers(c, 0x8C1267E0u); }
PORT(8c126700, 500) {
    spend(ROUTINE);
    if (step_now()) {
        R5 = 3;
        shivers(c, 0x8C1267E0u);
    } else if (--R5) {
        shivers(c, 0x8C126700u);
    } else {
        process_sleep(88, 0x8C126700u, 1);
    }
}
PORT(8c1267e0, 26000) {
    spend(ROUTINE);
    if (--R5) {
        shivers(c, 0x8C1267E0u);
        return;
    }
    port_call(c, 0x8C133DA0u);
    if (LEAVE) return;
    if (R4 == 1) {
        script(c, 0x8C32A7E8u);
        return;
    }
    fighter_stand(AR6);
    move_over(c);
}
PORT(8c1269e0, 100) { script(c, 0x8C32A7E8u); }
static void hops_off(kr_ctx *c) { spend(ROUTINE); F0 = 0.008f; F1 = -0.02f; hop_back(c); }
PORT(8c126920, 62000) { hops_off(c); }
static void freezes_him(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = 67;
        opponent_reacts(c);
        if (!LEAVE) process_sleep(1, 0x8C126860u, 1);
        return;
    }
    he_in_air();
    if (FLAGS & CARRY) hops_off(c);
    else next_move(c);
}
PORT(8c126860, 300000) { freezes_him(c); }
static void freezes(kr_ctx *c) {
    spend(ROUTINE);
    F0 = 0.5f;
    R1 = SELF->blows;
    if ((int32_t)R1 > 0) F0 = 0.3f;
    hurts_less(F0);
    R0 = SELF->spare[WAS_DOING];
    if (R0 == FROZEN) {
        freezes_him(c);
        return;
    }
    doing(FROZEN);
    state_set(8);
    play_from_list(c, SOUNDS_2, R0 = 1);
    if (LEAVE) return;
    port_call(c, 0x8C133C80u);
    R4 = LEAVE;
    he_in_air();
    if (FLAGS & CARRY) R4 = 1;
    R5 = 6;
    shivers(c, 0x8C126700u);
}
PORT(8c1265a0, 300000) { freezes(c); }                                     /* 67 */
PORT(8c126540, 300000) {                                                   /* 151 */
    spend(ROUTINE);
    R0 = SELF->blows;
    if ((int32_t)R0 > 3) drops(c, 0x8C32A1E8u);
    else freezes(c);
}

/* ---- he blocks ------------------------------------------------------------------------------------------------------------- */

static void spark(kr_ctx *c) {                     /* half way between the two */
    spend(ROUTINE);
    uint32_t r0 = R0, r1 = R1, r4 = R4, r5 = R5;
    direction_to_opponent();
    if (LEAVE) return;
    F4 = F4 * 0.5f;
    F5 = F5 * 0.5f;
    const struct vector *me = &VIEW(struct object, AR6)->position;
    F0 = F4 + me->x;
    F1 = F5 + me->z;
    F2 = -1.6f;
    AR0 = AR7 + 25;
    *EDIT(struct vector, AR0) = (struct vector){F0, F2, F1};
    AR1 = 0x000CAA3Au;
    port_call(c, 0x8C06DE20u);
    if (LEAVE) return;
    R0 = r0;
    R1 = r1;
    R4 = r4;
    R5 = r5;
}
PORT(8c126e40, 20000) { spark(c); }
static void block_sound(kr_ctx *c) {               /* R5 is how hard the blow is */
    spend(ROUTINE);
    play_some(c, (int32_t)R5 > 4 ? 0x8C32C0A8u : 0x8C32C0B4u);
}
static void blocks_bare(kr_ctx *c) { spend(ROUTINE); block_sound(c); if (!LEAVE) play_some(c, 0x8C32C144u); }
static void blocks_weapon(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->weapon;
    if (!R0) {
        blocks_bare(c);
        return;
    }
    spark(c);
    if (!LEAVE) play_some(c, 0x8C32C0D0u);
}
static void blocks_blow(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->weapon;
    if (R0) play_some(c, 0x8C32C144u);
    if (!LEAVE) block_sound(c);
}
PORT(8c127be0, 100000) { block_sound(c); }
PORT(8c127ba0, 200000) { blocks_bare(c); }
PORT(8c127ae0, 200000) { blocks_weapon(c); }
PORT(8c127b40, 200000) { blocks_blow(c); }
static void doing_2005(void) { spend(ROUTINE); doing(0x2005); }
PORT(8c127a80, 24) { (void)c; doing_2005(); }

#define BLOCKS_LOW 0x8C1278E0u
static void blocks_low(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        OBJECT(AR6)->animation = animation_for(0x0014D090, 0x0014D02D);
        process_call(c, play_from_first, BLOCKS_LOW, 1);
        return;
    case 1:
        process_call(c, play_back, BLOCKS_LOW, 2);
        return;
    default:
        fighter_stop(AR6);
        blocking_low(c);
    }
}
PORT(8c1278e0, 200000) { blocks_low(c); }
static void blocks_standing(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r4 = R4;
    if (!is_human(AR6)) doing_2005();
    R4 = r4;
    do_script(c, 0x8C32A8F4u);
}
PORT(8c1277a0, 200) { blocks_standing(c); }
static void after_block(kr_ctx *c) {
    spend(ROUTINE);
    fighter_stop(AR6);
    if (is_human(AR6)) port_go_on(c, 0x8C0E65E0u);
    else next_move(c);
}
PORT(8c127880, 100000) { after_block(c); }
PORT(8c127840, 100000) {                           /* once more, or enough? */
    spend(ROUTINE);
    if (R4 && --R4) blocks_standing(c);
    else after_block(c);
}
PORT(8c127ac0, 100) { script(c, 0x8C32A950u); }
static void blocks(kr_ctx *c) {
    spend(ROUTINE);
    happens_now(R0 = 0);
    if ((int32_t)R5 > 15) blocks_weapon(c);
    else blocks_blow(c);
    if (LEAVE) return;
    test_down_held();
    if (FLAGS & CARRY) {
        blocks_low(c);
        return;
    }
    R0 = SELF->weapon;
    if (R0) {
        script(c, 0x8C32A950u);
        return;
    }
    if ((int32_t)R4 > 3) R4 = 3;
    blocks_standing(c);
}
PORT(8c1276c0, 200000) { blocks(c); }
static void shake_2(void) { spend(ROUTINE); uint32_t r0 = R0; R4 = 2; shake(R4); R0 = r0; }
PORT(8c127c20, 7950) { (void)c; shake_2(); }

/* R0 is how fast he slides back, R1 if the ground shakes, R2 if the edge pushes the other one back. */
static void slides_back(kr_ctx *c) {
    spend(ROUTINE);
    F0 = -F0;
    uint32_t r4 = R4, r5 = R5, r2 = R2;
    if (R1) shake_2();
    go_towards(F0);
    set_hook(SLIDE);
    R2 = r2;
    if (R2) {
        edge_pushes_back(c);
        if (LEAVE) return;
    }
    R5 = r5;
    R4 = r4;
    blocks(c);
}
PORT(8c1275c0, 270000) { slides_back(c); }
static void blocks_with(kr_ctx *c, float speed, uint32_t shakes, uint32_t edge_pushes, uint32_t times, uint32_t hard) {
    spend(ROUTINE);
    F0 = speed;
    R1 = shakes;
    R2 = edge_pushes;
    R4 = times;
    R5 = hard;
    slides_back(c);
}
PORT(8c127520, 270000) { blocks_with(c, 0.0f, 0, 1, 1, 0); }                 /* 0 */
PORT(8c127400, 270000) { blocks_with(c, 0.24f, 0, 1, 1, 1); }                /* 1 */
PORT(8c1274c0, 270000) { blocks_with(c, 0.13f, 0, 0, 2, 5); }                /* 2 */
PORT(8c127320, 270000) { blocks_with(c, 0.15f, 0, 1, 2, 4); }                /* 4 */
PORT(8c1272c0, 270000) { blocks_with(c, 0.18f, 0, 1, 2, 5); }                /* 5 */
PORT(8c127200, 270000) { blocks_with(c, 0.2f, 1, 1, 2, 6); }                 /* 6 */
PORT(8c1271a0, 270000) { blocks_with(c, 0.25f, 1, 1, 3, 7); }                /* 7 */
PORT(8c127460, 270000) { blocks_with(c, 0.0f, 0, 0, 1, 0); }                 /* 8 */
PORT(8c127260, 270000) { blocks_with(c, 0.2f, 1, 0, 2, 6); }                 /* 9 */
PORT(8c127020, 270000) { blocks_with(c, 0.0f, 0, 1, 1, 16); }                /* 112 */
PORT(8c127080, 270000) { blocks_with(c, 0.18f, 0, 1, 2, 21); }               /* 117 */
PORT(8c1270e0, 270000) { blocks_with(c, 0.2f, 1, 1, 2, 22); }                /* 118 */
PORT(8c127140, 270000) { blocks_with(c, 0.25f, 1, 1, 3, 23); }               /* 119 */
PORT(8c127380, 270000) { doing(0x4004); blocks_with(c, 0.06f, 1, 1, 2, 3); } /* 3 */
PORT(8c126fa0, 270000) { doing(0x4004); blocks_with(c, 0.06f, 1, 0, 2, 3); } /* 143 */
PORT(8c127580, 200000) { spend(ROUTINE); R1 = 1; R4 = 2; F0 = 0.0f; R5 = 0; blocks(c); }     /* 165 */
PORT(8c1280a0, 270000) {                                                   /* 210 */
    spend(ROUTINE);
    play_from_list(c, SOUNDS_1, R0 = 39);
    if (LEAVE) return;
    R2 = 1;
    R4 = 2;
    F0 = 0.14f;
    slides_back(c);
}

/* ---- he staggers ---------------------------------------------------------------------------------------------------------- */

PORT(8c11ee00, 3000) {
    spend(ROUTINE);
    port_call(c, 0x8C07D060u);
    if (LEAVE) return;
    R0 = 181;
    port_go_on(c, 0x8C150C80u);
}
static void hurt_by_sound(kr_ctx *c, int list, uint32_t which) { spend(ROUTINE); play_from_list(c, list, R0 = which); }

static void opponents_weapon(kr_ctx *c) {          /* the sound of the one in his hand */
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    AR0 = VIEW(struct process, AR0)->weapon;
    R0 = *VIEW(uint32_t, AR0);
    if (R0 == 209) hurt_by_sound(c, SOUNDS_3, 2);
    else if (R0 != 217) play_some(c, 0x8C32C0F4u);
}
PORT(8c120c80, 100000) { opponents_weapon(c); }
PORT(8c120d00, 100000) { hurt_by_sound(c, SOUNDS_3, 2); }
static void struck_sound(kr_ctx *c) {              /* Jax's arms are metal */
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->character;
    if (R0 != JAX) {
        hurt_by_sound(c, SOUNDS_3, 1);
        return;
    }
    play_some(c, 0x8C32C144u);
    if (!LEAVE) play_some(c, 0x8C32C0E4u);
}
PORT(8c121300, 200000) { struck_sound(c); }
PORT(8c121380, 100000) { hurt_by_sound(c, SOUNDS_3, 1); }

static void staggers(kr_ctx *c) { script(c, 0x8C329D70u); }
PORT(8c121520, 100) { staggers(c); }
static void staggers_edge(kr_ctx *c) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_3, R0 = 1);
    if (LEAVE) return;
    hurts_less(0.6f);
    edge_pushes_back(c);
    if (!LEAVE) staggers(c);
}
PORT(8c1214a0, 170000) { staggers_edge(c); }
PORT(8c121420, 170000) { spend(ROUTINE); doing(0x4005); staggers_edge(c); }
PORT(8c121460, 170000) { spend(ROUTINE); doing(0x4003); staggers_edge(c); }
PORT(8c1213a0, 200000) {                                                   /* 43 */
    spend(ROUTINE);
    doing(0x4002);
    struck_sound(c);
    if (LEAVE) return;
    hurts_less(0.6f);
    staggers(c);
}
PORT(8c121540, 200) { spend(ROUTINE); doing(0x4001); hurts_less(0.6f); do_script(c, 0x8C329D94u); }      /* 27 */

/* He goes on in the animation that his stance has for it. */
PORT(8c1215c0, 100000) {                                                   /* 120 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0: {
        if (!is_human(AR6)) {
            R0 = SELF->spare[WAS_DOING];
            if (R0 == 0x2005) SELF->doing = R0;
        }
        AR0 = OBJECT(AR6)->animation;
        static const ref stays[] = {0x0014D090, 0x0014D02D, 0x0014D078, 0x0014D156};
        AR1 = 0x0014CFAF;
        for (unsigned i = 0; i < 4; i++)
            if (AR0 == stays[i]) AR1 = stays[i];
        OBJECT(AR6)->animation = AR1;
        process_call(c, play_from_first, 0x8C1215C0u, 1);
        return;
    }
    case 1:
        process_call(c, play_from_first, 0x8C1215C0u, 2);
        return;
    default:
        move_over(c);
    }
}

PORT(8c121800, 200) { spend(ROUTINE); AR0 = stack_pop(); state_set(0x20); do_script(c, 0x8C329DF8u); }
static void if_opponent_may(kr_ctx *c, uint32_t list) {    /* a routine to call if one of his blows has landed */
    spend(ROUTINE);
    AR3 = HALVED(list);
    AR1 = *VIEW(uint32_t, AR3++);
    AR0 = SELF->opponent;
    R0 = OBJECT(AR0)->state;
    if (R0 & 0x200) port_call(c, AR1);
}
PORT(8c121860, 100000) { if_opponent_may(c, c->r[4]); }
PORT(8c121220, 170000) {                                                   /* 16 */
    spend(ROUTINE);
    if (!pushes_and_drops(c)) return;
    if_opponent_may(c, 0x8C329D3Cu);
    if (!LEAVE) do_script(c, 0x8C329D40u);
}

static void slides_off(kr_ctx *c) { spend(ROUTINE); set_hook(SLIDE); do_script(c, 0x8C329E88u); }
PORT(8c1219c0, 200) { slides_off(c); }
static void low_hit(kr_ctx *c) {
    spend(ROUTINE);
    if (!pushes_and_drops(c)) return;
    does_one_of_these();
    if (FLAGS & CARRY) slides_off(c);
    else do_script(c, 0x8C329E38u);
}
PORT(8c121940, 90000) { low_hit(c); }                                      /* 17 */
PORT(8c121900, 100000) { spend(ROUTINE); shake(R4 = 0); low_hit(c); }      /* 126 */
static void staggers_4003(kr_ctx *c) {
    spend(ROUTINE);
    hurts_less(0.5f);
    drop_weapon(c);
    if (LEAVE) return;
    struck_sound(c);
    if (LEAVE) return;
    doing(0x4003);
    do_script(c, 0x8C329EACu);
}
PORT(8c121a20, 230000) { staggers_4003(c); }                               /* 38 */
PORT(8c121a00, 230000) { spend(ROUTINE); staggers_4003(c); }               /* 21 */

static void then_lies_or_up(kr_ctx *c, uint32_t address) { do_script_held(c, address); if (!LEAVE) lies_or_up(c); }
static void in_the_air_too(kr_ctx *c) { spend(ROUTINE); then_lies_or_up(c, 0x8C329F50u); }
PORT(8c121ce0, 130000) { in_the_air_too(c); }
static void kicked(kr_ctx *c) {
    spend(ROUTINE);
    play_from_list(c, SOUNDS_3, R0 = 16);
    if (LEAVE) return;
    drop_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) in_the_air_too(c);
    else then_lies_or_up(c, 0x8C329ECCu);
}
PORT(8c121ae0, 150000) { kicked(c); }                                      /* 22 */
PORT(8c121ac0, 150000) { spend(ROUTINE); kicked(c); }                      /* 39 */
PORT(8c129de0, 150000) { spend(ROUTINE); drop_weapon(c); if (!LEAVE) then_lies_or_up(c, 0x8C32AB90u); }  /* 86 */

/* ---- he flies ------------------------------------------------------------------------------------------------------------- */

static void then_up_3(kr_ctx *c, uint32_t address) { do_script_held(c, address); if (!LEAVE) up_3(c); }
static void then_up_2(kr_ctx *c, uint32_t address) { do_script_held(c, address); if (!LEAVE) up_2(c); }

static void thrown_high(kr_ctx *c) {
    spend(ROUTINE);
    drop_weapon(c);
    if (!LEAVE) edge_pushes_back(c);
    if (!LEAVE) script(c, 0x8C329540u);
}
PORT(8c11ee40, 90000) { thrown_high(c); }                                  /* 10 */
PORT(8c11ee80, 100) { script(c, 0x8C329540u); }                            /* 14 */
static void ground_shakes(kr_ctx *c) {
    spend(ROUTINE);
    shake(R4 = 0);
    drop_weapon(c);
    if (!LEAVE) then_up_3(c, 0x8C329578u);
}
PORT(8c11fc40, 130000) { ground_shakes(c); }                               /* 123 */
PORT(8c11fca0, 200000) {                                                   /* 13 */
    spend(ROUTINE);
    hurts_less(0.6f);
    if (!pushes_and_drops(c)) return;
    play_some(c, 0x8C32C0E4u);
    if (!LEAVE) then_up_3(c, 0x8C3295B8u);
}
PORT(8c11fd40, 130000) { spend(ROUTINE); if (pushes_and_drops(c)) then_up_3(c, 0x8C3295E4u); }           /* 160 */

static void sways(kr_ctx *c) { script(c, 0x8C329614u); }                   /* and comes back */
PORT(8c120040, 100) { sways(c); }
PORT(8c120060, 48) { spend(ROUTINE); process_return(c); }
PORT(8c11fda0, 100000) {                                                   /* 46 */
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, sways, 0x8C11FDA0u, 1);
}
PORT(8c11fe60, 2400) {
    spend(ROUTINE);
    if (step_now()) wait_forever();
    else process_call(c, sways, 0x8C11FE60u, 1);
}
PORT(8c11ff20, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, sways, 0x8C11FF20u, 1);
        return;
    case 1:
        sway();
        process_sleep(40, 0x8C11FF20u, 2);
        return;
    default:
        next_move(c);
    }
}

PORT(8c120080, 90000) {                                                    /* 23 */
    spend(ROUTINE);
    hurts_less(0.6f);
    R0 = SELF->blows;
    if ((int32_t)R0 > 2) {
        F0 = from_centre_1;
        AR0 = fighter_1;
        if (AR6 != AR0) F0 = from_centre_2;
        F1 = edge - 10.0f;
        if (!(F1 > F0)) {
            R0 = 14;
            opponent_reacts(c);
            if (LEAVE) return;
        }
    }
    drop_weapon(c);
    if (!LEAVE) do_script(c, 0x8C329654u);
}
PORT(8c120180, 90000) {                                                    /* 11 */
    spend(ROUTINE);
    hurts_less(0.6f);
    edge_pushes_back_from(c, 2);
    if (LEAVE) return;
    drop_weapon(c);
    if (LEAVE) return;
    spend(ROUTINE);
    opponent_calls(c, 0x8C138380u);
    if (!LEAVE) do_script(c, 0x8C329698u);
}
PORT(8c120200, 30000) {                                                    /* 55 */
    spend(ROUTINE);
    opponent_ahead(c, 1.7f, -0.1f);
    if (LEAVE) return;
    drop_weapon(c);
    if (!LEAVE) do_script(c, 0x8C3296CCu);
}
static void thrown_off(kr_ctx *c) {
    spend(ROUTINE);
    drop_weapon(c);
    if (!LEAVE) edge_pushes_back(c);
    if (LEAVE) return;
    opponent_ahead(c, 1.8f, -0.5f);
    if (!LEAVE) do_script(c, 0x8C32970Cu);
}
PORT(8c120300, 90000) { thrown_off(c); }
PORT(8c120280, 170000) { spend(ROUTINE); play_from_list(c, SOUNDS_3, R0 = 6); if (!LEAVE) thrown_off(c); }          /* 142 */
PORT(8c1202c0, 170000) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 8); if (!LEAVE) thrown_off(c); }          /* 54 */
PORT(8c120380, 20000) { drops(c, 0x8C329740u); }                           /* 170 */
PORT(8c1203c0, 20000) { drops(c, 0x8C329750u); }                           /* 96, 146 */
PORT(8c120400, 30000) {                                                    /* 62, 148 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    opponent_ahead(c, 1.7f, 0.0f);
    if (LEAVE) return;
    fighter_stand(AR6);
    do_script(c, 0x8C329794u);
}
PORT(8c120480, 90000) { pushes_drops(c, 0x8C3297B8u); }                    /* 58 */
PORT(8c1204e0, 100) { script(c, 0x8C3297FCu); }                            /* 60 */
PORT(8c120500, 100) { script(c, 0x8C329818u); }                            /* 137 */

/* To the end of the animation, for a player; the computer may do something else in it. */
static void one_more(kr_ctx *c) {                  /* frame, and back */
    spend(ROUTINE);
    if (step_now()) process_return(c);
    else process_sleep(1, 0x8C12A860u, 1);
}
PORT(8c12a860, 100) { one_more(c); }
static void play_or_look_one(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        frame_play(c);
        if (LEAVE) return;
        if (!(FLAGS & CARRY)) {
            process_sleep(1, 0x8C12A7A0u, 1);
            return;
        }
        one_more(c);
        return;
    }
    stack_push(0x8C12A7A0u);
    look_and_go_on(c);
}
PORT(8c12a7a0, 9500) { play_or_look_one(c); }
static void play_or_look(kr_ctx *c) {
    spend(ROUTINE);
    if (is_human(AR6)) play_from_first(c);
    else play_or_look_one(c);
}
PORT(8c12a740, 9600) { play_or_look(c); }
PORT(8c120520, 100000) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_or_look, 0x8C120520u, 1);
}

PORT(8c1205e0, 90000) { hurts_less_from_now(c, 0.5f, 0x8C32983Cu); }       /* 144, 149 */
PORT(8c120660, 90000) { pushes_drops(c, 0x8C329880u); }                    /* 140 */
PORT(8c1206c0, 130000) { spend(ROUTINE); if (pushes_and_drops(c)) then_up_3(c, 0x8C3298B0u); }           /* 63, 139 */
PORT(8c120720, 130000) {                                                   /* 59 */
    spend(ROUTINE);
    hurts_less(0.5f);
    if (pushes_and_drops(c)) then_up_3(c, 0x8C3298E4u);
}
PORT(8c1207a0, 100) { script(c, 0x8C32991Cu); }                            /* 99 */
PORT(8c1207c0, 90000) { pushes_drops(c, 0x8C329940u); }                    /* 51, 152, 189 */
PORT(8c120820, 90000) { pushes_drops(c, 0x8C329984u); }                    /* 53 */
static void out_of_breath(kr_ctx *c) {
    spend(ROUTINE);
    hurts_less(0.4f);
    if (!pushes_and_drops(c)) return;
    opponent_out_of_breath();
    do_script(c, 0x8C3299B8u);
}
PORT(8c1208c0, 90000) { out_of_breath(c); }                                /* 52 */
PORT(8c120880, 100000) { spend(ROUTINE); shake(R4 = 6); out_of_breath(c); }            /* 192 */
PORT(8c120940, 200) {
    spend(ROUTINE);
    F0 = -0.03f;
    R1 = SELF->blows;
    if ((int32_t)R1 > 1) F0 = -0.06f;
    go_towards(F0);
    do_script(c, 0x8C3299E4u);
}
PORT(8c120a00, 20000) { drops(c, 0x8C329A08u); }                           /* 12 */
PORT(8c120a40, 20000) { spend(ROUTINE); drop_weapon(c); if (LEAVE) return; set_hook(SLIDE); do_script(c, 0x8C329A3Cu); }    /* 48 */
PORT(8c120aa0, 20000) { drops(c, 0x8C329A6Cu); }                           /* 49 */
static void hit_upwards(kr_ctx *c) {
    spend(ROUTINE);
    if (!pushes_and_drops(c)) return;
    he_in_air();
    if (FLAGS & CARRY) {
        OBJECT(AR6)->fall = F0 = 0.01f;
        OBJECT(AR6)->velocity.y = F0 = 0.1f;
    }
    script(c, 0x8C329AACu);
}
PORT(8c120b60, 90000) { hit_upwards(c); }
PORT(8c120c00, 100) { script(c, 0x8C329AACu); }
PORT(8c120ae0, 170000) { spend(ROUTINE); play_from_list(c, SOUNDS_3, R0 = 6); if (!LEAVE) hit_upwards(c); }         /* 44, 145 */
PORT(8c120b20, 170000) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 8); if (!LEAVE) hit_upwards(c); }         /* 56 */
PORT(8c120c20, 200000) {                                                   /* 156 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    opponents_weapon(c);
    if (!LEAVE) then_up_2(c, 0x8C329ADCu);
}
PORT(8c121b80, 200000) {                                                   /* 155 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    opponents_weapon(c);
    if (!LEAVE) do_script(c, 0x8C329EFCu);
}
PORT(8c120d20, 200) { spend(ROUTINE); fighter_stand(AR6); do_script(c, 0x8C329B40u); }                   /* 61 */
PORT(8c120d60, 20000) { drops(c, 0x8C329BA0u); }                           /* 57 */
PORT(8c120da0, 20000) { drops(c, 0x8C329C04u); }                           /* 50 */
PORT(8c120ee0, 63000) { pushes(c, 0x8C329C34u); }                          /* 25 */
PORT(8c120f20, 63000) { pushes(c, 0x8C329C60u); }                          /* 24 */

static void sound_104(kr_ctx *c) { play_some(c, 0x8C32C104u); }
static void ducked_or(kr_ctx *c, uint32_t address) {
    spend(ROUTINE);
    if (!pushes_and_drops(c)) return;
    was_ducked();
    if (FLAGS & CARRY) {
        spend(ROUTINE);
        address = 0x8C329CB8u;
    }
    sound_104(c);
    if (!LEAVE) do_script(c, address);
}
PORT(8c120f60, 170000) { ducked_or(c, 0x8C329C7Cu); }                      /* 28 */
PORT(8c121000, 170000) { ducked_or(c, 0x8C329C98u); }                      /* 29 */
PORT(8c1210a0, 100000) { spend(ROUTINE); sound_104(c); if (!LEAVE) do_script(c, 0x8C329CB8u); }

PORT(8c121140, 300) {                                                      /* 30 */
    spend(ROUTINE);
    face_opponent();
    if (LEAVE) return;
    OBJECT(AR6)->angles.y = F0 = OBJECT(AR6)->angles.y + 3.1428571f;
    do_script(c, 0x8C329CE4u);
}
PORT(8c1211c0, 100) { script(c, 0x8C329D00u); }
PORT(8c1211e0, 100) { script(c, 0x8C329D10u); }
PORT(8c121200, 100) { script(c, 0x8C329D24u); }

#define VOICE_128 0x8C32C128u                      /* lists of what he may cry */
#define VOICE_018 0x8C32C018u
PORT(8c121d20, 170000) {                                                   /* 18, 141 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    play_some(c, VOICE_128);
    if (LEAVE) return;
    fighter_stand(AR6);
    do_script(c, 0x8C329F7Cu);
}
PORT(8c121d80, 100) { script(c, 0x8C329FB0u); }

/* The rest of the animation; the computer may do something else. */
#define SEES 0x8C121E80u
static void sees(kr_ctx *c) {
    spend(ROUTINE);
    forget_seen();
    if (LEAVE) return;
    frame_play(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) {
        move_over(c);
        return;
    }
    stack_push(SEES);
    look_and_go_on(c);
}
PORT(8c121e00, 100000) { sees(c); }
PORT(8c121e80, 100000) { spend(ROUTINE); if (step_now()) sees(c); else process_sleep(1, SEES, 1); }
static void whole_and_over(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, play_from_first, 0x8C121EE0u, 1);
}
PORT(8c121ee0, 100000) { whole_and_over(c); }
PORT(8c121da0, 100000) { spend(ROUTINE); if (is_human(AR6)) whole_and_over(c); else sees(c); }

/* Pressed into the ground, and out of it. */
static void sound_1(kr_ctx *c, uint32_t which) { play_from_list(c, SOUNDS_1, R0 = which); }
PORT(8c121fa0, 300000) {                                                   /* 19, 150 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        drop_weapon(c);
        if (LEAVE) return;
        play_some(c, VOICE_128);
        if (LEAVE) return;
        fighter_stand(AR6);
        do_script_held(c, 0x8C329FC8u);
        if (LEAVE) return;
        sound_1(c, 13);
        sound_1(c, 7);
        AR5 = 0x0014D153;
        R5 = 29;
        process_call(c, play_new_frames, 0x8C121FA0u, 1);
        return;
    case 1:
        shake(R4 = 0);
        sound_1(c, 21);
        sound_1(c, 7);
        R5 = 25;
        process_call(c, play_new_frames, 0x8C121FA0u, 2);
        return;
    case 2:
        shake(R4 = 0);
        sound_1(c, 19);
        process_sleep(8, 0x8C121FA0u, 3);
        return;
    case 3:
        AR5 = 0x0014D147;
        process_call(c, play_new_from_first, 0x8C121FA0u, 4);
        return;
    default:
        R0 = 1;
        stack_push(MOVE_OVER);
        go_through(c, 1);
    }
}
PORT(8c122260, 120000) { spend(ROUTINE); if (pushes_and_drops(c)) then_up_2(c, 0x8C32A020u); }           /* 15 */
PORT(8c1222c0, 120000) { spend(ROUTINE); if (pushes_and_drops(c)) then_up_2(c, 0x8C32A080u); }           /* 20 */
static void drops_and_cries(kr_ctx *c, uint32_t address) {
    drop_weapon(c);
    if (LEAVE) return;
    play_some(c, VOICE_128);
    if (!LEAVE) do_script(c, address);
}
PORT(8c122320, 170000) { spend(ROUTINE); drops_and_cries(c, 0x8C32A0E0u); }                              /* 136 */
PORT(8c122380, 170000) { spend(ROUTINE); hurts_less(0.6f); drops_and_cries(c, 0x8C32A104u); }            /* 122, 158 */
PORT(8c122400, 20000) { drops(c, 0x8C32A134u); }                           /* 40 */
PORT(8c122440, 20000) { spend(ROUTINE); drops(c, 0x8C32AE18u); }           /* 190 */
PORT(8c122460, 20000) { drops(c, 0x8C32AE18u); }                           /* 188 */
PORT(8c1224a0, 20000) { drops(c, 0x8C32A16Cu); }                           /* 42 */
PORT(8c1224e0, 20000) { drops(c, 0x8C32A1A0u); }                           /* 159 */
PORT(8c122520, 100) { script(c, 0x8C32A1D4u); }                            /* 154 */
PORT(8c122540, 20000) { drops(c, 0x8C32A1E8u); }                           /* 31, 147 */
PORT(8c122680, 20000) { drops(c, 0x8C32A21Cu); }                           /* 162 */

/* ---- finished off ----------------------------------------------------------------------------------------------------------- */

/* Whose controller it is. */
#define SHAKES_FOR GLOBAL(ref, 0x8C2F7150u)
void controller_shakes(kr_ctx *c, uint32_t strength) {
    spend(ROUTINE);
    uint32_t r0 = R0, ar1 = AR1;
    F0 = (float)(uint8_t)strength * 0.03125f + 0.0999755859375f;
    AR1 = SHAKES_FOR;
    port_call(c, 0x8C066020u);
    AR1 = ar1;
    R0 = r0;
}
PORT(8c0660c0, 700) { controller_shakes(c, c->r[4]); }

PORT(8c1226c0, 100) { script(c, 0x8C32AD48u); }                            /* 182 */
PORT(8c1226e0, 20000) {                                                    /* 175 */
    spend(ROUTINE);
    SHAKES_FOR = AR7;
    GLOBAL(uint32_t, 0x8C316328u) = R0 = 1800;
    drop_weapon(c);
    if (!LEAVE) do_script(c, 0x8C32AD4Cu);
}
PORT(8c122740, 1000) {
    spend(ROUTINE);
    if (!step_now()) {
        F6 = -5.6f;
        process_call(c, glow_while_above, 0x8C122740u, 1);
        return;
    }
    controller_shakes(c, 4);
    do_script(c, 0x8C32AD7Cu);
}

/* For a second the other player chooses with the stick what becomes of him. The computer leaves it to chance. */
static void waits_40(kr_ctx *c);
static void drifts(kr_ctx *c) { spend(ROUTINE); OBJECT(AR6)->fall = F0 = 0.01f; do_script(c, 0x8C32ADACu); }
static void drifts_perhaps(kr_ctx *c) {
    spend(ROUTINE);
    if (random_chance(500)) waits_40(c);
    else drifts(c);
}
PORT(8c122960, 100) { drifts(c); }
PORT(8c122900, 200) { drifts_perhaps(c); }
PORT(8c122820, 700) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 60;
    } else {
        if (!is_human(AR0 = SELF->opponent)) {
            drifts_perhaps(c);
            return;
        }
        opponent_calls(c, 0x8C136C60u);
        if (FLAGS & CARRY) {
            drifts(c);
            return;
        }
        if (!--R5) {
            waits_40(c);
            return;
        }
        spend(41);
    }
    process_sleep(1, 0x8C122820u, 1);
}
static void waits_40(kr_ctx *c) { spend(ROUTINE); (void)c; step_now(); process_sleep(40, 0x8C128040u, 1); }
PORT(8c128040, 24) { waits_40(c); }                                        /* 211 */
PORT(8c1229c0, 800) { spend(ROUTINE); controller_shakes(c, 2); do_script(c, 0x8C32ADC8u); }

static void frees_577(void) { spend(ROUTINE); process_replace(0x8C093640u, 577); }
PORT(8c093620, 20000) { (void)c; frees_577(); }
PORT(8c122a00, 110000) {                                                   /* 26, 34, 171 */
    spend(ROUTINE);
    frees_577();
    hurts_less(0.4f);
    if (pushes_and_drops(c)) do_script(c, 0x8C32A258u);
}
PORT(8c122a80, 40000) {                                                    /* 202 */
    spend(ROUTINE);
    frees_577();
    hurts_less(0.4f);
    drop_weapon(c);
    if (!LEAVE) do_script(c, 0x8C32A258u);
}

/* A picture twice as fast for some frames; then he may stay down in the crouch. */
#define FAST_ON 0x8C122C00u
#define FAST_DOWN 0x8C122D00u
static void next_on(kr_ctx *c);
static void next_down(kr_ctx *c);
static void fast_down(kr_ctx *c) {
    spend(ROUTINE);
    frame_play_fast(c);
    if (LEAVE) return;
    if (FLAGS & CARRY) {
        up_2(c);
    } else if (is_human(AR6)) {
        next_down(c);
    } else {
        stack_push(FAST_DOWN);
        look_and_go_on(c);
    }
}
PORT(8c122c80, 130000) { fast_down(c); }
static void next_down(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, FAST_DOWN, 1);
        return;
    }
    test_down_held();
    if (FLAGS & CARRY) ducked_at_once(c);
    else fast_down(c);
}
PORT(8c122d00, 130000) { next_down(c); }
static void fast_on(kr_ctx *c) {
    spend(ROUTINE);
    frame_play_fast(c);
    if (LEAVE) return;
    if (is_human(AR6)) {
        next_on(c);
    } else {
        stack_push(FAST_ON);
        look_and_go_on(c);
    }
}
PORT(8c122b80, 9500) { fast_on(c); }
static void next_on(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) process_sleep(1, FAST_ON, 1);
    else if (--R5) fast_on(c);
    else fast_down(c);
}
PORT(8c122c00, 130000) { next_on(c); }
PORT(8c122b00, 40000) {
    spend(ROUTINE);
    F3 = OBJECT(AR6)->position.x;
    F4 = OBJECT(AR6)->position.z;
    port_call(c, 0x8C093FC0u);
    if (LEAVE) return;
    R5 = 9;
    fast_on(c);
}

/* ---- he falls --------------------------------------------------------------------------------------------------------------------- */

static void falls_hard(kr_ctx *c) { pushes(c, 0x8C32A2CCu); }
PORT(8c122fc0, 63000) { falls_hard(c); }
PORT(8c122e80, 170000) {                                                   /* 37 */
    spend(ROUTINE);
    play_some(c, VOICE_128);
    if (LEAVE) return;
    was_ducked();
    if (FLAGS & CARRY) {
        slides_off(c);
        return;
    }
    one_blow_less();
    state_clear(8);
    F5 = 0.2f;
    holds_back();
    if (FLAGS & CARRY) F5 = 0.15f;                 /* holding away softens it, and the computer always does */
    if (!is_human(AR6)) F5 = 0.15f;
    F0 = SELF->damage;
    if (F5 > F0) {
        R0 = SELF->character;
        if (R0 != GORO) {
            do_script(c, 0x8C32A298u);
            return;
        }
    }
    falls_hard(c);
}
static void hit_as(kr_ctx *c, uint32_t what) {     /* 2013, 1013 */
    spend(ROUTINE);
    R0 = SELF->doing = what;
    drop_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) {
        thrown_high(c);
        return;
    }
    fighter_stand(AR6);
    set_hook(SLIDE);
    do_script(c, 0x8C32A2ECu);
}
PORT(8c1231a0, 100000) { hit_as(c, R0); }
PORT(8c123120, 190000) { spend(ROUTINE); is_hit(c); if (!LEAVE) hit_as(c, 0x2013); }                     /* 45 */
PORT(8c123160, 190000) { spend(ROUTINE); is_hit(c); if (!LEAVE) hit_as(c, 0x1013); }                     /* 41 */
PORT(8c123000, 190000) {                                                   /* 173 */
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    is_hit(c);
    if (LEAVE) return;
    port_call(c, 0x8C07D280u);
    if (LEAVE) return;
    he_in_air();
    R0 = 0;
    if (!(FLAGS & CARRY)) {
        hit_as(c, 0);
        return;
    }
    R0 = 1;
    play_voice(c);
    if (!LEAVE) process_call(c, sways, 0x8C123000u, 1);
}

/* Shaken: some pictures over and over, while the computer may think. */
#define SHAKEN 0x8C123480u
static void shaken_less(kr_ctx *c);
static void shaken(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 4;
        process_call(c, play_frames, 0x8C123380u, 1);
        return;
    }
    if (is_human(AR6)) {
        shaken_less(c);
    } else {
        stack_push(SHAKEN);
        look_and_go_on(c);
    }
}
PORT(8c123380, 100000) { shaken(c); }
PORT(8c123360, 2000) { spend(ROUTINE); R4 = 10; shaken(c); }
static void shaken_less(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        move_over(c);
    } else if (--R4) {
        shaken(c);
    } else {
        fighter_free(c);
        if (LEAVE) return;
        R1 = (uint32_t)OBJECT(AR6)->frame;
        process_call(c, play_or_think, SHAKEN, 1);
    }
}
PORT(8c123480, 100000) { shaken_less(c); }
PORT(8c123260, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 20;
        process_call(c, play_frames, 0x8C123260u, 1);
        return;
    }
    if (!is_human(AR6)) {
        stack_push(0x8C123360u);
        look_and_go_on(c);
        return;
    }
    spend(ROUTINE);
    R4 = 10;
    shaken(c);
}

/* His weapon is pulled out of his hand, and flies to the other one. */
PORT(8c1235a0, 100000) {                                                   /* 108 */
    spend(ROUTINE);
    R0 = 3;
    play_voice(c);
    if (LEAVE) return;
    port_call(c, 0x8C13C5C0u);
    if (LEAVE) return;
    AR4 = AR0;
    if (!AR0) {
        next_move(c);
        return;
    }
    process_start(0x8C1236C0u, 112);
    AR1 = SELF->opponent_process;
    EDIT(struct process, AR0)->opponent_process = AR1;
    he_in_air();
    if (FLAGS & CARRY) script(c, 0x8C32A328u);
    else do_script(c, 0x8C32A308u);
}
PORT(8c1236a0, 100) { script(c, 0x8C32A328u); }
PORT(8c1236c0, 1000) {                             /* the weapon's process */
    spend(ROUTINE);
    step_now();
    AR1 = SELF->opponent_process;
    R0 = VIEW(struct process, AR1)->doing;
    if (R0 != 1025) {
        port_go_on(c, 0x8C13D980u);
        return;
    }
    AR0 = AR1 == fighter_1_process ? fighter_1 : fighter_2;
    const struct vector *it = &VIEW(struct object, AR4)->position, *to = &VIEW(struct object, AR0)->position;
    F4 = to->x - it->x;
    F5 = to->z - it->z;
    F2 = F4 * F4;
    F3 = F5 * F5;
    F2 = F3 + F2;
    F1 = F6 = root_of(F2);
    F3 = divide_of(F4, F6);
    F0 = divide_of(F5, F6);
    F0 = F0 * 0.15f;
    F3 = F3 * 0.15f;
    OBJECT(AR4)->velocity.x = F3;
    OBJECT(AR4)->velocity.z = F0;
    process_sleep(1, 0x8C1236C0u, 1);
}
static void up_if_in_air(void) { OBJECT(AR6)->velocity.y = OBJECT(AR6)->fall = F0 = 0.1f; }
PORT(8c123880, 20000) {                                                    /* 191 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) up_if_in_air();
    do_script(c, 0x8C32AE38u);
}
PORT(8c1239e0, 20000) {                                                    /* 106 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) up_if_in_air();
    script(c, 0x8C32A358u);
}
PORT(8c123a80, 100) { script(c, 0x8C32A358u); }

/* Struck again and again while the other one keeps at it. */
static void let_go(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        up_2(c);
        return;
    }
    process_forget_callers();
    process_sleep(20, 0x8C123C40u, 1);
}
PORT(8c123c40, 120000) { let_go(c); }
static void struck_once(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        shake(R4 = 0);
        R0 = 13;
        bleed(c);
        if (LEAVE) return;
        R0 = 15;
        OBJECT(AR6)->frame = 15;
        process_call(c, play_from_here, 0x8C123CE0u, 1);
        return;
    }
    R0 = opponent_doing();
    if (R0 == 1033 || R0 == 1024) process_return(c);
    else let_go(c);
}
PORT(8c123ce0, 40000) { struck_once(c); }
static void struck_five_times(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 3) let_go(c);
    else process_call(c, struck_once, 0x8C123AA0u, step + 1);
}
PORT(8c123aa0, 50000) { struck_five_times(c); }
PORT(8c123920, 50000) {
    spend(ROUTINE);
    if (step_now()) struck_five_times(c);
    else process_call(c, struck_once, 0x8C123920u, 1);
}

/* ---- held and thrown --------------------------------------------------------------------------------------------------------------- */

PORT(8c123e20, 20000) {                                                    /* 105 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    fighter_stand(AR6);
    state_clear(0x80);
    do_script(c, 0x8C32A370u);
}
PORT(8c123e80, 200) {                                                      /* 85 */
    spend(ROUTINE);
    R0 = finish_timer = 0;
    opponent_ahead(c, -1.0f, 1.5f);
    if (!LEAVE) do_script(c, 0x8C32A38Cu);
}
static void lands_thinking(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        move_over(c);
        return;
    }
    if (step == 0) {
        R1 = (uint32_t)OBJECT(AR6)->frame;
    } else {
        animation_waits(0x0014CFE2);
        R1 = 0;
    }
    process_call(c, play_or_think, 0x8C124080u, step + 1);
}
PORT(8c124080, 100000) { lands_thinking(c); }
PORT(8c123ee0, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        if (is_human(AR6)) process_call(c, play_from_here, 0x8C123EE0u, 1);
        else lands_thinking(c);
        return;
    case 1:
        fighter_stop(AR6);
        animation_waits(0x0014CFE2);
        process_call(c, play_from_here, 0x8C123EE0u, 2);
        return;
    default:
        move_over(c);
    }
}
static void freed(kr_ctx *c, uint32_t address) { spend(ROUTINE); state_clear(0x80); do_script(c, address); }
PORT(8c1241e0, 200) { freed(c, 0x8C32A3D4u); }                             /* 166 */
PORT(8c1243c0, 200) { freed(c, 0x8C32A3FCu); }                             /* 89 */

/* He runs on, and may turn it into a jump. */
#define RUNS_ON 0x8C124320u
static void runs_on(kr_ctx *c);
static void run_ends(kr_ctx *c) { spend(ROUTINE); R0 = 2; stack_push(NEXT_MOVE); go_through(c, 2); }
static void runs_on_unless(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, 0x8C124220u, 1);
        return;
    }
    R0 = round_winner;
    if (!R0) {
        port_call(c, 0x8C136BA0u);                 /* up */
        if (FLAGS & CARRY) {
            run_ends(c);
            return;
        }
    }
    spend(ROUTINE);
    if (is_human(AR6)) {
        runs_on(c);
    } else {
        stack_push(RUNS_ON);
        look_and_go_on(c);
    }
}
static void runs_on(kr_ctx *c) {
    spend(ROUTINE);
    frame_run(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) move_over(c);
    else runs_on_unless(c);
}
PORT(8c124380, 100000) { run_ends(c); }
PORT(8c124220, 100000) { runs_on_unless(c); }
PORT(8c1242c0, 100000) {
    spend(ROUTINE);
    if (is_human(AR6)) {
        runs_on(c);
    } else {
        stack_push(RUNS_ON);
        look_and_go_on(c);
    }
}
PORT(8c124320, 100000) { runs_on(c); }

static void let_fall(kr_ctx *c) {                  /* in the last picture of the hold */
    spend(ROUTINE);
    AR1 = 0x0014CFBE;
    R0 = 0;
    object_animate(AR6, AR1, 0);
    frame_show(c);
    if (LEAVE) return;
    turn_over();
    drop_weapon(c);
    if (!LEAVE) falls_or_up(c);
}
PORT(8c124400, 150000) { let_fall(c); }
PORT(8c12b060, 150000) { let_fall(c); }
PORT(8c124480, 20000) {                                                    /* 90 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) script(c, 0x8C32A464u);
    else do_script(c, 0x8C32A424u);
}
PORT(8c1246e0, 100) { script(c, 0x8C32A458u); }
PORT(8c124700, 100) { script(c, 0x8C32A464u); }

/* The computer thinks 13 times before it goes on. */
#define THINKS 0x8C1245E0u
static void thinks_on(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, 0x8C124560u, 1);
        return;
    }
    stack_push(THINKS);
    look_and_go_on(c);
}
PORT(8c124560, 200) { thinks_on(c); }
PORT(8c1245e0, 100000) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else if (--R5) thinks_on(c);
    else process_call(c, play_from_next, THINKS, 1);
}
PORT(8c124500, 200) {
    spend(ROUTINE);
    if (is_human(AR6)) {
        script(c, 0x8C32A458u);
        return;
    }
    R5 = 13;
    thinks_on(c);
}

PORT(8c124720, 100000) {                                                   /* 78 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0: {
        uint32_t frame = R5 = (uint32_t)OBJECT(AR6)->frame;
        AR1 = 0x0014CFF4;
        R0 = R5;
        object_animate(AR6, AR1, (int32_t)R0);
        state_clear(0x80);
        R5 = frame;
        OBJECT(AR6)->frame = (int32_t)R5;
        AR0 = OBJECT(AR6)->animation = 0x0014CFF4;
        R5 = 7;
        process_call(c, play_slowly_frames, 0x8C124720u, 1);
        return;
    }
    case 1:
        process_call(c, play_from_here, 0x8C124720u, 2);
        return;
    default:
        stand_as_first(c);
        if (LEAVE) return;
        spend(ROUTINE);
        onto_line(1.0f);
        move_over(c);
    }
}
PORT(8c124940, 100000) {                                                   /* 77 */
    spend(ROUTINE);
    if (!step_now()) {
        AR1 = 0x0014D2FA;
        R0 = 65;
        object_animate(AR6, AR1, 65);
        fighter_stand(AR6);
        AR1 = 0x0014D2FA;
        OBJECT(AR6)->animation = AR1;
        R0 = 65;
        OBJECT(AR6)->frame = 65;
        process_call(c, play_from_here, 0x8C124940u, 1);
        return;
    }
    fighter_stand(AR6);
    stand_as_first(c);
    if (LEAVE) return;
    face_opponent();
    move_over(c);
}
static void starts_as(kr_ctx *c, ref animation) {
    AR1 = animation;
    R0 = 0;
    object_animate(AR6, animation, 0);
    animation_waits(animation);
    (void)c;
}
static void go_away(float speed) { spend(ROUTINE); go_towards(F0 = -speed); }
PORT(8c124aa0, 100000) {                                                   /* 111 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = 0;
        bleed(c);
        if (LEAVE) return;
        starts_as(c, 0x0014CF8E);
        go_away(0.06f);
        R5 = 26;
        process_call(c, play_from_first_until, 0x8C124AA0u, 1);
        return;
    case 1:
        fighter_stop(AR6);
        fighter_lands(c);
        if (!LEAVE) process_call(c, play_from_here, 0x8C124AA0u, 2);
        return;
    default:
        move_over(c);
    }
}
PORT(8c124c80, 130000) {                                                   /* 134 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        drop_weapon(c);
        if (LEAVE) return;
        starts_as(c, 0x0014CF85);
        process_call(c, play_from_first, 0x8C124C80u, 1);
        return;
    case 1:
        process_sleep(10, 0x8C124C80u, 2);
        return;
    default:
        turned_up_2(c);
    }
}
PORT(8c124de0, 100000) {                                                   /* 135 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        drop_weapon(c);
        if (LEAVE) return;
        state_clear(0x80);
        process_sleep(1, 0x8C124DE0u, 1);
        return;
    case 1:
        go_towards(F0 = -0.2f);
        slides();
        process_call(c, play_from_next, 0x8C124DE0u, 2);
        return;
    case 2:
        AR4 = own_animations();
        F6 = 0.2f;
        R4 = 0;
        process_call(c, blend_to, 0x8C124DE0u, 3);
        return;
    default:
        fighter_stand(AR6);
        next_move(c);
    }
}
PORT(8c125000, 20000) {                                                    /* 174 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    F0 = OBJECT(AR6)->position.y -= 0.3f;
    do_script(c, 0x8C32ADD4u);
}
PORT(8c125080, 100) { script(c, 0x8C32ADFCu); }
PORT(8c1250a0, 100) { script(c, 0x8C32AE0Cu); }
PORT(8c1250c0, 20000) {                                                    /* 153 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    state_clear(0x80);
    do_script(c, 0x8C32A4A0u);
}
PORT(8c125120, 100000) { spend(ROUTINE); fighter_stand(AR6); next_move(c); }
PORT(8c125160, 130000) {                                                   /* 133 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        starts_as(c, 0x0014CF88);
        R5 = 45;
        process_call(c, play_from_first_until, 0x8C125160u, 1);
        return;
    case 1:
        fighter_lands(c);
        if (!LEAVE) process_call(c, play_from_here, 0x8C125160u, 2);
        return;
    case 2:
        process_sleep(8, 0x8C125160u, 3);
        return;
    default:
        up_3(c);
    }
}
PORT(8c125340, 100000) {                                                   /* 132 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        state_clear(0x80);
        process_sleep(2, 0x8C125340u, 1);
        return;
    case 1:
        go_towards(F0 = -0.2f);
        slides();
        process_call(c, play_from_next, 0x8C125340u, 2);
        return;
    default:
        fighter_stand(AR6);
        next_move(c);
    }
}
PORT(8c1254a0, 110000) {                                                   /* 131 */
    spend(ROUTINE);
    state_clear(0x80);
    AR1 = 0x0014CF8B;
    R0 = 0;
    object_animate(AR6, AR1, 0);
    slides();
    play_some(c, 0x8C32C158u);
    if (!LEAVE) do_script(c, 0x8C32A4C0u);
}
PORT(8c125540, 9000) {                                                     /* 110 */
    spend(ROUTINE);
    state_clear(0x80);
    AR1 = 0x0014CFA6;
    R0 = 0;
    object_animate(AR6, AR1, 0);
    put_velocity_aside();
    do_script(c, 0x8C32A4CCu);
}
PORT(8c1255c0, 300) {                                                      /* 91 */
    spend(ROUTINE);
    state_clear(0x80);
    fighter_stand(AR6);
    turn_over();
    do_script(c, 0x8C32A4FCu);
}
PORT(8c125620, 200) { spend(ROUTINE); R0 = finish_timer = 0; state_clear(0x80); do_script(c, 0x8C32A540u); }         /* 79 */
PORT(8c125680, 130000) {
    spend(ROUTINE);
    R0 = 0;
    AR1 = 0x0014CFBE;
    object_animate(AR6, AR1, 0);
    fighter_stand(AR6);
    turned_up_2(c);
}
static void both_same_way(void) {                  /* the other one, as he does */
    spend(ROUTINE);
    AR0 = AR6;
    AR6 = SELF->opponent;
    look_same_way(AR0);
    AR6 = AR0;
}
PORT(8c1256e0, 300) { spend(ROUTINE); both_same_way(); do_script(c, 0x8C32A564u); }                      /* 80 */
PORT(8c125720, 100) { script(c, 0x8C32A584u); }
PORT(8c125740, 100000) { spend(ROUTINE); turn_over(); move_over(c); }

static void thrown(kr_ctx *c) {                    /* F6 is how high he is */
    spend(ROUTINE);
    doing(0x100B);
    he_in_air();
    if (F6 > 0.2f) {
        script(c, 0x8C32A5B4u);
        return;
    }
    fighter_stand(AR6);
    set_hook(SLIDE);
    do_script(c, 0x8C32A5A0u);
}
PORT(8c125800, 300) { thrown(c); }                                         /* 81 */
PORT(8c1258c0, 100) { script(c, 0x8C32A5B4u); }
PORT(8c125780, 130000) {                                                   /* 83 */
    spend(ROUTINE);
    sound_1(c, 42);
    if (LEAVE) return;
    shake(R4 = 0);
    drop_weapon(c);
    if (!LEAVE) thrown(c);
}
static void hits_ground(kr_ctx *c) {
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    play_some(c, VOICE_018);
    if (LEAVE) return;
    shake(R4 = 0);
    R0 = 6;
    play_voice(c);
    if (LEAVE) return;
    F3 = OBJECT(AR6)->position.x;
    F4 = OBJECT(AR6)->position.z;
    dust_at();
    if (LEAVE) return;
    OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->ground;
}
PORT(8c125ca0, 230000) { hits_ground(c); }

/* To a place on the line between the two: F6 is how far along it, seen from F0, F1. */
static void along(void) {
    spend(ROUTINE);
    F2 = apart;
    F4 = along_line.x;
    F5 = along_line.z;
    F4 = F2 * F4;
    F5 = F2 * F5;
    F6 = F3 * F6;
    F4 = F6 * F4;
    F5 = F6 * F5;
    F0 = F0 + F4;
    F1 = F5 + F1;
    OBJECT(AR6)->position.x = F0;
    OBJECT(AR6)->position.z = F1;
}
static void along_from_throw(void) {
    spend(ROUTINE);
    F0 = GLOBAL(float, 0x8C316224u);
    F1 = GLOBAL(float, 0x8C316228u);
    along();
}
static void along_whole(float part) { F6 = part; spend(ROUTINE); F3 = 1.0f; along_from_throw(); }
PORT(8c125e40, 24) { (void)c; along(); }
PORT(8c125e00, 48) { (void)c; along_from_throw(); }
PORT(8c125de0, 72) { (void)c; along_whole(F6); }
PORT(8c125d80, 48) {
    (void)c;
    spend(ROUTINE);
    F3 = 1.0f;
    AR0 = SELF->opponent;
    F0 = OBJECT(AR0)->position.x;
    F1 = OBJECT(AR0)->position.z;
    along();
}
static void on_ground_script(kr_ctx *c, int moved, uint32_t address) {
    spend(ROUTINE);
    hits_ground(c);
    if (LEAVE) return;
    if (moved) along_whole(1.0f);
    do_script(c, address);
}
PORT(8c1258e0, 230000) { on_ground_script(c, 1, 0x8C32A5E4u); }            /* 109 */
PORT(8c125980, 230000) { on_ground_script(c, 1, 0x8C32A608u); }            /* 107 */
PORT(8c125a20, 230000) { on_ground_script(c, 0, 0x8C32A630u); }            /* 104 */
PORT(8c125aa0, 230000) { on_ground_script(c, 0, 0x8C32A64Cu); }            /* 103 */
static void stops_and_up(kr_ctx *c) { spend(ROUTINE); fighter_stop(AR6); turned_up_2(c); }
PORT(8c125c60, 130000) { stops_and_up(c); }
static void on_ground_then(kr_ctx *c, int moved, uint32_t list) {
    spend(ROUTINE);
    hits_ground(c);
    if (LEAVE) return;
    if (moved) along_whole(1.0f);
    play_then(c, list);
    if (!LEAVE) stops_and_up(c);
}
PORT(8c125b20, 240000) { on_ground_then(c, 0, 0x8C32A67Cu); }              /* 102 */
PORT(8c125b80, 240000) { on_ground_then(c, 1, 0x8C32A684u); }              /* 125 */
PORT(8c12a9e0, 240000) { on_ground_then(c, 0, 0x8C32B278u); }              /* 193 */
PORT(8c12aa40, 240000) { on_ground_then(c, 0, 0x8C32B280u); }              /* 198 */
PORT(8c125be0, 250000) {                                                   /* 100 */
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->character;
    if (R0 == GORO) {
        port_call(c, 0x8C0B3760u);
        if (LEAVE) return;
    }
    hits_ground(c);
    if (!LEAVE) play_then(c, 0x8C32A68Cu);
}

/* ---- blows in a row ------------------------------------------------------------------------------------------------------------------- */

static void third_pushes(kr_ctx *c) { spend(ROUTINE); state_clear(8); edge_pushes_back_from(c, 3); }
PORT(8c125ee0, 64000) { third_pushes(c); }
static void next_of_row(kr_ctx *c, int goro_falls, uint32_t address) {
    spend(ROUTINE);
    one_blow_less();
    state_clear(8);
    F0 = SELF->damage;
    int falls = !(0.2f > F0);
    if (!falls && goro_falls) {
        R0 = SELF->character;
        falls = R0 == GORO;
    }
    if (falls) {
        falls_hard(c);
        return;
    }
    third_pushes(c);
    if (!LEAVE) do_script(c, address);
}
PORT(8c125f20, 65000) { next_of_row(c, 1, 0x8C32A6ECu); }                  /* 32 */
PORT(8c125fe0, 65000) { next_of_row(c, 0, 0x8C32A700u); }                  /* 33 */
PORT(8c1260a0, 100) { script(c, 0x8C32A714u); }                            /* 36 */
PORT(8c1260c0, 150000) {                                                   /* 129 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) in_the_air_too(c);
    else do_script(c, 0x8C32A73Cu);
}
PORT(8c126140, 20000) { spend(ROUTINE); drop_weapon(c); if (LEAVE) return; doing(0x100A); do_script(c, 0x8C32A764u); }  /* 130 */
PORT(8c1261a0, 20000) { drops(c, 0x8C32A794u); }                           /* 128 */
PORT(8c1261e0, 20000) {                                                    /* 70 */
    spend(ROUTINE);
    hurts_less(0.6f);
    fighter_stand(AR6);
    drop_weapon(c);
    if (!LEAVE) do_script(c, 0x8C32A7B8u);
}
static void up_and_down(kr_ctx *c) {            /* he and object AR4, by F6 */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        process_return(c);
        return;
    }
    float by = step ? F6 : -F6;
    OBJECT(AR6)->position.y = OBJECT(AR6)->position.y + by;
    OBJECT(AR4)->position.y = F0 = OBJECT(AR4)->position.y + by;
    process_sleep(3, 0x8C126380u, step + 1);
}
PORT(8c126380, 100) { up_and_down(c); }
PORT(8c126260, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 10;
        break;
    case 1:
        if (!--R5) {
            process_sleep(15, 0x8C126260u, 2);
            return;
        }
        spend(50);
        break;
    default:
        move_over(c);
        return;
    }
    F6 = 0.08f;
    process_call(c, up_and_down, 0x8C126260u, 1);
}
PORT(8c1264c0, 290000) {                                                   /* 124 */
    spend(ROUTINE);
    blocks_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) thrown_high(c);
    else do_script(c, 0x8C32A7D4u);
}
PORT(8c126a00, 100000) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, landing, 0x8C126A00u, 1);
}
PORT(8c126be0, 20000) { spend(ROUTINE); set_hook(SLIDE); drop_weapon(c); if (!LEAVE) do_script(c, 0x8C32A7FCu); }    /* 66 */
static void drops_and_slides(kr_ctx *c, uint32_t address) {
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    set_hook(SLIDE);
    do_script(c, address);
}
PORT(8c126c40, 20000) { drops_and_slides(c, 0x8C32A82Cu); }                /* 65 */
PORT(8c126ca0, 20000) { drops(c, 0x8C32A85Cu); }                           /* 169 */
PORT(8c126ce0, 120000) { spend(ROUTINE); play_from_list(c, SOUNDS_2, R0 = 92); if (!LEAVE) drops(c, 0x8C32A888u); }  /* 64, 69, 73-76 */
PORT(8c126d20, 20000) { drops(c, 0x8C32A888u); }                           /* 68 */
PORT(8c126d60, 20000) { drops_and_slides(c, 0x8C32A8A8u); }                /* 101 */
PORT(8c129ea0, 20000) { drops_and_slides(c, 0x8C32AC18u); }                /* 167 */
PORT(8c126dc0, 130000) {                                                   /* 168 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    he_in_air();
    if (FLAGS & CARRY) {
        ground_shakes(c);
        return;
    }
    set_hook(SLIDE);
    do_script(c, 0x8C32A8CCu);
}
PORT(8c127c80, 300) {                                                      /* 214 */
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C316324u) = R0 = 120;
    both_same_way();
    slides();
    do_script(c, 0x8C32A968u);
}
PORT(8c127ce0, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        starts_as(c, 0x0014CFEB);
        process_call(c, play_from_first, 0x8C127CE0u, 1);
        return;
    }
    AR1 = own_animations();
    R0 = 0;
    object_animate(AR6, AR1, 0);
    fighter_stand(AR6);
    next_move(c);
}

/* ---- dizzy, held, waiting ---------------------------------------------------------------------------------------------------------------- */

PORT(8c127e20, 200) { spend(ROUTINE); state_set(8); do_script(c, 0x8C32A98Cu); }                         /* 71 */
static void dizzy_1008(kr_ctx *c) {
    spend(ROUTINE);
    state_set(8);
    doing(0x1008);
    fighter_stand(AR6);
    do_script(c, 0x8C32A9A4u);
}
PORT(8c127f20, 300) { dizzy_1008(c); }
PORT(8c127e60, 300) {                                                      /* 72: once he is near, or stands */
    spend(ROUTINE);
    if (step_now()) {
        F0 = OBJECT(AR6)->velocity.x;
        F1 = OBJECT(AR6)->velocity.z + F0;
        if (F1 == 0.0f || !((F0 = apart) > 0.8f)) {
            dizzy_1008(c);
            return;
        }
        spend(35);
    }
    process_sleep(1, 0x8C127E60u, 1);
}
PORT(8c127fa0, 100000) {                           /* until the other one is down, but not for ever */
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 64;
    } else {
        opponent_in_air();
        if ((FLAGS & CARRY) || !--R5) {
            move_over(c);
            return;
        }
        spend(27);
    }
    process_sleep(1, 0x8C127FA0u, 1);
}
PORT(8c128100, 200) { spend(ROUTINE); set_hook(SLIDE); state_set(4); do_script(c, 0x8C32A9B4u); }        /* 209 */
static void can_be_hit(void) { spend(ROUTINE); state_clear(4); state_clear(1); }
PORT(8c1282c0, 100) { (void)c; can_be_hit(); }
PORT(8c128160, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_sleep(8, 0x8C128160u, 1);
        return;
    case 1:
        R0 = SELF->spare[WAS_DOING];
        if (R0 == 266) can_be_hit();
        if (R0 == 267) can_be_hit();
        process_sleep(5, 0x8C128160u, 2);
        return;
    case 2:
        process_sleep(1, 0x8C128160u, 3);
        return;
    default:
        port_call(c, 0x8C1367A0u);
        if (FLAGS & CARRY) {
            opponent_in_air();
            if (FLAGS & CARRY) {
                spend(38);
                process_sleep(1, 0x8C128160u, 3);
                return;
            }
        }
        move_over(c);
    }
}
PORT(8c128300, 100000) {                                                   /* 207 */
    spend(ROUTINE);
    if (step_now()) {
        next_move(c);
        return;
    }
    R0 = own_animations();
    OBJECT(AR6)->animation = R0;
    OBJECT(AR6)->frame = (int32_t)R0;              /* so it is; the picture is set again before it is shown */
    AR0 = AR6;
    object_start(AR6);
    process_sleep(40, 0x8C128300u, 1);
}

/* While the other one does R4, he stays as he is, and a routine (AR4) may be called every frame. */
static void is_free(kr_ctx *c) {
    spend(ROUTINE);
    clear_hook();
    he_in_air();
    if (FLAGS & CARRY) do_script(c, 0x8C32A9C4u);
    else next_move(c);
}
PORT(8c128740, 100000) { is_free(c); }
static void held_while(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        uint32_t r4 = R4;
        if (AR4) {
            port_call(c, AR4);
            if (LEAVE) return;
        }
        R4 = r4;
        if (!R4) {
            is_free(c);
            return;
        }
        AR0 = SELF->opponent_process;
        R0 = VIEW(struct process, AR0)->doing;
        if (R0 != R4) {
            is_free(c);
            return;
        }
        spend(56);
    }
    process_sleep(1, 0x8C128640u, 1);
}
PORT(8c128640, 110000) { held_while(c); }
PORT(8c128580, 700) { spend(ROUTINE); R4 = 1281; AR4 = 0; held_while(c); }  /* 208 */
static void held_by_that(kr_ctx *c) { spend(ROUTINE); AR4 = 0; held_while(c); }
PORT(8c128620, 700) { held_by_that(c); }                                   /* 212 */
PORT(8c1285c0, 800) { spend(ROUTINE); AR0 = SELF->opponent_process; R4 = VIEW(struct process, AR0)->doing; held_by_that(c); }        /* 88, 215 */
PORT(8c1283e0, 20000) {                                                    /* 87 */
    spend(ROUTINE);
    drop_weapon(c);
    if (LEAVE) return;
    face_opponent();
    SELF->spare[3] = R0 = 1;
    animation_waits(0x0014CF2B);
    R4 = 513;
    AR4 = 0x8C128480u;
    held_while(c);
}
static void strangled_picture(kr_ctx *c) {
    spend(ROUTINE);
    frame_play(c);
    if (LEAVE || !(FLAGS & CARRY)) return;
    R0 = 4;
    OBJECT(AR6)->frame = 4;
}
PORT(8c128520, 9500) { strangled_picture(c); }
PORT(8c128480, 130000) {                           /* and blood every eighth frame */
    spend(ROUTINE);
    int32_t left = (int32_t)SELF->spare[3] - 1;
    R0 = left ? (uint32_t)left : 8;
    SELF->spare[3] = R0;
    if (!left) {
        R0 = 15;
        bleed(c);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_3, R0 = 5);
        if (LEAVE) return;
    }
    strangled_picture(c);
}
PORT(8c1287c0, 20000) {                                                    /* 164 */
    spend(ROUTINE);
    doing(0x1014);
    drop_weapon(c);
    if (LEAVE) return;
    fighter_stand(AR6);
    slides();
    do_script(c, 0x8C32A9F0u);
}

/* Whirled round the other one, on a spiral outwards: F7 is the angle, F6 how far away. */
#define WHIRLED 0x8C128840u
static void on_spiral(void) {
    spend(ROUTINE);
    float angle = F2;
    F1 = cosine_of(F2);
    sine_of(F2);
    F1 = F1 * F5;
    F0 = F0 * F5;
    F0 = F4 + F0;
    F1 = F3 + F1;
    F2 = angle;
}
PORT(8c128d00, 300) { (void)c; on_spiral(); }
static void whirl(void) {
    spend(ROUTINE);
    finish_timer = R0 = 2;
    F5 = F6;
    F2 = F7;
    F3 = OBJECT(AR5)->position.x;
    F4 = OBJECT(AR5)->position.z;
    on_spiral();
    OBJECT(AR6)->position.x = F1;
    OBJECT(AR6)->position.z = F0;
    F7 = F7 + 0.3f;
    F6 = F6 + 0.01f;
    if (F6 > 3.0f) F6 = 5.0f;
}
PORT(8c128c00, 400) { (void)c; whirl(); }
static float out_from_middle(void) {               /* the direction from the other one to the middle of the arena */
    F2 = -OBJECT(AR5)->position.x;
    F3 = -OBJECT(AR5)->position.z;
    return direction_of(F2, F3);
}
PORT(8c128840, 120000) {                                                   /* 98 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        drop_weapon(c);
        if (LEAVE) return;
        R0 = 5;
        play_voice(c);
        if (LEAVE) return;
        doing(0x100D);
        state_set(0x80);
        animation_runs(0x0014CDAB);
        AR5 = SELF->opponent;
        F0 = OBJECT(AR5)->position.x;
        F1 = OBJECT(AR5)->position.z;
        F2 = OBJECT(AR6)->position.x - F0;
        F3 = OBJECT(AR6)->position.z - F1;
        F7 = direction_of(F2, F3);
        F6 = 0.5f;
        break;
    case 1:
        whirl();
        F0 = OBJECT(AR6)->position.y - 0.01f;
        if (-2.8f > F0) F0 = -2.8f;
        OBJECT(AR6)->position.y = F0;
        opponent_doing();
        if (R0 != 0x1000) {
            process_sleep(1, WHIRLED, 2);
            return;
        }
        spend(55);
        break;
    case 2:                                        /* let go when that throws him to the middle */
        whirl();
        out_from_middle();
        R1 = R0;
        F0 = angle_wrap_r0(F7);
        F0 = F0 - F1;
        if (0.0f > F0) F0 = -F0;
        if (F0 > 0.31f) {
            spend(127);
            process_sleep(1, WHIRLED, 2);
            return;
        }
        F2 = out_from_middle();
        F5 = F6;
        F3 = OBJECT(AR5)->position.x;
        F4 = OBJECT(AR5)->position.z;
        on_spiral();
        OBJECT(AR6)->position.x = F1;
        OBJECT(AR6)->position.z = F0;
        state_clear(0x80);
        process_sleep(1, WHIRLED, 3);
        return;
    default:
        face_opponent();
        do_script(c, 0x8C32AA28u);
        return;
    }
    process_sleep(1, WHIRLED, 1);
}

/* ---- lifted -------------------------------------------------------------------------------------------------------------------------------- */

PORT(8c129100, 9600) {
    spend(ROUTINE);
    show_last_picture(c, 0x0014CFDC);
    if (!LEAVE) do_script(c, 0x8C32AA54u);
}
#define HANGS 0x8C1291C0u
static void falls_slowly(kr_ctx *c) {
    spend(ROUTINE);
    OBJECT(AR6)->fall = F0 = 0.002f;
    stack_push(HANGS);
    wait_to_fall(c);
}
PORT(8c129160, 200) { falls_slowly(c); }
PORT(8c129150, 200) { falls_slowly(c); }
PORT(8c1291c0, 100000) {                           /* a little down, and up again */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_sleep(8, HANGS, 1);
        return;
    case 1:
        play_from_list(c, SOUNDS_2, R0 = 64);
        if (LEAVE) return;
        OBJECT(AR6)->fall = F0 = -0.002f;
        process_call(c, wait_until_rising, HANGS, 2);
        return;
    case 2:
        process_sleep(8, HANGS, 3);
        return;
    default:
        process_return(c);
    }
}
#define LIFTED 0x8C128DC0u
PORT(8c128dc0, 120000) {                                                   /* 92 */
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        drop_weapon(c);
        if (LEAVE) return;
        doing(0x1001);
        R0 = 5;
        play_voice(c);
        if (LEAVE) return;
        animation_runs(0x0014CDAB);
        port_call(c, 0x8C077740u);
        if (LEAVE) return;
        OBJECT(AR6)->fall = F0 = -0.01f;
        process_sleep(10, LIFTED, 1);
        return;
    case 1:
        OBJECT(AR6)->fall = F0 = 0.0f;
        R5 = 20;
        process_sleep(1, LIFTED, 2);
        return;
    case 2:
        OBJECT(AR6)->velocity.y = F0 = OBJECT(AR6)->velocity.y * 0.9f;
        if (--R5) {
            spend(37);
            process_sleep(1, LIFTED, 2);
            return;
        }
        play_from_list(c, SOUNDS_2, R0 = 64);
        if (LEAVE) return;
        break;
    case 3:
    case 4:
    case 5:
        break;
    default:
        doing(0x1002);
        OBJECT(AR6)->fall = F0 = 0.05f;
        stack_push(0x8C129100u);
        wait_to_land(c);
        return;
    }
    process_call(c, falls_slowly, LIFTED, step < 3 ? 3 : step + 1);
}
PORT(8c129340, 200) {                                                      /* 97 */
    spend(ROUTINE);
    if (!step_now()) {
        doing(0x1002);
        OBJECT(AR6)->fall = F0 = -0.07f;
        process_sleep(4, 0x8C129340u, 1);
        return;
    }
    OBJECT(AR6)->fall = F0 = 0.06f;
    stack_push(0x8C129420u);
    wait_to_land(c);
}
PORT(8c129420, 9600) {
    spend(ROUTINE);
    show_last_picture(c, 0x0014CFDC);
    if (LEAVE) return;
    one_blow_more();
    do_script(c, 0x8C32AA60u);
}
PORT(8c129480, 100) { script(c, 0x8C32AA94u); }                            /* 157 */
static void bleeds(kr_ctx *c, uint32_t how) {
    spend(ROUTINE);
    R0 = how;
    bleed(c);
    if (!LEAVE) script(c, 0x8C32AAA8u);
}
PORT(8c1294a0, 30000) { bleeds(c, 15); }                                   /* 163 */
PORT(8c1294e0, 30000) { bleeds(c, 9); }                                    /* 93 */
PORT(8c129520, 100) { script(c, 0x8C32AAA8u); }
PORT(8c129540, 100) { script(c, 0x8C32AAB8u); }                            /* 94 */
PORT(8c129560, 100000) {                                                   /* 161 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_call(c, play_from_here, 0x8C129560u, 1);
        return;
    case 1:
        sway();
        process_sleep(64, 0x8C129560u, 2);
        return;
    default:
        next_move(c);
    }
}

/* Flung out of the picture, towards the camera. */
static void to_camera(kr_ctx *c) {
    spend(ROUTINE);
    F5 = 0.3f;
    AR5 = the_camera;
    port_call(c, 0x8C139960u);
}
PORT(8c129a00, 200) { to_camera(c); }
PORT(8c129680, 130000) {                                                   /* 47 */
    spend(ROUTINE);
    if (!pushes_and_drops(c)) return;
    state_set(0x40);
    R0 = 161;
    opponent_reacts(c);
    if (LEAVE) return;
    to_camera(c);
    if (!LEAVE) do_script(c, 0x8C32AAD0u);
}
static void cries(kr_ctx *c, uint32_t address) { play_some(c, VOICE_018); if (!LEAVE) do_script(c, address); }
static void stands_and_cries(kr_ctx *c) { spend(ROUTINE); fighter_stand(AR6); cries(c, 0x8C32AB00u); }
PORT(8c1298a0, 100000) { spend(ROUTINE); cries(c, 0x8C32AAE8u); }
PORT(8c1299a0, 100000) { stands_and_cries(c); }
PORT(8c129720, 110000) {
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 20;
        process_sleep(1, 0x8C129720u, 1);
        return;
    }
    uint32_t left = R5;
    to_camera(c);
    R5 = left - 1;
    if (R5) {
        F0 = OBJECT(AR6)->velocity.x;
        if (F0 == 0.0f) {
            F1 = OBJECT(AR6)->velocity.z;
            if (F1 == 0.0f) {
                stands_and_cries(c);
                return;
            }
        }
        AR5 = the_camera;
        const struct vector *me = &OBJECT(AR6)->position, *it = &OBJECT(AR5)->position;
        F0 = me->x;
        F1 = me->z;
        F2 = it->x - F0;
        F3 = it->z - F1;
        F2 = F2 * F2;
        F3 = F3 * F3 + F2;
        if (F3 > 8.0f) {
            spend(111);
            process_sleep(1, 0x8C129720u, 1);
            return;
        }
    }
    spend(ROUTINE);
    cries(c, 0x8C32AAE8u);
}
PORT(8c1298e0, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        OBJECT(AR6)->velocity.y = F0 = 0.05f;
        process_sleep(40, 0x8C1298E0u, 1);
        return;
    }
    fighter_stand(AR6);
    next_move(c);
}

static void bleeding(kr_ctx *c) { drops(c, 0x8C32AB1Cu); }
PORT(8c129b40, 20000) { bleeding(c); }
PORT(8c129a40, 120000) {                                                   /* 121 */
    spend(ROUTINE);
    edge_pushes_back(c);
    if (LEAVE) return;
    R0 = 9;
    bleed(c);
    if (LEAVE) return;
    hurts_less(0.4f);
    bleeding(c);
}
static void bleeding_at_edge(kr_ctx *c) { spend(ROUTINE); edge_pushes_back(c); if (!LEAVE) bleeding(c); }
PORT(8c129b00, 90000) { bleeding_at_edge(c); }                             /* 95 */
PORT(8c129ac0, 120000) { spend(ROUTINE); R0 = 0; bleed(c); if (!LEAVE) bleeding_at_edge(c); }            /* 138 */
PORT(8c129b80, 20000) { drops(c, 0x8C32AB5Cu); }                           /* 84 */
PORT(8c129bc0, 130000) {                           /* as long as the other one does 518 */
    spend(ROUTINE);
    if (step_now()) {
        opponent_doing();
        if (R0 != 518) {
            is_free(c);
            return;
        }
        spend(84);
    }
    R0 = 14;
    bleed(c);
    if (LEAVE) return;
    animation_waits(0x0014CF2B);
    R0 = 4;
    OBJECT(AR6)->frame = 4;
    process_call(c, play_from_here, 0x8C129BC0u, 1);
}
PORT(8c129d00, 300) { spend(ROUTINE); face_opponent(); do_script(c, 0x8C32AB6Cu); }                      /* 82 */
PORT(8c129d40, 200) {                              /* a hook: he falls when the other one lets go of him */
    spend(ROUTINE);
    int first = AR6 == fighter_1;
    AR0 = first ? fighter_1_process : fighter_2_process;
    AR1 = first ? fighter_2_process : fighter_1_process;
    R0 = VIEW(struct process, AR1)->doing;
    if (R0 == 514) return;
    clear_hook();
    AR1 = 0x8C125780u;
    spend(ROUTINE);
    process_restart();
    (void)c;
}
PORT(8c129e40, 90000) { pushes_drops(c, 0x8C32ABD0u); }                    /* 127 */
PORT(8c12a300, 21000) {                                                    /* 172 */
    spend(ROUTINE);
    object_start(AR6);
    drop_weapon(c);
    if (LEAVE) return;
    spend(ROUTINE);
    OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
    wait_forever();
}

/* ---- what the last blow does to him ------------------------------------------------------------------------------------------------------------ */

PORT(8c11eea0, 1000) {                                                     /* 176 */
    spend(ROUTINE);
    turn_over();
    GLOBAL(uint32_t, 0x8C316328u) = R0 = 600;
    animation_runs(0x0014D270);
    AR1 = the_camera;
    F0 = OBJECT(AR1)->position.y += 1.5f;
    AR1 += offsetof(struct object, position) / 4;
    F1 = 0.2f;
    F2 = 0.001f;
    port_call(c, 0x8C10D9C0u);
    if (LEAVE) return;
    AR1 = the_camera;
    F0 = OBJECT(AR1)->position.y -= 1.5f;
    wait_forever();
}
static void five_at_once(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    controller_shakes(c, 4);
    process_start(0x8C0CD500u, 615);
    process_start(0x8C0CD740u, 615);
    process_start(0x8C0CD980u, 615);
    process_start(0x8C0CD860u, 615);
    process_start(0x8C0CE120u, 615);
    process_sleep(160, 0x8C12A8C0u, 1);
}
PORT(8c12a8c0, 60000) { five_at_once(c); }
static void six_at_once(kr_ctx *c) { spend(ROUTINE); process_start(0x8C0CE2C0u, 615); five_at_once(c); }
PORT(8c12a9a0, 70000) { six_at_once(c); }
PORT(8c11efa0, 70000) {                                                    /* 177 */
    spend(ROUTINE);
    if (step_now()) {
        wait_forever();
        return;
    }
    AR4 = AR6;
    AR5 = SELF->opponent;
    process_call(c, six_at_once, 0x8C11EFA0u, 1);
}
PORT(8c11f0a0, 30000) {                                                    /* 178 */
    spend(ROUTINE);
    AR4 = AR6;
    port_call(c, 0x8C0D3120u);
    if (LEAVE) return;
    AR6 = AR4;
    AR5 = AR6;
    process_start_as_this(0x8C0D7B80u);
    do_script(c, 0x8C32AC98u);
}
PORT(8c11f120, 9000) { spend(ROUTINE); process_start(0x8C0FA200u, 38); do_script(c, 0x8C32ACC8u); }      /* 179 */
static void looks_away(void) {
    spend(ROUTINE);
    OBJECT(AR6)->flags &= ~(uint32_t)MIRRORED;
    spend(ROUTINE);
    direction_to_opponent();
    F2 = F4;
    F3 = F5;
    direction_of(F2, F3);
    OBJECT(AR6)->angles.y = F0 = F0 - 1.57f;
}
PORT(8c11f340, 500) { (void)c; looks_away(); }
PORT(8c11f160, 1000) {                                                     /* 180 */
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(28, 0x8C11F160u, 1);
        return;
    }
    controller_shakes(c, 2);
    looks_away();
    do_script(c, 0x8C32ACE4u);
}
/* His pieces fly off one after the other: a list of numbers, meshes and routines for each. */
#define PIECES 0x8C11F6C0u
static void pieces(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) AR5 = 0x000CAB95u;
    if (!(AR5 & 3)) controller_shakes(c, 0);
    R4 = *VIEW(uint32_t, AR5++);
    if (!R4) {
        process_return(c);
        return;
    }
    R5 = *VIEW(uint32_t, AR5++);
    AR2 = *VIEW(uint32_t, AR5++);
    R2 = 0;
    spend(ROUTINE);
    process_create(AR2);
    process_sleep(5, PIECES, 1);
}
PORT(8c11f6c0, 9000) { pieces(c); }
static void is_bones(kr_ctx *c) {                  /* another object takes his place */
    spend(ROUTINE);
    AR5 = AR6;
    fighter_stop(AR6);
    port_call(c, 0x8C084E40u);
    if (LEAVE) return;
    AR1 = REF(0x8C3162F8u);
    AR0 = AR5 == fighter_1 ? REF(0x8C3162F4u) : AR1;
    *EDIT(ref, AR0) = AR6;
}
PORT(8c11f620, 100000) { is_bones(c); }
static void to_pieces(kr_ctx *c, int stops, uint32_t routine, uint32_t address) {
    spend(ROUTINE);
    if (!step_now()) {
        R6 = *(const uint32_t *)&OBJECT(AR6)->velocity.x;
        R7 = *(const uint32_t *)&OBJECT(AR6)->velocity.z;
        if (stops) fighter_stop(AR6);
        process_call(c, pieces, routine, 1);
        return;
    }
    is_bones(c);
    if (!LEAVE) do_script(c, address);
}
PORT(8c11f200, 100000) { to_pieces(c, 1, 0x8C11F200u, 0x8C32AD20u); }
PORT(8c11f420, 100000) { to_pieces(c, 0, 0x8C11F420u, 0x8C32ACFCu); }
PORT(8c11f3c0, 20000) {                                                    /* 181 */
    spend(ROUTINE);
    looks_away();
    process_start(0x8C11F7E0u, 38);
    process_start(0x8C11F880u, 38);
    do_script(c, 0x8C32AD28u);
}
PORT(8c11f520, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        controller_shakes(c, 3);
        GLOBAL(uint32_t, 0x8C21FD6Cu) = R0 = 1;
        R2 = 61;
        play_numbered(c);
        if (LEAVE) return;
        F0 = OBJECT(AR6)->position.y -= 0.08f;
        process_sleep(60, 0x8C11F520u, 1);
        return;
    }
    AR0 = the_camera;
    OBJECT(AR0)->velocity.y = F0 = -0.01f;
    wait_forever();
}
PORT(8c11f7e0, 800) {                              /* he shivers up and down */
    spend(ROUTINE);
    if (!step_now()) {
        controller_shakes(c, 2);
        F6 = -0.03f;
    }
    OBJECT(AR6)->velocity.y = F6;
    F6 = -F6;
    process_sleep(5, 0x8C11F7E0u, 1);
}
PORT(8c11f880, 100000) {                           /* a sound, three times */
    spend(ROUTINE);
    if (!step_now()) {
        R5 = 3;
    } else {
        if (!--R5) {
            wait_forever();
            return;
        }
        spend(32);
    }
    play_from_list(c, SOUNDS_2, R0 = 63);
    if (!LEAVE) process_sleep(59, 0x8C11F880u, 1);
}
/* A part of his (R4), with another mesh, is an object of its own for a while. */
static void flies_off(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        object_free_quietly(AR6);
        process_end();
        return;
    }
    play_some(c, 0x8C32BFC8u);
    if (LEAVE) return;
    F6 = F6 * 10.0f;
    F7 = F7 * 10.0f;
    OBJECT(AR6)->velocity.x = F6;
    OBJECT(AR6)->velocity.z = F7;
    OBJECT(AR6)->spin.z = F0 = 0.1f;
    process_sleep(45, 0x8C11FB40u, 1);
}
PORT(8c11fb40, 100000) { flies_off(c); }
PORT(8c11f940, 200000) {
    spend(ROUTINE);
    R0 = R4;
    port_call(c, 0x8C06AD20u);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        process_end();
        return;
    }
    ref piece = AR0;
    AR0 = part_with(AR6, R0 = R4);
    R0 = R5;
    part_set_mesh(AR0, R0);
    AR5 = AR0;
    while ((R0 = *VIEW(uint32_t, AR5))) {          /* what hangs from it */
        AR0 = R0;
        part_free(AR0, AR6);
        spend(19);
    }
    AR6 = piece;
    flies_off(c);
}
PORT(8c11fa60, 200000) {
    spend(ROUTINE);
    R0 = R4;
    port_call(c, 0x8C06AFC0u);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        process_end();
        return;
    }
    ref piece = AR0;
    AR0 = part_with(AR6, R0 = R4);
    R0 = R5;
    part_set_mesh(AR0, R0);
    AR6 = piece;
    flies_off(c);
}

PORT(8c12aaa0, 100) { script(c, 0x8C32B288u); }                            /* 203 */
PORT(8c12aac0, 1000) {
    spend(ROUTINE);
    if (!step_now()) {
        port_call(c, 0x8C149F20u);
        go_towards(F0 = 0.02f);
        process_sleep(1, 0x8C12AAC0u, 1);
        return;
    }
    F0 = apart;
    if (F0 > 0.8f) {
        spend(24);
        process_sleep(1, 0x8C12AAC0u, 1);
        return;
    }
    OBJECT(AR6)->velocity.x = 0.0f;
    OBJECT(AR6)->velocity.z = 0.0f;
    process_end();
}
PORT(8c12aba0, 30000) {                                                    /* 194 */
    spend(ROUTINE);
    if (!step_now()) {
        drop_weapon(c);
        if (LEAVE) return;
        animation_runs(0x00156384);
        state_set(0x80);
        process_start(0x8C12AAC0u, 38);
    } else {
        opponent_doing();
        if (R0 != 278) {
            state_clear(0x80);
            script(c, 0x8C32B2E8u);
            return;
        }
        spend(34);
    }
    process_sleep(1, 0x8C12ABA0u, 1);
}
PORT(8c12aca0, 800) {                              /* he shivers to and fro, while he is held up there */
    spend(ROUTINE);
    if (!step_now()) {
        controller_shakes(c, 2);
        F6 = -0.02f;
    } else {
        AR0 = VIEW(struct process, AR5)->opponent_process;
        R0 = VIEW(struct process, AR0)->doing;
        if (R0 == 279) {
            spend(58);
        } else {
            F0 = OBJECT(AR6)->position.y;
            if (!(F0 > -2.8f)) {
                process_end();
                return;
            }
            spend(69);
        }
    }
    OBJECT(AR6)->velocity.x = F6;
    OBJECT(AR6)->velocity.z = F6;
    F6 = -F6;
    process_sleep(5, 0x8C12ACA0u, 1);
}
#define HELD_UP 0x8C12ADC0u
PORT(8c12adc0, 30000) {                                                    /* 195 */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        drop_weapon(c);
        if (LEAVE) return;
        animation_runs(0x00156396);
        state_set(0x80);
        process_sleep(8, HELD_UP, 1);
        return;
    case 1:
        AR5 = AR7;
        process_start(0x8C12ACA0u, 38);
        animation_runs(0x00156399);
        leap(-0.0f, -0.01f, 0.0f);
        process_sleep(1, HELD_UP, 2);
        return;
    case 2:
        opponent_doing();
        if (R0 == 279) {
            spend(27);
            process_sleep(1, HELD_UP, 2);
            return;
        }
        F0 = OBJECT(AR6)->position.y;
        if (F0 > -2.8f) {
            spend(42);
            process_sleep(1, HELD_UP, 2);
            return;
        }
        OBJECT(AR6)->velocity.x = 0.0f;
        OBJECT(AR6)->velocity.z = 0.0f;
        leap(-0.025f, -0.0f, 0.0f);
        AR4 = 32;
        AR5 = 0;
        F6 = -0.02f;
        break;
    }
    OBJECT(AR6)->velocity.y = F6;                  /* up and down, and then he drops */
    if ((int32_t)++AR5 > 3) {
        F6 = -F6;
        AR5 = 0;
    }
    if (--AR4) {
        process_sleep(1, HELD_UP, 3);
        return;
    }
    OBJECT(AR6)->velocity.y = 0.0f;
    OBJECT(AR6)->fall = F0 = 0.06f;
    show_last_picture(c, 0x0014CFDC);
    if (!LEAVE) do_script(c, 0x8C32B2A4u);
}
PORT(8c12b020, 200) { freed(c, 0x8C32B2C0u); }                             /* 196 */
PORT(8c12b0e0, 100) { script(c, 0x8C32B2E8u); }                            /* 199 */
PORT(8c12b100, 100) { script(c, 0x8C32B318u); }
PORT(8c12b120, 100) { script(c, 0x8C32B348u); }
PORT(8c12b140, 20000) { drops(c, 0x8C32B370u); }                           /* 200 */
PORT(8c12b180, 20000) { drops(c, 0x8C32B3BCu); }                           /* 201 */
PORT(8c12b1c0, 90000) { spend(ROUTINE); one_blow_more(); if (pushes_and_drops(c)) do_script(c, 0x8C32B408u); }       /* 206 */
PORT(8c12b220, 20000) { drops(c, 0x8C32B454u); }                           /* 204 */
