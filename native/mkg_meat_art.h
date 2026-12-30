/* Render the player's own SHARE3_G and fighter meshes at portrait resolution.
 * MK Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_MEAT_ART_H
#define MKG_MEAT_ART_H

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

enum { MEAT_SIDE = 256, MEAT_SS = 512, MEAT_GEO_BYTES = 276192, MEAT_IMG_BYTES = 524352 };

typedef struct {
    float x, y, z;
} meat_vec;
typedef struct {
    meat_vec origin, x, y, z;
} meat_pose;
typedef struct {
    meat_vec pos, n;
    float u, v;
} meat_vertex;
typedef struct {
    const uint8_t *img;
    unsigned geo_bytes, img_height; /* zero selects SHARE3_G */
    float depth[MEAT_SS * MEAT_SS];
    uint8_t rgb[MEAT_SS * MEAT_SS][3];
} meat_canvas;

static uint32_t meat_word(const uint8_t *s) {
    return s[0] | (uint32_t)s[1] << 8 | (uint32_t)s[2] << 16 | (uint32_t)s[3] << 24;
}

static meat_vec meat_add(meat_vec a, meat_vec b) { return (meat_vec){a.x + b.x, a.y + b.y, a.z + b.z}; }

static meat_vec meat_scale(meat_vec a, float f) { return (meat_vec){a.x * f, a.y * f, a.z * f}; }

static meat_vec meat_rotate(meat_pose t, float x, float y, float z) {
    return meat_add(meat_scale(t.x, x), meat_add(meat_scale(t.y, y), meat_scale(t.z, z)));
}

static meat_pose meat_turn(meat_vec origin, float angle, float roll, float tilt) {
    float c = cosf(angle), s = sinf(angle), a = cosf(roll), b = sinf(roll);
    float d = cosf(tilt), e = sinf(tilt);
    meat_pose t = {origin, {c * a, c * b, -s}, {-b, a, 0}, {s * a, s * b, c}};
    meat_vec up = t.y, out = t.z;
    t.y = meat_add(meat_scale(up, d), meat_scale(out, e));
    t.z = meat_add(meat_scale(out, d), meat_scale(up, -e));
    return t;
}

static float meat_sat(float x) { return fminf(fmaxf(x, 0), 1); }

/* Bilinear sample of a 512-wide ARGB1555 sheet. */
static meat_vec meat_sample(const meat_canvas *canvas, float u, float v) {
    unsigned h = canvas->img_height ? canvas->img_height : 512;
    float x = 511.999f * meat_sat(u), y = (h - .001f) * meat_sat(v);
    unsigned ix = (unsigned)x, iy = (unsigned)y;
    meat_vec color = {0};
    for (unsigned j = 0; j < 4; ++j) {
        unsigned tx = ix + ((j & 1) && ix < 511), ty = iy + ((j & 2) && iy + 1 < h);
        float w = (j & 1 ? x - ix : 1 - (x - ix)) * (j & 2 ? y - iy : 1 - (y - iy));
        const uint8_t *addr = canvas->img + 2 * (512 * ty + tx);
        unsigned px = addr[0] | (unsigned)addr[1] << 8;
        meat_vec tap = {(px >> 10) & 31, (px >> 5) & 31, px & 31};
        color = meat_add(color, meat_scale(tap, w / 31));
    }
    return color;
}

static void meat_triangle(meat_canvas *canvas, meat_vertex a, meat_vertex b, meat_vertex c) {
    float ax = a.pos.x, ay = a.pos.y;
    float bx = b.pos.x - ax, by = b.pos.y - ay, cx = c.pos.x - ax, cy = c.pos.y - ay;
    float det = bx * cy - by * cx;
    if (fabsf(det) < 0.0001f) return;
    int left = (int)fmaxf(0, ceilf(ax + fminf(0, fminf(bx, cx))));
    int right = (int)fminf(MEAT_SS - 1, ax + fmaxf(0, fmaxf(bx, cx)));
    int top = (int)fmaxf(0, ceilf(ay + fminf(0, fminf(by, cy))));
    int bottom = (int)fminf(MEAT_SS - 1, ay + fmaxf(0, fmaxf(by, cy)));
    for (int y = top; y <= bottom; ++y) {
        for (int x = left; x <= right; ++x) {
            float wb = ((x - ax) * cy - (y - ay) * cx) / det;
            float wc = ((y - ay) * bx - (x - ax) * by) / det, wa = 1 - wb - wc;
            if (wa < 0 || wb < 0 || wc < 0) continue;
            unsigned k = y * MEAT_SS + x;
            float z = wa * a.pos.z + wb * b.pos.z + wc * c.pos.z + 4;
            if (z <= canvas->depth[k]) continue;
            canvas->depth[k] = z;
            meat_vec n = meat_add(meat_scale(a.n, wa), meat_add(meat_scale(b.n, wb), meat_scale(c.n, wc)));
            n = meat_scale(n, 1 / sqrtf(0.00001f + n.x * n.x + n.y * n.y + n.z * n.z));
            meat_vec col =
                meat_sample(canvas, wa * a.u + wb * b.u + wc * c.u, wa * a.v + wb * b.v + wc * c.v);
            float key = meat_sat(.52f * n.z - .51f * n.x - .68f * n.y);
            float rim = meat_sat(.92f * n.x - .37f * n.y - .15f * n.z);
            float diffuse = .29f + .94f * key + .54f * rim;
            float shine =
                .37f * powf(meat_sat(.86f * n.z - .32f * n.x - .395f * n.y), 28) + .19f * powf(rim, 9);
            /* The Gold fighters have lighting baked into their pages.
             * Let the shadow side of the face retain its original hue. */
            if (canvas->img_height == 256) {
                diffuse = .44f + .88f*key + .65f*rim + .20f*meat_sat(n.z);
                shine += .14f * powf(meat_sat(.53f*n.x - .54f*n.y + .65f*n.z), 22);
                shine *= .65f;
            }
            canvas->rgb[k][0] = (uint8_t)(255 * meat_sat(col.x * diffuse + shine));
            canvas->rgb[k][1] = (uint8_t)(255 * meat_sat(col.y * diffuse + shine * .86f));
            canvas->rgb[k][2] = (uint8_t)(255 * meat_sat(col.z * diffuse + shine * .79f));
        }
    }
}

/* A GEO record points from its second word to a series of triangle strips.
 * Vertex records contain a normal, a local position and two texture coordinates. */
static int meat_part(meat_canvas *canvas, const uint8_t *geo, unsigned id, meat_pose pose, float width,
                     float height) {
    unsigned bytes = canvas->geo_bytes ? canvas->geo_bytes : MEAT_GEO_BYTES;
    if (bytes < 64 || id > (bytes - 64) / 32) return 0;
    uint32_t entry = (id + 1) * 32;
    unsigned strips = meat_word(geo + entry) >> 16;
    uint32_t offset = meat_word(geo + entry + 4);
    if (offset >= bytes - entry - 4 || !strips || strips > 64) return 0;
    offset += entry + 4;
    for (unsigned s = 0; s < strips; s++) {
        if (offset > bytes - 32) return 0;
        unsigned count = meat_word(geo + offset + 4) >> 16;
        offset += 32;
        if (count < 3 || count > 1024 || count > (bytes - offset) / 32) return 0;
        meat_vertex tri[3];
        for (unsigned j = 0; j < count; ++j, offset += 32) {
            float f[8];
            for (unsigned i = 0; i < 8; ++i) {
                uint32_t bits = meat_word(geo + offset + 4 * i);
                memcpy(&f[i], &bits, 4);
                if (!(fabsf(f[i]) <= 2)) return 0;
            }
            meat_vertex *v = &tri[j % 3];
            v->pos = meat_add(pose.origin, meat_rotate(pose, f[3], f[4], f[5]));
            v->pos.x = MEAT_SS * v->pos.x / width - .5f;
            v->pos.y = MEAT_SS * v->pos.y / height - .5f;
            v->n = meat_rotate(pose, f[0], f[1], f[2]);
            v->u = f[6];
            v->v = f[7];
            if (j >= 2) meat_triangle(canvas, tri[0], tri[1], tri[2]);
        }
    }
    return 1;
}

static void portrait_resolve(uint8_t *rgba, const meat_canvas *canvas) {
    for (unsigned y = 0; y < MEAT_SIDE; ++y)
        for (unsigned x = 0; x < MEAT_SIDE; ++x) {
            unsigned sum[3] = {0}, n = 0;
            for (unsigned t = 0; t < 4; ++t) {
                unsigned k = (2 * y + t / 2) * MEAT_SS + 2 * x + t % 2;
                if (!canvas->depth[k]) continue;
                for (int i = 0; i < 3; ++i)
                    sum[i] += canvas->rgb[k][i];
                ++n;
            }
            for (int i = 0; i < 3; ++i)
                rgba[i] = n ? sum[i] / n : 0;
            rgba[3] = n * 255 / 4;
            rgba += 4;
        }
}

/* The part list at 8C58B3A4 points to SHARE3_G via 8C58A1D8.
 * Both face and sternum look down local -Z. Pose the chest around
 * the skull pivot, then position each arm from shoulder to wrist. */
static int meat_paint(uint8_t *rgba, const uint8_t *geo, const uint8_t *img, int vs) {
    if (meat_word(geo) != 0x76312e30 || meat_word(geo + 4) != MEAT_GEO_BYTES || meat_word(geo + 8) != 143 ||
        meat_word(img) != 0x76312e30 || meat_word(img + 4) != MEAT_IMG_BYTES ||
        meat_word(img + 32) != 0x02000200)
        return 0;
    meat_canvas *canvas = calloc(1, sizeof *canvas);
    if (!canvas) return 0;
    canvas->img = img + 64;
    float width = vs ? .634f : .326f, height = vs ? .578f : .318f;
    meat_vec pivot = {width * (vs ? .42f : .395f), .17f, 0};
    meat_pose head = meat_turn(pivot, vs ? .83f : .65f, .135f, .036f);
    head.z = meat_scale(head.z, -1);
    meat_pose chest = meat_turn(pivot, vs ? .56f : .48f, .237f, .00f);
    chest.z = meat_scale(chest.z, -1);
    chest.origin = meat_add(pivot, meat_rotate(chest, .019f, .509f, -.139f));
    meat_vec shoulder = meat_add(chest.origin, meat_rotate(chest, -.206f, -.315f, .097f));
    meat_vec rear_shoulder = meat_add(chest.origin, meat_rotate(chest, .206f, -.315f, .094f));
    meat_pose upper = meat_turn(shoulder, .22f, 3.11f, -.91f);
    meat_pose rear = meat_turn(rear_shoulder, .08f, 2.86f, -.71f);
    meat_vec elbow = meat_add(rear.origin, meat_rotate(rear, 0, -.306f, 0));
    meat_pose guard = meat_turn(elbow, .03f, .25f, -.60f);
    meat_vec wrist = meat_add(elbow, meat_rotate(guard, 0, -.258f, 0));
    meat_pose hand = meat_turn(wrist, 1.56f, -.45f, -.72f);
    meat_vec front_elbow = meat_add(shoulder, meat_rotate(upper, 0, -.315f, 0));
    meat_pose front = meat_turn(front_elbow, .17f, 1.34f, .40f);
    meat_vec front_wrist = meat_add(front_elbow, meat_rotate(front, 0, -.27f, 0));
    meat_pose palm = meat_turn(front_wrist, -1.29f, .78f, -.03f);
    int ok = meat_part(canvas, geo, 36, chest, width, height) &&
             meat_part(canvas, geo, 37, head, width, height) &&
             (!vs || (meat_part(canvas, geo, 41, upper, width, height) &&
                      meat_part(canvas, geo, 42, front, width, height) &&
                      meat_part(canvas, geo, 43, palm, width, height) &&
                      meat_part(canvas, geo, 38, rear, width, height) &&
                      meat_part(canvas, geo, 39, guard, width, height) &&
                      meat_part(canvas, geo, 40, hand, width, height)));
    if (ok) portrait_resolve(rgba, canvas);
    free(canvas);
    return ok;
}
#endif
