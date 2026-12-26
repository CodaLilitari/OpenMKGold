/* Bringing up the display, preparing the frame, and sending it to the host.
 * The native host already owns the disc, driver and frame synchronization.
 * Calls to the original device services are for the comparison build only.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"
#include "draw_texture.h"

#ifdef MKG_STANDALONE
_Noreturn void mkg_error(const char *why, uint32_t address);
#else
static void display(kr_ctx *c, uint32_t flags) {
    c->r[6] = 1;
    c->r[7] = 0;
    port_call(c, 0x8C02B1DCu);
    c->r[4] = flags;
    port_call(c, 0x8C02BFA6u);
}
#endif

PORT(8c05d6a0, 4000000) {
    spend(ROUTINE);
#ifdef MKG_STANDALONE
    c->r[0] = 0;
#else
    display(c, c->r[6]);
#endif
}

PORT(8c05d800, 4000000) {
    spend(ROUTINE);
#ifdef MKG_STANDALONE
    c->r[0] = 0;
#else
    port_call(c, 0x8C04220Eu);
    port_call(c, 0x8C16E93Au);
    port_call(c, 0x8C044330u);
    port_call(c, 0x8C04682Eu);
    port_call(c, 0x8C04614Eu);
    c->sr |= KR_SR_IMASK;
#endif
}

#ifndef MKG_STANDALONE
static void stop_drivers(kr_ctx *c) {
    port_call(c, 0x8C05D800u);
    port_call(c, 0x8C044A54u);
}
#endif

PORT(8c05d6e0, 100000000) {
    spend(ROUTINE);
#ifdef MKG_STANDALONE
    c->r[0] = 0;
#else
    uint32_t mode = c->r[4], field = c->r[5], flags = c->r[6];
    c->sr |= KR_SR_IMASK;
    port_call(c, 0x8C046114u);
    c->r[4] = mode & 3u;
    port_call(c, 0x8C02B14Cu);
    c->r[4] = mode;
    c->r[5] = field;
    display(c, flags);
    port_call(c, 0x8C04613Eu);
    c->r[4] = 0;
    c->r[5] = 0x8C1806C4u;
    c->r[6] = 0x8C18C6E4u;
    port_call(c, 0x8C043DE0u);
    port_call(c, 0x8C16E910u);
    c->sr &= ~KR_SR_IMASK;
    for (int attempt = 0; attempt < 8; ++attempt) {
        if (attempt) spend(29);
        c->r[4] = 8;
        c->r[5] = 0x8C198720u;
        c->r[6] = 1024;
        c->r[7] = 0x8C199AA0u;
        port_call(c, 0x8C042AAAu);
        int32_t status = (int32_t)c->r[0];
        if (!status) return;
        if (status == -23 || status == -33) stop_drivers(c);
    }
    stop_drivers(c);
#endif
}

#ifndef MKG_STANDALONE
static void detect_display(kr_ctx *c) {
    port_call(c, 0x8C16E8ECu);
    uint32_t type = c->r[0];
    c->r[4] = 1;
    if (type) {
        if (type != 2 && type != 3) return;
        port_call(c, 0x8C16E860u);
        if (c->r[0] > 3) return;
        c->r[4] = c->r[0] & 1 ? 58 : 56;
    }
    c->r[5] = 0;
    c->r[6] = 1;
    port_call(c, 0x8C05D6E0u);
    c->sr &= ~KR_SR_IMASK; /* Driver initialization enables interrupts. */
}
#endif

PORT(8c05f6c0, 100000000) {
    spend(ROUTINE);
#ifndef MKG_STANDALONE
    detect_display(c);
    c->r[4] = 0x8C223DB0u;
    port_call(c, 0x8C02F0A0u);
#endif
    REGISTER(0x8C223E0Cu) = 0;
#ifndef MKG_STANDALONE
    c->r[15] -= 36;
    REGISTER(c->r[15]) = 0;
    port_call(c, 0x8C02BB76u);
#endif
    REGISTER(0x8C223DA8u) = 0x8C223DBCu;
    REGISTER(0x8C223DACu) = 0x8C223DE4u;
#ifndef MKG_STANDALONE
    c->r[4] = 1;
    c->r[5] = 32;
    port_call(c, 0x8C030E00u);
    c->r[15] += 36;
#endif
    REGISTER(0x8C22BF1Cu) = 0x8C22BF8Cu;
    uint32_t aligned = (REGISTER(0x8C22BF1Cu) + 31u) & 0x0fffffe0u;
    REGISTER(0x8C22BF20u) = REGISTER(0x8C2202ACu) = 0xA0000000u | aligned;
    c->r[4] = 0x8C220288u;
    port_call_at(c, 0x8C030EE0u, 0x8C05F7A6u);
    port_call_at(c, 0x8C05EE00u, 0x8C05F7ACu);
    c->r[4] = SOLID_MATERIAL;
    port_call_at(c, 0x8C02F400u, 0x8C05F7B4u);
    port_call(c, 0x8C05F460u);
    port_call(c, 0x8C05F5A0u);
    c->r[0] = 0;
}

PORT(8c05f840, 2600) {
    spend(ROUTINE);
    REGISTER(0x8C220200u) = 123;
    REGISTER(0x8C220208u) = 255;
    port_call_at(c, 0x8C05F500u, 0x8C05F856u);
    c->r[0] = 0;
}

PORT(8c05f880, 4000000) {
    spend(ROUTINE);
#ifndef MKG_STANDALONE
    port_call_at(c, 0x8C02CB60u, 0x8C05F88Au);
#endif
    port_call_at(c, 0x8C02C620u, 0x8C05F890u);
#ifndef MKG_STANDALONE
    port_call_at(c, 0x8C0441D6u, 0x8C05F896u);
#endif
    c->r[0] = 0;
}

PORT(8c05f8c0, 4000000) {
    spend(ROUTINE);
    c->r[4] = 0x8C223D88u;
    port_call_at(c, 0x8C030D92u, 0x8C05F8CEu);
#ifndef MKG_STANDALONE
    c->r[4] = 0x8C223DBCu;
    port_call(c, 0x8C02E2A8u);
    c->r[4] = 0x8C223DE4u;
    port_call(c, 0x8C02E2A8u);
    port_call(c, 0x8C05D800u);
    port_call(c, 0x8C04220Eu);
    port_call(c, 0x8C04682Eu);
    port_call(c, 0x8C044A54u);
#endif
    c->r[0] = 0;
}

PORT(8c05f940, 4000000) {
    spend(ROUTINE);
#ifdef MKG_STANDALONE
    mkg_error("texture setup failed at source line", c->r[5]);
#else
    for (;;) {
        port_call_at(c, 0x8C05F840u, 0x8C05F952u);
        port_call_at(c, 0x8C05F880u, 0x8C05F956u);
        spend(6);
    }
#endif
}
