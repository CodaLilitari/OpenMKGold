/* Particle scripts, the varying size of their bursts and their initial speeds.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* The scheduler also has these three entry points next to the particle store. */
PORT(8c150ba0, 24)     { spend(ROUTINE); port_go_on(c, 0x8C088060u); }
PORT(8c150bc0, 200024) { spend(ROUTINE); port_go_on(c, 0x8C087E00u); }
PORT(8c150c00, 24)     { spend(ROUTINE); R0 &= R1; port_go_on(c, 0x8C088660u); }

/* A signed speed, leaving a gap around zero. Each axis gets its own draw. */
static float outward(float minimum, float maximum) {
    F0 = maximum - minimum;
    F1 = -minimum;
    float draw = random_around(F0);
    if (!(draw < 0.0f)) F1 = minimum;
    return F0 = F1 + draw;
}
PORT(8c151600, 70000) {
    (void)c;
    spend(ROUTINE);
    R0 = AR0;
    while (AR0) {
        struct particle *p = EDIT(struct particle, AR0);
        const struct vector *low = VIEW(struct vector, AR1);
        const struct vector *high = VIEW(struct vector, AR2);
        p->velocity.x = outward(low->x, high->x);
        p->velocity.y = outward(low->y, high->y);
        p->velocity.z = outward(low->z, high->z);
        AR0 = R0 = p->next;
        if (AR0) spend(112);
    }
}

PORT(8c1517e0, 12000) {
    (void)c;
    spend(ROUTINE);
    R1 = AR0;
    while (AR0) {
        struct particle *p = EDIT(struct particle, AR0);
        const struct vector *by = VIEW(struct vector, AR1);
        p->velocity.x += by->x;
        p->velocity.y += by->y;
        p->velocity.z = F0 = p->velocity.z + by->z;
        AR0 = R1 = p->next;
        REGISTER(0x8C2F312Cu) = AR0 != 0;
        if (AR0) spend(46);
    }
}

/* Like burst_begin in particles.c, but the process gives the particle count
 * in R5, overriding the one in the effect's description. */
static void begin_with_count(kr_ctx *c) {
    spend(ROUTINE);
    struct pointers saved = pointers_push();
    AR3 = AR1;
    if (object_from_script_at(c, *VIEW(ref, AR3), 0x8C151F5Eu)) {
        struct object *o = OBJECT(AR6);
        o->kind = R4;
        port_call(c, 0x8C151BC0u);
        o->light = R0 = effect_light;
        AR2 = *VIEW(uint32_t, AR3 + 1);
        R2 = R4;
        spend(ROUTINE);
        process_create(AR2);
        if (LEAVE) return;
        if (FLAGS & CARRY) object_free_quietly(AR6);
        else {
            AR0 = AR6;
            port_call_at(c, 0x8C067780u, 0x8C151FDCu);
            if (LEAVE) return;
            AR0 = o->parts;
            R0 = (PART(AR0)->flags |= 0x4000);
            R1 = R5;
            spend(ROUTINE);
            never_busy();
            if (!(FLAGS & ZERO)) R1 = (R1 + 1) >> 1;
            R0 = R1;
            if (R0) {
                spend(ROUTINE);
                part_add_particles(AR0, R0);
                if (!(FLAGS & ZERO)) {
                    ref first = AR0;
                    AR1 = AR3 + 3;
                    particles_scatter(AR1);
                    AR0 = first;
                    AR1 = AR3;
                    particles_burst(first, AR1);
                }
            }
        }
    }
    if (!LEAVE) pointers_pop(saved);
}
PORT(8c151f20, 400000) { begin_with_count(c); }

/* The high byte gives the delay after the burst. A delay alone is a rest,
 * no delay overlays the next burst, and a completely empty word ends it. */
PORT(8c152120, 4000000) {
    spend(ROUTINE);
    SELF->step = 0;
    for (;;) {
        uint32_t entry = R0 = *VIEW(uint32_t, AR5);
        AR5++;
        if (!entry) {
            spend(2 * ROUTINE);
            process_end_self();
            return;
        }
        AR2 = R1 = (int32_t)entry >> 24;
        AR1 = R0 = entry & 0xFFFFFF;
        if (AR1) {
            begin_with_count(c);
            if (LEAVE) return;
        }
        if (AR2) {
            process_sleep(AR2, 0x8C152120u, 1);
            return;
        }
        spend(53);
    }
}
