/* The arcade game's ladder: five towers of opponents, of which the player chooses one and then climbs it. Each storey is a
 * block with four faces, and the player can turn the tower, so that he meets others.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {                                             /* processes */
    LADDER = 0x8C0E8F40u, LOOKS_AT_ALL = 0x8C0E97A0u, TIME_RUNS_OUT = 0x8C0E9A20u, LAMP_BLINKS = 0x8C0E9AC0u, JOINS = 0x8C0E9F00u,
    HAS_CHOSEN = 0x8C0EA0C0u, TELLS_LATER = 0x8C0EA460u, MAY_GO_ON_SOON = 0x8C0EA500u, TURNS_TOWER = 0x8C0EA580u,
    CLIMBS = 0x8C0EA740u, CAMERA_CLIMBS = 0x8C0EA780u, FACE_CLIMBS = 0x8C0EA920u, HAS_WON_ALL = 0x8C0EBAC0u, FOLLOWS = 0x8C0EC320u,
};
enum { STAGE = 11, FIRST_TOWER = 594, LAMP = 596, TOWERS_NAME = 623, HIS_FACE = 621, ALL_TOWERS = 5, LADDER_PHASE = 9 };

#define chosen      GLOBAL(uint32_t, 0x8C324734u)          /* the tower, from 0 to 4 */
#define tower_turns GLOBAL(ref, 0x8C324738u)               /* a word for each: how many quarter turns it stands from its beginning */
#define towers      GLOBAL(ref, 0x8C32473Cu)
#define towers_2    GLOBAL(ref, 0x8C324740u)               /* others, if this is set: */
#define other_way   GLOBAL(uint32_t, 0x8C33621Cu)          /* (guess: matches of two against two) */
#define rung        GLOBAL(uint32_t, 0x8C3249D4u)          /* from 1 on; 0 is before the choice */
#define hands_off   GLOBAL(uint32_t, 0x8C3249ECu)          /* no button counts now */
#define may_skip    GLOBAL(uint32_t, 0x8C3249F0u)
#define skips       GLOBAL(uint32_t, 0x8C3249F4u)
#define ladder_over GLOBAL(uint32_t, 0x8C3249F8u)
#define behind_him  GLOBAL(uint32_t, 0x8C3249FCu)          /* who is on the other side of the opponent's block: his partner */
#define four_faces  GLOBAL(uint32_t, 0x8C324A00u)
#define the_lamp    effect_light
#define the_stage   GLOBAL(ref, 0x8C309A64u)
#define look_1      GLOBAL(uint32_t, 0x8C315474u)
#define look_2      GLOBAL(uint32_t, 0x8C315478u)
#define streak_1    GLOBAL(uint32_t, 0x8C316250u)          /* how many matches each has won in a row */
#define streak_2    GLOBAL(uint32_t, 0x8C316254u)
#define partner_1   GLOBAL(uint32_t, 0x8C3162B8u)
#define partner_2   GLOBAL(uint32_t, 0x8C3162C0u)

struct tower {
    uint32_t kind;                                 /* its highest block has it, and each has the next one's object in its state */
    float x, z;
    ref opponents;                                 /* a word for each storey with four characters, up to a 0 */
};
#define TOWER(r) VIEW(struct tower, r)
#define FACES REF(0x8C324908u)                     /* a mesh for each character */
#define STOREY 0.4120000004768371582f
#define FIRST_PLAYER  0x000CD86C                   /* where their costumes are */
#define SECOND_PLAYER 0x000CD86D

static void says(kr_ctx *c, uint32_t sound) { play_sound(c, GLOBAL(int16_t, sound)); }
static int object_in_world(kr_ctx *c) {            /* AR0 */
    port_call(c, 0x8C067780u);                     /* object_show_world: an enhancement stands here */
    return !LEAVE;
}

/* ---- the towers -------------------------------------------------------------------------------------------------------- */

static ref towers_now(void) { return other_way ? towers_2 : towers; }
static const struct tower *tower_now(void) {
    AR0 = towers_now();
    R0 = 4 * chosen;
    AR0 = AR0 + R0;
    return TOWER(AR0);
}
static uint32_t storeys(void) {
    spend(ROUTINE);
    uint32_t r1 = R1, count = 0;
    ref ar0 = AR0;
    const uint32_t *opponents = VIEW(uint32_t, tower_now()->opponents);
    for (; opponents[count]; count++) spend(16);
    AR0 = ar0;
    R1 = r1;
    return R0 = count;
}
PORT(8c0eb620, 300) { (void)c; storeys(); }
/* Where storey R0 of the tower is: F1, F2 and F3. */
static void storey_place(void) {
    spend(ROUTINE);
    ref ar0 = AR0;
    R2 = R0;
    if (storeys() < R2) R2 = R0;
    const struct tower *it = tower_now();
    F1 = it->x;
    R0 = R2 ? R2 : 1;
    F2 = -STOREY;
    while (--R0) {
        F2 = F2 - STOREY;
        spend(10);
    }
    F3 = it->z;
    AR0 = ar0;
}
PORT(8c0eb700, 500) { (void)c; storey_place(); }

/* Who waits there: R0 is the character on the side that one sees. */
static void opponent_there(void) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    ref ar0 = AR0;
    uint32_t faces = *VIEW(uint32_t, tower_now()->opponents + rung - 1), turned = *VIEW(uint32_t, tower_turns + chosen);
    behind_him = four_faces = kr_shad(faces, 0u - 8 * ((turned + 2) & 3)) & 0xFF;
    R0 = kr_shad(faces, 0u - 8 * turned) & 0xFF;
    AR0 = ar0;
    R1 = r1;
}
PORT(8c0eb820, 24) { (void)c; opponent_there(); }

/* A block from the model AR1, over the one that is AR6. */
static int block(kr_ctx *c, ref model) {
    AR1 = model;
    port_call(c, 0x8C0685E0u);                     /* an enhancement stands here */
    return !LEAVE && !(FLAGS & ZERO);
}
enum { LIT_BY_OBJECT = 0x80000 };
static void block_lit(void) {
    OBJECT(AR0)->light = the_camera;
    OBJECT(AR0)->flags |= LIT_BY_OBJECT;
}
static void block_place(uint32_t below) {
    const struct tower *it = TOWER(AR2);
    struct object *block = OBJECT(AR0);
    block->position = (struct vector){it->x, F4, it->z};
    F0 = it->x;
    F1 = it->z;
    block->state = below;
}
static void tower_build(kr_ctx *c) {               /* AR2 */
    spend(ROUTINE);
    AR3 = TOWER(AR2)->opponents;
    F4 = 0.0f;
    if (!block(c, 0x0015E6AF)) return;
    block_place(0);
    block_lit();
    R0 = 0;
    if (!object_in_world(c)) return;
    AR6 = AR0;
    for (;; spend(230)) {
        F4 = F4 - STOREY;
        R2 = *VIEW(uint32_t, AR3);
        AR3++;
        if (!R2) break;
        if (!block(c, 0x0015E687)) return;
        object_number_parts(AR0);
        object_add_motions(AR0);
        block_lit();
        ref it = AR0, built = AR2;
        AR1 = 0x0015ED51;
        AR1 = HALVED(*VIEW(uint32_t, AR1));
        AR0 = OBJECT(it)->parts;
        part_unpack_angles();
        AR1 = 0x000CEC9B;
        object_set_scripts();
        AR2 = built;
        AR0 = it;
        block_place(AR6);
        if (!object_in_world(c)) return;
        AR6 = AR0;
        AR4 = FACES;
        R1 = 255;
        for (R0 = 1; R0 <= 4; R0++) {
            IR0 = R1 & R2;
            if (IR0 > 24) return;
            R3 = VIEW(uint32_t, AR4)[IR0];
            AR0 = part_with(AR6, R0);
            PART(AR0)->mesh = R3;
            R2 = (uint32_t)((int32_t)R2 >> 8);
            if (R0 < 4) spend(45);
        }
    }
    OBJECT(AR6)->kind = R0 = TOWER(AR2)->kind;
}
PORT(8c0eb060, 300000) { tower_build(c); }
static void stage_build(kr_ctx *c) {               /* what they stand on */
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    AR1 = 0x0015E5E7;
    object_from_model_numbered(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) game_error();
    the_stage = AR6;
    OBJECT(AR6)->kind = R0 = STAGE;
    AR1 = 0x000CEC9B;
    object_set_scripts();
    AR1 = 0x0015ED4E;
    AR1 = HALVED(*VIEW(uint32_t, AR1));
    AR0 = OBJECT(AR6)->parts;
    part_unpack_angles();
    AR0 = AR6;
    spend(ROUTINE);
    list_prepend(list_7170, AR0);
    port_call(c, 0x8C09B1A0u);
    pointers_pop(kept);
}
PORT(8c0eb3e0, 300000) { stage_build(c); }

static int tower_find(kr_ctx *c) {                 /* AR0 is its highest block */
    R0 = tower_now()->kind;
    find_kind(c);
    return !LEAVE && !(FLAGS & ZERO);
}
static void each_block(void (*what)(struct object *block), unsigned back) {
    for (;; spend(back)) {
        what(OBJECT(AR0));
        AR0 = OBJECT(AR0)->state;
        set_flag(ZERO, !AR0);
        if (!AR0) return;
    }
}
static void lit_by_ar1(struct object *block) { block->light = AR1; }
static void tower_lit(kr_ctx *c, int lamp) {       /* by the lamp in front of it, or by the camera as the others are */
    spend(ROUTINE);
    ref ar0 = AR0, ar1 = AR1;
    if (tower_find(c)) {
        storeys();
        storey_place();
        F2 = F2 * 0.5f;
        AR1 = lamp ? the_lamp : the_camera;
        if (lamp) {
            F3 = F3 - 3.5f;
            OBJECT(AR1)->position = (struct vector){F1, F2, F3};
        }
        each_block(lit_by_ar1, 21);
    }
    if (LEAVE) return;
    AR1 = ar1;
    AR0 = ar0;
}
PORT(8c0eaba0, 25000) { tower_lit(c, 1); }
PORT(8c0ead20, 25000) { tower_lit(c, 0); }
static void turned_to_f0(struct object *block) { block->angles.y = F0; }
static void tower_turned(kr_ctx *c) {              /* as it was left */
    spend(ROUTINE);
    AR0 = chosen + tower_turns;
    R1 = *VIEW(uint32_t, AR0);
    if (!R1) return;
    AR2 = towers_now();
    R0 = 4 * chosen;
    AR2 = AR2 + R0;
    R0 = TOWER(AR2)->kind;
    find_kind(c);
    if (LEAVE || FLAGS & ZERO) return;
    F0 = 0.0f;
    for (;; spend(9)) {
        F0 = F0 - 1.5707960128784179688f;
        if (!--R1) break;
    }
    spend(ROUTINE);
    angle_wrap_r0(F0);
    each_block(turned_to_f0, 23);
}
PORT(8c0e98e0, 25000) { tower_turned(c); }
static void name_show(kr_ctx *c) {
    object_free_kind(c, TOWERS_NAME);
    R0 = 3 * chosen;
    AR0 = R0 + 0x000C925A;
    AR1 = *VIEW(uint32_t, AR0);
    F3 = VIEW(float, AR0)[1];
    F4 = VIEW(float, AR0)[2];
    AR0 += 3;
    R0 = TOWERS_NAME;
    R1 = 4;
    port_call(c, 0x8C0DA140u);                     /* a text with its middle there; an enhancement stands here */
    if (!LEAVE && !(FLAGS & ZERO)) OBJECT(AR0)->position.z = F0 = 1.25f;
}
PORT(8c0eb520, 120000) { spend(ROUTINE); name_show(c); }

/* ---- who fights ------------------------------------------------------------------------------------------------------------ */

static void fighter_read(kr_ctx *c, uint32_t character, ref look, uint32_t which) {
    AR4 = look;
    R0 = character;
    R1 = which;
    port_call(c, 0x8C1328E0u);                     /* an enhancement stands here */
}
static void player_read(kr_ctx *c) {               /* the player himself */
    spend(ROUTINE);
    R1 = first_human;
    if (first_human) fighter_read(c, character_1, FIRST_PLAYER, 0);
    else fighter_read(c, character_2, SECOND_PLAYER, 1);
}
PORT(8c0eafe0, 4000000) { player_read(c); }
/* Three opponents always bring the same partner, and Goro doesn't fight himself. */
static uint32_t opponent_against(uint32_t player) {
    if (player == GORO && R0 == GORO) R0 = SHINNOK;
    if (R0 == SHINNOK) behind_him = QUAN_CHI;
    if (R0 == GORO) behind_him = CAGE;
    if (R0 == QUAN_CHI) behind_him = REPTILE;
    return R0;
}
static void opponent_read(kr_ctx *c) {
    spend(ROUTINE);
    opponent_there();
    R1 = first_human;
    if (first_human) {
        look_2 = 0;
        character_2 = opponent_against(character_1);
        partner_2 = behind_him;
        fighter_read(c, R0, SECOND_PLAYER, 1);
        if (!LEAVE) second_human = R0 = 0;
    } else {
        look_1 = 0;
        character_1 = opponent_against(character_2);
        partner_1 = behind_him;
        fighter_read(c, R0, FIRST_PLAYER, 0);
    }
}
PORT(8c0eae80, 4000000) { opponent_read(c); }

static int on_the_ladder(void) {                   /* carry */
    spend(ROUTINE);
    R0 = game_phase;
    set_flag(CARRY, game_phase == LADDER_PHASE);
    return game_phase == LADDER_PHASE;
}
PORT(8c0ebba0, 24) { (void)c; on_the_ladder(); }
static void has_beaten_all(void) {                 /* carry */
    spend(ROUTINE);
    R1 = rung;
    storeys();
    set_flag(CARRY, R1 > R0);
}
PORT(8c0eba60, 400) { (void)c; has_beaten_all(); }
static void has_won_all(kr_ctx *c) {               /* for process_call: R4 is the winner's character */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (!step) {
        scene_clear();
        process_sleep(250, HAS_WON_ALL, 1);
        return;
    }
    if (step == 1) {
        find_winner();
        R4 = AR2 == fighter_1 ? character_1 : character_2;
    }
    process_return(c);
}
PORT(8c0ebac0, 500000) { has_won_all(c); }

/* ---- the camera and his face ------------------------------------------------------------------------------------------------- */

static void looks_straight(struct process *self) {         /* the goal's angles are the object's own, but not to the side */
    const struct vector *angles = &OBJECT(AR6)->angles;
    self->goal_angles = (struct vector){angles->x, 0.0f, angles->z};
    F0 = angles->z;
}
/* For process_call: at first it sees all five. */
static void looks_at_all(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    struct process *self = SELF;
    self->frames = 140;
    self->goal = (struct vector){0.0f, -2.0f, -10.19999980926513671875f};
    AR6 = the_camera;
    looks_straight(self);
    process_call(c, camera_flies, LOOKS_AT_ALL, 1);
}
PORT(8c0e97a0, 3100) { looks_at_all(c); }
/* Then it goes to storey R4 in R5 frames, as his face does. */
static void camera_climbs(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        process_return(c);
        return;
    }
    struct process *self = SELF;
    self->frames = AR5;
    R0 = AR4;
    storey_place();
    self->goal.x = F1;
    F0 = STOREY;
    F1 = 2.0f;
    divide_of(F0, F1);
    F2 = F2 - F0;
    self->goal.y = F2;
    R0 = 0;
    storey_place();
    F3 = F3 - 2.0f;
    self->goal.z = F3;
    AR6 = the_camera;
    looks_straight(self);
    process_call(c, camera_flies, CAMERA_CLIMBS, 1);
}
PORT(8c0ea780, 3500) { camera_climbs(c); }
static void beside_the_storey(void) {
    F1 = F1 + -0.23999999463558197021f;
    F3 = F3 - 0.019999999552965164185f;
}
PORT(8c0ea920, 25000) {
    spend(ROUTINE);
    if (!step_now()) {
        struct process *self = SELF;
        self->frames = AR5;
        object_find_kind(c, HIS_FACE);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            AR6 = AR0;
            R0 = AR4;
            storey_place();
            beside_the_storey();
            self->goal = (struct vector){F1, F2, F3};
            looks_straight(self);
            process_call(c, camera_flies, FACE_CLIMBS, 1);
            return;
        }
    }
    process_end();
}
static void both_climb(kr_ctx *c) {
    spend(ROUTINE);
    process_start(FACE_CLIMBS, 0);
    camera_climbs(c);
}
PORT(8c0ea740, 12000) { both_climb(c); }
static void face_show(kr_ctx *c) {                 /* AR0, or zero is set */
    spend(ROUTINE);
    R0 = first_human == 1 ? character_1 : character_2;
    AR0 = R0 + FACES;
    AR1 = *VIEW(uint32_t, AR0);
    port_call_at(c, 0x8C0689E0u, 0x8C0EAB14u);
    if (!LEAVE && !(FLAGS & ZERO)) {
        OBJECT(AR0)->kind = R0 = HIS_FACE;
        object_in_world(c);
    }
    if (!LEAVE) set_flag(ZERO, !AR0);
}
PORT(8c0eaac0, 30000) { face_show(c); }

/* ---- the choice --------------------------------------------------------------------------------------------------------------- */

PORT(8c0e9ac0, 26000) {                            /* the lamp blinks at the tower that is chosen now */
    spend(ROUTINE);
    int off = step_now() == 1;
    tower_lit(c, !off);
    if (!LEAVE) process_sleep(4, LAMP_BLINKS, off ? 2 : 1);
}
PORT(8c0e9a20, 8200) {                             /* after fifteen seconds the choice is made */
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        AR4 = 15;
        AR5 = 6;
    } else if (--AR5) {
        spend(18);
    } else if (--AR4) {
        AR5 = 6;
        spend(25);
    } else {
        process_start(HAS_CHOSEN, 0);
        process_end();
        return;
    }
    process_sleep(10, TIME_RUNS_OUT, 1);
}
static void next_tower(kr_ctx *c, uint32_t by) {
    spend(ROUTINE);
    R0 = hands_off;
    if (!hands_off) {
        R5 = chosen + by;
        if (by == 1 ? R5 <= ALL_TOWERS - 1 : (int32_t)R5 >= 0) {
            tower_lit(c, 0);
            if (LEAVE) return;
            chosen = R5;
            spend(ROUTINE);
            name_show(c);
            if (LEAVE) return;
            tower_lit(c, 1);
            if (LEAVE) return;
            says(c, 0x8C31B620u);
        }
    }
    process_end();
}
PORT(8c0e9c00, 300000) { next_tower(c, 0xFFFFFFFFu); }
PORT(8c0e9d40, 300000) { next_tower(c, 1); }
static void if_playing(kr_ctx *c, uint32_t human, uint32_t by) {
    spend(ROUTINE);
    R0 = human;
    if (human) next_tower(c, by);
    else process_end();
}
PORT(8c0e9b80, 300000) { if_playing(c, first_human, 0xFFFFFFFFu); }
PORT(8c0e9bc0, 300000) { if_playing(c, second_human, 0xFFFFFFFFu); }
PORT(8c0e9cc0, 300000) { if_playing(c, first_human, 1); }
PORT(8c0e9d00, 300000) { if_playing(c, second_human, 1); }

/* Somebody else joins, and the two play against each other. AR0 is how many matches he has won in a row. */
static void joins(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        *EDIT(uint32_t, AR0) = R0 = 0;
        hands_off = 1;
        first_human = second_human = R0 = 2;
        R2 = 4;
        play_numbered(c);
        if (LEAVE) return;
        process_kill_others();
        R1 = 12;
        process_call(c, screen_gets_dark, JOINS, 1);
        return;
    }
    scene_clear();
    SELF->id = R0 = 0x1000;
    port_go_on(c, 0x8C088D60u);
}
PORT(8c0e9f00, 500000) { joins(c); }
static void turns_it(void) {
    spend(ROUTINE);
    R0 = hands_off;
    if (!hands_off) process_start_once(TURNS_TOWER, 571);
    process_end();
}
PORT(8c0ea080, 10000) { (void)c; turns_it(); }
static void presses_button(kr_ctx *c, uint32_t human, ref wins) {
    spend(ROUTINE);
    if (!on_the_ladder()) {
        process_end();
        return;
    }
    R0 = human;
    AR0 = wins;
    if (human) turns_it();
    else joins(c);
}
PORT(8c0e9e00, 500000) { presses_button(c, first_human, REF(0x8C316250u)); }
PORT(8c0e9e80, 500000) { presses_button(c, second_human, REF(0x8C316254u)); }

/* The tower turns to its next side. */
static void blocks_spin(float speed) {
    for (;; spend(15)) {
        struct object *block = OBJECT(AR6);
        block->spin.y = F0 = speed;
        AR6 = block->state;
        if (!AR6) return;
    }
}
PORT(8c0ea580, 80000) {
    spend(ROUTINE);
    if (step_now()) {
        AR6 = AR5;
        blocks_spin(0.0f);
    } else if (on_the_ladder()) {
        says(c, 0x8C31B64Cu);
        R0 = chosen;
        if (tower_find(c)) {
            AR6 = AR0;
            AR5 = AR6;
            blocks_spin(0.02617000043392181396f);
            AR0 = chosen + tower_turns;
            R0 = *VIEW(uint32_t, AR0) - 1;
            if ((int32_t)R0 < 0) R0 = 3;
            *EDIT(uint32_t, AR0) = R0;
            process_sleep(60, TURNS_TOWER, 1);
            return;
        }
        if (LEAVE) return;
    }
    process_end();
}

PORT(8c0ea500, 100) {
    (void)c;
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(10, MAY_GO_ON_SOON, 1);
        return;
    }
    may_skip = R0 = 1;
    process_end();
}
PORT(8c0ea460, 60000) {
    spend(ROUTINE);
    if (!step_now()) {
        process_sleep(60, TELLS_LATER, 1);
        return;
    }
    if (on_the_ladder()) says(c, 0x8C31B5B0u);
    process_end();
}
/* It is his: the opponent is read, the camera goes up to the first storey, and his face appears there and blinks. The same
 * button once more goes straight on to the match. */
PORT(8c0ea0c0, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        if (!on_the_ladder()) break;
        R0 = hands_off;
        if (hands_off) {
            R0 = may_skip;
            if (may_skip) skips = R0;
            break;
        }
        hands_off = R0 = 1;
        process_kill_all_of(LAMP);
        tower_lit(c, 0);
        if (LEAVE) return;
        says(c, 0x8C31B63Cu);
        object_free_kind(c, TOWERS_NAME);
        opponent_read(c);
        if (LEAVE) return;
        process_start(MAY_GO_ON_SOON, 0);
        storeys();
        AR4 = R0;
        AR5 = 140;
        process_call(c, camera_climbs, HAS_CHOSEN, 1);
        return;
    case 1:
        face_show(c);
        if (LEAVE) {
            spend(19);
            return;
        }
        if (FLAGS & ZERO) {
            ladder_over = R0 = 1;
            break;
        }
        says(c, 0x8C31B634u);
        storeys();
        storey_place();
        beside_the_storey();
        OBJECT(AR0)->position = (struct vector){F1, F2, F3};
        AR4 = 9;
        AR6 = AR0;
        object_hide(AR0);
        process_sleep(1, HAS_CHOSEN, 2);
        return;
    case 2:
        show_in_world(c);
        if (LEAVE) {
            spend(100);
            return;
        }
        process_sleep(1, HAS_CHOSEN, 3);
        return;
    case 3:
        AR0 = AR6;
        if (--AR4) {
            spend(123);
            object_hide(AR0);
            process_sleep(1, HAS_CHOSEN, 2);
            return;
        }
        process_start(TELLS_LATER, 0);
        AR5 = 180;
        process_call(c, both_climb, HAS_CHOSEN, 4);
        return;
    default:
        ladder_over = R0 = 1;
    }
    process_end();
}

/* ---- all of it --------------------------------------------------------------------------------------------------------------------- */

static void scene_prepared(kr_ctx *c) {
    spend(ROUTINE);
    scene_clear();
    port_call(c, 0x8C09ADA0u);
    if (LEAVE) return;
    may_skip = skips = R0 = 0;
    AR0 = the_camera;
    struct object *camera = OBJECT(AR0);
    camera->position = (struct vector){0.0f, -1.8999999761581420898f, -4.0f};
    camera->angles = (struct vector){0.0f, 0.0f, 0.0f};
    R0 = 0;
    scene_is_plain();
    AR0 = 0x0015E2B3;
    model_read(c);
    if (LEAVE) return;
    AR0 = 0x0015E2B3;
    model_read(c);
}
PORT(8c0eb960, 4000000) { scene_prepared(c); }

/* The next character in the row, for matches that only one player fights (guess). */
static int32_t next_character(int32_t character) {
    character++;
    if (character == GORO) character = KITANA;
    if (character == NOOB_SAIBOT) character = BARAKA;
    return character > KUNG_LAO ? 0 : character;
}
static void next_fighters(kr_ctx *c) {
    uint32_t *which = GLOBAL(int8_t, 0x8C3378CFu) == 1 ? &character_2 : &character_1;
    *which = (uint32_t)next_character((int32_t)*which);
    GLOBAL(uint8_t, 0x8C33620Cu) = 1;
    fighter_read(c, character_1, FIRST_PLAYER, 0);
    if (LEAVE) return;
    fighter_read(c, character_2, FIRST_PLAYER, 1);
    if (LEAVE) return;
    GLOBAL(uint8_t, 0x8C33620Cu) = 0;
    process_return(c);
}
static void ladder_waits(void) { process_sleep(1, LADDER, 3); }
static void ladder_ends(kr_ctx *c) {
    process_kill_all_of(610);
    R2 = 74;
    play_numbered(c);
    if (LEAVE) return;
    process_kill_others();
    R1 = 10;
    scene_clear();
    process_return(c);
}
static void ladder(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        if (GLOBAL(uint32_t, 0x8C3377BCu)) {
            next_fighters(c);
            return;
        }
        port_call(c, 0x8C0601C0u);                 /* the sounds are read */
        game_phase = R0 = LADDER_PHASE;
        scene_prepared(c);
        if (LEAVE) return;
        stage_build(c);
        if (LEAVE) return;
        R2 = 73;
        play_numbered(c);
        if (LEAVE) return;
        for (AR2 = towers_now(); (R0 = TOWER(AR2)->kind); AR2 += sizeof(struct tower) / 4) {
            tower_build(c);
            if (LEAVE) return;
            spend(21);
        }
        R0 = rung;
        if (!rung) {
            player_read(c);
            if (LEAVE) return;
            hands_off = R0 = 1;
            AR0 = tower_turns;
            R0 = 0;
            for (RC = 4;; spend(14)) {             /* none has been turned yet */
                *EDIT(uint32_t, AR0++) = R0;
                if ((int32_t)--RC < 0) break;
            }
            ladder_over = R0;
            rung = R0 = 1;
            chosen = R0 = 0;
            process_call(c, looks_at_all, LADDER, 2);
            return;
        }
        tower_turned(c);
        if (LEAVE) return;
        has_beaten_all();
        if (FLAGS & CARRY) {
            hands_off = R0 = 1;
            process_call(c, has_won_all, LADDER, 4);
            return;
        }
        face_show(c);
        if (LEAVE) return;
        if (FLAGS & ZERO) {
            ladder_ends(c);
            return;
        }
        player_read(c);
        if (LEAVE) return;
        AR6 = the_camera;
        R0 = rung - 1;
        storey_place();
        beside_the_storey();
        OBJECT(AR0)->position = (struct vector){F1, F2, F3};
        F0 = STOREY;
        F1 = 2.0f;
        divide_of(F0, F1);
        F2 = F2 - F0;
        struct object *camera = OBJECT(AR6);
        AR2 = towers_now();
        R0 = 4 * chosen;
        AR2 = AR2 + R0;
        camera->position = (struct vector){TOWER(AR2)->x, F2, TOWER(AR2)->z - 2.0f};
        camera->angles = (struct vector){0.0f, 0.0f, 0.0f};
        F0 = 0.0f;
        opponent_read(c);
        if (LEAVE) return;
        AR4 = rung;
        AR5 = 80;
        process_call(c, both_climb, LADDER, 6);
        return;
    case 1:
        next_fighters(c);
        return;
    case 2:
        says(c, 0x8C31B650u);
        spend(ROUTINE);
        name_show(c);
        if (LEAVE) return;
        tower_lit(c, 1);
        if (LEAVE) return;
        process_start(LAMP_BLINKS, LAMP);
        hands_off = R0 = 0;
        AR6 = 0x000C91D1;
        process_start(0x8C094440u, 610);
        process_start(TIME_RUNS_OUT, 599);
        ladder_waits();
        return;
    case 3:
        R0 = ladder_over;
        if (!ladder_over && !(R0 = skips)) {
            spend(32);
            ladder_waits();
            return;
        }
        ladder_ends(c);
        return;
    case 4:
        R1 = first_human;
        if (R1) R0 = streak_1, R2 = 0;
        R1 = second_human;
        if (R1) R0 = streak_2, R2 = 1;
        is_among_best();
        if (FLAGS & CARRY) {
            R0 = R2;
            process_call(c, enters_initials, LADDER, 5);
            return;
        }
        /* fall through */
    case 5:
        first_human = second_human = R0 = 0;
        scene_clear();
        port_go_on(c, 0x8C088D20u);
        return;
    case 6:
        ladder_ends(c);
        return;
    default:
        scene_clear();
        process_return(c);
    }
}
PORT(8c0e8f40, 4000000) { ladder(c); }

/* At start-up: the towers, the faces and the names. */
PORT(8c0ebbe0, 24) {
    static const float places[ALL_TOWERS][2] = {{-2.1500000953674316406f, -2.0f}, {-1.0f, -2.25f}, {0.0f, -2.5f}, {1.0f, -2.75f}, {2.0f, -3.0f}};
    static const ref lists[ALL_TOWERS] = {0x000C9213, 0x000C921B, 0x000C9224, 0x000C922E, 0x000C9238};
    static const uint8_t faces[] = {0, 1, 2, 3, 4, 5, 8, 7, 6, 11, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22};      /* by character */
    static const struct { ref text; float x, y; } names[ALL_TOWERS] = {
        {0x000C9269, -168.0f, 137.0f}, {0x000C926B, -79.0f, 137.0f}, {0x000C926E, 0.0f, 137.0f}, {0x000C9270, 90.0f, 147.0f}, {0x000C9272, 180.0f, 153.0f}};
    (void)c;
    spend(ROUTINE);
    tower_turns = 0x000C9276;
    towers = 0x000C91FB;
    towers_2 = 0x000C91E3;
    for (unsigned way = 0; way < 2; way++) {
        struct tower *all = &GLOBAL(struct tower, way ? 0x8C3247ECu : 0x8C32478Cu);
        port_edit(way ? 0x8C3247ECu : 0x8C32478Cu, (ALL_TOWERS + 1) * sizeof *all);
        for (unsigned i = 0; i < ALL_TOWERS; i++)
            all[i] = (struct tower){FIRST_TOWER + i, places[i][0], places[i][1], way ? lists[i] : 0x000C91E1};
        all[ALL_TOWERS] = (struct tower){0, 0.0f, 0.0f, 0};
    }
    ref *mesh = port_edit(0x8C324908u, 24 * sizeof *mesh);
    for (unsigned i = 0; i < 24; i++) mesh[i] = i < sizeof faces ? 0x0015E6B7u + 8u * faces[i] : 0;
    struct { ref text; float x, y; } *name = port_edit(0x8C324968u, ALL_TOWERS * sizeof *name);
    for (unsigned i = 0; i < ALL_TOWERS; i++) name[i].text = names[i].text, name[i].x = names[i].x, name[i].y = names[i].y;
}

/* ---- something follows a fighter ------------------------------------------------------------------------------------------------------- */

/* Every second frame the object that AR5 points at goes after the fighter AR4 points at, a bit beside him. */
static void follows(void) {
    spend(ROUTINE);
    step_now();
    AR3 = *VIEW(ref, AR4);
    if (AR3) {
        AR3 = AR3 + offsetof(struct object, position) / 4;
        goes_after(*VIEW(ref, AR5), 0.800000011920928955078f, 0.300000011920928955078f);
    } else {
        AR1 = GLOBAL(ref, 0x8C315538u);
        AR2 = AR7 + offsetof(struct process, local) / 4;
    }
    process_sleep(2, FOLLOWS, 1);
}
PORT(8c0ec320, 400) { (void)c; follows(); }
static void follow_at(float x, float y, float z) {         /* R4 is the player */
    spend(ROUTINE);
    SELF->number[0] = x;
    SELF->number[1] = y;
    SELF->number[2] = F0 = z;
    AR4 = REF(0x8C3162F4u);
    AR5 = 0x000C2696;
    if (R4 != 1) {
        AR4 = REF(0x8C3162F8u);
        AR5 = 0x000C2697;
    }
    follows();
}
PORT(8c0ec1a0, 400) { (void)c; follow_at(0.5f, -0.600000023841857910156f, -0.180000007152557373047f); }
PORT(8c0ec260, 400) { (void)c; follow_at(-0.569999992847442626953f, 1.1699999570846557617f, -0.150000005960464477539f); }
PORT(8c0ec4c0, 300) { spend(ROUTINE); process_return(c); }
