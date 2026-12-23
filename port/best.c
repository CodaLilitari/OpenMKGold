/* The list of those who have won most matches in a row, and how one of them enters his initials: a wheel of 40 letters
 * turns, and each that he takes stands below it.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { ENTERS = 0x8C0DAC40u, TIME_FOR_IT = 0x8C0DAE20u, LETTER_IS_SAID = 0x8C0DB760u, WHEEL_TURNS = 0x8C0DBA40u };    /* processes */
enum { PICTURE = 31, WHEEL = 624, INITIAL = 625 };         /* kinds of objects: the last and the two after it */

struct entry { uint32_t letters[3], matches; };
enum { ENTRIES = 15 };
#define THE_BEST     REF(0x8C322148u)              /* ENTRIES of them, the one with most matches first */
#define FIRST_LIST   REF(0x8C321E00u)              /* what it is at the start: three letters to a word, then the matches */
#define LETTERS      REF(0x8C321F00u)              /* what each place on the wheel stands for */
#define LETTER_MODELS REF(0x8C321D1Cu)
#define VOICES       REF(0x8C321FA0u)
enum { PLACES = 40, NOTHING = 39, TAKES_BACK = 39 };

#define initials   REF(0x8C322238u)                /* the three, each as a place on the wheel */
#define chosen     GLOBAL(uint32_t, 0x8C322244u)   /* the place that is in front */
#define the_wheel  GLOBAL(ref, 0x8C322248u)
#define taken      GLOBAL(int32_t, 0x8C32225Cu)    /* how many he has */
#define it_is_over GLOBAL(uint32_t, 0x8C322260u)
#define who_enters GLOBAL(uint32_t, 0x8C322264u)   /* 0 or 1 */

/* ---- the list ------------------------------------------------------------------------------------------------------- */

/* Where the arcade program packs four small numbers into a word, Gold gives each a word of its own. */
static void number_get(void) { spend(ROUTINE); R0 = *VIEW(uint32_t, AR2) & 0xFF; }
PORT(8c10e760, 24) { (void)c; number_get(); }
static void number_put(void) { spend(ROUTINE); *EDIT(uint32_t, AR2) = R2; }
PORT(8c10e720, 24) { (void)c; number_put(); }

/* Would R0 matches be enough for it? Carry. */
void is_among_best(void) {
    spend(ROUTINE);
    R1 = R0;
    AR2 = THE_BEST + 4 * ENTRIES - 1;
    number_get();
    set_flag(CARRY, R1 >= R0);
}
PORT(8c0dbe20, 48) { (void)c; is_among_best(); }

void best_begin(void) {
    spend(ROUTINE);
    uint32_t r1 = R1, r2 = R2, r3 = R3, r4 = R4;
    ref ar0 = AR0, ar2 = AR2;
    AR0 = FIRST_LIST;
    AR2 = THE_BEST;
    R4 = 0xFF;
    for (R1 = ENTRIES;;) {
        R0 = *VIEW(uint32_t, AR0);
        AR0++;
        for (R3 = 3;;) {
            R2 = R4 & R0;
            number_put();
            R0 = (uint32_t)((int32_t)R0 >> 8);
            AR2++;
            if (!--R3) break;
            spend(24);
        }
        R2 = *VIEW(uint32_t, AR0);
        AR0++;
        number_put();
        AR2++;
        if (!--R1) break;
        spend(61);
    }
    AR2 = ar2;
    AR0 = ar0;
    R4 = r4;
    R3 = r3;
    R2 = r2;
    R1 = r1;
}
PORT(8c0dc500, 4000) { (void)c; best_begin(); }
PORT(8c0a8400, 4000) { (void)c; spend(ROUTINE); best_begin(); }

/* If it holds something that is no letter, it is begun again. */
static void best_checked(void) {
    spend(ROUTINE);
    uint32_t r2 = R2;
    ref ar2 = AR2;
    AR2 = THE_BEST;
    for (R1 = ENTRIES; R1; R1--) {
        if (R1 != ENTRIES) spend(34);
        for (R2 = 3; R2; R2--) {
            if (R2 != 3) spend(26);
            number_get();
            if (R0 == 123 || R0 == 124) goto done;
            if (R0 <= 31 || (R0 > 95 && R0 != 125)) {
                best_begin();
                goto done;
            }
            AR2++;
        }
        AR2++;
    }
done:
    AR2 = ar2;
    R2 = r2;
}
PORT(8c0dc0c0, 6000) { (void)c; best_checked(); }

/* Some words of three letters are not for this list. They become others. */
#define NOT_THESE REF(0x8C32203Cu)
#define BUT_THESE REF(0x8C322124u)
static void initials_harmless(void) {
    spend(ROUTINE);
    AR0 = NOT_THESE;
    AR1 = initials;
    for (;; spend(94)) {
        const uint32_t *bad = VIEW(uint32_t, AR0);
        uint32_t *his = EDIT(uint32_t, AR1);
        R0 = bad[0];
        if (!R0) return;
        if (bad[0] == his[0] && (R0 = bad[1]) == his[1] && (R0 = bad[2]) == his[2]) {
            random_below(R0 = 3);
            R0 = 3 * R0;
            AR0 = R0 + BUT_THESE;
            const uint32_t *other = VIEW(uint32_t, AR0);
            for (int i = 0; i < 3; i++) his[i] = R0 = other[i];
            AR0 += 2;
            return;
        }
        AR0 += 3;
    }
}
PORT(8c0dc1c0, 3000) { (void)c; initials_harmless(); }

/* He gets his place on the list, and those behind him move down. */
static void joins_the_best(void) {
    spend(ROUTINE);
    R0 = who_enters;
    if (!R0) R3 = GLOBAL(uint32_t, 0x8C316250u);
    if (R0) R3 = GLOBAL(uint32_t, 0x8C316254u);
    if (!R3) return;
    initials_harmless();
    AR2 = THE_BEST + 4 * ENTRIES - 1;
    R6 = ENTRIES;
    R5 = 0;
    for (;; spend(21)) {
        number_get();
        if (!(R3 >= R0)) break;
        AR2 -= 4;
        R5++;
        if (!--R6) break;
    }
    if (!R5) return;
    AR2 = THE_BEST + 4 * ENTRIES - 1;
    while (--R5) {
        AR2 -= 4;
        for (R4 = 4;;) {
            number_get();
            R2 = R0;
            AR2 += 4;
            number_put();
            AR2 -= 5;
            if (!--R4) break;
            spend(40);
        }
        AR2 += 4;
        spend(52);
    }
    R4 = 4;
    R2 = R3;
    number_put();
    R4--;
    AR0 = initials + 2;
    AR1 = LETTERS;
    for (;;) {
        IR0 = *VIEW(uint32_t, AR0);
        AR0--;
        R2 = VIEW(uint32_t, AR1)[(int32_t)IR0];
        AR2--;
        number_put();
        if (!--R4) break;
        spend(31);
    }
}
PORT(8c0dbea0, 12000) { (void)c; joins_the_best(); }

/* The place of the letter R0 on the wheel. */
static void place_of(void) {
    spend(ROUTINE);
    R2 = 0;
    for (AR0 = LETTERS;; spend(17)) {
        R1 = *VIEW(uint32_t, AR0);
        AR0++;
        if (R1 == R0) break;
        R2++;
    }
    R0 = R2;
}
PORT(8c0dc480, 1000) { (void)c; place_of(); }
PORT(8c0dc3c0, 3000) {
    (void)c;
    spend(ROUTINE);
    AR4 = initials;
    for (IR0 = 0;;) {
        R0 = VIEW(uint32_t, AR4)[IR0];
        int32_t letter = (int32_t)R0;
        if (letter < 0 || (letter > 95 && !(letter >= 123 && letter <= 125))) R0 = 0;
        place_of();
        EDIT(uint32_t, AR4)[IR0] = R0;
        if (++IR0 > 2) break;
        spend(44);
    }
}

/* ---- what one sees ----------------------------------------------------------------------------------------------------- */

static int from_model(kr_ctx *c, ref model) {
    AR1 = model;
    port_call(c, 0x8C0685E0u);                     /* an enhancement stands here */
    return !LEAVE && !(FLAGS & ZERO);
}
/* The letters he has so far. */
static void initials_show(kr_ctx *c) {
    spend(ROUTINE);
    for (uint32_t kind = INITIAL; kind < INITIAL + 3; kind++) object_free_kind(c, kind);
    AR4 = initials;
    AR2 = LETTER_MODELS;
    for (R2 = 2;;) {
        int32_t place = (int32_t)(IR0 = *VIEW(uint32_t, AR4));
        AR4++;
        if (place <= 0) IR0 = 0;
        else if (place > PLACES) IR0 = PLACES;
        if (!from_model(c, VIEW(uint32_t, AR2)[IR0])) return;
        AR3 = 0x000C87B4 + 4 * R2;                 /* where it stands, and its kind */
        struct object *it = OBJECT(AR0);
        it->position = *VIEW(struct vector, AR3);
        AR3 += 3;
        it->kind = R0 = *VIEW(uint32_t, AR3);
        port_call(c, 0x8C067780u);                 /* object_show_world, for AR0 */
        if (LEAVE) return;
        lit_from_camera();
        it->flags |= 0x80000;
        if ((int32_t)--R2 < 0) break;
        spend(121);
    }
}
PORT(8c0db3a0, 250000) { initials_show(c); }

static int picture_at(kr_ctx *c, ref mesh, float x) {
    AR1 = mesh;
    port_call(c, 0x8C0689E0u);                     /* an enhancement stands here */
    if (LEAVE) return 0;
    if (FLAGS & ZERO && mesh == REF(0x8C57AA5Cu)) return 0;
    OBJECT(AR0)->position.x = x;
    OBJECT(AR0)->kind = R0 = PICTURE;
    show_flat(list_7180, AR0, 0xC2);
    lit_from_camera();
    return 1;
}
static void picture_makes(kr_ctx *c) {
    spend(ROUTINE);
    if (picture_at(c, REF(0x8C57AA5Cu), -70.0f)) picture_at(c, REF(0x8C57AA7Cu), 129.0f);
}
PORT(8c0dbd20, 60000) { picture_makes(c); }
static void player_shown(kr_ctx *c) {
    spend(ROUTINE);
    R0 = who_enters;
    if (!from_model(c, R0 ? REF(0x8C579DDCu) : REF(0x8C579DBCu))) return;
    port_call(c, 0x8C067780u);
    if (!LEAVE) OBJECT(AR0)->position.y = F0 = 1.7000000476837158203f;
}
PORT(8c0daf00, 60000) { player_shown(c); }
static void words(kr_ctx *c) {
    spend(ROUTINE);
    R0 = who_enters;
    AR1 = R0 ? REF(0x8C321E9Cu) : REF(0x8C321E90u);    /* PLAYER 2 or 1 */
    R0 = 10;
    R1 = 4;
    F3 = 0.0f;
    F4 = -100.0f;
    port_call(c, 0x8C0DA140u);                     /* a text with its middle there; an enhancement stands here */
    if (LEAVE || FLAGS & ZERO) return;
    F4 = F4 + 20.0f;
    AR1 = REF(0x8C321EA8u);                        /* GREAT WINNING STREAK */
    port_call(c, 0x8C0DA140u);
    if (LEAVE || FLAGS & ZERO) return;
    F4 = 120.0f;
    AR1 = REF(0x8C321EC0u);                        /* ENTER INITIALS */
    port_call(c, 0x8C0DA140u);
}
PORT(8c0dafc0, 120000) { words(c); }

/* The wheel: a part for the middle, and the letters around it, each turned to look outwards. */
static void on_circle(void) {                      /* F0 and F1: F5 from the point F3 and F4, at the angle F2 */
    spend(ROUTINE);
    float angle = F2;
    F1 = cosine_of(angle);
    F2 = angle;
    F0 = sine_of(angle);
    F1 = F1 * F5;
    F0 = F0 * F5;
    F0 = F3 + F0;
    F1 = F4 + F1;
    F2 = angle;
}
PORT(8c093420, 200) { (void)c; on_circle(); }
static void turned(float angle) { spend(ROUTINE); angle_wrap_r0(F0 = angle); }
PORT(8c094140, 72) { (void)c; turned(F0); }
static void wheel_makes(kr_ctx *c) {
    spend(ROUTINE);
    F0 = FULL_TURN;
    F1 = 40.0f;
    divide_of(F0, F1);
    F6 = F0;
    AR2 = LETTER_MODELS;
    if (!object_create()) return;
    AR3 = AR0;
    the_wheel = AR3;
    AR1 = 0x000C879E;
    AR0 = part_from_mesh(AR1);
    if (!(FLAGS & ZERO)) {
        OBJECT(AR3)->parts = AR0;
        PART(AR0)->siblings.next = AR3;
        AR3 = AR0;
        IR1 = PLACES;
        F3 = F4 = 0.0f;
        F7 = HALF_TURN;
        F5 = 5.0f;
        IR0 = 1;
        for (;;) {
            AR1 = *VIEW(uint32_t, AR2);
            AR2++;
            if (!AR1) {
                AR2 = LETTER_MODELS;
                AR1 = *VIEW(uint32_t, AR2);
                AR2++;
            }
            AR0 = part_from_mesh(AR1);
            if (FLAGS & ZERO) break;
            AR1 = AR3;
            list_prepend(AR1, AR0);
            R2 = R7;
            on_circle();
            struct part *letter = PART(AR0);
            letter->position.x = F0;
            letter->position.z = F1;
            turned(HALF_TURN - F7);
            letter->angles.y = F0;
            F7 = F7 - F6;
            turned(F7);
            F7 = F0;
            letter->number = ++IR0;
            if (!--IR1) {
                AR0 = the_wheel;
                struct object *wheel = OBJECT(AR0);
                wheel->kind = WHEEL;
                wheel->position.y = F0 = 1.5f;
                port_call(c, 0x8C067780u);
                if (LEAVE) return;
                AR6 = AR0;
                lit_from_camera();
                object_number_parts(AR0);
                return;
            }
            spend(138);
        }
    }
    AR0 = the_wheel;                               /* there was no room for all of it */
    object_free(AR0);
    AR0 = 0;
}
PORT(8c0db0c0, 200000) { wheel_makes(c); }

/* ---- the buttons ---------------------------------------------------------------------------------------------------------- */

static int not_his(uint32_t player) {              /* the button of somebody else */
    spend(ROUTINE);
    R0 = who_enters;
    if ((R0 != 0) == player) return 0;
    process_end();
    return 1;
}
/* The wheel turns to the place R0. R3 is where it was. */
static void wheel_to(kr_ctx *c) {
    spend(ROUTINE);
    process_look_for(604);
    if (!(FLAGS & CARRY)) {
        chosen = R0;
        process_start_once(WHEEL_TURNS, 604);
        EDIT(struct process, AR0)->local[0] = R3;
        R2 = 540;
        play_numbered(c);
        if (LEAVE) return;
    }
    process_end();
}
PORT(8c0db9a0, 110000) { wheel_to(c); }
static void one_back(kr_ctx *c) {
    spend(ROUTINE);
    R3 = R0 = chosen;
    R0 = R3 - 1;
    if ((int32_t)R0 < 0) R0 = PLACES - 1;
    AR4 = 0xFFFFFFFFu;
    wheel_to(c);
}
PORT(8c0db860, 110000) { one_back(c); }
PORT(8c0db7e0, 110000) { if (!not_his(0)) one_back(c); }
PORT(8c0db820, 110000) { if (!not_his(1)) one_back(c); }
static void one_on(kr_ctx *c) {
    spend(ROUTINE);
    R3 = R0 = chosen;
    R0 = R3 + 1;
    if ((int32_t)R0 > PLACES - 1) R0 = 0;
    AR4 = 1;
    wheel_to(c);
}
PORT(8c0db940, 110000) { one_on(c); }
PORT(8c0db8c0, 110000) { if (!not_his(0)) one_on(c); }
PORT(8c0db900, 110000) { if (!not_his(1)) one_on(c); }
PORT(8c0dba40, 30000) {
    spend(ROUTINE);
    if (!step_now()) {
        object_find_kind(c, WHEEL);
        if (!(FLAGS & ZERO)) {
            struct process *self = SELF;
            AR6 = AR0;
            R0 = self->local[0] + 2;
            AR1 = AR0 = part_with(AR6, R0);
            R0 = chosen + 2;
            AR0 = part_with(AR6, R0);
            F0 = PART(AR0)->angles.y;
            F1 = PART(AR1)->angles.y - F0;
            const struct object *wheel = VIEW(struct object, AR6);
            turned(F1 + wheel->angles.y);
            R2 = R0;
            self->frames = R0 = 10;
            self->goal = wheel->position;
            self->goal_angles = (struct vector){wheel->angles.x, F2, wheel->angles.z};
            F0 = wheel->angles.z;
            process_call(c, camera_flies, WHEEL_TURNS, 1);     /* the same way as a camera does */
            return;
        }
    }
    process_end();
}

/* The letter in front is said. */
#define FEWER_VOICES 24
static void letter_said(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t r2 = R2;
    ref ar0 = AR0;
    AR0 = R0 + VOICES;
    R2 = *VIEW(uint32_t, AR0);
    if ((int32_t)R2 <= FEWER_VOICES) R2 = R2 - 1;
    play_numbered(c);
    if (LEAVE) return;
    AR0 = ar0;
    R2 = r2;
}
PORT(8c0dc300, 100000) { letter_said(c); }
PORT(8c0db760, 100000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1, LETTER_IS_SAID, 1);
        return;
    }
    R2 = 612;
    play_numbered(c);
    if (!LEAVE) process_end();
}
/* He takes it, or the last one back. */
static void letter_taken(kr_ctx *c) {
    spend(ROUTINE);
    R0 = it_is_over;
    if (!it_is_over) {
        R0 = chosen;
        if (chosen == TAKES_BACK) {
            R1 = (uint32_t)taken - 1;
            if ((int32_t)R1 >= 0) {
                taken = (int32_t)R1;
                AR0 = R1 + initials;
                *EDIT(uint32_t, AR0) = R0;
                initials_show(c);
                if (LEAVE) return;
            }
        } else {
            AR0 = initials;
            R1 = (uint32_t)taken;
            int more = 0;
            if (taken <= 2) {
                AR0 = R1 + initials;
                *EDIT(uint32_t, AR0) = R0;
                uint32_t r1 = R1;
                letter_said(c);
                if (LEAVE) return;
                R1 = r1 + 1;
                more = (int32_t)R1 <= 2;
            }
            if (more) {
                taken = (int32_t)R1;
                initials_show(c);
                if (LEAVE) return;
            } else {
                it_is_over = R0 = 1;
            }
            process_start(LETTER_IS_SAID, 0);
        }
    }
    process_end();
}
PORT(8c0db5e0, 400000) { letter_taken(c); }
PORT(8c0db560, 400000) { if (!not_his(0)) letter_taken(c); }
PORT(8c0db5a0, 400000) { if (!not_his(1)) letter_taken(c); }

/* ---- all of it ------------------------------------------------------------------------------------------------------------------ */

PORT(8c0dae20, 500) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(1800, TIME_FOR_IT, 1);
        return;
    }
    it_is_over = R0 = 1;
    process_end();
}
static void entering_begins(kr_ctx *c) {
    spend(ROUTINE);
    scene_clear();
    AR0 = 0x0015E2B6;
    port_call(c, 0x8C0EC600u);                     /* a model is read */
    if (LEAVE) return;
    R0 = 0;
    scene_is_plain();
    AR0 = the_camera;
    struct object *camera = OBJECT(AR0);
    camera->angles = (struct vector){0, 0, 0};
    camera->position = (struct vector){0, 0, -15.0f};
    uint32_t *his = EDIT(uint32_t, initials);
    his[0] = his[1] = his[2] = NOTHING;
    taken = 0;
    it_is_over = chosen = R0 = 0;
}
PORT(8c0dbc40, 4000000) { entering_begins(c); }
static void everything_shown(kr_ctx *c) {
    spend(ROUTINE);
    picture_makes(c);
    if (LEAVE) return;
    player_shown(c);
    if (LEAVE) return;
    words(c);
    if (LEAVE) return;
    wheel_makes(c);
    if (!LEAVE) initials_show(c);
}
PORT(8c0daea0, 700000) { everything_shown(c); }

/* For process_call: player R2 enters his initials. He has half a minute. */
void enters_initials(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 0) {
        port_call(c, 0x8C0601C0u);
        who_enters = R2;
        game_phase = R0 = 12;
        entering_begins(c);
        if (LEAVE) return;
        everything_shown(c);
        if (LEAVE) return;
        process_start(TIME_FOR_IT, 606);
        R2 = 9;
        play_numbered(c);
        if (LEAVE) return;
        AR6 = 0x000C8770;
        process_start(0x8C094440u, 610);           /* the buttons are looked at */
        process_sleep(1, ENTERS, 1);
        return;
    }
    if (step == 1) {
        R0 = it_is_over;
        if (!it_is_over) {
            spend(24);
            process_sleep(1, ENTERS, 1);
            return;
        }
        process_look_for(606);
        if (FLAGS & CARRY) {                       /* he has done it in time */
            joins_the_best();
            initials_show(c);
            if (LEAVE) return;
            process_kill_all_of(606);
            process_sleep(60, ENTERS, 2);
            return;
        }
    }
    scene_clear();
    c->r[4] = character_1;
    c->r[5] = character_2;
    port_call(c, 0x8C060220u);
    process_return(c);
}
PORT(8c0dac40, 4000000) { enters_initials(c); }
