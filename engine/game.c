/* Native entry points for the addresses held in Gold's objects and scripts.
 *
 * There is no code cache. Only the data following the final routine on the
 * US disc is read, and only the project's functions can be dispatched.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game.h"
#include "kr/kr_disc.h"
#include "kr/kr_state.h"

#include <fenv.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "registry.inc"

/* The kit uses this hook when a game wants to rewind disc audio. */
extern void kr_disc_register_state(void);

enum {
    FIRST_DATA = 0x17A02C, IMAGE_END = 0x618841, FILE_BASE = 0x10000,
    SECTOR = 2048, MEMORY = 16 * 1024 * 1024, TRACE_LENGTH = 32
};

static const char expected[] = "a67410c222758442a275e671c651c0fb50d09f9357069e971082a84815994fc5";
static uint8_t memory[MEMORY];
uint8_t *kr_ram = memory;
uint8_t kr_ram_pages[MEMORY / 4096];
uint64_t kr_cycles;
uint64_t kr_next_event = UINT64_MAX;
static unsigned frame;
static uint32_t recent[TRACE_LENGTH];
static uint64_t calls;
static unsigned hits[sizeof entries / sizeof *entries];
static int tracing;

/* Most function identifiers are 32-byte aligned. Reserve a bucket per 32
 * bytes, then compare the full key for the few that share a bucket. */
static uint16_t lookup[(FIRST_DATA + 31) / 32];

static int load_data(void) {
    const unsigned offset = FIRST_DATA - FILE_BASE, size = IMAGE_END - FIRST_DATA;
    uint32_t lba, bytes;
    if (!kr_disc_find("1ST_READ.BIN", &lba, &bytes) || bytes != IMAGE_END - FILE_BASE) return 0;
    uint8_t partial[SECTOR], digest[32];
    uint32_t left = size;
    uint8_t *out = memory + FIRST_DATA;
    lba += offset / SECTOR;
    if (kr_disc_read(lba++, 1, partial) != 1) return 0;
    unsigned leading = SECTOR - offset % SECTOR;
    memcpy(out, partial + offset % SECTOR, leading);
    left -= leading;
    out += leading;
    unsigned full = left / SECTOR;
    if (kr_disc_read(lba, full, out) != full) return 0;
    left %= SECTOR;
    if (left) {
        if (kr_disc_read(lba + full, 1, partial) != 1) return 0;
        memcpy(out + full * SECTOR, partial, left);
    }
    kr_sha256(memory + FIRST_DATA, size, digest);
    static const char hex[] = "0123456789abcdef";
    for (unsigned i = 0; i < sizeof digest; ++i)
        if (hex[digest[i] >> 4] != expected[i * 2] || hex[digest[i] & 15] != expected[i * 2 + 1]) return 0;
    return 1;
}

int mkg_load(const char *disc) {
    if (!kr_disc_open(disc) || !load_data()) {
        fprintf(stderr, "OpenMKGold requires the Mortal Kombat Gold US V1.006 disc. "
                        "Could not verify the game data.\n");
        return 0;
    }
    for (unsigned i = 0; i < sizeof entries / sizeof *entries; ++i) {
        uint32_t bucket = (entries[i].addr & 0xFFFFFFu) >> 5;
        if (bucket >= sizeof lookup / sizeof *lookup || i >= UINT16_MAX) return 0;
        if (!lookup[bucket]) lookup[bucket] = (uint16_t)(i + 1);
    }
    const char *trace = getenv("MKG_NATIVE_TRACE");
    tracing = trace ? 1 + (*trace == '2') : 0;
    fprintf(stderr, "OpenMKGold native: %u verified data bytes, %zu registered C routines\n",
            IMAGE_END - FIRST_DATA, sizeof entries / sizeof *entries);
    return 1;
}

unsigned mkg_frame_number(void) { return frame; }

void mkg_report(void) {
    size_t reached = 0;
    for (unsigned i = 0; i < sizeof entries / sizeof *entries; ++i) {
        if (hits[i]) reached++;
        if (tracing > 1 && hits[i]) fprintf(stderr, "used %08x %u\n", entries[i].addr, hits[i]);
    }
    fprintf(stderr, "OpenMKGold native: %u ticks, %llu dispatches, %zu distinct C entries\n",
            frame, (unsigned long long)calls, reached);
}

_Noreturn void mkg_error(const char *why, uint32_t address) {
    fprintf(stderr, "OpenMKGold: %s %08x at tick %u\nlast calls:", why, address, frame);
    for (uint64_t i = calls > TRACE_LENGTH ? calls - TRACE_LENGTH : 0; i < calls; ++i)
        fprintf(stderr, " %08x", recent[i % TRACE_LENGTH]);
    fprintf(stderr, "\n");
    mkg_report();
    exit(EXIT_FAILURE);
}

void kr_call(kr_ctx *c, uint32_t address) {
    recent[calls++ % TRACE_LENGTH] = address;
    uint32_t bucket = (address & 0xFFFFFFu) >> 5;
    if (bucket < sizeof lookup / sizeof *lookup && lookup[bucket]) {
        for (unsigned i = lookup[bucket] - 1; i < sizeof entries / sizeof *entries; i++) {
            if (entries[i].addr > address) break;
            if (entries[i].addr == address) {
                if (!hits[i]++ && tracing)
                    fprintf(stderr, "first %u %08x %08x %08x %08x %08x\n",
                            frame, address, c->r[4], c->r[5], c->r[6], c->r[7]);
                entries[i].fn(c);
                return;
            }
        }
    }
    if (!mkg_graphics_call(c, address)) mkg_error("unregistered game function", address);
}

void kr_ram_written(uint32_t start, size_t size) {
    start &= 0xFFFFFFu;
    if (size > MEMORY - start) mkg_error("invalid write", start);
    if (size) memset(kr_ram_pages + (start >> 12), 1, ((start + size - 1) >> 12) - (start >> 12) + 1);
}

void kr_trapa(kr_ctx *c, uint32_t imm, uint32_t pc) {
    (void)c;
    (void)imm;
    mkg_error("game assertion at", pc);
}

/* Direct C math for the port's matrix helpers. A full turn has 65536 units.
 * Handle axes explicitly so that rotations through them are exact. */
static float sine(unsigned angle) {
    if (!(angle & 0x7FFFu)) return 0;
    if ((angle & 0x7FFFu) == 0x4000u) return angle & 0x8000u ? -1 : 1;
    return (float)sin((angle & 65535u) * (6.283185307179586 / 65536.0));
}
void kr_fsca(kr_ctx *c, int n) {
    kr_setf(c, n, sine(c->fpul));
    kr_setf(c, n + 1, sine(c->fpul + 16384u));
}
void kr_ftrv(kr_ctx *c, int n) {
    float v[4];
    for (int k = 0; k < 4; k++) v[k] = kr_f(c, n + k);
    for (int i = 0; i < 4; i++) {
        float x = kr_xf(c, i) * v[0];
        for (int j = 1; j < 4; j++) x += kr_xf(c, i + j * 4) * v[j];
        kr_setf(c, n + i, x);
    }
}

void mkg_material_header(kr_ctx *c) {
    if (!mkg_graphics_call(c, 0x8C02AA40u)) mkg_error("missing material setup", 0x8C02AA40u);
}

static void begin(kr_ctx *c) {
    kr_call(c, 0x8C166AC0u);
    kr_call(c, 0x8C060920u);
    REGISTER(0x8C21F114u) = REGISTER(0x8C336970u) = REGISTER(0x8C336974u) = 0;
    REGISTER(0x8C336484u) = REGISTER(0x8C337C9Cu) = 0;
    REGISTER(0x8C337930u) = REGISTER(0x8C337934u) = 256;
    kr_call(c, 0x8C05E400u);
}

void mkg_start(kr_ctx *c) {
    memset(c, 0, sizeof *c);
    c->r[15] = 0x8CFFFFFCu;
    c->fpscr = 1; /* preserve rounding on return from a rollback checkpoint */
    fesetround(FE_TOWARDZERO);
    kr_state_block_pages("game-data", memory, sizeof memory, KR_STATE_GAME, kr_ram_pages);
    kr_state_block("frame", &frame, sizeof frame, KR_STATE_GAME);
    kr_state_block("game-clock", &kr_cycles, sizeof kr_cycles, KR_STATE_GAME);
    kr_disc_register_state();
    mkg_graphics_reset();
    kr_call(c, 0x8C05DF20u);
    kr_call(c, 0x8C05F6C0u);
    kr_call(c, 0x8C0619C0u);
    mkg_sound_reset();
    kr_call(c, 0x8C05D860u);
    begin(c);
}

void mkg_advance_clock(void) {
    ++frame;
    kr_cycles = (frame * KR_CPU_HZ + 59) / 60;
}

int mkg_step(kr_ctx *c) {
    mkg_advance_clock();
    mkg_poll(c);
    mkg_card_frame(c);
    mkg_sound_frame();
    kr_call(c, 0x8C05F9A0u);
    REGISTER(0x8C21F114u) = c->r[0];
    kr_call(c, 0x8C0661C0u);
    kr_call(c, 0x8C166B00u);
    if (REGISTER(0x8C21F114u)) begin(c);
    if (tracing && (frame <= 12 || !(frame % 60)))
        fprintf(stderr, "tick %u mode=%u state=%u clock=%u players=%08x,%08x\n",
                frame, REGISTER(0x8C31631Cu), REGISTER(0x8C2F3068u), REGISTER(0x8C337B60u),
                REGISTER(0x8C316304u), REGISTER(0x8C316308u));
    return 1;
}
