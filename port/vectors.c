/* Angles, vectors and rotations.
 *
 * Angles are radians. Sine, cosine and arctangent come from tables of 2,048 steps to a turn. A vector is three floats; a
 * rotation is nine, row by row.
 *
 * The order of the operations matters: the game rounds towards zero, and a sum taken in another order can differ
 * in its last bit, which then grows. Every expression here follows the order of the original.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define steps_per_radian GLOBAL(float, 0x8C316400u)
#define sine_table       GLOBAL(ref, 0x8C316404u)
#define cosine_table     GLOBAL(ref, 0x8C316408u)  /* the same table: a cosine is read 512 steps on */
#define units_per_radian GLOBAL(float, 0x8C316420u)    /* 65,536 units to a turn */
#define radians_per_unit GLOBAL(float, 0x8C316424u)
#define arctangent_table GLOBAL(ref, 0x8C316428u)
#define octant_table     GLOBAL(ref, 0x8C31642Cu)      /* a sign and an angle to add for each eighth of a turn */
#define trig_scratch     GLOBAL(ref, 0x8C31554Cu)

/* What the CPU's float-to-integer instruction gives. */
static int32_t whole(float x) { return (int32_t)kr_ftrc_f(x); }
static float table(ref start, int32_t i) { return *VIEW(float, start + (uint32_t)i); }

/* ---- angles ------------------------------------------------------------------------------------ */

/* An angle brought into the turn from 0 up. */
float angle_wrap(float angle) {
    int32_t units = whole(units_per_radian * angle) & 0xFFFF;
    return radians_per_unit * (float)units;
}

static float sine(float angle) { return table(sine_table, whole(steps_per_radian * angle)); }
static float cosine(float angle) { return table(cosine_table, (whole(steps_per_radian * angle) + 512) & 2047); }

/* The angle from a to b taken the short way round, for each axis. */
void angles_between(struct vector *out, const struct vector *a, const struct vector *b) {
    const float *from = &b->x, *to = &a->x;
    float *turn = &out->x;
    for (int i = 0; i < 3; i++) {
        float d = to[i] - from[i];
        F0 = turn_back(d);
        if ((d < 0.0f ? -d : d) > half_turn) d = F0 + d;
        turn[i] = F1 = d;
        if (i < 2) spend(58);
    }
    RC = 0xFFFFFFFFu;
}

/* The direction of (x, y): 0 along y, a quarter turn along x. */
static float direction(float x, float y) {
    float ax = x < 0.0f ? -x : x, ay = y < 0.0f ? -y : y;
    int octant = (x < 0.0f ? 2 : 0) + (y < 0.0f ? 4 : 0);
    float over = y, under = x;
    if (ay > ax) {
        over = x;
        under = y;
        octant++;
    }
    float ratio = under == 0.0f ? 0.0f : over / under;
    if (ratio < 0.0f) ratio = -ratio;
    float angle = table(arctangent_table, whole(ratio * 512.0f));
    if (table(octant_table, 2 * octant) < 0.0f) angle = -angle;
    return table(octant_table, 2 * octant + 1) + angle;
}

/* ---- numbers ----------------------------------------------------------------------------------- */

static float divide(float a, float b) { return b == 0.0f ? 0.0f : a / b; }
static float inverse(float a) { return a == 0.0f ? 0.0f : 1.0f / a; }
static float root(float a) { return a > 0.0f ? sqrtf(a) : a; }

/* ---- vectors ----------------------------------------------------------------------------------- */

void vector_add(struct vector *out, const struct vector *a, const struct vector *b) {
    spend(ROUTINE);
    out->x = a->x + b->x;
    out->y = a->y + b->y;
    out->z = a->z + b->z;
}

void angles_add(struct vector *out, const struct vector *a, const struct vector *b) {
    spend(4 * ROUTINE);
    out->x = angle_wrap(a->x + b->x);
    out->y = angle_wrap(a->y + b->y);
    out->z = F0 = angle_wrap(a->z + b->z);
}

/* Its square is left in R2 and that of z in R1: some of the game's code goes on from those. */
static float length(const struct vector *v) {
    F1 = v->z * v->z;
    F2 = F1 + (v->y * v->y + v->x * v->x);
    return root(F2);
}

void vector_subtract(struct vector *out, const struct vector *a, const struct vector *b) {
    spend(ROUTINE);
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

/* Each part of v held between -limit and limit. */
void vector_limit(struct vector *out, const struct vector *v, float limit) {
    const float *in = &v->x;
    float *o = &out->x;
    for (int i = 0; i < 3; i++) {
        float x = in[i];
        o[i] = F2 = 0.0f > x ? (-limit > x ? -limit : x) : (x > limit ? limit : x);
        if (i < 2) spend(30);
    }
    F1 = -limit;
    RC = 0xFFFFFFFFu;
}

/* ---- rotations --------------------------------------------------------------------------------- */

/* The sines and cosines of three angles, left where the game keeps them. The angles are never negative; the original
 * would read a sine from outside the console's memory, as 0. */
struct trig { float s[3], c[3]; };
static const struct trig *trig_of(const struct vector *angles) {
    struct trig *t = EDIT(struct trig, trig_scratch);
    const float *a = &angles->x;
    float scale = steps_per_radian;
    for (int i = 0; i < 3; i++) {
        int32_t step = whole(scale * a[i]);
        t->s[i] = step < 0 ? 0.0f : table(sine_table, step);
        t->c[i] = table(cosine_table, (step + 512) & 2047);
        if (i < 2) spend(55);
    }
    return t;
}

static void rotation_none(struct rotation *r) { *r = (struct rotation){{1, 0, 0, 0, 1, 0, 0, 0, 1}}; }

static void rotation_make(struct rotation *out, const struct vector *angles) {
    const struct trig *t = trig_of(angles);
    RC = 0xFFFFFFFFu;
    const float *s = t->s, *c = t->c;
    out->m[0] = c[1] * c[2] - s[2] * (s[1] * s[0]);
    out->m[1] = c[1] * s[2] + c[2] * (s[1] * s[0]);
    out->m[2] = s[1] * -c[0];
    out->m[3] = s[2] * -c[0];
    out->m[4] = c[0] * c[2];
    out->m[5] = s[0];
    out->m[6] = F3 = s[1] * c[2] + s[2] * (c[1] * s[0]);
    F1 = s[1] * s[2];
    out->m[7] = F2 = F1 - c[2] * (c[1] * s[0]);
    out->m[8] = F0 = c[1] * c[0];
}

void rotation_from_angles_or_none(struct rotation *out, const struct vector *angles) {
    spend(2 * ROUTINE);
    if (angles->x == 0.0f && angles->y == 0.0f && angles->z == 0.0f) {
        F0 = angles->z;
        rotation_none(out);
    } else {
        rotation_make(out, angles);
    }
}

void rotation_from_angles(ref out, ref angles) {
    spend(ROUTINE);
    rotation_make(EDIT(struct rotation, out), VIEW(struct vector, angles));
}

/* About the upright axis only. */
static void rotation_upright(struct rotation *out, float s, float c) {
    *out = (struct rotation){{c, 0, -s, 0, 1, 0, s, 0, c}};
}

/* The rotation's columns times v: into its frame. */
static void turn(struct vector *out, const struct rotation *r, const struct vector *v) {
    const float *m = r->m;
    float x = v->x, y = v->y, z = v->z;
    F0 = y * m[7];
    float a = z * m[2] + (x * m[0] + y * m[1]);
    float b = z * m[5] + (x * m[3] + y * m[4]);
    float d = y * m[7] + (z * m[8] + x * m[6]);
    *out = (struct vector){a, b, d};
}

void rotate_and_add(struct vector *out, const struct rotation *r, const struct vector *v, const struct vector *add) {
    spend(ROUTINE);
    struct vector turned;
    turn(&turned, r, v);
    F1 = add->x + turned.x;
    F2 = add->y + turned.y;
    F3 = add->z + turned.z;
    *out = (struct vector){F1, F2, F3};
}

void rotate(ref to, ref rotation, ref v) {
    spend(ROUTINE);
    struct vector *out = VECTOR(to);
    turn(out, VIEW(struct rotation, rotation), VIEW(struct vector, v));
    F2 = out->x;
    F3 = out->y;
    F1 = out->z;
}

/* ---- the same as whole routines of the game --------------------------------------------------------- */

float angle_wrap_r0(float angle) { spend(ROUTINE); return F0 = angle_wrap(angle); }
float cosine_of(float angle)     { spend(ROUTINE); F2 = angle_wrap(angle); return F0 = cosine(F2); }
float sine_of(float angle)       { spend(ROUTINE); F2 = angle_wrap(angle); return F0 = sine(F2); }
/* Of the angle in R2: the sine in R0 and the cosine in R1. */
void sine_and_cosine(void) {
    spend(ROUTINE);
    F2 = angle_wrap(F2);
    F1 = cosine(F2);
    F0 = sine(F2);
}
float direction_of(float x, float z) { spend(ROUTINE); return F0 = direction(x, z); }
float inverse_of(float number)   { spend(ROUTINE); return F0 = inverse(number); }
float root_of(float number)      { spend(ROUTINE); return F0 = root(number); }
float divide_of(float a, float b) { spend(ROUTINE); return F0 = divide(a, b); }

/* ---- where they stand in the game ---------------------------------------------------------------- */

#define IN(r)          VIEW(struct vector, r)
#define ROTATION(r)    EDIT(struct rotation, r)
#define ROTATION_IN(r) VIEW(struct rotation, r)

PORT(8c068ae0, 24) { (void)c; angle_wrap_r0(F0); }

PORT(8c08e820, 24) { (void)c; cosine_of(F2); }
PORT(8c08e8e0, 24) { (void)c; sine_of(F2); }
PORT(8c08e980, 24) { (void)c; sine_and_cosine(); }
PORT(8c08ea40, 24) { (void)c; direction_of(F2, F3); }
void angles_wrap(void) {
    spend(ROUTINE);
    struct vector *v = VECTOR(AR0);
    *v = (struct vector){angle_wrap(v->x), angle_wrap(v->y), F0 = angle_wrap(v->z)};
}
PORT(8c08ebc0, 24) { (void)c; angles_wrap(); }

/* The same by adding and taking away whole turns, however many it takes. */
static float down_to(float angle, float most, unsigned turn) {
    for (; angle > most; spend(turn)) angle = angle - full_turn;
    return angle;
}
void angles_half(ref angles) {
    static const uint8_t down[] = {13, 9, 9}, up[] = {9, 9, 8};
    spend(ROUTINE);
    float *a = &VECTOR(angles)->x;
    for (int i = 0; i < 3; i++) {
        float angle = down_to(a[i], half_turn, down[i]);
        for (; !(angle > GLOBAL(float, 0x8C31641Cu)); spend(up[i])) angle = full_turn + angle;
        a[i] = F0 = angle;
    }
}
void angles_whole(ref angles) {
    static const uint8_t down[] = {11, 7, 7}, up[] = {8, 8, 7};
    spend(ROUTINE);
    float *a = &VECTOR(angles)->x;
    for (int i = 0; i < 3; i++) {
        float angle = down_to(a[i], full_turn, down[i]);
        for (; 0.0f > angle; spend(up[i])) angle = full_turn + angle;
        a[i] = F0 = angle;
    }
}
PORT(8c09ade0, 5000) { angles_half(c->r[4]); }
PORT(8c09aee0, 5000) { angles_whole(c->r[4]); }
void rotation_upright_of(ref out) {
    spend(3 * ROUTINE);
    F2 = angle_wrap(angle_wrap(F2));
    rotation_upright(ROTATION(out), sine(F2), cosine(F2));
}
PORT(8c08ec80, 72) { (void)c; rotation_upright_of(AR2); }
PORT(8c08ed80, 48) { (void)c; spend(2 * ROUTINE); F0 = length(IN(AR0)); }
void vector_normalize(void) {                      /* AR0 */
    spend(4 * ROUTINE);
    struct vector *v = VECTOR(AR0);
    float scale = F0 = inverse(length(v));
    *v = (struct vector){v->x * scale, v->y * scale, v->z * scale};
}
PORT(8c08ede0, 96) { (void)c; vector_normalize(); }
void distance_on_ground(void) {
    spend(2 * ROUTINE);
    const struct vector *a = IN(R2), *b = IN(AR2);
    float dx = a->x - b->x, dz = a->z - b->z;
    AR0 = R2;
    F0 = root(dz * dz + dx * dx);
}
PORT(8c08ee60, 48) { (void)c; distance_on_ground(); }

PORT(8c08ef20, 24) { (void)c; spend(ROUTINE); rotation_none(ROTATION(AR0)); }
PORT(8c08ef80, 158) { (void)c; rotation_from_angles_or_none(ROTATION(AR0), IN(AR1)); }
PORT(8c08f000, 134) { (void)c; rotation_from_angles(AR0, AR1); }

PORT(8c08fca0, 24) { (void)c; vector_subtract(VECTOR(AR0), IN(AR1), IN(AR2)); }
PORT(8c08fd20, 24) { (void)c; vector_add(VECTOR(AR0), IN(AR1), IN(AR2)); }
void vector_middle(void) {
    spend(ROUTINE);
    const struct vector *a = IN(AR1), *b = IN(AR2);
    struct vector *out = VECTOR(AR0);
    out->x = (a->x + b->x) * 0.5f;
    out->y = (a->y + b->y) * 0.5f;
    out->z = (a->z + b->z) * 0.5f;
}
PORT(8c08fda0, 24) { (void)c; vector_middle(); }
/* Under which angles the direction is seen: how far down, and to which side. */
static void angles_along(const struct vector *way) {
    spend(ROUTINE);
    F2 = way->z;
    F3 = way->x;
    VECTOR(AR0)->y = direction_of(F2, F3);
    F2 = F2 * F2;
    F3 = F3 * F3;
    F2 = F3 + F2;
    F2 = root_of(F2);
    F3 = -way->y;
    VECTOR(AR0)->x = direction_of(F2, F3);
}
PORT(8c090620, 200) { (void)c; angles_along(IN(AR1)); }
void angles_towards(kr_ctx *c) {
    spend(ROUTINE);
    struct vector way;
    vector_subtract(&way, IN(AR1), IN(AR2));
    AR1 = REF(c->r[15]) - 7;                       /* a local variable */
    angles_along(&way);
}
PORT(8c090700, 200) { angles_towards(c); }
PORT(8c08fe20, 96) { (void)c; angles_add(VECTOR(AR0), IN(AR1), IN(AR2)); }
PORT(8c08fee0, 140) { (void)c; spend(ROUTINE); angles_between(VECTOR(AR0), IN(AR1), IN(AR2)); }
void vector_scale(void) {
    spend(ROUTINE);
    const struct vector *v = IN(AR1);
    struct vector *out = VECTOR(AR0);
    float scale = F0;
    out->x = F1 = v->x * scale;
    out->y = F2 = v->y * scale;
    out->z = F0 = v->z * scale;
}
PORT(8c08ffe0, 24) { (void)c; vector_scale(); }
void vector_vary(void) {
    spend(ROUTINE);
    float *axis = &VECTOR(AR0)->x;
    for (int i = 0; i < 3; i++) {
        F0 = F2 - F1;
        random_float(F0);
        F0 = F1 + F0;
        axis[i] = F0 = axis[i] * F0;
    }
}
PORT(8c090780, 100) { (void)c; vector_vary(); }
void vector_negate(ref at) {
    spend(ROUTINE);
    struct vector *v = VECTOR(at);
    *v = (struct vector){-v->x, -v->y, -v->z};
}
PORT(8c090080, 24) { (void)c; vector_negate(AR0); }
PORT(8c090320, 24) { (void)c; rotate(AR0, AR1, AR2); AR1 += 7; }
PORT(8c090480, 24) { (void)c; rotate_and_add(VECTOR(AR0), ROTATION_IN(AR1), IN(AR2), IN(AR3)); AR1 += 7; }
PORT(8c090860, 84) { (void)c; spend(ROUTINE); vector_limit(VECTOR(AR0), IN(AR1), F0); }
PORT(8c090920, 24) {
    (void)c;
    spend(ROUTINE);
    sine_table = cosine_table = 0x000C591C;
    arctangent_table = 0x000C611D;
    octant_table = 0x000C590C;
}

PORT(8c165a60, 24) { (void)c; divide_of(F0, F1); }
PORT(8c165ae0, 24) { (void)c; inverse_of(F0); }
PORT(8c165c00, 24) { (void)c; root_of(F2); }
PORT(8c165bc0, 48) { (void)c; spend(2 * ROUTINE); F2 = F0; F0 = root(F2); }
