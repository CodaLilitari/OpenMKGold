/* What stands at the top of the screen during a fight: the bars for health and running, the names, the clock, who has won
 * how often, and a warning for somebody who has hardly any health left.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {                                             /* kinds of objects */
    CLOCK = 34, PLATE_1, PLATE_2, WINS_1, WINS_2, FRAME, NAME_1 = 43, NAME_2, JOIN_1 = 562, JOIN_2, ROUND_MARK = 573,
};
enum { JOIN_BLINKS = 0x8C10F040u, BARS_MOVE = 0x8C10F820u, WARNING_BLINKS = 0x8C10FD20u };      /* processes */

#define clock_left     GLOBAL(int32_t, 0x8C328920u)
#define players_joined GLOBAL(uint32_t, 0x8C328924u)       /* set when the words for one who may join are to go */
#define endurance      GLOBAL(uint32_t, 0x8C3377A8u)
#define demonstration  GLOBAL(uint32_t, 0x8C3377C0u)       /* the computer plays both (guess) */
#define streak_1       GLOBAL(uint32_t, 0x8C316250u)       /* how many matches each has won in a row */
#define streak_2       GLOBAL(uint32_t, 0x8C316254u)
#define rounds_1       GLOBAL(uint32_t, 0x8C31626Cu)       /* and rounds in this one, */
#define rounds_2       GLOBAL(uint32_t, 0x8C316270u)
#define rounds_to_win  GLOBAL(uint32_t, 0x8C3369A0u)       /* of so many */

/* A flat object from the mesh AR1: 0, with zero set, if there was no room. */
int flat_from_mesh(kr_ctx *c) {
    port_call(c, 0x8C0689E0u);                     /* an enhancement stands here */
    return !LEAVE && !(FLAGS & ZERO);
}
static void put(kr_ctx *c, float x, float y, uint32_t kind) {
    (void)c;
    struct object *it = OBJECT(AR0);
    it->position.x = x;
    it->position.y = y;
    it->kind = R0 = kind;
    show_flat(list_7178, AR0, 0xA2);
}

/* ---- numbers ------------------------------------------------------------------------------------------------------ */

static void number_at(kr_ctx *c, uint32_t font, uint32_t kind, float x, float y) {
    put_aside_for_text();
    R1 = font;
    R2 = kind;
    F3 = x;
    F4 = y;
    R6 = 2;
    number_from_left(c);
    if (!LEAVE) take_back_after_text();
}

void clock_show(kr_ctx *c) {
    spend(ROUTINE);
    for (;;) {
        object_free_kind(c, CLOCK);
        object_find_kind(c, CLOCK);
        if (FLAGS & ZERO) break;
        spend(11);
    }
    R0 = clock_left < 0 ? 0 : (uint32_t)clock_left;
    number_at(c, 2, CLOCK, -13.0f, -110.0f);
}
PORT(8c10e9e0, 120000) { clock_show(c); }

/* Beside each name there is how many matches he has won in a row, or for the computer that somebody may join. */
static void may_join(kr_ctx *c, uint32_t kind, float x) {
    object_free_kind(c, kind);
    AR1 = REF(0x8C5729CCu);
    if (!flat_from_mesh(c)) return;
    put(c, x, -115.0f, kind);
    players_joined = R0 = 0;
    process_replace(JOIN_BLINKS, 603);
}
static void streak_of_first(kr_ctx *c) {
    spend(ROUTINE);
    R0 = first_human;
    if (!first_human) {
        may_join(c, JOIN_1, -145.0f);
        return;
    }
    object_free_kind(c, PLATE_1);
    object_free_kind(c, WINS_1);
    AR1 = REF(0x8C5729ACu);
    if (!flat_from_mesh(c)) return;
    put(c, -170.0f, -115.0f, PLATE_1);
    R0 = streak_1;
    number_at(c, 3, WINS_1, -146.0f, -109.0f);
}
PORT(8c10eb20, 150000) { streak_of_first(c); }
static void streak_of_second(kr_ctx *c) {
    spend(ROUTINE);
    R0 = second_human;
    if (!second_human) {
        may_join(c, JOIN_2, 145.0f);
        return;
    }
    object_free_kind(c, PLATE_2);
    object_free_kind(c, WINS_2);
    AR1 = REF(0x8C5729ACu);
    if (!flat_from_mesh(c)) return;
    put(c, 145.0f, -115.0f, PLATE_2);
    R0 = streak_2;
    float x = 170.0f;
    if (streak_2 > 99) {                           /* three digits need more room */
        object_find_kind(c, PLATE_2);
        F0 = OBJECT(AR0)->position.x - 9.0f;
        OBJECT(AR0)->position.x = F0;
        R0 = streak_2;
        x = 161.0f;
    }
    number_at(c, 3, WINS_2, x, -109.0f);
}
PORT(8c10ed00, 170000) { streak_of_second(c); }
void streaks_show(kr_ctx *c) {
    spend(ROUTINE);
    if (demonstration) return;
    if (!endurance || first_human) {
        streak_of_first(c);
        if (LEAVE) return;
    }
    if (!endurance || second_human) streak_of_second(c);
}
PORT(8c10eaa0, 320000) { streaks_show(c); }

/* The winner of the match has one more, if a player is at his controls. */
enum { MOST_WINS = 999 };
void winner_has_one_more(kr_ctx *c) {
    spend(ROUTINE);
    ref ar0 = AR0;
    find_winner();
    if (R0 == rounds_to_win) {
        int first = AR2 == fighter_1;
        R0 = first ? first_human : second_human;
        if (R0) {
            AR0 = first ? REF(0x8C316250u) : REF(0x8C316254u);
            uint32_t *streak = EDIT(uint32_t, AR0);
            R0 = *streak + 1;
            if (R0 < MOST_WINS) {
                *streak = R0;
                streaks_show(c);
                if (LEAVE) return;
            }
        }
    }
    AR0 = ar0;
}
PORT(8c10ef40, 320000) { winner_has_one_more(c); }

/* The words for one who may join come and go, until the match is over (the process 144) or he has joined. */
PORT(8c10f040, 330000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step) {
        R0 = players_joined;
        if (players_joined) {
            R0 = SELF->id = 0;
            streaks_show(c);
            if (!LEAVE) process_end();
            return;
        }
        for (unsigned second = 0; second < 2; second++) {
            AR0 = second ? AR5 : AR4;
            set_flag(ZERO, !AR0);
            if (!AR0) continue;
            if (step == 1) object_hide(AR0);
            else show_flat(list_7178, AR0, 0xA2);
        }
        if (step == 1) {
            process_sleep(10, JOIN_BLINKS, 2);
            return;
        }
        if (AR5) {
            process_look_for(144);
            if (FLAGS & CARRY) {
                AR0 = AR4;
                object_free(AR0);
                AR0 = AR5;
                object_free(AR0);
                process_end();
                return;
            }
        }
        spend(240);
    }
    object_find_kind(c, JOIN_1);
    AR4 = AR0;
    object_find_kind(c, JOIN_2);
    AR5 = AR0;
    process_sleep(10, JOIN_BLINKS, 1);
}

/* ---- names and rounds ----------------------------------------------------------------------------------------------- */

#define NAME_MESHES REF(0x8C3285FCu)               /* one for each character, or -1 */
#define screen_scale GLOBAL(float, 0x8C2F71D4u)
struct flat_mesh { uint32_t unknown[3]; float width; };

/* The names of the two under their bars. Quan Chi's stands two lines lower. */
static int name_mesh(uint32_t character) {
    AR0 = NAME_MESHES;
    IR0 = character;
    AR1 = *VIEW(uint32_t, NAME_MESHES + character);
    if (AR1 == 0xFFFFFFFFu) return 0;
    AR1 = (ref)((int32_t)AR1 >> 2);
    return 1;
}
static void name_put(kr_ctx *c, float x, uint32_t kind) {
    (void)c;
    struct object *it = OBJECT(AR0);
    it->position.x = F0 = x;
    it->position.y = F0 = -99.0f;
    it->kind = R0 = kind;
    if (IR0 == QUAN_CHI) it->position.y = F0 = -97.0f;
    show_flat(list_717c, AR0, 0xA2);
}
static void names_write(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r1 = R1, ar1 = AR1, ir0 = IR0;
    AR0 = NAME_MESHES;
    IR0 = character_1;
    int go_on = character_1 <= 23;
    if (go_on && name_mesh(character_1)) {
        port_call_at(c, 0x8C0689E0u, 0x8C10F386u);
        if (LEAVE) return;
        go_on = !(FLAGS & ZERO);
        if (go_on) name_put(c, -188.0f, NAME_1);
    }
    if (go_on && name_mesh(character_2)) {
        F1 = screen_scale * VIEW(struct flat_mesh, AR1)->width;
        port_call_at(c, 0x8C0689E0u, 0x8C10F41Eu);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) name_put(c, 188.0f - F1, NAME_2);
    }
    IR0 = ir0;
    AR1 = ar1;
    R1 = r1;
}
PORT(8c10f300, 100000) { names_write(c); }
PORT(8c10f2c0, 180000) {
    spend(ROUTINE);
    object_free_kind(c, NAME_1);
    object_free_kind(c, NAME_2);
    names_write(c);
}

/* A mark for each round that somebody has won. */
static int marks(kr_ctx *c, uint32_t won, float x, float by) {
    R3 = won;
    if (!won || won > rounds_to_win) return 1;
    F2 = x;
    for (;;) {
        AR1 = REF(0x8C5729ECu);
        if (!flat_from_mesh(c)) return 0;
        put(c, F2, -84.0f, ROUND_MARK);
        F2 = F2 + by;
        if (!--R3) return 1;
        spend(49);
    }
}
void rounds_show(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r2 = R2, r3 = R3;
    for (;;) {
        object_free_kind(c, ROUND_MARK);
        object_find_kind(c, ROUND_MARK);
        if (FLAGS & ZERO) break;
        spend(9);
    }
    if (marks(c, rounds_1, -185.0f, 18.0f)) marks(c, rounds_2, 185.0f, -18.0f);
    if (LEAVE) return;
    R3 = r3;
    R2 = r2;
}
PORT(8c10f520, 400000) { rounds_show(c); }

/* ---- the bars -------------------------------------------------------------------------------------------------------- */

/* A bar is a mesh whose two corners on one side move. A corner is a word, with x in its lower half. */
struct bar {
    uint32_t shown, meant;                         /* addresses: how full it looks, and how full it is to be */
    uint32_t upper, lower;                         /* addresses of the corners */
    uint32_t upper_empty, lower_empty;             /* where they are when it is empty */
    float length;
    uint32_t least;                                /* the lower corner goes this far at most: the end is slanted */
    float step;                                    /* how much it changes every frame */
    uint32_t leftwards;
};
enum { ALL_BARS = 4 };
#define THE_BARS REF(0x8C3286A8u)                  /* the addresses of the four: health of the two, running of the two */

/* What the bar AR1 is to show stays between 0 and 1. For the 1 the game writes a whole number, which is next to nothing as a
 * float; but nobody has more. */
static void bar_limits(void) {
    spend(ROUTINE);
    ref meant = HALVED(VIEW(struct bar, AR1)->meant);
    F0 = *VIEW(float, meant);
    if (!(F0 > 0.0f)) *EDIT(float, meant) = F0 = 0.0f;
    if (F0 > 1.0f) *EDIT(uint32_t, meant) = R0 = 1;
}
PORT(8c10ff80, 24) { (void)c; bar_limits(); }

/* Somebody is in danger: the warning AR6 begins. */
#define in_danger (&GLOBAL(uint32_t, 0x8C328918u))         /* it has been given for each of the two */
struct warning { float x, y; uint32_t kind; };
static void warning_begins(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    process_start(WARNING_BLINKS, 611);
    AR0 = ar0;
}
PORT(8c10fcc0, 8000) { (void)c; warning_begins(); }
static void warn(void) {
    spend(ROUTINE);
    uint32_t flags = FLAGS, r0 = R0, r3 = R3, r4 = R4, ar0 = AR0, ar6 = AR6;
    for (unsigned second = 0; second < 2; second++) {
        F0 = second ? health_2 : health_1;
        if (F0 == 0.0f || !(0.05f > F0)) continue;
        R0 = in_danger[second];
        if (R0) continue;
        AR6 = second ? REF(0x8C32869Cu) : REF(0x8C328690u);
        warning_begins();
        in_danger[second] = R0 = 1;
    }
    AR6 = ar6;
    AR0 = ar0;
    R4 = r4;
    R3 = r3;
    R0 = r0;
    FLAGS = flags;
}
PORT(8c10fb20, 16100) { (void)c; warn(); }
PORT(8c10fd20, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    int again;
    if (step == 0) {
        play_from_list(c, SOUNDS_2, 89);
        if (LEAVE) return;
        AR1 = REF(0x8C57254Cu);
        again = flat_from_mesh(c);
        if (LEAVE) return;
        if (again) {
            const struct warning *here = VIEW(struct warning, AR6);
            OBJECT(AR0)->position.x = here->x;
            OBJECT(AR0)->position.y = here->y + 2.0f;
            show_flat(list_7178, AR0, 0xA2);
            OBJECT(AR0)->kind = R0 = here->kind;
            AR4 = REF(0x8C57254Cu);
            AR5 = REF(0x8C57256Cu);
            AR2 = 12;
            AR3 = OBJECT(AR0)->parts;
        }
    } else {
        registers_back();
        if (step == 1) {
            PART(AR3)->mesh = AR4;
            registers_aside();
            process_sleep(2, WARNING_BLINKS, 2);
            return;
        }
        again = --AR2 != 0;
        if (again) spend(87);
    }
    if (again) {
        PART(AR3)->mesh = AR5;
        registers_aside();
        process_sleep(2, WARNING_BLINKS, 1);
        return;
    }
    R0 = VIEW(struct warning, AR6)->kind;
    find_kind(c);
    object_free(AR0);
    process_end();
}

/* Every frame each bar goes one step towards what it is to show, as long as the frames of the bars are there. */
PORT(8c10f820, 70000) {
    spend(ROUTINE);
    if (step_now()) {
        object_find_kind(c, FRAME);
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        spend(304);
    }
    for (RC = ALL_BARS - 1;;) {
        AR0 = THE_BARS;
        IR0 = RC;
        AR1 = HALVED(VIEW(uint32_t, THE_BARS)[IR0]);
        bar_limits();
        const struct bar *bar = VIEW(struct bar, AR1);
        AR0 = HALVED(bar->shown);
        float shown = F0 = *VIEW(float, AR0);
        AR0 = HALVED(bar->meant);
        float meant = *VIEW(float, AR0);
        if (shown != meant) {
            F1 = bar->step;
            if (meant > shown) {
                F0 = shown + F1;
                if (F0 > meant) {
                    spend(99);
                    F0 = meant;
                }
            } else {
                F0 = shown - F1;
                warn();
                if (LEAVE) return;
                AR0 = HALVED(bar->meant);
                if (meant > F0) {
                    spend(99);
                    F0 = meant;
                }
            }
            AR0 = HALVED(bar->shown);
            *EDIT(float, AR0) = F0;
            int32_t long_now = (int32_t)(bar->length * F0);
            R1 = (uint32_t)long_now;
            R2 = 0;
            R0 = bar->leftwards ? bar->upper_empty - R1 : bar->upper_empty + R1;
            AR0 = HALVED(bar->upper);
            *EDIT(uint32_t, AR0) = R0;
            if (R1 >= bar->least) R1 = bar->least;
            R0 = bar->leftwards ? bar->lower_empty - R1 : bar->lower_empty + R1;
            AR0 = HALVED(bar->lower);
            *EDIT(uint32_t, AR0) = R0;
        }
        if ((int32_t)--RC < 0) break;
        spend(267);
    }
    process_sleep(1, BARS_MOVE, 1);
}

/* The four bars' own objects. */
struct bar_model { uint32_t model, kind; };
static void bars_make(kr_ctx *c) {
    spend(ROUTINE);
    AR2 = REF(0x8C328758u);
    R3 = ALL_BARS;
    for (;;) {
        const struct bar_model *it = VIEW(struct bar_model, AR2);
        AR1 = HALVED(it->model);
        AR2++;
        port_call(c, 0x8C0685E0u);                 /* an object from a model */
        if (LEAVE || FLAGS & ZERO) return;
        AR1 = it->kind;
        AR2++;
        OBJECT(AR0)->kind = AR1;
        show_flat(list_7178, AR0, 0xA2);
        if (LEAVE || !--R3) return;
        spend(49);
    }
}
PORT(8c110000, 130000) { bars_make(c); }
struct corner { uint32_t where, is; };
static void bars_begin(kr_ctx *c) {
    spend(ROUTINE);
    AR2 = REF(0x8C328778u);
    for (RC = 15;; spend(29)) {
        const struct corner *corner = VIEW(struct corner, AR2);
        AR1 = corner->is;
        AR0 = HALVED(corner->where);
        AR2 += 2;
        *EDIT(uint32_t, AR0) = AR1;
        if ((int32_t)--RC < 0) break;
    }
    bars_make(c);
    if (LEAVE) return;
    float *shown = &GLOBAL(float, 0x8C328928u);
    for (int i = 0; i < ALL_BARS; i++) shown[i] = 0.0f;
    F0 = 1.0f;
    if (!endurance) health_1 = health_2 = 1.0f;
    run_meter_1 = run_meter_2 = F0;
    in_danger[0] = in_danger[1] = R0 = 0;
    process_start_once(BARS_MOVE, 545);
}
PORT(8c10f700, 150000) { bars_begin(c); }

/* Everything for a new round. AR0 is a list of the frames: a model, whether it is mirrored, its kind and its place. */
static void frames_make(kr_ctx *c) {
    spend(ROUTINE);
    for (;;) {
        R5 = *VIEW(uint32_t, AR0);
        AR0++;
        R5 = (uint32_t)((int32_t)R5 >> 2);
        if (!R5) break;
        R4 = *VIEW(uint32_t, AR0);
        AR0++;
        ref list = AR0;
        AR1 = R5;
        object_from_model_numbered(c);
        if (LEAVE) return;
        AR0 = list;
        if (FLAGS & ZERO) goto done;
        AR0 = AR6;
        show_flat(list_7178, AR0, 0xA2);
        AR0 = list;
        if (R4) {
            spend(ROUTINE);
            R0 = OBJECT(AR6)->flags |= MIRRORED;
        }
        const uint32_t *it = VIEW(uint32_t, AR0);
        struct object *frame = OBJECT(AR6);
        frame->kind = it[0];
        frame->position = *VIEW(struct vector, AR0 + 1);
        R0 = it[3];
        AR0 += 4;
        spend(130);
    }
    clock_show(c);
    if (LEAVE) return;
    streaks_show(c);
    if (LEAVE) return;
    bars_begin(c);
    if (LEAVE) return;
    names_write(c);
    if (LEAVE) return;
    rounds_show(c);
    if (LEAVE) return;
done:
    AR0 = stack_pop();                             /* the original has the two the wrong way round */
    AR6 = stack_pop();
}
PORT(8c10e800, 1500000) { frames_make(c); }
enum { FRAMES_OF_A_ROUND = 99 };
PORT(8c10e7a0, 1500000) {
    spend(ROUTINE);
    stack_push(AR0);
    stack_push(AR6);
    clock_left = (int32_t)(R0 = FRAMES_OF_A_ROUND);
    AR0 = REF(0x8C32865Cu);
    frames_make(c);
}
