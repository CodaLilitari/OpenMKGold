/* What a fighter looks like: the models and costumes of the characters, one who turns into another, and the cold that rises
 * from Sub-Zero.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"

#define place_whose (&GLOBAL(ref, 0x8C2F21A4u))         /* the four places for models (places.c): the fighter in each, */
#define place_kept  (&GLOBAL(uint32_t, 0x8C32CEE0u))    /* whether his model is to stay, */
#define place_next  GLOBAL(int32_t, 0x8C2F219Cu)        /* and where the next one goes */

/* ---- models and costumes ------------------------------------------------------------------------------------- */

/* For each character eight words: where his models and textures are, and the routine that dresses him. AR0 is an address. */
#define BUILDS 0x8C32CB78u
enum { BUILD_SIZE = 32, BUILD_DRESSES = 8 };
static void build_of(void) { spend(ROUTINE); AR0 = BUILDS + R0 * BUILD_SIZE; }
PORT(8c1328a0, 24) { (void)c; build_of(); }

/* The body AR0 is character R0's and gets the costume R2. */
static void dress(kr_ctx *c) {
    spend(ROUTINE);
    ref body = AR0;
    build_of();
    AR1 = AR0;
    AR0 = body;
    R0 = GLOBAL(uint32_t, AR1 + BUILD_DRESSES);
    port_call_at(c, R0, 0x8C133C4Cu);
}
PORT(8c133c00, 110000) { dress(c); }

/* A costume is a list of scripts for the parts, which show other meshes then. */
static void wears(ref costume) { AR1 = costume; object_set_scripts(); }
static void wears_either(ref first, ref second) { spend(ROUTINE); wears(R2 ? second : first); }
static void wears_only(ref costume) { spend(ROUTINE); wears(costume); }
PORT(8c134080, 100000) {                            /* Raiden */
    (void)c;
    wears_either(REF(0x8C33B65Cu), REF(0x8C33B664u));
    burns();
}
PORT(8c1340e0, 100000) {                             /* Sonya */
    (void)c;
    spend(ROUTINE);
    wears(R2 == 1 ? REF(0x8C33B740u) : R2 == 3 ? REF(0x8C33B7A0u) : REF(0x8C33B6E0u));
}
PORT(8c134140, 100000) { (void)c; wears_only(REF(0x8C33B5E4u)); }                               /* Liu Kang */
PORT(8c1341e0, 100000) {                             /* Fujin */
    (void)c;
    spend(ROUTINE);
    wears(R2 == 1 || R2 == 3 ? REF(0x8C33B948u) : REF(0x8C33B8E8u));
}
PORT(8c134240, 100000) { (void)c; wears_only(REF(0x8C33B848u)); }                               /* Shinnok */
PORT(8c134280, 100000) { (void)c; wears_either(REF(0x8C33B63Cu), REF(0x8C33B644u)); }           /* Reiko */
PORT(8c1342e0, 100000) { (void)c; wears_only(REF(0x8C33B64Cu)); }                               /* Quan Chi */
PORT(8c1343e0, 100000) { (void)c; wears_either(REF(0x8C33B87Cu), REF(0x8C33B884u)); }           /* Tanya */
PORT(8c134320, 100000) { (void)c; wears_either(REF(0x8C33B674u), REF(0x8C33B67Cu)); }           /* Reptile */
PORT(8c134380, 100000) { (void)c; wears_either(REF(0x8C33B5FCu), REF(0x8C33B604u)); }           /* Kai */
PORT(8c134440, 100000) { (void)c; wears_either(REF(0x8C33B57Cu), REF(0x8C33B584u)); }           /* Jarek */
PORT(8c1344a0, 100000) { (void)c; wears_either(REF(0x8C33B5A4u), REF(0x8C33B5ACu)); }           /* Jax */
PORT(8c134500, 100000) { (void)c; wears_either(REF(0x8C33B58Cu), REF(0x8C33B594u)); }           /* Cage */
PORT(8c1345c0, 100000) { (void)c; wears_only(REF(0x8C33AAB4u)); }                               /* Goro */
PORT(8c134560, 100000) { (void)c; wears_only(REF(0x8C33B5BCu)); }                               /* Kitana */
PORT(8c1345a0, 24) { (void)c; spend(ROUTINE); }                                               /* Noob Saibot, Sektor */
PORT(8c134640, 100000) { (void)c; wears_only(REF(0x8C33B55Cu)); }                               /* Baraka */
PORT(8c134600, 100000) { (void)c; wears_only(REF(0x8C33B614u)); }                               /* Mileena */
PORT(8c1346c0, 100000) { (void)c; wears_only(REF(0x8C33B56Cu)); }                               /* Cyrax */
PORT(8c134680, 100000) { (void)c; wears_only(REF(0x8C33B5CCu)); }                               /* Kung Lao */

/* The model of AR6 is in place R0. The first two places are the two players' own, so this also says whose it is. */
static void is_in_place(void) {
    spend(ROUTINE);
    struct object *body = OBJECT(AR6);
    R0 = R0 << 12 & 0x3000;
    body->state = (body->state & ~0x3000u) | R0;
}
PORT(8c1326c0, 24) { (void)c; is_in_place(); }

/* AR6 is a new body for player R1: that of character R0 in costume R2. Zero is set if there is no room for it. */
void body_make(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t character = R0, player = R1, costume = R2;
    port_call(c, 0x8C133A80u);                     /* an enhancement stands here */
    if (LEAVE || FLAGS & ZERO) return;
    R0 = player;
    is_in_place();
    AR0 = AR6;
    R0 = character;
    R2 = costume;
    dress(c);
}
PORT(8c1339e0, 130000) { body_make(c); }

/* A body from the model AR1 that stands in the arena. */
PORT(8c133040, 90000) {
    spend(ROUTINE);
    object_from_model_numbered(c);
    if (LEAVE || FLAGS & ZERO) return;
    height_from_part();
    struct object *body = OBJECT(AR6);
    body->ground = body->position.y;
    body->angles.y = F0 = 4.714284896850586f;
    object_draw_solid();
    object_clear_80();
    port_call(c, 0x8C067780u);                     /* object_show_world, for AR0 */
    if (!LEAVE) set_flag(ZERO, 0);
}

/* ---- one who turns into another ----------------------------------------------------------------------------------- */

static void process_of(void) { spend(ROUTINE); AR0 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process; }
PORT(8c1669c0, 24) { (void)c; process_of(); }

/* Where another model for the fighter AR6 can go: one of his two places. If both are to stay, R0 is what it was. */
static void own_place(void) {
    spend(ROUTINE);
    uint32_t place = AR6 == fighter_1 ? 0 : 1;
    if (place_kept[place]) place += 2;
    if (!place_kept[place]) place_next = (int32_t)(R0 = place);
}
PORT(8c132ec0, 24) { (void)c; own_place(); }

/* May he do it now? Not in the air, not in the middle of something, and not after the round. */
static void may_turn(void) {
    spend(ROUTINE);
    R0 = round_winner;
    if (!round_winner) {
        he_in_air();
        R0 = !(FLAGS & CARRY) && !(OBJECT(AR6)->state & 1);
    } else {
        R0 = 0;
    }
    set_flag(ZERO, !R0);
}
PORT(8c133100, 72) { (void)c; may_turn(); }

/* The parts of two objects change places. */
static void swap_parts(struct object *a, ref ar_a, struct object *b, ref ar_b) {
    AR0 = b->parts;
    AR1 = a->parts;
    a->parts = AR0;
    PART(AR0)->siblings.next = ar_a;
    b->parts = AR1;
    PART(AR1)->siblings.next = ar_b;
    R0 = a->numbered;
    a->numbered = R1 = b->numbered;
    b->numbered = R0;
}

/* The fighter AR6 turns into character R4, AR4 frames from now. His new body is made while he still has the old one, and
 * then it lends him its parts. For process_call. */
enum { TURNS_INTO = 0x8C1331A0u };
#define model_there REF(0x8C32CEF0u)               /* set once it has been read */
static void turns_into(kr_ctx *c) {
    struct process *self = SELF;
    uint32_t step = step_now();
    spend(ROUTINE);
    if (step == 0 || step == 1) {
        if (step == 0) {
            process_of();
            self->local[0] = AR0;
            self->local[1] = AR6;
            spend(ROUTINE);
            self->local[3] = R0 = (OBJECT(AR6)->state & 0x3000) >> 12;
        } else {
            AR4--;
            spend(46);
        }
        places_for_two();
        own_place();
        R1 = R0;
        if ((int32_t)R0 < 0) {
            process_sleep(1, TURNS_INTO, 1);
            return;
        }
        self->local[4] = R0;
        uint32_t frames = AR4;
        R0 = R4;
        AR4 = model_there;
        GLOBAL(uint8_t, 0x8C33620Cu) = 1;
        port_call(c, 0x8C1328E0u);                 /* it is read; an enhancement stands here */
        if (LEAVE) return;
        GLOBAL(uint8_t, 0x8C33620Cu) = 0;
        R0 = frames;
        if ((int32_t)R0 > 0) {
            process_sleep(R0, TURNS_INTO, 2);
            return;
        }
    }
    if (step <= 3) {
        if (step != 3) AR4 = model_there;
        R0 = *VIEW(uint32_t, AR4);
        if (!R0) {
            process_sleep(1, TURNS_INTO, 3);
            return;
        }
        stiffens();
        int first = AR6 == fighter_1;
        AR5 = first ? REF(0x8C3162B4u) : REF(0x8C3162BCu);     /* character_1 or character_2 */
        AR4 = first ? REF(0x8C315474u) : REF(0x8C315478u);     /* his costume */
    }
    may_turn();
    if (!(FLAGS & ZERO)) {
        self->local[2] = R0 = *VIEW(uint32_t, AR5);
        *EDIT(uint32_t, AR5) = R0 = R4;
        R2 = *VIEW(uint32_t, AR4);
        R1 = self->local[3];
        port_call(c, 0x8C133A80u);                 /* a new body in AR6; an enhancement stands here */
        if (LEAVE) {
            spend(114);
            return;
        }
        if (FLAGS & ZERO) *EDIT(uint32_t, AR5) = R0 = self->local[2];
    }
    if (FLAGS & ZERO) {
        process_sleep(1, TURNS_INTO, 4);
        return;
    }
    R0 = self->local[4];
    unsigned own = self->local[1] == fighter_1 ? 0 : 1;
    place_whose[own] = place_whose[2 + own] = 0;
    place_whose[R0] = self->local[1];
    is_in_place();
    AR0 = self->local[0];
    EDIT(struct process, AR0)->character = R0 = *VIEW(uint32_t, AR5);
    AR5 = self->local[1];
    struct object *his = OBJECT(AR5), *other = OBJECT(AR6);
    swap_parts(his, AR5, other, AR6);
    F0 = other->position.y;
    his->position.y = his->ground = F0;
    AR0 = *VIEW(uint32_t, other->numbered + 1);
    set_flag(ZERO, !AR0);
    if ((int32_t)AR0 > 0) part_detach(AR0, AR6);
    object_free_quietly(AR6);
    AR6 = AR5;
    set_flag(ZERO, !AR0);
    if ((int32_t)AR0 > 0) {
        ref part = AR0;
        R0 = 10;
        AR1 = part_with(AR6, 10);
        AR0 = part;
        list_prepend(AR1, AR0);
        AR1 = VIEW(struct object, AR6)->numbered;
        part_enter();
    }
    OBJECT(AR6)->flags &= ~(uint32_t)HELD;
    pose(c);
    if (LEAVE) return;
    AR0 = AR6;
    R0 = R4;
    R2 = *VIEW(uint32_t, AR4);
    port_hold(c, dress);
    if (LEAVE) return;
    port_call(c, 0x8C10F2C0u);                     /* the names under the bars */
    if (!LEAVE) process_return(c);
}
PORT(8c1331a0, 4000000) { turns_into(c); }

/* Now and then one of the two turns into somebody else, by chance. */
enum { CHANGELINGS = 0x8C133760u, WHO = 15 };
static void somebody_turns(kr_ctx *c, unsigned second) {
    R0 = WHO;
    random_below(WHO);
    R4 = R0;
    AR6 = second ? fighter_2 : fighter_1;
    AR4 = 300;
    GLOBAL(uint32_t, second ? 0x8C3162C8u : 0x8C3162C4u) = R0 = second;
    process_call(c, turns_into, CHANGELINGS, 1 + second);
}
PORT(8c133760, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    unsigned second = 0;
    if (step) {
        c->r[4] = character_1;
        c->r[5] = character_2;
        port_call(c, 0x8C060220u);                 /* the sounds of the two are read (guess) */
        second = step == 1;
        if (step != 1) spend(169);
    } else {
        R0 = 500;
        random_chance(500);
        second = FLAGS & CARRY;
    }
    if (finishing_move) process_end();
    else somebody_turns(c, second);
}

/* ---- the cold that rises from Sub-Zero ------------------------------------------------------------------------------- */

#define COLD_PARTS REF(0x8C31B450u)                /* the parts it comes from, one after the other, up to a 0 */
enum { COLD_RISES = 0x8C093A60u, COLD_WISP_DRAW = 0x8C093E80u };

/* A wisp where the point AR5 is, a bit nearer to the camera. It goes the way he goes. */
static void cold_wisp(kr_ctx *c) {
    spend(ROUTINE);
    ref ar4 = AR4, ar6 = AR6;
    AR4 = AR6;
    if (object_from_script_at(c, 0x000C6D36u, 0x8C093CA6u)) {
        struct object *wisp = OBJECT(AR6);
        const struct object *he = VIEW(struct object, AR4);
        wisp->kind = 600;
        wisp->velocity = (struct vector){he->velocity.x, he->velocity.y * 0.5f, he->velocity.z};
        AR1 = PART(wisp->parts)->motion;
        struct motion *m = MOTION(AR1);
        m->shade = 255;
        m->with = 25;                              /* the pictures until it fades */
        m->draw = COLD_WISP_DRAW;
        const struct vector *from = VIEW(struct vector, AR5);
        wisp->position = (struct vector){from->x, from->y - 0.15f, from->z};
        AR6 = the_camera;
        F4 = OBJECT(AR6)->position.x;
        F5 = OBJECT(AR6)->position.z;
        AR6 = AR0;
        towards_place();
        F4 = F4 * 0.3f;
        F5 = F5 * 0.3f;
        wisp->position.x = from->x + F4;
        wisp->position.z = F0 = F5 + from->z;
        spend(ROUTINE);
        list_prepend(list_7174, AR0);
    }
    if (LEAVE) return;
    AR6 = ar6;
    AR4 = ar4;
}
PORT(8c093c60, 40000) { cold_wisp(c); }
PORT(8c093e80, 20000) {
    (void)c;
    spend(ROUTINE);
    part_shade(AR1);
    if (paused_by) return;
    struct object *wisp = OBJECT(part_object(AR0));
    wisp->velocity.x = wisp->velocity.x * 0.9f;
    wisp->velocity.y = (wisp->velocity.y + -0.001f) * 0.9f;
    wisp->velocity.z = F0 = wisp->velocity.z * 0.9f;
    struct motion *m = MOTION(AR1);
    m->with = R0 = m->with - 1;
    if ((int32_t)R0 > 0) return;
    F0 = 0.85f;
    never_busy();
    m->shade = R1 = m->shade - 7;
    if ((int32_t)R1 > 48) return;
    ref part = AR0;
    spend(2 * ROUTINE);
    object_free(part_object(part));
    AR0 = part;
}

PORT(8c093a60, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        motions_start_over();
        parts_find_places(c);
        for (;;) {
            R0 = *VIEW(uint32_t, AR4);
            AR4++;
            if (R0) break;
            AR4 = COLD_PARTS;
            spend(18);
        }
        motion_with(R0);
        AR1 += 15;                                 /* its place */
        AR5 = AR1;
        cold_wisp(c);
        if (!LEAVE) process_sleep(16, COLD_RISES, 2);
        return;
    }
    if (step == 2) F0 = 0.85f;
    if (step == 2 || step == 3) {
        spend(ROUTINE);
        never_busy();                              /* or it would wait a little longer */
        spend(152);
    }
    process_call(c, until_he_fights, COLD_RISES, 1);
}
static void cold_rises(void) {
    spend(ROUTINE);
    ref ar4 = AR4;
    AR4 = COLD_PARTS;
    process_start(COLD_RISES, 572);
    AR4 = ar4;
}
PORT(8c0939c0, 8000) { (void)c; cold_rises(); }
PORT(8c134180, 100000) {
    (void)c;
    wears_either(REF(0x8C33B858u), REF(0x8C33B864u));
    cold_rises();
}
