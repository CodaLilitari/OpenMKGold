/* Smoke's spear, Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HARPOON_H
#define MKG_HARPOON_H

extern void f_8c067780(kr_ctx *c);
extern void f_8c068f40(kr_ctx *c);

/* Smoke and Scorpion can both be fighter zero in the same match.
 * The projectile task inherits the thrower's actor until 8C147B42. */
static unsigned smoke_thrower(kr_ctx *c, uint32_t actor) {
    for (unsigned p = 0; actor && p < 2; ++p)
        if (actor == kr_read32(c, 0x8c3162f4u + 4 * p) &&
            mkg_robot_id(p) == 0 && cyber_player(c, p)) return p;
    return 2;
}

/* 8C147960 starts the pull script. Its sound command at 8C32F85C
 * reaches 8C130000 on the owner's main process. CH_SCORP.KAT entries
 * 45 and 46 are speech. Leave the throw, impact and other sounds alone. */
static int mkg_smoke_spear_line(kr_ctx *c) {
    if (c->resume || c->pr != 0x8c130022u || (c->r[4] != 1090 && c->r[4] != 1095))
        return 0;
    unsigned p = smoke_thrower(c, kr_read32(c, 0x8c2f311cu));
    uint32_t proc = kr_read32(c, 0x8c2f3120u);
    if (p >= 2 || !proc || proc != kr_read32(c, 0x8c316304u + 4 * p)) return 0;
    if (mkg_oil_trace())
        fprintf(stderr, "[smoke] P%u spear speech %u suppressed\n", p + 1, (unsigned)c->r[4]);
    return 1;
}

/* Sektor's forward missile uses a 20-frame windup and a 13-frame
 * braced pose. Sample them from the spear's own clock, including the
 * hold at frame 30. Only the skeleton reader sees the replacement.
 * 8C098F24 must see the original clip and frame to drive the move. */
void mkg_smoke_spear_pose(kr_ctx *c) {
    const uint32_t spear = 0x14cdbdu;
    if (!c->resume && c->pr == 0x8c098f24u && kr_read32(c, 0x8c2f3104u) == spear) {
        uint32_t actor = kr_read32(c, 0x8c2f311cu);
        unsigned p = smoke_thrower(c, actor), slot = robot_particle_slot(actor);
        if (p < 2 && !rs.human[p] && slot < 200) {
            uint32_t body = 0x8c2f7208u + 132u * slot;
            uint32_t t = kr_read32(c, body + 40);
            if (kr_read32(c, body + 36) == spear && t < 80) {
                int braced = t >= 20 && t < 60;
                uint32_t clip = braced ? 0x15638au : 0x156387u;
                uint32_t key = braced ? (t - 20) % 13 : (t < 20 ? t : 79 - t);
                uint32_t desc = 0x8c000000u + 4u * clip;
                if (kr_read32(c, desc) == (braced ? 0x8c53e8f0u : 0x8c53e350u) &&
                    kr_read32(c, desc + 4) == (braced ? 13u : 20u) &&
                    kr_read32(c, desc + 8) == 0x00120000u) {
                    kr_write32(c, body + 36, clip);
                    kr_write32(c, body + 40, key);
                    f_8c068f40(c);
                    kr_write32(c, body + 36, spear);
                    kr_write32(c, body + 40, t);
                    if (t == 20 && mkg_oil_trace())
                        fprintf(stderr, "[smoke] P%u missile pose\n", p + 1);
                    return;
                }
            }
        }
    }
    f_8c068f40(c);
}

/* 8C147ADC..8C147B34 places the spear 0.75 units ahead of the body
 * at chest height. One step of its own horizontal velocity is 0.20
 * units along the same direction, including when the camera turns.
 * Rebase it once before insertion and let the game extend the chain. */
void mkg_smoke_spear_launch(kr_ctx *c) {
    if (!c->resume && c->pr == 0x8c147b36u) {
        uint32_t actor = kr_read32(c, 0x8c2f311cu);
        unsigned p = smoke_thrower(c, actor);
        unsigned body = robot_particle_slot(actor);
        unsigned tip = robot_particle_slot(kr_read32(c, 0x8c2f3104u));
        if (tip < 200) rs.particle[tip] = 0;
        if (p < 2 && !rs.human[p] && body < 200 && tip < 200 && body != tip) {
            uint32_t owner = 0x8c2f7208u + 132u * body;
            uint32_t spear = 0x8c2f7208u + 132u * tip;
            rs.particle[tip] = (uint8_t)(ROBOT_HARPOON + p);
            for (unsigned axis = 84; axis <= 92; axis += 8) {
                float origin = kr_bits_f(kr_read32(c, owner + axis));
                float step = kr_bits_f(kr_read32(c, spear + axis + 24));
                kr_write32(c, spear + axis, kr_f_bits(origin + step));
            }
            if (mkg_oil_trace())
                fprintf(stderr, "[smoke] P%u chest spear object %u\n", p + 1, tip);
        }
    }
    f_8c067780(c);
}

/* 8C06B080 and 8C0668C0 use a separate pool of 450 model joints. */
static uint32_t smoke_cable_joint(uint32_t handle) {
    uint32_t offset = (handle & 0xffffffu) - (0x2fd928u >> 2);
    return offset < 450u * 19u && !(offset % 19u) ? 0x8c2fd928u + 4u * offset : 0;
}

/* The outgoing rope uncoils in the rotating spear's local frame. Keep
 * a straight leader behind the fork and taper the wave into the chest.
 * The native projectile stops or reverses on impact. No host clock or
 * extra simulation state is needed to decide when to pull tight. */
enum { ROPE_STEPS = 72, ROPE_FACES = 4 };
typedef struct {
    uint32_t header[8];
    fork_vertex vertices[2 * (ROPE_STEPS + 1)];
} rope_strip;

static void smoke_rope_mesh(rope_strip rope[ROPE_FACES], const uint8_t *header, float length) {
    static const float nx[] = {1, 0, -1, 0}, ny[] = {0, 1, 0, -1};
    for (unsigned face = 0; face < ROPE_FACES; ++face) {
        memcpy(rope[face].header, header, 32);
        rope[face].header[1] = ((2 * (ROPE_STEPS + 1)) << 16) | 1;
    }
    for (unsigned j = 0; j <= ROPE_STEPS; ++j) {
        float along = length * ((float)j / ROPE_STEPS);
        float wave = fminf(1.f, fminf((along - .17f) / .21f, (length - along) / .16f));
        float radius = .077f * fmaxf(0, wave);
        float phase = (along - .17f) * (6.2831853f / .46f);
        float x = radius * cosf(phase), y = radius * sinf(phase);
        for (unsigned face = 0; face < ROPE_FACES; ++face) {
            unsigned next = (face + 1) % ROPE_FACES;
            fork_vertex vertex = {nx[face], ny[face], 0,
                x + .018f * nx[face], y + .018f * ny[face], .016f - along,
                .837f + ny[face] * .004f, .426f + .084f * ((j % 6) / 6.f)};
            rope[face].vertices[2*j] = vertex;
            rope[next].vertices[2*j+1] = vertex;
        }
    }
}

/* Use part 90's material and a temporary longer strip list immediately
 * before the fork. Only this harpoon is drawn in this call. Restore the
 * shared page before any other weapon, including a second spear, draws. */
static void smoke_rope_draw(kr_ctx *c, uint32_t page, float length) {
    rope_strip mesh[ROPE_FACES];
    uint8_t *geo = kr_ram + (page & 0xffffffu);
    uint32_t off = 0xd0300u - (uint32_t)sizeof mesh;
    uint8_t saved[sizeof mesh];
    smoke_rope_mesh(mesh, geo + 0xd1be0, length);
    memcpy(saved, geo + off, sizeof saved);
    memcpy(geo + off, mesh, sizeof mesh);
    kr_write32(c, page + 0xb60u, ROPE_FACES << 16);
    kr_write32(c, page + 0xb64u, off - 0xb64u);
    f_8c167da0(c);
    kr_write32(c, page + 0xb60u, 0x10000u);
    kr_write32(c, page + 0xb64u, 0xd107cu);
    memcpy(geo + off, saved, sizeof saved);
}

/* Retail links uncoil from the moving tip in discrete lengths, using
 * Scorpion's fist as their endpoint. For this draw only, show one continuous
 * span of the same cable (WEAPON_G part 90) along the spear's local Z.
 * Its seven vertex pairs form a tube. Keep the front rim just inside
 * the fork's socket and place the back rim inside the owner's chest. */
static void mkg_smoke_cable_draw(kr_ctx *c, unsigned slot) {
    unsigned p = rs.particle[slot] - ROBOT_HARPOON;
    uint32_t actor = p < 2 ? kr_read32(c, 0x8c3162f4u + 4u * p) : 0;
    unsigned body = robot_particle_slot(actor);
    uint32_t tip = 0x8c2f7208u + 132u * slot;
    uint32_t root = smoke_cable_joint(kr_read32(c, tip + 24));
    uint32_t link = root ? smoke_cable_joint(kr_read32(c, root)) : 0;
    uint32_t page = kr_read32(c, 0x8c5700c4u);
    if (body >= 200 || p >= 2 || smoke_thrower(c, actor) != p || rs.human[p] ||
        !link || kr_read32(c, root + 36) != 0x15c2ebu ||
        kr_read32(c, link + 36) != 0x15c2f3u ||
        kr_read32(c, page + 0xb60u) != 0x10000u || kr_read32(c, page + 0xb64u) != 0xd107cu ||
        kr_read32(c, page + 0xd1be4u) != 0x000e0001u) {
        f_8c167da0(c);
        return;
    }
    uint32_t owner = 0x8c2f7208u + 132u * body;
    float dx = kr_bits_f(kr_read32(c, tip + 84)) - kr_bits_f(kr_read32(c, owner + 84));
    float dz = kr_bits_f(kr_read32(c, tip + 92)) - kr_bits_f(kr_read32(c, owner + 92));
    float distance = sqrtf(dx * dx + dz * dz);
    if (!(distance > 0.20f && distance < 20.0f)) {
        f_8c167da0(c);
        return;
    }
    uint32_t next = kr_read32(c, link);
    uint32_t saved[14];
    kr_write32(c, link, 0);
    kr_write32(c, link + 36, 0x15c30bu);
    /* Project velocity on the owner-to-tip vector. A returning miss
     * and a stationary spear in a hit opponent both take up the slack. */
    float vx = kr_bits_f(kr_read32(c, tip + 108));
    float vz = kr_bits_f(kr_read32(c, tip + 116));
    if (distance > .50f && dx * vx + dz * vz > 0) {
        smoke_rope_draw(c, page, distance - .184f);
    } else {
        for (unsigned i = 0; i < 14; ++i) {
            uint32_t z = page + 0xd1c00u + i * 32u + 20u;
            saved[i] = kr_read32(c, z);
            kr_write32(c, z, kr_f_bits(i & 1 ? 0.016f : 0.20f - distance));
        }
        f_8c167da0(c);
        for (unsigned i = 0; i < 14; ++i)
            kr_write32(c, page + 0xd1c00u + i * 32u + 20u, saved[i]);
    }
    kr_write32(c, link + 36, 0x15c2f3u);
    kr_write32(c, link, next);
}
#endif
