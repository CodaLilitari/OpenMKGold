/* Material contexts kept with each of the game's texture pages.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_DRAW_TEXTURE_H
#define MKG_DRAW_TEXTURE_H

enum {
    SURFACE_BYTES = 40, MATERIAL_SIZE = 192, PAGE_MATERIALS = 5,
    PAGE_SIZE_BYTES = SURFACE_BYTES + PAGE_MATERIALS * MATERIAL_SIZE,
    SURFACE_BASE = 0x8C2202F0u, MATERIAL_BASE = SURFACE_BASE + SURFACE_BYTES,
    SOLID_MATERIAL = 0x8C21FD80u
};

#ifdef MKG_STANDALONE
void mkg_submit(kr_ctx *c, const uint32_t *data, unsigned words);
#endif

#endif
