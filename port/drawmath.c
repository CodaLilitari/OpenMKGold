/* Gold's renderer works with a current transform. Positions are multiplied by a 4 by 4
 * matrix; a direction or basis vector has w = 0 and a point has w = 1. The final three
 * elements of an affine transform are stored immediately after the 3 by 3 rotation.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drawmath.h"

/* Rows in game data, columns in the current transform. Keep the latter with the
 * context so that a save between parts and the enhancement hooks see it too. */
struct transform { float column[4][4]; };

static struct transform affine(const struct rotation *r, struct vector move, int transpose) {
    struct transform t = {0};
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i)
            t.column[j][i] = r->m[transpose ? j * 3 + i : i * 3 + j];
    t.column[3][0] = move.x;
    t.column[3][1] = move.y;
    t.column[3][2] = move.z;
    t.column[3][3] = 1.0f;
    return t;
}

static void install(kr_ctx *c, const struct transform *t) {
    memcpy(c->xf, t, sizeof *t);
}

/* Include the fourth term even for a direction, so signed zeroes and the
 * rounding of successive operations match the other routines in vectors.c. */
static void apply(const struct transform *t, const float *p, float *out) {
    for (int i = 0; i < 4; ++i)
        out[i] = t->column[0][i] * p[0] + t->column[1][i] * p[1] +
                 t->column[2][i] * p[2] + t->column[3][i] * p[3];
}

static struct transform compose(const struct transform *left, const struct transform *right) {
    struct transform out;
    for (int j = 0; j < 4; j++) apply(left, right->column[j], out.column[j]);
    return out;
}

float draw_dot(kr_ctx *c, const struct vector *a, const struct vector *b) {
    spend(ROUTINE);
    float d = a->x * b->x + a->y * b->y + a->z * b->z + 0.0f;
    kr_setf(c, 0, d);
    return d;
}
PORT(8c16e540, 24) { draw_dot(c, port_view(c->r[4]), port_view(c->r[5])); }

static struct vector transform_point(kr_ctx *c, const struct transform *t, struct vector p) {
    float in[4] = {p.x, p.y, p.z, 1.0f}, out[4];
    apply(t, in, out);
    memcpy(c->fr, out, sizeof out);
    return (struct vector){out[0], out[1], out[2]};
}

struct vector draw_turn(kr_ctx *c, const struct rotation *r, struct vector p) {
    spend(ROUTINE);
    struct transform t = affine(r, (struct vector){0}, 0);
    install(c, &t);
    return transform_point(c, &t, p);
}
PORT(8c16e560, 24) {
    GLOBAL(struct vector, c->r[4]) = draw_turn(c, port_view(c->r[6]), *(const struct vector *)port_view(c->r[5]));
}

void draw_product(kr_ctx *c, const struct rotation *a, struct vector move, const struct rotation *b, struct rotation *out) {
    spend(ROUTINE);
    struct transform left = affine(a, move, 0), right = affine(b, (struct vector){0}, 0);
    struct transform product = compose(&left, &right);
    install(c, &left);
    /* The caller keeps the translated origin in the last column. */
    memcpy(c->fr, &product, sizeof product);
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            out->m[i * 3 + j] = product.column[j][i];
}
PORT(8c16e5a0, 24) {
    draw_product(c, port_view(c->r[4]), *(const struct vector *)port_view(c->r[4] + 36), port_view(c->r[5]),
                 port_edit(c->r[6], sizeof(struct rotation)));
}

/* Take two points into local coordinates. */
PORT(8c16e620, 24) {
    spend(ROUTINE);
    struct transform t = affine(port_view(c->r[4]), (struct vector){0}, 1);
    install(c, &t);
    for (unsigned i = 0; i < 24; i += 12) {
        const struct vector *p = port_view(c->r[5] + i);
        GLOBAL(struct vector, c->r[6] + i) = transform_point(c, &t, *p);
    }
}
PORT(8c16e680, 24) {
    spend(ROUTINE);
    memcpy(&c->xf[12], port_view(c->r[4]), sizeof(struct vector));
    c->xf[15] = kr_f_bits(1.0f);
}

void draw_model(kr_ctx *c, const struct rotation *r, struct vector move, const float *projection) {
    spend(ROUTINE);
    struct transform camera, model = affine(r, move, 0);
    for (int j = 0; j < 4; ++j)
        for (int i = 0; i < 4; ++i)
            camera.column[j][i] = projection[4 * i + j];
    struct transform combined = compose(&camera, &model);
    memcpy(c->fr, &camera, sizeof camera);
    install(c, &combined);
}
PORT(8c16e6a0, 24) {
    draw_model(c, port_view(c->r[4]), *(const struct vector *)port_view(c->r[5]), port_view(c->r[6]));
}

struct vector draw_vertex(kr_ctx *c, struct vector p) {
    struct transform t;
    memcpy(&t, c->xf, sizeof t);
    return transform_point(c, &t, p);
}
struct vector draw_point(kr_ctx *c, struct vector p) {
    spend(ROUTINE);
    return draw_vertex(c, p);
}
PORT(8c16e700, 24) {
    GLOBAL(struct vector, c->r[5]) = draw_point(c, *(const struct vector *)port_view(c->r[4]));
}
PORT(8c16e714, 24) {
    struct vector q = draw_point(c, *(const struct vector *)port_view(c->r[4]));
    GLOBAL(float, c->r[5]) = q.x;
    GLOBAL(float, c->r[6]) = q.y;
    GLOBAL(float, c->r[7]) = q.z;
}

static void draw_place(kr_ctx *c) {
    spend(ROUTINE);
    struct vector *out = VECTOR(AR0);
    const struct vector *delta = VIEW(struct vector, AR3);
    *out = draw_turn(c, &draw_rotation, *VIEW(struct vector, AR2));
    out->x += delta->x;
    out->y += delta->y;
    out->z += delta->z;
}
PORT(8c166c00, 48) {
    draw_rotation = *VIEW(struct rotation, AR1);
    draw_place(c);
}
PORT(8c166cc0, 48) { draw_place(c); }

PORT(8c167d00, 48) {
    spend(ROUTINE);
    draw_rotation = *VIEW(struct rotation, AR1);
    draw_product(c, &draw_rotation, draw_origin, VIEW(struct rotation, AR2), EDIT(struct rotation, AR0));
}

/* The last jump in the game area enters the startup code. */
PORT(8c16e760, 24) {
    spend(ROUTINE);
    port_go_on(c, 0x8C16E76Cu);
}

/* These rotations use the 16-bit angle unit rather than vectors.c's 2,048-entry
 * table. There are three orders of axes and both signs of the XYZ rotation. */
struct wave { float s, c; };
static struct wave wave_of(kr_ctx *c, float angle, float scale) {
    spend(ROUTINE);
    c->fpul = kr_ftrc_f(scale * angle);
    kr_fsca(c, 0);
    return (struct wave){kr_f(c, 0), kr_f(c, 1)};
}
PORT(8c16e740, 24) {
    struct wave a = wave_of(c, kr_f(c, 4), GLOBAL(float, c->r[6]));
    GLOBAL(float, c->r[4]) = a.s;
    GLOBAL(float, c->r[5]) = a.c;
    c->r[0] = c->r[6];
}

enum axes { YXZ, ZYX, XYZ, XYZ_FORWARD };
static void orient(kr_ctx *c, struct vector p, enum axes order) {
    spend(ROUTINE);
    float unit = GLOBAL(float, 0x8C337B88u);
    struct wave x = wave_of(c, order == XYZ_FORWARD ? p.x : -p.x, unit);
    struct wave y = wave_of(c, order == XYZ_FORWARD ? p.y : -p.y, unit);
    struct wave z = wave_of(c, order == XYZ_FORWARD ? p.z : -p.z, unit);
    struct rotation *r = EDIT(struct rotation, AR0);
    FLAGS |= 0x30u;
    if (order == YXZ) {
        float syx = y.s * x.s, cyx = x.s * y.c;
        *r = (struct rotation){{
            y.c * z.c + syx * z.s, y.c * -z.s + syx * z.c, y.s * x.c,
            x.c * z.s, x.c * z.c, -x.s,
            -y.s * z.c + cyx * z.s, -y.s * -z.s + cyx * z.c, y.c * x.c
        }};
        c->r[0] = FLAGS;
    } else if (order == ZYX) {
        float czy = z.c * y.s, szy = z.s * y.s;
        *r = (struct rotation){{
            z.c * y.c, -z.s * x.c + czy * x.s, -z.s * -x.s + czy * x.c,
            z.s * y.c, z.c * x.c + szy * x.s, z.c * -x.s + szy * x.c,
            -y.s, x.s * y.c, y.c * x.c
        }};
        c->r[0] = FLAGS;
    } else {
        float sxy = -x.s * -y.s, cxy = -y.s * x.c;
        *r = (struct rotation){{
            y.c * z.c, y.c * -z.s, y.s,
            sxy * z.c + x.c * z.s, sxy * -z.s + x.c * z.c, -x.s * y.c,
            cxy * z.c + x.s * z.s, cxy * -z.s + x.s * z.c, x.c * y.c
        }};
        c->r[0] = 0x30u;
    }
}

static void orient_or_none(kr_ctx *c, enum axes order) {
    spend(ROUTINE);
    struct vector a = *VIEW(struct vector, AR1);
    /* Minus zero takes the long way around too. */
    if (kr_f_bits(a.x) || kr_f_bits(a.y) || kr_f_bits(a.z)) orient(c, a, order);
    else *EDIT(struct rotation, AR0) = (struct rotation){{1,0,0, 0,1,0, 0,0,1}};
}
PORT(8c16abe0, 120) { orient_or_none(c, YXZ); }
PORT(8c16ac80, 96)  { orient(c, *VIEW(struct vector, AR1), YXZ); }
PORT(8c16adc0, 120) { orient_or_none(c, ZYX); }
PORT(8c16ae60, 96)  { orient(c, *VIEW(struct vector, AR1), ZYX); }
PORT(8c16afa0, 120) { orient_or_none(c, XYZ); }
PORT(8c16b040, 96)  { orient(c, *VIEW(struct vector, AR1), XYZ); }
PORT(8c16b180, 96)  { orient(c, *VIEW(struct vector, AR1), XYZ_FORWARD); }

/* A part with a saved world rotation already has the nine values in its motion.
 * AR1 comes in pointing at the angles. One more word than the nine is read. */
PORT(8c16b2c0, 192) {
    spend(ROUTINE + 8 * 21);
    AR1 = VIEW(struct part, AR1 - offsetof(struct part, angles) / 4)->motion + offsetof(struct motion, turned) / 4;
    R0 = *VIEW(uint32_t, AR1++);
    for (int i = 0; i < 9; i++) {
        *EDIT(uint32_t, AR0 + i) = R0;
        R0 = *VIEW(uint32_t, AR1++);
    }
    c->r[0] = 0x8C2F3104u;
}
PORT(8c16b340, 120) {
    spend(ROUTINE);
    struct vector a = *VIEW(struct vector, AR1);
    AR1 = HALVED(c->r[15] - 20u);
    orient(c, a, ZYX);
}
