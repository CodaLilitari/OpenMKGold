/* The continue camera, circular offsets and the ring of dust kicked up by a fighter.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* F7 follows the descending point of view. Use the rounded angle left
 * by cosine_of for the second lookup, as the camera does each frame. */
PORT(8c093260, 72) {
    (void)c;
    spend(ROUTINE);
    const float right_angle = 1.5707963705062866f;
    const float base = F2;
    const uint32_t saved = R0;
    float tilt = -((F7 - F6) + right_angle);
    float y = cosine_of(tilt) * F3;
    float z = base + F3 * sine_of(F2);
    struct object *camera = OBJECT(the_camera);
    F7 = -tilt - right_angle;
    camera->position.y = y;
    camera->position.z = z;
    camera->angles.x = -F7;
    F2 = base;
    R0 = saved;
}

/* Another form of on_circle in best.c uses the library's trig functions.
 * Their wrappers preserve the other seven registers around them. */
static void point_component(kr_ctx *c, uint32_t routine) {
    spend(3 * ROUTINE);
    port_call(c, routine);
}
PORT(8c0935a0, 500) { point_component(c, 0x8C087DC0u); }
PORT(8c0935e0, 500) { point_component(c, 0x8C087D80u); }
PORT(8c0934e0, 1024) {
    spend(ROUTINE);
    point_component(c, 0x8C087DC0u);
    if (LEAVE) return;
    F1 = F0;
    point_component(c, 0x8C087D80u);
    if (LEAVE) return;
    F1 = F4 + F1 * F5;
    F0 = F3 + F0 * F5;
}

PORT(8c093640, 101000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(30, 0x8C093640u, 1);
        return;
    }
    port_call(c, 0x8C1301E0u);
    if (!LEAVE) process_end();
}

/* The object itself is the first puff. Each of up to seven particles
 * places another copy, relative to the first, a little above the floor. */
static void dust_ring(kr_ctx *c) {
    R0 = OBJECT(AR6)->kind = 610;
    R0 = 1;
    motion_with(R0);
    struct motion *motion = MOTION(AR1);
    motion->flags |= SIZED;
    motion->size = 0.5f;

    F2 = 0;
    F3 = SELF->number[0];
    F4 = SELF->number[1];
    F5 = 0.75f;
    port_call(c, 0x8C093420u);
    if (LEAVE) return;
    F6 = F0;
    F7 = F1;
    struct object *dust = OBJECT(AR6);
    dust->position = (struct vector){F6, 0.0f, F7};
    AR0 = dust->parts;
    PART(AR0)->angles.x = 0.75f;
    R0 = 7;
    spend(ROUTINE);
    part_add_particles(AR0, R0);
    if (!(FLAGS & ZERO)) {
        RC = R0 - 1;
        AR1 = scratch_a;
        while ((int32_t)RC >= 0) {
            F2 += 0.7853900194168091f;
            port_call(c, 0x8C093420u);
            if (LEAVE) return;
            F1 -= F7;
            *EDIT(struct vector, AR1) = (struct vector){F0 - F6, -0.2f, F1};
            F0 = -0.2f;
            particle_place(AR0, AR1);
            AR0 = VIEW(struct particle, AR0)->next;
            if ((int32_t)--RC >= 0) spend(59);
        }
    }
    AR0 = AR6;
    R0 = 255;
    object_plain();
    spend(ROUTINE);
    list_append(list_7174, AR0);
}

PORT(8c093720, 90000) {
    spend(2 * ROUTINE);
    never_busy();
    if (!LEAVE && (FLAGS & ZERO) && object_from_script_at(c, REF(0x8C31B4ACu), 0x8C09375Eu))
        dust_ring(c);
    if (!LEAVE) process_end();
}
