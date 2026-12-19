/* Disc-free controller test. Exercise the binding parser, Maple port routing
 * and OpenMKGold's native peripheral publisher. Only RAM and the callback
 * boundary are provided by this test.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "kr_input.h"
#include "kr/kr.h"
#include "kr/kr_maple.h"
#include "kr/kr_state.h"
#include <assert.h>
#include <stdlib.h>

static uint8_t ram[16 * 1024 * 1024];
uint8_t *kr_ram = ram;
uint8_t kr_ram_pages[4096];
uint64_t kr_cycles;
static kr_ctx c;
static kr_input_state ports[KR_INPUT_PORTS];

void kr_call(kr_ctx *ctx, uint32_t target) { abort(); }
void kr_state_block(const char *name, void *data, size_t size, unsigned flags) {}
uint32_t kr_read32_slow(kr_ctx *ctx, uint32_t addr) { abort(); }
void kr_write16_slow(kr_ctx *ctx, uint32_t addr, uint16_t val) { abort(); }
void kr_write32_slow(kr_ctx *ctx, uint32_t addr, uint32_t val) { abort(); }

void mkg_pad_get(kr_ctx *ctx);
void mkg_pad_vblank(kr_ctx *ctx);
void mkg_pad_exec(kr_ctx *ctx);

/* One simulated poll, including the game's VBlank snapshot and native publish. */
static void poll(void) {
    kr_input_ports(ports);
    for (int p = 0; p < kr_input_players(); p++) {
        kr_input_state *s = &ports[p];
        kr_maple_set_port(p, s->buttons, s->x, s->y, s->left, s->right);
    }
    mkg_pad_vblank(&c);
    mkg_pad_exec(&c);
}

static uint32_t field(unsigned port, unsigned offset) {
    c.r[4] = 6 * port;
    mkg_pad_get(&c);
    return kr_read32(&c, c.r[0] + offset);
}

static void key(const char *name, int down) {
    int code = kr_input_key_named(name);
    assert(code >= 0);
    kr_input_key((unsigned)code, down);
}

int main(int argc, char **argv) {
    assert(argc == 4);
    for (int mode = 0; mode < 3; mode++) {
        kr_input_reset();
        assert(kr_input_load(argv[1]));
        if (mode) assert(kr_input_load(argv[1 + mode]));
        assert(kr_input_players() == (mode ? 2 : 1));
        assert(kr_input_keyboard_port() == 0);
        int first = mode == 1, second = mode != 0;
        assert(kr_input_pad_port(0) == first && kr_input_pad_port(1) == second);
        kr_maple_connect(1, mode != 0);
        poll();
        assert(field(0, 0) == 1 && field(1, 0) == (uint32_t)(mode != 0));
        assert(field(0, 8) == 0 && field(1, 8) == 0);

        /* A keyboard tap lasts one poll. The other end of the same binding
         * on pad 1 can be held across several polls. */
        key("Space", 1);
        key("Space", 0);
        kr_input_pad_button(0, KR_PAD_EAST, 1);
        poll();
        assert(field(0, 16) == (first ? 4u : 6u));
        assert(field(1, 16) == (first ? 2u : 0u));
        poll();
        assert(field(0, 20) == 4u && field(first, 16) == 0 && field(first, 8) == 2u);
        kr_input_pad_removed(0);
        poll();
        assert(field(first, 20) == 2u && field(first, 8) == 0);

        /* Simultaneous keys and both controllers. The port masks cover
         * movement, attacks, Start, and the digital trigger flags. */
        key("W", 1);
        key("U", 1);
        key("LShift", 1);
        kr_input_pad_button(0, KR_PAD_DPAD_RIGHT, 1);
        kr_input_pad_button(0, KR_PAD_SOUTH, 1);
        kr_input_pad_button(0, KR_PAD_RIGHT_SHOULDER, 1);
        kr_input_pad_button(1, KR_PAD_NORTH, 1);
        kr_input_pad_button(1, KR_PAD_START, 1);
        kr_input_pad_button(1, KR_PAD_LEFT_SHOULDER, 1);
        poll();
        uint32_t keyboard = 0x20410, pad1 = 0x10084, pad2 = 0x20208;
        assert(field(0, 8) == (keyboard | (first ? 0 : pad1) | (second ? 0 : pad2)));
        assert(field(1, 8) == ((first ? pad1 : 0) | (second ? pad2 : 0)));
        kr_input_release_all();
        kr_input_pad_removed(0);
        kr_input_pad_removed(1);
        poll();
        assert(field(0, 8) == 0 && field(1, 8) == 0);

        /* A 19% push must stay centred with Gold's 20% dead zone. */
        kr_input_pad_axis(0, KR_PAD_LEFT_X, 6200);
        poll();
        assert(field(first, 28) == 0);
        kr_input_pad_axis(0, KR_PAD_LEFT_X, -32768);
        kr_input_pad_axis(0, KR_PAD_LEFT_TRIGGER, 32767);
        kr_input_pad_axis(1, KR_PAD_RIGHT_TRIGGER, 32767);
        poll();
        assert(field(first, 28) == 0xFF80);
        assert((field(first, 24) >> 16) == 255);
        assert((field(second, 24) & 0xFFFF) == 255);
        assert((field(first, 8) & 0x20000) && (field(second, 8) & 0x10000));
    }
    return 0;
}
