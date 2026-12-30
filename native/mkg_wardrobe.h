/* Gold US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_WARDROBE_H
#define MKG_WARDROBE_H

/* Additional portraits, never new outfits. The three appearance
 * pointers in 8C32C6F8 give the model, part tree and frozen tree.
 * Join the model filename to the retail disc directory. In each tree
 * the neck and shoulders have pose offsets 32, 80 and 96. The IMG
 * follows the GEO. Keep this separate from prototype_suits so the
 * costume cycle and the combat loader continue to use retail slots.
 * Goro and Noob also need a first pose. The table at 8C32E314
 * aliases their VS records to Shinnok and Reiko respectively.
 * Gold uses the red Sonya and blue-band Liu Kang alternates as
 * their stock VS images. Refit those cards for the first outfits. */
static const struct outfit_source wardrobe_sources[] = {
    /* ID slot key head arms  GEO LBA, size */
    { 0, 1,  9, 2,  3,  6, 530825, 385152}, /* SC_A_GEO */
    { 0, 2, 10, 2,  3,  6, 531756, 384800}, /* SC_G_GEO */
    { 1, 1, 12, 2,  4,  7, 526932, 384544}, /* RA_A_GEO */
    { 1, 2, 13, 2,  4,  7, 527698, 366720}, /* RA_G_GEO */
    { 2, 1, 15, 2, 15, 18, 529379, 543616}, /* SB_A_GEO */
    { 2, 3, 16, 2, 15, 18, 529774, 542784}, /* SB_E_GEO */
    { 3, 1, 18, 2,  4,  7, 235555, 407648}, /* LK_A_GEO */
    { 3, 2, 19, 2,  4,  7, 236399, 410688}, /* LK_G_GEO */
    { 4, 1, 21, 2,  3,  6, 537159, 416448}, /* SZ_A_GEO */
    { 4, 2, 22, 2,  3,  6, 537812, 390336}, /* SZ_G_GEO */
    { 5, 1, 24, 2, 15, 18, 544440, 540000}, /* WG_A_GEO */
    { 6, 1, 50, 2,  3,  6, 535186, 417632}, /* SH_A_GEO */
    { 7, 1, 26, 2,  3,  7, 524120, 414880}, /* NS_A_GEO */
    { 8, 1, 52, 2,  3,  6, 526088, 465696}, /* QC_A_GEO */
    { 9, 1, 40, 5,  2,  7, 538262, 381792}, /* TA_A_GEO */
    { 9, 3, 41, 5,  2,  7, 538578, 387136}, /* TA_E_GEO */
    {10, 1, 34, 2,  6,  9, 528137, 494496}, /* RE_A_GEO */
    {10, 2, 35, 2,  6,  9, 528879, 492800}, /* RE_G_GEO */
    {11, 1, 37, 2,  4,  7, 237130, 387520}, /* ME_A_GEO */
    {11, 3, 38, 2,  3,  6, 237449, 395424}, /* ME_E_GEO */
    {12, 1, 43, 2,  3,  6, 229844, 422304}, /* JA_A_GEO */
    {13, 1, 31, 2,  3,  6, 231966, 423456}, /* JX_A_GEO */
    {13, 2, 32, 2,  3,  6, 232638, 422944}, /* JX_G_GEO */
    {14, 1, 45, 2,  4,  7, 230792, 449824}, /* JC_A_GEO */
    {14, 3, 46, 2,  4,  7, 231141, 443168}, /* JC_E_GEO */
    {15, 1, 48, 2,  4,  7, 228719, 588576}, /* GO_GEO */
    {16, 1, 54, 5,  2,  6, 233104, 331744}, /* KI_A_GEO */
    {17, 1, 28, 2,  3,  6, 522621, 379616}, /* NNS_A_GE */
    {17, 3, 29, 2,  3,  6, 522936, 370496}, /* NNS_E_GE */
    {18, 1, 64, 2,  3,  6, 219082, 398880}, /* BA_A_GEO */
    {19, 1, 58, 5,  2,  7, 238223, 367520}, /* MI_A_GEO */
    {20, 1, 60, 2,  3,  6, 224760, 411040}, /* CY_A_GEO */
    {21, 1, 56, 2,  4,  7, 233816, 382464}, /* KL_A_GEO */
    {22, 1, 62, 2,  4,  7, 532479, 407264}, /* SE_A_GEO */
    {15, 0, 47, 2,  4,  7, 228719, 588576}, /* GO_GEO */
    {17, 0, 27, 2,  3,  6, 523246, 380320}, /* NNS_GEO */
    { 2, 0, 14, 2, 15, 18, 530300, 543616}, /* SB_GEO */
    { 3, 0, 17, 2,  4,  7, 236067, 415136}, /* LK_GEO */
};

enum {
    CARD_GO = SUIT_LK + 1, CARD_KI, CARD_BA, CARD_MI, CARD_KL, CARD_SE,
    CARD_COUNT = PROTO_COUNT + sizeof wardrobe_sources / sizeof wardrobe_sources[0]
};

static unsigned wardrobe_find(unsigned fighter, unsigned slot) {
    if (fighter > 22 || slot > 3) return 0;
    for (unsigned i = 0; i < CARD_COUNT - PROTO_COUNT; ++i) {
        const struct outfit_source *src = wardrobe_sources + i;
        if (src->fighter == fighter && src->suit == slot) return PROTO_COUNT + i;
    }
    return 0;
}

static const struct outfit_source *portrait_source(unsigned look) {
    if (!look || look >= CARD_COUNT) return NULL;
    if (look < PROTO_COUNT) return prototype_source(look);
    return wardrobe_sources + (look - PROTO_COUNT);
}

static unsigned portrait_fighter(unsigned look) {
    if (!look || look >= CARD_COUNT) return UINT32_MAX;
    if (look < PROTO_COUNT) return prototype_suits[look].fighter;
    return portrait_source(look)->fighter;
}

static unsigned portrait_rig(unsigned look) {
    static const uint8_t rig[] = {
        SUIT_SC, SUIT_RA, SUIT_SB, SUIT_LK, SUIT_SZ, SUIT_WG, SUIT_SH,
        SUIT_NS, SUIT_QC, SUIT_TA, SUIT_RE, SUIT_ME, SUIT_JA, SUIT_JX,
        SUIT_JC, CARD_GO, CARD_KI, SUIT_NOOB, CARD_BA, CARD_MI, SUIT_CY,
        CARD_KL, CARD_SE
    };
    if (look < PROTO_COUNT) return prototype_suits[look].source;
    return rig[portrait_fighter(look)];
}

#endif
