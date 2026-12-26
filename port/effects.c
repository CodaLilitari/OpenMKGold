/* Effects: pieces that burn, sparks, rings, trails, smoke, blood and lightning.
 *
 * Most are a picture or a few that a script makes (object_from_script), each a flat piece that is drawn towards the
 * camera. It fades, grows or shrinks either by a routine that is called whenever it is drawn (motion.draw) or by a
 * process of its own. Many carry particles: then the picture is drawn once for each.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"

/* The object is gone, and the process with it. */
void vanish(void) {
    spend(ROUTINE);
    object_free_quietly(AR6);
    process_end();
}
PORT(8c106940, 20000) { (void)c; vanish(); }

/* ---- a part comes off ------------------------------------------------------------------------------------------ */

/* The object AR0 is what the part with the motion AR2 shows. It goes where that part is and is turned the same way. The
 * two pointers below it on the arcade's stack go back into AR2 and AR1. */
static void part_as_object(kr_ctx *c) {
    spend(ROUTINE);
    MOTION(AR2)->flags |= TURNED;
    motions_start_over();
    if (LEAVE) return;
    parts_find_places(c);
    if (LEAVE) return;
    ref was = AR2;
    MOTION(was)->flags &= ~(uint32_t)TURNED;
    OBJECT(AR0)->position = VIEW(struct motion, was)->place;
    AR1 = OBJECT(AR0)->parts;
    R1 = 0x0C000000;                               /* it is drawn by the whole rotation */
    PART(AR1)->flags = R0 = (PART(AR1)->flags & ~0x0F000000u) | R1;
    F0 = PART(AR1)->angles.x = 1.0f;
    AR1 = PART(AR1)->motion;
    MOTION(AR1)->turned = VIEW(struct motion, was)->turned;
    AR1 += offsetof(struct motion, turned) / 4;
    RC = 0;
    object_show_world(c, AR0);
    if (LEAVE) return;
    set_flag(ZERO, !AR0);
    AR2 = stack_pop();
    AR1 = stack_pop();
}
PORT(8c06ae00, 60000) { part_as_object(c); }

/* The same for the part number R0 of object AR6. The first makes a new object, with a hand of only one part for one, the
 * second a whole model. If there is none left, the original forgets what it has on the stack. */
void part_to_object(kr_ctx *c) {
    spend(ROUTINE);
    stack_push(AR1);
    stack_push(AR2);
    part_and_motion_with(R0);
    AR2 = AR1;
    ref ar6 = AR6;
    AR1 = PART(AR0)->mesh;
    object_from_model_numbered(c);
    if (LEAVE) return;
    AR6 = ar6;
    if (FLAGS & ZERO) return;
    part_as_object(c);
}
PORT(8c06ad20, 100000) { part_to_object(c); }
void part_to_model(kr_ctx *c) {
    spend(ROUTINE);
    stack_push(AR1);
    stack_push(AR2);
    part_and_motion_with(R0);
    AR2 = AR1;
    AR1 = PART(AR0)->mesh;
    port_call(c, 0x8C0689E0u);                     /* an object from the model AR1 */
    if (LEAVE || FLAGS & ZERO) return;
    spend(ROUTINE);
    if (object_number_parts(AR0)) object_add_motions(AR0);
    if (FLAGS & ZERO) return;
    part_as_object(c);
}
PORT(8c06afc0, 100000) { part_to_model(c); }

/* Where the game keeps its lists and stores: every pointer to one is set. */
PORT(8c06b080, 24) {
    spend(ROUTINE);
    static const ref lists[] = {                   /* from the_objects on */
        0x000BDC82, 0x000C26AB, 0x000C269F, 0x000C26AE, 0x000C26A7, 0x000C26A3, 0x000C268F, 0x000C26B2, 0x000C26B6, 0x000C26BA,
        0x000BF64A, 0x000C26BE, 0x000C17B0, 0x000C26C1};
    for (uint32_t i = 0; i < sizeof lists / sizeof lists[0]; i++) (&the_objects)[i] = lists[i];
    for (uint32_t i = 0; i < 8; i++) (&GLOBAL(ref, 0x8C2F71D8u))[i] = 0x000BDC5B + i;
    GLOBAL(uint32_t, 0x8C2F71F8u) = 0;
    c->r[0] = 0x000BDC5E;
}

/* ---- more splashes (hits.c) ------------------------------------------------------------------------------------ */

PORT(8c06b740, 24) { c->fr[0] = kr_f_bits(about_length(kr_f(c, 4), kr_f(c, 5))); }

/* Off object AR6 towards the side of the picture that he turns his back to, whatever the camera does. */
static void splash_sideways(void) {
    spend(ROUTINE);
    AR5 = R0;
    process_start(0x8C072DE0u, 47);
    AR7 = AR0;
    AR0 = the_camera;
    F0 = -OBJECT(AR0)->angles.y;
    R1 = OBJECT(AR6)->flags;
    if (OBJECT(AR6)->flags & MIRRORED) F0 = half_turn + F0;
    F2 = angle_wrap_r0(F0);
    AR2 = scratch_rotation;
    rotation_upright_of(AR2);
    AR0 = AR7 + offsetof(struct process, local) / 4;
    AR1 = AR2;
    AR2 = AR5 + 9;                                 /* the splash's velocity */
    rotate(AR0, AR1, AR2);
    AR1 += 7;
}
PORT(8c072ba0, 8100) { (void)c; splash_sideways(); }
PORT(8c06b780, 17000) {
    (void)c;
    spend(ROUTINE);
    R0 = HALVED(0x8C30B064u);
    splash_sideways();
    R0 = HALVED(0x8C30B094u);
    splash_sideways();
}
PORT(8c06b7e0, 8124) { (void)c; spend(ROUTINE); R0 = HALVED(0x8C30AFA4u); splash_sideways(); }
PORT(8c06b820, 8124) { (void)c; splash_with(0x8C30AFD4u); }
PORT(8c06b860, 8124) { (void)c; splash_with(0x8C30B004u); }
PORT(8c06b8e0, 8124) { (void)c; splash_with(0x8C30B0C4u); }
PORT(8c06b960, 8124) { (void)c; splash_with(0x8C30B124u); }
PORT(8c06b9a0, 8124) { (void)c; splash_with(0x8C30B154u); }
PORT(8c06b9e0, 8124) { (void)c; splash_with(0x8C30B184u); }
PORT(8c06ba20, 8124) { (void)c; splash_with(0x8C30B1B4u); }
PORT(8c06ba60, 8124) { (void)c; splash_with(0x8C30B1E4u); }
PORT(8c06baa0, 8124) { (void)c; splash_with(0x8C30B214u); }
PORT(8c06bae0, 8124) { (void)c; splash_with(0x8C30B244u); }
PORT(8c06bb20, 8124) { (void)c; splash_with(0x8C30B274u); }
PORT(8c06bb60, 8124) { (void)c; splash_with(0x8C30B2A4u); }
PORT(8c06bba0, 8124) { (void)c; splash_with(0x8C30B2D4u); }

/* Two flashes at the opponent's hand, a large one towards the camera and a small one behind it. */
static int flash_from_hand(kr_ctx *c, float size) {
    flash_begin(c);
    if (LEAVE || FLAGS & ZERO) return 0;
    AR0 = scratch_a;
    struct object *o = OBJECT(AR6);
    o->velocity = *VIEW(struct vector, AR0);
    o->position = VIEW(struct motion, AR2)->place;
    F0 = o->position.z;
    spend(ROUTINE);
    part_and_motion_with(R0 = 1);
    if (LEAVE) return 0;
    MOTION(AR1)->size = size;
    R0 = 0x000C276D;
    motion_set_script(AR1, R0);
    AR0 = PART(AR0)->children.last;
    AR1 = PART(AR0)->motion;
    MOTION(AR1)->size = size;
    return 1;
}
static void flashes_at_him(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = AR0 = opponent_of(AR6);
    AR4 = AR6;
    motions_start_over();
    if (LEAVE) return;
    motion_with(R0 = 3);
    AR2 = AR1;
    R0 = MOTION(AR2)->flags |= 36;
    MOTION(AR2)->point = (struct vector){0.0f, -0.2f, 0.0f};
    F0 = 0.0f;
    parts_find_places(c);
    if (LEAVE) return;
    AR0 = scratch_a;
    const struct flat *back = &towards[AR6 == fighter_1];
    F1 = back->x;
    F2 = back->z;
    F0 = random_float(0.02f) + 0.02f;
    VECTOR(AR0)->x = F1 = F1 * F0;
    VECTOR(AR0)->z = F2 = F0 * F2;
    VECTOR(AR0)->y = random_around(0.03f);
    if (!flash_from_hand(c, 0.4f)) return;
    camera_forward(-0.015f);
    OBJECT(AR6)->velocity.x = F0 = OBJECT(AR6)->velocity.x + F0;
    OBJECT(AR6)->velocity.z = F1 = OBJECT(AR6)->velocity.z + F1;
    if (!flash_from_hand(c, 0.15f)) return;
    camera_forward(0.01f);
    F3 = 20.0f;
    OBJECT(AR6)->position.x = F4 = OBJECT(AR6)->position.x + F0 * 20.0f;
    OBJECT(AR6)->position.z = F4 = OBJECT(AR6)->position.z + 20.0f * F1;
    OBJECT(AR6)->velocity.x = F0 = OBJECT(AR6)->velocity.x + F0;
    OBJECT(AR6)->velocity.z = F1 = OBJECT(AR6)->velocity.z + F1;
}
PORT(8c06bbe0, 100000) { port_keep_fr12(c, flashes_at_him); }

/* ---- small things ---------------------------------------------------------------------------------------------- */

PORT(8c06c180, 20000) {
    (void)c;
    spend(ROUTINE);
    not_busy();
}
PORT(8c06c1c0, 24) { (void)c; spend(ROUTINE); R0 = MOTION(AR1)->script = 0; }
PORT(8c06c200, 24) { (void)c; spend(ROUTINE); PART(AR0)->flags &= ~(uint32_t)UNSEEN; }
/* Whoever waits for a picture to be done (8c06c2a0) hears that it is. */
PORT(8c06c240, 24) { (void)c; spend(ROUTINE); EDIT(struct process, MOTION(AR1)->shade)->local[20] = R0 = 1; }
PORT(8c06c2a0, 100) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        SELF->local[20] = R0 = 0;
    } else {
        R0 = SELF->local[20];
        if (R0) {
            process_return(c);
            return;
        }
        spend(33);
    }
    process_sleep(1, 0x8C06C2A0u, 1);
}

/* The picture's shade is what the running process has in its third word from now on. */
void shade_from_process(void) {
    spend(ROUTINE);
    struct process *self = SELF;
    self->local[0] = 2;
    self->local[2] = R0 = 255;
    ref motion = PART(OBJECT(AR6)->parts)->motion;
    set_flag(ZERO, !motion);
    if (!motion) return;
    MOTION(motion)->draw = 0;
    MOTION(motion)->shade = R0 = AR7 + offsetof(struct process, local) / 4;
}
PORT(8c06c360, 24) { (void)c; shade_from_process(); }
/* It gets darker by so much. */
void fades(uint32_t by) {
    int32_t left = (int32_t)SELF->local[2] - (int32_t)by;
    SELF->local[2] = R0 = left < 0 ? 0 : (uint32_t)left;
}

/* So far to the side, as the camera sees it. */
static void camera_sideways(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    F3 = -F0;
    AR0 = the_camera;
    F2 = OBJECT(AR0)->angles.y;
    sine_and_cosine();
    F2 = F1 * F3;
    F1 = F3 * F0;
    F0 = -F2;
    AR0 = ar0;
}
PORT(8c06c580, 48) { (void)c; camera_sideways(); }

PORT(8c06c6a0, 48) { (void)c; place_at_ar4(); }

/* ---- pieces that burn ------------------------------------------------------------------------------------------ */

enum { SMOKES = 0x2000 };                          /* an object that leaves flames behind */

/* A flame stays behind the piece AR2, if that still burns, with one particle for each step it has flown. */
static void flame_behind(kr_ctx *c) {
    spend(ROUTINE);
    F0 = random_float(0.1f) + 0.88f;
    never_busy();
    ref ar6 = AR6;
    R0 = OBJECT(AR2)->flags;
    if (R0 & SMOKES && object_from_script_at(c, 0x000C2894u, 0x8C06D4C6u)) {
        struct object *flame = OBJECT(AR6);
        const struct object *piece = VIEW(struct object, AR2);
        flame->state = AR2;
        flame->kind = 65;
        struct motion *m = picture(CLOSE, SIZED | TURNS, 0.15f);
        m->spin.z = 0.2f;
        flame->position = piece->position;
        F1 = 0.35f;
        flame->velocity.x = piece->velocity.x * 0.35f;
        flame->velocity.y = 0.35f * piece->velocity.y;
        flame->velocity.z = F0 = 0.35f * piece->velocity.z;
        show_plain(96);
        AR0 = flame->parts;
        R0 = 1;
        spend(ROUTINE);
        part_add_particles(AR0, 1);
        if (!(FLAGS & ZERO)) {
            AR1 = scratch_a;
            F1 = F2 = F3 = 0.0f;
            for (;;) {
                F1 = flame->velocity.x * -4.0f + F1;
                F2 = flame->velocity.y * -4.0f + F2;
                F3 = F0 = flame->velocity.z * -4.0f + F3;
                particle_at();
                AR0 = *VIEW(ref, AR0);
                set_flag(ZERO, !AR0);
                if (!AR0) break;
                spend(52);
            }
        }
    }
    if (LEAVE) return;
    AR6 = ar6;
}
PORT(8c06d440, 60000) { flame_behind(c); }
PORT(8c06d760, 60000) {                            /* one more, where a flame was drawn */
    spend(ROUTINE);
    AR6 = part_object(AR0);
    AR2 = OBJECT(AR6)->state;
    flame_behind(c);
}

/* Five pieces fly off the missile AR6 in all directions, and a process looks after them. */
static void pieces_fly(kr_ctx *c, uint32_t routine, uint32_t back) {
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    AR4 = AR6;
    if (bursts(0x000C28F1u)) {
        process_place_at(AR0, AR4);
        struct process *p = EDIT(struct process, AR0);
        const struct object *missile = VIEW(struct object, AR4);
        F1 = -0.05f;
        p->velocity.x = -missile->velocity.x * 0.5f;
        p->velocity.z = -missile->velocity.z * 0.5f;
        p->velocity.y = F0 = -0.1f;
        process_start(routine, 39);
        if (!(FLAGS & CARRY)) {
            AR7 = AR0;
            R5 = 5;
            for (R4 = 0;; spend(337)) {
                AR1 = 0x00162961;
                port_call_at(c, 0x8C0685E0u, back);         /* an object from the model AR1; an enhancement looks on */
                if (LEAVE) return;
                if (FLAGS & ZERO) break;
                AR6 = AR0;
                struct object *piece = OBJECT(AR6);
                AR0 = piece->parts;
                PART(AR0)->number = 1;
                PART(AR0)->flags |= CLOSE;
                AR1 = AR7 + offsetof(struct process, local) / 4 + R4;
                *EDIT(ref, AR1) = AR6;
                piece->kind = 64;
                piece->flags |= SMOKES;
                piece->hook = R0 = 2;              /* so often it bounces before it goes out */
                object_go_to(AR6, AR4);
                AR2 = scratch_b;
                *VECTOR(AR2) = (struct vector){0.0f, -0.1f, 0.0f};
                AR1 = scratch_a;
                VECTOR(AR1)->y = angle_wrap_r0(random_around(HALF_TURN));
                VECTOR(AR1)->x = angle_wrap_r0(random_around(1.2f));
                VECTOR(AR1)->z = F0 = 0.0f;
                AR0 = scratch_rotation;
                rotation_from_angles(AR0, AR1);
                AR1 = AR0;
                AR0 = AR6 + offsetof(struct object, velocity) / 4;
                rotate(AR0, AR1, AR2);
                F1 = -0.125f;
                piece->velocity.x = missile->velocity.x * -0.125f + piece->velocity.x;
                piece->velocity.z = F0 = -0.125f * missile->velocity.z + piece->velocity.z;
                AR0 = AR6;
                spend(ROUTINE);
                list_append(world_objects, AR0);
                AR2 = AR6;
                flame_behind(c);
                if (LEAVE) return;
                if (++R4 >= R5) break;
            }
            SELF->r4 = R4;
        }
    }
    pointers_pop(kept);
}
#define PIECES       0x8C06CB80u
#define PIECES_BOUNCE 0x8C06D280u
void pieces_bounce(kr_ctx *c) { pieces_fly(c, PIECES_BOUNCE, 0x8C06C878u); }
PORT(8c06c7a0, 300000) { pieces_bounce(c); }
void pieces_burn(kr_ctx *c) { pieces_fly(c, PIECES, c->pr); }
PORT(8c06cd00, 300000) { pieces_burn(c); }

/* Their process: R4 of them, for 120 frames. Shortly before the end they go out. */
static void pieces(uint32_t routine, int bounce) {
    if (step_now()) goto next;
    if (R4) {
        for (R5 = 120;;) {
            AR1 = AR7 + offsetof(struct process, local) / 4;
            for (R3 = 0;; spend(bounce ? 72 : 43)) {
                AR0 = *VIEW(ref, AR1++);
                struct object *piece = OBJECT(AR0);
                int hit = 1;
                if (bounce) {
                    piece->velocity.y = F0 = piece->velocity.y + 0.003500000108033418f;
                    hit = !(0.0f > F0);
                    if (hit) {
                        F1 = piece->position.y;
                        hit = !(0.0f > F1);
                    }
                    if (hit) piece->velocity.y = F0 = -0.6f * F0;
                }
                if (hit && (int32_t)--piece->hook < 0) piece->flags &= ~(uint32_t)SMOKES;
                if (R5 == 20) piece->flags &= ~(uint32_t)SMOKES;
                if ((int32_t)++R3 >= (int32_t)R4) break;
            }
            process_sleep(1, routine, 1);
            return;
        next:
            if ((int32_t)--R5 <= 0) break;
            spend(bounce ? 101 : 87);
        }
        AR1 = AR7 + offsetof(struct process, local) / 4;
        for (R3 = 0;; spend(21)) {
            AR0 = *VIEW(ref, AR1++);
            object_free(AR0);
            if ((int32_t)++R3 >= (int32_t)R4) break;
        }
    }
    process_end();
}
PORT(8c06cb80, 40000) { (void)c; spend(ROUTINE); pieces(PIECES, 0); }
PORT(8c06d280, 40000) { (void)c; spend(ROUTINE); pieces(PIECES_BOUNCE, 1); }

/* ---- pictures with a process ----------------------------------------------------------------------------------- */

void step_particles(void) {
    AR0 = OBJECT(AR6)->parts;
    part_step_particles(AR0);
}

/* Particles that go on for 16 frames and fade in 8 more. */
PORT(8c06d0e0, 20000) {
    (void)c;
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        shade_from_process();
        AR0 = OBJECT(AR6)->parts;
        PART(AR0)->flags = R0 = PART(AR0)->flags | ALONE;
        R4 = 16;
    } else if (step == 1) {
        if ((int32_t)--R4 > 0) spend(45);
        else R4 = 8, step = 2;
    } else {
        fades(32);
        if ((int32_t)--R4 <= 0) {
            vanish();
            return;
        }
        spend(62);
    }
    step_particles();
    process_sleep(1, 0x8C06D0E0u, step > 1 ? 2 : 1);
}

/* Smoke that turns: it goes on by its script until that is over and then fades. */
static void smoke_begins(float size) {
    shade_from_process();
    picture(ALONE, SIZED | TURNS, size)->spin.z = 1.0f;
    F0 = size;
}
static int smoke_goes_on(uint32_t by) {
    AR0 = OBJECT(AR6)->parts;
    if (!AR0) return 0;
    AR1 = PART(AR0)->motion;
    R0 = MOTION(AR1)->flags & SCRIPT_OVER;
    if (R0) fades(by);
    R0 = OBJECT(AR6)->parts;
    return R0 != 0;
}
static void smoke(uint32_t routine, float size) {
    spend(ROUTINE);
    if (!step_now()) {
        smoke_begins(size);
    } else {
        if (!smoke_goes_on(51)) {
            vanish();
            return;
        }
        spend(94);
    }
    step_particles();
    process_sleep(1, routine, 1);
}
PORT(8c06da60, 20000) { (void)c; smoke(0x8C06DA60u, 0.25f); }
PORT(8c06df40, 20000) { (void)c; smoke(0x8C06DF40u, 0.2f); }
/* This one stays above the ground, and everything in it gets slower. */
PORT(8c06d7c0, 40000) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        smoke_begins(0.3f);
        OBJECT(AR6)->velocity.y = F0 = 0.0f;
    } else {
        if (!smoke_goes_on(25)) {
            vanish();
            return;
        }
        spend(180);
    }
    struct object *it = OBJECT(AR6);
    it->velocity.x = it->velocity.x * 0.96f;
    it->velocity.z = F0 = it->velocity.z * 0.96f;
    step_particles();
    AR0 = it->parts;
    R0 = PART(AR0)->particles;
    if (R0) {
        F2 = it->position.y;
        F3 = 0.01f;
        for (;;) {
            AR1 = R0;
            struct particle *p = EDIT(struct particle, AR1);
            F1 = (0.01f + p->velocity.y) * 0.96f;
            F7 = -F1;
            F0 = F2 + p->position.y;
            if (!(0.0f > F0)) F1 = F7;
            p->velocity.y = F1;
            p->velocity.x = p->velocity.x * 0.96f;
            p->velocity.z = F1 = p->velocity.z * 0.96f;
            R0 = p->next;
            if (!R0) break;
            spend(54);
        }
    }
    process_sleep(1, 0x8C06D7C0u, 1);
}

/* ---- what a missile leaves, and what it does when it hits ------------------------------------------------------ */

/* Bursts that go on with a fifth of the missile's speed. */
void bursts_slower(void) {
    spend(ROUTINE);
    AR4 = AR6;
    if (!bursts(0x000C29DAu)) return;
    process_place_at(AR0, AR4);
    struct vector *velocity = &EDIT(struct process, AR0)->velocity;
    F1 = 0.2f;
    velocity->x = OBJECT(AR6)->velocity.x * 0.2f;
    velocity->y = 0.0f;
    velocity->z = F0 = 0.2f * OBJECT(AR6)->velocity.z;
}
PORT(8c06dc20, 8200) { (void)c; bursts_slower(); }
/* Bursts at the place AR0, with the velocity at AR1. */
static void bursts_there(ref script) {
    spend(ROUTINE);
    not_busy();
    struct pointers kept = pointers_push();
    AR4 = AR0;
    AR3 = AR1;
    if (bursts(script)) {
        place_at_ar4();
        EDIT(struct process, AR0)->velocity = *VIEW(struct vector, AR3);
        R0 = VIEW(uint32_t, AR3)[2];
    }
    pointers_pop(kept);
}
void drops_there(void) { bursts_there(0x000C2A38u); }
PORT(8c06dd00, 8200) { (void)c; drops_there(); }
void ice_there(void) { bursts_there(0x000C2A1Du); }
PORT(8c06de20, 8200) { (void)c; ice_there(); }

/* A ring where the missile AR6 is. */
void ring_there(kr_ctx *c) {
    spend(ROUTINE);
    ref ar1 = AR1, ar4 = AR4, ar6 = AR6;
    AR4 = AR6;
    if (object_from_script(c, 0x000C283Fu)) {
        sized(1.5f);
        object_go_to(AR6, AR4);
        show_in_world(c);
    }
    if (LEAVE) return;
    AR6 = ar6;
    AR4 = ar4;
    AR1 = ar1;
}
PORT(8c06e100, 3000) { ring_there(c); }
/* A picture where the missile is, bright, with a size if one is given, and how much of its speed it keeps. */
static void picture_there(kr_ctx *c, ref script, float size, float keeps, uint32_t back) {
    ref ar1 = AR1, ar4 = AR4, ar6 = AR6;
    AR4 = AR6;
    if (object_from_script_at(c, script, back)) {
        if (size != 0.0f) sized(size);
        if (keeps != 0.0f) {
            F1 = keeps;
            OBJECT(AR6)->velocity.x = OBJECT(AR6)->velocity.x * keeps;
            OBJECT(AR6)->velocity.z = keeps * OBJECT(AR6)->velocity.z;
        }
        object_go_to(AR6, AR4);
        show_plain(255);
    }
    if (LEAVE) return;
    AR6 = ar6;
    AR4 = ar4;
    AR1 = ar1;
}
void orange_flash(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x806000);
    not_busy();
    picture_there(c, 0x000C2858u, 0.0f, 0.0f, 0x8C06E298u);
}
PORT(8c06e220, 3000) { orange_flash(c); }
void large_flash(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x806000);
    not_busy();
    picture_there(c, 0x000C287Cu, 1.5f, 0.0f, c->pr);
}
PORT(8c06e560, 3000) { large_flash(c); }
void green_flash(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x408040);
    picture_there(c, 0x000C286Au, 1.2f, 0.125f, c->pr);
}
PORT(8c06e3e0, 3000) { green_flash(c); }
void green_flash_too(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x408040);
    AR0 = 0;
    not_busy();
    green_flash(c);
}
PORT(8c06e360, 3100) { green_flash_too(c); }

/* A picture that goes on with three quarters of the missile's speed and slows down. */
void slow_flash(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x606080);
    not_busy();
    struct pointers kept = pointers_push();
    AR4 = AR6;
    if (object_from_script(c, 0x000C2885u)) {
        AR0 = OBJECT(AR6)->parts;
        AR1 = PART(AR0)->motion;
        MOTION(AR1)->shade = 255;
        MOTION(AR1)->draw = R0 = 0x8C06E840u;
        object_go_to(AR6, AR4);
        OBJECT(AR6)->velocity.x = OBJECT(AR4)->velocity.x * 0.75f;
        OBJECT(AR6)->velocity.z = F0 = OBJECT(AR4)->velocity.z * 0.75f;
        show_picture();
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c06e6e0, 3000) { slow_flash(c); }
PORT(8c06e840, 6100) {
    (void)c;
    spend(ROUTINE);
    ref ar6 = AR6;
    AR6 = part_object(AR0);
    OBJECT(AR6)->velocity.x = OBJECT(AR6)->velocity.x * 0.95f;
    OBJECT(AR6)->velocity.z = F0 = OBJECT(AR6)->velocity.z * 0.95f;
    part_shade(AR1);
    AR6 = ar6;
}

/* The trail behind the missile AR5: a picture that turns, once more for every step it has flown. */
static int trail_begins(kr_ctx *c, ref script) {
    AR5 = AR6;
    if (!object_from_script(c, script)) return 0;
    struct object *trail = OBJECT(AR6);
    const struct object *missile = VIEW(struct object, AR5);
    trail->kind = 66;
    trail->angles.z = random_float(6.0f);
    trail->spin.z = 0.1f;
    camera_forward(0.001f);
    trail->velocity.x = F0;
    trail->velocity.z = F1;
    F0 = F0 * 120.0f;
    trail->position.x = F0 = missile->position.x + F0;
    F1 = F1 * 120.0f;
    trail->position.z = F1 = missile->position.z + F1;
    trail->position.y = F0 = missile->position.y;
    return 1;
}
static void trail_lies(float step, unsigned turn) {
    if (FLAGS & ZERO) return;
    const struct object *missile = VIEW(struct object, AR5);
    F1 = F2 = 0.0f;
    for (;; spend(turn)) {
        F1 = F1 + missile->velocity.x * step;
        F2 = F0 = missile->velocity.z * step + F2;
        struct particle *p = EDIT(struct particle, AR0);
        p->position.x = F1;
        p->position.z = F2;
        AR0 = p->next;
        set_flag(ZERO, !AR0);
        if (!AR0) return;
    }
}
static struct motion *first_motion(float size) {
    spend(ROUTINE);
    part_and_motion_with(R0 = 1);
    MOTION(AR1)->flags |= SIZED;
    MOTION(AR1)->size = size;
    return MOTION(AR1);
}
void fire_trail(kr_ctx *c) {
    spend(ROUTINE);
    not_busy();
    struct pointers kept = pointers_push();
    if (trail_begins(c, 0x000C28A2u)) {
        glow(0x201000);
        first_motion(0.35f);
        PART(AR0)->flags |= EACH;
        many(1);
        trail_lies(-1.0f, 51);
        show_plain(192);
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c06e8e0, 9000) { fire_trail(c); }
void skull_trail(kr_ctx *c) {
    spend(ROUTINE);
    glow(0x2010);
    not_busy();
    struct pointers kept = pointers_push();
    if (trail_begins(c, 0x000C28ADu)) {
        OBJECT(AR6)->position.y = OBJECT(AR5)->position.y - 0.2f;
        struct motion *m = first_motion(0.65f);
        m->shade = 255;
        m->draw = PLAIN;
        PART(AR0)->flags |= EACH;
        many(1);
        trail_lies(-1.5f, 128);
        show_picture();
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c06eba0, 9000) { skull_trail(c); }

/* A spark near the missile, slower than it. */
void spark_near(kr_ctx *c) {
    spend(ROUTINE);
    not_busy();
    struct pointers kept = pointers_push();
    AR5 = AR6;
    if (object_from_script(c, 0x000C29A4u)) {
        struct object *spark = OBJECT(AR6);
        const struct object *missile = VIEW(struct object, AR5);
        spark->position.x = random_float(0.05f) + missile->position.x;
        spark->position.y = random_float(0.05f) + missile->position.y;
        spark->position.z = F1 = random_float(0.05f) + missile->position.z;
        glow(64);
        spark->velocity.y = random_float(0.02f);
        spark->velocity.x = random_float(0.2f) * missile->velocity.x;
        spark->velocity.z = F1 = random_float(0.2f) * missile->velocity.z;
        first_motion(0.75f);
        show_plain(255);
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c06ee80, 9000) { spark_near(c); }

/* ---- what else flies about ------------------------------------------------------------------------------------- */

/* A splinter off each of the parts in a list: it flies away from the middle of the fighter AR6, turning, and bounces. */
static void splinters(kr_ctx *c) {
    spend(ROUTINE);
    motions_start_over();
    if (LEAVE) return;
    parts_find_places(c);
    if (LEAVE) return;
    AR2 = OBJECT(AR6)->numbered;
    set_flag(ZERO, !AR2);
    if (AR2) {
        AR5 = AR6;
        while ((R0 = *VIEW(uint32_t, AR3++))) {
            AR4 = AR2 + R0;
            R0 = *VIEW(ref, AR4);
            if ((int32_t)R0 <= 0) {
                spend(27);
                continue;
            }
            AR4 = R0;
            if (!object_from_script(c, 0x000C2A3Au)) break;
            struct object *it = OBJECT(AR6);
            it->kind = 89;
            it->light = kr_f_bits((float)(int32_t)effect_light);     /* the translation took the pointer for a number */
            ref ar2 = AR2;
            AR1 = PART(AR4)->motion;
            it->position = VIEW(struct motion, AR1)->place;
            AR1 += offsetof(struct motion, place) / 4;
            AR2 = AR5 + offsetof(struct object, position) / 4;
            AR0 = scratch_a;
            vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
            AR1 = AR0;
            F0 = 0.4f;
            AR0 = AR6 + offsetof(struct object, velocity) / 4;
            vector_scale();
            AR2 = ar2;
            it->velocity.y = random_around(0.03f) - 0.09f;
            it->spin.z = random_around(0.8f);
            it->spin.y = random_around(0.2f);
            AR0 = it->parts;
            AR1 = PART(AR0)->motion;
            MOTION(AR1)->draw = 0x8C06F4A0u;
            PART(AR0)->flags |= EACH;
            many(5);
            if (!(FLAGS & ZERO)) {
                AR1 = 0x000C2B52;                  /* for each its velocity and its place */
                for (;; spend(40)) {
                    particle_throw(AR0, AR1);
                    AR1 += 3;
                    particle_place(AR0, AR1);
                    AR1 += 3;
                    AR0 = *VIEW(ref, AR0);
                    set_flag(ZERO, !AR0);
                    if (!AR0) break;
                }
            }
            show_in_world(c);
            if (LEAVE) return;
            spend(290);
        }
        if (LEAVE) return;
    }
    spend(ROUTINE);
    for (int i = 7; i >= 0; i--) (&POINTERS)->ar[i] = stack_pop();
}
PORT(8c06f120, 100000) { splinters(c); }
void splinters_fly(kr_ctx *c) {
    spend(2 * ROUTINE);
    for (int i = 0; i < 8; i++) stack_push(POINTERS.ar[i]);
    AR3 = 0x000C2CE5;
    splinters(c);
}
PORT(8c06f0e0, 100000) { splinters_fly(c); }
PORT(8c06f4a0, 6100) {
    (void)c;
    spend(ROUTINE);
    ref ar6 = AR6;
    part_step_particles(AR0);
    AR6 = part_object(AR0);
    struct object *it = OBJECT(AR6);
    it->velocity.y = F0 = it->velocity.y + 0.004000000189989805f;
    if (!(0.0f > F0)) {
        F1 = it->position.y;
        if (!(0.0f > F1)) it->velocity.y = F0 = -0.6f * F0;
    }
    AR6 = ar6;
}

/* A swarm of 200 around the fighter AR6: they come from far off, all towards him. */
void swarm_gathers(kr_ctx *c) {
    spend(ROUTINE);
    F0 = 0.98f;
    never_busy();
    struct pointers kept = pointers_push();
    uint32_t numbers[7];
    spend(ROUTINE);
    memcpy(numbers, &R1, sizeof numbers);
    AR4 = AR6;
    if (object_from_script(c, 0x000C2B70u)) {
        struct object *swarm = OBJECT(AR6);
        swarm->kind = 90;
        swarm->position = OBJECT(AR4)->position;
        struct motion *m = picture(ALONE, SIZED, 0.03f);
        m->shade = 96;
        m->draw = 0x8C06F920u;
        show_in_world(c);
        if (LEAVE) return;
        R6 = 100;
        not_busy();
        many(R1 = 200);
        if (!(FLAGS & ZERO)) {
            const struct flat *way = way_from(AR4);
            F1 = way->x;
            F2 = way->z;
            swarm->velocity.x = F1 * 0.04f;
            swarm->velocity.z = F0 = F2 * 0.04f;
            F7 = GLOBAL(float, 0x8C309B10u);
            AR1 = scratch_a;
            for (;; spend(224)) {
                struct vector *v = VECTOR(AR1);
                random_around(9.0f);
                F3 = F1 * F0;
                F4 = F2 * F0;
                random_around(3.0f);
                F5 = F2 * F0;
                F3 = F3 + F5;
                F5 = F1 * F0;
                F4 = F5 + F4;
                v->x = F3;
                v->z = F4;
                v->y = random_around(4.5f) - 3.0f;
                particle_place(AR0, AR1);
                v->x = F7 * v->x;
                v->y = F7 * v->y;
                v->z = F0 = F7 * v->z;
                particle_throw(AR0, AR1);
                AR0 = *VIEW(ref, AR0);
                set_flag(ZERO, !AR0);
                if (!AR0) break;
            }
        }
    }
    if (LEAVE) return;
    spend(ROUTINE);
    memcpy(&R1, numbers, sizeof numbers);
    pointers_pop(kept);
}
PORT(8c06f560, 200000) { swarm_gathers(c); }
PORT(8c06f920, 15000) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        MOTION(AR1)->size = MOTION(AR1)->size + 0.01f;
        int32_t shade = (int32_t)MOTION(AR1)->shade + 8;
        MOTION(AR1)->shade = R0 = shade > 255 ? 255 : (uint32_t)shade;
        part_step_particles(AR0);
    }
    part_shade(AR1);
}

/* Twenty sparks where the part AR0 is. */
PORT(8c06f9c0, 60000) {
    spend(ROUTINE);
    F0 = 0.98f;
    never_busy();
    struct pointers kept = pointers_push();
    AR6 = part_object(AR0);
    AR4 = AR6;
    if (object_from_script(c, 0x000C2B73u)) {
        OBJECT(AR6)->kind = 90;
        object_go_to(AR6, AR4);
        struct motion *m = picture(ALONE, SIZED, 0.25f);
        m->shade = 192;
        m->draw = 0x8C06FBE0u;
        show_in_world(c);
        if (LEAVE) return;
        F0 = 0.9f;
        never_busy();
        many(R1 = 20);
        if (!(FLAGS & ZERO)) {
            particles_burst(AR0, 0x000C2B76u);
            particles_scatter(0x000C2B79u);
        }
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c06fbe0, 6100) {
    (void)c;
    spend(ROUTINE);
    if (!paused_by) {
        MOTION(AR1)->size = MOTION(AR1)->size + -0.02f;
        int32_t shade = (int32_t)MOTION(AR1)->shade;
        MOTION(AR1)->shade = R0 = shade < 0 ? 0 : (uint32_t)shade;
        part_step_particles(AR0);
    }
    part_shade(AR1);
}

/* ---- around the opponent --------------------------------------------------------------------------------------- */

/* Purple bursts at him, which stay with him. */
void bursts_on_him(void) {
    spend(ROUTINE);
    glow(0xFB43FB);
    struct pointers kept = pointers_push();
    AR4 = SELF->opponent;
    not_busy();
    if (bursts(0x000C2BBEu)) {
        process_place_at(AR0, AR4);
        process_place_still(AR0);
    }
    pointers_pop(kept);
}
PORT(8c06fc80, 8200) { (void)c; bursts_on_him(); }
/* The burst's particles go where the object AR4 goes. */
static void stays_with(uint32_t draw, float size) {
    struct motion *m = MOTION(AR1);
    m->shade = 255;
    m->flags |= SIZED;
    m->size = size;
    m->with = AR4;
    m->draw = R0 = draw;
    process_end();
}
PORT(8c06fda0, 200) {
    (void)c;
    spend(ROUTINE);
    OBJECT(AR6)->spin.z = -0.3f;
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->flags = (PART(AR0)->flags | ALONE) & ~0x4000u;
    AR1 = PART(AR0)->motion;
    stays_with(0x8C06FF60u, 0.15f);
}
PORT(8c06fe60, 200) {
    (void)c;
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->flags |= ALONE;
    AR1 = PART(AR0)->motion;
    stays_with(0x8C070080u, 0.4f);
}
static void go_to_ar0(void) {
    spend(ROUTINE);
    OBJECT(AR6)->position = OBJECT(AR0)->position;
    F0 = OBJECT(AR6)->position.z;
}
PORT(8c06ff00, 24) { (void)c; go_to_ar0(); }
static void still_with(uint32_t darker) {
    R0 = MOTION(AR1)->shade -= darker;
    part_step_particles(AR0);
    AR6 = part_object(AR0);
    AR0 = MOTION(AR1)->with;
    go_to_ar0();
}
PORT(8c06ff60, 6200) {
    (void)c;
    spend(ROUTINE);
    if (paused_by) return;
    ref ar0 = AR0, ar6 = AR6;
    AR6 = part_object(AR0);
    OBJECT(AR6)->spin.z = OBJECT(AR6)->spin.z + 0.008f;
    still_with(9);
    AR6 = ar6;
    AR0 = ar0;
}
PORT(8c070080, 6200) {
    (void)c;
    spend(ROUTINE);
    if (paused_by) return;
    ref ar0 = AR0, ar6 = AR6;
    still_with(16);
    AR6 = ar6;
    AR0 = ar0;
}

/* A ring that shrinks, spins fast and goes away from the camera (projectiles.c has one as well). */
static void ring_shrinks(float size, uint32_t draw) {
    spend(ROUTINE);
    picture_leave_world();
    camera_forward(0.05f);
    OBJECT(AR6)->velocity.x = F0;
    OBJECT(AR6)->velocity.z = F1;
    picture_begin(size, 2.4f, draw);
}
PORT(8c070160, 300) { (void)c; ring_shrinks(0.35f, 0x8C070280u); }
PORT(8c070280, 6100) { (void)c; shrinks(-0.01f); }
PORT(8c075920, 300) { (void)c; ring_shrinks(0.2f, 0x8C075A20u); }
PORT(8c075a20, 6100) { (void)c; shrinks(-0.005f); }

/* ---- fire from the sky, and out of the ground ------------------------------------------------------------------ */

#define next_ray GLOBAL(ref, 0x8C30B41Cu)          /* three numbers for each: up, sideways, how it is turned */

/* Drops and rays of it where AR6 has hit him or the ground. */
static void fire_bursts(ref script) {
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    uint32_t r4 = R4;
    AR4 = AR6;
    next_ray = 0x000C2978;
    if (bursts(script)) {
        process_place_at(AR0, AR4);
        process_place_still(AR0);
    }
    R4 = r4;
    pointers_pop(kept);
}
PORT(8c070300, 8200) { (void)c; fire_bursts(0x000C2936u); }
PORT(8c070a80, 8200) { (void)c; fire_bursts(0x000C2969u); }

/* A drop, thrown up or down. It may stay on the ground as a spot, or it bounces a few times. */
static void drop_begins(void) {
    spend(ROUTINE);
    struct object *drop = OBJECT(AR6);
    drop->velocity.y = F0;
    drop->velocity.x = random_around(0.03f);
    drop->velocity.z = random_around(0.03f);
    drop->spin.z = 0.8f;
    drop->kind = 93;
    picture_leave_world();
    sized(0.5f);
    MOTION(AR1)->shade = 255;
    MOTION(AR1)->draw = R0 = 0x8C070620u;
    process_end();
}
PORT(8c070500, 300) { (void)c; drop_begins(); }
PORT(8c070400, 400) {
    (void)c;
    spend(ROUTINE);
    F4 = 0.15f;
    F0 = random_around(0.09f) + 1.0f;
    F4 = F4 * F0;
    F0 = -F4;
    drop_begins();
}
PORT(8c070480, 400) {
    (void)c;
    spend(ROUTINE);
    F4 = 0.2f;
    F0 = random_around(0.03f) + 1.0f;
    F4 = F4 * F0;
    F0 = F4;
    drop_begins();
}
PORT(8c070620, 12000) {
    (void)c;
    spend(ROUTINE);
    ref ar6 = AR6;
    if (!paused_by) {
        AR6 = part_object(AR0);
        struct object *drop = OBJECT(AR6);
        F1 = drop->velocity.y + 0.005f;
        if (!(0.0f > F1)) {
            F0 = drop->position.y + 0.1f;
            if (!(0.0f > F0)) {
                F1 = F1 * -0.4f;
                if (random_chance(350)) {
                    drop->position.y = -0.1f;
                    drop->spin.z = 0.0f;
                    drop->angles.z = F0 = 0.0f;
                    MOTION(AR1)->draw = PLAIN;
                    motion_set_script(AR1, 0x000C291Cu);
                    F1 = 0.0f;
                }
            }
        }
        drop->velocity.y = F1;
        MOTION(AR1)->size = MOTION(AR1)->size + -0.005f;
        part_step_particles(AR0);
        R0 = MOTION(AR1)->shade;
        glow_add_times(0x80400, R0);
    }
    part_shade(AR1);
    AR6 = ar6;
}

/* A ray: its particles are one step ahead of one another. It is there for 25 frames. */
static void ray(uint32_t routine, float upwards) {
    spend(ROUTINE);
    if (step_now()) {
        object_free_quietly(AR6);
        process_end();
        return;
    }
    AR1 = next_ray;
    struct object *it = OBJECT(AR6);
    it->kind = 92;
    picture_leave_world();
    F4 = 0.18f;
    F0 = random_around(0.3f) + 1.0f;
    F4 = F4 * F0;
    F0 = *VIEW(float, AR1++) * F4;
    if (upwards > 0.0f) F0 = -F0;
    it->velocity.y = F0;
    F0 = F4 * *VIEW(float, AR1++);
    camera_sideways();
    it->velocity.x = F0;
    it->velocity.z = F1;
    AR0 = it->parts;
    F0 = *VIEW(float, AR1++);
    next_ray = AR1;
    F0 = upwards > 0.0f ? quarter_turn + F0 : 4.71f + -F0;
    PART(AR0)->angles.z = F0;
    AR1 = PART(AR0)->motion;
    struct motion *m = MOTION(AR1);
    m->flags |= SIZED;
    m->size = 0.25f;
    m->shade = 255;
    m->draw = R0 = 0x8C070A40u;
    AR0 = PART(AR0)->particles;
    AR1 = AR6 + offsetof(struct object, velocity) / 4;
    particles_carry();
    process_sleep(25, routine, 1);
}
PORT(8c070800, 18000) { (void)c; ray(0x8C070800u, 1.0f); }
PORT(8c070b80, 18000) { (void)c; ray(0x8C070B80u, -1.0f); }
PORT(8c070a40, 6100) {
    (void)c;
    spend(ROUTINE);
    part_shade(AR1);
    if (!paused_by) part_step_particles(AR0);
}

