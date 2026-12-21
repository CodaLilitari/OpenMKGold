/* Optional local MK4 room for the Gold US V1.006 player. See docs/arenas.md.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_SKULL_H
#define MKG_SKULL_H

#define SKULL_ACTIVE 0x8c00eea2u
#define SKULL_TICK   0x8c00eea4u
#define NIGHTS_KEY   (0x8c2f2154u + 13 * 4)
#define NIGHTS_GEO   (0x8c2f2118u + 13 * 4)
enum { SKULL_GEOMETRY = 40800, SKULL_TEXTURE = 524288, SKULL_BYTES = 568256 };

/* One bit describes exactly the pack below. Never reuse it for a new
 * digest. Keep the verified bytes for the whole session, outside rollback. */
enum { MKG_NET_SKULL_V1 = 1 };
static uint8_t *skull_data;
static int skull_load(void) {
    static int tried;
    if (kr_overlay_classic_mode()) return 0;
    if (tried) return skull_data != NULL;
    tried = 1;
    FILE *in = fopen("skull.bin", "rb");
    if (!in) return 0;
    static const uint8_t expected[32] = {
        0x3a,0x2c,0x19,0x10,0x46,0x65,0xa3,0xd0,0xa2,0xfb,0x46,0x16,0xa4,0xf2,0x5b,0x16,
        0x6c,0xe4,0xac,0x68,0x3e,0x8d,0x4c,0x05,0xe6,0xbe,0xa1,0xac,0xb2,0x5f,0xd2,0x76
    };
    uint8_t *data = malloc(SKULL_BYTES);
    if (data && fread(data, 1, SKULL_BYTES, in) == SKULL_BYTES && fgetc(in) == EOF && !ferror(in)) {
        uint8_t digest[32];
        kr_sha256(data, SKULL_BYTES, digest);
        if (!memcmp(digest, expected, sizeof digest)) skull_data = data;
    }
    fclose(in);
    if (!skull_data) {
        free(data);
        fprintf(stderr, "OpenMKGold: ignoring invalid skull.bin. Reimport from MK4 PC.\n");
    }
    return skull_data != NULL;
}

static uint8_t arena_net_offer(void) {
    return skull_load() ? MKG_NET_SKULL_V1 : 0;
}

static int skull_available(void) {
    if (!kr_overlay_is_online()) return skull_load();
    return !kr_overlay_classic_mode() && skull_data &&
           (kr_overlay_net_features() & MKG_NET_SKULL_V1);
}

static void skull_select(kr_ctx *c, int on) {
    if (!!kr_read8(c, SKULL_ACTIVE) == on) return;
    /* Both rooms use page 13. Invalidate the retail page only when
     * changing rooms so the loader never reuses the wrong geometry. */
    if (kr_read32(c, NIGHTS_KEY) == 0x92) kr_write32(c, NIGHTS_KEY, 0);
    kr_write8(c, SKULL_ACTIVE, on);
    kr_write32(c, SKULL_TICK, UINT32_MAX);
}

static void skull_upload(kr_ctx *c, uint32_t buf) {
    if (!kr_read8(c, SKULL_ACTIVE) || kr_read32(c, NIGHTS_KEY) != 0x92 || !skull_available())
        return;
    uint32_t geo = kr_read32(c, NIGHTS_GEO);
    if (!kr_is_ram(geo) || !kr_is_ram(buf) || (geo & 0xffffffu) > 0x1000000u - SKULL_GEOMETRY ||
        (buf & 0xffffffu) > 0x1000000u - SKULL_TEXTURE || buf < geo + SKULL_GEOMETRY ||
        kr_read32(c, geo) != 0x76312e30u || kr_read32(c, geo + 4) != 25792 ||
        kr_read32(c, geo + 8) != 10 || kr_read32(c, buf - 60) != 524352) return;
    memcpy(kr_ram + (geo & 0xffffffu), skull_data, SKULL_GEOMETRY);
    kr_ram_written(geo & 0xffffffu, SKULL_GEOMETRY);
    memcpy(kr_ram + (buf & 0xffffffu), skull_data + SKULL_GEOMETRY, SKULL_TEXTURE);
    kr_ram_written(buf & 0xffffffu, SKULL_TEXTURE);
}

/* The six torch frames and ten eye frames share vertices. Advance only
 * their UVs once per game tick, even when many objects are drawn. */
static void skull_animate(kr_ctx *c) {
    if (!skull_data || !kr_read8(c, SKULL_ACTIVE) || kr_read32(c, NIGHTS_KEY) != 0x92 ||
        !skull_available()) return;
    uint32_t tick = (uint32_t)(kr_cycles / KR_FRAME_CYCLES);
    if (tick == kr_read32(c, SKULL_TICK)) return;
    uint32_t geo = kr_read32(c, NIGHTS_GEO);
    if (!kr_is_ram(geo) || (geo & 0xffffffu) > 0x1000000u - SKULL_GEOMETRY ||
        kr_read32(c, geo + 4) != SKULL_GEOMETRY) return;
    kr_write32(c, SKULL_TICK, tick);
    const uint8_t *src = skull_data + SKULL_GEOMETRY + SKULL_TEXTURE;
    for (unsigned group = 0; group < 2; ++group) {
        unsigned count = group ? 48 : 8, frames = group ? 6 : 10;
        unsigned frame = (tick / (group ? 5 : 4)) % frames;
        for (unsigned i = 0; i < count; ++i) {
            uint32_t offset, uv[2];
            memcpy(&offset, src, 4);
            memcpy(uv, src + 4 + frame * 8, 8);
            kr_write32(c, geo + offset, uv[0]);
            kr_write32(c, geo + offset + 4, uv[1]);
            src += 4 + frames * 8;
        }
    }
}
#endif
