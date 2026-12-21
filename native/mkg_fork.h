/* Cyborg Smoke's steel harpoon. Gold US V1.006, WEAPON_G.GEO part 87.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_FORK_H
#define MKG_FORK_H

static void mkg_smoke_cable_draw(kr_ctx *c, unsigned slot);

typedef struct { float x, y, z, width, height; } fork_ring;
typedef struct { float nx, ny, nz, x, y, z, u, v; } fork_vertex;
_Static_assert(sizeof(fork_vertex) == 32, "Gold strip vertex");

/* Each span links two diamond sections. Two repeated vertices between
 * spans restart the strip without a triangle across the gap. Sample the
 * chain's neutral metal on the same weapon page. */
static unsigned fork_span(fork_vertex *out, unsigned n, fork_ring a, fork_ring b) {
    static const float dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
    unsigned base = n ? n + 2 : 0;
    for (unsigned j = 0; j < 10; ++j) {
        unsigned k = (j / 2) & 3;
        fork_ring r = j & 1 ? b : a;
        out[base+j] = (fork_vertex){dx[k],dy[k],0, r.x + r.width*dx[k],
            r.y + r.height*dy[k], r.z, 0.837f + 0.003f*dy[k], j & 1 ? 0.29f : 0.27f};
    }
    if (n) {
        out[n] = out[n-1];
        out[n+1] = out[base];
    }
    return base + 10;
}

enum { FORK_COUNT = 109 };
static void smoke_fork_mesh(fork_vertex out[FORK_COUNT]) {
    const fork_ring tail = {0,0,-.20f,.024f,.024f};
    const fork_ring hub = {0,0,-.095f,.052f,.058f};
    const fork_ring base = {0,0,-.025f,.037f,.040f};
    const fork_ring tip = {0,0,.335f,0,0};
    unsigned n = fork_span(out, 0, tail, hub);
    n = fork_span(out, n, hub, base);
    n = fork_span(out, n, base, tip);
    for (int side = -1; side <= 1; side += 2) {
        fork_ring elbow = {0,side*.110f,-.016f,.022f,.022f};
        fork_ring barb = {0,side*.124f,.064f,.032f,.038f};
        fork_ring point = {0,side*.103f,.245f,0,0};
        n = fork_span(out, n, hub, elbow);
        n = fork_span(out, n, elbow, barb);
        n = fork_span(out, n, barb, point);
    }
    for (; n < FORK_COUNT; ++n) out[n] = out[n-1];
}

/* Only substitute vertices during this object's synchronous draw.
 * Scorpion or Human Smoke may be using the same page on the other side. */
static void smoke_fork_draw(kr_ctx *c, unsigned slot) {
    uint32_t page = kr_read32(c, 0x8c5700c4u);
    if (!kr_is_ram(page) || (page & 0xffffffu) > 0x1000000u - 0xd2040u ||
        kr_read32(c, page + 4) != 0xd2040u || kr_read32(c, page + 0xb04) != 0xcf7fcu ||
        kr_read32(c, page + 0xd0304) != ((FORK_COUNT << 16) | 1)) {
        f_8c167da0(c);
        return;
    }
    fork_vertex mesh[FORK_COUNT];
    uint8_t saved[sizeof mesh];
    uint8_t *vertices = kr_ram + (page & 0xffffffu) + 0xd0320u;
    smoke_fork_mesh(mesh);
    memcpy(saved, vertices, sizeof saved);
    memcpy(vertices, mesh, sizeof mesh);
    mkg_smoke_cable_draw(c, slot);
    memcpy(vertices, saved, sizeof saved);
}
#endif
