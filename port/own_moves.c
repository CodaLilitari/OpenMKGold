/* States a fighter can be put into by number (STATES, moves.c) that only some of the characters have a use for.
 *
 * Whose they are is to be seen in what they do, or in the lists the computer chooses its moves from (0x8C31DE00 on).
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "scenes.h"

/* ---- Scorpion's fire ----------------------------------------------------------------------------------------------- */

enum { BREATHES_FIRE = 277 };
PORT(8c0f8180, 100) { spend(ROUTINE); doing(BREATHES_FIRE); do_script(c, 0x8C32625Cu); }

#define FIRE_STRIKES 0x8C0F85A0u
PORT(8c0f85a0, 200000) {                            /* for 30 frames, unless he does something else before that */
    spend(ROUTINE);
    if (!step_now()) {
        missile_begins();
        R5 = 30;
    } else if (!--R5) {
        process_end();
        return;
    } else {
        spend(71);
    }
    uint32_t frames = R5;
    R0 = 30;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    R5 = frames;
    if (!(FLAGS & CARRY)) {
        R0 = VIEW(struct process, AR4)->doing;
        if (R0 == BREATHES_FIRE) {
            process_sleep(1, FIRE_STRIKES, 1);
            return;
        }
    }
    process_end();
}
static void fire_strikes(void) {
    process_start(FIRE_STRIKES, 114);
    EDIT(struct process, AR0)->ar4 = AR7;
}
#define FIRE 0x8C0F81E0u
PORT(8c0f81e0, 100000) {                           /* faster if the opponent does not block low (guess: bit 4 of his state) */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R0 = 15;
        scene_sound(c);
        if (LEAVE) return;
        breathes_fire();
        AR0 = SELF->opponent;
        R1 = VIEW(struct object, AR0)->state;
        if (R1 & 4) {
            R5 = 16;
            process_call(c, play_until, FIRE, 1);
        } else {
            R5 = 18;
            process_call(c, play_faster_until, FIRE, 3);
        }
        return;
    case 1:
        fire_strikes();
        R5 = 28;
        process_call(c, play_until, FIRE, 2);
        return;
    case 3:
        fire_strikes();
        R5 = 28;
        process_call(c, play_faster_until, FIRE, 4);
        return;
    }
    mouth_closed();
    do_script(c, 0x8C32628Cu);
}
PORT(8c0f8480, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        mask_on();
        process_call(c, play_from_next, 0x8C0F8480u, 1);
    } else if (step == 1) {
        move_over(c);
    } else {
        process_sleep(1, 0x8C0F8480u, 2);
    }
}

/* ---- Cage's blow below the belt -------------------------------------------------------------------------------------- */

#define LOW_BLOW 0x8C0F86C0u
static void in_vain(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: process_sleep(20, 0x8C0F8B00u, 1); return;
    case 1: process_call(c, play_back_from_here, 0x8C0F8B00u, 2); return;
    default: move_over(c);
    }
}
PORT(8c0f8b00, 100000) { in_vain(c); }
PORT(8c0f86c0, 200000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing(272);
        play_from_list(c, SOUNDS_2, R0 = 9);
        if (LEAVE) return;
        animation_waits(0x0014D210);
        R5 = 5;
        process_call(c, play_from_first_until, LOW_BLOW, 1);
        return;
    case 1:
        AR0 = SELF->opponent_process;
        R0 = VIEW(struct process, AR0)->character;
        if (R0 == NOOB_SAIBOT) R0 = REIKO;
        if (R0 != TANYA && R0 != SONYA && R0 != KITANA && R0 != MILEENA) {
            opponent_doing();
            if (R0 != 0x1014) {
                R5 = 11;
                process_call(c, play_until, LOW_BLOW, 2);
                return;
            }
        }
        in_vain(c);
        return;
    case 2:
        R5 = 3;
        break;
    case 3:
        frame_go_next(c);
        if (LEAVE) return;
        if (!--R5) goto done;
        spend(106);
        break;
    case 4:
        R5 = 14;
        process_call(c, play_until, LOW_BLOW, 5);
        return;
    default:                                       /* some times up and down */
        if (!--R4) {
            do_script(c, 0x8C326298u);
            return;
        }
        spend(111);
        goto again;
    }
    uint32_t frames = R5;
    R0 = 27;
    try_blow(c, BLOWS_4);
    if (LEAVE) return;
    R5 = frames;
    if (!(FLAGS & CARRY)) {
        process_sleep(1, LOW_BLOW, 3);
        return;
    }
done:;
    uint32_t times = R7 == 1 ? 12 : 5;
    doing(0x100E);
    state_set(8);
    R4 = times;
again:
    R5 = 12;
    process_call(c, play_back_until, LOW_BLOW, 4);
}

/* ---- Jax's blow on the ground ------------------------------------------------------------------------------------------ */

#define GROUND_BLOW 0x8C0F8C00u
PORT(8c0f8c00, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing(257);
        animation_waits(0x0014CED7);
        R5 = 15;
        process_call(c, play_until_fast, GROUND_BLOW, 1);
        return;
    case 1:
        spend(ROUTINE);
        process_start(0x8C075260u, 139);
        R5 = 35;
        process_call(c, play_until, GROUND_BLOW, 2);
        return;
    case 2:
        spend(ROUTINE);
        process_start(0x8C074E60u, 138);
        play_from_list(c, SOUNDS_2, R0 = 80);
        if (LEAVE) return;
        shake(R4 = 3);
        opponent_in_air();
        if (!(FLAGS & CARRY)) {
            F0 = 0.14f;
            take_health(c);
            if (LEAVE) return;
            R0 = 136;
            opponent_reacts(c);
            if (LEAVE) return;
        }
        R5 = 38;
        process_call(c, play_until, GROUND_BLOW, 3);
        return;
    case 3:
        R4 = 10;                                   /* he trembles */
        break;
    case 4:
        frame_go(c, R5 = 38);
        if (!LEAVE) process_sleep(1, GROUND_BLOW, 5);
        return;
    case 5:
        if (--R4) {
            spend(50);
            break;
        }
        process_call(c, play_from_here, GROUND_BLOW, 6);
        return;
    default:
        move_over(c);
        return;
    }
    frame_go(c, R5 = 37);
    if (!LEAVE) process_sleep(1, GROUND_BLOW, 4);
}

/* ---- a step to the side ----------------------------------------------------------------------------------------------- */

#define side_wanted_1 GLOBAL(uint32_t, 0x8C3375B0u)        /* which side, if the player of the fighter has asked for one: 1 or 2 */
#define side_wanted_2 GLOBAL(uint32_t, 0x8C3375B4u)
static void side_step(kr_ctx *c) {
    enum { ONE_SIDE = 0x000C9DE7, OTHER_SIDE = 0x000C9DEB };       /* how fast, for go_four_ways */
    spend(ROUTINE);
    play_from_list(c, SOUNDS_2, R0 = 82);
    if (LEAVE) return;
    happens_now(10);
    uint32_t wanted;
    if (AR7 == fighter_1_process && (wanted = side_wanted_1)) {
        AR3 = wanted == 1 ? OTHER_SIDE : ONE_SIDE;
        side_wanted_1 = 0;
    } else if (AR7 == fighter_2_process && (wanted = side_wanted_2)) {
        AR3 = wanted == 1 ? OTHER_SIDE : ONE_SIDE;
        side_wanted_2 = 0;
    } else {
        AR2 = ONE_SIDE;
        AR3 = OTHER_SIDE;
        R5 = 0;
        test_down_held();
        if (FLAGS & CARRY) {
            R5 = 1;
            AR3 = AR2;
        }
    }
    AR0 = AR3;
    go_four_ways();
    animation_waits(0x0014D117);
    opponent_in_air();
    if (FLAGS & CARRY) {
        spend(ROUTINE);
        speed_up(F0 = 0.3f);
    }
    if (R5) play_from_first(c);
    else play_back(c);
}
PORT(8c0f9060, 200000) { side_step(c); }
PORT(8c0f9040, 200000) { spend(ROUTINE); side_step(c); }
PORT(8c0f9240, 200) { (void)c; spend(ROUTINE); speed_up(F0 = 0.3f); }
PORT(8c0f8f80, 300000) {
    spend(ROUTINE);
    if (step_now()) next_move(c);
    else process_call(c, side_step, 0x8C0F8F80u, 1);
}

/* ---- the weapon out of the other's hand --------------------------------------------------------------------------------- */

#define DISARMS 0x8C0F9AC0u
PORT(8c0f9ac0, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        doing(1025);
        play_from_list(c, SOUNDS_2, R0 = 37);
        if (LEAVE) return;
        animation_waits(0x0014CDA8);
        R5 = 10;
        process_call(c, play_from_first_until, DISARMS, 1);
        return;
    case 1:
        AR0 = SELF->opponent_process;
        R0 = VIEW(struct process, AR0)->weapon;
        if (!R0) break;
        R0 = SELF->weapon;
        if (R0) break;
        R0 = 11;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (!(FLAGS & CARRY) || R7 == 1) break;
        R5 = 30;
        process_sleep(1, DISARMS, 2);
        return;
    case 2:                                        /* he waits for it to fly past him */
        process_find_id(R0 = 112);
        if (FLAGS & ZERO) break;
        AR1 = VIEW(struct process, AR0)->ar6;
        AR2 = SELF->opponent;
        if (AR2 != AR1) break;
        ref flies = AR0;
        AR4 = VIEW(struct process, AR0)->ar4;
        F0 = OBJECT(AR6)->position.x;
        F1 = OBJECT(AR6)->position.z;
        F2 = OBJECT(AR4)->position.x;
        F3 = OBJECT(AR4)->position.z;
        F2 = F2 - F0;
        F3 = F3 - F1;
        F2 = F2 * F2;
        F3 = F3 * F3;
        F2 = F3 + F2;
        if (0.5f > F2) {
            AR2 = flies;
            process_stop();
            AR0 = AR4;
            take_weapon(c);
        } else if (--R5) {
            spend(136);
            process_sleep(1, DISARMS, 2);
            return;
        }
        if (!LEAVE) move_over(c);
        return;
    case 3:
        process_sleep(32, DISARMS, 4);
        return;
    case 4:
        fighter_stop(AR6);
        process_sleep(16, DISARMS, 5);
        return;
    default:
        move_over(c);
        return;
    }
    fighter_stop(AR6);
    process_call(c, play_from_here, DISARMS, 3);
}
PORT(8c0f9ec0, 200000) {                           /* with a weapon in his hand (guess: he ducks with it) */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        AR0 = SELF->weapon;
        R0 = *VIEW(uint32_t, AR0);
        if (R0 == 220) {
            spend(ROUTINE);
            R4 = 0x20012;
            do_move(c);
            return;
        }
        doing(0x2006);
        animation_waits(0x0014D006);
        process_call(c, play_three, 0x8C0F9EC0u, 1);
        return;
    case 1:
        state_clear(8);
        process_call(c, play_from_here, 0x8C0F9EC0u, 2);
        return;
    default:
        ducked_at_once(c);
    }
}

/* ---- somebody else --------------------------------------------------------------------------------------------------------- */

static void say_name(kr_ctx *c, uint32_t character) {      /* the announcer */
    R2 = GLOBAL(uint32_t, 0x8C3262A0u + 4 * character);
    play_numbered(c);
}
static void read_both(kr_ctx *c) {                 /* what belongs to the two characters, from the disc */
    c->r[4] = VIEW(struct process, fighter_1_process)->character;
    c->r[5] = VIEW(struct process, fighter_2_process)->character;
    port_call(c, 0x8C060220u);
}
static void music_goes_on(kr_ctx *c) { port_call(c, 0x8C05FE40u); }

/* He becomes another character. We know of nothing in the game that asks for one of these. */
static void becomes(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        SELF->character = R0;
        GLOBAL(uint32_t, 0x8C326318u) = R0;
    }
    read_both(c);
    music_goes_on(c);
    say_name(c, R0);
    happens_now(5);
    next_move(c);
}
PORT(8c0f99e0, 100000) { becomes(c); }
PORT(8c0f9820, 100000) { spend(ROUTINE); R0 = SCORPION; becomes(c); }
PORT(8c0f9840, 100000) { spend(ROUTINE); R0 = RAIDEN; becomes(c); }
PORT(8c0f9860, 100000) { spend(ROUTINE); R0 = SONYA; becomes(c); }
PORT(8c0f9880, 100000) { spend(ROUTINE); R0 = LIU_KANG; becomes(c); }
PORT(8c0f98a0, 100000) { spend(ROUTINE); R0 = SUB_ZERO; becomes(c); }
PORT(8c0f98c0, 100000) { spend(ROUTINE); R0 = FUJIN; becomes(c); }
PORT(8c0f98e0, 100000) { spend(ROUTINE); R0 = REIKO; becomes(c); }
PORT(8c0f9900, 100000) { spend(ROUTINE); R0 = JAREK; becomes(c); }
PORT(8c0f9920, 100000) { spend(ROUTINE); R0 = QUAN_CHI; becomes(c); }
PORT(8c0f9940, 100000) { spend(ROUTINE); R0 = TANYA; becomes(c); }
PORT(8c0f9960, 100000) { spend(ROUTINE); R0 = REPTILE; becomes(c); }
PORT(8c0f9980, 100000) { spend(ROUTINE); R0 = JAX; becomes(c); }
PORT(8c0f99a0, 100000) { spend(ROUTINE); R0 = CAGE; becomes(c); }
PORT(8c0f99c0, 100000) { spend(ROUTINE); R0 = KAI; becomes(c); }
PORT(8c104820, 100000) { spend(ROUTINE); R0 = KITANA; becomes(c); }
PORT(8c104840, 100000) { spend(ROUTINE); R0 = MILEENA; becomes(c); }
PORT(8c104860, 100000) { spend(ROUTINE); R0 = KUNG_LAO; becomes(c); }
PORT(8c104880, 100000) { spend(ROUTINE); R0 = CYRAX; becomes(c); }
PORT(8c1048a0, 100000) { spend(ROUTINE); R0 = BARAKA; becomes(c); }

PORT(8c0f9660, 300000) {                           /* he glows, and turns to the other side */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        glow_add(0x8000);
        glow_from(AR6);
        light_rises();
        R5 = 40;
        process_call(c, play_until, 0x8C0F9660u, 1);
        return;
    case 1:
        R0 = OBJECT(AR6)->flags ^= HIDDEN;
        process_call(c, play_from_next, 0x8C0F9660u, 2);
        return;
    default:
        next_move(c);
    }
}

/* Fights in pairs: whoever has lost makes room for the other one of his pair, who comes in with a leap. */
#define partner_1 GLOBAL(ref, 0x8C3162FCu)
#define partner_2 GLOBAL(ref, 0x8C316300u)
#define partner_character_1 GLOBAL(uint32_t, 0x8C3162B8u)
#define partner_character_2 GLOBAL(uint32_t, 0x8C3162C0u)
#define NEXT_OF_PAIR 0x8C0F9280u
PORT(8c0f9280, 400000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        self->weapon = R0 = 0;
        process_sleep(4, NEXT_OF_PAIR, 1);
        return;
    }
    if (step == 1) {
        AR6 = AR5;
        if (AR5 != partner_1) {
            GLOBAL(uint32_t, 0x8C32891Cu) = 0;
            AR3 = fighter_2;
            fighter_2_process = AR7;
            fighter_2 = AR5;
            partner_2 = 0;
            R1 = character_2 = partner_character_2;
            R0 = 2;
            AR0 = fighter_1_process;
            AR1 = fighter_1;
        } else {
            GLOBAL(uint32_t, 0x8C328918u) = 0;
            AR3 = fighter_1;
            fighter_1_process = AR7;
            fighter_1 = AR5;
            partner_1 = 0;
            R1 = character_1 = partner_character_1;
            R0 = 1;
            AR0 = fighter_2_process;
            AR1 = fighter_2;
        }
        self->character = R1;
        self->opponent_process = AR0;
        self->opponent = AR1;
        struct object *he = OBJECT(AR6);
        he->kind = R0;
        EDIT(struct process, self->opponent_process)->opponent = AR6;
        EDIT(struct process, self->opponent_process)->opponent_process = AR7;
        F1 = self->number[12];
        he->position.x = self->number[11];
        he->position.z = F1;
        he->position.y = F0 = -3.5f;
        port_call(c, 0x8C10F2C0u);                 /* the pictures beside the bars */
        if (LEAVE) return;
        fighter_free(c);
        if (LEAVE) return;
        fighter_ready();
        state_set(0x40);
        process_sleep(40, NEXT_OF_PAIR, 2);
        return;
    }
    read_both(c);
    R2 = 0x1B58;
    play_numbered(c);
    R2 = 210;
    play_numbered(c);
    R2 = 185;
    play_numbered(c);
    wanted_begin(c);
    music_goes_on(c);
    R0 = self->character;
    if (R0 != GORO && R0 != NOOB_SAIBOT) say_name(c, R0);
    spend(ROUTINE);
    OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
    state_clear(0x40);
    F0 = 0.009f;
    F1 = 0.01f;
    hop_back(c);
}

/* ---- he hangs in the air --------------------------------------------------------------------------------------------------- */

#define HANGS 0x8C0FA380u
static void sinks(kr_ctx *c) {
    spend(ROUTINE);
    OBJECT(AR6)->fall = F0 = 0.002f;
    stack_push(HANGS);
    wait_to_fall(c);
}
PORT(8c0fa320, 5000) { sinks(c); }
PORT(8c0fa380, 5000) {                             /* slowly down and up again */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(10, HANGS, 1);
    } else if (step == 1) {
        OBJECT(AR6)->fall = F0 = -0.002f;
        process_call(c, wait_until_rising, HANGS, 2);
    } else if (step == 2) {
        process_sleep(10, HANGS, 3);
    } else {
        sinks(c);
    }
}
PORT(8c0fa200, 5000) {                             /* first he is carried up */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        OBJECT(AR6)->fall = F0 = -0.01f;
        process_sleep(1, 0x8C0FA200u, 1);
        return;
    }
    if (step == 1) {
        R5 = 10;
    } else {
        F0 = OBJECT(AR6)->fall;
        F1 = 0.001f;
        OBJECT(AR6)->fall = F0 = F0 + F1;
        if (!--R5) {
            sinks(c);
            return;
        }
        spend(37);
    }
    process_sleep(1, 0x8C0FA200u, 2);
}

/* ---- Baraka's blades, Kitana's fan ------------------------------------------------------------------------------------------ */

PORT(8c103e00, 300000) {
    spend(ROUTINE);
    doing(278);
    blades_out(c);
    if (!LEAVE) do_script(c, 0x8C327834u);
}
/* He turns and turns with the blades out, for 129 frames at most: seven pictures of an animation of nineteen (0 to 18). */
#define BLADE_SPIN 0x8C103F20u
static void next_of_spin(kr_ctx *c) {
    port_call(c, 0x8C068F40u);
    if (LEAVE) return;
    R0 = (uint32_t)OBJECT(AR6)->frame + 1;
    if ((int32_t)R0 > 18) R0 = 0;
    OBJECT(AR6)->frame = (int32_t)R0;
}
static int spins_on(void) {
    R0 = --SELF->spare[4];
    return (int32_t)R0 >= 0;
}
static void spin_over(kr_ctx *c) {
    blades_in();
    do_script(c, 0x8C32784Cu);
}
PORT(8c103f20, 300000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        SELF->spare[4] = 128;
        SELF->spare[3] = 0;
        AR4 = 1;
        break;
    case 1:
        next_of_spin(c);
        if (LEAVE) return;
        R0 = 36;
        try_blow(c, BLOWS_4);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            if (R7 == 1) {
                step = 2;                          /* blocked: he only turns on */
                break;
            }
            AR4 = 7;
            F6 = 0.8f;
            goto cuts;
        }
        if (!spins_on()) {
            spin_over(c);
            return;
        }
        spend(98);
        step = 0;
        break;
    case 2:
        next_of_spin(c);
        if (LEAVE) return;
        if (!spins_on()) {
            spin_over(c);
            return;
        }
        spend(75);
        break;
    default:
        if (!spins_on()) {
            spin_over(c);
            return;
        }
        spend(73);
    cuts:
        AR1 = 160;
        AR2 = 3;
        AR3 = 5;
        tears(c);
        next_of_spin(c);
        process_sleep(1, BLADE_SPIN, 3);
        return;
    }
    AR1 = 1;
    AR2 = 2;
    AR3 = 7;
    tears(c);
    process_sleep(1, BLADE_SPIN, step ? 2 : 1);
}

PORT(8c104260, 300000) { spend(ROUTINE); blades_out(c); if (!LEAVE) do_script(c, 0x8C327874u); }
PORT(8c1042a0, 300000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R4 = 3;
        R5 = 38;
        process_call(c, may_hit, 0x8C1042A0u, 1);
        return;
    case 1: process_call(c, play_from_next, 0x8C1042A0u, 2); return;
    default:
        blades_in();
        move_over(c);
    }
}
#define FAN_BLOW 0x8C104400u
PORT(8c104400, 300000) {
    enum { FAN = 0x0015C163, FAN_ITS_SIZE = 0x0015C4EF };      /* the second is a guess */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        animation_waits(0x00156372);
        AR1 = FAN;
        AR2 = FAN_ITS_SIZE;
        into_right_hand();
        play_from_list(c, SOUNDS_2, R0 = 29);
        if (LEAVE) return;
        R5 = 16;
        process_call(c, play_until_fast, FAN_BLOW, 1);
        return;
    case 1:
        AR1 = FAN;
        AR2 = FAN_ITS_SIZE;
        R4 = 3;
        R5 = 38;
        process_call(c, may_hit, FAN_BLOW, 2);
        return;
    case 2: process_call(c, play_from_next, FAN_BLOW, 3); return;
    default:
        lets_copies_go();
        move_over(c);
    }
}
PORT(8c104760, 300000) {
    spend(ROUTINE);
    if (step_now()) move_over(c);
    else process_call(c, landing, 0x8C104760u, 1);
}
