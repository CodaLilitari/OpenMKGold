/* Opening chest launcher. Gold US V1.006, see docs/local-robots.md.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_LAUNCHER_H
#define MKG_LAUNCHER_H

extern void f_8c169220(kr_ctx *c);

/* The compactor and bomb barrage call the same launcher as the specials
 * (8C0F293A and 8C0F1942). Gold holds phase 19 while the press extends or
 * more bombs fire. Follow the pose even after a rewind or a camera cut. */
static float launcher_amount(uint32_t clip, unsigned t, int spear) {
    float amount = 0;
    if (spear && clip == 0x14cdbdu && t < 80)
        amount = t < 20 ? ((float)t - 6) / 12 : (75.f - t) / 14;
    if (!spear && clip == 0x156387u && t <= 19) amount = t / 12.f;
    if (!spear && clip == 0x15638au && t <= 12) amount = (12.f - t) / 10;
    amount = fminf(1, fmaxf(0, amount));
    return amount * amount * (3 - 2 * amount);
}

/* The material of mesh 1 uses a 512 by 256 atlas. The two mirrored
 * armor leaves hinge away from the center vent in chest-local space.
 * Negative Y is up, negative Z faces the opponent. */
typedef struct { uint32_t header[8]; fork_vertex v[4]; } chest_quad;
_Static_assert(sizeof(chest_quad) == 160, "Gold quad strip layout");
static fork_vertex chest_point(float x, float y, float z, float u, float v) {
    return (fork_vertex){0,0,-1, x,y,z, u/512.f,v/256.f};
}
static void chest_face(chest_quad *q, fork_vertex a, fork_vertex b, fork_vertex d, fork_vertex e) {
    *q = (chest_quad){{0,0x40000,6}, {a,b,d,e}};
}

/* A band between two horizontal lines, with its own vertical texture span. */
static void chest_band(chest_quad *q, float w, float y, float z, float end_y,
                       float end_z, float u, float du, float v, float dv) {
    chest_face(q, chest_point(-w,y,z,u-du,v), chest_point(w,y,z,u+du,v),
                  chest_point(-w,end_y,end_z,u-du,v+dv), chest_point(w,end_y,end_z,u+du,v+dv));
}

enum { CHEST_SIDES = 10, CHEST_QUADS = 1 + 2 * 5 + 2 * CHEST_SIDES };
static void chest_panels(chest_quad *q, float open) {
    float center = -.174f;
    /* This dark patch is common to all four Gold costume textures.
     * Other black areas of SE_GEO become bright cyan on CY_GEO. */
    chest_band(q++, .132f,center-.117f,-.142f,center+.117f,-.153f, 233,2,85,4);
    float angle = 1.70f * open;
    for (int side = -1; side <= 1; side += 2) {
        float hinge_y = center + side*.113f, hinge_z = -.149f;
        float lip_y = hinge_y - side*.114f*cosf(angle);
        float lip_z = hinge_z - .139f*sinf(angle);
        float dy = .021f*side*sinf(angle), dz = -.021f*cosf(angle);
        float v = side < 0 ? 32 : 84;
        chest_band(q++, .123f,hinge_y+dy,hinge_z+dz,lip_y+dy,lip_z+dz, 47,20,v,58-v);
        chest_band(q++, .123f,hinge_y,hinge_z,lip_y,lip_z, 201,4,57,20);
        chest_band(q++, .123f,lip_y,lip_z,lip_y+dy,lip_z+dz, 47,20,53,4);
        for (int j = -1; j <= 1; j += 2) {
            float x = j*.123f;
            chest_face(q++, chest_point(x,hinge_y,hinge_z,204,61),
                            chest_point(x,lip_y,lip_z,204,70),
                            chest_point(x,hinge_y+dy,hinge_z+dz,210,61),
                            chest_point(x,lip_y+dy,lip_z+dz,210,70));
        }
    }
    /* Extend a metal sleeve around the dark bore as the leaves clear it. */
    float end = -.146f - .080f*open;
    for (int i = 0; i < CHEST_SIDES; ++i) {
        float t = i*(6.2831853f/CHEST_SIDES), next = (i+1)*(6.2831853f/CHEST_SIDES);
        float x = cosf(t), y = sinf(t), X = cosf(next), Y = sinf(next);
        float u = 279 + x;
        fork_vertex a = chest_point(.073f*x,center+.073f*y,end,u,65);
        fork_vertex b = chest_point(.073f*X,center+.073f*Y,end,u,65);
        chest_face(q++,a,b,chest_point(.073f*x,center+.073f*y,-.139f,u,67),
                          chest_point(.073f*X,center+.073f*Y,-.139f,u,67));
        /* Keep each bevel facet on one neutral swatch. Interpolating
         * across the atlas would pull in colors from the costume. */
        a.u = b.u = (y < -.25f ? 29 : y > .25f ? 322 : 396) / 512.f;
        a.v = b.v = (y < -.25f ? 113 : y > .25f ? 89 : 209) / 256.f;
        fork_vertex inner_a = a, inner_b = b;
        inner_a.x = .051f*x;
        inner_a.y = center + .051f*y;
        inner_b.x = .051f*X;
        inner_b.y = center + .051f*Y;
        inner_a.z = inner_b.z = end + .009f;
        chest_face(q++,a,b,inner_a,inner_b);
    }
}

/* The robots use part 1 for the breastplate. Unmasked Cyrax has one
 * fewer part, shifting the start of the same strips back 32 bytes.
 * Append the animated strips to a temporary copy in the weapons buffer.
 * 8C168B16 passes the individual part header in R4. Only borrow the
 * buffer while that breastplate is actually being submitted. */
static int launcher_draw(kr_ctx *c, unsigned p, unsigned slot) {
    if (kr_overlay_classic_mode() || meat_locked(p) || kr_read32(c,RAM_P1_MEAT + p*4)) return 0;
    uint32_t id = kr_read32(c, RAM_P1_FIGHTER + 8*p);
    int extra = cyber_player(c,p) && !human_smoke(c,p);
    if (!extra && id != 20 && id != 22) return 0;
    uint32_t body = 0x8c2f7208u + 132u*slot;
    uint32_t clip = kr_read32(c,body+36) & 0xffffffu;
    float open = launcher_amount(clip, kr_read32(c,body+40), extra && id == 0);
    if (open <= 0) return 0;
    uint32_t tree = (kr_read32(c,body+56) & 0x3fffffu) * 4;
    if (tree != 0x55d2f8u && tree != 0x55d7f8u && tree != 0x56b2d8u && tree != 0x56b7d8u)
        return 0;
    uint32_t info = kr_read32(c,0x8c000000u + tree + 68);
    if (!kr_is_ram(info) || !kr_is_ram(info+4)) return 0;
    uint32_t geo = kr_read32(c,info+4);
    uint32_t arms = kr_read32(c,0x8c5700c4u);
    if (c->r[4] != geo + 0x40 || !kr_is_ram(geo) || (geo & 0xffffffu) > 0x1000000u - 0x645a0u ||
        !kr_is_ram(arms) || (arms & 0xffffffu) > 0x1000000u - 0xd2040u ||
        kr_read32(c,arms+4) != 0xd2040u || kr_read32(c,geo+0x40) != 0x380001u)
        return 0;
    uint32_t size = kr_read32(c,geo+4), offset = kr_read32(c,geo+0x44);
    if (!(size == 0x636e0u && offset == 0x29fcu) &&
        !(tree == 0x56b7d8u && size == 0x645a0u && offset == 0x29dcu))
        return 0;
    if ((geo & 0xffffffu) < (arms & 0xffffffu) + 0xd2040u &&
        (arms & 0xffffffu) < (geo & 0xffffffu) + size)
        return 0;
    enum { TORSO_SIZE = 0xc780 - 0x2a40 };
    uint32_t tmp = arms + 0xb0000u;
    uint8_t *dst = kr_ram + (tmp & 0xffffffu);
    chest_quad panels[CHEST_QUADS];
    uint8_t saved[TORSO_SIZE + sizeof panels];
    chest_panels(panels,open);
    memcpy(saved,dst,sizeof saved);
    memcpy(dst,kr_ram + (geo & 0xffffffu) + 0x44 + offset,TORSO_SIZE);
    memcpy(dst+TORSO_SIZE,panels,sizeof panels);
    kr_write32(c,geo+0x40,((56+CHEST_QUADS)<<16) | 1u);
    kr_write32(c,geo+0x44,tmp-(geo+0x44));
    /* An interrupt at 8C169302 or 8C16930E unwinds the native call.
     * Resuming the strip reader after restoring dst would feed weapon
     * bytes to the renderer. Defer event polling for this fixed mesh
     * only. The draw still accrues cycles and the next poll sees any
     * overdue event, with all borrowed bytes already restored. */
    uint64_t next = kr_next_event;
    kr_next_event = UINT64_MAX;
    f_8c169220(c);
    kr_write32(c,geo+0x40,0x380001u);
    kr_write32(c,geo+0x44,offset);
    memcpy(dst,saved,sizeof saved);
    if (next < kr_next_event) kr_next_event = next;
    return 1;
}

/* During the part draw 8C2F3104 identifies a joint. Walk from the
 * breastplate through the hips to the actor's root. This also separates
 * mirror matches where both fighters have the same costume. */
static uint32_t launcher_parent(kr_ctx *c, uint32_t joint) {
    if (!joint || joint > (0x1000000u - 76) / 4) return 0;
    return kr_read32(c, 0x8c000000u + 4 * joint + 20);
}

void mkg_launcher_part(kr_ctx *c) {
    if (!c->resume && c->pr == 0x8c168b1au && kr_is_ram(c->r[4]) &&
        !(c->r[4] & 3) && kr_read32(c, c->r[4]) == 0x380001u) {
        uint32_t joint = kr_read32(c, 0x8c2f3104u);
        uint32_t root = launcher_parent(c, launcher_parent(c, joint));
        for (unsigned p = 0; root && p < 2; ++p) {
            unsigned slot = robot_particle_slot(kr_read32(c, 0x8c3162f4u + p*4));
            if (slot >= 200u) continue;
            uint32_t body = 0x8c2f7208u + 132u * slot;
            if (kr_read32(c, body + 24) == root && kr_read32(c, body + 48) == p+1 &&
                launcher_draw(c, p, slot)) return;
        }
    }
    f_8c169220(c);
}

#endif
