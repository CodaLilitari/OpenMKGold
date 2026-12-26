/* Small combat actions, including the ice clone light and the travelling hit test.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* Wait for a press and then its release. Inputs are active low. */
PORT(8c100c60, 100) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(1, 0x8C100C60u, 1);
        return;
    }
    R2 = ~GLOBAL(uint32_t, 0x8C2F3084u);
    REGISTER(0x8C2F3100u) = R2 & 4;
    if (step == 1) {
        if (!(R2 & 4)) spend(19);
        process_sleep(1, 0x8C100C60u, (R2 & 4) ? 2 : 1);
    } else if (R2 & 4) {
        spend(23);
        process_sleep(1, 0x8C100C60u, 2);
    } else {
        process_return(c);
    }
}

/* Shift the origin, leaving the model where it was. */
PORT(8c102840, 24) {
    (void)c;
    spend(ROUTINE);
    struct object *body = OBJECT(AR6);
    AR0 = body->parts;
    PART(AR0)->position.x = F0 + PART(AR0)->position.x;
    body->position.x = F1 = body->position.x - F0;
}

/* Common return for the slow drops. The three launch routines also
 * have a direct path in scenes.c that keeps the caller's two pointers. */
PORT(8c10a1e0, 9100) {
    spend(ROUTINE);
    port_call(c, 0x8C10A460u);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        struct vector *v = &OBJECT(AR6)->velocity;
        v->x *= 0.5f;
        v->y *= 0.5f;
        v->z = F0 = v->z * 0.5f;
    }
    AR6 = stack_pop();
    AR0 = stack_pop();
}

/* One step of the light that circles an ice clone, if a slot was free. */
PORT(8c118ee0, 101000) {
    spend(ROUTINE);
    SELF->local[11] = AR0;
    if (AR4) {
        struct object *light = OBJECT(AR4);
        F2 = SELF->number[12] + 1.5f;
        sine_and_cosine();
        if (LEAVE) return;
        SELF->number[12] = F2;
        light->position.x = F0 * 25.0f;
        light->position.z = F1 = F1 * 25.0f;
        light->brightness = F0 = light->brightness - 0.05f;
    }
    port_go_on(c, 0x8C118FC0u);
}

PORT(8c135180, 24) {
    (void)c;
    spend(ROUTINE);
    (void)stack_pop();
    R0 = stack_pop();
    AR3 = stack_pop();
}

/* Empty callback shared by several move tables. */
PORT(8c1354a0, 24) { (void)c; spend(ROUTINE); }

PORT(8c1354c0, 30000) {
    spend(ROUTINE);
    if (step_now()) return;
    frame_run_new(c);
    if (LEAVE) return;
    F1 = (float)GLOBAL(int32_t, 0x8C3162ECu);
    F2 = (float)GLOBAL(int32_t, 0x8C3162F0u);
    *EDIT(float, AR4) = F1;
    *EDIT(float, AR4 + 1) = F2;
    AR4 += 2;
    AR0 = AR6 == fighter_1 ? fighter_2 : fighter_1;
    struct object *other = OBJECT(AR0);
    other->angles.z = F1 = other->angles.z - 0.29f;
    process_sleep(8, 0x8C1354C0u, 1);
}

/* The first word supplies the airborne branch. The other path is the
 * continuation immediately after the word. */
PORT(8c1355c0, 4000000) {
    spend(ROUTINE);
    AR3 = stack_pop();
    AR2 = *VIEW(uint32_t, AR3);
    ++AR3;
    he_in_air();
    if (!LEAVE) port_call_at(c, (FLAGS & CARRY) ? AR2 : AR3, 0x8C13561Au);
}

static float distance_between(float a, float b) {
    float difference = a - b;
    return difference < 0.0f ? -difference : difference;
}

/* Only test the hit when the opponent is near the line of travel. The
 * original compares the two wrapped headings separately. */
PORT(8c14a2c0, 201000) {
    spend(ROUTINE);
    const uint32_t saved = R0;
    AR0 = SELF->opponent;
    const struct vector *here = &VIEW(struct object, AR6)->position;
    const struct vector *there = &VIEW(struct object, AR0)->position;
    F2 = there->x - here->x;
    F3 = there->z - here->z;
    float heading = direction_of(F2, F3);
    R1 = SELF->unknown70;
    float forward = angle_wrap_r0(heading);
    float reverse = angle_wrap_r0(half_turn + forward);
    R0 = saved;
    if (distance_between(reverse, F1) > 0.1f && distance_between(forward, F1) > 0.1f) {
        FLAGS = (FLAGS & ~(uint32_t)CARRY) | ZERO;
        return;
    }
    try_blow(c, BLOWS_FROM_AFAR);
}
