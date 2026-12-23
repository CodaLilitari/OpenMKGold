/* Projectiles, and what they leave behind: rings, trails and smoke.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* A picture of AR6 that is drawn after the world, sized and turning, by a routine that also changes it. */
static void picture_begin(float size, float spin, uint32_t draw) {
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->flags |= 0x40;
    AR1 = PART(AR0)->motion;
    struct motion *m = MOTION(AR1);
    m->flags |= SIZED | TURNS;
    m->size = size;
    m->spin.z = spin;
    m->shade = 255;
    m->draw = R0 = draw;
    process_end();
}
static void picture_leave_world(void) {
    AR0 = AR6;
    object_leave_list(AR0);
    object_show(list_7174, AR0);
}

/* The purple blast of a projectile that hits: a glow, bursts of particles and two rings. */
void purple_blast(void) {
    spend(ROUTINE);
    glow_add(0xFB43FB);
    glow_from(AR6);
    struct pointers kept = pointers_push();
    AR4 = AR6;
    AR5 = 0x000C2AF2u;
    R4 = 193;
    process_start(0x8C151E40u, 192);
    if (!(FLAGS & CARRY)) {
        process_place_at(AR0, AR4);
        F1 = 0.3f;
        struct vector *velocity = &EDIT(struct process, AR0)->velocity;
        const struct vector *was = &OBJECT(AR4)->velocity;
        velocity->x = was->x * 0.3f;
        velocity->y = was->y * 0.3f;
        velocity->z = F0 = was->z * 0.3f;
    }
    pointers_pop(kept);
}
PORT(8c072100, 8200) { (void)c; purple_blast(); }

/* A ring that grows to a certain size. */
PORT(8c072220, 200) {
    (void)c;
    spend(ROUTINE);
    picture_leave_world();
    picture_begin(0.75f, 0.03f, 0x8C072300u);
}
PORT(8c072300, 6100) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        float size = MOTION(AR1)->size + 0.01f;
        MOTION(AR1)->size = size > 1.2f ? 1.2f : size;
        part_step_particles(AR0);
    }
    part_shade(AR1);
}

/* One that shrinks, spins fast, and goes away from the camera. */
PORT(8c072380, 300) {
    (void)c;
    spend(ROUTINE);
    picture_leave_world();
    camera_forward(0.05f);
    OBJECT(AR6)->velocity.x = F0;
    OBJECT(AR6)->velocity.z = F1;
    picture_begin(0.35f, 2.4f, 0x8C0724A0u);
}
PORT(8c0724a0, 6100) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        MOTION(AR1)->size = MOTION(AR1)->size + -0.01f;
        part_step_particles(AR0);
    }
    part_shade(AR1);
}

/* The purple trail of a projectile: a picture stays behind and fades. */
void purple_trail(kr_ctx *c) {
    spend(2 * ROUTINE);
    never_busy();
    glow_add(0x3E103E);
    glow_from(AR6);
    uint32_t ar4 = AR4, ar6 = AR6;
    AR4 = AR6;
    if (object_from_script(c, 0x000C2AD5u)) {
        struct object *o = OBJECT(AR6);
        o->kind = 66;
        object_go_to(AR6, AR4);
        o->angles.z = random_float(full_turn);
        camera_forward(0.001f);
        o->velocity.x = F0;
        o->velocity.z = F1;
        spend(ROUTINE);
        part_and_motion_with(R0 = 1);
        struct motion *m = MOTION(AR1);
        m->flags |= SIZED;
        m->size = 0.5f;
        m->shade = 255;
        m->draw = R0 = 0x8C076180u;
        AR0 = AR6;
        object_show(list_7174, AR0);
    }
    if (LEAVE) return;
    AR6 = ar6;
    AR4 = ar4;
}
PORT(8c075fa0, 1500) { purple_trail(c); }
PORT(8c076180, 48) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        int32_t shade = (int32_t)MOTION(AR1)->shade - 25;
        MOTION(AR1)->shade = R0 = shade < 0 ? 0 : (uint32_t)shade;
    }
    part_shade(AR1);
}
