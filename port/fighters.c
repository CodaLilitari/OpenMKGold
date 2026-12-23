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
void test_right_held(void) { spend(ROUTINE); test_button(RIGHT); AR0 = fighter_1; }
void test_left_held(void) { spend(ROUTINE); test_button(LEFT); AR0 = fighter_1; }
PORT(8c136f00, 48) { (void)c; test_right_held(); }
PORT(8c136fa0, 48) { (void)c; test_left_held(); }
void test_block_held(void) {                       /* not by the computer */
    spend(ROUTINE);
    if (is_human(AR6)) test_button(BLOCK);
    else set_flag(CARRY, 0);
}
PORT(8c136e40, 96) { (void)c; test_block_held(); }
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
int opponent_on_right(void) {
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

/* Does the player hold the stick away from the opponent? Not while the fighter may not turn. */
void holds_back(void) {
    spend(ROUTINE);
    R1 = OBJECT(AR6)->state;
    if (R1 & 8) {
        set_flag(CARRY, 0);
        return;
    }
    test_button(opponent_on_right() ? LEFT : RIGHT);
}
PORT(8c136d40, 96) { (void)c; holds_back(); }
/* And the opponent's player from him? */
void opponent_holds_back(kr_ctx *c) { spend(ROUTINE); opponent_calls(c, 0x8C136D40u); }
PORT(8c136d20, 200) { opponent_holds_back(c); }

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
PORT(8c1371e0, 48) { (void)c; he_in_air(); }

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
void test_nearer(void) {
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
/* He takes a blow just now: what he does is one of those. */
void test_opponent_open(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    R0 = VIEW(struct process, AR0)->doing & 0xF000;
    set_flag(CARRY, R0 == 0x4000);
}
PORT(8c136620, 24) { (void)c; test_opponent_open(); }

/* How many blows he has taken in a row. */
uint32_t opponent_blows(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent_process;
    return R0 = VIEW(struct process, AR0)->blows;
}
PORT(8c137f00, 24) { (void)c; opponent_blows(); }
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
/* Can nothing hurt him just now? */
void opponent_safe(void) {
    spend(ROUTINE);
    AR1 = SELF->opponent;
    R1 = OBJECT(AR1)->state;
    set_flag(CARRY, (R1 & 4) != 0);
}
PORT(8c1367a0, 24) { (void)c; opponent_safe(); }

/* ---- the edge of the arena -------------------------------------------------------------------------------------- */

/* His own in R0, and the opponent's in R1. */
static void both_from_centre(void) {
    spend(ROUTINE);
    AR0 = fighter_1;
    F0 = AR6 == AR0 ? from_centre_1 : from_centre_2;
    F1 = AR6 == AR0 ? from_centre_2 : from_centre_1;
}
PORT(8c137600, 24) { (void)c; both_from_centre(); }

/* Carry is set if he is at the edge, and further out than the opponent. */
void test_at_edge(void) {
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

PORT(8c137540, 48) { (void)c; test_at_edge(); }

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
void both_move_in(void) { spend(ROUTINE); process_start(MOVE_IN, 20); }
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
void direction_to_opponent(void) {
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
void go_right(float speed) {
    spend(ROUTINE);
    if (sides_swapped) speed = -speed;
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

PORT(8c139c40, 48) { (void)c; go_right(F0); }

void speed_up(float times) {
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
void look_straight(void) {
    spend(ROUTINE);
    OBJECT(AR6)->angles = OBJECT(AR6)->spin = (struct vector){0, 0, 0};
    R0 = 0;
}
PORT(8c1398a0, 24) { (void)c; look_straight(); }
void look_ahead(void) {
    spend(ROUTINE);
    OBJECT(AR6)->angles = (struct vector){0.0f, F0 = 4.78f, 0.0f};
}

/* What the buttons do for a player now: AR0 has a routine for each of high punch, low punch, block, high kick, low kick and
 * run, or 0. */
void set_moves(void) {
    spend(ROUTINE);
    if (!is_human(AR6)) return;
    AR1 = AR6 == fighter_1 ? GLOBAL(ref, 0x8C32E00Cu) : GLOBAL(ref, 0x8C32E010u);
    *EDIT(uint32_t, AR1) = AR0;
}

#define NO_MOVES 0x000CB805u
void no_moves(void) { spend(ROUTINE); AR0 = NO_MOVES; set_moves(); }

void clear_hook(void) { spend(ROUTINE); R0 = OBJECT(AR6)->hook = 0; }
PORT(8c13a1a0, 24) { (void)c; clear_hook(); }
void set_hook(uint32_t routine) { spend(ROUTINE); AR2 = OBJECT(AR6)->hook = routine; }
PORT(8c0a8100, 24) { set_hook(c->r[4]); }

/* A hook that lets him slide to a stop. */
PORT(8c13a0c0, 48) { (void)c; spend(ROUTINE); set_hook(SLIDE); }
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
static void opponent_to_him(void) {
    spend(ROUTINE);
    AR4 = SELF->opponent;
    struct object *to = OBJECT(AR4);
    const struct object *from = OBJECT(AR6);
    to->position = from->position;
    to->angles = from->angles;
    to->spin = from->spin;
    F0 = to->spin.z;
}
PORT(8c137f80, 24) { (void)c; opponent_to_him(); }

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

void turn_over(void) { spend(ROUTINE); R0 = OBJECT(AR6)->flags ^= MIRRORED; }
PORT(8c138e60, 24) { (void)c; turn_over(); }
PORT(8c138ea0, 24) { (void)c; spend(ROUTINE); R0 = OBJECT(AR6)->flags |= MIRRORED; }
PORT(8c138a40, 24) { (void)c; spend(ROUTINE); OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN; }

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
void face_away(void) { spend(ROUTINE); face_opponent(); turn_over(); }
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
void shift_height(float by) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    AR0 = o->parts;
    PART(AR0)->position.y = by + PART(AR0)->position.y;
    o->position.y = F1 = o->position.y - by;
}
PORT(8c1027e0, 24) { (void)c; shift_height(F0); }

/* An animation may have lifted the part. That height becomes his own. */
void settle_height(void) {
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
    no_moves();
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
void dust_at(void) {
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

/* His tables are the character's, or those of the weapon in his hand. */
ref own_table(uint32_t number) {
    spend(ROUTINE);
    return AR0 = *VIEW(ref, SELF->weapon + number);
}
PORT(8c13dc40, 24) { (void)c; own_table(R0); }

/* The table of his animations: R0. */
ref own_animations(void) {
    spend(ROUTINE);
    if (SELF->weapon) return R0 = own_table(4);
    R0 = AR7 == fighter_1_process ? character_1 : character_2;
    AR0 = R0 + 0x000CB84Bu;
    return R0 = HALVED(*VIEW(uint32_t, AR0));
}
PORT(8c139a60, 48) { (void)c; own_animations(); }

/* He stands as in the first of them. */
void stand_as_first(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = own_animations();
    R0 = 0;
    object_animate(AR6, AR1, 0);
    frame_show(c);
    if (!LEAVE) fighter_stand(AR6);
}
PORT(8c138700, 9700) { stand_as_first(c); }

/* Walking: one animation towards the opponent, and another away from him, more slowly. */
void walks(void) {
    spend(ROUTINE);
    AR0 = AR6;
    object_start(AR6);
    test_nearer();
    int nearer = (FLAGS & CARRY) != 0;
    float pace = F0 = nearer ? 1.0f : 0.7f;
    speed_up(pace);
    R1 = SELF->weapon;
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

PORT(8c13a5c0, 220) { (void)c; walks(); }

/* One of two or three things, as he has a weapon or not: AR1. */
PORT(8c0a7fc0, 24) { spend(ROUTINE); R0 = SELF->weapon; AR1 = c->r[R0 ? 5 : 4]; }
void animation_of_three(ref plain, ref armed, ref other) {
    spend(ROUTINE);
    AR1 = plain;
    if (!SELF->weapon) return;
    own_table(4);
    AR1 = GLOBAL(ref, 0x8C32E430u) == AR0 ? other : armed;
}
PORT(8c0a8000, 48) { animation_of_three(c->r[4], c->r[5], c->r[6]); }

/* ---- small things ------------------------------------------------------------------------------------------------------- */

/* How fast he goes up, and how much faster he falls every frame. */
void rise(float up, float fall) { spend(ROUTINE); OBJECT(AR6)->velocity.y = up; OBJECT(AR6)->fall = F0 = fall; }
void leap(float ahead, float up, float fall) {
    spend(ROUTINE);
    go_towards(F0 = ahead);
    OBJECT(AR6)->velocity.y = up;
    OBJECT(AR6)->fall = F0 = fall;
}
PORT(8c0a81e0, 24) { rise(kr_f(c, 4), kr_f(c, 5)); }
PORT(8c0a8220, 72) { leap(kr_f(c, 4), kr_f(c, 5), kr_f(c, 6)); }
PORT(8c0a82e0, 24) { spend(ROUTINE); R0 = c->fr[4]; }

PORT(8c137c20, 72) { (void)c; set_moves(); }
PORT(8c137ca0, 96) { (void)c; no_moves(); }

/* How long ago something happened to him, by number: R0. */
uint32_t frames_since(uint32_t what) {
    spend(ROUTINE);
    AR0 = 0x000C5521u + 2 * what + (AR6 != fighter_1);
    R1 = *VIEW(uint32_t, AR0);
    return R0 = frames_passed - R1;
}
PORT(8c136440, 24) { (void)c; frames_since(R0); }
void happens_now(uint32_t what) {
    spend(ROUTINE);
    AR0 = 0x000C5521u + 2 * what;
    R0 = AR6 != fighter_1;
    AR0 += R0;
    *EDIT(uint32_t, AR0) = R0 = frames_passed;
}
PORT(8c1363c0, 24) { (void)c; happens_now(R0); }

/* Shinnok can borrow another fighter's moves. After ten seconds, or when the round is over, he is himself again. */
void shinnok_again(kr_ctx *c) {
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
    OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
}

PORT(8c1360a0, 100200) { shinnok_again(c); }

/* Running takes R0 off his meter, which begins to fill again after R1 frames. One of the kodes makes it endless. */
void empty_run_meter(void) {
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
PORT(8c138280, 72) { (void)c; empty_run_meter(); }
void empty_whole_run_meter(void) { spend(ROUTINE); F0 = 1.0f; R1 = 40; empty_run_meter(); }
PORT(8c138380, 100) { (void)c; empty_whole_run_meter(); }
PORT(8c138360, 200) { spend(ROUTINE); opponent_calls(c, 0x8C138380u); }

/* ---- the end of a move, and of a round -------------------------------------------------------------------------------------- */

/* A move is over: he can do anything again, and has not been hit yet. */
enum { TRANSFORMED = 0x2E8 };                      /* bits of his state */
#define MOVES_THEN 0x000C904Du
void fighter_free(kr_ctx *c) {
    spend(ROUTINE);
    R1 = 0;
    R0 = SELF->blows;
    if ((int32_t)R0 > 2) {                         /* the other one's blows are counted on the screen */
        port_call(c, 0x8C1361A0u);
        if (LEAVE) return;
    }
    state_clear(1);
    state_clear(4);
    R1 = OBJECT(AR6)->state &= ~(uint32_t)TRANSFORMED;
    face_opponent();
    OBJECT(AR6)->hook = 0;
    SELF->blows = 0;
    SELF->doing = 0;
    SELF->damage = 0.0f;
    F0 = 1.0f;
    AR1 = REF(0x8C316210u);
    AR0 = AR6 == fighter_1 ? REF(0x8C31620Cu) : AR1;
    *EDIT(float, AR0) = 1.0f;                      /* and blows take off as much as ever */
    shinnok_again(c);
    if (LEAVE) return;
    AR0 = MOVES_THEN;
    R0 = SELF->weapon;
    if (R0) own_table(R0 = 3);
    set_moves();
}
PORT(8c135f20, 300000) { fighter_free(c); }

/* Who has won the round: AR2, and his process AR3. R0 is how many he has won now. */
void find_winner(void) {
    spend(ROUTINE);
    R0 = round_winner;
    int first = round_winner == 1;
    AR0 = REF(0x8C316270u);
    AR2 = first ? fighter_1 : fighter_2;
    AR3 = first ? fighter_1_process : fighter_2_process;
    AR1 = first ? REF(0x8C31626Cu) : AR0;
    R0 = *VIEW(uint32_t, AR1);
    if (GLOBAL(uint32_t, 0x8C3377A8u)) R0 = GLOBAL(uint32_t, 0x8C3369A0u);
}
PORT(8c1383c0, 24) { (void)c; find_winner(); }

/* If the round has a winner, the loser falls or stands dizzy, and the winner stops. Then whoever asks is to return. */
static void go_into_r0(kr_ctx *c) { go_into(c, R0); }
int round_is_over(kr_ctx *c) {
    spend(ROUTINE);
    R0 = round_winner;
    if (round_winner) {
        uint32_t ar0 = AR0;
        find_winner();
        AR0 = ar0;
        R0 = 63;
        if (AR6 == AR2) {
            R0 = no_blows;
            if (no_blows) R0 = 62;
        }
        if (R0) {
            set_flag(ZERO, 0);
            port_hold(c, go_into_r0);
            return 1;
        }
    }
    set_flag(ZERO, 1);
    return 0;
}
PORT(8c138480, 200000) { c->r[0] = (uint32_t)round_is_over(c); }

/* Goes into another state from the outside: R0 of the list. */
void put_into(uint32_t state) {
    spend(ROUTINE);
    AR0 = AR6 == fighter_1 ? fighter_1_process : fighter_2_process;
    AR1 = *VIEW(uint32_t, STATES + state);
    spend(ROUTINE);
    process_restart();
    uint32_t ar7 = AR7;
    AR7 = AR0;
    fighter_ready();
    AR7 = ar7;
}
PORT(8c139fe0, 900) { (void)c; put_into(R0); }

/* ---- the opponent, and where the two are ------------------------------------------------------------------------------------- */

/* For a throw: both stop, the opponent stands where he does and looks the same way, and cannot be hit. */
void take_hold(kr_ctx *c) {
    spend(ROUTINE);
    state_set(1);
    fighter_stop(AR6);
    spend(ROUTINE);
    fighter_stop(SELF->opponent);
    AR0 = SELF->opponent;
    R0 = OBJECT(AR0)->flags;
    R1 = OBJECT(AR6)->flags & MIRRORED;
    R0 = (R0 & ~(uint32_t)MIRRORED) | R1;
    OBJECT(AR0)->flags = R0;
    opponent_to_him();
    opponent_calls(c, 0x8C138AC0u);
    if (LEAVE) return;
    direction_to_opponent();
    along_line.x = F4;
    along_line.z = F5;
    GLOBAL(float, 0x8C316224u) = OBJECT(AR6)->position.x;
    F0 = GLOBAL(float, 0x8C316228u) = OBJECT(AR6)->position.z;
}
PORT(8c138160, 1000) { take_hold(c); }

/* R0 in front of him, and R1 higher. */
void opponent_in_front(void) {
    spend(ROUTINE);
    AR0 = SELF->opponent;
    struct object *other = OBJECT(AR0);
    const struct object *o = VIEW(struct object, AR6);
    if (F1 != 0.0f) other->position.y = F2 = o->position.y + F1;
    AR1 = SELF->toward_x;
    AR2 = SELF->toward_z;
    F2 = F0 * *VIEW(float, AR1);
    F3 = F0 * *VIEW(float, AR2);
    other->position.x = F0 = F2 + o->position.x;
    other->position.z = F1 = F3 + o->position.z;
}
PORT(8c138780, 24) { (void)c; opponent_in_front(); }
void before_opponent(kr_ctx *c) { spend(ROUTINE); opponent_calls(c, 0x8C138780u); }
PORT(8c138760, 200) { before_opponent(c); }

/* One looks the same way as the other, or the opposite. */
static void look_back(ref object) { spend(ROUTINE); R0 = OBJECT(object)->flags ^= MIRRORED; }
void look_same_way(ref object) {
    spend(ROUTINE);
    OBJECT(object)->angles.y = OBJECT(AR6)->angles.y;
    R0 = OBJECT(AR6)->flags & MIRRORED;
    R1 = OBJECT(object)->flags & MIRRORED;
    if (R1 != R0) look_back(object);
}
void opponent_same_way(void) { spend(ROUTINE); AR0 = SELF->opponent; look_same_way(AR0); }
PORT(8c138940, 48) { (void)c; look_same_way(AR0); }
PORT(8c138900, 72) { (void)c; opponent_same_way(); }
PORT(8c1389c0, 24) { (void)c; look_back(AR0); }
PORT(8c1388c0, 120) { (void)c; spend(ROUTINE); opponent_same_way(); look_back(AR0); }
PORT(8c138860, 72) { (void)c; spend(ROUTINE); AR0 = AR6; AR6 = SELF->opponent; look_same_way(AR0); AR6 = AR0; }
PORT(8c138a00, 24) { (void)c; spend(ROUTINE); R0 = OBJECT(AR6)->flags |= HIDDEN; }

PORT(8c138b40, 48) { (void)c; state_set(0x20); }
PORT(8c138b80, 48) { (void)c; state_set(0x40); }
PORT(8c138ca0, 24) { (void)c; state_clear(0x200); }

/* How high he is over the ground, or the other one. */
static void height_of(ref fighter) {
    spend(ROUTINE);
    F1 = OBJECT(fighter)->position.y;
    F0 = OBJECT(fighter)->ground - F1;
}
void own_height(void) { spend(ROUTINE); AR0 = AR6; height_of(AR0); }
PORT(8c1370c0, 24) { (void)c; height_of(AR0); }
PORT(8c137080, 48) { (void)c; own_height(); }
void opponent_height(void) {
    spend(ROUTINE);
    AR0 = fighter_2;
    if (AR6 == AR0) AR0 = fighter_1;
    height_of(AR0);
}
PORT(8c137040, 48) { (void)c; opponent_height(); }

void own_from_centre(void) { spend(ROUTINE); F0 = AR6 == fighter_1 ? from_centre_1 : from_centre_2; }
PORT(8c1375c0, 24) { (void)c; own_from_centre(); }
void closing_in(void) { spend(ROUTINE); R0 = GLOBAL(uint32_t, AR6 == fighter_1 ? 0x8C3162A4u : 0x8C3162A8u); }
PORT(8c137f40, 24) { (void)c; closing_in(); }
/* The square of how far something is from the middle of the arena. */
void from_centre_of(ref object) {
    spend(ROUTINE);
    F0 = OBJECT(object)->position.x;
    F1 = OBJECT(object)->position.z;
    F0 = F0 * F0;
    F1 = F1 * F1;
    F0 = F1 + F0;
}
PORT(8c139e00, 24) { (void)c; from_centre_of(AR0); }

/* As an angle about the upright axis: to the opponent, or R7 more than of (R2, R3). */
PORT(8c139d40, 72) { (void)c; spend(ROUTINE); direction_to_opponent(); F2 = F4; F3 = F5; direction_of(F2, F3); }
PORT(8c139e60, 100) {
    (void)c;
    spend(ROUTINE);
    F2 = F7 + direction_of(F2, F3);
    float angle = F2;
    F3 = cosine_of(angle);
    sine_of(F2);
}
/* He goes to object AR5 with speed R5. */
void towards_ar5(void) {
    spend(ROUTINE);
    F0 = OBJECT(AR6)->position.x;
    F1 = OBJECT(AR6)->position.z;
    F2 = OBJECT(AR5)->position.x - F0;
    F3 = OBJECT(AR5)->position.z - F1;
    F2 = direction_of(F2, F3);
    F3 = F2;
    float across = F1 = sine_of(F2);
    F0 = F3;
    float along = cosine_of(F2);
    F0 = along * F5;
    F1 = F5 * across;
    OBJECT(AR6)->velocity.x = F0;
    OBJECT(AR6)->velocity.z = F1;
}
PORT(8c139960, 100) { (void)c; towards_ar5(); }

/* He looks to the camera's side. */
PORT(8c139900, 24) { (void)c; look_ahead(); }

/* His velocity, or his place, is put aside while he does not move, and comes back. */
static void put_aside(const struct vector *v) {
    memcpy(&SELF->spare[3], v, sizeof *v);
    R0 = SELF->spare[5];
    fighter_stop(AR6);
}
void put_velocity_aside(void) { spend(ROUTINE); put_aside(&OBJECT(AR6)->velocity); }
PORT(8c137ce0, 72) { (void)c; put_velocity_aside(); }
void put_place_aside(void) { spend(ROUTINE); put_aside(&OBJECT(AR6)->position); }
PORT(8c137da0, 72) { (void)c; put_place_aside(); }
void take_velocity_back(void) { spend(ROUTINE); memcpy(&OBJECT(AR6)->velocity, &SELF->spare[3], 12); R0 = SELF->spare[5]; }
PORT(8c137d40, 24) { (void)c; take_velocity_back(); }
void take_place_back(void) { spend(ROUTINE); memcpy(&OBJECT(AR6)->position, &SELF->spare[3], 12); R0 = SELF->spare[5]; }
PORT(8c137e00, 24) { (void)c; take_place_back(); }

/* ---- small things about characters ------------------------------------------------------------------------------------------- */

void test_character(uint32_t which) {       /* zero is set if he is that one */
    spend(ROUTINE);
    R0 = AR6 == fighter_1 ? character_1 : character_2;
    set_flag(ZERO, R0 == which);
}
PORT(8c136220, 24) { (void)c; test_character(SHINNOK); }
PORT(8c136280, 24) { (void)c; test_character(QUAN_CHI); }

PORT(8c1361a0, 200000) {                           /* a combination of blows, for the side it was not done to */
    spend(ROUTINE);
    of_player(0x8C0A7320u, 0x8C0A6FC0u);
    R0 = SELF->blows;
    F6 = SELF->damage;
    port_go_on(c, AR0);
}
PORT(8c136ba0, 100) {                               /* does the player hold up? */
    (void)c;
    spend(ROUTINE);
    if (!is_human(AR6)) {
        set_flag(CARRY, 0);
        return;
    }
    buttons();
    AR0 = fighter_1;
    R1 = AR6 == AR0 ? 1 : 1 << SECOND;
    set_flag(CARRY, (R1 & R0) != 0);
}
PORT(8c136380, 24) { (void)c; spend(ROUTINE); R0 = game_phase; if (R0 != 2) R0 = game_phase = 11; }
PORT(8c1362e0, 110000) {
    spend(ROUTINE);
    camera_does(18, 0x8C136340u);
    R2 = 60;
    play_numbered(c);
    if (!LEAVE) R0 = finish_timer = 4095;
}
PORT(8c136340, 100) { spend(ROUTINE); port_call(c, 0x8C0A5520u); if (!LEAVE) wait_forever(); }

/* A blow that only makes the opponent stagger: he gets R4 and AR4 to work with. */
PORT(8c138020, 62000) {
    spend(ROUTINE);
    R0 = 5;
    opponent_suffers(c);
    if (LEAVE) return;
    AR0 = SELF->opponent_process;
    EDIT(struct process, AR0)->r4 = R4;
    EDIT(struct process, AR0)->ar4 = AR4;
}
PORT(8c1380a0, 1000) {                             /* he does nothing any more */
    spend(ROUTINE);
    for_opponent(c, 0x8C138100u);
    if (LEAVE) return;
    AR1 = WAIT_FOREVER;
    opponent_does(c);
}
