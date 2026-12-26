/* Model selection and alternate meshes for a fighter.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* Each character has four entries. A costume maps to one of those
 * entries, which supplies model data and the two sets of meshes. */
struct outfit { uint32_t model, normal, frozen; };
#define outfits       0x8C32C6F8u
#define costume_map   0x8C32CE78u
#define meat_mesh     0x8C58B3A4u
#define look_one      GLOBAL(uint32_t, 0x8C315474u)
#define look_two      GLOBAL(uint32_t, 0x8C315478u)
#define partner_one   GLOBAL(uint32_t, 0x8C3162B8u)
#define partner_two   GLOBAL(uint32_t, 0x8C3162C0u)

static int32_t outfit_index(uint32_t who, uint32_t look) {
    return *(const int8_t *)port_view(costume_map + who * 4 + look);
}

static const struct outfit *outfit_of(uint32_t who, int32_t index) {
    return port_view(outfits + (who * 4 + (uint32_t)index) * sizeof(struct outfit));
}

/* A match of teams checks the partners against both opposing players.
 * Only P2's low bit changes. The high bit still selects the same style. */
static int same_character(void) {
    if (character_1 == character_2) return 1;
    if (GLOBAL(uint32_t, 0x8C21F044u) != 1) return 0;
    return partner_one == partner_two || character_1 == partner_two || partner_one == character_2;
}

/* Seats 0 and 1 are the front pair, 2 and 3 their partners. Both members
 * of a team use that side's costume choice. The map is indexed by the
 * seat's fighter, even when another body is being loaded into the seat. */
static int32_t outfit_for_place(uint32_t seat) {
    switch (seat) {
    case 0: return outfit_index(character_1, look_one);
    case 1: return outfit_index(character_2, look_two);
    case 2: return outfit_index(partner_one, look_one);
    case 3: return outfit_index(partner_two, look_two);
    default: return 0;
    }
}

static void read_outfit(kr_ctx *c, int reload) {
    int32_t index = outfit_for_place(R1);
    if (reload) stack_push(R1);
    stack_push(AR0);
    port_call(c, 0x8C1328A0u);
    if (LEAVE) return;
    GLOBAL(uint32_t, 0x8C2F219Cu) = R1;
    c->r[4] = HALVED(outfit_of(R0, index)->model);
    port_call_at(c, 0x8C0617E0u, reload ? 0x8C132BDAu : 0x8C132A88u);
    AR0 = stack_pop();
    if (reload) R1 = stack_pop();
}

PORT(8c1328e0, 4000000) {
    spend(ROUTINE);
    if (!GLOBAL(uint8_t, 0x8C33620Cu)) return;
    if (AR4) *EDIT(uint32_t, AR4) = 1;
    for (unsigned i = 0; i < 4; ++i) GLOBAL(uint32_t, 0x8C3162C4u + i * 4) = i & 1u;
    if (same_character() && look_one < 4 && look_two < 4 && ((look_one ^ look_two) & 1u) == 0)
        look_two ^= 1u;
    read_outfit(c, 0);
}
PORT(8c132b20, 4000000) { spend(ROUTINE); read_outfit(c, 1); }

/* Create a body with the selected meshes. In a mirror match both
 * players' lights take the brightness for that character. */
PORT(8c133a80, 91000) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1;
    uint32_t who = R0, look = R2;
    port_call(c, 0x8C1328A0u);
    if (LEAVE) return;
    uint32_t build = AR0;
    R0 = *VIEW(uint32_t, REF(0x8C3162D4u) + R1);
    const uint32_t mesh = R0 ? meat_mesh : outfit_of(who, outfit_index(who, look))->normal;
    AR1 = HALVED(mesh);
    port_call(c, 0x8C133040u);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        R0 = who;
        float brightness = *(const float *)port_view(build + 28);
        if (who == character_1) OBJECT(light_1)->brightness = brightness;
        if (who == character_2) OBJECT(light_2)->brightness = brightness;
    }
    AR1 = ar1;
    AR0 = ar0;
}

/* Freezing pauses the motion scripts. Thawing restores Meat's mesh
 * when the player wears that body. */
static void change_mesh(kr_ctx *c, int freeze) {
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1;
    struct object *body = OBJECT(AR6);
    if (freeze) body->flags |= HELD;
    else body->flags &= ~(uint32_t)HELD;
    int first = AR6 == fighter_1;
    R0 = first ? character_1 : character_2;
    R2 = first ? look_one : look_two;
    const struct outfit *outfit = outfit_of(R0, outfit_index(R0, R2));
    AR1 = HALVED(freeze ? outfit->frozen : outfit->normal);
    if (!freeze) {
        is_meat();
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) AR1 = REF(meat_mesh);
    }
    port_call(c, 0x8C068300u);
    if (!LEAVE) {
        AR0 = ar0;
        AR1 = ar1;
    }
}
PORT(8c133c80, 121000) { change_mesh(c, 1); }
PORT(8c133da0, 121000) { change_mesh(c, 0); }

PORT(8c134000, 100100) {
    (void)c;
    spend(ROUTINE);
    if (R2 == 1 || R2 == 3) AR1 = REF(0x8C33B800u);
    else if (R2 == 2) AR1 = REF(0x8C33B830u);
    else AR1 = REF(0x8C33B7D0u);
    object_set_scripts();
}

/* Versus portraits share a model, a mesh for the second part, and
 * horizontal and vertical offsets. R1 requests a mirror, F2 sets the side. */
PORT(8c13adc0, 180000) {
    spend(ROUTINE);
    R0 <<= 2;
    AR2 = REF(0x8C32E194u) + R0;
    AR1 = HALVED(*VIEW(uint32_t, AR2));
    ++AR2;
    port_call_at(c, 0x8C0685E0u, 0x8C13AE08u);
    if (LEAVE || FLAGS & ZERO) return;
    show_flat(list_7178, AR0, 0xA2);
    if (LEAVE) return;
    AR6 = AR0;
    R0 = R1;
    if (R0) {
        spend(ROUTINE);
        R0 = OBJECT(AR6)->flags |= MIRRORED;
    }

    AR3 = OBJECT(AR0)->parts;
    AR1 = HALVED(*VIEW(uint32_t, AR2));
    ++AR2;
    if (!part_from_mesh(AR1) || LEAVE) return;
    struct part *in_front = PART(AR0);
    in_front->number = 2;
    in_front->position = (struct vector){-9.0f, 13.0f, 0.1f};
    F0 = 0.1f;
    AR1 = AR3;
    list_prepend(AR1, AR0);
    if (LEAVE) return;
    struct object *portrait = OBJECT(AR6);
    portrait->position.x = F2 * *VIEW(float, AR2);
    portrait->position.y = F0 = *VIEW(float, AR2 + 1);
    AR2 += 2;
    AR0 = AR6;
    if (!object_number_parts(AR0) || !object_add_motions(AR0)) return;
    R0 = 2;
    motion_with(R0);
    if (LEAVE) return;
    MOTION(AR1)->shade = 128;
    MOTION(AR1)->draw = R0 = 0x8C167BA0u;
    AR1 = AR6;
}
