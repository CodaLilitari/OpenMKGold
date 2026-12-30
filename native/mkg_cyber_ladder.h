/* Arcade ladder, US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
enum { LADDER_GEO_BYTES = 0x9b80, LADDER_STRIDE = 0x120, LADDER_Y = 444 };

/* Page 12 is shared by the selector, tower and stages. Require LADDER_G,
 * its expected allocation and room for three private one-quad sprites. */
static uint32_t robot_ladder_geo(kr_ctx *c)
{
    uint32_t geo = kr_read32(c, 0x8c578ad0u);
    if (kr_read32(c, 0x8c2f2184u) != 0x42u || !kr_is_ram(geo) ||
        (geo & 0xffffffu) > 0xff6000u || geo != kr_read32(c, 0x8c2f2148u) ||
        kr_read32(c, 0x8c2f214cu) != geo + 0x43800u ||
        kr_read32(c, geo) != 0x76312e30u || kr_read32(c, geo + 4) != LADDER_GEO_BYTES ||
        kr_read32(c, geo + 8) != 36u) return 0;
    return geo;
}

static void robot_ladder_upload(kr_ctx *c, uint32_t pixels)
{
    unsigned player = kr_read32(c, 0x8c33619cu) == 1 ? 0 : 1;
    int meat = meat_locked(player);
    const uint32_t *outfit = prototype_tile(portrait_worn(c, player, 0));
    if (!meat && !outfit && !cyber_player(c, 0) && !cyber_player(c, 1)) return;
    uint32_t geo = robot_ladder_geo(c);
    if (!geo || !kr_is_ram(pixels) || (pixels & 0xffffffu) < 64u ||
        (pixels & 0xffffffu) > 0xf80000u || kr_read32(c, pixels - 64) != 0x76312e30u ||
        kr_read32(c, pixels - 60) != 0x80040u || kr_read32(c, pixels - 32) != 0x02000200u ||
        kr_read32(c, geo + 0x1c0) != 0x10000u || kr_read32(c, geo + 0x1c4) != 0x8b5cu)
        return;

    /* Blank regions below the tower art. Replicate a one-pixel border
     * so the stock filter can never sample a neighboring portrait. */
    static const unsigned tile_x[] = {0, 360, 424};
    /* There is one climbing player. Reuse the same two tiles for either shade. */
    uint32_t src[58 * 58];
    for (unsigned i = 0; i < 3; ++i) {
        unsigned portrait = HIDDEN_COUNT + i;
        if (i) portrait += robot_color(player) & 2u;
        else if (mkg_robot_id(player) == 4 && robot_color(player)) portrait = ICE_PORTRAIT;
        if (i == 1 && human_smoke(c, player))
            portrait = robot_color(player) ? HUMAN_ALT_PORTRAIT : HUMAN_PORTRAIT;
        if (outfit && !i) memcpy(src, outfit, sizeof src);
        else if (!meat || i || !meat_tile(src)) read_portrait(kr_ram + (pixels & 0xffffffu), portrait, src);
        for (unsigned y = 0; y < 60; ++y) {
            unsigned sy = y == 0 ? 0 : y == 59 ? 57 : y - 1;
            for (unsigned x = 0; x < 60; ++x) {
                unsigned sx = x == 0 ? 0 : x == 59 ? 57 : x - 1;
                uint32_t rgba = src[58 * sy + sx];
                uint16_t v = 0x8000u | ((rgba & 0xf8u) << 7) |
                             ((rgba >> 6) & 0x3e0u) | ((rgba >> 19) & 31u);
                kr_write16(c, pixels + 2 * ((LADDER_Y + y) * 512 + tile_x[i] + x), v);
            }
        }

        /* Clone the first fighter quad. Its relative offset is based at
         * descriptor + 4. The loader relocates only the stock materials. */
        uint32_t g = geo + LADDER_GEO_BYTES + i * LADDER_STRIDE;
        uint32_t quad = g + 64, app = g + 224, sprite = g + 240;
        cyber_hud_copy(c, g, geo, 32);
        kr_write32(c, g + 4, 224);
        kr_write32(c, g + 8, 1);
        cyber_hud_copy(c, g + 32, geo + 0x1c0u, 32);
        kr_write32(c, g + 36, 28);
        cyber_hud_copy(c, quad, geo + 0x8d20u, 160);
        kr_write16(c, quad + 8, 12);
        for (unsigned v = 0; v < 4; ++v) {
            float u = (tile_x[i] + (v < 2 ? 0.5f : 59.5f)) / 512.0f;
            float t = (LADDER_Y + (v & 1 ? 0.5f : 59.5f)) / 512.0f;
            kr_write32(c, quad + 56 + v * 32, kr_f_bits(u));
            kr_write32(c, quad + 60 + v * 32, kr_f_bits(t));
        }
        cyber_hud_copy(c, app, 0x8c578accu, 12);
        kr_write32(c, app + 4, g);
        cyber_hud_copy(c, sprite, i ? 0x8c579adcu : 0x8c579b5cu, 32);
        kr_write32(c, sprite + 4, app);
        kr_write32(c, sprite + 24, 0);
    }
}

/* Only 8C0EAAC0 creates the climbing player's mugshot. Opponents use
 * 8C0EB060 and the unchanged fighter table, even in a mirror matchup. */
static void robot_ladder_player(kr_ctx *c)
{
    unsigned p = kr_read32(c, 0x8c33619cu) == 1 ? 0 : 1;
    int meat = meat_locked(p);
    int outfit = portrait_worn(c, p, 0) != 0;
    if (!meat && !outfit && !cyber_player(c, p)) return;
    uint32_t geo = robot_ladder_geo(c);
    unsigned smoke = !meat && !outfit && mkg_robot_id(p) == 0;
    unsigned i = smoke ? 1u + (human_smoke(c, p) ? 0u : robot_color(p) & 1u) : 0u;
    uint32_t g = geo + LADDER_GEO_BYTES + i * LADDER_STRIDE;
    uint32_t original = smoke ? 0x579adcu : 0x579b5cu;
    if (meat || outfit) {
        unsigned id = kr_read32(c, RAM_P1_FIGHTER + p * 8);
        if (id > 22) return;
        original = kr_read32(c, 0x8c324908u + 4 * id) << 2;
    }
    /* Unlike the HUD, these handles are unsigned RAM word offsets. */
    if (geo && kr_read32(c, 0x8c2f3108u) == original >> 2 &&
        kr_read32(c, g + 244) == g + 224 && kr_read32(c, g + 228) == g)
        kr_write32(c, 0x8c2f3108u, ((g + 240) & 0xffffffu) >> 2);
}
