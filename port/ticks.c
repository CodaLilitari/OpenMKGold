/* Game startup, a frame tick and the last small arcade utilities.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* An address and the unsigned byte stored above it. */
PORT(8c1667c0, 24) {
    (void)c;
    spend(ROUTINE);
    R1 = R0 >> 24;
    AR1 = R0 & 0xFFFFFF;
}

PORT(8c166ac0, 4000000) {
    spend(ROUTINE);
    port_call(c, 0x8C0619C0u);
    port_call(c, 0x8C0657E0u);
    port_call(c, 0x8C088A60u);
    port_call(c, 0x8C0EC4E0u);
    port_go_on(c, 0x8C0EC560u);
}

PORT(8c166b00, 4000000) {
    spend(ROUTINE);
    REGISTER(0x8C337B60u)++;
    port_call(c, 0x8C16BBA0u);
    c->r[4] = 0;
    port_go_on(c, 0x8C088AE0u);
}

PORT(8c166b40, 24) { (void)c; spend(ROUTINE); }    /* empty on the disc */
PORT(8c166b60, 24) { (void)c; game_error(); }

/* Remainders use the game's zero result for a zero divisor. Widen the
 * signed pair so that INT_MIN by -1 also has a well-defined result. */
PORT(8c165b00, 48) {
    (void)c;
    spend(ROUTINE);
    if (R1) {
        spend(ROUTINE);
        R0 = (uint32_t)((int64_t)(int32_t)R0 % (int32_t)R1);
    } else R0 = 0;
}
PORT(8c165b60, 48) {
    (void)c;
    spend(ROUTINE);
    if (R1) {
        spend(ROUTINE);
        R0 %= R1;
    } else R0 = 0;
}
