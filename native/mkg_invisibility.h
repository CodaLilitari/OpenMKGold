/* Smoke uses Reptile's native invisibility move from Gold US V1.006.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_INVISIBILITY_H
#define MKG_INVISIBILITY_H

extern void f_8c0e3480(kr_ctx *c);

/* Called only for confirmed Smoke variants. Both button edges can start
 * the move. Check the same active-low chord as the retail condition
 * 8C0E5200 (masks at 8C323E90) before redirecting either lookup. */
static int smoke_invisibility(kr_ctx *c, unsigned p, uint32_t table) {
    if (table != 0x8c3227c8u && table != 0x8c32285cu) return 0;
    if (kr_read32(c, 0x8c2f313cu) != 0) return 0;
    uint32_t top = ~kr_read32(c, 0x8c2f3078u) >> (p ? 8 : 0);
    uint32_t bottom = ~kr_read32(c, 0x8c2f307cu) >> (p ? 4 : 0);
    if ((top & 0x71u) != 0x60u || (bottom & 7u)) return 0;

    /* Smoke uses fighter index zero. Point R4 at Reptile's entry in
     * the Block table, which contains only move 1F and a terminator
     * (8C32302C). The other table also contains a finisher. Leave the
     * original tables intact and let the game enforce its combat gates. */
    c->r[4] = 0x8c3227f0u;
    f_8c0e3480(c);
    return 1;
}

#endif
