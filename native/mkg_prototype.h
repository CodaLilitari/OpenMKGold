/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PROTOTYPE_H
#define MKG_PROTOTYPE_H

/* Each entry selects one of the player's Gold models. The original key
 * identifies its IMG page. The remaining fields locate the same pair on
 * the disc for previews before the fight has loaded. The IMG immediately
 * follows its GEO. All addresses refer to the US retail release. */
struct outfit_source {
    uint8_t fighter, suit, key, head, arm, far_arm;
    uint32_t lba, bytes;
};
enum {
    SUIT_CY, SUIT_TA, SUIT_SC, SUIT_RA, SUIT_SB, SUIT_SZ, SUIT_WG, SUIT_SH, SUIT_NS,
    SUIT_QC, SUIT_RE, SUIT_ME, SUIT_JA, SUIT_JX, SUIT_JC, SUIT_NOOB, SUIT_SKULL, SUIT_HOOD,
    SUIT_LK
};
static const struct outfit_source outfit_sources[] = {
    /*  ID   suit key head arms    GEO LBA, size */
    { 20, 0, 59, 2,  4,  7, 225358, 407264 }, /* Cyrax, masked */
    {  9, 0, 39, 5,  2,  7, 538897, 381792 }, /* Tanya */
    {  0, 0,  8, 2,  3,  6, 531438, 385152 },
    {  1, 0, 11, 2,  4,  7, 527381, 384544 },
    {  2, 0, 14, 2, 15, 18, 530300, 543616 },
    {  4, 0, 20, 2,  3,  6, 537492, 390336 },
    {  5, 0, 23, 2, 15, 18, 544833, 546144 },
    {  6, 0, 49, 2,  3,  6, 535519, 417632 },
    {  7, 0, 25, 2,  3,  7, 524452, 418336 },
    {  8, 0, 51, 2,  3,  6, 526445, 465696 },
    { 10, 0, 33, 2,  6,  9, 528508, 494496 },
    { 11, 0, 36, 2,  4,  7, 237772, 391648 },
    { 12, 0, 42, 2,  3,  6, 230326, 422304 },
    { 13, 0, 30, 2,  3,  6, 232302, 423456 },
    { 14, 0, 44, 2,  4,  7, 231487, 449824 },
    { 17, 0, 27, 2,  3,  6, 523246, 380320 },
    { 17, 1, 28, 2,  3,  6, 522621, 379616 }, /* Noob's silver body */
    { 17, 3, 29, 2,  3,  6, 522936, 370496 }, /* Noob's white hood */
    {  3, 2, 19, 2,  4,  7, 236399, 410688 }
};

/* Append to each fighter's distinct retail cycle in G, E order, as in
 * the April PlayStation comparisons. Never index Gold's four columns
 * with these numbers. Zero always means the ordinary game. */
enum prototype_suit {
    PROTO_NONE, CY_LIME, KI_MK4, SC_RIBS, SC_SILVER, RA_BLUE, RA_RED,
    SB_CAMO, SB_CRIMSON, SZ_STEEL, SZ_FROST, WG_BRONZE, WG_BLACK,
    SH_SILVER, SH_RED, NS_LEGION, NS_EMBER, QC_IVORY, QC_GOLD,
    TA_LEOPARD, RE_SCALES, RE_HOOD, ME_INK, JA_LEATHER, JA_RED, JX_STEEL,
    JC_GI, NOOB_VIOLET, NOOB_RED, LK_BLACK, TA_PEARL, PROTO_COUNT
};
struct prototype_info {
    uint8_t fighter, source;
    const char *name;
};
static const struct prototype_info prototype_suits[PROTO_COUNT] = {
    [CY_LIME]     = {20, SUIT_CY,    "lime"},
    [KI_MK4]      = {16, SUIT_TA,    "mk4"},
    [SC_RIBS]     = { 0, SUIT_SC,    "ribs"},
    [SC_SILVER]   = { 0, SUIT_SKULL, "silver_skull"},
    [RA_BLUE]     = { 1, SUIT_RA,    "blue_armor"},
    [RA_RED]      = { 1, SUIT_RA,    "red_armor"},
    [SB_CAMO]     = { 2, SUIT_SB,    "camo"},
    [SB_CRIMSON]  = { 2, SUIT_SB,    "crimson"},
    [SZ_STEEL]    = { 4, SUIT_SZ,    "steel"},
    [SZ_FROST]    = { 4, SUIT_SZ,    "frost"},
    [WG_BRONZE]   = { 5, SUIT_WG,    "bronze"},
    [WG_BLACK]    = { 5, SUIT_WG,    "black_gold"},
    [SH_SILVER]   = { 6, SUIT_SH,    "silver"},
    [SH_RED]      = { 6, SUIT_SH,    "black_red"},
    [NS_LEGION]   = { 7, SUIT_NS,    "legion"},
    [NS_EMBER]    = { 7, SUIT_NS,    "ember"},
    [QC_IVORY]    = { 8, SUIT_QC,    "ivory"},
    [QC_GOLD]     = { 8, SUIT_QC,    "gold"},
    [TA_LEOPARD]  = { 9, SUIT_TA,    "leopard"},
    [RE_SCALES]   = {10, SUIT_RE,    "scales"},
    [RE_HOOD]     = {10, SUIT_HOOD,  "white_hood"},
    [ME_INK]      = {11, SUIT_ME,    "ink"},
    [JA_LEATHER]  = {12, SUIT_JA,    "leather"},
    [JA_RED]      = {12, SUIT_JA,    "red_armor"},
    [JX_STEEL]    = {13, SUIT_JX,    "steel"},
    [JC_GI]       = {14, SUIT_JC,    "blue_gi"},
    [NOOB_VIOLET] = {17, SUIT_NOOB,  "violet_armor"},
    [NOOB_RED]    = {17, SUIT_NOOB,  "red_armor"},
    [LK_BLACK]    = { 3, SUIT_LK,    "black_band"},
    [TA_PEARL]    = { 9, SUIT_TA,    "pearl"}
};

static const struct outfit_source *prototype_source(unsigned suit) {
    return &outfit_sources[prototype_suits[suit].source];
}

static unsigned prototype_next(unsigned fighter, unsigned previous) {
    for (unsigned i = previous + 1; i < PROTO_COUNT; ++i)
        if (prototype_suits[i].fighter == fighter) return i;
    return 0;
}

static unsigned prototype_cell(kr_ctx *c, unsigned cell) {
    if (cell == 22) return 17; /* the Noob portrait, independent of Reiko underneath */
    if (!cell || cell > 20) return UINT32_MAX;
    return kr_read8(c, 0x8c3371f8u + cell - 1);
}

/* A preview belongs to the current tile. Its high bit records whether
 * the other cursor is on that tile for the render callback. */
enum { PROTO_SHARED = 128, PROTO_INDEX = 127 };
static int prototype_partner(kr_ctx *c, unsigned p) {
    return kr_read32(c, 0x8c21f044u) == 1 && kr_read32(c, RAM_P1_NUMHIDE + 4 * p);
}

static void prototype_hover(kr_ctx *c, unsigned p, unsigned suit) {
    rs.pick[p].preview = (uint8_t)suit;
    /* 8C155080 / 8C1554C0 commit partners directly, bypassing the
     * first fighter's confirm hook. Keep the pending choice by seat. */
    if (prototype_partner(c, p)) rs.pick[p].partner = (uint8_t)suit;
}

static unsigned prototype_choice(kr_ctx *c, unsigned p) {
    unsigned suit = rs.pick[p].preview & PROTO_INDEX;
    if (!suit || suit >= PROTO_COUNT || !meat_enabled() ||
        prototype_cell(c, meat_cell(c, p)) != prototype_suits[suit].fighter) return 0;
    return suit;
}

static void prototype_confirm(kr_ctx *c, unsigned p) {
    if (!meat_enabled()) return;
    unsigned suit = prototype_choice(c, p);
    if (rs.meat[p] || kr_read32(c, RAM_P1_HIDMODE + 4 * p)) suit = 0;
    rs.pick[p].locked = (uint8_t)suit;
    rs.pick[p].preview = 0;
}

/* 8C155B40 leaves the shared retail counter alone on the second
 * fighter. Use those extra turns for the partner's own looks and
 * return to the shared wardrobe at the end. */
static void prototype_partner_flip(kr_ctx *c, unsigned p) {
    unsigned cell = meat_cell(c, p);
    if (cell > 20 || !cell || kr_read32(c, RAM_P1_HIDMODE + 4*p)) return;
    prototype_hover(c, p, prototype_next(prototype_cell(c, cell), prototype_choice(c, p)));
}

static unsigned prototype_requested(kr_ctx *c, unsigned seat) {
    if (seat > 3 || !meat_enabled()) return 0;
    unsigned p = seat & 1u;
    uint32_t id = kr_read32(c, RAM_P1_FIGHTER + 8 * p + 4 * (seat >> 1));
    unsigned selected = seat;
    /* 8C08B9E0 puts partners in front on even rounds. 8C08B6E0
     * saved both pairs in pick order before the first round. */
    if (kr_read32(c, 0x8c21f044u) == 1) {
        uint32_t round = kr_read32(c, 0x8c316260u);
        if (round && !(round & 1u) && kr_read32(c, 0x8c3163e0u + 4*(seat ^ 2u)) == id)
            selected ^= 2u;
    } else if (seat >= 2) return 0;
    unsigned suit = selected < 2 ? rs.pick[p].locked : rs.pick[p].partner;
    if (!suit || suit >= PROTO_COUNT || kr_read32(c, RAM_P1_MEAT + 4 * seat)) return 0;
    return id == prototype_suits[suit].fighter ? suit : 0;
}

/* Resolve only identical picks. P2 gets the other prototype if one
 * exists, otherwise the fighter's normal outfit. Neither choice is
 * overwritten, so confirm order and rollback cannot affect the result. */
static unsigned prototype_mirror(unsigned suit) {
    unsigned id = prototype_suits[suit].fighter;
    unsigned other = prototype_next(id, suit);
    if (!other) other = prototype_next(id, 0);
    return other == suit ? 0 : other;
}

static unsigned prototype_worn(kr_ctx *c, unsigned seat) {
    unsigned suit = prototype_requested(c, seat);
    if (suit && (seat & 1u) && prototype_requested(c, seat - 1) == suit)
        return prototype_mirror(suit);
    return suit;
}

/* In the middle of a round, 8C0F9280 promotes a partner to the
 * active object without moving its model. Match 8C132F40's owner
 * test so thawing and diagnostics still use the right page. */
static unsigned prototype_active_seat(kr_ctx *c, unsigned p) {
    if (kr_read32(c, 0x8c21f044u) == 1) {
        uint32_t actor = kr_read32(c, 0x8c3162f4u + 4*p);
        if (actor && actor == kr_read32(c, 0x8c2f21a4u + 4*(2+p))) return 2+p;
    }
    return p;
}

static const char *prototype_label(kr_ctx *c, unsigned side) {
    unsigned suit = prototype_choice(c, side);
    if (!suit) suit = prototype_worn(c, prototype_active_seat(c, side));
    return suit ? prototype_suits[suit].name : "";
}

#endif
