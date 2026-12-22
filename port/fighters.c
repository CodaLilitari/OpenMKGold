/* The two fighters: which one is which, what the players hold down, where the two stand, and how they are moved.
 *
 * Each is an object with a process that runs his moves. The process knows the other one (see struct process), and AR6 and
 * AR7 are the two while it runs. "First" and "second" are the players' sides, not the places on the screen.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- first or second ------------------------------------------------------------------------------------- */

#define sides_swapped GLOBAL(uint32_t, 0x8C31632Cu)    /* the first one stands to the right on the screen */

ref of_player(ref first, ref second) { spend(ROUTINE); return AR0 = AR6 == fighter_1 ? first : second; }
PORT(8c0a8280, 24) { of_player(c->r[4], c->r[5]); }

/* R0 says who plays a fighter; zero is set for the computer. */
int is_human(ref fighter) {
    spend(ROUTINE);
    if (fighter == fighter_1) {
        spend(ROUTINE);
        R0 = first_human;
    } else {
        R0 = second_human;
    }
    set_flag(ZERO, !R0);
    return R0 != 0;
}
PORT(8c137700, 48) { (void)c; is_human(AR6); }
PORT(8c137660, 48) { (void)c; is_human(AR0 = SELF->opponent); }
PORT(8c137780, 24) { (void)c; spend(ROUTINE); R0 = first_human; set_flag(ZERO, !R0); }

/* ---- what the players hold down ------------------------------------------------------------------------------ */

/* The first player's buttons are the low half and the second's the same 8 bits up. */
enum { DOWN = 2, LEFT = 4, RIGHT = 8, BLOCK = 32, SECOND = 8 };

/* All of them, in R0. The arcade's ports have a 0 for a button that is down. */
static uint32_t buttons(void) {
    spend(ROUTINE);
    return R0 = ~(REGISTER(0x8C2F307Cu) << 16 | (REGISTER(0x8C2F3078u) & 0xFFFF));
}
PORT(8c139140, 24) { (void)c; buttons(); }

/* Carry is set if fighter AR6's player holds it. */
static void test_button(uint32_t button) {
    R1 = button;
    R2 = button << SECOND;
    buttons();
    if (AR6 != fighter_1) R1 = R2;
    set_flag(CARRY, (R1 & R0) != 0);
}
PORT(8c136f00, 48) { (void)c; spend(ROUTINE); test_button(RIGHT); AR0 = fighter_1; }
PORT(8c136fa0, 48) { (void)c; spend(ROUTINE); test_button(LEFT); AR0 = fighter_1; }
PORT(8c136e40, 96) {
    (void)c;
    spend(ROUTINE);
    if (is_human(AR6)) test_button(BLOCK);
    else set_flag(CARRY, 0);
}
void test_down_held(void) {
    spend(ROUTINE);
    if (!is_human(AR6)) {
        set_flag(CARRY, 0);
        return;
    }
    buttons();
    AR0 = fighter_1;
    R1 = AR6 == AR0 ? DOWN : DOWN << SECOND;
    set_flag(CARRY, (R1 & R0) != 0);
}
PORT(8c136c60, 96) { (void)c; test_down_held(); }

/* ---- where the other one is ---------------------------------------------------------------------------------- */

/* Carry is set if the opponent is on the right. */
static int opponent_on_right(void) {
    spend(ROUTINE);
    AR1 = SELF->opponent;
    F6 = OBJECT(AR1)->position.x;
    F7 = OBJECT(AR6)->position.x;
    if (sides_swapped) {
        float x = F6;
        F6 = F7;
        F7 = x;
    }
    int right = !(F7 > F6);
    set_flag(CARRY, right);
    return right;
}
PORT(8c137380, 24) { (void)c; opponent_on_right(); }

/* Carry is set if the fighter looks at him. A mirrored one looks to the left. */
int looks_at_opponent(void) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->flags;
    int right = opponent_on_right(), looks = right == !(R0 & MIRRORED);
    set_flag(CARRY, looks);
    return looks;
}
PORT(8c1372c0, 72) { (void)c; looks_at_opponent(); }

/* Does the player walk towards the opponent? Not while the fighter may not turn. */
PORT(8c136d40, 96) {
    (void)c;
    spend(ROUTINE);
    R1 = OBJECT(AR6)->state;
    if (R1 & 8) {
        set_flag(CARRY, 0);
        return;
    }
    test_button(opponent_on_right() ? LEFT : RIGHT);
}

/* Carry is set if AR0 is in the air, and R6 is how high. R0 is 1 if he is in the ground. */
void test_in_air(ref fighter) {
    spend(ROUTINE);
    const struct object *o = OBJECT(fighter);
    float y = o->position.y;
    F7 = o->ground;
    R0 = 0;
    F6 = 0.0f;
    if (y > F7) {
        R0 = 1;
        set_flag(CARRY, 0);
    } else if (y == F7) {
        set_flag(CARRY, 0);
    } else {
        F6 = y - F7;
        if (0.0f > F6) F6 = -F6;
        set_flag(CARRY, 1);
    }
}
PORT(8c137220, 24) { (void)c; test_in_air(AR0); }
PORT(8c1371e0, 48) { (void)c; spend(ROUTINE); test_in_air(AR0 = AR6); }

/* Is the opponent? If the process has something else for its opponent, the other fighter counts. */
void opponent_in_air(void) {
    spend(ROUTINE);
    uint32_t ar0 = AR0, r6 = R6, r7 = R7;
    ref other = SELF->opponent;
    if (other != fighter_1 && other != fighter_2) other = AR6 == fighter_1 ? fighter_2 : fighter_1;
    AR0 = other;
    test_in_air(other);
    R7 = r7;
    R6 = r6;
    AR0 = ar0;
}
PORT(8c137100, 48) { (void)c; opponent_in_air(); }

/* Does the next step bring him nearer? Only along x. */
static void test_nearer(void) {
    spend(ROUTINE);
    AR0 = AR6 == fighter_1 ? fighter_2 : fighter_1;
    F0 = OBJECT(AR0)->position.x;
    const struct object *o = OBJECT(AR6);
    float then = (o->velocity.x + o->position.x) - F0, now = o->position.x - F0;
    F1 = 0.0f > now ? -now : now;
    F2 = 0.0f > then ? -then : then;
    set_flag(CARRY, !(F2 > F1));
}
PORT(8c136ae0, 24) { (void)c; test_nearer(); }

/* What the opponent is doing. */
uint32_t opponent_doing(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    return R0 = VIEW(struct process, AR0)->doing;
}
PORT(8c137ec0, 24) { (void)c; opponent_doing(); }
PORT(8c136620, 24) {
    (void)c;
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing & 0xF000;
    set_flag(CARRY, R0 == 0x4000);
}
static void opponent_blocks(void) {
    spend(ROUTINE);
    opponent_doing();
    set_flag(CARRY, R0 == 0x2005 || R0 == 0x2002);
}
PORT(8c136a80, 48) { (void)c; opponent_blocks(); }

/* Does the opponent block? Not in the air. A player holds the button for it, the computer has a state. */
void opponent_guards(void) {
    spend(ROUTINE);
    opponent_in_air();
    if (FLAGS & CARRY) {
        set_flag(CARRY, 0);
        return;
    }
    if (!is_human(AR0 = SELF->opponent)) {
        opponent_blocks();
        return;
    }
    AR1 = SELF->opponent;
    R0 = OBJECT(AR1)->state;
    if (R0 & 1) {
        set_flag(CARRY, 0);
        return;
    }
    AR1 = fighter_1;
    R3 = AR0 == AR1 ? BLOCK : BLOCK << SECOND;
    buttons();
    R0 &= R3;
    set_flag(CARRY, R0 != 0);
}
PORT(8c136900, 200) { (void)c; opponent_guards(); }

/* And against a low blow? For that a player holds down as well. */
void opponent_guards_low(void) {
    spend(ROUTINE);
    if (!is_human(AR0 = SELF->opponent)) {
        opponent_blocks();
        return;
    }
    opponent_guards();
    if (!(FLAGS & CARRY)) return;
    buttons();
    AR0 = fighter_1;
    R1 = AR6 == AR0 ? DOWN << SECOND : DOWN;
    set_flag(CARRY, (R1 & R0) != 0);
}
PORT(8c136820, 300) { (void)c; opponent_guards_low(); }
PORT(8c1367a0, 24) {
    (void)c;
    spend(ROUTINE);
    AR1 = SELF->opponent;
    R1 = OBJECT(AR1)->state;
    set_flag(CARRY, (R1 & 4) != 0);
}

/* ---- the edge of the arena -------------------------------------------------------------------------------------- */

#define from_centre_1 GLOBAL(float, 0x8C3162ACu)       /* the square of how far each is from the middle of the arena */
#define from_centre_2 GLOBAL(float, 0x8C3162B0u)
#define edge          GLOBAL(float, 0x8C3161FCu)       /* and that of the edge */

/* His own in R0, and the opponent's in R1. */
static void both_from_centre(void) {
    spend(ROUTINE);
    AR0 = fighter_1;
    F0 = AR6 == AR0 ? from_centre_1 : from_centre_2;
    F1 = AR6 == AR0 ? from_centre_2 : from_centre_1;
}
PORT(8c137600, 24) { (void)c; both_from_centre(); }

/* Carry is set if he is at the edge, and further out than the opponent. */
PORT(8c137540, 48) {
    (void)c;
    spend(ROUTINE);
    both_from_centre();
    if (F1 > F0) {
        set_flag(CARRY, 0);
        return;
    }
    F2 = edge - F0;
    F1 = edge - 10.0f;
    set_flag(CARRY, F0 > F1);
}

/* The same of the opponent, from his side. */
void test_opponent_at_edge(void) {
    spend(ROUTINE);
    both_from_centre();
    if (F0 > F1) {
        both_from_centre();
        F2 = F1;
        set_flag(CARRY, 0);
        return;
    }
    AR0 = fighter_1;
    F0 = AR6 == AR0 ? from_centre_2 : from_centre_1;
    F2 = edge - F0;
    F1 = edge - 10.0f;
    set_flag(CARRY, F0 > F1);
}
PORT(8c137460, 72) { (void)c; test_opponent_at_edge(); }

/* If he is further out than the opponent, and nearer to the edge than R2, both move away from it a little. */
#define arena_radius GLOBAL(float, 0x8C3161F8u)
#define MOVE_IN 0x8C09CE80u
static void both_move_in(void) { spend(ROUTINE); process_start(MOVE_IN, 20); }
PORT(8c09ce60, 8000) { (void)c; both_move_in(); }
void watch_edge(void) {
    spend(ROUTINE);
    both_from_centre();
    float mine = F0;
    if (F1 > mine) return;
    F3 = arena_radius - F2;
    F2 = mine;
    if (root_of(mine) > F3) both_move_in();
}
PORT(8c09cdc0, 8100) { (void)c; watch_edge(); }

/* ---- how he stands and moves -------------------------------------------------------------------------------------- */

/* The direction to the opponent: (R4, R5). */
static void direction_to_opponent(void) {
    spend(ROUTINE);
    AR0 = SELF->toward_x;
    R4 = *VIEW(uint32_t, AR0);
    AR0 = SELF->toward_z;
    R5 = *VIEW(uint32_t, AR0);
}
PORT(8c139da0, 24) { (void)c; direction_to_opponent(); }

/* That fast towards him, or away with a negative speed. */
void go_towards(float speed) {
    spend(ROUTINE);
    uint32_t ar0 = AR0;
    direction_to_opponent();
    F4 = F4 * speed;
    F5 = speed * F5;
    OBJECT(AR6)->velocity.x = F4;
    OBJECT(AR6)->velocity.z = F5;
    AR0 = ar0;
}
PORT(8c138ee0, 48) { (void)c; go_towards(F0); }

/* That fast to the right on the screen, along the line between the two. */
PORT(8c139c40, 48) {
    (void)c;
    spend(ROUTINE);
    float speed = sides_swapped ? -F0 : F0;
    direction_to_opponent();
    int back = 0.0f > speed, left = 0.0f > F4;
    F0 = speed = back ? -speed : speed;
    if (back != left) {
        F4 = -F4;
        F5 = -F5;
    }
    F4 = F4 * speed;
    F5 = speed * F5;
    OBJECT(AR6)->velocity.x = F4;
    OBJECT(AR6)->velocity.z = F5;
}

static void speed_up(float times) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    F1 = o->velocity.x * times;
    F2 = times * o->velocity.z;
    o->velocity.x = F1;
    o->velocity.z = F2;
}
PORT(8c1391a0, 24) { (void)c; speed_up(F0); }

/* Both go towards the middle of the arena for ten frames, and get slower. */
PORT(8c09ce80, 400) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        AR5 = fighter_1;
        AR6 = fighter_2;
        F0 = -(OBJECT(AR5)->position.x * 0.03f);
        F1 = -(OBJECT(AR5)->position.z * 0.03f);
        OBJECT(AR5)->velocity.x = OBJECT(AR6)->velocity.x = F0;
        OBJECT(AR5)->velocity.z = OBJECT(AR6)->velocity.z = F1;
        R5 = 10;
    } else {
        AR6 = fighter_1;
        speed_up(F0 = 0.9f);
        AR6 = fighter_2;
        speed_up(F0 = 0.9f);
        if (!--R5) {
            fighter_stop(AR6 = fighter_1);
            fighter_stop(AR6 = fighter_2);
            process_end();
            return;
        }
        spend(36);
    }
    process_sleep(1, MOVE_IN, 1);
}

/* Four floats at AR0: how fast he goes towards the opponent, to the side and up, and how much faster he falls. */
void go_four_ways(void) {
    spend(ROUTINE);
    const float *speed = VIEW(struct { float of[4]; }, AR0)->of;
    AR1 = SELF->toward_x;
    AR2 = SELF->toward_z;
    float x = *VIEW(float, AR1), z = *VIEW(float, AR2);
    R4 = sides_swapped;
    F6 = speed[0];
    F7 = speed[1];
    F2 = z;
    F3 = x;
    int left = 0.0f > x;
    if (left == !sides_swapped) F3 = -F3;
    else F2 = -F2;
    if (sides_swapped && !left) spend(13);
    F2 = F2 * F7;
    F3 = F3 * F7;
    F0 = F6 * x + F2;
    F1 = F3 + F6 * z;
    struct object *o = OBJECT(AR6);
    o->velocity.x = F0;
    o->velocity.z = F1;
    o->velocity.y = speed[2];
    o->fall = F0 = speed[3];
    AR0 += 4;
}
PORT(8c139400, 48) { (void)c; go_four_ways(); }

/* He is at once R0 higher, and R1 nearer to the opponent. */
void shift_towards(void) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    o->position.y = F0 + o->position.y;
    float x = F0 = F1 * *VIEW(float, SELF->toward_x);
    AR0 = SELF->toward_z;
    F2 = F1 * *VIEW(float, AR0);
    o->position.x = o->position.x + x;
    o->position.z = F1 = F2 + o->position.z;
}
PORT(8c139560, 24) { (void)c; shift_towards(); }

/* The opponent goes that fast along the line between the two as the screen shows it, away from the fighter. */
#define along_line GLOBAL(struct flat, 0x8C31621Cu)
static void far_from(float x, float z) {
    spend(ROUTINE);
    F3 = OBJECT(AR6)->position.x - x;
    F4 = OBJECT(AR6)->position.z - z;
    F3 = F3 * F3;
    F4 = F4 * F4 + F3;
}
PORT(8c09f3c0, 24) { (void)c; far_from(F1, F2); }
void send_opponent_away(void) {
    spend(ROUTINE);
    float speed = F0;
    AR0 = SELF->opponent;
    F1 = OBJECT(AR0)->position.x;
    F2 = OBJECT(AR0)->position.z;
    far_from(F1, F2);
    F5 = F4;
    F1 = along_line.x * speed + F1;
    F2 = speed * along_line.z + F2;
    far_from(F1, F2);
    if (!(F4 > F5)) speed = -speed;
    F0 = speed;
    F3 = along_line.x * speed;
    F4 = speed * along_line.z;
    OBJECT(AR0)->velocity.x = F3;
    OBJECT(AR0)->velocity.z = F4;
}
PORT(8c09f2a0, 72) { (void)c; send_opponent_away(); }

/* He stops where he is, or on the ground. */
void fighter_stop(ref object) {
    spend(ROUTINE);
    struct object *o = OBJECT(object);
    o->velocity = (struct vector){0, 0, 0};
    o->fall = 0.0f;
    object_stop_turning(object);
}
void fighter_stand(ref object) {
    spend(ROUTINE);
    OBJECT(object)->position.y = OBJECT(object)->ground;
    fighter_stop(object);
}
PORT(8c1392a0, 24) { (void)c; object_stop_turning(AR6); }
PORT(8c139240, 48) { (void)c; fighter_stop(AR6); }
PORT(8c139200, 72) { (void)c; fighter_stand(AR6); }
PORT(8c1392e0, 72) { (void)c; spend(ROUTINE); fighter_stop(SELF->opponent); }
PORT(8c1398a0, 24) {
    (void)c;
    spend(ROUTINE);
    OBJECT(AR6)->angles = OBJECT(AR6)->spin = (struct vector){0, 0, 0};
    R0 = 0;
}

/* The moves a player has now: AR0. */
#define ALL_MOVES 0x000CB805u
static void set_moves(void) {
    spend(ROUTINE);
    if (!is_human(AR6)) return;
    AR1 = AR6 == fighter_1 ? GLOBAL(ref, 0x8C32E00Cu) : GLOBAL(ref, 0x8C32E010u);
    *EDIT(uint32_t, AR1) = AR0;
}

static void clear_hook(void) { spend(ROUTINE); R0 = OBJECT(AR6)->hook = 0; }
PORT(8c13a1a0, 24) { (void)c; clear_hook(); }
PORT(8c0a8100, 24) { spend(ROUTINE); AR2 = OBJECT(AR6)->hook = c->r[4]; }

/* A hook that lets him slide to a stop. */
PORT(8c13a0e0, 72) {
    (void)c;
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    F0 = o->velocity.x * 0.9f;
    F1 = o->velocity.z * 0.9f;
    o->velocity.x = F0;
    o->velocity.z = F1;
    F1 = F1 * F1 + F0 * F0;
    spend(ROUTINE);
    F0 = 0.001f;
    if (F1 > F0) return;
    clear_hook();
    F0 = 0.0f;
    o->velocity.x = o->velocity.z = 0.0f;
}

/* He turns to the opponent. */
void turn_to_opponent(void) {
    spend(ROUTINE);
    AR0 = AR6 == fighter_1 ? fighter_2 : fighter_1;
    struct object *o = OBJECT(AR6);
    const struct object *other = OBJECT(AR0);
    F3 = other->position.x - o->position.x;
    F2 = other->position.z - o->position.z;
    float angle = direction_of(F2, F3);
    R1 = o->flags;
    if (!(o->flags & MIRRORED)) angle = -angle;
    o->angles.y = angle_wrap_r0(angle);
}
PORT(8c139ee0, 72) { (void)c; turn_to_opponent(); }

/* The opponent is put where he is, turned the same way. */
PORT(8c137f80, 24) {
    (void)c;
    spend(ROUTINE);
    AR4 = SELF->opponent;
    struct object *to = OBJECT(AR4);
    const struct object *from = OBJECT(AR6);
    to->position = from->position;
    to->angles = from->angles;
    to->spin = from->spin;
    F0 = to->spin.z;
}

/* ---- flags ---------------------------------------------------------------------------------------------------------- */

/* Bits of his state. The original keeps R4 on its stack meanwhile. */
void state_set(uint32_t bits) {
    spend(2 * ROUTINE);
    R1 = OBJECT(AR6)->state |= bits;
}
void state_clear(uint32_t bits) {
    spend(ROUTINE);
    R1 = OBJECT(AR6)->state &= ~bits;
}
PORT(8c138c40, 24) {
    (void)c;
    spend(ROUTINE);
    R1 = OBJECT(AR6)->state |= R4;
    R4 = stack_pop();
}
PORT(8c138a80, 48) { (void)c; state_set(0x200); }
PORT(8c138ac0, 48) { (void)c; state_set(0x80); }
PORT(8c138b00, 48) { (void)c; state_set(8); }
PORT(8c138bc0, 48) { (void)c; state_set(4); }
PORT(8c138c00, 48) { (void)c; state_set(1); }
PORT(8c138ce0, 24) { (void)c; state_clear(0x80); }
PORT(8c138d20, 24) { (void)c; state_clear(8); }
PORT(8c138d60, 24) { (void)c; state_clear(0x20); }
PORT(8c138da0, 24) { (void)c; state_clear(0x40); }
PORT(8c138de0, 24) { (void)c; state_clear(4); }
PORT(8c138e20, 24) { (void)c; state_clear(1); }

static void turn_over(void) { spend(ROUTINE); R0 = OBJECT(AR6)->flags ^= MIRRORED; }
PORT(8c138e60, 24) { (void)c; turn_over(); }
PORT(8c138ea0, 24) { (void)c; spend(ROUTINE); R0 = OBJECT(AR6)->flags |= MIRRORED; }
PORT(8c138a40, 24) { (void)c; spend(ROUTINE); OBJECT(AR6)->flags &= ~4u; }

PORT(8c138100, 200) {
    (void)c;
    spend(ROUTINE);
    AR0 = AR6;
    object_stop(AR0);
    fighter_stop(AR6);
    state_set(4);
}

/* The right way round, and turned to the opponent. */
void face_opponent(void) {
    spend(ROUTINE);
    if (!looks_at_opponent()) turn_over();
    turn_to_opponent();
}
PORT(8c139600, 200) { (void)c; face_opponent(); }

/* With his back to the opponent. */
static void face_away(void) { spend(ROUTINE); face_opponent(); turn_over(); }
PORT(8c139660, 300) { (void)c; face_away(); }

/* A blow drives him R0 fast: negative is away from the opponent. If that one looks the other way the blow was from
 * behind him, so it goes the other way too, and he turns his back. */
static int opponent_on_right_kept(void) {
    spend(ROUTINE);
    uint32_t r0 = R0, r1 = R1;
    int right = opponent_on_right();
    R1 = r1;
    R0 = r0;
    return right;
}
PORT(8c1390c0, 48) { (void)c; opponent_on_right_kept(); }
void driven(void) {
    spend(ROUTINE);
    float speed = F0;
    F1 = -speed;
    AR0 = SELF->opponent;
    R2 = OBJECT(AR0)->flags;
    int left = (OBJECT(AR0)->flags & MIRRORED) != 0;
    if (opponent_on_right_kept() != left) {
        speed = -speed;
        face_away();
    }
    go_towards(F0 = speed);
}
PORT(8c138fa0, 500) { (void)c; driven(); }

/* His first part goes up by R0 and he himself down, so that he stays where he is. */
static void shift_height(float by) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    AR0 = o->parts;
    PART(AR0)->position.y = by + PART(AR0)->position.y;
    o->position.y = F1 = o->position.y - by;
}
PORT(8c1027e0, 24) { (void)c; shift_height(F0); }

/* An animation may have lifted the part. That height becomes his own. */
static void settle_height(void) {
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->parts;
    F0 = PART(AR0)->position.y;
    if (PART(AR0)->position.y != 0.0f) shift_height(F0 = -F0);
}
PORT(8c102780, 48) { (void)c; settle_height(); }

/* He is about to do something else. */
void fighter_ready(void) {
    spend(ROUTINE);
    AR0 = AR6;
    object_stop(AR0);
    state_set(1);
    spend(ROUTINE);
    AR0 = ALL_MOVES;
    set_moves();
    clear_hook();
    F0 = OBJECT(AR6)->angles.x = 0.0f;
    settle_height();
    face_opponent();
}
PORT(8c0e5920, 600) { (void)c; fighter_ready(); }

/* The same, but he looks the way he did. */
void fighter_ready_kept(void) {
    spend(ROUTINE);
    R0 = OBJECT(AR6)->flags & MIRRORED;
    uint32_t mirrored = R0;
    fighter_ready();
    R0 = mirrored;
    R1 = (OBJECT(AR6)->flags & ~(uint32_t)MIRRORED) | mirrored;
    OBJECT(AR6)->flags = R1;
}
PORT(8c0e32a0, 700) { (void)c; fighter_ready_kept(); }

/* He comes down on the ground, with a cloud of dust, a shake and a sound. */
static void dust_at(void) {
    spend(ROUTINE);
    process_start(0x8C093720u, 562);
    EDIT(struct process, AR0)->local[0] = R3;
    EDIT(struct process, AR0)->local[1] = R4;
}
PORT(8c0936c0, 8000) { (void)c; dust_at(); }
void fighter_lands(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t ar7 = AR7;
    AR7 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    R0 = 1;
    play_by_character(c);
    if (LEAVE) return;
    AR7 = ar7;
    F3 = OBJECT(AR6)->position.x;
    F4 = OBJECT(AR6)->position.z;
    dust_at();
    shake(0);
    play_from_list(c, SOUNDS_1, 19);
}
PORT(8c0dab40, 200000) { fighter_lands(c); }

/* ---- his animations --------------------------------------------------------------------------------------------------- */

/* A character has his tables in the program, or in data of his own that is loaded for him. */
ref own_table(uint32_t number) {
    spend(ROUTINE);
    return AR0 = *VIEW(ref, SELF->data + number);
}
PORT(8c13dc40, 24) { (void)c; own_table(R0); }

/* The table of his animations: R0. */
static ref own_animations(void) {
    spend(ROUTINE);
    if (SELF->data) return R0 = own_table(4);
    R0 = AR7 == fighter_1_process ? character_1 : character_2;
    AR0 = R0 + 0x000CB84Bu;
    return R0 = HALVED(*VIEW(uint32_t, AR0));
}
PORT(8c139a60, 48) { (void)c; own_animations(); }

/* He stands as in the first of them. */
PORT(8c138700, 9700) {
    spend(ROUTINE);
    AR1 = own_animations();
    R0 = 0;
    object_animate(AR6, AR1, 0);
    frame_show(c);
    if (!LEAVE) fighter_stand(AR6);
}

/* Walking: one animation towards the opponent, and another away from him, more slowly. */
PORT(8c13a5c0, 220) {
    (void)c;
    spend(ROUTINE);
    AR0 = AR6;
    object_start(AR6);
    test_nearer();
    int nearer = (FLAGS & CARRY) != 0;
    float pace = F0 = nearer ? 1.0f : 0.7f;
    speed_up(pace);
    R1 = SELF->data;
    if (R1) {
        AR2 = R1;
        AR3 = nearer ? VIEW(ref, R1)[5] : VIEW(ref, R1)[6];
    } else {
        if (!nearer) R1 = 24;
        AR3 = R1 + 0x000CB81Bu;
        R1 = SELF->character;
        AR3 = HALVED(*VIEW(uint32_t, R1 + AR3));
    }
    OBJECT(AR6)->animation = AR3;
    OBJECT(AR6)->frame = 0;
    R0 = 0;
}

/* One of two or three things, as he has data of his own or not: AR1. */
PORT(8c0a7fc0, 24) { spend(ROUTINE); R0 = SELF->data; AR1 = c->r[R0 ? 5 : 4]; }
PORT(8c0a8000, 48) {
    spend(ROUTINE);
    AR1 = c->r[4];
    if (!SELF->data) return;
    own_table(4);
    AR1 = GLOBAL(ref, 0x8C32E430u) == AR0 ? c->r[6] : c->r[5];
}

/* ---- small things ------------------------------------------------------------------------------------------------------- */

/* How fast he goes up, and how much faster he falls every frame. */
PORT(8c0a81e0, 24) { spend(ROUTINE); OBJECT(AR6)->velocity.y = kr_f(c, 4); OBJECT(AR6)->fall = kr_f(c, 5); }
PORT(8c0a8220, 72) {
    spend(ROUTINE);
    go_towards(F0 = kr_f(c, 4));
    OBJECT(AR6)->velocity.y = kr_f(c, 5);
    OBJECT(AR6)->fall = F0 = kr_f(c, 6);
}
PORT(8c0a82e0, 24) { spend(ROUTINE); R0 = c->fr[4]; }

PORT(8c137c20, 72) { (void)c; set_moves(); }
PORT(8c137ca0, 96) { (void)c; spend(ROUTINE); AR0 = ALL_MOVES; set_moves(); }

/* How long ago something happened to him, by number: R0. */
static uint32_t frames_since(uint32_t what) {
    spend(ROUTINE);
    AR0 = 0x000C5521u + 2 * what + (AR6 != fighter_1);
    R1 = *VIEW(uint32_t, AR0);
    return R0 = frames_passed - R1;
}
PORT(8c136440, 24) { (void)c; frames_since(R0); }

/* Shinnok can borrow another fighter's moves. After ten seconds, or when the round is over, he is himself again. */
enum { SHINNOK = 6 };
PORT(8c1360a0, 100200) {
    spend(ROUTINE);
    R0 = AR6 == fighter_1 ? character_1 : character_2;
    if (R0 != SHINNOK) return;
    R1 = SELF->character;
    if (R1 == SHINNOK) return;
    R0 = GLOBAL(uint32_t, 0x8C31622Cu);
    if (!R0) {
        frames_since(5);
        if ((int32_t)R0 <= 599) return;
    }
    GLOBAL(uint8_t, 0x8C3376C8u) = 1;
    SELF->character = SHINNOK;
    play_from_list(c, SOUNDS_4, 44);
    if (LEAVE) return;
    spend(ROUTINE);
    OBJECT(AR6)->flags &= ~4u;
}

/* Running takes R0 off his meter, which begins to fill again after R1 frames. One of the kodes makes it endless. */
PORT(8c138280, 72) {
    (void)c;
    spend(ROUTINE);
    R2 = kodes;
    if (R2 & ENDLESS_RUN) return;
    of_player(REF(0x8C316230u), REF(0x8C316234u));
    *EDIT(uint32_t, AR0) = R1;
    of_player(REF(0x8C316258u), REF(0x8C31625Cu));
    float *meter = EDIT(float, AR0);
    float left = *meter - F0;
    *meter = F1 = 0.0f > left ? 0.0f : left;
}
