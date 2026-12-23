/* The arcade CPU's software stack, for the part of the game that is still recompiled. C keeps such things in variables of
 * its own (pointers_push), so all of this goes when the last of its callers is C.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define AR(i) REGISTER(0x8C2F3104u + 4u * (uint32_t)(i))
#define R(i)  REGISTER(0x8C2F3130u + 4u * (uint32_t)(i))

PORT(8c1660c0, 24) { (void)c; spend(ROUTINE); for (int i = 0; i < 8; i++) stack_push(AR(i)); }
PORT(8c166160, 24) { (void)c; spend(ROUTINE); for (int i = 7; i >= 0; i--) AR(i) = stack_pop(); }
PORT(8c166200, 24) { (void)c; spend(ROUTINE); for (int i = 1; i < 8; i++) stack_push(R(i)); }
PORT(8c1662a0, 24) { (void)c; spend(ROUTINE); for (int i = 7; i > 0; i--) R(i) = stack_pop(); }
PORT(8c0657e0, 24) { (void)c; spend(ROUTINE); SP = 0x8C2F3150u >> 2; }    /* empty */

/* All of them, with the index registers and the flags. The eight numbers go twice: the arcade's CPU keeps them in two halves. */
static const uint16_t others[] = {0x3128, 0x30F8, 0x30E0, 0x30E4, 0x30E8, 0x30EC, 0x30F0, 0x30F4};
#define OTHER(i) REGISTER(0x8C2F0000u + others[i])
void registers_push(void) {
    spend(ROUTINE);
    for (int i = 0; i < 8; i++) stack_push(OTHER(i));
    for (int i = 0; i < 8; i++) stack_push(AR(i));
    for (int i = 0; i < 16; i++) stack_push(R(i & 7));
}
PORT(8c166340, 24) { (void)c; registers_push(); }
void registers_pop(void) {
    spend(ROUTINE);
    for (int i = 15; i >= 0; i--) R(i & 7) = stack_pop();
    for (int i = 7; i >= 0; i--) AR(i) = stack_pop();
    for (int i = 7; i >= 0; i--) OTHER(i) = stack_pop();
}
PORT(8c166580, 24) { (void)c; registers_pop(); }
