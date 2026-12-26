/* Process-driven button repeat for the arcade ladder and the initials wheel.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* The wheel and the ladder each supply eight mask/action pairs. An
 * action gets a fresh process on the press, then every thirteen frames.
 * A release needs four clear samples to count. */
#define edge_timers GLOBAL(ref, 0x8C31B38Cu)        /* press and release for each button */
#define key_timers  GLOBAL(ref, 0x8C31B390u)        /* next repeat */
#define keys_shown  GLOBAL(ref, 0x8C31B394u)
#define keys_down   GLOBAL(ref, 0x8C31B398u)
#define counter(base, i) (*EDIT(uint32_t, (base) + (i)))

enum { KEY_COUNT = 8, REPEAT = 12, RELEASE = 3 };

static void keys_reset(void) {
    spend(ROUTINE + (KEY_COUNT - 1) * (22 + 14 * 3));
    for (int i = 0; i < KEY_COUNT; i++) {
        counter(edge_timers, 2 * i) = 0;
        counter(edge_timers, 2 * i + 1) = RELEASE;
        counter(key_timers, i) = REPEAT;
        counter(keys_shown, i) = 0;
        counter(keys_down, i) = 0;
    }
    R0 = 0;
    RC = UINT32_MAX;
}
PORT(8c0953c0, 472) { keys_reset(); c->r[0] = 0x8C000000u; }

static void key_reset(void) {
    spend(ROUTINE);
    counter(AR4, IR1) = REPEAT;
    counter(AR3, IR0) = 0;
    counter(AR3, IR0 + 1) = R0 = RELEASE;
}
PORT(8c094780, 24) { key_reset(); c->r[0] = 0x8C000000u | (ADDRESS(AR3) & 0x03FFFFFFu); }

static void key_action(void) {
    registers_aside();
    AR2 = *VIEW(uint32_t, AR1 + ++IR0);
    R2 = 17;
    spend(ROUTINE);
    process_create(AR2);
    if (!LEAVE) registers_back();
}

static void key_down(void) {
    R0 = counter(AR6, IR1);
    if (R0) {
        R0 = --counter(AR4, IR1);
        if ((int32_t)R0 >= 0) return;
        counter(AR4, IR1) = R0 = REPEAT;
        spend(55);
    } else {
        R0 = counter(AR3, IR0) - 1;
        if ((int32_t)R0 >= 0) {
            counter(AR3, IR0) = R0;
            ++IR0;
            counter(AR3, IR0) = RELEASE;
            counter(AR4, IR1) = R0 = REPEAT;
            return;
        }
        counter(AR5, IR1) = counter(AR6, IR1) = R0 = 1;
        key_reset();
    }
    key_action();
}

static void key_up(void) {
    R0 = counter(AR6, IR1);
    if (!R0) return;
    R0 = counter(AR3, IR0 + 1) - 1;
    if ((int32_t)R0 >= 0) {
        counter(AR3, IR0 + 1) = R0;
        counter(AR3, IR0) = 0;
        counter(AR4, IR1) = R0 = REPEAT;
    } else {
        counter(AR5, IR1) = counter(AR6, IR1) = R0 = 0;
        key_reset();
    }
}

PORT(8c094440, 85000) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        AR1 = AR6;
        keys_reset();
        AR3 = edge_timers;
        AR4 = key_timers;
        AR5 = keys_shown;
        AR6 = keys_down;
    } else {
        registers_back();
        if (LEAVE) return;
        spend(293);
    }

    IR1 = KEY_COUNT - 1;
    do {
        IR0 = 2 * IR1;
        R3 = *VIEW(uint32_t, AR1 + IR0);
        read_buttons();
        if (LEAVE) return;
        REGISTER(0x8C2F3100u) = R3 & R0;
        if (R3 & R0) key_down();
        else key_up();
        if (LEAVE) return;
        if (IR1) spend(257);
    } while (IR1--);
    registers_aside();
    if (!LEAVE) process_sleep(1, 0x8C094440u, 1);
}

static ref take_pointer(void) {
    spend(ROUTINE);
    AR0 = --SELF->stack;
    return *VIEW(ref, AR0);
}

/* Sleep until any of the three input words changes, including a release. */
PORT(8c094fa0, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_push(AR4);
        process_push(AR5);
        process_push(AR6);
        read_buttons();
        if (LEAVE) return;
        AR4 = R0;
        AR5 = R1;
        AR6 = R2;
    } else {
        read_buttons();
        if (LEAVE) return;
        if (R0 != AR4 || R1 != AR5 || R2 != AR6) {
            AR6 = take_pointer();
            AR5 = take_pointer();
            AR4 = take_pointer();
            process_return(c);
            return;
        }
        spend(42);
    }
    process_sleep(1, 0x8C094FA0u, 1);
}
