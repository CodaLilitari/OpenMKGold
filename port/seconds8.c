/* The second fatality of Shinnok: he goes into the ground, and a hand of bones comes out of it. What it shares with the
 * others is in second_fatalities.c and scenes.c, and seconds1.c says how a scene is made.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2, NECK = 3 };                       /* parts */
enum { THE_HAND = 145, HIS_HEAD = 146, SHAFT = 147 };      /* kinds of objects. The shaft is the light it comes up in */

/* ---- the camera --------------------------------------------------------------------------------------------------------- */

static void looks_towards(kr_ctx *c) {             /* AR4 goes to (R3, R4) as seen from the winner, R5 high, in AR2 frames */
    spend(ROUTINE);
    AR0 = AR5;
    place_from(c);
    if (LEAVE) return;
    AR4 = look_at;
    struct object *it = OBJECT(AR4);
    F3 = F3 - it->position.x;
    F4 = F4 - it->position.z;
    F5 = F5 - it->position.y;
    F0 = (float)(int32_t)AR2;
    inverse_of(F0);
    F3 = F3 * F0;
    F4 = F4 * F0;
    F5 = F0 * F5;
    it->velocity = (struct vector){F3, F5, F4};
}
PORT(8c0d92e0, 1200) { looks_towards(c); }
static void looks_there(kr_ctx *c) {               /* the same for process_call */
    spend(ROUTINE);
    if (step_now()) {
        OBJECT(AR4)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        process_return(c);
        return;
    }
    looks_towards(c);
    if (!LEAVE) process_sleep(AR2, 0x8C0D9220u, 1);
}
PORT(8c0d9220, 1300) { looks_there(c); }
#define SEES_HAND 0x8C0D8BE0u
PORT(8c0d8be0, 60000) {
    static const struct { float side, ahead, height; uint32_t frames; } views[] = {
        [1] = {0.5f, 0.0f, -0.4f, 60}, [2] = {0.5f, 2.0f, -1.9f, 40}, [4] = {0.5f, 0.0f, -2.0f, 51},
        [7] = {0.5f, 0.0f, -0.5f, 120}, [8] = {0.0f, 0.0f, -2.0f, 120}, [9] = {0.0f, 0.0f, -1.3f, 50}};
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        director_begins();
        arrow_between(c);
        if (LEAVE) return;
        arrow_goes(0.5f, -1.4f);
        process_start_as_this(0x8C0D9000u);
        process_sleep(40, SEES_HAND, 1);
        return;
    case 3: process_sleep(20, SEES_HAND, 4); return;
    case 5: process_sleep(171, SEES_HAND, 6); return;
    case 6:
        OBJECT(AR4)->velocity = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        AR0 = AR5;
        F3 = 1.0f;
        F4 = 0.0f;
        place_from(c);
        if (LEAVE) return;
        OBJECT(AR4)->position = (struct vector){F3, F0 = -1.7f, F4};
        process_sleep(40, SEES_HAND, 7);
        return;
    default:
        if (step > 9) {
            ends();
            return;
        }
        F3 = views[step].side;
        F4 = views[step].ahead;
        F5 = views[step].height;
        AR2 = views[step].frames;
        process_call(c, looks_there, SEES_HAND, step + 1);
    }
}
PORT(8c0d9000, 60000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: camera_along(c, 0x000C863F, 0.016f, 0x8C0D9000u, 1); return;
    case 1: camera_along(c, 0x000C864C, 0.08f, 0x8C0D9000u, 2); return;
    case 2: process_sleep(140, 0x8C0D9000u, 3); return;
    case 3: camera_along(c, 0x000C866B, 0.02f, 0x8C0D9000u, 4); return;
    default: ends();
    }
}

/* ---- Shinnok himself ---------------------------------------------------------------------------------------------------- */

PORT(8c0d6ca0, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_start_as_this(SEES_HAND);
        process_start_as_this(0x8C0D77A0u);
        hangings_rise(c);
        if (LEAVE) return;
        F6 = 1.4f;
        AR6 = AR5;
        comes_near();
        process_sleep(16, 0x8C0D6CA0u, 1);
        return;
    }
    hangings_back(c);
    if (LEAVE) return;
    process_start_as_this(0x8C0D7540u);
    director_again();
    process_start_as_this(0x8C0D7300u);
    R0 = 92;
    scene_sound(c);
    if (LEAVE) return;
    AR6 = AR5;
    do_script(c, 0x8C321594u);
}
static void winner_gone(kr_ctx *c, uint32_t then) {
    spend(ROUTINE);
    OBJECT(AR5)->flags = R0 = OBJECT(AR5)->flags | HIDDEN;
    do_script(c, then);
}
PORT(8c0d6de0, 90000) { winner_gone(c, 0x8C3215A4u); }
PORT(8c0d7120, 90000) { winner_gone(c, 0x8C321660u); }
static void comes_back(kr_ctx *c) {
    spend(ROUTINE);
    process_start_as_this(0x8C0D7300u);
    do_script(c, 0x8C3215B0u);
}
PORT(8c0d6ec0, 90000) { comes_back(c); }
PORT(8c0d6e40, 90000) {
    spend(ROUTINE);
    if (step_now()) comes_back(c);
    else process_sleep(565, 0x8C0D6E40u, 1);
}
PORT(8c0d6f00, 90000) {                            /* he leaps out of the ground */
    spend(ROUTINE);
    struct object *he = OBJECT(AR6);
    he->frame = 19;
    he->flags &= ~(uint32_t)HIDDEN;
    he->fall = 0.01f;
    he->velocity.y = F0 = -0.15f;
    process_start_as_this(0x8C0D7260u);
    process_start_as_this(0x8C0D71A0u);
    do_script(c, 0x8C3215C0u);
}
PORT(8c0d6fa0, 90000) {
    spend(ROUTINE);
    if (step_now()) {
        do_script(c, 0x8C3215CCu);
        return;
    }
    AR4 = 0x0014D21F;
    F6 = 0.05f;
    process_call(c, changes_on_ground_by, 0x8C0D6FA0u, 1);
}
PORT(8c0d71a0, 1000) {                             /* and lands */
    (void)c;
    spend(ROUTINE);
    if (step_now()) spend(ROUTINE);
    struct object *he = OBJECT(AR6);
    F0 = he->fall;
    if (F0 != 0.0f) {
        he->velocity.y = F0 = he->velocity.y + he->fall;
        F0 = he->position.y - he->ground;
        if (F0 > 0.0f) {
            he->velocity.y = 0.0f;
            he->fall = 0.0f;
            he->position.y = F0 = he->ground;
        }
    }
    process_sleep(1, 0x8C0D71A0u, 1);
}
PORT(8c0d7260, 100000) {
    spend(ROUTINE);
    if (step_now()) {
        F0 = OBJECT(AR6)->fall;
        if (F0 == 0.0f) {
            R0 = 71;
            scene_sound(c);
            if (!LEAVE) ends();
            return;
        }
        spend(23);
    }
    process_sleep(1, 0x8C0D7260u, 1);
}
PORT(8c0d70a0, 100000) {
    spend(ROUTINE);
    director_again();
    process_start_as_this(0x8C0D7300u);
    R0 = 92;
    scene_sound(c);
    if (LEAVE) return;
    AR6 = AR5;
    do_script(c, 0x8C321650u);
}
PORT(8c0d7180, 100) {
    spend(ROUTINE);
    process_return(c);
}
static void spark_at_hand(kr_ctx *c) {             /* his right one */
    spend(ROUTINE);
    if (!places(c)) return;
    ref ar6 = AR6;
    if (!object_from_script(c, 0x00165766)) {
        if (!LEAVE) AR6 = ar6;
        return;
    }
    AR6 = ar6;
    object_show(list_7174, AR0);
    motion_with(R0 = 10);
    OBJECT(AR0)->position = MOTION(AR1)->place;
    OBJECT(AR0)->angles.z = F0 = random_float(full_turn);
}
PORT(8c0d7400, 90000) { spark_at_hand(c); }
PORT(8c0d7300, 100000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: process_sleep(5, 0x8C0D7300u, 1); return;
    case 1:
        R0 = 76;
        scene_sound(c);
        if (LEAVE) return;
        AR6 = AR5;
        AR4 = 40;
        break;
    default:
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(22);
    }
    spark_at_hand(c);
    if (!LEAVE) process_sleep(1, 0x8C0D7300u, 2);
}

/* ---- the hand ----------------------------------------------------------------------------------------------------------- */

static float before_winner(kr_ctx *c) {            /* (R3, R4) is 1.4 metres before him */
    AR0 = AR5;
    F3 = 1.4f;
    F4 = 0.0f;
    place_from(c);
    return F3;
}
PORT(8c0d7540, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        process_sleep(65, 0x8C0D7540u, 1);
        return;
    }
    AR1 = 0x0015B6B9;
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        ends();
        return;
    }
    AR6 = AR0;
    object_draw_solid();
    object_show_world(c, AR0);
    if (LEAVE) return;
    process_start_as_this(0x8C0D8400u);
    before_winner(c);
    if (LEAVE) return;
    struct object *hand = OBJECT(AR6);
    const struct object *winner = OBJECT(AR5);
    hand->position = (struct vector){F3, winner->ground, F4};
    hand->kind = THE_HAND;
    hand->angles.y = winner->angles.y;
    R1 = winner->flags & MIRRORED;
    hand->flags = R0 = (hand->flags & ~(uint32_t)MIRRORED) | R1 | 0x81000;
    hand->light = effect_light;
    do_script(c, 0x8C3215DCu);
}
/* It waits a while, 23 rounds of a script each time. */
static void hand_waits(kr_ctx *c) { script(c, 0x8C3215F0u); }
PORT(8c0d7740, 90000) { hand_waits(c); }
PORT(8c0d7720, 90000) {
    spend(ROUTINE);
    AR5 = 22;
    hand_waits(c);
}
PORT(8c0d7760, 90000) {
    spend(ROUTINE);
    if ((int32_t)--AR5 >= 0) hand_waits(c);
    else do_script(c, 0x8C321600u);
}
/* The light. It is where the line through the hand's first two parts meets the ground. */
static void meets_ground(kr_ctx *c) {              /* R1 and R2 */
    spend(ROUTINE);
    if (!places(c)) return;
    motion_with(R0 = 1);
    AR2 = AR1;
    motion_with(R0 = 2);
    const struct vector *first = &MOTION(AR2)->place, *second = &MOTION(AR1)->place;
    F1 = first->y - second->y;
    F0 = -second->y;
    F3 = divide_of(F0, F1);
    F1 = F3 * (first->x - second->x) + second->x;
    F0 = second->z;
    F2 = F3 * (first->z - second->z) + F0;
}
PORT(8c0d8860, 60000) { meets_ground(c); }
PORT(8c0d8740, 90000) {
    spend(ROUTINE);
    if (!step_now()) {
        director_begins();
        AR4 = 500;
    } else {
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(54);
    }
    meets_ground(c);
    if (LEAVE) return;
    for (AR0 = 0;; spend(26)) {
        R0 = SHAFT;
        next_in_7174();
        if (FLAGS & ZERO) break;
        OBJECT(AR0)->position.x = F1;
        OBJECT(AR0)->position.z = F2;
    }
    process_sleep(1, 0x8C0D8740u, 1);
}
static void shaft_made(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = 0x001628D1;
    port_call(c, 0x8C0685E0u);                     /* an object from a model */
    if (LEAVE || FLAGS & ZERO) return;
    object_show(list_7174, AR0);
    struct object *shaft = OBJECT(AR0);
    shaft->angles.y = within_turn(OBJECT(AR4)->angles.y + 4.712389f);
    shaft->kind = SHAFT;
    shaft->position.y = F0 = -0.03f;
    AR5 = AR0;
    AR6 = AR5;
    AR0 = shaft->parts;
    part_add_motion(AR0);
    motion_set_script(AR1, R0 = 0x000C85FA);
    AR0 = AR6;
    object_number_parts(AR0);
}
PORT(8c0d84c0, 60000) { shaft_made(c); }
PORT(8c0d8400, 90000) {
    spend(ROUTINE);
    director_begins();
    process_start_as_this(0x8C0D8740u);
    process_start_as_this(0x8C0D8600u);
    shaft_made(c);
    if (LEAVE) return;
    glow(0x808080);
    AR0 = OBJECT(AR6)->parts;
    many(2);
    ends();
}
PORT(8c0d8600, 100000) {                             /* it hums */
    static const struct { uint8_t sound, frames; } hums[] = {{73, 125}, {74, 189}, {74, 189}, {75, 0}};
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 3) step = 3;
    R0 = hums[step].sound;
    scene_sound(c);
    if (LEAVE) return;
    if (step < 3) process_sleep(hums[step].frames, 0x8C0D8600u, step + 1);
    else ends();
}

/* ---- the one whose head it takes ---------------------------------------------------------------------------------------- */

#define TAKEN 0x8C0D77A0u
PORT(8c0d77a0, 90000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        director_begins();
        process_sleep(71, TAKEN, 1);
        return;
    case 1:
        process_start_as_this(0x8C0D8980u);
        process_sleep(100, TAKEN, 2);
        return;
    case 2:
        AR6 = AR4;
        process_call(c, faces_him, TAKEN, 3);
        return;
    case 3:
        AR4 = 0x0014D207;
        process_call(c, changes_on_ground, TAKEN, 4);
        return;
    default:
        before_winner(c);
        if (LEAVE) return;
        OBJECT(AR4)->position.x = F3;
        OBJECT(AR4)->position.z = F4;
        AR6 = AR4;
        do_script(c, 0x8C32160Cu);
    }
}
PORT(8c0d79c0, 90000) {
    spend(ROUTINE);
    ref he = SELF->local[FIRST];
    OBJECT(he)->flags = R0 = OBJECT(he)->flags | 0x1000;
    first_is_no_fighter();
    do_script(c, 0x8C32161Cu);
}
static void he_struggles(kr_ctx *c) { script(c, 0x8C321628u); }
PORT(8c0d7a80, 90000) { he_struggles(c); }
PORT(8c0d7a60, 90000) {
    spend(ROUTINE);
    AR5 = 22;
    he_struggles(c);
}
PORT(8c0d7aa0, 90000) {
    spend(ROUTINE);
    if ((int32_t)--AR5 >= 0) he_struggles(c);
    else do_script(c, 0x8C321638u);
}
PORT(8c0d7ae0, 100000) {
    spend(ROUTINE);
    OBJECT(AR6)->frame = (int32_t)(R0 = 139);
    sound_1_or_2(c);
    if (!LEAVE) falls_down(c, 2, 5, 0x8C321644u);
}
#define CRUSHES 0x8C0D8980u
PORT(8c0d8980, 100000) {                             /* what can be heard: a list of sounds, each with the frames until the next */
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        director_begins();
        process_sleep(115, CRUSHES, 1);
        return;
    case 1:
        R0 = 11;
        first_speaks(c);
        if (LEAVE) return;
        controller_shakes(c, 2);
        if (LEAVE) return;
        AR6 = 0x000C8612;
        break;
    case 2: break;
    case 3:
        R0 = 43;
        scene_sound(c);
        if (!LEAVE) process_sleep(3, CRUSHES, 4);
        return;
    case 4:
        R0 = 42;
        scene_sound(c);
        if (!LEAVE) process_sleep(4, CRUSHES, 5);
        return;
    default:
        R0 = 43;
        scene_sound(c);
        if (!LEAVE) ends();
        return;
    }
    R0 = *VIEW(uint32_t, AR6++);
    if (R0) {
        scene_sound(c);
        if (LEAVE) return;
        AR2 = *VIEW(uint32_t, AR6++);
        process_sleep(AR2, CRUSHES, 2);
        return;
    }
    director_again();
    process_start_as_this(0x8C0D7B80u);
    R0 = 70;
    scene_sound(c);
    if (!LEAVE) process_sleep(5, CRUSHES, 3);
}

/* The head flies off, and bounces. */
PORT(8c0d7b80, 200000) {
    spend(ROUTINE);
    director_begins();
    AR6 = AR4;
    process_start_as_this(0x8C0D8180u);
    process_start_as_this(0x8C0D7E40u);
    controller_shakes(c, 4);
    if (LEAVE || !places(c)) return;
    part_hides_with(HEAD);
    part_and_motion_with(R0 = HEAD);
    ref motion = AR1;
    AR1 = VIEW(struct part, AR0)->mesh;
    port_call(c, 0x8C0685E0u);                     /* an object from a model */
    if (LEAVE) return;
    AR1 = motion;
    if (FLAGS & ZERO) {
        ends();
        return;
    }
    object_show_world(c, AR0);
    if (LEAVE) return;
    OBJECT(AR0)->angles.x = OBJECT(AR6)->angles.x; /* three times in the original, which will have meant all three (guess) */
    R1 = OBJECT(AR6)->flags & MIRRORED;
    OBJECT(AR0)->flags = R0 = (OBJECT(AR0)->flags & ~(uint32_t)MIRRORED) | R1;
    AR6 = AR0;
    neck_of();
    AR0 = OBJECT(AR6)->parts;
    PART(AR0)->position.y = 0.0f;
    struct object *head = OBJECT(AR6);
    head->position = MOTION(AR1)->place;
    head->kind = HIS_HEAD;
    head->fall = 0.008f;
    head->velocity.y = -0.205f;
    head->spin = (struct vector){0.4f, -0.18f, -0.7f};
    F0 = -0.7f;
    director_again();
    AR0 = AR5;
    F3 = 0.0037f;
    F4 = -0.012f;
    place_from(c);
    if (LEAVE) return;
    F3 = F3 - OBJECT(AR0)->position.x;
    F4 = F4 - OBJECT(AR0)->position.z;
    head->velocity.x = F3;
    head->velocity.z = F4;
    ends();
}
PORT(8c0d8180, 100000) {
    spend(ROUTINE);
    step_now();
    for (AR0 = 0;;) {
        R0 = HIS_HEAD;
        next_in_world();
        if (FLAGS & ZERO) break;
        struct object *head = OBJECT(AR0);
        F1 = head->fall;
        if (F1 == 0.0f) {
            spend(31);
            continue;
        }
        head->velocity.y = F1 = head->velocity.y + head->fall;
        int above = 0.0f > F1;
        if (!above) {
            F0 = head->position.y;
            above = 0.0f > F0;
        }
        if (above) {
            drips_often(c);
            if (LEAVE) return;
            spend(216);
            continue;
        }
        head->position.y = F0 = 0.0f;
        if (F1 > 0.05f) {
            head->velocity.y = F1 = -0.45f * F1;
            sound_66_to_69(c);
            if (LEAVE) return;
            stack_push(AR0);
            shake(R4 = 7);
            AR0 = stack_pop();
            head->velocity.x = head->velocity.x * 0.8f;
            head->velocity.z = head->velocity.z * 0.8f;
            head->spin.x = -head->spin.x;
            head->spin.y = head->spin.y * -0.9f;
            head->spin.z = F0 = head->spin.z * -1.1f;
            spend(125);
            continue;
        }
        head->velocity = head->spin = (struct vector){0.0f, 0.0f, 0.0f};
        head->fall = 0.0f;
        head->position.y = -0.08f;
        R0 = 23;
        scene_sound(c);
        if (LEAVE) return;
        controller_shakes(c, 1);
        if (LEAVE) return;
        R0 = kr_f_bits(head->position.x);
        R1 = kr_f_bits(head->position.z);
        flat_pool(c);
        if (LEAVE) return;
        spend(216);
    }
    process_sleep(1, 0x8C0D8180u, 1);
}

/* His neck bleeds, and his hands. */
static void neck_fast(kr_ctx *c) {
    spend(ROUTINE);
    if (!places(c)) return;
    R3 = HEAD;
    R0 = NECK;
    drop_fast_between(c);
}
PORT(8c0d8040, 90000) { neck_fast(c); }
static void drops_from(kr_ctx *c, uint32_t part) {
    spend(2 * ROUTINE);
    R0 = part;
    stack_push(R0);
    if (!places(c)) return;
    R0 = stack_pop();
    R3 = HEAD;
    drop_between(c);
}
PORT(8c0d8100, 90000) {
    spend(ROUTINE);
    stack_push(R0);
    if (!places(c)) return;
    R0 = stack_pop();
    R3 = HEAD;
    drop_between(c);
}
PORT(8c0d80a0, 90000) { drops_from(c, NECK); }
PORT(8c0d80c0, 90000) { drops_from(c, 9); }
PORT(8c0d80e0, 90000) { drops_from(c, 10); }
#define ALL_BLEEDS 0x8C0D7E40u
PORT(8c0d7e40, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now(), next = step + 1;
    switch (step) {
    case 0:
        director_begins();
        process_start_as_this(0x8C10A720u);
        AR6 = AR4;
        AR4 = 10;
        break;
    case 1:
        not_busy();
        if (FLAGS & ZERO) {
            drops_from(c, 9);
            if (LEAVE) return;
            drops_from(c, 10);
        }
        break;
    case 2:
        if ((int32_t)--AR4 >= 0) {
            spend(70);
            step = 0;
            next = 1;
            break;
        }
        AR4 = 60;
        step = 7;
        break;
    case 3:
    case 4:
        drops_from(c, NECK);
        next = 5;
        break;
    case 5: neck_fast(c); break;
    case 6: drops_from(c, 10); break;
    default:
        if ((int32_t)--AR4 < 0) {
            ends();
            return;
        }
        spend(78);
        step = 7;
    }
    if (LEAVE) return;
    if (!step) {
        drops_from(c, NECK);
        if (LEAVE) return;
        not_busy();
        if (FLAGS & ZERO) neck_fast(c);
    } else if (step == 7) {
        not_busy();
        next = 3;
        if (FLAGS & ZERO) {
            drops_from(c, 9);
            next = 4;
        }
    }
    if (!LEAVE) process_sleep(1, ALL_BLEEDS, next);
}
