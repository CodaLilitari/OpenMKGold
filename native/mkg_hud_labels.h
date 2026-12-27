/* Shared by the fight overlay and the offline HD texture recipe.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HUD_LABELS_H
#define MKG_HUD_LABELS_H

#include <stdint.h>

typedef struct {
    uint32_t original_sprite;
    uint16_t geo_offset;
    uint8_t x, y, width;
    uint8_t spans[5][4]; /* source x, source y, destination x offset, width */
} cyber_hud_label;

/* Two unused rectangles on the first 128x64 MK4FONTN page. */
static const cyber_hud_label cyber_hud_labels[] = {
    /* CY from Cyrax, B, ER and SUB-ZERO from Sub-Zero. */
    {0x8C57274Cu, 0x1B20, 0, 56, 120,
        {{47,32,0,18}, {20,0,18,9}, {42,0,27,18}, {0,0,49,71}}},
    /* S, O and E from Sub-Zero, M from Mileena, K from Sektor. */
    {0x8C57272Cu, 0x1C40, 80, 48, 48,
        {{0,0,0,9}, {66,16,9,11}, {60,0,20,10}, {89,0,30,9}, {42,0,39,9}}}
};

#endif
