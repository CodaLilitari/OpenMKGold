/* The two other orders for a three-axis turn, and composing turns.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* As in vectors.c the table has 2048 steps per turn. A quarter turn of
 * offset gives the cosine. The three sines precede the three cosines in
 * the game's scratch area even when no later operation needs that copy. */
struct turns { float sx, sy, sz, cx, cy, cz; };

static const struct turns *turns_of(const struct vector *angles) {
    const float scale = GLOBAL(float, 0x8C316400u);
    const ref sine = GLOBAL(ref, 0x8C316404u);
    const ref cosine = GLOBAL(ref, 0x8C316408u);
    const ref scratch = GLOBAL(ref, 0x8C31554Cu);
    const float axis[3] = {angles->x, angles->y, angles->z};
    for (int i = 0; i < 3; ++i) {
        uint32_t n = kr_ftrc_f(scale * axis[i]);
        /* Only the cosine wraps. For a sine the game forms an unsigned
         * word offset first, so a small negative angle runs past RAM. */
        ref at = sine + (n & 0x00FFFFFFu);
        *EDIT(float, scratch + i) = at < 0x01000000u ? *VIEW(float, at) : 0.0f;
        *EDIT(float, scratch + 3 + i) = *VIEW(float, cosine + ((n + 512) & 2047));
    }
    RC = UINT32_MAX;
    spend(2 * 55);
    return VIEW(struct turns, scratch);
}

static void turn_about_z_first(struct rotation *out, const struct turns *t) {
    const float a = t->sx * t->sy, b = t->cx * t->sy;
    float *m = out->m;
    m[0] = t->cy * t->cz;
    m[1] = a * t->cz + t->cx * t->sz;
    m[2] = t->sx * t->sz - b * t->cz;
    m[3] = F0 = t->sz * -t->cy;
    m[4] = F4 = t->cx * t->cz - a * t->sz;
    m[5] = t->sx * t->cz + b * t->sz;
    m[6] = F1 = t->sy;
    m[7] = F2 = t->cy * -t->sx;
    m[8] = F3 = t->cx * t->cy;
}

static void turn_about_x_first(struct rotation *out, const struct turns *t) {
    const float a = t->sx * t->sy, b = t->cx * t->sz, d = t->cx * t->cz;
    float *m = out->m;
    m[0] = t->cz * t->cy;
    m[1] = t->sz * t->cy;
    m[2] = -t->sy;
    m[3] = t->cz * a - b;
    m[4] = t->sz * a + d;
    m[5] = t->sx * t->cy;
    m[6] = t->sy * d + t->sx * t->sz;
    F0 = t->sx * t->cz;
    m[7] = F2 = t->sy * b - F0;
    m[8] = F1 = t->cx * t->cy;
}

typedef void (*turn_order)(struct rotation *, const struct turns *);
static void make_turn(turn_order order, int check_zero) {
    spend(check_zero ? 2 * ROUTINE : ROUTINE);
    const struct vector *angles = VIEW(struct vector, AR1);
    struct rotation *out = EDIT(struct rotation, AR0);
    if (check_zero && angles->x == 0.0f && angles->y == 0.0f && angles->z == 0.0f) {
        F0 = angles->z;
        *out = (struct rotation){{1, 0, 0, 0, 1, 0, 0, 0, 1}};
        return;
    }
    order(out, turns_of(angles));
}

PORT(8c08f3e0, 158) { (void)c; make_turn(turn_about_z_first, 1); }
PORT(8c08f460, 134) { (void)c; make_turn(turn_about_z_first, 0); }
PORT(8c08f860, 158) { (void)c; make_turn(turn_about_x_first, 1); }
PORT(8c08f8e0, 134) { (void)c; make_turn(turn_about_x_first, 0); }

/* AR0 and AR1 advance by a matrix. AR2 can be used for the next product. */
PORT(8c0900c0, 408) {
    (void)c;
    spend(ROUTINE + 2 * 192);
    const struct rotation *right = VIEW(struct rotation, AR2);
    for (int row = 0; row < 3; ++row) {
        /* The game writes each element after beginning the next. If
         * AR0 is also AR1, its first value has changed by column 3. */
        float previous = 0;
        for (int col = 0; col < 3; ++col) {
            const struct vector v = *VIEW(struct vector, AR1);
            F0 = v.x * right->m[col];
            F1 = v.z * right->m[6 + col];
            F2 = F1 + (F0 + v.y * right->m[3 + col]);
            if (col) *EDIT(float, AR0 + col - 1) = previous;
            previous = F2;
        }
        *EDIT(float, AR0 + 2) = previous;
        AR0 += 3;
        AR1 += 3;
    }
}
