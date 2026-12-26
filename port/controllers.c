/* Controller capability check, conversion to cabinet masks and two-player edges.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define pad_keys(p)    REGISTER(0x8C2E77E4u + 4u * (p))
#define pad_reset(p)   REGISTER(0x8C2E77C4u + 4u * (p))
#define pad_absent(p)  REGISTER(0x8C336200u + 4u * (p))
#define rumble_left(p) GLOBAL(int32_t, 0x8C595D58u + 4u * (p))

static uint32_t cabinet(uint32_t buttons) {
    /* Start, directions, A/B/X/Y and the two triggers. Gold also accepts
     * the C and Z buttons of an arcade stick instead of analog triggers. */
    uint32_t keys = buttons & 0x18;
    if (buttons & 0x0020) keys |= 0x0040;
    if (buttons & 0x0040) keys |= 0x0080;
    if (buttons & 0x0080) keys |= 0x0020;
    if (buttons & 0x0004) keys |= 0x4000;
    if (buttons & 0x0002) keys |= 0x2000;
    if (buttons & 0x0400) keys |= 0x8000;
    if (buttons & 0x0200) keys |= 0x1000;
    if (buttons & 0x20100) keys |= 0x0800;
    if (buttons & 0x10001) keys |= 0x0400;
    return keys;
}

PORT(8c05f9a0, 800) {
    spend(ROUTINE);
    const uint32_t *caps = port_view(0x8C17A45Cu);
    const uint32_t *slots = port_view(0x8C17A468u);
    for (unsigned i = 0; i < 4; ++i) {
        if (i) spend(224);
        pad_keys(i) = pad_reset(i) = 0;
        c->r[4] = slots[i];
        port_call(c, 0x8C044306u);                       /* pdGetPeripheral */
        const uint32_t *pad = port_view(c->r[0]);
        uint32_t reset = 0;
        if (REGISTER(pad[12]) & 1u) {
            spend(11);
            if ((pad[1] & caps[0]) == caps[0] || (pad[1] & caps[2]) == caps[2]) {
                pad_keys(i) = cabinet(pad[2]);
                reset = (pad_keys(i) & 0xF008u) == 0xF008u;
            } else pad_keys(i) = UINT32_MAX;
        } else pad_keys(i) = UINT32_MAX;
        pad_reset(i) = REGISTER(0x8C2E77D4u + 4u * i) = reset;
    }
    for (unsigned i = 0; i < 4; ++i) {
        if (i) spend(9);
        if (pad_reset(i)) { c->r[0] = 1; return; }
    }
    c->r[0] = 0;
}

PORT(8c05f980, 24) {
    spend(ROUTINE);
    c->r[0] = pad_keys(c->r[4]);
}

struct pad_history { uint32_t held, down, missing; };
#define pad_history_at(p) GLOBAL(struct pad_history, 0x8C2F22A8u + 12u * (p))

PORT(8c061ac0, 72) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 2; ++i) {
        c->r[4] = i;
        port_call(c, 0x8C05F980u);
        struct pad_history *pad = &pad_history_at(i);
        uint32_t held = c->r[0];
        pad_absent(i) = pad->missing = held == UINT32_MAX;
        if (pad->missing) {
            pad->held = pad->down = 0;
            if (!i) {
                pad_history_at(1).held = pad_history_at(1).down = 0;
                pad_absent(1) = 1;
            }
            break;
        }
        pad->down = held & ~pad->held;
        pad->held = held;
    }
}
PORT(8c061b60, 24) { spend(ROUTINE); c->r[0] = pad_history_at(c->r[4]).held; }
PORT(8c061b80, 24) { (void)c; spend(ROUTINE); }

PORT(8c0661a0, 24) {
    (void)c;
    spend(ROUTINE);
    rumble_left(0) = rumble_left(1) = 1;
}

PORT(8c0661c0, 4000000) {
    spend(ROUTINE);
    for (unsigned p = 0; p < 2; ++p) {
        if (rumble_left(p) >= 0 && --rumble_left(p) == 0) {
            c->r[4] = p;
            port_call(c, 0x8C05FC80u);
        }
    }
}

PORT(8c066160, 4000000) {
    spend(ROUTINE);
    c->r[4] &= 255u;
    rumble_left(c->r[4]) = (uint16_t)c->r[5] * 2;
    port_go_on(c, 0x8C05FBE0u);
}

PORT(8c065f60, 4000000) {
    spend(ROUTINE);
    unsigned side = c->r[4] != fighter_1_process;
    if (!GLOBAL(uint8_t, 0x8C3369A4u) || game_phase == 2) return;
    unsigned enabled = side ? second_human : first_human;
    if (REGISTER(0x8C3377A4u) && !REGISTER(0x8C336570u) &&
        GLOBAL(uint8_t, 0x8C3378CFu) == 2 - side) enabled = 0;
    if (!enabled && game_phase != 10) return;
    c->r[4] = side;
    c->r[5] &= 0xFFFF;
    c->r[6] &= 255;
    port_call(c, 0x8C066160u);
}

PORT(8c066020, 4000000) {
    spend(ROUTINE);
    static const uint8_t duration[] = {8, 9, 11, 15, 30};
    static const uint8_t strength[] = {128, 160, 192, 255, 255};
    if (!(F0 >= 6552.0f / 65536.0f)) return;
    if (AR1 != fighter_1_process && AR1 != fighter_2_process) return;
    unsigned band = F0 >= 1.0f ? 4 : ((unsigned)(F0 * 65536.0f) - 6552) >> 11;
    if (band > 4) band = 4;
    c->r[4] = AR1;
    c->r[5] = duration[band];
    c->r[6] = strength[band];
    port_call(c, 0x8C065F60u);
}
