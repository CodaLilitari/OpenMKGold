/* The second fatalities of Reiko and Reptile. What they share with the others is in second_fatalities.c and scenes.c, and
 * seconds1.c says how a scene is made.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3, CHEST = 4 };            /* parts */
#define NO_MESH 0x000CA01E

/* ---- Reiko: a kick, and head, arms and legs fly apart ------------------------------------------------------------------ */

PORT(8c0d5020, 60000) {                            /* the camera */
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(0.9f, -1.05f);
        camera_along(c, 0x000C859B, 0.025f, 0x8C0D5020u, 1);
        return;
    case 1: camera_along(c, 0x000C85AE, 0.008f, 0x8C0D5020u, 2); return;
    default: ends();
    }
}
PORT(8c0d3920, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0D3BE0u);
        process_start_as_this(0x8C0D5020u);
        F6 = 1.3f;
        AR6 = AR5;
        comes_near();
        process_sleep(16, 0x8C0D3920u, 1);
        return;
    case 1:
        hangings_rise(c);
        if (LEAVE) return;
        AR4 = 0x0014D1E9;
        process_call(c, changes_to, 0x8C0D3920u, 2);
        return;
    case 2:
        hangings_back(c);
        if (!LEAVE) process_sleep(20, 0x8C0D3920u, 3);
        return;
    default:
        R5 = 32;
        do_script(c, 0x8C3213CCu);
    }
}
PORT(8c0d3ae0, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C3213F0u);
        return;
    }
    AR4 = 0x0014D21F;
    F6 = 0.05f;
    process_call(c, changes_on_ground_by, 0x8C0D3AE0u, 1);
}

/* The one he kicks. */
PORT(8c0d3be0, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        director_begins();
        process_sleep(63, 0x8C0D3BE0u, 1);
    } else if (step < 3) {
        ready_from_1(c, 0x8C0D3BE0u, step, 0x0014D1F2);
    } else {
        stands_like(AR4, AR5);
        AR6 = AR4;
        do_script(c, 0x8C321400u);
    }
}
PORT(8c0d3da0, 200000) {
    static const uint32_t pieces[] = {0x8C0D4160u, 0x8C0D42C0u, 0x8C0D4460u, 0x8C0D45C0u, 0x8C0D4800u, 0x8C10A720u};
    spend(ROUTINE);
    for (unsigned i = 0; i < 6; i++) process_start_as_this(pieces[i]);
    R0 = 24;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 58;
    scene_sound(c);
    if (LEAVE) return;
    R0 = 6;
    first_speaks(c);
    if (LEAVE) return;
    controller_shakes(c, 4);
    if (LEAVE) return;
    shake(R4 = 7);
    process_start_as_this(0x8C0D4000u);
    part_withdraws_with(3);
    do_script(c, 0x8C321410u);
}
PORT(8c0d3ea0, 100000) {
    spend(ROUTINE);
    R0 = 64;
    scene_sound(c);
    if (LEAVE) return;
    shake(R4 = 6);
    OBJECT(AR6)->frame = (int32_t)(R0 = 118);
    do_script(c, 0x8C321420u);
}
static void falls_loudly(kr_ctx *c, uint32_t how, uint32_t then) {
    spend(ROUTINE);
    sound_1_or_2(c);
    if (!LEAVE) falls_down(c, 2, how, then);
}
PORT(8c0d3f20, 90000) { falls_loudly(c, 2, 0x8C32142Cu); }
PORT(8c0d3f80, 90000) {
    spend(ROUTINE);
    if (!places(c)) return;
    motion_with(R0 = NECK);
    pool_under(c);
    if (!LEAVE) ends();
}
PORT(8c0d4000, 100000) {                             /* what can be heard of the pieces, five times */
    static const struct { uint8_t sound, frames; } heard[] = {{56, 4}, {52, 11}, {57, 4}, {52, 11}};
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 4) {
        R0 = 52;
        scene_sound(c);
        if (!LEAVE) ends();
        return;
    }
    if (!step) {
        AR4 = 4;
    } else if (step == 4) {
        if ((int32_t)--AR4 < 0) {
            process_sleep(4, 0x8C0D4000u, 5);
            return;
        }
        spend(83);
        step = 0;
    }
    R0 = heard[step].sound;
    scene_sound(c);
    if (!LEAVE) process_sleep(heard[step].frames, 0x8C0D4000u, step + 1);
}

/* The pieces: each is an object of its own that follows a script. Zero is set if there was no place for it. */
static void piece_stands(kr_ctx *c) {              /* AR6, where he does */
    spend(ROUTINE);
    show_in_world(c);
    if (LEAVE) return;
    struct object *piece = OBJECT(AR6);
    const struct object *he = OBJECT(AR4);
    piece->position = (struct vector){he->position.x, -1.173f, he->position.z};
    piece->angles = he->angles;
    R1 = he->flags & MIRRORED;
    piece->flags = (piece->flags & ~(uint32_t)MIRRORED) | R1;
    AR0 = piece->parts;
    PART(AR0)->position = (struct vector){0.0f, 0.0f, 0.0f};
    F0 = 0.0f;
    set_flag(ZERO, !AR6);
}
PORT(8c0d4f20, 200) { piece_stands(c); }
static void solid_piece_stands(kr_ctx *c) {
    spend(ROUTINE);
    object_draw_solid();
    piece_stands(c);
}
PORT(8c0d4ee0, 1000) { solid_piece_stands(c); }
static void piece_from_part(kr_ctx *c) {           /* number R0 of AR6 and all below it */
    spend(ROUTINE);
    AR0 = part_with(AR6, R0);
    AR1 = VIEW(struct part, AR0)->mesh;
    object_from_model_numbered(c);
}
PORT(8c0d4e80, 60000) { piece_from_part(c); }
static void leg_made(kr_ctx *c, uint32_t part) {
    spend(ROUTINE);
    R0 = part;
    piece_from_part(c);
    if (!LEAVE && !(FLAGS & ZERO)) solid_piece_stands(c);
}
PORT(8c0d4b40, 60000) { leg_made(c, 5); }
PORT(8c0d4ba0, 60000) { leg_made(c, 6); }
static void head_made(kr_ctx *c) {
    spend(ROUTINE);
    R0 = HEAD;
    piece_from_part(c);
    if (LEAVE || FLAGS & ZERO) return;
    solid_piece_stands(c);
    if (!LEAVE) neck_of();
}
PORT(8c0d4ce0, 90000) { head_made(c); }
static void drip_added(void) {                     /* AR6 gets a part without a mesh, for its last number, to drip from */
    spend(ROUTINE);
    AR1 = NO_MESH;
    parts_from_model();
    if (FLAGS & ZERO) return;
    PART(AR0)->number = 0;
    PART(AR0)->position = (struct vector){0.0f, -1.0f, 0.0f};
    F0 = -1.0f;
    part_add_motion(AR0);
    if (FLAGS & ZERO) return;
    AR1 = OBJECT(AR6)->parts;
    part_attach();
    AR2 = OBJECT(AR6)->numbered;
    PART(AR0)->number = R0 = *VIEW(uint32_t, AR2) + 1;
    AR0 = AR6;
    object_number_parts(AR0);
    set_flag(ZERO, !AR0);
}
PORT(8c0d4d40, 60000) { (void)c; drip_added(); }
static void body_made(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = part_with(AR6, R0 = NECK);
    AR1 = VIEW(struct part, AR0)->mesh;
    port_call(c, 0x8C0689E0u);                     /* an object from a mesh */
    if (LEAVE || FLAGS & ZERO) return;
    AR6 = AR0;
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->position.x = kr_bits_f(R0 = 1);     /* meant to be its number (guess); piece_stands puts a 0 there */
    AR0 = AR6;
    spend(ROUTINE);
    if (object_number_parts(AR0)) object_add_motions(AR0);
    if (FLAGS & ZERO) return;
    piece_stands(c);
    if (!LEAVE) drip_added();
}
PORT(8c0d4c00, 90000) { body_made(c); }
static void piece_begins(kr_ctx *c, void (*made)(kr_ctx *c), uint32_t then) {
    spend(ROUTINE);
    made(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) ends();
    else do_script(c, then);
}
static void left_leg_made(kr_ctx *c) { leg_made(c, 5); }
static void right_leg_made(kr_ctx *c) { leg_made(c, 6); }
PORT(8c0d4160, 200000) { piece_begins(c, body_made, 0x8C321438u); }
PORT(8c0d42c0, 200000) { piece_begins(c, head_made, 0x8C321454u); }
PORT(8c0d4460, 200000) { piece_begins(c, left_leg_made, 0x8C3214A4u); }
PORT(8c0d45c0, 200000) { piece_begins(c, right_leg_made, 0x8C3214D4u); }
static void piece_pool(kr_ctx *c) {
    spend(ROUTINE);
    if (!places(c)) return;
    AR0 = OBJECT(AR6)->parts;
    AR0 = VIEW(struct part, AR0)->motion;
    R0 = kr_f_bits(VIEW(struct motion, AR0)->place.x);
    R1 = kr_f_bits(VIEW(struct motion, AR0)->place.z);
    flat_pool(c);
}
PORT(8c0d4720, 90000) { piece_pool(c); }
static void piece_sound(kr_ctx *c) {               /* one of four */
    spend(ROUTINE);
    R0 = random_below(R0 = 4) + 59;
    scene_sound(c);
}
PORT(8c0d47c0, 100000) { piece_sound(c); }
static void piece_lies(kr_ctx *c) {
    spend(ROUTINE);
    piece_pool(c);
    if (!LEAVE) ends();
}
PORT(8c0d4420, 90000) { piece_lies(c); }
PORT(8c0d4580, 90000) { piece_lies(c); }
PORT(8c0d46e0, 90000) { piece_lies(c); }
static void piece_bounces(kr_ctx *c, uint32_t frame, uint32_t then) {
    spend(ROUTINE);
    piece_sound(c);
    if (LEAVE) return;
    if (frame) OBJECT(AR6)->frame = (int32_t)(R0 = frame);
    do_script(c, then);
}
PORT(8c0d44e0, 90000) { piece_bounces(c, 56, 0x8C3214BCu); }
PORT(8c0d4540, 90000) { piece_bounces(c, 0, 0x8C3214C8u); }
PORT(8c0d4640, 90000) { piece_bounces(c, 44, 0x8C3214FCu); }
PORT(8c0d46a0, 90000) { piece_bounces(c, 0, 0x8C321508u); }
PORT(8c0d41e0, 90000) { falls_loudly(c, 7, 0x8C321448u); }
PORT(8c0d4240, 100000) {
    spend(ROUTINE);
    sound_1_or_2(c);
    if (LEAVE) return;
    controller_shakes(c, 2);
    if (LEAVE) return;
    shake(R4 = 7);
    piece_pool(c);
    if (!LEAVE) ends();
}
PORT(8c0d4340, 100000) {
    spend(ROUTINE);
    R0 = 63;
    scene_sound(c);
    if (LEAVE) return;
    OBJECT(AR6)->frame = (int32_t)(R0 = 59);
    do_script(c, 0x8C32148Cu);
}
PORT(8c0d43a0, 200000) {
    spend(ROUTINE);
    piece_sound(c);
    if (LEAVE) return;
    OBJECT(AR6)->frame = (int32_t)(R0 = 83);
    piece_sound(c);
    if (!LEAVE) do_script(c, 0x8C321498u);
}

/* What still stands bleeds. */
static void head_far_below(kr_ctx *c) {            /* where his head was: the drops come from ten metres below it */
    spend(ROUTINE);
    motions_start_over();
    motion_with(R0 = HEAD);
    MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | PLACED;
    MOTION(AR1)->point.y = F0 = 10.0f;
    parts_find_places(c);
}
PORT(8c0d49e0, 60000) { head_far_below(c); }
static void drops_to_chest(kr_ctx *c, uint32_t from) {
    spend(ROUTINE);
    R0 = from;
    R3 = CHEST;
    drop_between(c);
}
PORT(8c0d4a80, 10000) { drops_to_chest(c, HEAD); }
PORT(8c0d4ac0, 10000) { drops_to_chest(c, 13); }
PORT(8c0d4b00, 10000) { drops_to_chest(c, 14); }
#define STUMP 0x8C0D4800u
PORT(8c0d4800, 600000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        AR4 = 4;
        for (;;) {                                 /* 20 at once */
            head_far_below(c);
            for (int i = 0; i < 4 && !LEAVE; i++) drops_to_chest(c, i & 1 ? 14 : 13);
            if (LEAVE) return;
            if ((int32_t)--AR4 < 0) break;
            spend(34);
        }
        AR4 = 4;
        break;
    case 1:
        if ((int32_t)--AR4 >= 0) {
            spend(40);
            step = 0;
            break;
        }
        AR4 = 51;
        break;
    case 2:
    case 3: break;
    default:
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(78);
        step = 1;
    }
    head_far_below(c);
    if (LEAVE) return;
    if (!step) {
        drops_to_chest(c, 13);
        if (LEAVE) return;
    }
    static const uint8_t from[] = {14, HEAD, 13, 14};
    drops_to_chest(c, from[step]);
    if (!LEAVE) process_sleep(1, STUMP, step + 1);
}

/* ---- Reptile: his tongue takes the head off, and he eats it ------------------------------------------------------------ */

#define SEES_TONGUE 0x8C0D6600u
PORT(8c0d6600, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(1.5f, -1.6f);
        camera_along(c, 0x000C85BE, 0.03f, SEES_TONGUE, 1);
        return;
    case 1: process_sleep(30, SEES_TONGUE, 2); return;
    case 2:
        director_again();
        process_start_as_this(0x8C0D69C0u);
        process_start_as_this(0x8C0D6920u);
        camera_along(c, 0x000C85CB, 0.032f, SEES_TONGUE, 3);
        return;
    case 3:
        R0 = 2819;
        find_kind(c);
        if (LEAVE) return;
        if (AR0) object_free(AR0);
        director_again();
        process_start_as_this(0x8C0D6B20u);
        AR5 = 0x000C85EA;
        AR4 = curve_from;
        F4 = 0.0f;
        F7 = 0.016f;
        process_call(c, curve_slow, SEES_TONGUE, 4);
        return;
    default: ends();
    }
}
PORT(8c0d6920, 1000) {                             /* AR4 rises by twelve centimetres */
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(30, 0x8C0D6920u, 1);
        return;
    }
    for (AR5 = 10;; spend(18)) {
        OBJECT(AR4)->position.y = F0 = OBJECT(AR4)->position.y - 0.011f;
        if ((int32_t)--AR5 < 0) break;
    }
    ends();
}
PORT(8c0d69c0, 1000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        process_sleep(178, 0x8C0D69C0u, 1);
        return;
    case 1:                                        /* the arrow goes to a place before the winner */
        AR0 = AR5;
        F3 = 0.38f;
        F4 = 0.0f;
        place_from(c);
        if (LEAVE) return;
        AR4 = curve_from;
        F3 = F3 - OBJECT(AR4)->position.x;
        F4 = F4 - OBJECT(AR4)->position.z;
        F3 = F3 * 0.025f;
        F4 = F4 * 0.025f;
        OBJECT(AR4)->velocity.x = F3;
        OBJECT(AR4)->velocity.z = F4;
        process_sleep(40, 0x8C0D69C0u, 2);
        return;
    default:
        OBJECT(AR4)->velocity.x = OBJECT(AR4)->velocity.z = F0 = 0.0f;
        ends();
    }
}
PORT(8c0d6b20, 90000) {                            /* what the camera looks at stays with the loser's head */
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        AR1 = NO_MESH;
        port_call(c, 0x8C0685E0u);                 /* an object from a model */
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            ends();
            return;
        }
        object_show_world(c, AR0);
        if (LEAVE) return;
        look_at = AR0;
    }
    AR6 = AR4;
    if (!places(c)) return;
    motion_with(R0 = HEAD);
    AR2 = look_at;
    goes_to(AR2, &MOTION(AR1)->place);
    process_sleep(1, 0x8C0D6B20u, 1);
}

PORT(8c0d5240, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(0x8C0D59A0u);
        process_start_as_this(SEES_TONGUE);
        hangings_rise(c);
        if (LEAVE) return;
        F6 = 1.5f;
        AR6 = AR5;
        comes_near();
        process_sleep(31, 0x8C0D5240u, 1);
        return;
    case 1:
        hangings_back(c);
        if (LEAVE) return;
        AR4 = 0x0014D1FE;
        process_call(c, changes_to, 0x8C0D5240u, 2);
        return;
    default: do_script(c, 0x8C321514u);
    }
}
PORT(8c0d53e0, 100000) {
    spend(ROUTINE);
    R0 = 4;
    second_speaks(c);
    if (LEAVE) return;
    OBJECT(AR6)->frame = (int32_t)(R0 = 11);
    do_script(c, 0x8C321524u);
}
PORT(8c0d5440, 200000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 169);
    R0 = 4;
    second_speaks(c);
    if (LEAVE) return;
    R0 = 12;
    first_speaks(c);
    if (LEAVE) return;
    director_again();
    process_start_as_this(0x8C0D55C0u);
    first_is_no_fighter();
    do_script(c, 0x8C321548u);
}
PORT(8c0d5500, 90000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 294);
    do_script(c, 0x8C321554u);
}
PORT(8c0d5560, 100000) {
    spend(ROUTINE);
    controller_shakes(c, 3);
    if (LEAVE) return;
    R0 = 72;
    scene_sound(c);
    if (!LEAVE) ends();
}

/* While he eats it, drops fall from his mouth, and then from his hand. */
static void mouth_added(void) {                    /* a part to drip from. Zero is set if it failed */
    spend(ROUTINE);
    AR1 = NO_MESH;
    parts_from_model();
    if (FLAGS & ZERO) return;
    PART(AR0)->number = 0;
    PART(AR0)->position = (struct vector){0.0f, -0.04f, 0.0f};
    F0 = 0.0f;
    part_add_motion(AR0);
    if (FLAGS & ZERO) return;
    ref mouth = AR0;
    AR1 = part_with(AR6, R0 = HEAD);
    AR0 = mouth;
    part_attach();
    AR2 = OBJECT(AR6)->numbered;
    PART(AR0)->number = *VIEW(uint32_t, AR2) + 1;
    R1 = 0x0A000000;
    R0 = (PART(AR0)->flags & 0x0F000000u) | R1;
    PART(AR0)->children.first = R0;                /* meant to be its flags (guess); without children it does not matter */
    AR0 = AR6;
    object_number_parts(AR0);
    set_flag(ZERO, !AR0);
}
PORT(8c0d5820, 60000) { (void)c; mouth_added(); }
static void drop_from_part(kr_ctx *c, uint32_t in_a_thousand, uint32_t part) {         /* 0: the last one there is */
    if (!random_chance(R0 = in_a_thousand)) return;
    if (!places(c)) return;
    if (!part) {
        AR0 = OBJECT(AR6)->numbered;
        part = *VIEW(uint32_t, AR0);
    }
    motion_with(R0 = part);
    AR5 = AR1 + offsetof(struct motion, place) / 4;
    drop_falls(c);
}
#define EATS 0x8C0D55C0u
PORT(8c0d55c0, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        AR6 = AR5;
        mouth_added();
        if (FLAGS & ZERO) {
            ends();
            return;
        }
        AR4 = 50;
        process_start_as_this(0x8C10AC80u);
        break;
    case 1:
        if ((int32_t)--AR4 < 0) {
            process_sleep(20, EATS, 2);
            return;
        }
        spend(77);
        break;
    case 2: AR4 = 16; break;
    default:
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(68);
    }
    if (step < 2) drop_from_part(c, 250, 0);
    else drop_from_part(c, 700, 10);
    if (!LEAVE) process_sleep(1, EATS, step < 2 ? 1 : 3);
}

/* The one whose head it is. */
#define LOSES_HEAD 0x8C0D59A0u
PORT(8c0d59a0, 90000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        director_begins();
        process_sleep(11, LOSES_HEAD, 1);
        return;
    case 1:
    case 2: ready_from_1(c, LOSES_HEAD, step, 0x0014D1FB); return;
    case 3:
        stands_like(AR4, AR5);
        process_sleep(30, LOSES_HEAD, 4);
        return;
    default:
        AR6 = AR4;
        do_script(c, 0x8C32155Cu);
    }
}
static void neck_shows(void) {                     /* another part comes to the place of his head */
    spend(ROUTINE);
    AR1 = 0x00162D69;
    parts_from_model();
    if (FLAGS & ZERO) return;
    PART(AR0)->number = 0;
    ref stump = AR0;
    AR0 = part_with(AR6, R0 = HEAD);
    ref head = AR0;
    part_hides();
    AR1 = head;
    AR0 = stump;
    part_attach();
}
PORT(8c0d6060, 60000) { (void)c; neck_shows(); }
PORT(8c0d5b80, 100000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 86);
    process_start_as_this(0x8C0D5560u);
    neck_shows();
    director_again();
    R0 = 1;
    first_speaks(c);
    if (LEAVE) return;
    process_start_as_this(0x8C0D6140u);
    do_script(c, 0x8C32156Cu);
}
PORT(8c0d5c40, 90000) { sound_then(c, 0, 48, 0, 0x8C321578u); }
#define STAGGERS 0x8C0D5C80u
PORT(8c0d5c80, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R5 = 113;
        process_call(c, play_frames, STAGGERS, 1);
        return;
    case 1:
        OBJECT(AR6)->frame = (int32_t)(R0 = 146);
        R5 = 100;
        process_call(c, play_frames, STAGGERS, 2);
        return;
    case 2:
        R5 = 20;
        process_call(c, play_slowly_frames, STAGGERS, 3);
        return;
    case 3:
        director_again();
        process_start_as_this(0x8C0D5F60u);
        R5 = 119;
        process_call(c, play_frames, STAGGERS, 4);
        return;
    case 4: process_call(c, play_slowly_on, STAGGERS, 5); return;
    default: ends();
    }
}
PORT(8c0d5f60, 300000) {
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        process_sleep(24, 0x8C0D5F60u, 1);
        return;
    }
    R0 = 6;
    first_speaks(c);
    if (LEAVE) return;
    sound_1_or_2(c);
    if (LEAVE) return;
    controller_shakes(c, 4);
    if (LEAVE) return;
    shake(R4 = 6);
    drops_by_list(c, 0x000C8475);
    if (!LEAVE) ends();
}

/* His neck: where it is, every frame, a fountain, drops, and five pools. */
#define neck_x GLOBAL(float, 0x8C321A24u)
#define neck_y GLOBAL(float, 0x8C321A20u)
#define neck_z GLOBAL(float, 0x8C321A1Cu)
PORT(8c0d6500, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        AR6 = AR4;
    }
    if (!places(c)) return;
    motion_with(R0 = HEAD);
    neck_x = MOTION(AR1)->place.x;
    neck_y = MOTION(AR1)->place.y;
    neck_z = F0 = MOTION(AR1)->place.z;
    process_sleep(1, 0x8C0D6500u, 1);
}
#define FOUNTAIN 0x8C0D6140u
PORT(8c0d6140, 60000) {
    (void)c;
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        process_start_as_this(0x8C0D6500u);
        process_start_as_this(0x8C0D62E0u);
        process_start_as_this(0x8C0D63E0u);
        process_start_as_this(0x8C10A720u);
        process_sleep(1, FOUNTAIN, 1);
        return;
    case 1: AR5 = 22; break;
    default:
        if ((int32_t)--AR5 < 0) {
            ends();
            return;
        }
        spend(84);
    }
    not_busy();
    if (FLAGS & ZERO) {
        fountain();
        if (!(FLAGS & ZERO)) {
            struct process *of_it = EDIT(struct process, AR0);
            of_it->place = (struct vector){neck_x, neck_y, neck_z};
            of_it->velocity = (struct vector){0.0f, 0.0f, 0.0f};
            F0 = 0.0f;
        }
    }
    process_sleep(8, FOUNTAIN, 2);
}
PORT(8c0d62e0, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = 60;
        AR6 = AR4;
    } else {
        if ((int32_t)--AR5 < 0) {
            ends();
            return;
        }
        spend(56);
    }
    stack_push(AR5);
    R3 = HEAD;
    R0 = 5;
    drop_between(c);
    if (LEAVE) return;
    R3 = HEAD;
    R0 = 6;
    drop_between(c);
    if (LEAVE) return;
    AR5 = stack_pop();
    process_sleep(3, 0x8C0D62E0u, 1);
}
PORT(8c0d63e0, 90000) {
    static const struct flat around[] = {{0, 0}, {0, 0.5f}, {0, -0.5f}, {0.5f, 0}, {-0.5f, 0}};
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        process_sleep(15, 0x8C0D63E0u, 1);
        return;
    }
    for (unsigned i = 0; i < 5; i++) {
        F0 = neck_x + around[i].x;
        F1 = neck_z + around[i].z;
        pool_at(c);
        if (LEAVE) return;
    }
    ends();
}
