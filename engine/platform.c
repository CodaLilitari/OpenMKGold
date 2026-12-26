/* Host input and direct disc access for the native game.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game.h"
#include "kr/kr_disc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct controller {
    uint32_t held;
    int connected;
};
static struct controller pads[4];

uint32_t mkg_pad_held(unsigned player) {
    return player < 4 ? pads[player].held : 0;
}

void mkg_buttons(unsigned player, uint32_t buttons, int plugged) {
    if (player >= 4) return;
    pads[player].connected = plugged;
    pads[player].held = plugged ? buttons : 0;
}

/* The translated game's controller conversion still expects a pointer to each
 * device report. Keep one owned, stable report per player, including hotplug. */
void mkg_poll(kr_ctx *c) {
    (void)c;
    for (unsigned i = 0; i < 4; i++) {
        uint32_t slot = i * 6;
        uint32_t *report = port_edit(0x8C5F2A54u + 52 * slot, 52);
        report[1] = 0xF06FEu;
        report[2] = pads[i].held;
        report[12] = 0x8C5F2F34u + 4 * slot;
        REGISTER(report[12]) = pads[i].connected;
    }
}
GAME(8c044306, mkg_read_controller) {
    if (c->r[4] >= 24 || c->r[4] % 6) mkg_error("invalid pad slot", c->r[4]);
    c->r[0] = 0x8C5F2A54u + 52 * c->r[4];
}

GAME(8c05fbe0, mkg_rumble_start) {
    unsigned p = c->r[4];
    if (p < 4 && pads[p].connected) mkg_rumble(p, 1);
    c->r[0] = 0;
}
GAME(8c05fc80, mkg_rumble_stop) {
    unsigned p = c->r[4];
    if (p < 4) mkg_rumble(p, 0);
    c->r[0] = 0;
}

GAME(8c05df20, mkg_init_display) {
    REGISTER(0x8C58F500u) = REGISTER(0x8C21F034u) = 2;
    memset(port_edit(0x8C58F504u, 6144), 0, 6144);
    kr_ram_written(0x58F504u, 6144);
    c->r[0] = 0;
}
GAME(8c05e400, mkg_refresh_lcd) {
    /* No plug-in VMU display is present. */
    c->r[0] = 0;
}

/* Read only the bytes belonging to the file. There may be another resource
 * immediately following its allocation, even when the file ends mid-sector. */
int mkg_read_file(const char *name, void *out, uint32_t capacity, uint32_t *size) {
    uint32_t sector, bytes;
    if (!kr_disc_find(name, &sector, &bytes) || bytes > capacity) return 0;
    uint32_t count = bytes / 2048;
    if (count && kr_disc_read(sector, count, out) != count) return 0;
    if (bytes % 2048) {
        uint8_t tail[2048];
        if (kr_disc_read(sector + count, 1, tail) != 1) return 0;
        memcpy((uint8_t *)out + count * 2048, tail, bytes % 2048);
    }
    if (size) *size = bytes;
    return 1;
}
GAME(8c060f00, mkg_load_resource) {
    uint32_t name = c->r[4] & 0xFFFFFF, dest = c->r[5] & 0xFFFFFF, bytes;
    const char *path = port_view(name);
    if (!name || !dest || !memchr(path, 0, 0x1000000u - name))
        mkg_error("invalid resource descriptor", c->r[4]);
    if (!mkg_read_file(path, kr_ram + dest, 0x1000000u - dest, &bytes)) {
        fprintf(stderr, "Could not load %.255s from disc\n", path);
        mkg_error("resource destination", c->r[5]);
    }
    kr_ram_written(dest, bytes);
    c->r[0] = 1;
}

/* The C libraries use the kit's fast RAM accessors. The native player has no
 * register bus. Stop at an invalid address instead of emulating a device. */
#define ACCESS_LIMIT(bits, type) \
    type kr_read##bits##_slow(kr_ctx *c, uint32_t address) { \
        (void)c; \
        mkg_error("read outside game memory", address); \
    } \
    void kr_write##bits##_slow(kr_ctx *c, uint32_t address, type value) { \
        (void)c; (void)value; \
        mkg_error("write outside game memory", address); \
    }
ACCESS_LIMIT(8, uint8_t)
ACCESS_LIMIT(16, uint16_t)
ACCESS_LIMIT(32, uint32_t)
