/* Compose fight labels from the player's font sheet. US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
extern void f_8c0689e0(kr_ctx *c);

typedef struct {
    uint32_t original_sprite;
    uint16_t geo_offset;
    uint8_t x, y, width;
    uint8_t spans[5][4]; /* source x, source y, destination x offset, width */
} cyber_hud_label;

/* Two unused rectangles on the first 128x64 MK4FONTN page. */
static const cyber_hud_label cyber_hud_labels[] = {
    /* CY from Cyrax, B, ER and SUB-ZERO from Sub-Zero. */
    {0x8C57274Cu, 0x1B20, 0, 56, 120,
        {{47,32,0,18}, {20,0,18,9}, {42,0,27,18}, {0,0,49,71}}},
    /* S, O and E from Sub-Zero, M from Mileena, K from Sektor. */
    {0x8C57272Cu, 0x1C40, 80, 48, 48,
        {{0,0,0,9}, {66,16,9,11}, {60,0,20,10}, {89,0,30,9}, {42,0,39,9}}}
};

static void cyber_hud_copy(kr_ctx *c, uint32_t dst, uint32_t src, unsigned bytes)
{
    for (unsigned i = 0; i < bytes; i += 4)
        kr_write32(c, dst + i, kr_read32(c, src + i));
}

static void cyber_hud_compose(kr_ctx *c, uint32_t geo, uint32_t pixels,
                              const cyber_hud_label *label)
{
    for (unsigned y = 0; y < 8; ++y) {
        uint32_t dst = pixels + (label->y + y) * 256u + label->x * 2u;
        for (unsigned i = 0; i < sizeof(label->spans)/sizeof(label->spans[0]); ++i) {
            const uint8_t *s = label->spans[i];
            uint32_t src = pixels + (s[1] + y) * 256u + s[0] * 2u;
            for (unsigned x = 0; x < s[3]; ++x)
                kr_write16(c, dst + (s[2] + x) * 2u, kr_read16(c, src + x * 2u));
        }
    }

    /* Each name gets a private, single-quad GEO and sprite so its stock
     * fighter can appear in the same match. Keep all originals intact. */
    uint32_t g = geo + label->geo_offset, quad = g + 64, app = g + 224, sprite = g + 240;
    cyber_hud_copy(c, g, geo, 32);
    kr_write32(c, g + 4, 224);
    kr_write32(c, g + 8, 1);
    cyber_hud_copy(c, g + 32, geo + 0xA0u, 32); /* name quad 4 */
    kr_write16(c, g + 36, label->width);
    kr_write32(c, g + 44, 20); /* relative offset to quad */
    kr_write32(c, g + 48, kr_f_bits((float)label->width));
    kr_write32(c, g + 56, kr_f_bits((float)label->width));
    cyber_hud_copy(c, quad, geo + 0x720u, 160);
    for (unsigned v = 0; v < 4; ++v) {
        float u = (label->x + (v < 2 ? 0 : label->width - 1)) / 128.0f;
        float t = (label->y + (v & 1 ? 0 : 7)) / 64.0f;
        kr_write32(c, quad + 56 + v * 32, kr_f_bits(u));
        kr_write32(c, quad + 60 + v * 32, kr_f_bits(t));
    }
    cyber_hud_copy(c, app, 0x8C5726C0u, 12);
    kr_write32(c, app + 4, g);
    cyber_hud_copy(c, sprite, 0x8C57274Cu, 32);
    kr_write32(c, sprite + 4, app);
    kr_write32(c, sprite + 12, kr_f_bits(label->width / 512.0f));
    kr_write32(c, sprite + 24, 0);
}

static void mkg_cyber_hud_texture(kr_ctx *c, uint32_t page, uint32_t pixels)
{
    /* Fonts load before fighter selection. The allocator at 8C0619C0
     * reserves 0x2000 bytes for MK4FONTN.GEO, of which 0x1B20 are used. */
    if (page || kr_overlay_classic_mode() || kr_overlay_is_online()) return;
    uint32_t geo = kr_read32(c, 0x8C5726C4u);
    if (!geo || geo != kr_read32(c, 0x8C2F2118u) ||
        kr_read32(c, 0x8C2F2120u) - geo != 0x2000u ||
        kr_read32(c, geo + 4) != 0x1B20u || kr_read32(c, geo + 8) != 36u ||
        pixels != kr_read32(c, 0x8C2F2190u) + 64u ||
        kr_read32(c, pixels - 60) != 0x8060u ||
        kr_read32(c, pixels - 32) != 0x00400080u) return;

    cyber_hud_compose(c, geo, pixels, &cyber_hud_labels[0]);
    cyber_hud_compose(c, geo, pixels, &cyber_hud_labels[1]);
}

/* The winner task resolves its display string independently from the HUD
 * and the voice bank. Supply a persistent word-aligned guest string next
 * to the menu extension, leaving the stock winner table untouched. */
extern void f_8c0da140(kr_ctx *c);
void mkg_cyber_banner(kr_ctx *c) {
    if (!c->resume && c->pr == 0x8c09c3fau) {
        unsigned p = kr_read32(c, 0x8c31622cu) - 1;
        if (p < 2 && cyber_player(c, p)) {
            int smoke = mkg_robot_id(p) == 0;
            uint32_t ptr = 0x8c00ee40u + p * 32u;
            const char *label = smoke ? "Smoke Wins" : "Cyber Sub-Zero Wins";
            for (unsigned i = 0; i <= strlen(label); ++i) kr_write8(c, ptr + i, (uint8_t)label[i]);
            kr_write32(c, 0x8c2f3108u, ptr >> 2);
        }
    }
    f_8c0da140(c);
}

void mkg_cyber_hud_name(kr_ctx *c)
{
    if (c->pr == 0x8c0eab14u) robot_ladder_player(c);
    /* Only the two name constructors in 8C10F300. P2 is right aligned. */
    unsigned player = c->pr == 0x8C10F41Eu;
    if ((player || c->pr == 0x8C10F386u) && mkg_cyber_selected(player)) {
        uint32_t id = mkg_robot_id(player);
        const cyber_hud_label *label = &cyber_hud_labels[id == 0u];
        uint32_t geo = kr_read32(c, 0x8C5726C4u);
        uint32_t sprite = geo + label->geo_offset + 240u;
        if ((id == 0u || id == 4u) && kr_read32(c, 0x8C3162B4u + 8 * player) == id &&
            kr_read32(c, 0x8C2F3108u) == (uint32_t)((int32_t)label->original_sprite >> 2) &&
            geo && kr_read32(c, sprite + 4) == sprite - 16u &&
            kr_read32(c, sprite - 12) == geo + label->geo_offset) {
            kr_write32(c, 0x8C2F3108u, (uint32_t)((int32_t)sprite >> 2));
            if (player) kr_write32(c, 0x8C2F3134u, kr_f_bits((float)label->width));
        }
    }
    f_8c0689e0(c);
}
