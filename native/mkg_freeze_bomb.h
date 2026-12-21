/* Cyber Sub-Zero special, US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_FREEZE_BOMB_H
#define MKG_FREEZE_BOMB_H

/* Scope this substitution to Cyber Sub-Zero's LP check at 8C0E3480.
 * Keep D,B and the clone's 18-tick window. Use Cyrax's bomb eligibility
 * check and projectile dispatch from his B,B,HK entry at 8C32399C. */
#define MKG_BOMB_COMMAND_ADDR 0x8C32355Cu
#define MKG_CLONE_COMMAND     0x08141201u
#define MKG_BOMB_COMMAND      0x31021223u

extern void f_8c14a2c0(kr_ctx *c);
extern void f_8c0685e0(kr_ctx *c);

/* 14E720 starts the short throw (action 31C). Its 14E180 child stores
 * the action at +104 and repurposes the source handle at +92 as a fuse.
 * 149F20 records the opposing actor and process at +56/+60 before that
 * happens. Match both to the other player, even for simultaneous bombs. */
static int mkg_cyber_bomb(kr_ctx *c) {
    uint32_t handle = kr_read32(c, 0x8c2f3120u);
    uint32_t task = 0x8c000000u | ((handle & 0x3fffffu) << 2);
    if (!handle || task > 0x8cffff94u || kr_read32(c, task + 104) != 0x31cu) return 0;
    uint32_t target = kr_read32(c, task + 56), process = kr_read32(c, task + 60);
    if (!target || !process) return 0;
    for (unsigned p = 0; p < 2; ++p) {
        unsigned other = 4 * (1 - p);
        if (target == kr_read32(c, 0x8c3162f4u + other) &&
            process == kr_read32(c, 0x8c316304u + other) &&
            mkg_robot_id(p) == 4 && cyber_player(c, p)) return 1;
    }
    return 0;
}

/* The two allocations at 14E268 and 06C874 are the sphere and its five
 * flying fragments. Clear the slot on reuse, even for a normal Cyrax. */
void mkg_freeze_bomb_spawn(kr_ctx *c) {
    unsigned kind = 0;
    if (c->pr == 0x8c14e26cu && !c->resume && mkg_cyber_bomb(c)) kind = ROBOT_BOMB;
    if (c->pr == 0x8c06c878u && !c->resume && robot_bomb_source(c)) kind = ROBOT_FROST;
    f_8c0685e0(c);
    if (c->resume || kr_read32(c, 0x8c2f3074u) || (kr_read32(c, 0x8c2f3128u) & 4u)) return;
    unsigned slot = robot_particle_slot(kr_read32(c, 0x8c2f3104u));
    if (slot < 200) rs.particle[slot] = kind;
}

/* Repoint the warm faces to icy regions on the same disc pages for
 * one draw. Preserve the fuse geometry and the fragments' dark backs.
 * 168A82 locates a 32-byte part header, 1698A4 follows its relative
 * strip offset. Each 32-byte vertex ends in two floating-point UVs. */
static void mkg_freeze_bomb_draw(kr_ctx *c, unsigned type) {
    int sphere = type == 67;
    uint32_t page = kr_read32(c, sphere ? 0x8c5700c4u : 0x8c58a1c4u);
    uint32_t extent = sphere ? 0xba920u : 0xc0e0u;
    uint32_t part = page + 32 * (sphere ? 77 : 29);
    uint32_t first = sphere ? 0xb8d60u : 0xc040u;
    if (!kr_is_ram(page) || (page & 0x00ffffffu) > 0x1000000u - extent ||
        part + 4 + kr_read32(c, part + 4) != page + first) {
        f_8c167da0(c);
        return;
    }
    /* WEAPON_G part 76. Silver fuse, then the two cyan hemispheres.
     * SHARED_G part 28. Inset the four-point glint by one texel
     * so filtering avoids the red edge of its neighboring sprite. */
    static const struct { unsigned count; int dx, dy; } strips[] = {
        {24, -208, 10}, {10, 64, -49}, {83, 64, -49}, {10, 64, -49},
        {81, 128, -53}, {8, 128, -53}, {4, 0, 0}
    };
    struct { uint32_t addr, u, v; } saved[216];
    unsigned n = 0;
    uint32_t uv = page + first + 32 + 24;
    for (unsigned i = sphere ? 0 : 6; i < (sphere ? 6u : 7u); ++i, uv += 32) {
        for (unsigned j = 0; j < strips[i].count; ++j, ++n, uv += 32) {
            saved[n].addr = uv;
            saved[n].u = kr_read32(c, uv);
            saved[n].v = kr_read32(c, uv + 4);
            float u = sphere ? kr_bits_f(saved[n].u) + strips[i].dx / 512.0f
                             : (j < 2 ? 117.5f : 104.5f) / 512.0f;
            float v = sphere ? kr_bits_f(saved[n].v) + strips[i].dy / 256.0f
                             : (j & 1 ? 264.5f : 251.5f) / 512.0f;
            kr_write32(c, uv, kr_f_bits(u));
            kr_write32(c, uv + 4, kr_f_bits(v));
        }
    }
    f_8c167da0(c);
    for (unsigned i = 0; i < n; ++i) {
        kr_write32(c, saved[i].addr, saved[i].u);
        kr_write32(c, saved[i].addr + 4, saved[i].v);
    }
}

void mkg_freeze_bomb_hit(kr_ctx *c) {
    /* Only the timed detonation calls here from 14E5F4. The projectile
     * resolver at 134780 indexes 32DC98. Keep the bomb's collision box
     * and use the ice blast's reactions and damage for this call only.
     * 14941E supplies ice entry 3 through 32F988. */
    if (c->resume || c->pr != 0x8c14e5f8u || kr_read32(c, 0x8c2f3130u) != 24 ||
        !mkg_cyber_bomb(c)) {
        f_8c14a2c0(c);
        return;
    }
    const uint32_t bomb = 0x8c32def4u, ice = 0x8c32d83cu;
    uint32_t response = kr_read32(c, bomb + 16), damage = kr_read32(c, bomb + 20);
    kr_write32(c, bomb + 16, kr_read32(c, ice + 16));
    kr_write32(c, bomb + 20, kr_read32(c, ice + 20));
    f_8c14a2c0(c);
    kr_write32(c, bomb + 16, response);
    kr_write32(c, bomb + 20, damage);
}

#endif
