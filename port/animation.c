/* How objects move: animations, the poses in them, and what parts do by themselves.
 *
 * An animation is a row of frames of equal size. A frame begins with the pose, three floats that say where the object
 * stands in it, and goes on with a packed set of angles for each numbered part. An object keeps the frame it shows.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

struct animation {
    uint32_t frames;                               /* address of the first */
    int32_t count;
    uint16_t flags;                                /* MOVES_OBJECT */
    uint16_t words;                                /* to a frame */
};
enum { MOVES_OBJECT = 1, POSE_WORDS = 3 };
#define ANIMATION(r) VIEW(struct animation, r)

/* The original halves the address twice, and its top bit stays behind in the pointer. */
static ref frame_at(const struct animation *a, int32_t frame) {
    return (uint32_t)((int32_t)a->frames >> 2) + (uint32_t)frame * a->words;
}

/* ---- packed angles ----------------------------------------------------------------------------- */

#define radians_per_1024th GLOBAL(float, 0x8C2F715Cu)
#define radians_per_2048th GLOBAL(float, 0x8C2F7160u)

/* Three angles from one word: 11, 11 and 10 bits. The last two are left in R1 and R0. */
static void angles_unpack(struct vector *out, uint32_t packed) {
    spend(ROUTINE);
    out->x = radians_per_2048th * (float)(packed & 2047);
    out->y = F1 = radians_per_2048th * (float)(packed >> 11 & 2047);
    out->z = F0 = radians_per_1024th * (float)(packed >> 22);
}

/* Turns a part and all below it, by the angles that follow one another from AR1 on. */
static void part_unpack_angles(void) {
    spend(ROUTINE);
    ref part = AR0;
    AR2 = part + offsetof(struct part, angles) / 4;
    angles_unpack(&PART(part)->angles, *VIEW(uint32_t, AR1++));
    R0 = 0x8C068C00u;
    R1 = PART(part)->children.last;
    if (R1) list_visit(part, R0, part_unpack_angles);
    set_flag(CARRY, 0);
}

/* The same with a position before each set of angles. */
static void part_unpack_places(void) {
    spend(ROUTINE);
    ref part = AR0;
    PART(part)->position = *VIEW(struct vector, AR1);
    AR1 += 3;
    AR2 = part + offsetof(struct part, angles) / 4;
    angles_unpack(&PART(part)->angles, *VIEW(uint32_t, AR1++));
    R0 = 0x8C068CC0u;
    R1 = PART(part)->children.last;
    if (R1) list_visit(part, R0, part_unpack_places);
    set_flag(CARRY, 0);
}

/* Turns the parts in the table at AR0 that the animation has angles for, at most AR2 of them, by those from AR1 on. */
static void parts_unpack_angles(void) {
    spend(ROUTINE);
    int32_t left = (int32_t)AR2 - 1;
    R2 = *VIEW(uint32_t, AR0++);
    if (!R2) game_error();
    ref end = R2 = AR0 + R2;
    while ((int32_t)end > (int32_t)AR0) {
        ref part = R0 = *VIEW(ref, AR0++);
        if ((int32_t)part >= 0) {
            AR2 = part;
            if (!part) {
                spend(26);
                continue;
            }
            R0 = PART(part)->flags;
            AR2 = part + offsetof(struct part, angles) / 4;
            if (!(R0 & ANIMATED)) {
                spend(41);
                continue;
            }
            angles_unpack(&PART(part)->angles, *VIEW(uint32_t, AR1));
        }
        AR1++;                                     /* a part put away keeps its place in the frame */
        if ((int32_t)end <= (int32_t)AR0 || --left < 0) break;
        spend(66);
    }
}

/* ---- going through an animation ------------------------------------------------------------------ */

/* The frame that many on from the one shown: R0. Carry is set when that goes past the end, or the beginning. */
static void frame_after(ref object, ref shown, int32_t step) {
    spend(ROUTINE);
    int32_t count = ANIMATION(OBJECT(object)->animation)->count;
    if (step >= 0) {
        int32_t frame = OBJECT(object)->frame + step;
        int past = frame >= count;
        R0 = past ? 0 : (uint32_t)frame;
        set_flag(CARRY, past);
    } else {
        int32_t frame = OBJECT(shown)->frame + step;
        R0 = (uint32_t)(frame < 0 ? count - 1 : frame);
        set_flag(CARRY, frame < 0);
    }
}

static void object_step(int32_t step) {
    spend(ROUTINE);
    frame_after(AR6, AR0, step);
    OBJECT(AR6)->frame = (int32_t)R0;
}

/* Moves an object by a vector in its own frame. */
static void object_displace(ref object, ref by) {
    spend(ROUTINE);
    struct object *o = OBJECT(object);
    struct rotation facing;
    rotation_from_angles_or_none(&facing, &o->angles);
    R0 = o->flags;
    if (o->flags & MIRRORED) {
        spend(ROUTINE);
        for (int i = 0; i < 3; i++) facing.m[i] = -facing.m[i];
    }
    rotate_and_add(&o->position, &facing, VIEW(struct vector, by), &o->position);
}

/* What the pose moved the object by becomes its position, and the pose is gone. */
static void object_settle(ref object) {
    spend(ROUTINE);
    ref pose = R0 = OBJECT(object)->pose;
    if (!pose) return;
    object_displace(object, pose);
    R0 = OBJECT(object)->pose = 0;
}

/* Gives an object an animation and a frame to go on with. It stays where it stands, whatever the two poses are. */
#define NO_POSE 0x000BDC7Fu
void object_animate(ref object, ref animation, int32_t frame) {
    spend(ROUTINE);
    const struct animation *a = ANIMATION(animation);
    if (frame >= a->count) game_error();
    struct object *o = OBJECT(object);
    o->animation = animation;
    o->frame = frame;
    ref pose = frame_at(a, frame), old = o->pose ? o->pose : NO_POSE, moved = scratch_a;
    vector_subtract(VECTOR(moved), VIEW(struct vector, old), VIEW(struct vector, pose));
    object_displace(object, moved);
    o->pose = pose;
}

/* Shows object AR6 between two poses: that of its own animation, and by a share of R0 the one of frame R1 in the
 * animation AR4. The place is AR3 in its own pose if that is not 0. The place in between is kept in the process. */
static void object_blend_from(void) {
    spend(2 * ROUTINE);
    float share = F0;
    struct object *o = OBJECT(AR6);
    const struct animation *other = ANIMATION(AR4), *own = ANIMATION(o->animation);
    int32_t left = other->words - 4, own_left = own->words - 4;
    ref there = frame_at(other, (int32_t)R1 >= other->count ? 0 : (int32_t)R1);
    ref here = frame_at(own, o->frame >= own->count ? 0 : o->frame);
    if (left > own_left) left = own_left;

    ref place = AR7 + 20;
    float *between = &VECTOR(place)->x;
    const float *from = VIEW(float, AR3 ? AR3 : here), *to = VIEW(float, there);
    o->pose = place;
    F1 = 1.0f - share;
    for (int i = 0; i < 3; i++) {
        F2 = F1 * from[i];
        between[i] = F3 = F2 + share * to[i];
        if (i < 2) spend(37);
    }

    here += POSE_WORDS;
    there += POSE_WORDS;
    ref at = o->numbered;
    uint32_t count = *VIEW(uint32_t, at++);
    if (!count) game_error();
    ref end = at + count;
    while ((int32_t)end > (int32_t)at) {
        ref part = *VIEW(ref, at++);
        if ((int32_t)part >= 0) {
            if (!part) {
                spend(32);
                continue;
            }
            R2 = PART(part)->flags;
            if (!(R2 & ANIMATED)) {
                spend(56);
                continue;
            }
            angles_unpack(VECTOR(scratch_b), *VIEW(uint32_t, there));
            angles_unpack(VECTOR(scratch_a), *VIEW(uint32_t, here));
            const float *own_angle = &VECTOR(scratch_a)->x, *other_angle = &VECTOR(scratch_b)->x;
            float *angle = &PART(part)->angles.x;
            for (int i = 0; i < 3; i++) {
                F2 = own_angle[i];
                float d = other_angle[i] - F2;
                F1 = turn_back(d);
                if ((d < 0.0f ? -d : d) > half_turn) d = F1 + d;
                angle[i] = F3 = angle_wrap(F2 + share * d);
                if (i < 2) spend(83);
            }
        }
        here++;
        there++;
        if ((int32_t)end <= (int32_t)at || --left < 0) break;
        spend(197);
    }
    spend(ROUTINE);
    F0 = share;
}

/* The same from how he stands now. */
void object_blend(void) {
    spend(ROUTINE);
    uint32_t ar3 = AR3;
    AR3 = 0;
    object_blend_from();
    AR3 = ar3;
}

/* ---- a frame at a time ------------------------------------------------------------------------------ */

/* The pose of the frame that AR6 shows. An enhancement looks on. */
static void pose(kr_ctx *c) { port_call(c, 0x8C068F40u); }

/* The same, with zero set if the frame is past the end. Then it becomes the one just after the last. */
void frame_show(kr_ctx *c) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    R0 = (uint32_t)o->frame;
    AR0 = o->animation;
    if (!o->animation) return;
    int32_t count = ANIMATION(AR0)->count;
    if (o->frame >= count) {
        o->frame = count;
        spend(29);
    } else {
        pose(c);
        if (LEAVE) return;
    }
    R0 = (uint32_t)o->frame;
    AR0 = o->animation;
    set_flag(ZERO, ANIMATION(AR0)->count == o->frame);
}

/* AR6 is to show frame R1. Carry says whether that was the end of the way. */
static void frame_set(int ended) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)R1;
    set_flag(CARRY, ended);
}
static void frame_set_last(void) {
    spend(ROUTINE);
    R1 = (uint32_t)ANIMATION(AR0)->count - 1;
    frame_set(1);
}
/* The next one, unless this is the last already. */
static void frame_forward(void) {
    spend(ROUTINE);
    R1 = (uint32_t)OBJECT(AR6)->frame + 1;
    if ((int32_t)R1 >= ANIMATION(AR0)->count) frame_set_last();
    else frame_set(0);
}

/* Shows the frame and goes on: one forward, two forward, or one back. */
void frame_play(kr_ctx *c) {
    spend(ROUTINE);
    frame_show(c);
    if (!LEAVE) frame_forward();
}
void frame_play_fast(kr_ctx *c) {
    spend(ROUTINE);
    frame_show(c);
    if (LEAVE) return;
    int32_t count = ANIMATION(AR0)->count;
    R1 = (uint32_t)OBJECT(AR6)->frame + 1;
    if ((int32_t)R1 < count) R1++;
    if ((int32_t)R1 >= count) frame_set_last();
    else frame_set(0);
}
void frame_play_back(kr_ctx *c) {
    spend(ROUTINE);
    frame_show(c);
    if (LEAVE) return;
    R1 = (uint32_t)OBJECT(AR6)->frame - 1;
    if ((int32_t)R1 >= 0) {
        frame_set(0);
    } else {
        R1 = 0;
        frame_set(1);
    }
}

/* Goes to a frame and shows it. */
void frame_go(kr_ctx *c, uint32_t frame) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)frame;
    frame_show(c);
}

void frame_go_next(kr_ctx *c) { spend(ROUTINE); R0 = (uint32_t)OBJECT(AR6)->frame + 1; frame_go(c, R0); }

/* Shows a frame and takes the one before. */
void frame_run_back(kr_ctx *c) {
    spend(ROUTINE);
    pose(c);
    if (!LEAVE) R0 = (uint32_t)--OBJECT(AR6)->frame;
}

/* Shows a frame and takes the next, with zero set when that is past the end. */
void frame_run(kr_ctx *c) {
    spend(ROUTINE);
    pose(c);
    if (LEAVE) return;
    struct object *o = OBJECT(AR6);
    R0 = (uint32_t)++o->frame;
    AR5 = o->animation;
    set_flag(ZERO, ANIMATION(AR5)->count == o->frame);
}

/* The same with animation AR5. */
void frame_run_new(kr_ctx *c) { spend(ROUTINE); OBJECT(AR6)->animation = AR5; frame_run(c); }

/* The next picture, with carry set if there is none. */
void frame_next(void) { spend(ROUTINE); AR0 = OBJECT(AR6)->animation; frame_forward(); }

/* The fighter and his opponent together. */
void both_play(kr_ctx *c, void (*play)(kr_ctx *c)) {
    spend(ROUTINE);
    play(c);
    if (LEAVE) return;
    uint32_t ar5 = AR5, ar6 = AR6;
    AR6 = SELF->opponent;
    play(c);
    if (LEAVE) return;
    R1 = (uint32_t)OBJECT(AR6)->frame;
    AR1 = OBJECT(AR6)->animation;
    AR6 = ar6;
    AR5 = ar5;
    R0 = (uint32_t)OBJECT(AR6)->frame;
    AR0 = OBJECT(AR6)->animation;
}

/* An animation from its first frame on. */
static void animation_begin(ref animation) {
    OBJECT(AR6)->animation = animation;
    OBJECT(AR6)->frame = 0;
    R0 = 0;
}

/* ---- what parts do by themselves ------------------------------------------------------------------ */

/* One frame of a part's motion. A step of its script is a word: the mesh to show, how many frames until the next step,
 * and in the top bit whether a routine is to be called, whose address follows. */
static void motion_step(kr_ctx *c, ref part, ref motion) {
    spend(ROUTINE);
    struct part *p = PART(part);
    struct motion *m = MOTION(motion);
    AR3 = part;
    AR4 = motion;
    R0 = m->flags;
    if (m->flags & (MOVES | TURNS)) {
        AR2 = part + offsetof(struct part, position) / 4;
        if (m->flags & MOVES) vector_add(&p->position, &m->velocity, &p->position);
        if (m->flags & TURNS) {
            AR2 = part + offsetof(struct part, angles) / 4;
            angles_add(&p->angles, &m->spin, &p->angles);
        }
        AR0 = part;
        AR1 = motion;
    }

    R3 = m->script;
    if (!m->script) return;
    int waits = m->wait > 0;
    R1 = (uint32_t)--m->wait;
    R0 = m->next;
    if (waits) return;
    if (!m->next) R0 = R3;
    AR2 = R0;
    R2 = *VIEW(uint32_t, AR2);
    if (!R2) {                                     /* the end: from the beginning again */
        AR2 = R3;
        R2 = *VIEW(uint32_t, AR2);
    }
    m->next = ++AR2;
    uint32_t step = R2;
    R2 = step & 0xFFFFFF;
    if (R2) {
        R0 = R2 >> 2;
        part_set_mesh(part, R0);
    }
    set_flag(CARRY, (int32_t)step < 0);
    m->wait = (int32_t)(step << 1 >> 25) - 1;
    R1 = (uint32_t)m->wait;
    if ((int32_t)step >= 0) return;

    uint32_t call = *VIEW(uint32_t, AR2);
    m->next = ++AR2;
    c->r[4] = R0 = (uint32_t)((int32_t)call >> 24);
    R1 = call & 0xFFFFFF;
    port_call(c, R1);
}

/* One frame for all the parts of object AR0 that have a motion. */
static void object_step_motions(kr_ctx *c) {
    spend(ROUTINE);
    const struct object *o = VIEW(struct object, AR0);
    if (o->numbered) {
        AR6 = o->numbered;
        if (!(o->flags & HELD)) {
            for (int32_t left = (int32_t)*VIEW(uint32_t, AR6++) - 1; left >= 0;) {
                ref part = *VIEW(ref, AR6++);
                if ((int32_t)part > 0) {
                    AR0 = part;
                    AR1 = VIEW(struct part, part)->motion;
                    if (AR1) motion_step(c, part, AR1);
                    if (LEAVE) return;
                }
                if (--left >= 0) spend(28);
            }
        }
    }
    set_flag(CARRY, 0);
}

/* Gives parts of object AR0 the scripts in a list: a number and the address of a script in each word, then 0. */
static void object_set_scripts(void) {
    spend(ROUTINE);
    ref object = AR0, list = AR1, kept = AR6;
    AR6 = object;
    for (ref at = list; (R0 = *VIEW(uint32_t, at++));) {
        spend(ROUTINE);
        R1 = R0 >> 24;
        ref script = (R0 & 0xFFFFFF) >> 2;
        R0 = R1;
        ref part = object_find_part(object, R1);
        if (!part) {
            spend(34);
            continue;
        }
        R0 = VIEW(struct part, part)->motion;
        if (!R0) {
            spend(45);
            continue;
        }
        motion_set_script(R0, script);
        spend(59);
    }
    AR0 = object;
    AR1 = list;
    AR6 = kept;
}

/* ---- where they stand in the game ------------------------------------------------------------------ */

PORT(8c0692a0, 24) { (void)c; angles_unpack(VECTOR(AR2), R0); }
PORT(8c068c00, 12000) { (void)c; part_unpack_angles(); }
PORT(8c068cc0, 12000) { (void)c; part_unpack_places(); }
PORT(8c069140, 6000) { (void)c; parts_unpack_angles(); }

PORT(8c068dc0, 24) { (void)c; frame_after(AR6, AR0, (int32_t)R0); }
PORT(8c068ee0, 48) { (void)c; object_step((int32_t)R0); }
PORT(8c068ec0, 72) { (void)c; spend(ROUTINE); object_step(1); }

/* One frame of an object's animation, for the walk over those that move by themselves. */
PORT(8c0690c0, 9000) {
    uint32_t ar6 = AR6;
    spend(ROUTINE);
    AR6 = AR0;
    port_call(c, 0x8C068F40u);
    if (LEAVE) return;
    spend(ROUTINE);
    object_step(1);
    AR6 = ar6;
    set_flag(CARRY, 0);
}

PORT(8c098ee0, 9000) { frame_show(c); }
PORT(8c0989e0, 24) { (void)c; frame_set(0); }
PORT(8c098a60, 24) { (void)c; frame_set(1); }
PORT(8c098a20, 48) { (void)c; frame_set_last(); }
PORT(8c098ba0, 72) { (void)c; frame_forward(); }
PORT(8c098b20, 96) { (void)c; frame_next(); }
PORT(8c098b60, 9100) { frame_play(c); }
PORT(8c098ca0, 9100) { frame_play_fast(c); }
PORT(8c098aa0, 9100) { frame_play_back(c); }
PORT(8c098e60, 9100) { frame_go(c, R0); }
PORT(8c098c60, 9100) { frame_go_next(c); }
PORT(8c098ea0, 9100) { frame_go(c, R5); }
PORT(8c096860, 9000) { frame_run(c); }
PORT(8c096820, 9000) { frame_run_new(c); }
PORT(8c0968e0, 9000) { frame_run_back(c); }
/* One that waits to be played. */
void animation_waits(ref animation) {
    spend(2 * ROUTINE);
    AR0 = AR6;
    object_stop(AR0);
    AR0 = animation;
    animation_begin(AR0);
}
PORT(8c0a80a0, 100) { animation_waits(c->r[4]); }

/* One that goes on by itself. */
void animation_run(void) {
    spend(ROUTINE);
    animation_begin(AR1);
    object_start(AR6);
}
PORT(8c139be0, 96) { (void)c; animation_run(); }
void animation_runs(ref animation) { spend(ROUTINE); AR1 = animation; animation_run(); }
PORT(8c0a8140, 120) { animation_runs(c->r[4]); }

PORT(8c09e200, 18300) { both_play(c, frame_play_fast); }
PORT(8c0e06a0, 18300) { both_play(c, frame_play); }
PORT(8c0e0780, 18300) { both_play(c, frame_play_back); }

PORT(8c069a00, 300) { (void)c; object_displace(AR6, AR0); }
PORT(8c069960, 330) { (void)c; object_settle(AR6); }
PORT(8c069800, 400) { (void)c; object_animate(AR6, AR1, (int32_t)R0); }
PORT(8c0693a0, 20000) { (void)c; object_blend_from(); }
PORT(8c069340, 20000) { (void)c; object_blend(); }

PORT(8c06a6e0, 22000) { motion_step(c, AR0, AR1); }
PORT(8c06a600, 20000) { object_step_motions(c); }
PORT(8c06a920, 9000) { (void)c; object_set_scripts(); }
PORT(8c06a5c0, 24) { (void)c; spend(ROUTINE); R0 = MOTION(AR1)->flags |= 0x400; }
