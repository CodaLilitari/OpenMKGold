/* Model and texture residency, Gold US V1.006. The file names and the page layout
 * are in the player's data. A place can hold several 512-pixel texture pages.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

struct model_files {
    uint32_t geometry, textures;
    int16_t page, id;
};
struct resource {
    uint32_t files, loaded;
};
#define next_place GLOBAL(int32_t, 0x8C2F219Cu)
#define pages      (&GLOBAL(uint32_t, 0x8C2F2118u))
#define occupied   (&GLOBAL(int32_t, 0x8C2F21B4u))
#define page_id    (&GLOBAL(int32_t, 0x8C2F2154u))
#define page_owner (&GLOBAL(uint32_t, 0x8C2F20DCu))
#define unpack     REGISTER(0x8C2F2190u)

PORT(8c0619c0, 24) {
    (void)c;
    spend(ROUTINE);
    /* The first available byte is the end of the image plus 128 KiB, aligned up. */
#ifdef MKG_STANDALONE
    const uint32_t first = 0x8C638860u;
#else
    const uint32_t first = ((REGISTER(0x8C050BCCu) | 0x80000000u) & ~31u) + 0x20020u;
#endif
    static const uint32_t offsets[] = {
        0, 0, 0x2000, 0x6000, 0x13800, 0x1B000, 0xED800, 0x17D800, 0x20D800, 0x29D800,
        0x32D800, 0x34B000, 0x35C800, 0x3A0000, 0x3A0000
    };
    for (unsigned i = 0; i < sizeof offsets / sizeof *offsets; ++i) pages[i] = first + offsets[i];
    unpack = pages[14] + 0xAB000u;
    REGISTER(0x8C2F2194u) = unpack + 0x100200u;
    REGISTER(0x8C2F2198u) = unpack + 2 * 0x100200u;
}

PORT(8c0617c0, 24) {
    (void)c;
    spend(ROUTINE);
    page_id[13] = page_id[14] = -1;
}

/* A sprite has one texture, a polygon object has a linked row of material groups.
 * Keep the file's local page as well as the relocated page so the same GEO can
 * be used again in another place. */
static void bind_pages(uint32_t model, unsigned page) {
    const int32_t count = GLOBAL(int32_t, model + 8);
    for (int32_t i = 0; i < count; i++) {
        if (i) spend(45);
        uint32_t part = model + 32u + 32u * (uint32_t)i;
        if (GLOBAL(uint8_t, part) & 0x80) {
            uint32_t sprite = part + REGISTER(part + 12);
            GLOBAL(uint16_t, sprite + 20) = (uint16_t)(page + GLOBAL(int8_t, part + 2));
        } else {
            int groups = GLOBAL(int16_t, part + 2);
            uint32_t material = part + REGISTER(part + 4) + 4;
            for (int j = 0; j < groups; ++j) {
                if (j) spend(14);
                GLOBAL(uint16_t, material + 8) = (uint16_t)(page + GLOBAL(int16_t, material));
                material += (1 + GLOBAL(int16_t, material + 6)) * 32u;
            }
        }
    }
}

static void load_file(kr_ctx *c, uint32_t name, uint32_t dest, uint32_t from) {
    c->r[4] = name;
    c->r[5] = dest;
    port_call_at(c, 0x8C060F00u, from);
}

PORT(8c0617e0, 32000000) {
    spend(ROUTINE);
    uint32_t key = c->r[4], owner = 0x8C000000u | (ADDRESS(key) & 0xFFFFFFu);
    struct resource *model = EDIT(struct resource, key);
    const struct model_files *files = port_view(model->files);
    int place = files->page;
    const int id = files->id;
    const int variant = place == 8;
    if (place == -1) {
        if (next_place == -1) next_place = 0;
        for (int i = 0; i < 4; ++i) {
            if (i) spend(8);
            if (occupied[i] == id) return;
        }
        if ((unsigned)next_place >= 4) return;
        occupied[next_place] = id;
        place = next_place + 6;
    } else {
        if (variant) place += next_place;
        if ((unsigned)place >= 15) return;
        occupied[place] = id;
    }
    if (variant || page_id[place] != id || page_owner[place] != owner || !model->loaded) {
        page_owner[place] = owner;
        page_id[place] = id;
        uint32_t data = model->loaded = pages[place];
        port_call_at(c, 0x8C05FD80u, 0x8C0618B8u);
        load_file(c, files->geometry, data, 0x8C0618C0u);
        load_file(c, files->textures, unpack, 0x8C0618C8u);
        int32_t count = GLOBAL(int32_t, unpack + 8);
        uint32_t image = unpack + 64, step = (place ? 0x80000u : 0x4000u) + 32u;
        for (int32_t i = 0; i < count; i++) {
            if (i) spend(16);
            c->r[4] = (uint32_t)(place + i);
            c->r[5] = image;
            port_call_at(c, 0x8C05F2C0u, 0x8C0618E0u);   /* the roster and stage enhancements identify this caller */
            image += step;
        }
        bind_pages(data, (unsigned)place);
    }
    next_place = -1;
}
