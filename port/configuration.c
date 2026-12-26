/* The game's MKGOLD___SYS record. The memory-card library supplies the file, without translating the payload.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { RECORD = 0x8C318C78u, VMU_VERSION = 18, BINDINGS = 12 };

struct configuration {
    uint32_t reserved, version, size;
    uint8_t options[6], align1[2];
    uint32_t rules[8];
    uint8_t switches[5], align2[3];
    uint32_t extras[11];
    uint8_t statistics[960], best[240];
    uint32_t codes;
    int8_t setting;
    uint8_t align3[3];
    uint32_t controls[2][4][BINDINGS + 1];
    uint8_t characters[26], align4[2];
};
_Static_assert(offsetof(struct configuration, controls) == 0x520, "control columns start at byte 1312");
_Static_assert(sizeof(struct configuration) == 1756, "the save's size excludes the VMU wrapper");

/* Only the parts written by this build are touched. In particular the thirteenth
 * element of each on-disk column and all padding keep their previous contents. */
static void exchange(uint32_t disk, uint32_t live, uint32_t size, int load) {
    uint32_t from = load ? disk : live, to = load ? live : disk;
    memcpy(port_edit(to, size), port_view(from), size);
}

#define FIELD(field) (RECORD + offsetof(struct configuration, field))
static void copy_record(int load) {
    static const uint32_t options[] = {0x8C3369A4u, 0x8C3369A5u, 0x8C3369A6u, 0x8C336574u, 0x8C3369A7u, 0x8C3369A8u};
    static const uint32_t rules[] = {
        0x8C3369A0u, 0x8C336780u, 0x8C316204u, 0x8C3364F0u, 0x8C3364F4u, 0x8C3364B8u, 0x8C336558u, 0x8C336570u
    };
    for (unsigned i = 0; i < sizeof options / sizeof options[0]; i++)
        exchange(FIELD(options[i]), options[i], 1, load);
    for (unsigned i = 0; i < sizeof rules / sizeof rules[0]; i++)
        exchange(FIELD(rules[i]), rules[i], 4, load);
    /* The game saves the low byte and sign extends it back to a full word. */
    if (load) REGISTER(0x8C3369ACu) = (uint32_t)(int32_t)GLOBAL(int8_t, FIELD(setting));
    else exchange(FIELD(setting), 0x8C3369ACu, 1, 0);

    /* The first switch is captured but is never restored by the game. */
    if (!load) exchange(FIELD(switches[0]), 0x8C33620Eu, 1, 0);
    exchange(FIELD(switches[1]), 0x8C33620Fu, 1, load);
    exchange(FIELD(switches[2]), 0x8C336211u, 3, load);
    exchange(FIELD(extras[0]), 0x8C336214u, 4, load);
    exchange(FIELD(extras[1]), 0x8C33621Cu, 16, load);
    exchange(FIELD(extras[5]), 0x8C336B94u, 16, load);
    exchange(FIELD(extras[9]), 0x8C337218u, 8, load);

    /* A byte at a time for the three blocks in the original. */
    spend(3 * ROUTINE + 6 * ((960 - 1) + (240 - 1) + (26 - 1)));
    exchange(FIELD(statistics), 0x8C33A4A0u, 960, load);
    spend((BINDINGS - 1) * (load ? 40 : 51));
    for (unsigned pad = 0; pad < 2; pad++) {
        uint32_t first = pad ? 0x8C336DACu : 0x8C336CDCu;
        for (unsigned row = 0; row < BINDINGS; row++)
            for (unsigned col = 0; col < 4; col++)
                exchange(FIELD(controls[pad][col][row]), first + row * 16 + col * 4, 4, load);
    }
    exchange(FIELD(best), 0x8C322148u, 240, load);
    exchange(FIELD(codes), 0x8C316268u, 4, load);
    exchange(FIELD(characters), 0x8C3376CCu, 26, load);
}

PORT(8c090980, 8100) {
    (void)c;
    spend(ROUTINE);
    REGISTER(FIELD(version)) = VMU_VERSION;
    REGISTER(FIELD(size)) = sizeof(struct configuration);
    copy_record(0);
}

PORT(8c090c40, 4000000) {
    spend(ROUTINE);
    const struct configuration *saved = port_view(RECORD);
    if (saved->version != VMU_VERSION || saved->size != sizeof *saved) return;
    copy_record(1);
    c->r[4] = GLOBAL(uint8_t, 0x8C3369A8u);
    port_go_on(c, 0x8C060C80u);                    /* restore CD volume */
}
