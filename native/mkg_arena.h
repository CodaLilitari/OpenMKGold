/* Kombat Zones for Gold US V1.006. See docs/arenas.md for the disc hash
 * and call sites. SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_ARENA_H
#define MKG_ARENA_H

#include "mkg_skull.h"

#define ZONE_PRACTICE 0x8c3364b8u
#define ZONE_NAMES    0x8c3364bcu
#define ZONE_REQUEST  0x8c3161f4u
#define ZONE_CURRENT  0x8c316264u
#define ZONE_FLAGS    0x8c316268u
#define ZONE_RED      0x8c31bba8u
#define ZONE_ARGUMENT 0x8c2f3130u
/* Scratch after the winner labels. The VMU must only ever see 0..12. */
#define ZONE_TEXT     0x8c00ee80u
#define ZONE_EXTRA    0x8c00eea0u
#define ZONE_ACTIVE   0x8c00eea1u /* chosen zone + 1 during this match */

enum { WIND = 4, LADDER = 13, RED_RAIN, NO_RAIN, SKULL, DROWNED_LINE, CINDER_ROW, ZONE_COUNT };
enum { WIND_DRY = 0x200, WIND_RED = 0x1000 };
static const char *const zone_names[ZONE_COUNT] = {
    "Goro's Lair", "The Well", "Elder Gods", "The Tomb", "Wind World",
    "Reptile's Lair", "Shaolin Temple", "Living Forest", "The Prison",
    "Ice Pit", "The Church", "Netherrealm", "Soul Chamber", "The Ladder",
    "Wind World - Red Rain", "Wind World - No Rain", "The Skull",
    "Drowned Line", "Cinder Row"
};

/* 0 = no panel, 1 = normal rotation, other choices start at 2. */
static const uint8_t versus_zones[] = {
    WIND, RED_RAIN, NO_RAIN, 5, 6, 7, 8, 9, 10, 11, 12, 0, 1, 2, 3, CINDER_ROW, DROWNED_LINE, SKULL, LADDER
};
_Static_assert(sizeof versus_zones == ZONE_COUNT, "missing arena");

#include "mkg_crossing.h"

static unsigned arena_stage(unsigned zone) {
    if (zone == SKULL || crossing_zone(zone)) return LADDER;
    return zone == RED_RAIN || zone == NO_RAIN ? WIND : zone;
}

static unsigned arena_vs_choice(void) {
    if (rs.zone < 2 || rs.zone > ZONE_COUNT + 1) return ZONE_COUNT;
    unsigned zone = versus_zones[rs.zone - 2];
    return zone == SKULL && !skull_available() ? ZONE_COUNT : zone;
}

static void arena_roster(kr_ctx *c) {
    if (!rs.zone && kr_read32(c, 0x8c33619cu) && kr_read32(c, 0x8c3361a0u))
        rs.zone = 1;
}

static int arena_step(kr_ctx *c, unsigned player, int dir) {
    /* PDS_PERIPHERAL.on after native pad polling. Read only the acting
     * player's Start button, including when replaying predicted frames. */
    if (!rs.zone || dir < 2 || !(kr_read32(c, 0x8c5f2a5cu + 312u * player) & 8u))
        return 0;
    do {
        rs.zone = 1 + (rs.zone - 1 + (dir == 2 ? ZONE_COUNT : 1)) % (ZONE_COUNT + 1);
    } while (rs.zone != 1 && arena_vs_choice() == ZONE_COUNT);
    return 1;
}

extern void f_8c08bec0(kr_ctx *);
extern void f_8c099320(kr_ctx *);
extern void f_8c099600(kr_ctx *);
extern void f_8c15a120(kr_ctx *);
extern void f_8c15a140(kr_ctx *);
extern void f_8c15a1e0(kr_ctx *);

/* The nonzero phase of the post-VS task applies a one-based arena
 * request before streaming. An actual arena Kode takes precedence. */
void mkg_arena_match(kr_ctx *c) {
    if (!kr_overlay_classic_mode() && !c->resume && rs.zone) {
        uint32_t task = 0x8c000000u | ((kr_read32(c, 0x8c2f3120u) & 0xffffffu) << 2);
        if (kr_read32(c, task + 132)) {
            unsigned zone = arena_vs_choice();
            if (zone < ZONE_COUNT && !kr_read32(c, ZONE_REQUEST)) {
                kr_write32(c, ZONE_REQUEST, arena_stage(zone) + 1);
                arena_select(c, zone);
            }
            rs.zone = 0;
        }
    }
    f_8c08bec0(c);
}

/* Practice resets Kombat flags after preloading. Apply the two weather
 * bits at Wind World's actual entry, before it starts either rain task. */
void mkg_arena_wind(kr_ctx *c) {
    unsigned zone = kr_read8(c, ZONE_ACTIVE) - 1u;
    if (!kr_overlay_classic_mode() && !c->resume && (zone == RED_RAIN || zone == NO_RAIN)) {
        unsigned flags = kr_read32(c, ZONE_FLAGS) & ~(WIND_DRY | WIND_RED);
        kr_write32(c, ZONE_FLAGS, flags | (zone == RED_RAIN ? WIND_RED : WIND_DRY));
        kr_write32(c, ZONE_RED, zone == RED_RAIN);
    }
    f_8c099600(c);
}

static unsigned arena_alias(unsigned zone) {
    return arena_stage(zone) == LADDER ? 12 : arena_stage(zone);
}

static unsigned arena_practice_choice(kr_ctx *c) {
    unsigned zone = kr_read8(c, ZONE_EXTRA);
    unsigned saved = kr_read32(c, ZONE_PRACTICE);
    return zone >= LADDER && zone < ZONE_COUNT && (zone != SKULL || skull_available()) &&
           arena_alias(zone) == saved ? zone :
           saved <= 12 ? saved : 0;
}

static void arena_practice_step(kr_ctx *c, int delta) {
    static const uint8_t order[] = {
        0, 1, 2, 3, WIND, RED_RAIN, NO_RAIN, 5, 6, 7, 8, 9, 10, 11, 12, CINDER_ROW, DROWNED_LINE, LADDER, SKULL
    };
    unsigned zone = arena_practice_choice(c);
    unsigned i = 0;
    while (i < sizeof order && order[i] != zone) ++i;
    do {
        i = (i + ZONE_COUNT + delta) % ZONE_COUNT;
        zone = order[i];
    } while (zone == SKULL && !skull_available());
    kr_write32(c, ZONE_PRACTICE, arena_alias(zone));
    kr_write8(c, ZONE_EXTRA, zone >= LADDER ? zone : 0);
}

void mkg_arena_prev(kr_ctx *c) {
    if (kr_overlay_classic_mode()) f_8c15a120(c);
    else arena_practice_step(c, -1);
}

void mkg_arena_next(kr_ctx *c) {
    if (kr_overlay_classic_mode()) f_8c15a140(c);
    else arena_practice_step(c, 1);
}

void mkg_arena_practice(kr_ctx *c) {
    unsigned zone = arena_practice_choice(c);
    if (kr_overlay_classic_mode() || zone < LADDER) {
        f_8c15a1e0(c);
        return;
    }
    const char *name = zone == RED_RAIN ? "Red Rain" :
                       zone == NO_RAIN ? "Wind Dry" : zone_names[zone];
    for (unsigned i = 0; ; ++i) {
        kr_write8(c, ZONE_TEXT + i, name[i]);
        if (!name[i]) break;
    }
    uint32_t ptr = ZONE_NAMES + 4 * arena_alias(zone);
    uint32_t old = kr_read32(c, ptr);
    kr_write32(c, ptr, ZONE_TEXT);
    f_8c15a1e0(c);
    kr_write32(c, ptr, old);
}

void mkg_arena_preload(kr_ctx *c) {
    if (!kr_overlay_classic_mode() && !c->resume && c->pr == 0x8c15a9deu) {
        unsigned zone = arena_practice_choice(c);
        rs.zone = 0;
        arena_select(c, zone);
        if (arena_stage(zone) == LADDER) {
            kr_write32(c, ZONE_CURRENT, LADDER);
            kr_write32(c, ZONE_ARGUMENT, LADDER);
        }
    }
    /* 8C08CEAA forces the Lair when a Goro slot is present. Keep the
     * explicit selection for a human match, leave arcade Goro alone. */
    if (!kr_overlay_classic_mode() && !c->resume && c->pr == 0x8c08cebau) {
        unsigned zone = kr_read8(c, ZONE_ACTIVE) - 1u;
        if (zone < ZONE_COUNT) {
            kr_write32(c, ZONE_CURRENT, arena_stage(zone));
            kr_write32(c, ZONE_ARGUMENT, arena_stage(zone));
        }
    }
    f_8c099320(c);
}
#endif
