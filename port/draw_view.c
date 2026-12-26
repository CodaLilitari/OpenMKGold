/* Camera transforms, lighting and projection for the scene.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drawmath.h"

static void pick_pass(void) {
    spend(ROUTINE);
    uint32_t screen = REGISTER(0x8C2F3068u);
    REGISTER(0x8C337CA0u) = game_phase == 2 ? (screen == 6 || screen == 7) : (game_phase == 4 || screen == 11);
}
PORT(8c166b80, 24) { (void)c; pick_pass(); }

void draw_scale(struct rotation *matrix, float size) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 9; ++i) matrix->m[i] *= size;
}
PORT(8c1673e0, 24) { draw_scale(port_edit(c->r[4], sizeof(struct rotation)), kr_f(c, 4)); }

/* A modifier for the size of each fighter's parts. The two players have
 * separate tables. Part -20 shares its scale with part 2. */
void draw_resize(kr_ctx *c, ref part, int second) {
    spend(ROUTINE);
    if (!(AR6 & 0x180000u)) return;
    uint32_t n = VIEW(struct part, part)->number;
    if (n == (uint32_t)-20) n = 2;
    if (n - 1u >= 24) return;
    uint32_t base = second ? 0x8C337D18u : 0x8C337CA4u;
    F0 = *(const float *)port_view(base + (4 + n) * 4);
    if (F0 != 1.0f) {
        draw_scale(EDIT(struct rotation, AR2), F0);
        FLAGS |= 0x30u;
        c->r[0] = FLAGS;
    }
}
PORT(8c167440, 48) { draw_resize(c, c->r[4], 0); }
PORT(8c1674e0, 48) { draw_resize(c, c->r[4], 1); }

static void transpose(const struct rotation *r, struct rotation *out) {
    spend(ROUTINE);
    for (int i = 0; i < 9; ++i) out->m[i] = r->m[3 * (i % 3) + i / 3];
}
PORT(8c167580, 24) { transpose(port_view(c->r[4]), port_edit(c->r[5], sizeof(struct rotation))); }

PORT(8c1675e0, 264) {
    spend(ROUTINE);
    pick_pass();
    AR0 = HALVED(0x8C338038u);
    AR1 = the_camera + offsetof(struct object, angles) / 4;
    port_call(c, 0x8C16B040u);
    if (LEAVE) return;
    transpose(&draw_camera, &draw_inverse);
    /* The camera code in the game also needs both transforms. */
    spend(16 * 6);
    GLOBAL(struct rotation, 0x8C316334u) = draw_camera;
    GLOBAL(struct rotation, 0x8C316358u) = draw_inverse;
    AR1 = the_camera + offsetof(struct object, position) / 4;
    draw_eye = *VIEW(struct vector, AR1);
}

static uint32_t clamp_channel(int32_t level) {
    return level < 0 ? 0 : (level > 255 ? 255 : (uint32_t)level);
}

static void unit_vector(struct vector *v, float square) {
    float length = sqrtf(square);
    if (length > 0.0f) {
        float scale = 1.0f / length;
        v->x *= scale;
        v->y *= scale;
        v->z *= scale;
    }
}

/* The main light turns with the camera, the glow of an effect gets dimmer
 * with the square of the distance. Keep a copy of each world-space direction
 * for reuse when drawing the next part. */
void draw_lighting(kr_ctx *c) {
    spend(ROUTINE);
    const struct object *object = VIEW(struct object, AR0), *light = VIEW(struct object, AR1);
    REGISTER(0x8C337C80u) = draw_level * 96u >> 8;
    REGISTER(0x8C337C84u) = draw_fade;
    R0 = kr_ftrc_f(light->brightness * 256.0f);
    int32_t raw = (int32_t)(R0 * draw_fade) >> 8;
    GLOBAL(int32_t, 0x8C337C94u) = raw;
    uint32_t level = clamp_channel(raw);
    REGISTER(0x8C337C40u) = level;
    AR1 = AR0 + offsetof(struct object, position) / 4;
    struct vector from = object->position, to = light->position;
    struct vector d = {from.x - to.x, from.y - to.y, from.z - to.z};
    draw_rotation = draw_camera;
    d = draw_turn(c, &draw_rotation, d);
    unit_vector(&d, draw_dot(c, &d, &d));
    d.x *= (float)level;
    d.y *= (float)level;
    d.z *= (float)level;
    GLOBAL(struct vector, 0x8C339734u) = d;
    d.z = -d.z;
    GLOBAL(struct vector, 0x8C337C10u) = GLOBAL(struct vector, 0x8C337C28u) = d;

    struct vector glow = GLOBAL(struct vector, 0x8C337C74u);
    d = (struct vector){glow.x - from.x, glow.y - from.y, glow.z - from.z};
    float square = draw_dot(c, &d, &d);
    if (square != 0.0f) {
        unit_vector(&d, square);
        GLOBAL(struct vector, 0x8C337C1Cu) = GLOBAL(struct vector, 0x8C337C34u) = d;
        float attenuation = 24.0f / square;
        if (attenuation > 256.0f) attenuation = 256.0f;
        uint32_t energy = kr_ftrc_f((float)draw_level * attenuation);
        const uint16_t *colour = port_view(0x8C337C60u);
        for (unsigned i = 0; i < 3; ++i) {
            int32_t amount = (int32_t)(energy * (colour[i] - 0x8000u)) >> 8;
            REGISTER(0x8C337C44u + 4 * i) = clamp_channel(amount);
        }
    }
    GLOBAL(struct vector, 0x8C339740u) = d;
    if (game_phase != 9 && (AR6 & 0x180000u) && GLOBAL(uint8_t, 0x8C33620Du))
        GLOBAL(float, 0x8C338648u) += 0.17f;
}
PORT(8c1676c0, 96) { draw_lighting(c); }

/* Sprite corners and the on-screen positions of trails have different scales.
 * Both return nonzero for a point that would be inside the near plane. */
PORT(8c168d60, 48) {
    spend(ROUTINE);
    struct vector corner = {kr_f(c, 4), kr_f(c, 5), kr_f(c, 6)};
    struct vector p = draw_point(c, corner);
    c->r[0] = !(p.z > 1.0f);
    if (!c->r[0]) {
        float scale = 512.0f / p.z;
        p = (struct vector){p.x * scale + 320.0f, p.y * scale + 240.0f, 1.0f / p.z};
    }
    GLOBAL(struct vector, c->r[4]) = p;
}

PORT(8c16bac0, 24) {
    spend(ROUTINE);
    const float *m = draw_camera.m;
    const struct vector *p = port_view(c->r[4]);
    float x = m[2] * p->z + (m[0] * p->x + m[1] * p->y);
    float y = m[5] * p->z + (m[3] * p->x + m[4] * p->y);
    float z = m[8] * p->z + (m[6] * p->x + m[7] * p->y);
    float depth = 1.0f / z;
    c->r[0] = !(z > 1.0f);
    if (!c->r[0]) {
        float scale = 512.0f / z;
        x = x * scale * 1.6f + 320.0f;
        y = y * scale * 1.6015625f + 240.0f;
        depth += 1.0e-5f;
    }
    GLOBAL(struct vector, c->r[5]) = (struct vector){x, y, depth};
}
