/* Particles: a part drawn many times over, once for each of them. Sparks, drops and dust are made this way.
 *
 * All of them are on one chain at first. A part that needs some takes them from there and gives them back when it goes.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { PARTICLES = 800, PARTICLE_WORDS = sizeof(struct particle) / 4 };
#define PARTICLE(r)      EDIT(struct particle, r)
#define spare_particles  GLOBAL(ref, 0x8C32FFDCu)
#define particles_in_use GLOBAL(int32_t, 0x8C335760u)

/* ---- the chain of spare ones ------------------------------------------------------------------------ */

#define FIRST_PARTICLE 0x000CBFF8u
void particles_init(void) {
    spend(ROUTINE);
    particles_in_use = 0;
    *EDIT(int32_t, scratch_a) = -PARTICLE_WORDS;
    ref after = 0;
    for (int i = PARTICLES - 1; i >= 0; i--) {
        ref particle = FIRST_PARTICLE + (ref)i * PARTICLE_WORDS;
        PARTICLE(particle)->next = after;
        after = particle;
        if (i < PARTICLES - 1 && i) spend(22);
    }
    AR0 = FIRST_PARTICLE;
    AR1 = scratch_a;
    RC = 0xFFFFFFFFu;
    IR0 = (uint32_t)-PARTICLE_WORDS;
    spare_particles = R0 = FIRST_PARTICLE;
}

/* Takes that many, or as many as there are: from AR0 to AR1, and R0 says how many. */
static void particles_take(uint32_t wanted) {
    spend(ROUTINE);
    uint32_t taken = 0;
    ref particle = AR0 = spare_particles;
    while (particle) {
        particles_in_use++;
        AR1 = particle;
        struct particle *p = PARTICLE(particle);
        p->position = p->velocity = (struct vector){0, 0, 0};
        particle = p->next;
        if (++taken == wanted) {
            p->next = 0;
            break;
        }
        if (particle) spend(37);
    }
    if (taken) spare_particles = particle;
    R0 = taken;
    set_flag(ZERO, !taken);
}

/* Gives a part that many more. AR0 is the first of them, with zero set if there were none. */
void part_add_particles(ref part, uint32_t wanted) {
    spend(ROUTINE);
    uint32_t kept = AR1;
    particles_take(wanted);
    if (R0) {
        PARTICLE(AR1)->next = PART(part)->particles;
        PART(part)->particles = AR0;
    }
    AR1 = kept;
    set_flag(ZERO, !AR0);
}

void part_free_particles(ref part) {
    spend(ROUTINE);
    ref first = PART(part)->particles;
    R0 = first;
    if (!first) return;
    ref last = first;
    for (;;) {
        particles_in_use--;
        ref next = PARTICLE(last)->next;
        if (!next) break;
        last = next;
        spend(15);
    }
    PARTICLE(last)->next = spare_particles;
    spare_particles = R0 = first;
}

/* ---- moving them ------------------------------------------------------------------------------------- */

/* One frame for the particles of a part. They stand still while the game is paused. */
void part_step_particles(ref part) {
    spend(ROUTINE);
    if (paused_by) return;
    R0 = PART(part)->particles;
    while (R0) {
        struct particle *p = PARTICLE(R0);
        p->position.x += p->velocity.x;
        p->position.y += p->velocity.y;
        p->position.z += p->velocity.z;
        R0 = p->next;
        if (R0) spend(28);
    }
}

void particle_place(ref particle, ref at) {
    spend(ROUTINE);
    PARTICLE(particle)->position = *VIEW(struct vector, at);
    R0 = VIEW(uint32_t, at)[2];
}

void particle_throw(ref particle, ref velocity) {
    spend(ROUTINE);
    PARTICLE(particle)->velocity = *VIEW(struct vector, velocity);
    R0 = VIEW(uint32_t, velocity)[2];
}

/* A number from -limit up to limit. With no limit nothing is drawn. */
static float somewhere(float limit) { return F0 = limit == 0.0f ? limit : random_around(limit); }

/* Puts each particle from AR0 on somewhere in a box around the middle of the part. */
void particles_scatter(ref box) {
    spend(ROUTINE);
    const struct vector *limit = VIEW(struct vector, box);
    R0 = AR0;
    while (AR0) {
        struct particle *p = PARTICLE(AR0);
        p->position.x = somewhere(limit->x);
        p->position.y = somewhere(limit->y);
        p->position.z = somewhere(limit->z);
        AR0 = R0 = p->next;
        if (AR0) spend(65);
    }
}

/* What else is done to those from AR0 on: they are moved by the vector AR1, or put at the height 0. */
void particles_carry(void) {
    spend(ROUTINE);
    R1 = AR0;
    while (AR0) {
        struct particle *p = PARTICLE(AR0);
        const struct vector *by = VIEW(struct vector, AR1);
        p->position.x = by->x + p->position.x;
        p->position.y = by->y + p->position.y;
        p->position.z = F0 = by->z + p->position.z;
        AR0 = R1 = p->next;
        if (AR0) spend(42);
    }
}
void particles_lie_down(void) {
    spend(ROUTINE);
    R0 = AR0;
    while (AR0) {
        PARTICLE(AR0)->position.y = 0.0f;
        AR0 = PARTICLE(AR0)->next;
        if (AR0) spend(13);
    }
}
void particles_slow(void) {
    spend(ROUTINE);
    R1 = AR0;
    while (AR0) {
        struct particle *p = PARTICLE(AR0);
        const struct vector *times = VIEW(struct vector, AR1);
        p->velocity.x = p->velocity.x * times->x;
        p->velocity.y = p->velocity.y * times->y;
        p->velocity.z = F0 = p->velocity.z * times->z;
        AR0 = p->next;
        if (AR0) spend(41);
    }
}
/* The particle AR1 goes from the part AR0. If that has none, the original forgets what it has on the stack. */
void part_drop_particle(void) {
    spend(ROUTINE);
    stack_push(AR2);
    R0 = PART(AR0)->particles;
    if (!R0) return;
    if (AR1 == R0) {
        PART(AR0)->particles = R0 = PARTICLE(AR1)->next;
    } else {
        for (;; spend(26)) {
            particles_in_use--;
            AR2 = R0;
            R0 = PARTICLE(AR2)->next;
            if (!R0) game_error();
            if (!R0 || AR1 == R0) break;
        }
        if (R0) PARTICLE(AR2)->next = R0 = PARTICLE(AR1)->next;
        else AR1 = 0;
    }
    if (AR1) {
        PARTICLE(AR1)->next = R0 = spare_particles;
        spare_particles = AR1;
    }
    AR2 = stack_pop();
}
void particle_at(void) {
    spend(ROUTINE);
    PARTICLE(AR0)->position = (struct vector){F1, F2, F0 = F3};
}

/* ---- bursts ------------------------------------------------------------------------------------------- */

struct burst {                                     /* how a bunch of particles flies */
    ref script;                                    /* of the part that is drawn */
    uint32_t routine;                              /* of the process that looks after it */
    uint32_t count;
    struct vector box;                             /* where they begin, around the middle */
    struct vector angles, angles_spread;           /* which way they go: this, give or take that */
    struct vector speed, speed_spread;
};

/* Gives each particle from AR0 on a direction and a speed. */
void particles_burst(ref first, ref burst) {
    spend(2 * ROUTINE);
    const struct burst *b = VIEW(struct burst, burst);
    ref speed = scratch_a, angles = scratch_b, facing = scratch_rotation;
    R0 = first;
    for (ref particle = first; particle;) {
        struct vector *v = VECTOR(speed), *a = VECTOR(angles);
        v->x = b->speed.x + somewhere(b->speed_spread.x);
        v->y = b->speed.y + somewhere(b->speed_spread.y);
        v->z = b->speed.z + somewhere(b->speed_spread.z);
        a->x = angle_wrap_r0(b->angles.x + somewhere(b->angles_spread.x));
        a->y = angle_wrap_r0(b->angles.y + somewhere(b->angles_spread.y));
        a->z = angle_wrap_r0(b->angles.z + somewhere(b->angles_spread.z));
        rotation_from_angles(facing, angles);
        rotate(particle + offsetof(struct particle, velocity) / 4, facing, speed);
        R0 = PARTICLE(particle)->next;
        if (!R0) break;
        particle = R0;
        spend(216);
    }
    spend(ROUTINE);
}

/* Where the process AR0 is to set off its bursts: at object AR4, or at the place AR4 points at. */
void process_place(ref process, ref place) {
    spend(ROUTINE);
    EDIT(struct process, process)->place = *VIEW(struct vector, place);
    R0 = VIEW(uint32_t, place)[2];
}
void process_place_at(ref process, ref object) {
    spend(ROUTINE);
    process_place(process, object + offsetof(struct object, position) / 4);
}
void process_place_still(ref process) {
    spend(ROUTINE);
    EDIT(struct process, process)->velocity = (struct vector){0, 0, 0};
    R0 = 0;
}

/* An object goes where the running process says, and as fast. */
static void object_place_by_process(ref object) {
    spend(ROUTINE);
    const struct process *self = VIEW(struct process, AR7);
    OBJECT(object)->position = self->place;
    OBJECT(object)->velocity = self->velocity;
}

/* An object full of particles, placed by the running process, and a process with the id in R4 that looks after it. */
void burst_begin(kr_ctx *c, ref burst) {
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    const struct burst *b = VIEW(struct burst, burst);
    AR3 = burst;
    if (object_from_script_at(c, b->script, 0x8C151C7Eu)) {
        ref object = AR6;
        OBJECT(object)->kind = R4;
        object_place_by_process(object);
        OBJECT(object)->light = effect_light;
        AR2 = b->routine;
        R2 = R4;
        spend(ROUTINE);
        process_create(AR2);
        if (FLAGS & CARRY) {
            object_free_quietly(object);
        } else {
            object_show_world(c, object);
            if (LEAVE) return;
            ref part = AR0 = OBJECT(object)->parts;
            PART(part)->flags |= 0x4000;
            R1 = b->count;
            spend(ROUTINE);
            never_busy();
            R0 = R1;
            if (R1) {
                spend(ROUTINE);
                part_add_particles(part, R1);
                if (AR0) {
                    ref first = AR0;
                    particles_scatter(burst + offsetof(struct burst, box) / 4);
                    particles_burst(first, burst);
                }
            }
        }
    }
    if (LEAVE) return;
    pointers_pop(kept);
}

/* ---- where they stand in the game --------------------------------------------------------------------- */

PORT(8c150da0, 17700) { (void)c; particles_init(); }
PORT(8c150e80, 36000) { (void)c; particles_take(R0); }
PORT(8c150fe0, 36000) { (void)c; part_add_particles(AR0, R0); }
PORT(8c1510e0, 36000) { (void)c; spend(ROUTINE); part_add_particles(AR0, R0); }
PORT(8c151120, 15000) { (void)c; part_free_particles(AR0); }
PORT(8c151300, 6000) { (void)c; part_step_particles(AR0); }
PORT(8c1513a0, 24) { (void)c; particle_place(AR0, AR1); }
PORT(8c151460, 24) { (void)c; particle_throw(AR0, AR1); }
PORT(8c151400, 24) { (void)c; particle_at(); }
PORT(8c151740, 12000) { (void)c; particles_carry(); }
PORT(8c1515a0, 6000) { (void)c; particles_lie_down(); }
PORT(8c1518a0, 12000) { (void)c; particles_slow(); }
PORT(8c1511e0, 9000) { (void)c; part_drop_particle(); }
PORT(8c1514c0, 30000) { (void)c; particles_scatter(AR1); }
PORT(8c151940, 60000) { (void)c; particles_burst(AR0, AR1); }
PORT(8c151bc0, 24) { (void)c; object_place_by_process(AR6); }
PORT(8c06c640, 48) { (void)c; process_place_at(AR0, AR4); }
PORT(8c06c700, 24) { (void)c; process_place(AR0, AR4); }
PORT(8c06c760, 24) { (void)c; process_place_still(AR0); }
PORT(8c151c40, 90000) { burst_begin(c, AR1); }

/* A process that sets off bursts by the script in AR5. Each word has the burst and how many frames to wait after it. */
PORT(8c151e40, 200000) {
    spend(ROUTINE);
    step_now();
    for (;;) {
        uint32_t word = R0 = *VIEW(uint32_t, AR5++);
        if (!word) {
            spend(2 * ROUTINE);
            process_end_self();
            return;
        }
        AR2 = R1 = (uint32_t)((int32_t)word >> 24);
        AR1 = R0 = word & 0xFFFFFF;
        if (AR1) burst_begin(c, AR1);
        if (LEAVE) return;
        if (AR2) break;
        spend(53);
    }
    process_sleep(AR2, 0x8C151E40u, 1);
}
