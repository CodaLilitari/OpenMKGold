/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PROTOTYPE_MODEL_H
#define MKG_PROTOTYPE_MODEL_H

/* Gold keeps a live GEO pointer in each appearance record. Sharing
 * that record also shares the last player's texture, even when we
 * give two uploads different keys. Keep a record and both part trees
 * in the unused tail of THIS seat's model page. See port/resources.c.
 * Model pages 6..9 have 0x90000 bytes each, the largest source uses
 * 546144. Nothing persists in the retail wardrobe or disc. */
enum { SUIT_ROOM = 0x90000, SUIT_TAIL = 0x8f000, SUIT_ROW = 0x8c32c6f8u,
       SUIT_TAG = 0x4800, SUIT_PAGES = 0x8c2f2130u, SUIT_IDS = 0x8c2f216cu };
_Static_assert(SUIT_TAG + 256 * PROTO_COUNT <= 0x8000, "positive signed model keys");

static unsigned prototype_tag(unsigned suit, unsigned key) {
    return SUIT_TAG + (suit << 8) + key;
}

/* Check the live model, not just the picker, when reporting a fight
 * to the offline player. A rejected page or stale upload is observable. */
static int prototype_loaded(kr_ctx *c, unsigned seat) {
    unsigned suit = prototype_worn(c, seat);
    if (!suit) return 0;
    uint32_t page = kr_read32(c, SUIT_PAGES + 4*seat);
    const struct outfit_source *src = prototype_source(suit);
    return kr_is_ram(page) && (page & 0xffffffu) <= 0x1000000u - SUIT_ROOM &&
           kr_read32(c, SUIT_IDS + 4*seat) == prototype_tag(suit, src->key) &&
           kr_read32(c, page + SUIT_TAIL + 4) == page && kr_read32(c, page + 4) == src->bytes;
}

static int prototype_tree(kr_ctx *c, uint32_t to, uint32_t from, uint32_t model,
                          uint32_t owner, unsigned count) {
    if (!kr_is_ram(from) || (from & 0xffffffu) > 0xfffc00u || !count || count > 32) return 0;
    for (unsigned i = 0; i < count; ++i, to += 32, from += 32) {
        if (kr_read32(c, from + 4) != model) return 0;
        for (unsigned j = 0; j < 32; j += 4)
            kr_write32(c, to + j, j == 4 ? owner : kr_read32(c, from + j));
    }
    return 1;
}

static int prototype_model(kr_ctx *c, kr_fn fn, enum cyber_call mode, unsigned seat) {
    if (mode == CYBER_PARTS) {
        uint32_t actor = kr_read32(c, 0x8c2f311cu);
        if (!actor) return 0;
        for (seat = 0; seat < 2; ++seat)
            if (actor == kr_read32(c, 0x8c3162f4u + 4 * seat)) break;
        if (seat == 2) return 0;
        seat = prototype_active_seat(c, seat);
    }
    unsigned suit = prototype_worn(c, seat);
    if (!suit) return 0;
    unsigned id = prototype_suits[suit].fighter;
    if (mode != CYBER_PARTS && kr_read32(c, 0x8c2f3130u) != id) return 0;
    const struct outfit_source *src = prototype_source(suit);
    uint32_t page = kr_read32(c, SUIT_PAGES + 4 * seat);
    if (!kr_is_ram(page) || (page & 0xffffffu) > 0x1000000u - SUIT_ROOM ||
        kr_read32(c, SUIT_PAGES + 4 * seat + 4) != page + SUIT_ROOM || src->bytes > SUIT_TAIL)
        return 0;
    uint32_t own = page + SUIT_TAIL, normal = own + 32, frozen = normal + 1024;
    uint32_t base = SUIT_ROW + 48 * src->fighter + 12 * src->suit;
    uint32_t record = kr_read32(c, base);
    if (!kr_is_ram(record) || (record & 0xffffffu) > 0xfffff4u) return 0;
    uint32_t desc = kr_read32(c, record);
    if (!kr_is_ram(desc) || (desc & 0xffffffu) > 0xfffff4u) return 0;
    unsigned tag = prototype_tag(suit, src->key);
    if (mode == CYBER_LOAD) {
        if (fn == f_8c1328e0 && !kr_read8(c, 0x8c33620cu)) return 0;
        if (kr_read16(c, desc + 10) != src->key) return 0;
        /* The frozen tree can be shorter (hair) or longer (ice).
         * Count it independently, stopping at the next owner. */
        uint32_t a = kr_read32(c, base + 4), b = kr_read32(c, base + 8);
        unsigned count = 0;
        if (!kr_is_ram(b) || (b & 0xffffffu) > 0xfffc00u) return 0;
        while (count < 32 && kr_read32(c, b + 32 * count + 4) == record) ++count;
        if (b <= a || (b - a) % 32 ||
            !prototype_tree(c, normal, a, record, own, (b - a) / 32) ||
            !prototype_tree(c, frozen, b, record, own, count)) return 0;
        kr_write32(c, own, desc);
        if (kr_read32(c, own + 4) != page) kr_write32(c, own + 4, 0);
        kr_write32(c, own + 8, 0);
        kr_write16(c, desc + 10, (uint16_t)tag);
    } else if (!prototype_loaded(c, seat)) return 0;

    uint32_t row = SUIT_ROW + 48 * id, saved[12];
    const uint32_t look[3] = {own, normal, frozen};
    for (unsigned i = 0; i < 12; ++i) {
        saved[i] = kr_read32(c, row + 4 * i);
        kr_write32(c, row + 4 * i, look[i % 3]);
    }
    fn(c);
    for (unsigned i = 0; i < 12; ++i) kr_write32(c, row + 4 * i, saved[i]);
    if (mode == CYBER_LOAD) kr_write16(c, desc + 10, src->key);
    return 1;
}


/* The versus screen appears before the body loader. Predict its P2
 * tie-break here without changing either selection. Both paths use
 * the same exception rules, including different outfits of equal parity
 * and the shared team counter. See port/outfits.c, 8C1328E0. */
enum { PAIR_NONE, PAIR_SEPARATE, PAIR_CLASH };

static int wardrobe_pairs(kr_ctx *c, unsigned a, unsigned b) {
    int overlap = PAIR_NONE;
    for (unsigned i = 0; i < 2; ++i) {
        unsigned id = kr_read32(c, RAM_P1_FIGHTER + 4 * i);
        for (unsigned j = 0; j < 2; ++j) {
            if (id != kr_read32(c, RAM_P2_FIGHTER + 4 * j)) continue;
            if (id > 22) return PAIR_CLASH;
            overlap = PAIR_SEPARATE;
            if (prototype_requested(c, 2*i) || prototype_requested(c, 2*j+1)) continue;
            /* The new fighters resolve their own shades. A partner can
             * still be wearing the ordinary version of the same ID. */
            if ((!i && cyber_player(c, 0)) || (!j && cyber_player(c, 1))) continue;
            uint32_t row = 0x8c32ce78u + 4 * id;
            if (kr_read8(c, row + a) == kr_read8(c, row + b)) return PAIR_CLASH;
        }
    }
    return overlap;
}

static int wardrobe_distinct(kr_ctx *c, unsigned id, unsigned a, unsigned b) {
    if (prototype_requested(c, 0) || prototype_requested(c, 1)) return 1;
    if (meat_locked(0) != meat_locked(1) || mkg_robot_id(0) != mkg_robot_id(1) ||
        human_smoke(c, 0) != human_smoke(c, 1)) return 1;
    uint32_t row = 0x8c32ce78u + 4 * id;
    return !cyber_player(c, 0) && kr_read8(c, row + a) != kr_read8(c, row + b);
}

static unsigned portrait_worn(kr_ctx *c, unsigned p, int vs) {
    if (p > 1 || !meat_enabled() || meat_locked(p) || cyber_player(c, p) ||
        kr_read32(c, RAM_P1_MEAT + 4*p)) return 0;
    unsigned suit = prototype_worn(c, p);
    if (suit) return suit;
    unsigned id = kr_read32(c, RAM_P1_FIGHTER + 8*p);
    unsigned raw = kr_read32(c, RAM_P1_COSTUME + 4*p);
    if (id > 22 || raw > 3) return 0;
    if (vs && p) {
        unsigned a = kr_read32(c, RAM_P1_COSTUME);
        if (a < 4 && !((a ^ raw) & 1u)) {
            if (kr_read32(c, 0x8c21f044u) == 1) {
                if (wardrobe_pairs(c, a, raw) == PAIR_CLASH) raw ^= 1u;
            } else if (kr_read32(c, RAM_P1_FIGHTER) == id &&
                       !wardrobe_distinct(c, id, a, raw)) raw ^= 1u;
        }
    }
    unsigned slot = kr_read8(c, 0x8c32ce78u + 4*id + raw);
    /* Keep the original default portraits on the tower. Only
     * the VS screen needs corrections to the stock first outfits. */
    return slot || vs ? wardrobe_find(id, slot) : 0;
}

/* 0x4000..0x4800 belong to the bonus fighters and Meat. Reserve
 * a disjoint range for VS pages only. No retail model is rekeyed. */
enum { CARD_TAG = 0x1000 };
_Static_assert(CARD_TAG + 256*(CARD_COUNT-PROTO_COUNT) <= 0x4000, "VS keys overlap fighters");

static unsigned portrait_tag(unsigned suit, unsigned key) {
    if (suit < PROTO_COUNT) return prototype_tag(suit, key);
    return CARD_TAG + ((suit - PROTO_COUNT) << 8) + key;
}

/* VS_BA_GE, VS_MI_GE and VS_KL_GE have identical 234x200 quads.
 * Borrow a free one so two looks using one model never share its
 * live texture pointer. Use a fresh shadow and a consistent page for
 * either seat, so one local texture override works for both players. */
static unsigned prototype_vs_id(kr_ctx *c, unsigned p) {
    unsigned other = kr_read32(c, RAM_P1_FIGHTER + 8 * (1 - p));
    /* Crossed Baraka/Mileena picks otherwise both borrow Kung Lao. */
    if (other == 18 + p && !portrait_worn(c, 1 - p, 1)) return 21;
    return 18 + p;
}

static int prototype_vs_load(kr_ctx *c, unsigned p) {
    unsigned suit = portrait_worn(c, p, 1);
    if (!suit) return 0;
    struct vs_palette color = wardrobe_palette(suit);
    if (!color.key && !prototype_vs_art(p, suit)) return 0;
    uint32_t app = kr_read32(c, 0x8c32e314u + 4 * prototype_vs_id(c, p));
    if (!kr_is_ram(app) || (app & 0xffffffu) > 0xfffff4u) return 0;
    uint32_t desc = kr_read32(c, app);
    if (!kr_is_ram(desc) || (desc & 0xffffffu) > 0xfffff4u) return 0;
    unsigned key = kr_read16(c, desc + 10);
    if (key != 85 && key != 87 && key != 88) return 0;
    /* Let the game load the actual VS pair into this seat's independent
     * record. Only the descriptor and its page key are temporary. */
    uint32_t saved = desc;
    unsigned original = key;
    if (color.key) {
        uint32_t base = kr_read32(c, 0x8c32e314u + 4 * portrait_fighter(suit));
        if (!kr_is_ram(base) || (base & 0xffffffu) > 0xfffff4u) return 0;
        desc = kr_read32(c, base);
        if (!kr_is_ram(desc) || (desc & 0xffffffu) > 0xfffff4u) return 0;
        original = kr_read16(c, desc + 10);
        if (original != color.key) return 0;
        kr_write32(c, app, desc);
    }
    kr_write32(c, 0x8c2f3104u, (uint32_t)((int32_t)app >> 2));
    kr_write16(c, desc + 10, (uint16_t)portrait_tag(suit, key));
    if (getenv("MKG_CYBER_TRACE"))
        fprintf(stderr, "[portrait] seat %u fighter %u look %u key %x\n",
                p, portrait_fighter(suit), suit, portrait_tag(suit, key));
    f_8c0ec620(c);
    kr_write16(c, desc + 10, (uint16_t)original);
    if (color.key) kr_write32(c, app, saved);
    return 1;
}

static int prototype_vs_draw(kr_ctx *c, unsigned p) {
    unsigned suit = portrait_worn(c, p, 1);
    if (!suit) return 0;
    unsigned tag = kr_read32(c, 0x8c2f2154u + 4 * (8 + p));
    if ((tag & ~255u) != portrait_tag(suit, 0) || (tag & 255u) < 85) return 0;
    unsigned proxy = prototype_vs_id(c, p);
    unsigned id = portrait_fighter(suit);
    if (!wardrobe_palette(suit).key || id == proxy) {
        kr_write32(c, 0x8c2f3130u, proxy);
        f_8c13adc0(c);
        return 1;
    }

    /* The last two words of each 8C32E194 entry are position offsets.
     * Preserve the original artist's alignment on both sides. Borrow only
     * the two mesh links for this call. See port/outfits.c, 8C13ADC0. */
    uint32_t row = 0x8c32e194u + id*16, links = 0x8c32e194u + proxy*16;
    uint32_t saved = kr_read32(c, row), front = kr_read32(c, row+4);
    kr_write32(c, row, kr_read32(c, links));
    kr_write32(c, row+4, kr_read32(c, links+4));
    kr_write32(c, 0x8c2f3130u, id);
    f_8c13adc0(c);
    kr_write32(c, row, saved);
    kr_write32(c, row+4, front);
    return 1;
}

static void prototype_upload(kr_ctx *c, unsigned page, uint32_t buf) {
    if (page < 6 || page > 9 || c->pr != 0x8c0618e0u || !meat_enabled()) return;
    unsigned tag = kr_read32(c, 0x8c2f2154u + 4 * page);
    if (!kr_is_ram(buf) || (buf & 0xffffffu) < 64 || (buf & 0xffffffu) > 0xfc0000u ||
        kr_read32(c, buf - 64) != 0x76312e30u || kr_read32(c, buf - 60) != 0x40040u ||
        kr_read32(c, buf - 32) != 0x01000200u) return;
    unsigned key = tag & 255u;
    if (page >= 8 && key >= 85 && key <= 89) {
        unsigned suit = portrait_worn(c, page - 8, 1);
        if (!suit || tag != portrait_tag(suit, key)) return;
        unsigned start = buf & 0xffffffu;
        uint8_t *img = kr_ram + start;
        struct vs_palette color = wardrobe_palette(suit);
        if (color.key) {
            wardrobe_recolor(img, suit, color);
        } else {
            const uint16_t *art = prototype_vs_art(page - 8, suit);
            if (!art) return;
            prototype_vs_pack(img, art);
        }
        memset(&kr_ram_pages[start >> 12], 1, ((start + 0x3ffffu) >> 12) - (start >> 12) + 1);
        return;
    }
    if (tag < SUIT_TAG + 256 || tag >= SUIT_TAG + 256 * PROTO_COUNT) return;
    unsigned suit = (tag - SUIT_TAG) >> 8;
    if (key == prototype_source(suit)->key && suit == prototype_worn(c, page - 6)) {
        unsigned start = buf & 0xffffffu;
        prototype_paint(kr_ram + start, suit);
        if (suit == SB_CAMO || suit == SB_CRIMSON || suit == ME_INK || suit == SC_RIBS) {
            uint32_t model = kr_read32(c, SUIT_PAGES + 4*(page-6));
            unsigned off = model & 0xffffffu, bytes = prototype_source(suit)->bytes;
            if (kr_is_ram(model) && off <= 0x1000000u - bytes && outfit_fit(kr_ram + off, suit))
                memset(&kr_ram_pages[off >> 12], 1, ((off + bytes - 1) >> 12) - (off >> 12) + 1);
        }
        memset(&kr_ram_pages[start >> 12], 1, ((start + 0x3ffffu) >> 12) - (start >> 12) + 1);
        if (getenv("MKG_CYBER_TRACE"))
            fprintf(stderr, "[outfit] seat %u %s key %x\n", page - 6, prototype_suits[suit].name, tag);
    }
}

#endif
