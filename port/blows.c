/* Blows: whether one lands, what it takes off, and what the other one does.
 *
 * A blow is a box beside the fighter and one around his opponent. Where the opponent's is, his parts say: as far as they
 * reach to each side and up and down, less a little. The two are looked at from the side, so only the distance along the
 * line between the fighters counts.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

struct blow {
    float ahead, up, width, height;                /* the box, from where he stands */
    uint8_t standing, in_air, blocking;            /* how the opponent reacts */
    uint8_t flags;                                 /* LOW, SPECIAL */
    float damage;
};
_Static_assert(sizeof(struct blow) == 6 * 4, "a blow is 6 words");
enum { LOW = 1, SPECIAL = 2 };                     /* LOW: only who ducks can block it */


/* ---- the boxes --------------------------------------------------------------------------------------------- */

struct corner { float x, y; };
struct box { struct corner at[4]; };
#define blow_box GLOBAL(struct box, 0x8C32DFB4u)
#define body_box GLOBAL(struct box, 0x8C32DFD4u)
#define facing   GLOBAL(float, 0x8C32E008u)        /* 1, or -1 if he looks away from the opponent */
struct reach { float right, left, top, bottom; };  /* of the opponent's parts */
#define REACH 0x000CB7FDu

static void misses(void) {
    spend(ROUTINE);
    R7 = 0;
    set_flag(ZERO, 1);
    set_flag(CARRY, 0);
}
PORT(8c135140, 24) { (void)c; misses(); }

/* A root that keeps the sign. */
static float signed_root(float of) {
    spend(ROUTINE);
    float sign = 0.0f > of ? -1.0f : 1.0f, r2 = F2;
    float root = root_of(0.0f > of ? -of : of);
    F2 = r2;
    return F0 = sign * root;
}
PORT(8c1351c0, 100) { (void)c; signed_root(F0); }

/* How far the opponent's parts reach, in the direction the two stand apart. */
static void measure(float direction) {
    const struct vector me = OBJECT(AR6)->position;
    ref numbered = OBJECT(AR2)->numbered;
    AR0 = numbered + 1;
    int32_t left = *VIEW(int32_t, numbered) - 1;
    RC = (uint32_t)left;
    while (left >= 0) {
        ref part = *VIEW(ref, AR0++);
        AR1 = part;
        if ((int32_t)part > 0) {
            AR1 = VIEW(struct part, part)->motion;
            const float *world = VIEW(struct { float at[19]; }, AR1)->at;   /* where the part is, in its motion */
            F6 = F2 = world[15] - me.x;
            F7 = F3 = world[17] - me.z;
            float turn = direction_of(F2, F3) - direction;
            float along = cosine_of(0.0f > turn ? -turn : turn);
            F6 = F6 * F6;
            F7 = F7 * F7;
            along *= signed_root(F7 + F6);
            struct reach *reach = EDIT(struct reach, REACH);
            if (along > reach->right) reach->right = along;
            if (reach->left > along) reach->left = along;
            float y = F2 = world[16];
            if (y > reach->top) reach->top = y;
            F0 = reach->bottom = reach->bottom > y ? y : reach->bottom;
        }
        RC = (uint32_t)--left;
        if (left >= 0) spend(177);
    }
}

/* Is the opponent in the blow's box? AR0 and R0 are the list and the number in it, and AR0 is the blow afterwards. */
void test_blow(kr_ctx *c) {
    spend(ROUTINE);
    R1 = no_blows;
    if (R1) {
        misses();
        return;
    }
    uint32_t ar3 = AR3;
    ref entry = R0 + AR0;
    AR2 = AR6;
    AR6 = SELF->opponent;
    motions_start_over();
    port_call(c, 0x8C166D40u);                     /* where all his parts are */
    if (LEAVE) return;
    ref him = AR6;
    AR6 = AR2;
    AR2 = him;
    *EDIT(struct reach, REACH) = (struct reach){-50.0f, 50.0f, -50.0f, 50.0f};
    facing = looks_at_opponent() ? 1.0f : -1.0f;

    const struct vector me = OBJECT(AR6)->position, his = OBJECT(him)->position;
    measure(direction_of(his.x - me.x, his.z - me.z));
    const struct reach *reach = VIEW(struct reach, REACH);
    float right = reach->right, left = reach->left;
    float less = (me.x + left) - (right + me.x);
    less = (0.0f > less ? -less : less) * 0.08f;
    right = (right + me.x) - less;
    left = less + (me.x + left);

    AR0 = *VIEW(ref, entry);
    AR3 = ar3;
    const struct blow *blow = VIEW(struct blow, AR0);
    float far = me.x + blow->ahead * facing, near = far - blow->width * facing;
    if (near > far) {
        float x = far;
        far = near;
        near = x;
    }
    float low = blow->up + me.y, high = blow->height + low;
    F0 = far;
    F1 = near;
    F2 = low;
    F3 = high;
    F4 = right;
    F5 = left;
    F6 = reach->bottom;
    F7 = reach->top;
    blow_box = (struct box){{{near, low}, {far, low}, {far, high}, {near, high}}};
    body_box = (struct box){{{left, reach->bottom}, {right, reach->bottom}, {right, reach->top}, {left, reach->top}}};
    if (low > reach->top || reach->bottom > high || left > far || near > right) misses();
    else FLAGS |= CARRY;
}
PORT(8c134b60, 100000) { test_blow(c); }

/* ---- the opponent ---------------------------------------------------------------------------------------------- */

/* Calls a routine that works on a fighter for the other one. */
void for_opponent(kr_ctx *c, uint32_t routine) {
    AR0 = routine;
    spend(ROUTINE);
    uint32_t ar4 = AR4, ar5 = AR5, ar6 = AR6, ar7 = AR7;
    AR6 = SELF->opponent;
    AR7 = SELF->opponent_process;
    port_call(c, routine);
    if (LEAVE) return;
    AR7 = ar7;
    AR6 = ar6;
    AR5 = ar5;
    AR4 = ar4;
}
PORT(8c138540, 100000) { for_opponent(c, AR0); }
void opponent_calls(kr_ctx *c, uint32_t routine) { spend(ROUTINE); for_opponent(c, routine); }
PORT(8c0a82c0, 100000) { opponent_calls(c, c->r[4]); }

/* He is made to do something else: AR1 is the routine his process begins again with. */
void opponent_does(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    spend(ROUTINE);
    process_restart();
    for_opponent(c, 0x8C138100u);
}
PORT(8c137e60, 400) { opponent_does(c); }

#define REACTIONS 0x000CABC6u                      /* a routine for each */
void opponent_begins(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = R0 + REACTIONS;
    AR1 = *VIEW(uint32_t, AR0);
    opponent_does(c);
}
PORT(8c11e880, 400) { opponent_begins(c); }

static void opponent_marked(kr_ctx *c) { spend(ROUTINE); opponent_calls(c, 0x8C11EA00u); }
PORT(8c11e9e0, 60000) { opponent_marked(c); }
void opponent_reacts(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = R0 + REACTIONS;
    AR1 = *VIEW(uint32_t, AR0);
    opponent_does(c);
    if (!LEAVE) opponent_marked(c);
}
PORT(8c11e8e0, 60500) { opponent_reacts(c); }

/* And another list: what he does in a throw. */
#define SUFFERINGS 0x000CAC95u
void opponent_suffers(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = R0 + SUFFERINGS;
    AR1 = *VIEW(uint32_t, AR0);
    opponent_does(c);
    if (!LEAVE) opponent_marked(c);
}
PORT(8c11e960, 61000) { opponent_suffers(c); }

/* Before a blow with a weapon: he stops what he does, unless he is in the air. */
void interrupt_opponent(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    R0 = OBJECT(AR0)->state;
    uint32_t fixed = R5 = (R0 & 8) != 0;
    opponent_in_air();
    if (!(FLAGS & CARRY)) {
        R0 = 120;
        opponent_reacts(c);
        if (LEAVE) return;
    }
    R5 = fixed;
    if (fixed) opponent_calls(c, 0x8C138B00u);
}
PORT(8c13db60, 62000) { interrupt_opponent(c); }

static void opponent_stands(void) {
    spend(ROUTINE);
    uint32_t ar0 = AR0, ar6 = AR6;
    AR6 = SELF->opponent;
    fighter_stand(AR6);
    AR0 = ar0;
    AR6 = ar6;
}
PORT(8c139360, 100) { (void)c; opponent_stands(); }

/* ---- what a blow does ------------------------------------------------------------------------------------------------ */

/* Takes R0 off the opponent's health. R7 is what he has left, and who has nothing left has lost. */
void take_health(kr_ctx *c) {
    spend(ROUTINE);
    struck = 1;
    R7 = round_winner;
    if (round_winner) return;
    AR2 = SELF->opponent_process;
    uint32_t character = VIEW(struct process, AR2)->character;
    REGISTER(0x8C2F30D0u) = character;
    float damage = (character == GORO ? 0.5f : 1.0f) * F0;
    AR2 = SELF->opponent;
    float part = AR2 == fighter_2 ? GLOBAL(float, 0x8C316210u) : GLOBAL(float, 0x8C31620Cu);
    if (0.0f > part || part > 1.0f) part = 1.0f;
    F0 = damage = part * damage;
    AR1 = SELF->opponent_process;
    port_call(c, 0x8C066020u);                     /* his controller shakes */
    EDIT(struct process, AR1)->damage = damage + EDIT(struct process, AR1)->damage;

    AR1 = SELF->opponent;
    AR2 = fighter_1;
    int first = AR1 == AR2;
    set_flag(ZERO, first);
    R1 = first ? 2 : 1;
    AR3 = first ? REF(0x8C316248u) : REF(0x8C31624Cu);
    AR2 = REF(0x8C31624Cu);
    float left = *VIEW(float, AR3);
    if (!practising) left = left - damage;
    if (0.0f > left) left = 0.0f;
    *EDIT(float, AR3) = F7 = left;
    if (left == 0.0f) round_winner = R1;
}
PORT(8c135280, 1000) { take_health(c); }

/* Tries a blow: AR0 is a list, and R0 the number in it. Carry is set if it landed, or was blocked, and then R7 is 1 for a
 * blocked one, 2 for one that hit him on the ground, and 3 for one in the air. */
static void strike(kr_ctx *c) {
    spend(ROUTINE);
    test_blow(c);
    if (LEAVE || !(FLAGS & CARRY)) return;
    struck = 1;
    ref which = AR0;
    const struct blow *blow = VIEW(struct blow, which);
    R7 = blow->flags & SPECIAL ? 16 : 0;
    AR1 = SELF->opponent;
    struct object *him = OBJECT(AR1);
    if (him->state & 32) {
        R0 = him->state;
        misses();
        return;
    }
    him->state = R0 = R7 | (him->state & ~16u);
    R1 = him->state;
    int blocked = 0;
    if (!(him->state & 8)) {
        AR2 = 0x8C136820u;                         /* the routines for the two */
        AR1 = 0x8C136900u;
        if (blow->flags & LOW) {
            AR1 = AR2;
            opponent_guards_low();
        } else {
            opponent_guards();
        }
        AR0 = which;
        blocked = FLAGS & CARRY;
    }
    if (blocked) {
        F0 = 0.2f * blow->damage;
        take_health(c);
        if (LEAVE) return;
        if (F7 == 0.0f) {                          /* even that was too much */
            blocked = 0;
            spend(94);
        }
    }
    if (blocked) {
        R7 = 1;
        R0 = blow->blocking;
    } else {
        F0 = blow->damage;
        take_health(c);
        if (LEAVE) return;
        opponent_in_air();
        if (FLAGS & CARRY) {
            R7 = 3;
            R0 = blow->in_air;
        } else {
            if (R0) opponent_stands();             /* he is in the ground a little */
            R7 = 2;
            R0 = blow->standing;
        }
        AR0 = SELF->opponent_process;
        R1 = ++EDIT(struct process, AR0)->blows;
    }
    uint32_t r7 = R7;
    opponent_reacts(c);
    if (LEAVE) return;
    R7 = r7;
    FLAGS |= CARRY;
}
PORT(8c134880, 200000) { strike(c); }

void try_blow(kr_ctx *c, ref list) {
    spend(ROUTINE);
    AR0 = list;
    strike(c);
}
PORT(8c134700, 200000) { try_blow(c, BLOWS_1); }
PORT(8c134740, 200000) { try_blow(c, BLOWS_2); }
PORT(8c134780, 200000) { try_blow(c, BLOWS_FROM_AFAR); }
PORT(8c1347c0, 200000) { try_blow(c, BLOWS_3); }
PORT(8c134800, 200000) { try_blow(c, BLOWS_4); }
