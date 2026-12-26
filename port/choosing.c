/* Choosing the characters: a board with twenty portraits in four rows and four boxes below them, and a frame for each
 * player. The enhancements stand at the routines that show the frames, take the steps and confirm a choice.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {                                             /* processes */
    CAMERA_COMES = 0x8C1525E0u, TIME_UP_1 = 0x8C152A80u, TIME_UP_2 = 0x8C152BE0u, FRAME_BLINKS = 0x8C153440u,
    FIRST_CONFIRMS = 0x8C154F60u, FIRST_SETTLES = 0x8C1551E0u, SECOND_CONFIRMS = 0x8C1553A0u, SECOND_SETTLES = 0x8C155620u,
    NAME_IS_SAID = 0x8C1557E0u, FRAME_FLASHES = 0x8C1559C0u, AT_RANDOM = 0x8C155EA0u, IN_TURN = 0x8C156340u,
    BOARD_GOES_SOON = 0x8C1565A0u, COMES_IN = 0x8C156B00u, SLOWS_DOWN = 0x8C156C40u, STANDS = 0x8C156CE0u,
    GOES_OUT = 0x8C157820u, CHOOSES_WEAPON = 0x8C156E00u, WEAPONS_COME_IN = 0x8C157420u, WEAPONS_SLOW_DOWN = 0x8C157560u,
    WEAPONS_STAND = 0x8C157600u, WEAPONS_GO_OUT = 0x8C1576E0u,
};
enum {                                             /* and their ids */
    STEP = 17, CONFIRMS_1 = 21, CONFIRMS_2, BLINKS_1 = 559, BLINKS_2, TURNS_1 = 568, TURNS_2, RANDOM_1 = 573, RANDOM_2, IN_TURN_1 = 578,
    IN_TURN_2, SAYS_NAME = 592, WEAPON_1 = 768, WEAPON_2,
};
enum {                                             /* kinds of objects */
    BOARD = 6, FRAME_1, FRAME_2, TILES_1 = 602, TILES_2, NEXT_FRAME_1 = 614, NEXT_FRAME_2, WEAPONS_1 = 768, WEAPONS_2,
};

/* The places a frame can be at: 1 to 20 are characters, and the boxes follow. */
enum { ROW = 5, CHARACTERS = 20, RANDOM_ONE, ALL_IN_TURN, HIDDEN_ONE, A_WEAPON };

struct chooser {                                   /* a player. Most of it is the addresses of variables */
    ref place;                                     /* 00: where his frame is */
    uint32_t chooses;                              /* 04: a routine: carry while he does */
    ref step_sound;                                /* 08 */
    ref human;                                     /* 0C: whether he plays */
    ref not_yet;                                   /* 10: a bit for each character (guess: that he has not played) */
    ref state;                                     /* 14: CHOOSING, CHOSEN or CHOOSING_WEAPON */
    ref hidden;                                    /* 18: he has been to the box for hidden characters */
    ref in_turn;                                   /* 1C: the character that he had last when he plays all in turn, or 0 */
    ref frames[8];                                 /* 20: his frame, four times two pictures between which it blinks */
    ref is_second;                                 /* 40: he chooses the second of a pair */
    ref has_weapon;                                /* 44: he has chosen a weapon */
    ref unknown48;
};
_Static_assert(sizeof(struct chooser) == 19 * 4, "a chooser is 19 words");
#define the_choosers   GLOBAL(ref, 0x8C335784u)    /* the first word of a list of the two */
#define CHOOSER(r)     VIEW(struct chooser, r)
struct portrait { uint32_t character; ref name; uint32_t unknown[3]; };
#define the_portraits  GLOBAL(ref, 0x8C335788u)    /* in the order of their places */

enum { CHOOSING, CHOSEN, CHOOSING_WEAPON };
#define place_1        GLOBAL(uint32_t, 0x8C3361C0u)
#define place_2        GLOBAL(uint32_t, 0x8C3361C4u)
#define state_1        GLOBAL(uint32_t, 0x8C3361C8u)
#define state_2        GLOBAL(uint32_t, 0x8C3361CCu)
#define hidden_1       GLOBAL(uint32_t, 0x8C3361D8u)
#define hidden_2       GLOBAL(uint32_t, 0x8C3361DCu)
#define is_second_1    GLOBAL(uint32_t, 0x8C3361E0u)
#define is_second_2    GLOBAL(uint32_t, 0x8C3361E4u)
#define somebody_speaks GLOBAL(uint32_t, 0x8C3361E8u)      /* a name is being said */
#define seconds_left   GLOBAL(uint32_t, 0x8C3361ECu)
#define not_yet_1      GLOBAL(uint32_t, 0x8C336194u)
#define not_yet_2      GLOBAL(uint32_t, 0x8C336198u)
#define weapon_1       GLOBAL(uint32_t, 0x8C335764u)
#define weapon_2       GLOBAL(uint32_t, 0x8C335768u)
#define in_pairs       GLOBAL(uint32_t, 0x8C21F044u)
#define partner_1      GLOBAL(uint32_t, 0x8C3162B8u)
#define partner_2      GLOBAL(uint32_t, 0x8C3162C0u)
enum { PLAYS = 1, STILL_CHOOSES = 2 };             /* first_human and second_human */

#define SOUND(address) GLOBAL(int16_t, address)
enum { CHOSEN_1 = 0x8C31B628, CHOSEN_2 = 0x8C31B62C, JOINS = 0x8C31B634 };         /* sounds */

RECOMPILED(frames_show, 0x8C152D40u)               /* an enhancement stands here */
static const struct chooser *chooser(uint32_t which) {     /* AR1 */
    AR1 = the_choosers;
    AR1 = *VIEW(ref, AR1 + which);
    return CHOOSER(AR1);
}
static void into_world(void) { spend(ROUTINE); list_append(world_objects, AR0); }
static void press_over(kr_ctx *c, uint32_t confirms, uint32_t id, uint32_t sound) {     /* a box has chosen: now it is confirmed */
    process_start(confirms, id);
    play_sound(c, SOUND(sound));
}

/* ---- the board ---------------------------------------------------------------------------------------------------------- */

/* The camera comes nearer, fast at first. For process_call. */
static void camera_comes(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        AR6 = the_camera;
        OBJECT(AR6)->velocity.z = F0 = 5.2f;
        process_sleep(12, CAMERA_COMES, 1);
    } else if (step == 1) {
        OBJECT(AR6)->velocity.z = F0 = 2.6f;
        process_sleep(1, CAMERA_COMES, 2);
    } else if (step == 2) {
        F0 = OBJECT(AR6)->position.z;
        int near = F0 >= -18.0f;
        if (near) OBJECT(AR6)->velocity.z = F0 = 1.0f;
        else spend(19);
        process_sleep(1, CAMERA_COMES, near ? 3 : 2);
    } else {
        F0 = OBJECT(AR6)->position.z;
        if (F0 < -11.0f) {
            spend(29);
            process_sleep(1, CAMERA_COMES, 3);
            return;
        }
        OBJECT(AR6)->velocity.z = 0.0f;
        OBJECT(AR6)->position.z = -10.0f;
        R0 = 0;
        state_1 = state_2 = CHOOSING;
        process_return(c);
    }
}
PORT(8c1525e0, 8000) { camera_comes(c); }
PORT(8c152760, 48) {                               /* two who play both choose again */
    (void)c;
    spend(ROUTINE);
    both_are_players();
    if (!(FLAGS & CARRY)) return;
    R0 = first_human;
    if (R0 == PLAYS) first_human = R0 = STILL_CHOOSES;
    R1 = second_human;
    if (R1 == PLAYS) second_human = R0 = STILL_CHOOSES;
}
PORT(8c1527e0, 500000) {
    (void)c;
    spend(ROUTINE);
    scene_clear();
    AR0 = the_camera;
    struct object *camera = OBJECT(AR0);
    spend(ROUTINE);
    camera->angles = (struct vector){0.0f, 0.0f, 0.0f};
    camera->position = (struct vector){0.0f, 0.0f, -125.0f};
    R0 = 0;
    scene_is_plain();
    somebody_speaks = 0;
    state_1 = state_2 = CHOSEN;                    /* until the camera is there */
    is_second_1 = is_second_2 = hidden_1 = hidden_2 = 0;
    place_1 = 1;
    place_2 = R0 = 5;
}

/* The object AR1 goes to the place R0 on the board: that is where the board's part with this number is. */
static void put_at_place(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r2 = R2;
    ref ar1 = AR1, ar6 = AR6;
    object_find_kind(c, BOARD);
    if (LEAVE) return;
    AR6 = AR0;
    int box = R0 > CHARACTERS;
    if (box) R0 = R1 = R0 + 21;
    F2 = box ? -0.2f : 0.0f;
    AR0 = part_with(AR6, R0);
    const struct part *there = VIEW(struct part, AR0);
    struct object *it = OBJECT(ar1);
    it->position.x = F1 = there->position.x;
    it->position.y = F1 = there->position.y;
    it->position.z = F2;
    AR6 = ar6;
    AR1 = ar1;
    R2 = r2;
}
PORT(8c153320, 20200) { put_at_place(c); }

/* AR1: picture R1 of the frame of player R0, for the place where it is. */
static void frame_of(void) {
    enum { ON_PORTRAIT = 0, ON_BOX = 4, OF_SECOND = 2 };
    spend(ROUTINE);
    ref ar0 = AR0;
    const struct chooser *his = chooser(R0);
    int box = *VIEW(uint32_t, his->place) > CHARACTERS;
    R0 = *VIEW(uint32_t, his->is_second);
    uint32_t picture = (box ? ON_BOX : ON_PORTRAIT) + (R0 ? OF_SECOND : 0) + R1;
    AR1 = *VIEW(ref, AR1 + offsetof(struct chooser, frames) / 4u + picture);
    AR0 = ar0;
}
PORT(8c1531e0, 24) { (void)c; frame_of(); }

/* It blinks: its two pictures take turns. */
PORT(8c153440, 21000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    int first = step ? step != 1 : SELF->id == BLINKS_1;
    if (!step) R0 = SELF->id;
    if (step) spend(first ? 67 : 57);
    AR6 = step ? AR6 ^ 1 : 0;
    object_find_kind(c, first ? FRAME_1 : FRAME_2);
    if (LEAVE) return;
    if (FLAGS & ZERO) {
        process_end();
        return;
    }
    R0 = !first;
    R1 = AR6;
    AR0 = OBJECT(AR0)->parts;
    frame_of();
    PART(AR0)->mesh = AR1;
    process_sleep(4, FRAME_BLINKS, first ? 2 : 1);
}

/* While somebody chooses the first of a pair, a frame shows where he will choose the second. */
static int next_frame(kr_ctx *c, uint32_t which, uint32_t kind, uint32_t place) {
    object_find_kind(c, kind);
    if (LEAVE || !(FLAGS & ZERO)) return 0;
    AR0 = the_choosers;
    AR0 = *VIEW(ref, AR0 + which);
    AR1 = CHOOSER(AR0)->frames[2];
    if (!object_from_model(c) || FLAGS & ZERO) return 0;
    into_world();
    OBJECT(AR0)->kind = kind;
    AR1 = AR0;
    R0 = place;
    put_at_place(c);
    if (LEAVE) return 0;
    OBJECT(AR1)->position.z = F0 = 0.01f;
    return 1;
}
PORT(8c152f60, 60000) {
    spend(ROUTINE);
    R0 = in_pairs;
    if (in_pairs) R0 = is_second_1;
    if (in_pairs && !is_second_1) next_frame(c, 0, NEXT_FRAME_1, 2);
    else object_free_kind(c, NEXT_FRAME_1);
}
static void no_first_frame(kr_ctx *c) {
    spend(ROUTINE);
    object_free_kind(c, NEXT_FRAME_1);
}
PORT(8c153080, 38200) { no_first_frame(c); }
PORT(8c1530a0, 60000) {
    spend(ROUTINE);
    R0 = in_pairs;
    if (!in_pairs) {
        no_first_frame(c);
        return;
    }
    R0 = is_second_2;
    if (!is_second_2) next_frame(c, 1, NEXT_FRAME_2, 4);
    else object_free_kind(c, NEXT_FRAME_2);
}

PORT(8c153620, 200000) {
    enum { MODEL = 0x0015E2BF, SCRIPTS = 0x000CEC71, SELF_LIT = 0x10000 };
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1, ar6 = AR6;
    AR1 = MODEL;
    object_from_model(c);
    if (LEAVE) return;
    if (!(FLAGS & ZERO)) {
        object_number_parts(AR0);
        object_add_motions(AR0);
        AR1 = SCRIPTS;
        object_set_scripts();
        struct object *board = OBJECT(AR0);
        board->position = (struct vector){0.0f, 0.0f, 0.0f};
        board->kind = R0 = BOARD;
        object_show_world(c, AR0);
        if (LEAVE) return;
        R1 = SELF_LIT;
        board->flags = R0 = board->flags | SELF_LIT;
        AR2 = AR0;
        AR0 = effect_light;
        OBJECT(AR0)->position = (struct vector){1.0f, 0.0f, -0.5f};
        F0 = -0.5f;
        board->light = AR0;
        frames_show(c);
        if (LEAVE) return;
    }
    AR6 = ar6;
    AR1 = ar1;
    AR0 = ar0;
}

/* ---- from place to place --------------------------------------------------------------------------------------------------- */

/* Not every place is open: a list has a routine for some that tells, with carry. Carry is set here if place R0 is not. */
#define ASKS_FIRST 0x000CD633
static void is_closed(kr_ctx *c) {
    spend(ROUTINE);
    registers_push();
    int open = 0;
    AR0 = ASKS_FIRST;
    for (;; spend(25)) {
        R1 = *VIEW(uint32_t, AR0);
        AR0++;
        AR1 = *VIEW(uint32_t, AR0);
        AR0++;
        if ((int32_t)R1 < 0) open = 1;
        if (open || R1 == R0) break;
    }
    if (!open) {
        port_call(c, AR1);
        if (LEAVE) return;
        open = FLAGS & CARRY;
    }
    registers_pop();
    set_flag(CARRY, !open);
}
PORT(8c154380, 200) { is_closed(c); }
PORT(8c154460, 24) { (void)c; spend(ROUTINE); set_flag(CARRY, 0); }
PORT(8c154500, 24) { (void)c; spend(ROUTINE); set_flag(CARRY, 1); }
PORT(8c154520, 24) { (void)c; spend(ROUTINE); set_flag(CARRY, 1); }
PORT(8c154540, 24) { (void)c; spend(ROUTINE); set_flag(CARRY, 1); }
PORT(8c154480, 72) {                               /* all in turn: only for two players, and not for a pair's second */
    (void)c;
    spend(ROUTINE);
    both_are_players();
    int open = 0;
    if (FLAGS & CARRY) {
        R0 = in_pairs;
        if (in_pairs) {
            R0 = IR0;
            R0 = IR0 ? is_second_2 : is_second_1;
        }
        open = !R0;
    }
    set_flag(CARRY, open);
}

/* The place next to R0, or 0 if there is none. */
static uint32_t above(void) {
    if (R0 == 1 || R0 == 5) return RANDOM_ONE;
    if (R0 < 5) return R0 ? R0 + 19 : 0;
    return R0 <= CHARACTERS ? R0 - ROW : R0 <= A_WEAPON ? R0 - 4 : 0;
}
static uint32_t below(void) {
    return R0 == 16 || R0 > CHARACTERS ? 0 : R0 <= 15 ? R0 + ROW : R0 + 4;
}
static uint32_t to_the_left(void) {
    return R0 <= RANDOM_ONE && R0 % ROW == 1 ? 0 : R0 - 1;
}
static uint32_t to_the_right(void) {
    return R0 == A_WEAPON || (R0 && R0 <= CHARACTERS && R0 % ROW == 0) ? 0 : R0 + 1;
}
/* The frame of player IR0 goes to the next open place. */
static void frame_goes(kr_ctx *c, uint32_t (*next)(void), unsigned back) {
    spend(ROUTINE);
    const struct chooser *his = chooser(IR0);
    AR0 = his->chooses;
    port_call(c, AR0);
    if (LEAVE) return;
    if (FLAGS & CARRY) {
        AR0 = his->place;
        R0 = *VIEW(uint32_t, AR0);
        for (;; spend(back)) {
            int box_above = next == above && R0 >= 2 && R0 <= 4;
            uint32_t to = next();
            if (!to) break;
            R0 = to;
            is_closed(c);
            if (LEAVE) return;
            if (box_above) {                       /* the box above is asked for twice, and there is no other */
                if (FLAGS & CARRY) break;
                is_closed(c);
                if (LEAVE) return;
            }
            if (FLAGS & CARRY) continue;
            *EDIT(uint32_t, AR0) = R0;
            R1 = IR0;
            frames_show(c);
            if (LEAVE) return;
            R0 = his->step_sound;
            play_at(c);
            if (LEAVE) return;
            break;
        }
    }
    process_end();
}
PORT(8c153960, 400000) { frame_goes(c, above, 86); }
PORT(8c153ca0, 400000) { frame_goes(c, below, 42); }
PORT(8c153f80, 400000) { frame_goes(c, to_the_left, 23); }
/* 8C154328 is inside the return sequence of 8C154240. There is no second call to charge here. */
PORT(8c154240, 400000) { frame_goes(c, to_the_right, 23); }

/* ---- who still chooses ------------------------------------------------------------------------------------------------------- */

static void five_seconds_more(void) {
    spend(ROUTINE);
    R0 = seconds_left;
    if (R0 <= 8) seconds_left = R0 = R0 + 5;
}
PORT(8c1546e0, 24) { (void)c; five_seconds_more(); }
static void is_choosing(void) {                    /* carry: this screen is on */
    spend(ROUTINE);
    R0 = game_phase;
    set_flag(CARRY, game_phase == 3);
}
PORT(8c154720, 24) { (void)c; is_choosing(); }
static void player_joins(kr_ctx *c, uint32_t *human, uint32_t *state, uint32_t *matches) {
    spend(ROUTINE);
    is_choosing();
    if (!(FLAGS & CARRY)) return;
    R0 = *human;
    if (*human) return;
    R0 = *state;
    if (*state != CHOOSING) return;
    *human = STILL_CHOOSES;
    *matches = R0 = 0;
    frames_show(c);
    if (LEAVE) return;
    five_seconds_more();
    play_sound(c, SOUND(JOINS));
}
PORT(8c154560, 300000) { player_joins(c, &first_human, &state_1, &GLOBAL(uint32_t, 0x8C316250u)); }
PORT(8c154620, 300000) { player_joins(c, &second_human, &state_2, &GLOBAL(uint32_t, 0x8C316254u)); }

static void still_chooses(uint32_t human) {        /* carry */
    spend(ROUTINE);
    R0 = human;
    set_flag(CARRY, human == STILL_CHOOSES);
}
PORT(8c154840, 24) { (void)c; still_chooses(first_human); }
PORT(8c154880, 24) { (void)c; still_chooses(second_human); }
static int is_on(uint32_t id) {
    process_look_for(id);
    return (FLAGS & CARRY) != 0;
}
PORT(8c154760, 6200) {                             /* carry: everybody has chosen, and nothing more is said */
    (void)c;
    spend(ROUTINE);
    ref ar0 = AR0;
    int busy = 1;
    still_chooses(first_human);
    if (!(FLAGS & CARRY)) {
        still_chooses(second_human);
        busy = FLAGS & CARRY || is_on(CONFIRMS_1) || is_on(CONFIRMS_2) || is_on(SAYS_NAME);
    }
    set_flag(CARRY, !busy);
    AR0 = ar0;
}

/* When the time is up, the game presses the button for a player, every five frames for as long as it takes, unless something
 * is still going on for him. The boxes for hidden characters and for weapons do not end it, so the frame leaves them first. */
static int one_is_on(const uint16_t *ids, unsigned back) {
    for (int i = 0; i < 4; i++, back += 7) {
        if (!is_on(ids[i])) continue;
        spend(back);
        return 1;
    }
    return 0;
}
static void time_is_up(kr_ctx *c, uint32_t self, uint32_t place, uint32_t up, uint32_t presses, const uint16_t *ids, unsigned back) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        if (one_is_on(ids, back)) {
            process_sleep(5, self, 2);
            return;
        }
        spend(96);
    }
    if (step != 1) {
        R0 = place;
        if (place == HIDDEN_ONE || place == A_WEAPON) {
            process_start(up, STEP);
            process_sleep(1, self, 1);
            return;
        }
    }
    port_call(c, presses);                         /* enhancements stand at both */
    if (LEAVE) return;
    if (self == TIME_UP_1) R0 = in_pairs;
    if (self == TIME_UP_1 && !in_pairs) process_end();
    else process_sleep(5, self, 2);
}
PORT(8c152a80, 400000) {
    static const uint16_t ids[] = {CONFIRMS_1, RANDOM_1, IN_TURN_1, WEAPON_1};
    time_is_up(c, TIME_UP_1, place_1, 0x8C1537E0u, 0x8C1548C0u, ids, 27);
}
PORT(8c152be0, 400000) {
    static const uint16_t ids[] = {CONFIRMS_2, RANDOM_2, IN_TURN_2, WEAPON_2};
    time_is_up(c, TIME_UP_2, place_2, 0x8C1538A0u, 0x8C154B60u, ids, 33);
}

/* ---- a choice ------------------------------------------------------------------------------------------------------------------ */

/* The box for hidden characters: the frame stays as it is, and the next choice counts for one of them. */
PORT(8c154e00, 300000) {                           /* player R4 */
    spend(ROUTINE);
    ref ar1 = AR1, ar4 = AR4;
    uint32_t ir0 = IR0;
    IR0 = R4;
    const struct chooser *his = chooser(IR0);
    AR4 = his->hidden;
    R0 = *VIEW(uint32_t, AR4);
    if (!R0) {
        process_kill_all_of(IR0 ? BLINKS_2 : BLINKS_1);
        play_sound(c, SOUND(IR0 ? CHOSEN_2 : CHOSEN_1));
        *EDIT(uint32_t, AR4) = R0 = 1;
    }
    frames_show(c);
    if (LEAVE) return;
    IR0 = ir0;
    AR4 = ar4;
    AR1 = ar1;
}
PORT(8c155900, 24) {                               /* character R3 is one of those that player R0 has not had yet */
    (void)c;
    spend(ROUTINE);
    uint32_t r3 = R3;
    ref ar1 = AR1;
    IR0 = R0;
    AR1 = chooser(IR0)->not_yet;
    R0 = *VIEW(uint32_t, AR1);
    R3--;
    if ((int32_t)R3 >= 0) *EDIT(uint32_t, AR1) = R1 = kr_shld(1, R3) | R0;
    AR1 = ar1;
    R3 = r3;
}

/* The frame flashes: the object of the kind AR4 goes and comes back, eight times. For process_call. */
static void frame_flashes(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        AR0 = AR6;
        into_world();
        process_sleep(2, FRAME_FLASHES, 2);
        return;
    }
    if (step) {
        AR4--;
        if (!AR4) {
            R0 = AR5;
            find_kind(c);
            if (LEAVE) return;
            object_free(AR0);
            process_return(c);
            return;
        }
        spend(61);
    } else {
        R0 = AR4;
        AR4 = 8;
        AR5 = R0;
        find_kind(c);
        if (LEAVE) return;
        set_flag(ZERO, !AR0);
        if (!AR0) {
            process_return(c);
            return;
        }
        AR6 = AR0;
    }
    R0 = AR5;
    object_hide_of_kind(c);
    if (!LEAVE) process_sleep(2, FRAME_FLASHES, 1);
}
PORT(8c1559c0, 60000) { frame_flashes(c); }

/* The name of who has been chosen at place AR4, as soon as nobody else's is being said. */
PORT(8c1557e0, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        somebody_speaks = R0 = 0;
        process_end();
        return;
    }
    if (!step && (int32_t)--AR4 < 0) {
        process_end();
        return;
    }
    R0 = somebody_speaks;
    if (R0) {
        process_sleep(2, NAME_IS_SAID, 1);
        return;
    }
    somebody_speaks = R0 = 1;
    AR0 = the_portraits;
    AR4 = 5 * AR4;
    AR0 = AR4 + AR0;
    R0 = VIEW(struct portrait, AR0)->name;
    play_at(c);
    if (!LEAVE) process_sleep(50, NAME_IS_SAID, 2);
}
static void character_at(void) {                   /* R3: who is at the place R3 */
    spend(ROUTINE);
    ref ar0 = AR0;
    R3--;
    AR0 = the_portraits;
    R3 = 5 * R3;
    AR0 = R3 + AR0;
    R3 = VIEW(struct portrait, AR0)->character;
    AR0 = ar0;
}
PORT(8c155e20, 24) { (void)c; character_at(); }

/* What belongs to each player, for the routines that confirm his choice. */
struct side {
    uint32_t confirms, settles, confirm;           /* routines */
    uint32_t human, place, state, hidden, is_second, not_yet, partner;       /* variables */
    uint32_t frame, partner_place, other_turns, other_place;
};
static const struct side sides[2] = {
    {FIRST_CONFIRMS, FIRST_SETTLES, 0x8C155120u, 0x8C33619Cu, 0x8C3361C0u, 0x8C3361C8u, 0x8C3361D8u, 0x8C3361E0u, 0x8C336194u, 0x8C3162B8u,
     FRAME_1, 2, TURNS_2, 0x8C3361C4u},
    {SECOND_CONFIRMS, SECOND_SETTLES, 0x8C155560u, 0x8C3361A0u, 0x8C3361C4u, 0x8C3361CCu, 0x8C3361DCu, 0x8C3361E4u, 0x8C336198u, 0x8C3162C0u,
     FRAME_2, 4, TURNS_1, 0x8C3361C0u},
};
#define VARIABLE(address) GLOBAL(uint32_t, address)

/* One of a pair is chosen: now the other. */
static void choice_over(kr_ctx *c, const struct side *s) {
    spend(ROUTINE);
    R0 = in_pairs;
    if (in_pairs) {
        R0 = VARIABLE(s->is_second);
        if (!R0) {
            VARIABLE(s->is_second) = 1;
            VARIABLE(s->state) = CHOOSING;
            VARIABLE(s->hidden) = 0;
            VARIABLE(s->place) = s->partner_place;
            SELF->id = R0 = 0;
            frames_show(c);
            if (LEAVE) return;
        }
    }
    process_end();
}
PORT(8c155300, 100000) { choice_over(c, &sides[0]); }
PORT(8c155740, 100000) { choice_over(c, &sides[1]); }
static void settles(kr_ctx *c, const struct side *s) {
    spend(ROUTINE);
    if (!step_now()) {
        R2--;
        R1 = kr_shld(1, R2);
        VARIABLE(s->not_yet) = R0 = VARIABLE(s->not_yet) & R1;
        AR4 = s->frame;
        process_call(c, frame_flashes, s->settles, 1);
        return;
    }
    R0 = VARIABLE(s->hidden);
    if (!R0) {
        AR4 = VARIABLE(s->place);
        process_start(NAME_IS_SAID, SAYS_NAME);
    }
    choice_over(c, s);
}
PORT(8c1551e0, 110000) { settles(c, &sides[0]); }
PORT(8c155620, 110000) { settles(c, &sides[1]); }
static void who_it_is(kr_ctx *c, const struct side *s) {
    spend(ROUTINE);
    R3 = R2 = AR4;
    character_at();
    R0 = in_pairs;
    if (in_pairs) R0 = VARIABLE(s->is_second);
    if (in_pairs && R0) {
        VARIABLE(s->partner) = R3;
        settles(c, s);
    } else {
        port_go_on(c, s->confirm);                 /* an enhancement stands here */
    }
}
PORT(8c155080, 200000) { who_it_is(c, &sides[0]); }
PORT(8c1554c0, 200000) { who_it_is(c, &sides[1]); }
static void has_chosen(kr_ctx *c, const struct side *s) {
    spend(ROUTINE);
    VARIABLE(s->human) = R0 = PLAYS;
    who_it_is(c, s);
}
PORT(8c155040, 200000) { has_chosen(c, &sides[0]); }
PORT(8c155480, 200000) { has_chosen(c, &sides[1]); }
static void confirms(kr_ctx *c, const struct side *s) {
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = VARIABLE(s->place);
        if (is_on(s->other_turns) && AR4 == VARIABLE(s->other_place)) {        /* the other one looks at his costumes there */
            process_sleep(1, s->confirms, 1);
            return;
        }
    }
    R0 = in_pairs;
    if (in_pairs) R0 = VARIABLE(s->is_second);
    if (in_pairs && !R0) who_it_is(c, s);
    else has_chosen(c, s);
}
PORT(8c154f60, 200000) { confirms(c, &sides[0]); }
PORT(8c1553a0, 200000) { confirms(c, &sides[1]); }

/* ---- the box that chooses at random -------------------------------------------------------------------------------------- */

/* The frame runs over the board on a way that ends at the one who was drawn, slower and slower. Ways and waits are lists. */
#define WAYS  0x000CD7B4
#define WAITS 0x000CD7C9
static void first_is_drawn(kr_ctx *c) {
    spend(ROUTINE);
    press_over(c, FIRST_CONFIRMS, CONFIRMS_1, CHOSEN_1);
    process_end();
}
PORT(8c1561e0, 100000) { first_is_drawn(c); }
static void is_drawn(kr_ctx *c) {
    spend(ROUTINE);
    R0 = SELF->local[1];
    *EDIT(uint32_t, AR5) = R0;
    process_kill_all_of(BLINKS_2);                 /* whoever it is */
    frames_show(c);
    if (LEAVE) return;
    R0 = SELF->local[0];
    if (!R0) {
        first_is_drawn(c);
        return;
    }
    press_over(c, SECOND_CONFIRMS, CONFIRMS_2, CHOSEN_2);
    process_end();
}
PORT(8c156120, 200000) { is_drawn(c); }
PORT(8c155ea0, 300000) {                           /* for player AR4 */
    spend(ROUTINE);
    if (step_now()) {
        registers_back();
        IR1++;
        spend(125);
    } else {
        SELF->local[0] = AR4;
        IR0 = SELF->local[0];
        for (;; spend(74)) {
            for (;; spend(23)) {
                R0 = CHARACTERS;
                random_below(R0);
                R0++;
                is_closed(c);
                if (LEAVE) return;
                if (!(FLAGS & CARRY)) break;
            }
            R1 = R0;
            const struct chooser *his = chooser(IR0);
            AR5 = his->place;
            R0 = CHOSEN;
            AR0 = his->state;
            *EDIT(uint32_t, AR0) = CHOSEN;
            IR1 = 0;
            AR0 = R1 + WAYS;
            AR6 = *VIEW(ref, AR0);
            if (AR6) {
                AR3 = WAITS;
                R0 = his->step_sound;
                SELF->local[2] = R0;
                break;
            }
        }
    }
    R0 = *VIEW(uint32_t, AR6 + IR1);
    if (!R0) {
        is_drawn(c);
        return;
    }
    SELF->local[1] = R0;
    *EDIT(uint32_t, AR5) = R0;
    frames_show(c);
    if (LEAVE) return;
    R0 = SELF->local[2];
    stack_push(AR1);
    play_at(c);
    if (LEAVE) return;
    AR1 = stack_pop();
    AR2 = *VIEW(uint32_t, AR3 + IR1);
    registers_aside();
    process_sleep(AR2, AT_RANDOM, 1);
}

/* ---- boards that come in ---------------------------------------------------------------------------------------------------- */

/* Both boxes at the right show a board of their own: it flies in from the side, slows down and stands. */
struct board {
    uint32_t comes_in, slows_down, stands, kind;
    float speed;
};
static const struct board tiles = {COMES_IN, SLOWS_DOWN, STANDS, TILES_1, 5.0f};
static const struct board weapons = {WEAPONS_COME_IN, WEAPONS_SLOW_DOWN, WEAPONS_STAND, WEAPONS_1, 4.5f};
static void board_stands(kr_ctx *c, const struct board *b) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    OBJECT(AR6)->velocity.x = F0 = 0.0f;
    process_sleep(20, b->stands, 1);
}
PORT(8c156ce0, 9000) { board_stands(c, &tiles); }
PORT(8c157600, 9000) { board_stands(c, &weapons); }
static void board_slows_down(kr_ctx *c, const struct board *b) {         /* the second player's, which comes from the right */
    spend(ROUTINE);
    if (step_now()) {
        OBJECT(AR6)->velocity.x = F0 = OBJECT(AR6)->velocity.x + 0.25f;
        if (!(0.0f > F0)) {
            board_stands(c, b);
            return;
        }
        spend(28);
    }
    process_sleep(1, b->slows_down, 1);
}
PORT(8c156c40, 9000) { board_slows_down(c, &tiles); }
PORT(8c157560, 9000) { board_slows_down(c, &weapons); }
static void board_comes_in(kr_ctx *c, const struct board *b) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        OBJECT(AR6)->position.x = F2;
        OBJECT(AR6)->position.y = F0 = 0.0f;
        AR0 = AR6;
        show_flat(list_7178, AR0, 0xA2);
        process_sleep(28, b->comes_in, 1);
        return;
    }
    if (step == 1) {
        R0 = AR4;
        if (AR4) {
            board_slows_down(c, b);
            return;
        }
    } else {
        OBJECT(AR6)->velocity.x = F0 = OBJECT(AR6)->velocity.x - 0.25f;
        if (!(F0 > 0.0f)) {
            board_stands(c, b);
            return;
        }
        spend(41);
    }
    process_sleep(1, b->comes_in, 2);
}
PORT(8c156b00, 9000) { board_comes_in(c, &tiles); }
PORT(8c157420, 9000) { board_comes_in(c, &weapons); }
static void from_the_right(kr_ctx *c, const struct board *b) {
    spend(ROUTINE);
    F2 = 258.0f;
    OBJECT(AR6)->kind = b->kind + 1;
    OBJECT(AR6)->velocity.x = F0 = -b->speed;
    board_comes_in(c, b);
}
PORT(8c156aa0, 9000) { from_the_right(c, &tiles); }
PORT(8c1573c0, 9000) { from_the_right(c, &weapons); }
static void from_his_side(kr_ctx *c, const struct board *b) {            /* player AR4 */
    spend(ROUTINE);
    if (AR4) {
        from_the_right(c, b);
        return;
    }
    F2 = -270.0f;
    OBJECT(AR6)->kind = b->kind;
    OBJECT(AR6)->velocity.x = F0 = b->speed;
    board_comes_in(c, b);
}
PORT(8c156a20, 9000) { from_his_side(c, &tiles); }
PORT(8c157340, 9000) { from_his_side(c, &weapons); }

/* And out again. */
static void board_goes_out(kr_ctx *c, uint32_t self, uint32_t kind) {
    spend(ROUTINE);
    if (step_now()) {
        AR0 = AR6;
        object_free(AR0);
    } else {
        R0 = AR4;
        object_find_kind(c, AR4 ? kind + 1 : kind);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            OBJECT(AR0)->velocity.x = F0 = AR4 ? 5.0f : -5.0f;
            AR6 = AR0;
            process_sleep(38, self, 1);
            return;
        }
    }
    process_return(c);
}
static void no_board(kr_ctx *c) {                  /* there was no room for all of it */
    spend(ROUTINE);
    AR0 = AR6;
    object_free(AR0);
    process_return(c);
}
PORT(8c156d80, 20000) { no_board(c); }
PORT(8c1576a0, 20000) { no_board(c); }

/* An object with one part, its background: AR3 is that one, and the others hang from it. 0 if there was no room. */
static int board_begin(kr_ctx *c, ref background) {
    object_create();
    if (FLAGS & ZERO) {
        process_return(c);
        return 0;
    }
    AR6 = AR0;
    AR1 = background;
    part_from_mesh(AR1);
    if (FLAGS & ZERO) {
        no_board(c);
        return 0;
    }
    PART(AR0)->number = AR2;
    AR2++;
    OBJECT(AR6)->parts = AR0;
    PART(AR0)->siblings.next = AR6;
    AR3 = AR0;
    return 1;
}
static int part_hung(kr_ctx *c, ref mesh, float x, float y, float z) {
    AR1 = mesh;
    part_from_mesh(AR1);
    if (FLAGS & ZERO) {
        no_board(c);
        return 0;
    }
    PART(AR0)->number = AR2;
    AR2++;
    AR1 = AR3;
    list_prepend(AR1, AR0);
    PART(AR0)->position = (struct vector){x, y, z};
    return 1;
}

/* All in turn: a tile for each that he has had. The last one is lit up. */
static void last_tile(kr_ctx *c) {
    enum { MESH = 0x0015EA5F };
    spend(ROUTINE);
    AR1 = MESH;
    part_from_mesh(AR1);
    if (!(FLAGS & ZERO)) {
        PART(AR0)->number = AR2;
        AR1 = AR3;
        list_prepend(AR1, AR0);
        PART(AR0)->position = (struct vector){8.0f, 8.0f, 0.002f};
        F0 = 0.002f;
        AR0 = AR6;
        if (object_number_parts(AR0) && object_add_motions(AR0)) {
            R0 = AR2;
            motion_with(R0);
            MOTION(AR1)->shade = 128;
            MOTION(AR1)->draw = R0 = 0x8C167BA0u;          /* part_shade */
        }
    }
    from_his_side(c, &tiles);
}
PORT(8c1568e0, 90000) { last_tile(c); }
static void tiles_come(kr_ctx *c) {                /* player AR4. For process_call */
    enum { BACKGROUND = 0x0015EA87, TILE = 0x0015EA57, LINES = 4 };
    spend(ROUTINE);
    AR2 = 1;
    IR0 = AR4;
    AR5 = chooser(IR0)->in_turn;
    R4 = *VIEW(uint32_t, AR5);
    if (!board_begin(c, BACKGROUND)) return;
    F2 = -48.0f;
    F3 = -30.0f;
    for (R5 = LINES;; spend(89)) {
        for (R6 = ROW;; spend(76)) {
            if (!part_hung(c, TILE, F2, F3, -0.01f)) return;
            F2 = F2 + 25.0f;
            if (!--R4) {
                last_tile(c);
                return;
            }
            if (!--R6) break;
        }
        F2 = -48.0f;
        F3 = F3 + 25.0f;
        if (!--R5) break;
    }
    last_tile(c);
}
PORT(8c1566a0, 200000) { tiles_come(c); }

/* Weapons: twenty of them, and a frame at the one chosen last. */
#define weapon_frame_1 GLOBAL(ref, 0x8C335774u)    /* the part */
#define weapon_frame_2 GLOBAL(ref, 0x8C335778u)
static void weapons_come(kr_ctx *c) {
    enum { BACKGROUND = 0x0015EA8F, FRAME = 0x0015EA67, OTHER_FRAME = 0x0015EA7F };
    spend(ROUTINE);
    AR2 = 1;
    IR0 = AR4;
    chooser(IR0);
    if (!board_begin(c, BACKGROUND)) return;
    F2 = AR4 ? -64.0f - 7.0f : -64.0f;
    F3 = -39.0f;
    R4 = AR4 ? weapon_2 : weapon_1;
    R5 = 4;
    R6 = ROW;
    AR1 = AR4 ? OTHER_FRAME : FRAME;
    part_from_mesh(AR1);
    if (FLAGS & ZERO) {
        no_board(c);
        return;
    }
    if (AR4) weapon_frame_2 = AR0;
    else weapon_frame_1 = AR0;
    PART(AR0)->number = AR2;
    AR2++;
    AR1 = AR3;
    list_prepend(AR1, AR0);
    PART(AR0)->position = (struct vector){F2, F3, -0.05f};
    from_his_side(c, &weapons);
}
PORT(8c157100, 90000) { weapons_come(c); }

/* ---- the box for all in turn --------------------------------------------------------------------------------------------------- */

static void nobody_yet(void) {                     /* both start with the first */
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C3361A8u) = GLOBAL(uint32_t, 0x8C3361ACu) = R0 = 0;
}
PORT(8c156240, 24) { (void)c; nobody_yet(); }
PORT(8c156dc0, 24) { (void)c; nobody_yet(); }
static void tiles_go(kr_ctx *c) { board_goes_out(c, GOES_OUT, TILES_1); }
static void weapons_go(kr_ctx *c) { board_goes_out(c, WEAPONS_GO_OUT, WEAPONS_1); }
PORT(8c157820, 30000) { tiles_go(c); }
PORT(8c1576e0, 30000) { weapons_go(c); }
static void board_goes_soon(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) process_sleep(30, BOARD_GOES_SOON, 1);
    else if (step == 1) process_call(c, tiles_go, BOARD_GOES_SOON, 2);
    else process_end();
}
PORT(8c1565a0, 40000) { board_goes_soon(c); }
static void first_in_turn(kr_ctx *c) {
    spend(ROUTINE);
    process_kill_all_of(BLINKS_1);
    frames_show(c);
    if (LEAVE) return;
    press_over(c, FIRST_CONFIRMS, CONFIRMS_1, CHOSEN_1);
    board_goes_soon(c);
}
PORT(8c156520, 200000) { first_in_turn(c); }
static void in_turn(kr_ctx *c);
static void next_in_turn(kr_ctx *c) {              /* R0 is the one before */
    spend(ROUTINE);
    if (++R0 > CHARACTERS) R0 = 1;
    in_turn(c);
}
static void in_turn(kr_ctx *c) {                   /* R0, unless that place is closed */
    spend(ROUTINE);
    if (!step_now()) {
        is_closed(c);
        if (LEAVE) return;
        if (FLAGS & CARRY) {
            next_in_turn(c);
            return;
        }
        *EDIT(uint32_t, AR5) = R0;
        R0 = CHOSEN;
        AR0 = CHOOSER(AR1)->state;
        *EDIT(uint32_t, AR0) = CHOSEN;
        registers_aside();
        process_call(c, tiles_come, IN_TURN, 1);
        return;
    }
    registers_back();
    AR5 = CHOOSER(AR1)->in_turn;
    R1 = *VIEW(uint32_t, AR5);
    AR5 = CHOOSER(AR1)->place;
    *EDIT(uint32_t, AR5) = R1;
    R0 = AR4;
    if (!AR4) {
        first_in_turn(c);
        return;
    }
    process_kill_all_of(BLINKS_2);
    frames_show(c);
    if (LEAVE) return;
    press_over(c, SECOND_CONFIRMS, CONFIRMS_2, CHOSEN_2);
    board_goes_soon(c);
}
PORT(8c156300, 300000) { next_in_turn(c); }
PORT(8c156340, 300000) { in_turn(c); }
PORT(8c156280, 300000) {                           /* player AR4 */
    spend(ROUTINE);
    IR0 = AR4;
    AR5 = chooser(IR0)->in_turn;
    R0 = *VIEW(uint32_t, AR5);
    next_in_turn(c);
}

/* ---- the box for weapons ---------------------------------------------------------------------------------------------------------- */

#define chosen_weapon_1 GLOBAL(uint32_t, 0x8C3361F0u)      /* weapon_1 counts */
#define chosen_weapon_2 GLOBAL(uint32_t, 0x8C3361F4u)
#define WEAPON_PLACES   0x8C3358F0u                /* where each is on the board */
PORT(8c156e00, 100000) {                           /* player AR4. The frame goes with his choice until he presses again */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        IR0 = AR4;
        AR1 = the_choosers;
        R0 = 1;
        registers_aside();
        process_call(c, weapons_come, CHOOSES_WEAPON, 1);
        return;
    }
    if (step == 1) {
        registers_back();
    } else if (step == 2) {
        R4 = AR4 ? weapon_2 : weapon_1;
        AR0 = AR4 ? weapon_frame_2 : weapon_frame_1;
        const float *there = port_view(WEAPON_PLACES + 8 * R4);
        F2 = there[0];
        F3 = there[1];
        if (AR4) F2 = F2 - 7.0f;
        PART(AR0)->position.x = F2;
        PART(AR0)->position.y = F3;
        if ((AR4 ? chosen_weapon_2 : chosen_weapon_1) == 1) {
            process_call(c, weapons_go, CHOOSES_WEAPON, 3);
            return;
        }
        spend(AR4 ? 125 : 104);
    } else {
        R0 = 0;
        if (AR4) state_2 = CHOOSING;
        else state_1 = CHOOSING;
        process_end();
        return;
    }
    process_sleep(1, CHOOSES_WEAPON, 2);
}
