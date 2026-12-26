/* The timed one- and two-line title cards and the camera motions for a scene.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define line_one    GLOBAL(ref, 0x8C31B7E0u)
#define line_two    GLOBAL(ref, 0x8C31B7E4u)
#define dark_speed  GLOBAL(uint32_t, 0x8C31B73Cu)
#define light_speed GLOBAL(uint32_t, 0x8C31B738u)
#define steady      GLOBAL(uint32_t, 0x8C31B71Cu)
enum { TITLE_KIND = 632, NEXT_TITLE = 0x8C0956A0u };

static void shade_line(ref line, int brighten) {
    AR0 = line;
    if (!line) return;
    AR0 = PART(OBJECT(line)->parts)->motion;
    struct motion *motion = MOTION(AR0);
    /* The original counts the frames using the chosen speed, but uses
     * the darkening speed for the actual shade in both directions. */
    uint32_t value = motion->shade;
    if (brighten) {
        if ((int32_t)value < 255) value += dark_speed * 2;
        if ((int32_t)value > 255) value = 255;
    } else {
        if ((int32_t)value > 0) value -= dark_speed * 2;
        if ((int32_t)value < 0) value = 0;
    }
    motion->shade = value;
}

static void fade_lines(kr_ctx *c, int brighten) {
    spend(ROUTINE);
    if (!step_now()) {
        if (brighten) light_speed = R1;
        else dark_speed = R1;
        R0 = 128;
        port_call(c, 0x8C165AA0u);
        if (LEAVE) return;
        R0 += 4;
        R5 = AR2 = R0;
    } else {
        if ((int32_t)--R5 <= 0) {
            process_return(c);
            return;
        }
        spend(109);
    }
    shade_line(line_one, brighten);
    shade_line(line_two, brighten);
    process_sleep(1, brighten ? 0x8C0949A0u : 0x8C094820u, 1);
}

static void darker(kr_ctx *c) { fade_lines(c, 0); }
static void lighter(kr_ctx *c) { fade_lines(c, 1); }
PORT(8c094820, 4000000) { darker(c); }
PORT(8c0949a0, 4000000) { lighter(c); }

/* The paired text helpers save one more word than they take back.
 * Keep the outer R4 on the same stack so the game sees those shifts. */
static void make_line(kr_ctx *c, uint32_t text, float y) {
    spend(ROUTINE);
    stack_push(R4);
    put_aside_too();
    if (LEAVE) return;
    AR1 = REF(text);
    R1 = 4;
    F3 = 0.0f;
    F4 = y;
    port_call_at(c, 0x8C0DA140u, 0x8C0955F2u);
    if (LEAVE) return;
    ref line = AR0;
    AR0 = OBJECT(line)->parts;
    port_call(c, 0x8C0666C0u);
    PART(AR0)->motion = AR1;
    struct motion *motion = MOTION(AR1);
    motion->draw = motion->shade = 0;
    AR0 = line;
    take_back_too();
    if (!LEAVE) R4 = stack_pop();
}
PORT(8c0955a0, 160000) { make_line(c, c->r[4], kr_bits_f(c->fr[4])); }

static uint32_t next_word(void) {
    uint32_t word = *VIEW(uint32_t, AR4);
    ++AR4;
    return word;
}

/* A card starts with its line count. Negative ends the sequence and
 * zero is a delay on an empty screen. Otherwise each line is an address. */
static void next_card(kr_ctx *c) {
    line_one = line_two = 0;
    R5 = next_word();
    if ((int32_t)R5 < 0) {
        process_return(c);
        return;
    }
    if (!R5) {
        process_sleep(next_word(), NEXT_TITLE, 1);
        return;
    }
    R3 = next_word();
    R4 = next_word();
    F4 *= 1.1f;
    do {
        AR1 = HALVED(next_word());
        R0 = TITLE_KIND;
        R1 = 4;
        make_line(c, ADDRESS(AR1), F4);
        if (FLAGS & ZERO) {
            process_return(c);
            return;
        }
        if (!line_one) line_one = AR0;
        else if (!line_two) line_two = AR0;
        struct object *line = OBJECT(AR0);
        MOTION(PART(line->parts)->motion)->shade = 255;
        line->position.z = F0 = 1.375f;
        F4 += 17.0f;
        if (--R5) spend(96);
    } while (R5);
    R0 = steady;
    if (R0) {
        process_sleep(next_word(), NEXT_TITLE, 4);
    } else {
        R1 = 7;
        process_call(c, lighter, NEXT_TITLE, 2);
    }
}

PORT(8c0956a0, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        next_card(c);
        return;
    case 2:
        AR2 = next_word();
        if (AR2 > 50) {
            process_sleep(AR2 - 50, NEXT_TITLE, 3);
            return;
        }
        /* fall through */
    case 3:
        R1 = 7;
        process_call(c, darker, NEXT_TITLE, 5);
        return;
    default:
        while (object_find_kind(c, TITLE_KIND)) {
            object_free_kind(c, TITLE_KIND);
            line_one = line_two = 0;
            spend(24);
        }
        spend(ROUTINE);
        next_card(c);
        return;
    }
}

/* The viewpoint describes an arc at a fixed height, facing inwards. */
PORT(8c095a80, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        AR6 = the_camera;
        R2 = GLOBAL(uint32_t, 0x8C31B710u);
        R3 = GLOBAL(uint32_t, 0x8C31B704u);
        R4 = GLOBAL(uint32_t, 0x8C31B708u);
        R5 = GLOBAL(uint32_t, 0x8C31B70Cu);
        R6 = GLOBAL(uint32_t, 0x8C31B714u);
        AR2 = GLOBAL(uint32_t, 0x8C31B718u);
    } else {
        registers_back();
        if (LEAVE) return;
        spend(ROUTINE);
        F2 = angle_wrap_r0(F6 + F2);
        --AR2;
        set_flag(ZERO, !AR2);
        if ((int32_t)AR2 <= 0) {
            process_return(c);
            return;
        }
        spend(99);
    }
    port_call(c, 0x8C0934E0u);
    if (LEAVE) return;
    struct object *camera = OBJECT(AR6);
    camera->position.x = F0;
    camera->position.z = F1;
    spend(ROUTINE);
    camera->angles.y = angle_wrap_r0(F2 + 3.14159f);
    registers_aside();
    if (!LEAVE) process_sleep(1, 0x8C095A80u, 1);
}

/* Another camera oscillates a quarter unit either side of its opening height. */
PORT(8c095c40, 8000) {
    (void)c;
    spend(2 * ROUTINE);
    R2 = 616;
    AR2 = 0x8C095C80u;
    process_create(AR2);
}
PORT(8c095c80, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        const struct object *camera = VIEW(struct object, AR6);
        SELF->frames = 90;
        SELF->goal = camera->position;
        SELF->goal_angles = camera->angles;
        F0 = camera->angles.z;
        F6 = camera->position.y - 0.25f;
        F7 = F6 + 0.5f;
    }
    SELF->goal.y = step == 1 ? F7 : F6;
    process_call(c, camera_flies, 0x8C095C80u, step == 1 ? 2 : 1);
}

/* Centre any string. The text maker leaves its width in F1, measured
 * in units that cover 512 horizontal pixels. */
PORT(8c0da140, 65000) {
    (void)c;
    spend(ROUTINE);
    uint32_t font = R1;
    text_make();
    if (!(FLAGS & ZERO)) OBJECT(AR0)->position.x -= F1 * 256.0f;
    R1 = font;
}
