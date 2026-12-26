/* Gold uses triangle strips for everything from moving models to lettering.
 * A mesh contains a count of strips and a relative offset. Each strip has
 * a 32-byte material record followed by 32-byte vertices. The sprite path
 * uses the position field in the mesh as scratch for the corners.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drawmath.h"
#include "draw_texture.h"

#define current_mode GLOBAL(int32_t, 0x8C220200u)
#define current_page GLOBAL(int32_t, 0x8C220208u)
#define current_blend REGISTER(0x8C337D90u)
#define next_blend REGISTER(0x8C337D94u)
#define ink REGISTER(0x8C337C88u)
#define brightness REGISTER(0x8C337C8Cu)

struct strip {
    uint16_t unused[3];
    int16_t vertices, page, mode;
    uint32_t other[5];
};
struct uv { float u, v; };
struct vertex { struct vector normal, point; struct uv texture; };
_Static_assert(sizeof(struct strip) == 32 && sizeof(struct vertex) == 32, "strip layout");

static uint32_t target_of(uint32_t field) {
    return field + *(const uint32_t *)port_view(field);
}

static void page_material(kr_ctx *c, int page, unsigned slot, uint32_t back) {
    c->r[4] = MATERIAL_BASE + (uint32_t)page * PAGE_SIZE_BYTES + slot * MATERIAL_SIZE;
    port_call_at(c, 0x8C02FBC0u, back);
}

/* A page offers five contexts. Mode 0 has an extra translucent variant.
 * The fully lit mesh path only compares the texture page. */
static void material(kr_ctx *c, const struct strip *strip) {
    spend(ROUTINE);
    if (current_mode == strip->mode && current_page == strip->page && current_blend == next_blend) return;
    current_mode = strip->mode;
    current_page = strip->page;
    current_blend = next_blend;
    unsigned slot;
    switch (current_mode) {
    case 0: slot = current_blend ? 4 : 0; break;
    case 1: slot = 1; break;
    case 2: case 3: slot = 2; break;
    case 4: slot = 3; break;
    default: page_material(c, current_page, 0, 0x8C168ECEu); return;
    }
    page_material(c, current_page, slot, 0x8C168EAEu);
}
PORT(8c168de0, 2400) { material(c, port_view(c->r[4])); }

/* Pass the address of the strip, which also identifies the state selected
 * by the game at the library boundary. */
static void select_strip(kr_ctx *c, uint32_t strip, uint32_t back) {
    c->r[4] = strip;
    port_call_at(c, 0x8C168DE0u, back);
}

/* Hand over the material after the hook has had a chance to adjust it.
 * Only the comparison build sends data through the console queues. */
struct batch { uint32_t slot, cursor; };

static struct batch begin_batch(kr_ctx *c, uint32_t back) {
#ifdef MKG_STANDALONE
    /* The cloak hook addresses a header through the game's scratch area.
     * All Gold materials use one eight-word header. */
    c->r[4] = 0xE0000000u;
    c->r[5] = 0;
    c->r[6] = 32;
    port_call_at(c, 0x8C02AA40u, back);
    mkg_submit(c, c->sq, 8);
    return (struct batch){0};
#else
    uint32_t control = REGISTER(0x8C223D90u);
    uint32_t slot = REGISTER(0x8C223D88u) + REGISTER(control) * 4;
    uint32_t start = REGISTER(slot), size = REGISTER(control + 4);
    uint32_t cursor = 0xE0000000u | (start & 0x03ffffffu);
    kr_write32(c, 0xFF000038u, start >> 24);
    kr_write32(c, 0xFF00003Cu, start >> 24);
    c->r[4] = cursor;
    c->r[5] = REGISTER(0x8C223D8Cu);
    c->r[6] = size;
    c->r[7] = control;
    port_call_at(c, 0x8C02AA40u, back);
    kr_pref(c, cursor);
    if (size == 64) kr_pref(c, cursor + 32);
    return (struct batch){slot, cursor + (size & ~3u)};
#endif
}

static void emit(kr_ctx *c, struct batch *out, struct vector p, struct uv texture,
                 uint32_t colour, uint32_t offset, int end) {
    uint32_t data[8] = {
        end ? 0xF0000000u : 0xE0000000u, kr_f_bits(p.x), kr_f_bits(p.y), kr_f_bits(p.z),
        kr_f_bits(texture.u), kr_f_bits(texture.v), colour, offset
    };
#ifdef MKG_STANDALONE
    mkg_submit(c, data, 8);
#else
    memcpy(c->sq + ((out->cursor >> 2) & 8u), data, sizeof data);
    kr_pref(c, out->cursor + 28);
#endif
    out->cursor += 32;
}

static void finish(struct batch out) {
#ifdef MKG_STANDALONE
    (void)out;
#else
    REGISTER(out.slot) = (REGISTER(out.slot) & 0xFC000000u) + (out.cursor & 0x0FFFFFFFu);
#endif
}

static uint32_t light(uint32_t ambient, struct vector n) {
    const struct vector *l = port_view(0x8C337C28u);
    float strength = n.x * l->x + n.y * l->y + n.z * l->z + 0.0f;
    if (strength > 0.0f) ambient += kr_ftrc_f(strength);
    if ((int32_t)ambient > 255) ambient = 255;
    return ambient | (ambient << 8) | (ambient << 16);
}

static struct vector project(struct vector p, float scale, float q) {
    return (struct vector){p.x * scale + 320.0f, p.y * scale + 240.0f, q};
}

static void lit_mesh(kr_ctx *c, uint32_t mesh, int mixed) {
    spend(ROUTINE);
    if (R6 & 64) return;
    uint32_t ambient = (uint32_t)((int32_t)(brightness * 80u) >> 8);
    uint32_t cursor = target_of(mesh + 4);
    c->r[4] = 0x8C337BE0u;
    c->r[5] = 0x8C337C10u;
    c->r[6] = 0x8C337C28u;
    port_call(c, 0x8C16E620u);
    draw_model(c, &draw_rotation, draw_origin, draw_view);

    const struct strip *first = port_view(cursor);
    if (mixed) select_strip(c, cursor, 0x8C1694E0u);
    else if (first->page != current_page) {
        current_page = first->page;
        current_mode = 0;
        page_material(c, current_page, 0, 0x8C16929Au);
    }
    struct batch out = begin_batch(c, mixed ? 0x8C169514u : 0x8C1692CEu);
    int strips = GLOBAL(int16_t, mesh + 2);
    for (int s = 0; s < strips; ++s) {
        if (s) spend(mixed ? 103 : 114);
        const struct strip *strip = port_view(cursor);
        cursor += sizeof *strip;
        for (int i = 0; i < strip->vertices; ++i) {
            if (i) spend(mixed ? 95 : 105);
            const struct vertex *v = port_view(cursor);
            cursor += sizeof *v;
            uint32_t shade = light(ambient, v->normal);
            struct vector p = draw_vertex(c, v->point);
            float q = 1.0f / p.z;
            float scale = mixed && !(p.z > 1.0f) ? 512.0f : 512.0f * q;
            emit(c, &out, project(p, scale, q), v->texture, shade, 0, i + 1 == strip->vertices);
        }
    }
    finish(out);
}
PORT(8c169220, 400000) { lit_mesh(c, c->r[4], 0); }
PORT(8c169480, 400000) { lit_mesh(c, c->r[4], 1); }

/* Flat shading. A point in front of the near plane on a particle gets a
 * depth of one. The corresponding point on a model is sent behind the eye. */
static uint32_t one_strip(kr_ctx *c, struct batch *out, uint32_t cursor, int particle) {
    const struct strip *strip = port_view(cursor);
    cursor += sizeof *strip;
    for (int i = 0; i < strip->vertices; ++i) {
        if (i) spend(particle ? 60 : 63);
        const struct vertex *v = port_view(cursor);
        cursor += sizeof *v;
        struct vector p = draw_point(c, v->point);
        float q = p.z > 1.0f ? 1.0f / p.z : particle ? 1.0f : -65536.0f;
        float scale = p.z > 1.0f ? 512.0f * q : 512.0f;
        emit(c, out, project(p, scale, q), v->texture, ink, 0, i + 1 == strip->vertices);
    }
    return cursor;
}

static void flat_mesh(kr_ctx *c, uint32_t mesh, int blend) {
    if (R6 & 64) return;
    draw_model(c, &draw_rotation, draw_origin, draw_view);
    uint32_t cursor = target_of(mesh + 4);
    int count = GLOBAL(int16_t, mesh + 2);
    for (int i = 0; i < count; ++i) {
        if (i) spend(blend ? 130 : 124);
        if (blend) next_blend = 1;
        select_strip(c, cursor, blend ? 0x8C16970Cu : 0x8C1698ECu);
        if (blend) next_blend = 0;
        struct batch out = begin_batch(c, blend ? 0x8C169748u : 0x8C169922u);
        cursor = one_strip(c, &out, cursor, 0);
        finish(out);
    }
}

static void position_particle(kr_ctx *c, struct vector origin, uint32_t parent) {
    struct vector p = VIEW(struct particle, AR0)->position;
    if (!(R6 & 0x4000u)) {
        const struct rotation *r = port_view(parent);
        p = (struct vector){
            r->m[2] * p.z + (r->m[0] * p.x + r->m[1] * p.y),
            r->m[5] * p.z + (r->m[3] * p.x + r->m[4] * p.y),
            r->m[8] * p.z + (r->m[6] * p.x + r->m[7] * p.y)
        };
    }
    draw_origin = (struct vector){
        (origin.x + p.x) * 1.5999999046325684f,
        (origin.y + p.y) * 1.6015625f,
        origin.z + p.z
    };
    c->r[4] = 0x8C337C04u;
    port_call(c, 0x8C16E680u);
}

static void blended(kr_ctx *c) {
    spend(ROUTINE);
    flat_mesh(c, c->r[4], 1);
}
PORT(8c1696a0, 400000) { port_keep_fr12_13(c, blended); }

static void flat_particles(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t mesh = c->r[4], first = target_of(mesh + 4);
    flat_mesh(c, mesh, 0);
    struct vector origin = draw_origin;
    AR0 = VIEW(struct part, AR0)->particles;
    if (!AR0) return;
    select_strip(c, first, 0x8C169A1Au);
    struct batch out = begin_batch(c, 0x8C169A50u);
    do {
        position_particle(c, origin, REGISTER(0x8C33974Cu));
        uint32_t cursor = first;
        for (int s = GLOBAL(int16_t, mesh + 2); s > 0; --s) {
            const struct strip *strip = port_view(cursor);
            cursor = one_strip(c, &out, cursor, 1);
            spend(strip->vertices > 0 ? 72 : 11);
        }
        AR0 = VIEW(struct particle, AR0)->next;
        if (AR0) spend(225);
    } while (AR0);
    finish(out);
}
PORT(8c169880, 1000000) { port_keep_fr12_13(c, flat_particles); }

struct sprite {
    uint32_t type;
    int16_t width, height, x, y;
    uint32_t offset;
};
struct quad {
    struct strip header;
    struct vertex corner[4];
};

static uint32_t place_corner(kr_ctx *c, uint32_t out, float x, float y, uint32_t back) {
    c->r[4] = out;
    kr_setf(c, 4, x);
    kr_setf(c, 5, y);
    kr_setf(c, 6, 0.0f);
    port_call_at(c, 0x8C168D60u, back);
    return c->r[0];
}

static uint32_t corner(kr_ctx *c, uint32_t strip, unsigned i, float x, float y, uint32_t back) {
    uint32_t out = strip + sizeof(struct strip) + i * sizeof(struct vertex) + offsetof(struct vertex, point);
    return place_corner(c, out, x, y, back);
}

static void rectangle(kr_ctx *c, struct batch *out, const struct quad *quad,
                      struct vector top_left, struct vector bottom_right, float depth) {
    for (unsigned i = 0; i < 4; ++i) {
        struct vector point = {i < 2 ? top_left.x : bottom_right.x,
                               i & 1 ? top_left.y : bottom_right.y, depth};
        emit(c, out, point, quad->corner[i].texture, ink, 0, i == 3);
    }
}

/* Two adjacent 320-wide textures make a full screen. */
PORT(8c16a340, 2400) {
    spend(ROUTINE);
    uint32_t strip = target_of(c->r[4] + 12);
    const struct quad *quad = port_view(strip);
    select_strip(c, strip, 0x8C16A360u);
    struct batch out = begin_batch(c, 0x8C16A390u);
    float left = GLOBAL(float, 0x8C337C98u);
    rectangle(c, &out, quad, (struct vector){left,0,0}, (struct vector){left+320.0f,480.0f,0}, 0.01f);
    finish(out);
}

/* The particles of a line of text hold the mesh reference where another
 * particle would hold Z. The whole line shares its first glyph's material. */
struct glyph { ref next; float x, y; ref mesh; };
static uint32_t glyph_sprite(ref mesh) {
    const uint32_t *info = VIEW(uint32_t, mesh);
    AR1 = info[1];
    uint32_t model = REGISTER(AR1 + 4);
    return model ? model + (info[6] + 1) * 32 : 0;
}

static void line(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = VIEW(struct part, AR0)->particles;
    draw_model(c, &draw_rotation, draw_origin, draw_view);
    R0 = VIEW(struct glyph, AR0)->mesh;
    if (!R0) return;
    uint32_t first = glyph_sprite(R0);
    select_strip(c, target_of(first + 12), 0x8C168FA0u);
    struct batch out = begin_batch(c, 0x8C168FD6u);
    do {
        const struct glyph *g = VIEW(struct glyph, AR0);
        R0 = g->mesh;
        uint32_t mesh = R0 ? glyph_sprite(R0) : 0;
        if (mesh && !REGISTER(0x8C337C9Cu)) {
            const struct sprite *s = port_view(mesh);
            uint32_t strip = target_of(mesh + 12);
            const struct quad *quad = port_view(strip);
            float x = g->x * 512.0f + s->x;
            float y = g->y * 512.0f + s->y;
            corner(c, strip, 1, x, y, 0x8C169086u);
            corner(c, strip, 2, x + s->width, y + s->height, 0x8C169096u);
            rectangle(c, &out, quad, quad->corner[1].point, quad->corner[2].point, 3.0f);
        }
        AR0 = g->next;
        if (AR0) spend(194);
    } while (AR0);
    finish(out);
}

struct sprite_view { uint32_t strip; float left, top, right, bottom, depth_bias; };

static int project_quad(kr_ctx *c, const struct sprite_view *v, int particle) {
    uint32_t clipped = corner(c, v->strip, 1, v->left, v->top, particle ? 0x8C16A10Au : 0x8C169D66u);
    clipped += corner(c, v->strip, 3, v->right, v->top, particle ? 0x8C16A118u : 0x8C169D74u);
    clipped += corner(c, v->strip, 2, v->right, v->bottom, particle ? 0x8C16A126u : 0x8C169D88u);
    clipped += corner(c, v->strip, 0, v->left, v->bottom, particle ? 0x8C16A136u : 0x8C169D9Cu);
    if (clipped) return 0;
    if (v->depth_bias) {
        struct quad *quad = port_edit(v->strip, sizeof *quad);
        float depth = quad->corner[0].point.z + v->depth_bias;
        for (int i = 0; i < 4; ++i) quad->corner[i].point.z = depth;
    }
    return 1;
}

static void sprite_quad(kr_ctx *c, struct batch *out, const struct quad *quad) {
    for (int i = 0; i < 4; ++i) {
        const struct vertex *v = &quad->corner[i];
        emit(c, out, v->point, v->texture, ink, 0, i == 3);
    }
}

static void sprites(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t parent = c->r[5];
    const struct sprite *s = port_view(c->r[4]);
    struct sprite_view v = {
        target_of(c->r[4] + 12), s->x, s->y, s->x + s->width, s->y + s->height, 0.0f
    };
    if (!(AR6 & 0x60u)) {
        v.left *= 1.0f / 512.0f;
        v.top *= 1.0f / 512.0f;
        v.right *= 1.0f / 512.0f;
        v.bottom *= 1.0f / 512.0f;
    } else v.depth_bias = AR6 & 64 ? 0.01f : 1.0f;
    if (REGISTER(0x8C337D8Cu)) v.depth_bias = 2.5f;
    draw_model(c, &draw_rotation, draw_origin, draw_view);
    const struct quad *quad = port_view(v.strip);
    if (!(R6 & 64) && project_quad(c, &v, 0)) {
        select_strip(c, v.strip, 0x8C169DEEu);
        struct batch out = begin_batch(c, 0x8C169E1Eu);
        sprite_quad(c, &out, quad);
        finish(out);
    }

    /* Scratch keeps the low 24 bits of the word reference, including
     * bank bits. Only the actual memory access wraps at 16 MiB. */
    uint32_t part = 0x8C000000u | ADDRESS(AR0 & 0x00FFFFFFu);
    REGISTER(0x8C339750u) = part;
    AR0 = VIEW(struct part, AR0)->particles;
    if (!AR0) return;
    REGISTER(0x8C339754u) = 0x8C000000u | ADDRESS(AR0 & 0x00FFFFFFu);
    if (part - 0x8C200000u > 0x200000u) return;
    struct vector origin = draw_origin;
    select_strip(c, v.strip, 0x8C169FFEu);
    struct batch out = begin_batch(c, 0x8C16A034u);
    do {
        position_particle(c, origin, parent);
        if (project_quad(c, &v, 1)) sprite_quad(c, &out, quad);
        AR0 = VIEW(struct particle, AR0)->next;
        if (AR0) spend(323);
    } while (AR0);
    finish(out);
}

static void keep_float_registers(kr_ctx *c, void (*draw)(kr_ctx *)) {
    uint32_t saved[4];
    memcpy(saved, c->fr + 12, sizeof saved);
    draw(c);
    memcpy(c->fr + 12, saved, sizeof saved);
}
PORT(8c168f20, 180000) { keep_float_registers(c, line); }
PORT(8c169c80, 800000) { keep_float_registers(c, sprites); }

/* Solid geometry uses one shared material. The shadows also supply the
 * colour in word four. With the comparison renderer the unused fields in
 * each vertex keep their old value. */
static void solid(kr_ctx *c, uint32_t back) {
    current_page = 123;
    c->r[4] = SOLID_MATERIAL;
    port_call_at(c, 0x8C02FBC0u, back);
}

static void colour_point(kr_ctx *c, struct batch *out, struct vector p, uint32_t colour, int shadow, int end) {
#ifdef MKG_STANDALONE
    uint32_t words[8] = {0};
#else
    uint32_t *words = c->sq + ((out->cursor >> 2) & 8u);
#endif
    words[0] = end ? 0xF0000000u : 0xE0000000u;
    words[1] = kr_f_bits(p.x);
    words[2] = kr_f_bits(p.y);
    words[3] = kr_f_bits(p.z);
    if (shadow) words[4] = colour;
    words[6] = colour;
#ifdef MKG_STANDALONE
    mkg_submit(c, words, 8);
#else
    kr_pref(c, out->cursor + 24);
#endif
    out->cursor += 32;
}

static void border_edge(kr_ctx *c, struct batch *out, uint32_t colour, float x, float y, float x2, float y2) {
    for (int i = 0; i < 4; ++i) {
        struct vector p = {i < 2 ? x : x2, i & 1 ? y : y2, 2.99f};
        colour_point(c, out, p, colour, 0, i == 3);
    }
}

/* Four thin red strips form the border of the selection. */
PORT(8c16a8a0, 3200) {
    spend(ROUTINE);
    uint32_t colour = 0xff000000u | (brightness << 16);
    uint32_t points = 0x8C337E24u + (AR1 - 1) * 48;
    draw_model(c, &draw_rotation, draw_origin, draw_view);
    c->r[15] -= 120;
    struct vector corner_pos[4];
    for (int i = 0; i < 4; ++i) {
        if (i) spend(12);
        const struct vector *p = port_view(points + i * 12);
        uint32_t dest = c->r[15] + 16 * i;
        place_corner(c, dest, p->x, p->y, 0x8C16A90Eu);
        corner_pos[i] = *(const struct vector *)port_view(dest);
    }
    solid(c, 0x8C16A926u);
    struct batch out = begin_batch(c, 0x8C16A958u);
    float l = corner_pos[0].x, t = corner_pos[0].y;
    float r = corner_pos[1].x, b = corner_pos[2].y;
    border_edge(c, &out, colour, l, t, r, t + 4.0f);
    border_edge(c, &out, colour, l, b - 4.0f, r, b);
    border_edge(c, &out, colour, l, t, l + 4.0f, b);
    border_edge(c, &out, colour, r - 4.0f, corner_pos[1].y, r, corner_pos[3].y);
    finish(out);
    c->r[15] += 120;
}

static void bar(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = *VIEW(ref, AR3 + 6);
    if ((int32_t)AR1 <= 7) {
        port_call_at(c, 0x8C16A8A0u, 0x8C16A516u);
        return;
    }
    uint32_t mesh = 0x8C000000u | (ADDRESS(AR3) & 0x00FFFFFFu);
    float offset;
    switch (mesh) {
    case 0x8C3288F8u: case 0x8C3288D8u: offset = 2.0f; break;
    case 0x8C328868u: case 0x8C328820u: offset = 1.0f; break;
    default: spend(21); return;
    }
    const uint32_t *data = VIEW(uint32_t, AR1);
    uint32_t colour = 0xff000000u | (data[0] == 0xA000u ? brightness << 8 : brightness);
    draw_model(c, &draw_rotation, draw_origin, draw_view);
    static const uint32_t back[4] = {0x8C16A5A4u,0x8C16A5C0u,0x8C16A5E0u,0x8C16A5FCu};
    struct vector point[4];
    for (int i = 0; i < 4; ++i) {
        uint32_t packed = data[2 * i + 1];
        int x = (int16_t)packed >> 2, y = (int32_t)packed >> 18;
        uint32_t dest = c->r[15] + i * 16;
        place_corner(c, dest, (float)x, (float)y, back[i]);
        point[i] = *(const struct vector *)port_view(dest);
        point[i].y += offset;
        point[i].z = 2.4f;
    }
    solid(c, 0x8C16A726u);
    struct batch out = begin_batch(c, 0x8C16A75Cu);
    int order[4] = {3,0,2,1};
    for (int i = 0; i < 4; ++i) colour_point(c, &out, point[order[i]], colour, 0, i == 3);
    finish(out);
}
PORT(8c16a4e0, 3600) {
    c->r[15] -= 136;
    port_keep_fr12(c, bar);
    c->r[15] += 136;
}

/* Store the endpoints for the ground shadow during the model pass. Three
 * positions are derived from existing parts with an extra vertical offset. */
struct joint { struct vector p; uint32_t pad; };
struct silhouette { struct joint joint[25]; };
struct limb { uint8_t a, b, unused[2]; float width[2]; };
#define shadow_ready(i) REGISTER(0x8C33A3D8u + (i) * 4)
#define shadow_parts(i) GLOBAL(struct silhouette, 0x8C339758u + (i) * sizeof(struct silhouette))

PORT(8c16b3a0, 48) {
    spend(ROUTINE);
    int32_t player = GLOBAL(int32_t, 0x8C337C5Cu);
    if (player < 0) return;
    unsigned n = VIEW(struct part, AR0)->number;
    if (n - 1u > 23u) return;
    F0 = 1.0f;
    if (REGISTER(0x8C2F3068u) != 5 && game_phase != 4) return;
    shadow_ready(player) = 1;
    struct joint *joint = shadow_parts(player).joint;
    struct vector p = *(const struct vector *)port_view(c->r[4]);
    joint[n].p = p;
    if (n != 2 && n != 15 && n != 16) return;
    struct vector delta = {0, n == 2 ? -0.25f : 0.1875f, 0};
    delta = draw_turn(c, &draw_camera, delta);
    joint[n == 2 ? 0 : n + 8].p = (struct vector){p.x + delta.x, p.y + delta.y, p.z + delta.z};
}

static struct vector halfway(struct vector a, struct vector b) {
    return (struct vector){(a.x-b.x)*0.5f + b.x, (a.y-b.y)*0.5f + b.y, (a.z-b.z)*0.5f + b.z};
}

static void ground_strip(kr_ctx *c, struct vector a, struct vector b, float width, float ground) {
    /* The shadow widens each segment along X and extends it a little in Z
     * before projecting to avoid gaps at the joints. */
    float overlap = (1.0f / 3.0f) * width;
    a.z += (ground - a.y) + overlap;
    b.z += (ground - b.y) - overlap;
    const struct vector point[4] = {
        {a.x - width, ground, a.z}, {a.x + width, ground, a.z},
        {b.x - width, ground, b.z}, {b.x + width, ground, b.z}
    };
    static const uint32_t dest[4] = {0x8C33A44Cu,0x8C33A40Cu,0x8C33A46Cu,0x8C33A42Cu};
    static const uint32_t back[4] = {0x8C16B87Cu,0x8C16B88Cu,0x8C16B90Eu,0x8C16B91Eu};
    for (int i = 0; i < 4; ++i) {
        c->r[4] = c->r[15] + i * 12;
        GLOBAL(struct vector, c->r[4]) = point[i];
        c->r[5] = dest[i];
        port_call_at(c, 0x8C16BAC0u, back[i]);
        if (c->r[0]) return;
    }
    struct batch out = begin_batch(c, 0x8C16B95Au);
    for (int i = 0; i < 4; ++i) {
        struct vector p = *(const struct vector *)port_view(0x8C33A40Cu + 32 * i);
        colour_point(c, &out, p, 0xff000000u, 1, i == 3);
    }
    finish(out);
}

PORT(8c16b5c0, 26000) {
    spend(ROUTINE);
    if (!shadow_ready(0) && !shadow_ready(1)) return;
    c->r[15] -= 188;
    REGISTER(0x8C33A3E0u) = 0;
    REGISTER(0x8C33A3E4u) = 4u << 16;
    REGISTER(0x8C33A3E8u) = 0;
    REGISTER(0x8C33A3ECu) = 0xff000000u;
    AR2 = the_camera;
    float ground = -*VIEW(float, AR2 + 22);
    int wide = GLOBAL(uint8_t, 0x8C33620Du) != 0;
    solid(c, 0x8C16B642u);
    const struct limb *limb = port_view(0x8C337F74u);
    for (int player = 0; player < 2; ++player) {
        if (player) spend(492);
        if (!shadow_ready(player)) continue;
        struct joint *joint = shadow_parts(player).joint;
        joint[4].p = halfway(joint[11].p, joint[12].p);
        joint[3].p = halfway(joint[5].p, joint[6].p);
        int extra = REGISTER(0x8C3162B4u + player * 8) == 15 && !REGISTER(0x8C3162D4u + player * 4);
        int count = extra ? 16 : 12;
        for (int i = 0; i < count; ++i) {
            if (i) spend(344);
            struct vector a = draw_turn(c, &draw_inverse, joint[limb[i].a].p);
            struct vector b = draw_turn(c, &draw_inverse, joint[limb[i].b].p);
            ground_strip(c, a, b, limb[i].width[wide], ground);
        }
        shadow_ready(player) = 0;
    }
    c->r[15] += 188;
}
