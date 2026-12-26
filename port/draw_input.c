/* The button map next to the renderer in the US build. The two copies
 * target the cabinet controls and the individual players' menu controls.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

struct binding {
    uint32_t mask, player;
    uint32_t buttons, group;
    uint32_t menu_buttons, menu_group;
};

PORT(8c16bba0, 10000) {
    spend(ROUTINE);
    port_call(c, 0x8C061AC0u);
    const uint32_t *menu = port_view(0x8C33A480u), *game = port_view(0x8C33A490u);
    for (int i = 0; i < 4; ++i) {
        REGISTER(game[i]) = 0;
        REGISTER(menu[i]) = 0;
    }
    const uint32_t *absent = port_view(0x8C336200u);
    const struct binding *keys = port_view(0x8C33A4A0u);
    for (unsigned n = 0; keys[n].mask != UINT32_MAX; n++) {
        if (n) spend(87);
        const struct binding *key = keys + n;
        /* Player two is read only while player one's controller is present. */
        if (key->player > 1 || absent[0] || absent[key->player]) continue;
        c->r[4] = key->player;
        port_call(c, 0x8C061B60u);
        if (c->r[0] & key->mask) {
            REGISTER(game[key->group]) |= key->buttons;
            REGISTER(menu[key->menu_group]) |= key->menu_buttons;
        }
    }
    /* Both word sets are active low when the rest of Gold sees them. */
    for (int i = 0; i < 4; ++i) {
        REGISTER(0x8C337900u + 4 * i) ^= UINT32_MAX;
        REGISTER(0x8C2F3078u + 4 * i) ^= UINT32_MAX;
    }
}
