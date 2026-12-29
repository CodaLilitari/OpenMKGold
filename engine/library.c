/* The few ordinary C library services reached by Gold's native routines.
 * All strings here are game strings, at byte addresses in the working image.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game.h"
#include "rotation.h"

#include <stdio.h>
#include <string.h>

static size_t available(uint32_t address) {
    return 0x1000000u - (address & 0xFFFFFFu);
}

static size_t length(uint32_t address) {
    const char *start = port_view(address);
    const char *end = memchr(start, 0, available(address));
    if (!end) mkg_error("unterminated string", address);
    return (size_t)(end - start);
}

static void put(uint32_t address, const void *src, size_t bytes) {
    if (bytes > available(address)) mkg_error("string too long", address);
    memmove(kr_ram + (address & 0xFFFFFFu), src, bytes);
    kr_ram_written(address, bytes);
}

GAME(8c175670, mkg_clear) {
    uint32_t addr = c->r[4], size = c->r[6];
    if (size > available(addr)) mkg_error("invalid clear", addr);
    memset(kr_ram + (addr & 0xFFFFFFu), (int)c->r[5], size);
    kr_ram_written(addr, size);
    c->r[0] = addr;
}

GAME(8c175418, mkg_cosine) { kr_setf(c, 0, mkg_angle_sine(kr_f(c, 4), 1)); }
GAME(8c1757bc, mkg_sine) { kr_setf(c, 0, mkg_angle_sine(kr_f(c, 4), 0)); }

GAME(8c175848, mkg_append) {
    uint32_t addr = c->r[4], src = c->r[5];
    put(addr + (uint32_t)length(addr), port_view(src), length(src) + 1);
    c->r[0] = addr;
}

/* All callers supply one decimal argument. Never pass a format string from
 * a data file through to printf. */
GAME(8c17580c, mkg_print_number) {
    uint32_t stack = c->r[15], format = REGISTER(stack);
    int value = GLOBAL(int32_t, stack + 4);
    const char *text = port_view(format);
    size_t count = length(format);
    char out[64];
    if (count >= sizeof out) mkg_error("oversize number label", format);
    const char *conversion = strchr(text, '%');
    if (!conversion || (strcmp(conversion, "%d") && strcmp(conversion, "%02d")))
        mkg_error("unsupported number label", format);
    size_t start = (size_t)(conversion - text);
    memcpy(out, text, start);
    int n = snprintf(out + start, sizeof out - start, conversion[1] == '0' ? "%02d" : "%d", value);
    if (n < 0 || (size_t)n >= sizeof out - start) mkg_error("number label overflow", format);
    put(c->r[4], out, start + n + 1);
    c->r[0] = (uint32_t)(start + n);
}
