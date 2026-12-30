/* The second fatalities of Kitana and Tanya: a kiss each. Kitana's lets him swell, and Tanya's breaks his bones, until he
 * bursts. What they share with the others is in second_fatalities.c and scenes.c, and seconds1.c says how a scene is made.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3 };
enum { PIECE_FALLS = 117, TO_CAMERA = 126, HAS_HIT = 148 };        /* kinds of objects */

/* ---- the camera --------------------------------------------------------------------------------------------------------- */

static void seen_from(kr_ctx *c, ref curve, float by) {
    spend(2 * ROUTINE);
    F7 = by;
    AR5 = curve;
    if (step_now()) ends();
    else camera_along(c, AR5, F7, 0x8C0CEC20u, 1);
}
PORT(8c0cec20, 60000) {
    spend(ROUTINE);
    if (step_now()) ends();
    else camera_along(c, AR5, F7, 0x8C0CEC20u, 1);
}
PORT(8c0cea60, 60000) { seen_from(c, 0x000C80E8, 0.15f); }
PORT(8c0ceaa0, 60000) { seen_from(c, 0x000C80FE, 0.3f); }
PORT(8c0ceae0, 60000) { seen_from(c, 0x000C8114, 0.3f); }
PORT(8c0ceb20, 60000) { seen_from(c, 0x000C812A, 0.3f); }
PORT(8c0ceb60, 60000) { seen_from(c, 0x000C8140, 0.3f); }
PORT(8c0ceba0, 60000) { seen_from(c, 0x000C8156, 0.3f); }
PORT(8c0cebe0, 60000) { seen_from(c, 0x000C816C, 0.1f); }
PORT(8c0ce880, 60000) {                            /* another place for each of the blows (blows_heard) */
    static const struct { uint32_t view; uint8_t frames; } views[] = {
        {0x8C0CEA60u, 243}, {0x8C0CEAA0u, 33}, {0x8C0CEAE0u, 38}, {0x8C0CEB20u, 38}, {0x8C0CEB60u, 30}, {0x8C0CEBA0u, 59}};
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 5) {
        process_start_as_this(0x8C0CEBE0u);
        ends();
        return;
    }
    if (!step) {
        keep_two();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(1.0f, -1.5f);
    }
    process_start_as_this(views[step].view);
    process_sleep(views[step].frames, 0x8C0CE880u, step + 1);
}

/* ---- the kiss: the same for both ---------------------------------------------------------------------------------------- */

enum { WAY_X = 15, WAY_Z = 17 };                   /* the process's own words: the direction to the other one */
static void way_noted(void) {
    spend(ROUTINE);
    process_find_id(OBJECT(AR6)->kind);            /* his own process: it has the fighter's kind for an id */
    const struct process *his = VIEW(struct process, AR0);
    AR1 = his->toward_x;
    SELF->local[WAY_X] = *VIEW(uint32_t, AR1);
    AR1 = his->toward_z;
    SELF->local[WAY_Z] = R0 = *VIEW(uint32_t, AR1);
}
PORT(8c0cd300, 3000) { (void)c; way_noted(); }
static void goes_that_way(float speed) {
    F0 = speed;
    spend(ROUTINE);
    const struct process *self = SELF;
    struct object *it = OBJECT(AR6);
    it->velocity.x = F0 * self->number[WAY_X];
    it->velocity.z = F1 = F0 * self->number[WAY_Z];
}
PORT(8c0cd3a0, 24) { (void)c; goes_that_way(F0); }
static void kisses(kr_ctx *c, uint32_t routine, uint32_t other) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_start_as_this(other);
        process_start_as_this(0x8C0CE880u);
        hangings_rise(c);
        if (LEAVE) return;
        AR6 = AR5;
        F6 = 1.15f;
        comes_near();
        process_sleep(16, routine, 1);
        return;
    case 1:
        way_noted();
        R0 = 48;
        scene_sound(c);
        if (LEAVE) return;
        hangings_back(c);
        if (LEAVE) return;
        AR4 = 0x0014D18F;
        process_call(c, changes_to, routine, 2);
        return;
    default: do_script(c, 0x8C31FBA8u);
    }
}
PORT(8c0cc5e0, 90000) { kisses(c, 0x8C0CC5E0u, 0x8C0CC060u); }
PORT(8c0cc7c0, 90000) { kisses(c, 0x8C0CC7C0u, 0x8C0CCB20u); }
PORT(8c0cc9a0, 100000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 53);
    R0 = 39;
    scene_sound(c);
    if (LEAVE) return;
    R2 = 0x1D1F;
    play_numbered(c);
    controller_shakes(c, 1);
    if (!LEAVE) do_script(c, 0x8C31FBB8u);
}
PORT(8c0cca20, 90000) {                            /* she steps back */
    spend(ROUTINE);
    goes_that_way(-0.0165f);
    do_script(c, 0x8C31FBC4u);
}
static void steps_back(kr_ctx *c) { script(c, 0x8C31FBD8u); }
PORT(8c0ccaa0, 90000) { steps_back(c); }
PORT(8c0cca80, 90000) {                            /* ten steps */
    spend(ROUTINE);
    AR4 = 9;
    steps_back(c);
}
PORT(8c0ccac0, 90000) {
    spend(ROUTINE);
    if ((int32_t)--AR4 >= 0) {
        steps_back(c);
        return;
    }
    fighter_stop(AR6);
    ends();
}

/* ---- Tanya's: his bones ------------------------------------------------------------------------------------------------- */

PORT(8c0ccb20, 330000) {
    if (gets_ready(c, 0x8C0CCB20u, 0x0014D195)) do_script(c, 0x8C31FBE4u);
}
static void trembles(kr_ctx *c) { script(c, 0x8C31FBF4u); }
PORT(8c0ccd60, 90000) { trembles(c); }
PORT(8c0ccce0, 100000) {
    spend(ROUTINE);
    two_again();
    process_start_as_this(0x8C0CCE40u);
    R0 = 43;
    scene_sound(c);
    if (LEAVE) return;
    AR4 = 1;
    trembles(c);
}
PORT(8c0ccd80, 90000) {
    spend(ROUTINE);
    if ((int32_t)--AR4 >= 0) {
        trembles(c);
        return;
    }
    two_again();
    process_start_as_this(0x8C0CCFA0u);
    do_script(c, 0x8C31FC04u);
}
PORT(8c0cce00, 90000) {
    spend(ROUTINE);
    process_start_as_this(0x8C0CD400u);
    do_script(c, 0x8C31FCD0u);
}
PORT(8c0cce40, 1000) {                             /* he floats up and down, from his height R6 */
    (void)c;
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        process_sleep(25, 0x8C0CCE40u, 1);
        return;
    }
    if (step == 1) {
        keep_two();
        AR6 = SELF->local[FIRST];
        F6 = OBJECT(AR6)->position.y;
        F7 = 0.0f;
    } else {
        F7 = within_turn(F7 + 0.05f);
        spend(51);
    }
    F2 = F7;
    sine_of(F2);
    OBJECT(AR6)->position.y = F0 = F6 + F0 * -0.07f;
    process_sleep(1, 0x8C0CCE40u, 2);
}
/* What can be heard and felt while they break. The script he follows has the pictures. */
#define BLOWS_HEARD 0x8C0CCFA0u
PORT(8c0ccfa0, 200000) {
    static const struct { uint8_t sound, shakes, second_sound, voice, shake, frames; } blows[] = {
        {28, 2, 0, 0, 7, 33}, {50, 1, 0, 2, 7, 38}, {51, 1, 0, 3, 7, 38}, {28, 2, 43, 1, 7, 30}, {50, 1, 0, 8, 7, 29},
        {51, 2, 0, 3, 0, 30}};
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        keep_two();
        R0 = 8;
        first_speaks(c);
        if (!LEAVE) process_sleep(3, BLOWS_HEARD, 1);
        return;
    }
    if (step > 6) {
        R0 = step == 7 ? 41 : 42;
        scene_sound(c);
        if (LEAVE) return;
        if (step == 7) process_sleep(25, BLOWS_HEARD, 8);
        else ends();
        return;
    }
    R0 = blows[step - 1].sound;
    scene_sound(c);
    if (LEAVE) return;
    controller_shakes(c, blows[step - 1].shakes);
    if (LEAVE) return;
    if (blows[step - 1].second_sound) {
        R0 = blows[step - 1].second_sound;
        scene_sound(c);
        if (LEAVE) return;
    }
    if (blows[step - 1].voice) {
        R0 = blows[step - 1].voice;
        first_speaks(c);
        if (LEAVE) return;
    }
    if (blows[step - 1].shake) shake(R4 = blows[step - 1].shake);
    process_sleep(blows[step - 1].frames, BLOWS_HEARD, step + 1);
}

/* ---- Kitana's: he swells ------------------------------------------------------------------------------------------------ */

PORT(8c0cc060, 330000) {
    if (gets_ready(c, 0x8C0CC060u, 0x0014D195)) do_script(c, 0x8C320154u);
}
enum { PARTS = 15 };
#define part_sizes (&GLOBAL(float, 0x8C32060Cu))   /* what they swell from */
static void sized_part(uint32_t number) {
    motion_with(R0 = number);
    MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | SIZED;
    MOTION(AR1)->size = 1.0f;
}
#define SWELLS 0x8C0CC220u
PORT(8c0cc220, 200000) {
    enum { FRAMES = 11, ANGLE = 12, FASTER = 13 }; /* of the process's own words */
    static const uint8_t parts[PARTS] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
    static const float how_much[PARTS] = {1.5f, 1.5f, 1.0f, 0.7f, 0.7f, 0.4f, 0.4f, 0.2f, 0.2f, 0.7f, 0.7f, 0.4f, 0.4f, 0.2f, 0.2f};
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    switch (step) {
    case 0:
        two_again();
        process_start_as_this(0x8C0CCE40u);
        self->local[FRAMES] = 70;
        sized_part(HEAD);
        R2 = 0x1D29;
        play_numbered(c);
        for (unsigned i = 0; i < PARTS; i++) {
            if (i) spend(34);
            sized_part(parts[i]);
            part_sizes[i] = 1.0f;
        }
        self->number[ANGLE] = self->number[FASTER] = 0.0f;
        break;
    case 1:                                        /* in and out, faster and faster */
        for (unsigned i = 0; i < PARTS; i++) {
            if (i) spend(64);
            motion_with(R0 = parts[i]);
            F2 = self->number[ANGLE];
            sine_of(F2);
            self->number[ANGLE] = F2;
            F0 = (F0 + 1.0f) * 0.22f;
            F0 = how_much[i] * F0;
            MOTION(AR1)->size = F0 = part_sizes[i] + F0;
        }
        F0 = self->number[FASTER] + 0.0075f;
        self->number[FASTER] = F0;
        self->number[ANGLE] = F0 + self->number[ANGLE];
        R0 = --self->local[FRAMES];
        if ((int32_t)R0 > 0) {
            spend(113);
            break;
        }
        R2 = 0x1D2E;
        play_numbered(c);
        R2 = 0x1D33;
        play_numbered(c);
        process_sleep(1, SWELLS, 2);
        return;
    default:                                       /* he shakes, and is gone */
        if (step == 2) {
            process_start_as_this(0x8C0CD400u);
            F6 = -0.01f;
            AR4 = 15;
        } else if ((int32_t)--AR4 > 0) {
            spend(43);
        } else {
            OBJECT(AR6)->velocity.x = OBJECT(AR6)->velocity.y = 0.0f;
            R2 = 0x1D38;
            play_numbered(c);
            wait_forever();
            return;
        }
        OBJECT(AR6)->velocity.x = OBJECT(AR6)->velocity.y = F6;
        F6 = -F6;
        process_sleep(5, SWELLS, 3);
        return;
    }
    process_sleep(1, SWELLS, 1);
}

/* ---- he bursts ------------------------------------------------------------------------------------------------------------ */

PORT(8c0cd400, 20000) {
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        AR6 = SELF->local[FIRST];
        process_sleep(88, 0x8C0CD400u, 1);
        return;
    }
    process_start_as_this(0x8C0CD500u);
    process_start_as_this(0x8C0CD740u);
    process_start_as_this(0x8C0CD860u);
    process_start_as_this(0x8C0CD980u);
    controller_shakes(c, 4);
    if (LEAVE) return;
    process_start_as_this(0x8C0CE120u);
    process_start_as_this(0x8C0CE2C0u);
    ends();
}
static const struct vector *place_of_part(void) {  /* number R0 of AR6 */
    motion_with(R0);
    return &MOTION(AR1)->place;
}
PORT(8c0cd500, 90000) {                            /* a flash at each part of a list, four times */
    enum { WHERE = 0x000C8078 };
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        AR6 = SELF->local[FIRST];
        if (!places(c)) return;
        AR4 = 3;
        AR5 = WHERE;
    } else {
        AR5++;
        spend(138);
    }
    R0 = *VIEW(uint32_t, AR5);
    if (!R0) {
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        AR5 = WHERE;
        spend(162);
    }
    ref ar6 = AR6;
    if (!object_from_script(c, 0x000C8085)) {
        if (LEAVE) return;
        AR6 = ar6;
        ends();
        return;
    }
    AR6 = ar6;
    object_show(list_7174, AR0);
    R0 = *VIEW(uint32_t, AR5);
    goes_to(AR0, place_of_part());
    glow_add(0x404000);
    glow_from(AR0);
    OBJECT(AR0)->kind = 145;
    OBJECT(AR0)->angles.z = F0 = random_float(full_turn);
    process_sleep(1, 0x8C0CD500u, 1);
}
PORT(8c0cd740, 45000) {
    (void)c;
    spend(ROUTINE);
    switch (step_now()) {
    case 0: process_sleep(2, 0x8C0CD740u, 1); return;
    case 1:
        shake(R4 = 8);
        process_start_as_this(0x8C108FE0u);
        process_sleep(6, 0x8C0CD740u, 2);
        return;
    default:
        process_start_as_this(0x8C108FE0u);
        OBJECT(AR6)->flags = R0 = OBJECT(AR6)->flags | HIDDEN;
        ends();
    }
}
PORT(8c0cd860, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    R0 = step ? 28 : 21;
    scene_sound(c);
    if (LEAVE) return;
    if (step < 2) process_sleep(15, 0x8C0CD860u, step + 1);
    else ends();
}
PORT(8c0cd980, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        keep_two();
        AR6 = SELF->local[FIRST];
        process_start_as_this(0x8C10A720u);
        process_start_as_this(0x8C0CDFC0u);
        if (places(c)) process_sleep(10, 0x8C0CD980u, 1);
        return;
    case 1:
        process_start_as_this(0x8C0CDAA0u);
        process_sleep(5, 0x8C0CD980u, 2);
        return;
    default: ends();
    }
}

/* Pieces fly from him in all directions, and leave pools where they fall. */
static void flies_out(void) {
    spend(ROUTINE);
    struct object *it = OBJECT(AR0);
    it->kind = PIECE_FALLS;
    it->spin.x = random_around(0.13f);
    it->spin.y = random_around(0.13f);
    it->spin.z = random_around(0.13f);
    F2 = random_float(full_turn);
    sine_and_cosine();
    F2 = F0 * 0.17f;
    F1 = F1 * 0.17f;
    F0 = random_float(0.7f) + 0.3f;
    F2 = F2 * F0;
    F1 = F0 * F1;
    it->velocity.x = F2;
    it->velocity.z = F1;
    it->velocity.y = F0 = -(random_float(0.07f) + 0.11f);
}
PORT(8c0cde60, 1000) { (void)c; flies_out(); }
PORT(8c0cdaa0, 300000) {                           /* a list: for each part how far it is shifted, and -1 for a pause */
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        AR6 = SELF->local[FIRST];
        AR5 = 0x000C80A0;
    } else {
        AR5 += 2;
    }
    while ((R2 = *VIEW(uint32_t, AR5))) {
        if ((int32_t)R2 <= 0) {
            process_sleep(3, 0x8C0CDAA0u, 1);
            return;
        }
        AR0 = part_with(AR6, R0 = R2);
        AR1 = VIEW(struct part, AR0)->mesh;
        port_call(c, 0x8C0689E0u);                 /* an object from a mesh */
        if (LEAVE) return;
        if (FLAGS & ZERO) break;
        object_show_world(c, AR0);
        if (LEAVE) return;
        AR2 = OBJECT(AR0)->parts;
        PART(AR2)->position = (struct vector){0.0f, *VIEW(float, AR5 + 1), 0.0f};
        R0 = *VIEW(uint32_t, AR5);
        goes_to(AR0, place_of_part());
        flies_out();
        spend(141);
        AR5 += 2;
    }
    ends();
}
PORT(8c0cdca0, 300000) {                           /* and models from another list, all from his neck */
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        AR6 = SELF->local[FIRST];
        if (!places(c)) return;
        AR4 = 16;
    } else {
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(112);
    }
    AR5 = 0x000C8093;
    while ((R0 = *VIEW(uint32_t, AR5++))) {
        AR1 = R0;
        port_call(c, 0x8C0685E0u);                 /* an object from a model */
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            ends();
            return;
        }
        object_show_world(c, AR0);
        if (LEAVE) return;
        R0 = NECK;
        goes_to(AR0, place_of_part());
        flies_out();
        spend(71);
    }
    process_sleep(6, 0x8C0CDCA0u, 1);
}
PORT(8c0cdfc0, 300000) {
    spend(ROUTINE);
    if (!step_now()) process_start_as_this(0x8C0B9200u);       /* they fall, and drip (second_fatalities.c) */
    AR0 = 0;
    for (;;) {
        R0 = PIECE_FALLS;
        next_in_world();
        if (FLAGS & ZERO) break;
        const struct object *it = OBJECT(AR0);
        F0 = it->position.y;
        if (0.0f > F0) {
            spend(26);
            continue;
        }
        R0 = kr_f_bits(it->position.x);
        R1 = kr_f_bits(it->position.z);
        uint32_t x = R0, z = R1;
        object_free(AR0);
        R1 = z;
        R0 = x;
        flat_pool(c);
        if (LEAVE) return;
        AR0 = 0;
        spend(73);
    }
    process_sleep(1, 0x8C0CDFC0u, 1);
}
static void neck_bursts(kr_ctx *c) {
    spend(ROUTINE);
    AR6 = SELF->local[FIRST];
    if (!places(c)) return;
    motion_with(R0 = NECK);
    AR1 += offsetof(struct motion, place) / 4;
    R1 = 0x000C9FAB;
    spend(ROUTINE);
    bursts_at(BURSTS);
}
PORT(8c0ce220, 60000) { neck_bursts(c); }
PORT(8c0ce120, 60000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) keep_two();
    neck_bursts(c);
    if (LEAVE) return;
    if (step < 2) process_sleep(15, 0x8C0CE120u, step + 1);
    else ends();
}

/* His head and two others go for the camera. What hits it falls off and leaves blood on it. */
PORT(8c0ce2c0, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        keep_two();
        AR6 = SELF->local[FIRST];
        process_start_as_this(0x8C0CE680u);
        if (!places(c)) return;
        AR4 = 0x000C80E0;
    }
    int made = 0;
    R0 = *VIEW(uint32_t, AR4);
    if (R0) {
        AR0 = part_with(AR6, R0);
        AR1 = VIEW(struct part, AR0)->mesh;
        R0 = *VIEW(uint32_t, AR4);
        int head = R0 == HEAD;
        port_call(c, head ? 0x8C0685E0u : 0x8C0689E0u);        /* from a model or from a mesh */
        if (LEAVE) return;
        made = !(FLAGS & ZERO);
        if (made && head) {
            stack_push(AR0);
            stack_push(AR4);
            stack_push(AR6);
            AR4 = AR6;
            AR6 = AR0;
            neck_of();
            AR6 = stack_pop();
            AR4 = stack_pop();
            AR0 = stack_pop();
            made = !(FLAGS & ZERO);
        }
    }
    if (!made) {
        ends();
        return;
    }
    R0 = *VIEW(uint32_t, AR4);
    goes_to(AR0, place_of_part());
    AR1 = OBJECT(AR0)->parts;
    PART(AR1)->position.y = *VIEW(float, AR4 + 1);
    OBJECT(AR0)->kind = R0 = TO_CAMERA;
    object_show_world(c, AR0);
    if (LEAVE) return;
    ref ar6 = AR6;
    AR6 = AR0;
    AR1 = the_camera + offsetof(struct object, position) / 4;
    F1 = 0.17f;
    F2 = 0.001f;
    thrown_to();
    AR6 = ar6;
    F2 = 0.13f;
    AR0 += offsetof(struct object, spin) / 4;
    vector_about();
    AR0 -= offsetof(struct object, spin) / 4;
    F2 = 0.006f;
    AR0 += offsetof(struct object, velocity) / 4;
    vector_about();
    AR0 -= offsetof(struct object, velocity) / 4;
    AR4 += 2;
    process_sleep(5, 0x8C0CE2C0u, 1);
}
static void falls_on(void) {                       /* the object AR0 */
    struct object *it = OBJECT(AR0);
    it->velocity.y = F0 = it->velocity.y + it->fall;
}
static void at_camera(kr_ctx *c);
static void at_camera_again(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) at_camera(c);
    else process_sleep(1, 0x8C0CE620u, 1);
}
static void at_camera(kr_ctx *c) {
    spend(ROUTINE);
    for (AR0 = 0;;) {
        R0 = TO_CAMERA;
        next_in_world();
        if (FLAGS & ZERO) break;
        falls_on();
        AR2 = AR0 + offsetof(struct object, position) / 4;
        depth_of_place();
        if (-1.2f > F0) {
            spend(44);
            continue;
        }
        struct object *it = OBJECT(AR0);
        it->kind = HAS_HIT;
        it->fall = 0.007f;
        R0 = kr_f_bits(it->position.x);
        R1 = kr_f_bits(it->position.y);
        R2 = kr_f_bits(it->position.z);
        blood_picture(c);
        if (LEAVE) return;
        R0 = 23;
        scene_sound(c);
        if (LEAVE) return;
        it->velocity.x = it->velocity.x * -0.2f;
        it->velocity.z = it->velocity.z * -0.2f;
        it->velocity.y = F0 = it->velocity.y * 0.4f;
        spin_times(-0.9f);
        spend(109);
    }
    for (AR0 = 0;; spend(27)) {
        R0 = HAS_HIT;
        next_in_world();
        if (FLAGS & ZERO) break;
        falls_on();
    }
    for (AR0 = 0;;) {
        R0 = HAS_HIT;
        next_in_world();
        if (FLAGS & ZERO) break;
        F0 = OBJECT(AR0)->position.y;
        if (0.0f > F0) {
            spend(23);
            continue;
        }
        object_free(AR0);
        AR0 = 0;
        spend(32);
    }
    at_camera_again(c);
}
PORT(8c0ce620, 300000) { at_camera_again(c); }
PORT(8c0ce680, 300000) { at_camera(c); }
