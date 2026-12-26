/* Marks left by a blow, flashes and the damage limit sign.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* A mark on the ground. The options setting is honoured even if the
 * caller has already chosen the position. */
PORT(8c093fc0, 50000) {
    spend(ROUTINE);
    if (!blood_is_on) return;
    struct pointers saved = pointers_push();
    if (object_from_script_at(c, REF(0x8C31B538u), 0x8C093FF2u)) {
        struct object *mark = OBJECT(AR6);
        mark->kind = 604;
        mark->position = (struct vector){F3, -0.01f, F4};
        AR0 = mark->parts;
        PART(AR0)->angles.x = F0 = 1.5f;
        show_in_world(c);
    }
    if (!LEAVE) pointers_pop(saved);
}

PORT(8c0940c0, 4000000) {
    spend(ROUTINE);
    AR0 = GLOBAL(ref, 0x8C309A64u);
    object_free(AR0);
    if (LEAVE) return;
    process_kill_all_of(42);
    while (object_find_kind(c, 86)) {
        object_free_kind(c, 86);
        spend(11);
    }
}

/* Three neighbouring entries are empty in this version. */
PORT(8c094b40, 24) { (void)c; spend(ROUTINE); }
PORT(8c094b60, 24) { (void)c; spend(ROUTINE); }
PORT(8c094b80, 24) { (void)c; spend(ROUTINE); }

PORT(8c094bc0, 24) {
    (void)c;
    spend(ROUTINE);
    struct object *he = OBJECT(AR6);
    he->angles.y = F0 = -(he->angles.y + quarter_turn) - quarter_turn;
}

PORT(8c094c00, 8000) {
    (void)c;
    spend(2 * ROUTINE);
    R2 = 619;
    AR2 = 0x8C094C40u;
    process_create(AR2);
}

PORT(8c094c40, 4000000) {
    spend(ROUTINE);
    motions_start_over();
    if (LEAVE) return;
    parts_find_places(c);
    if (LEAVE) return;
    R0 = 10;
    motion_with(R0);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        AR2 = AR1;
        ref body = AR6;
        if (object_from_script_at(c, REF(0x8C31B550u), 0x8C094CAEu)) {
            struct object *flash = OBJECT(AR6);
            flash->kind = R0 = 154;
            spend(ROUTINE);
            flash->position = MOTION(AR2)->place;
            object_sized();
            MOTION(AR1)->size = F0 = 1.3f;
            show_in_world(c);
        }
        if (LEAVE) return;
        AR6 = body;
        play_from_list(c, SOUNDS_2, 25);
        if (LEAVE) return;
    }
    AR4 = OBJECT(AR6)->light;
    OBJECT(AR4)->brightness = F0 = 0.99f;
    AR0 = OBJECT(AR4)->owner;
    EDIT(struct process, AR0)->number[2] = F0 = -1.0f;
    process_end();
}

/* A sound identified by a word in one of the game's tables. The sound
 * option and signed pointer are checked before that word is fetched. */
PORT(8c12fea0, 4000000) {
    spend(ROUTINE);
    if (GLOBAL(int32_t, 0x8C32C180u) < 0 || (int32_t)R0 < 0) return;
    AR0 = R0;
    R0 = *VIEW(uint32_t, AR0);
    c->r[4] = (uint32_t)(int16_t)R0;
    port_call_at(c, 0x8C060A60u, 0x8C12FECEu);
}

/* Maximum damage. Each entry in the sign's list gives its speed in
 * depth and the time to hold it. A duration of zero ends the display. */
PORT(8c094ba0, 8000) { (void)c; spend(ROUTINE); process_start(0x8C094DE0u, 618); }
PORT(8c094de0, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        R0 = REF(0x8C31B684u);
        port_call_at(c, 0x8C12FEA0u, 0x8C094E1Eu);
        if (LEAVE) return;
        AR1 = REF(0x8C57258Cu);
        port_call_at(c, 0x8C0689E0u, 0x8C094E36u);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        AR6 = AR0;
        struct object *sign = OBJECT(AR6);
        sign->kind = 654;
        sign->position.x = 0.0f;
        sign->position.y = F0 = -60.0f;
        show_flat(list_7178, AR0, 0xA2);
        if (LEAVE) return;
        sign->position.z = F0 = 10.0f;
        AR4 = REF(0x8C31B3D0u);
    }

    R0 = *VIEW(uint32_t, AR4);
    ++AR4;
    OBJECT(AR6)->velocity.z = F0;
    AR2 = *VIEW(uint32_t, AR4);
    ++AR4;
    set_flag(ZERO, !AR2);
    if (AR2) {
        process_sleep(AR2, 0x8C094DE0u, 1);
        return;
    }
    AR0 = AR6;
    set_flag(ZERO, !AR0);
    object_free(AR0);
    if (!LEAVE) process_end();
}

PORT(8c12fbe0, 24) {
    (void)c;
    spend(ROUTINE);
    set_flag(ZERO, !AR0);
    if (!AR0) return;
    const struct object *body = VIEW(struct object, AR0);
    AR1 = body->light;
    struct vector *position = &OBJECT(AR1)->position;
    position->x = body->position.x + 0.57f;
    position->y = body->position.y + 1.17f;
    position->z = F0 = body->position.z + -0.15f;
}

/* The attract game draws from the first nineteen, passing over Goro and
 * Noob Saibot. It will settle for a mirror match on its fifth attempt. */
static uint32_t pick(void) {
    random_below(19);
    if (R0 == GORO || R0 == NOOB_SAIBOT) ++R0;
    return R0;
}
PORT(8c0952e0, 640) {
    (void)c;
    spend(ROUTINE);
    character_1 = pick();
    for (int tries = 5; ; --tries) {
        uint32_t other = pick();
        if (other != character_1 || tries == 1) {
            character_2 = other;
            return;
        }
        spend(29);
    }
}
