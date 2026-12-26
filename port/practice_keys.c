/* Practice's on-screen history. A four-place queue for each player feeds
 * the four icons, each drawn as a particle of the strip's only part.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

static void append(uint32_t queue, uint32_t event) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 3; i++) {
        if (i) spend(6);
        REGISTER(queue + i * 4) = REGISTER(queue + i * 4 + 4);
    }
    REGISTER(queue + 12) = event;
}
PORT(8c164a60, 36) { append(c->r[4], c->r[5]); }
static void unpack(uint32_t packed) {
    spend(ROUTINE);
    R0 = packed & 0xFFFF;
    R1 = packed >> 16;
}
PORT(8c164aa0, 24) { unpack(c->r[4]); }

static uint32_t history(unsigned side) { return 0x8C337B04u + 16 * side; }
static void remember(unsigned side) {
    spend(ROUTINE);
    uint32_t queue = history(side);
    uint32_t buttons = REGISTER(0x8C2F30A8u) >> (8 * side);
    uint32_t other = REGISTER(0x8C2F30ACu) >> (4 * side);
    if (buttons & 16) append(queue, 11 << 16);
    if (buttons & 64) append(queue, 12 << 16);
    for (unsigned i = 0; i < 3; ++i) {
        if (other & (1u << i)) append(queue, (13 + i) << 16);
    }
    if (buttons & 32) append(queue, 16 << 16);
    if (buttons & 15) append(queue, (buttons & 15) << 16);
}
PORT(8c164ae0, 276) { (void)c; remember(0); }
PORT(8c164bc0, 276) { (void)c; remember(1); }
PORT(8c164cc0, 365000) {
    (void)c;
    spend(ROUTINE);
    for (unsigned i = 0; i < 20; ++i) {
        if (i) spend(19);
        AR0 = SELF->local[i];
        object_free(AR0);
        SELF->local[i] = 0;
    }
}

static void strip(void) {
    spend(ROUTINE);
    ref bar = object_create();
    if (!bar) return;
    OBJECT(bar)->flags |= 0x20000;
    show_flat(list_7178, bar, 0xA2);
    if (LEAVE) return;
    ref part = part_create();
    PART(part)->mesh = 0;
    OBJECT(bar)->parts = part;
    PART(part)->siblings.next = bar;
    R0 = 4;
    part_add_particles(part, R0);
    ref first = AR0;
    F1 = -0.1f;
    while (AR0) {
        struct particle *icon = EDIT(struct particle, AR0);
        AR1 = 0x15C59B;
        icon->position = (struct vector){F1, 0.0f, (float)AR1};
        F1 += 0.06f;
        AR0 = icon->next;
        if (AR0) spend(31);
    }
    AR0 = bar;
    AR1 = first;
}
PORT(8c164d40, 37000) { (void)c; strip(); }

PORT(8c164e60, 38000) {
    spend(ROUTINE);
    unsigned side = AR4 != fighter_1_process;
    uint32_t queue = history(side);
    if (!step_now()) {
        for (unsigned i = 0; i < 4; ++i) {
            if (i) spend(10);
            REGISTER(queue + 4 * i) = 0;
        }
        strip();
        SELF->local[0] = AR1;
        OBJECT(AR0)->position.x = side ? 120.0f : -120.0f;
        OBJECT(AR0)->position.y = 110.0f;
    }
    remember(side);
    AR0 = SELF->local[0];
    for (unsigned i = 0; i < 4; ++i) {
        if (i) spend(37);
        unpack(REGISTER(queue + 4 * i));
        AR1 = REF(REGISTER(0x8C337684u + 4 * R1));
        *EDIT(ref, AR0 + 3) = AR1;
        AR0 = *VIEW(ref, AR0);
    }
    process_sleep(1, 0x8C164E60u, 1);
    c->r[0] = 0x8C2F3074u;
}
