/* A frame of Gold strips and their texture pages. The renderer consumes
 * this scene synchronously, before the next frame can change a texture.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game.h"
#include "draw_texture.h"
#include "kr/kr_state.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { COLS = 20, ROWS = 15, BANK_SIZE = 4 * 1024 * 1024 };

static uint8_t textures[2 * BANK_SIZE];
static const uint32_t palette[1024];
/* Pages occupy the upper half of each sampler bank. Both halves are
 * updated in lockstep when a page is loaded or replaced. */
enum { PAGE_BANK = BANK_SIZE / 2 };
static uint8_t dirty[2][PAGE_BANK / KR_STATE_PAGE];
static kr_raster_state raster;
static kr_region regions[ROWS * COLS];
static kr_parameter *parameters;
static size_t used, capacity;
static uint32_t header[8];
static unsigned current_list;

/* Snapshot the data used by subsequent drawing calls, never the host
 * pointers in the scene or the renderer's cache. Normally a checkpoint
 * falls between frames. A partly submitted strip can be resumed too. */
struct drawing_state {
    uint32_t material[8], list, colour, depth;
    uint32_t density, fog, table[128];
};
_Static_assert(sizeof(struct drawing_state) == 141 * 4 && sizeof(kr_parameter) == 18 * 4,
               "snapshot has no padding");

static int reserve(size_t count) {
    if (count <= capacity) return 1;
    if (count > (SIZE_MAX - sizeof(struct drawing_state)) / sizeof *parameters) return 0;
    kr_parameter *grown = realloc(parameters, count * sizeof *parameters);
    if (!grown) return 0;
    parameters = grown;
    capacity = count;
    return 1;
}

static size_t drawing_size(void *user) {
    (void)user;
    return sizeof(struct drawing_state) + used * sizeof *parameters;
}

static void drawing_save(void *user, uint8_t *out) {
    (void)user;
    struct drawing_state state = {
        .list = current_list, .colour = raster.background, .depth = kr_f_bits((float)raster.background_q),
        .density = raster.sampler.fog_density, .fog = raster.sampler.fog_ram
    };
    memcpy(state.material, header, sizeof header);
    memcpy(state.table, raster.sampler.fog_table, sizeof state.table);
    memcpy(out, &state, sizeof state);
    if (used) memcpy(out + sizeof state, parameters, used * sizeof *parameters);
}

static int drawing_load(void *user, const uint8_t *in, size_t size, int apply) {
    (void)user;
    struct drawing_state state;
    if (size < sizeof state || (size - sizeof state) % sizeof *parameters) return 0;
    memcpy(&state, in, sizeof state);
    if (state.list > 4 || (state.depth & 0x7f800000u) == 0x7f800000u) return 0;
    const uint8_t *data = in + sizeof state;
    size_t count = (size - sizeof state) / sizeof *parameters;
    if (!apply) {
        for (size_t i = 0; i < count; ++i) {
            kr_parameter p;
            memcpy(&p, data + i * sizeof p, sizeof p);
            if ((p.count != 8 && p.count != 16) || p.list > 4) return 0;
        }
        return reserve(count);
    }
    used = count;
    if (used) memcpy(parameters, data, used * sizeof *parameters);
    current_list = state.list;
    memcpy(header, state.material, sizeof header);
    raster.background = state.colour;
    raster.background_q = kr_bits_f(state.depth);
    raster.sampler.fog_density = state.density;
    raster.sampler.fog_ram = state.fog;
    memcpy(raster.sampler.fog_table, state.table, sizeof state.table);
    return 1;
}

void mkg_graphics_reset(void) {
    free(parameters);
    parameters = NULL;
    used = capacity = current_list = 0;
    memset(header, 0, sizeof header);
    memset(textures, 0, sizeof textures);
    memset(dirty, 0, sizeof dirty);
    kr_state_block_pages("gold-textures-a", textures + PAGE_BANK, PAGE_BANK, KR_STATE_GAME, dirty[0]);
    kr_state_block_pages("gold-textures-b", textures + BANK_SIZE + PAGE_BANK, PAGE_BANK, KR_STATE_GAME, dirty[1]);
    kr_state_part("gold-drawing", &(kr_state_code){drawing_size, drawing_save, drawing_load, NULL}, KR_STATE_GAME);
    raster = (kr_raster_state){
        .cull = 1, .alpha_ref = 255, .background = 0xff000000u,
        .background_q = kr_bits_f(kr_f_bits(0.0002f) & ~15u),
        .xmax = COLS * 32 - 1, .ymax = ROWS * 32 - 1,
        .sampler = {
            .texture = {.vram = textures, .vram_size = sizeof textures,
                        .palette = palette, .palette_entries = 1024, .text_control = 10},
            .half_offset = 7, .fog_vert = 0x7f7f7f, .clamp_max = UINT32_MAX
        }
    };
    for (unsigned i = 0; i < ROWS * COLS; ++i) {
        regions[i] = (kr_region){
            .x = i % COLS, .y = i / COLS, .clear_z = 1, .flush = 1,
            .segment = {0, KR_NO_SEGMENT, 0, KR_NO_SEGMENT, 0}
        };
    }
}

void mkg_submit(kr_ctx *c, const uint32_t *data, unsigned words) {
    if (words != 8 && words != 16) mkg_error("invalid polygon size", c->pr);
    if (used == capacity && !reserve(capacity ? 2 * capacity : 1024))
        mkg_error("unable to allocate polygon storage", c->pr);
    if (data[0] >> 29 == 4) current_list = (data[0] >> 24) & 7;
    kr_parameter *p = parameters + used++;
    p->list = current_list;
    p->count = words;
    memcpy(p->data, data, words * sizeof *data);
    if (words == 8) memset(p->data + 8, 0, 8 * sizeof *data);
}

static void present(kr_ctx *c) {
    kr_scene scene = {
        .width = COLS * 32, .height = ROWS * 32,
        .segment_count = 1, .segments = {{parameters, used}},
        .region_count = ROWS * COLS, .regions = regions
    };
    used = 0;
    mkg_render(c, &scene, &raster);
}

/* The kit sampler stores alternate 32-bit texel pairs in separate banks. */
uint32_t kr_vram64_to_32(uint32_t off) {
    return ((off & 0x7ffff8u) >> 1) | ((off & 4u) << 20) | (off & 3u);
}

struct surface {
    uint32_t type, levels, reserved, width, height, bytes, layout, offset, unused[2];
};
_Static_assert(sizeof(struct surface) == SURFACE_BYTES, "texture page descriptor");

static unsigned extent_code(uint32_t size) {
    if (size < 8 || size > 1024 || (size & (size - 1))) mkg_error("unsupported texture extent", size);
    unsigned exponent = 0;
    while (size > 8) {
        size >>= 1;
        ++exponent;
    }
    return exponent;
}

static void create_page(uint32_t addr, uint32_t width, uint32_t height, uint32_t format) {
    /* Gold allocates pages from 14 down to 0 in the top four megabytes.
     * Recreating the temporary pages 14 and 13 reuses their original space. */
    uint32_t distance = addr - SURFACE_BASE;
    if (distance % PAGE_SIZE_BYTES || distance / PAGE_SIZE_BYTES > 14)
        mkg_error("unknown texture page", addr);
    extent_code(width);
    extent_code(height);
    uint32_t offset = BANK_SIZE;
    if (distance / PAGE_SIZE_BYTES < 14) {
        const struct surface *previous = port_view(addr + PAGE_SIZE_BYTES);
        offset = previous->offset + previous->bytes;
    }
    uint32_t bytes = width * height * 2;
    if (offset < BANK_SIZE || offset > sizeof textures - bytes) mkg_error("texture storage full", addr);
    struct surface *page = port_edit(addr, sizeof *page);
    *page = (struct surface){.type = 2, .levels = 1, .width = width, .height = height,
                             .bytes = bytes, .layout = (format & 0x800) ? 0 : 4, .offset = offset};
}

static void upload_page(uint32_t addr, uint32_t source) {
    const struct surface *page = port_view(addr);
    uint32_t offset = page->offset, bytes = page->bytes;
    if (!bytes || ((offset | bytes) & 7u) || offset < BANK_SIZE || offset >= sizeof textures ||
        bytes > sizeof textures - offset ||
        bytes > 0x1000000u - (source & 0xffffffu)) mkg_error("invalid texture range", addr);
    const uint8_t *pixels = port_view(source);
    unsigned start = kr_vram64_to_32(offset) - PAGE_BANK;
    unsigned first = start / KR_STATE_PAGE, last = (start + bytes / 2 - 1) / KR_STATE_PAGE;
    for (unsigned bank = 0; bank < 2; ++bank)
        memset(dirty[bank] + first, 1, last - first + 1);
    uint8_t *left = textures + PAGE_BANK + start;
    for (size_t i = 0; i < bytes; i += 8) {
        memcpy(left + i / 2, pixels + i, 4);
        memcpy(left + BANK_SIZE + i / 2, pixels + i + 4, 4);
    }
}

/* Blend factors used by the six material templates in the game. */
static unsigned blend(uint32_t factor) {
    switch (factor) {
    case 9: case 11: return 0;   /* zero */
    case 10: return 1;           /* one */
    case 7: return 3;            /* one minus source color */
    case 8: return 4;            /* source alpha */
    case 6: return 5;            /* one minus source alpha */
    default: mkg_error("unknown blend factor", factor);
    }
}

static void build_material(uint32_t address) {
    const uint32_t *m = port_view(address);
    const struct surface *page = m[27] ? port_view(m[27]) : NULL;
    uint32_t *packed = port_edit(address + 36 * 4, 16);
    packed[0] = 0x808c0002u | ((m[2] & 7) << 24) | (page ? 8u : 0u);
    packed[1] = (m[5] << 29) | (m[6] << 27) | 0x00800000u | (page ? 0x02000000u : 0u);
    packed[2] = (blend(m[11]) << 29) | (blend(m[12]) << 26) | (m[15] << 22) |
                (m[17] << 20) | (m[21] == 2 ? 1u << 13 : 0) | (m[23] << 8) | (m[24] << 6);
    packed[3] = 0;
    if (page) {
        packed[2] |= (extent_code(page->width) << 3) | extent_code(page->height);
        packed[3] = (page->offset >> 3) | (page->layout ? 0u : 0x04000000u);
    }
}

static void fog_table(const float *values) {
    uint32_t near_value = (uint32_t)(values[0] * 255.0f);
    for (int i = 0; i < 128; ++i) {
        uint32_t far_value = (uint32_t)(values[i + 1] * 255.0f);
        raster.sampler.fog_table[i] = (near_value << 8) | far_value;
        near_value = far_value;
    }
}

int mkg_graphics_call(kr_ctx *c, uint32_t address) {
    uint32_t arg = c->r[4];
    switch (address) {
    case 0x8C178CB2u: /* Copy a material prototype, in eight-byte units. */
        if (c->r[6] != MATERIAL_SIZE / 8 - 1) mkg_error("unexpected material size", arg);
        memcpy(port_edit(arg, MATERIAL_SIZE), port_view(c->r[5]), MATERIAL_SIZE);
        break;
    case 0x8C1756D8u: {
        /* The fog setup at 8C05F5E6 asks for 2^0 through 2^8. Some
         * Windows math libraries return one ULP below the exact power
         * under FE_TOWARDZERO. The table is part of the rollback state. */
        float base = kr_f(c, 4), power = kr_f(c, 5);
        if (base == 2.0f && power >= 0.0f && power <= 8.0f && power == (float)(unsigned)power)
            kr_setf(c, 0, (float)(1u << (unsigned)power));
        else
            kr_setf(c, 0, powf(base, power));
        break;
    }
    case 0x8C02DC2Cu: create_page(arg, c->r[5], c->r[6], c->r[7]); break;
    case 0x8C02DE7Au: upload_page(arg, c->r[5]); break;
    case 0x8C02F400u: build_material(arg); break;
    case 0x8C02FBC0u:
        memcpy(header, port_view(arg + 36 * 4), 16);
        for (int i = 4; i < 8; ++i) header[i] = UINT32_MAX;
        break;
    case 0x8C02AA40u:
        memcpy(c->sq + ((arg >> 2) & 8u), header, sizeof header);
        break;
    case 0x8C02BC40u: {
        uint32_t vertex = *(const uint32_t *)port_view(arg);
        raster.background = *(const uint32_t *)port_view(vertex + 24);
        raster.background_q = kr_bits_f(*(const uint32_t *)port_view(vertex + 12) & ~15u);
        break;
    }
    case 0x8C02B98Eu: raster.sampler.fog_ram = *(const uint32_t *)port_view(c->r[15]); break;
    case 0x8C02B9F0u: fog_table(port_view(arg)); break;
    case 0x8C02BA58u: raster.sampler.fog_density = arg; break;
    case 0x8C02C620u: present(c); break;
    /* Display synchronization and the lifetime of the two temporary pages
     * are handled by the host and the fixed page layout, respectively. */
    case 0x8C02BB76u: case 0x8C02BB86u: case 0x8C02E2A8u:
    case 0x8C02C336u: case 0x8C030D92u: case 0x8C030E00u:
    case 0x8C030EE0u: case 0x8C032D9Cu:
        break;
    default: return 0;
    }
    c->r[0] = 0;
    return 1;
}
