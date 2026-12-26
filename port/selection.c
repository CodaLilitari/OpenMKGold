/* The retail character select screen, including the entries extended by the roster.
 * choosing.c handles the individual frames, names, camera and special boxes.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { ENTER = 0x8C152200u, COUNTDOWN = 0x8C1528E0u, FLIP = 0x8C155B40u };
enum { CHOOSING, CHOSEN, PICK_WEAPON };
enum { CONFIRM = 21, BLINK = 559, FLIPPING = 568, RANDOM_PICK = 573, IN_TURN = 578, TIMER = 593, TIME_UP = 594, WEAPON = 768 };
enum { STILL_CHOOSING = 2, BOARD = 6, FRAME = 7, RANDOM_BOX = 21, ORDER_BOX, HIDDEN_BOX, WEAPON_BOX };

#define place(i)        REGISTER(0x8C3361C0u + 4u * (i))
#define status(i)       REGISTER(0x8C3361C8u + 4u * (i))
#define on_hidden(i)    REGISTER(0x8C3361D8u + 4u * (i))
#define teammate(i)     REGISTER(0x8C3361E0u + 4u * (i))
#define weapon(i)       REGISTER(0x8C335764u + 4u * (i))
#define has_weapon(i)   REGISTER(0x8C3361F0u + 4u * (i))
#define seconds_left    REGISTER(0x8C3361ECu)
#define rung            REGISTER(0x8C3249D4u)
#define used_hidden     GLOBAL(uint8_t, 0x8C336210u)

static void enter_camera(kr_ctx *c) { port_call(c, 0x8C1525E0u); }
static void enter_ladder(kr_ctx *c) { port_call(c, 0x8C0E8F40u); }
static void selection_sound(kr_ctx *c, uint32_t sound, uint32_t back) {
    c->r[4] = (int32_t)GLOBAL(int16_t, 0x8C31B628u + sound * 4);
    port_call_at(c, 0x8C060A60u, back);
}

static void select_ladder(kr_ctx *c) {
    if (REGISTER(0x8C3377A8u) && REGISTER(0x8C3377BCu) && REGISTER(0x8C3377ACu)) {
        rung = 0;
        REGISTER(0x8C324734u) = 4;
        if (GLOBAL(uint8_t, 0x8C3378CFu) == 1) character_2 = 0;
        else character_1 = 0;
    }
    process_call(c, enter_ladder, ENTER, 4);
}

static void open_board(kr_ctx *c) {
    used_hidden = 0;
    port_call(c, 0x8C0601C0u);
    somebody_plays();
    if (LEAVE) return;
    if (!(FLAGS & CARRY)) first_human = R0 = 1;
    port_call(c, 0x8C1527E0u);
    if (LEAVE) return;
    port_call(c, 0x8C152760u);
    if (LEAVE) return;
    if ((R0 = rung) && (R0 = first_human) != STILL_CHOOSING && (R0 = second_human) != STILL_CHOOSING) {
        select_ladder(c);
        return;
    }
    for (unsigned i = 0; i < 4; i++) {
        weapon(i) = 0;
        has_weapon(i) = 0;
    }
    game_phase = R0 = 3;
    for (int i = 0; i < 2; i++) {
        AR0 = 0x15E2B0;
        model_read(c);
        if (LEAVE) return;
    }
    R0 = REGISTER(0x8C336194u) = REGISTER(0x8C336198u) = REGISTER(0x8C3361A4u) = 0;
    selection_sound(c, 2, 0x8C152320u);
    port_call(c, 0x8C153620u);
    if (!LEAVE) process_call(c, enter_camera, ENTER, 1);
}

PORT(8c152200, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        open_board(c);
        return;
    case 1:
        process_start(COUNTDOWN, TIMER);
        AR6 = 0xCD664;
        process_start(0x8C094440u, 610);
        process_sleep(1, ENTER, 2);
        return;
    case 2:
        R2 = 71;
        play_numbered(c);
        if (LEAVE) spend(44);
        else process_sleep(1, ENTER, 3);
        return;
    case 3:
        process_start_once(COUNTDOWN, TIMER);
        port_call(c, 0x8C154760u);
        if (LEAVE) return;
        if (!(FLAGS & CARRY)) {
            spend(39);
            process_sleep(1, ENTER, 3);
            return;
        }
        both_are_players();
        if (LEAVE) return;
        if (!(FLAGS & CARRY)) {
            select_ladder(c);
            return;
        }
        break;
    }
    scene_clear();
    if (!LEAVE) process_return(c);
}

/* The clock allows a grace period while a special box is active. If neither
 * controller had joined by the timeout, the timer becomes the game over process. */
PORT(8c1528e0, 600000) {
    spend(ROUTINE);
    if (!step_now()) {
        seconds_left = R0 = 20;
        if ((R0 = REGISTER(0x8C21F044u))) seconds_left = R0 = 25;
    } else if ((R0 = --seconds_left)) {
        spend(20);
    } else {
        static const uint16_t busy[] = { RANDOM_PICK, RANDOM_PICK + 1, IN_TURN, IN_TURN + 1, WEAPON, WEAPON + 1 };
        seconds_left = R0 = 5;
        for (unsigned i = 0; i < 6; i++) {
            process_look_for(busy[i]);
            if (FLAGS & CARRY) {
                spend(31 + i * 7);
                process_sleep(60, COUNTDOWN, 1);
                return;
            }
        }
        process_start(0x8C152A80u, TIME_UP);
        process_start(0x8C152BE0u, TIME_UP + 1);
        if ((R0 = first_human) || (R0 = second_human)) process_end();
        else {
            scene_clear();
            if (LEAVE) return;
            SELF->id = R0 = 0x1000;
            port_go_on(c, 0x8C088D20u);
        }
        return;
    }
    process_sleep(60, COUNTDOWN, 1);
}

static int cursor(kr_ctx *c, unsigned side) {
    R0 = side ? second_human : first_human;
    if (R0 != STILL_CHOOSING) return 1;
    process_look_for(CONFIRM + side);
    if (FLAGS & CARRY) return 1;
    object_free_kind(c, FRAME + side);
    port_call(c, side ? 0x8C1530A0u : 0x8C152F60u);
    if (LEAVE) return 0;
    if ((R0 = on_hidden(side))) return 1;
    R0 = side;
    R1 = 0;
    port_call(c, 0x8C1531E0u);
    if (LEAVE) return 0;
    port_call_at(c, 0x8C0685E0u, side ? 0x8C152E66u : 0x8C152DCCu);
    if (LEAVE || (FLAGS & ZERO)) return 0;
    OBJECT(AR0)->kind = R0 = FRAME + side;
    AR1 = AR0;
    spend(ROUTINE);
    list_append(world_objects, AR0);
    if (LEAVE) return 0;
    R0 = place(side);
    port_call(c, 0x8C153320u);
    if (LEAVE) return 0;
    process_start_once(0x8C153440u, BLINK + side);
    return 1;
}
PORT(8c152d40, 400000) {
    spend(ROUTINE);
    stack_push(AR0);
    stack_push(AR1);
    if (cursor(c, 0)) cursor(c, 1);
    if (LEAVE) return;
    AR1 = stack_pop();
    AR0 = stack_pop();
}

/* On the weapon sub-board the four exits of every position are data. The
 * portraits have their own movement rules, including the four special boxes. */
static void move_frame(kr_ctx *c, unsigned side, unsigned direction, uint32_t back) {
    static const uint32_t moves[] = { 0x8C153960u, 0x8C153CA0u, 0x8C153F80u, 0x8C154240u };
    spend(ROUTINE);
    R0 = status(side);
    if (R0 == CHOOSING) {
        IR0 = side;
        port_go_on(c, moves[direction]);
        return;
    }
    if (R0 == PICK_WEAPON) {
        IR0 = side;
        AR1 = *VIEW(ref, REGISTER(0x8C335784u) + side);
        weapon(side) = REGISTER(0x8C33578Cu + 16 * weapon(side) + 4 * direction);
        R0 = *VIEW(ref, AR1 + 2);
        port_call_at(c, 0x8C12FEA0u, back);
        if (LEAVE) return;
    }
    process_end();
}
PORT(8c1537e0, 400100) { move_frame(c, 0, 0, 0x8C15382Cu); }
PORT(8c1538a0, 400100) { move_frame(c, 1, 0, 0x8C1538ECu); }
PORT(8c153b20, 400100) { move_frame(c, 0, 1, 0x8C153B6Eu); }
PORT(8c153be0, 400100) { move_frame(c, 1, 1, 0x8C153C2Eu); }
PORT(8c153e00, 400100) { move_frame(c, 0, 2, 0x8C153E4Eu); }
PORT(8c153ec0, 400100) { move_frame(c, 1, 2, 0x8C153F0Eu); }
PORT(8c1540c0, 400100) { move_frame(c, 0, 3, 0x8C15410Eu); }
PORT(8c154180, 400100) { move_frame(c, 1, 3, 0x8C1541CEu); }

static void press_box(kr_ctx *c, unsigned side, uint32_t back) {
    switch (R3) {
    case RANDOM_BOX:
        AR4 = side;
        process_start_once(0x8C155EA0u, RANDOM_PICK + side);
        status(side) = R0 = CHOSEN;
        return;
    case ORDER_BOX:
        AR4 = side;
        selection_sound(c, side, back + 0x34);
        process_start_once(0x8C156280u, IN_TURN + side);
        status(side) = R0 = CHOSEN;
        return;
    case HIDDEN_BOX:
        port_call(c, 0x8C154E00u);
        if (LEAVE) return;
        break;
    }
    if (R3 == WEAPON_BOX && !has_weapon(side)) {
        AR4 = side;
        selection_sound(c, side, back + 0x7C);
        process_start_once(0x8C156E00u, WEAPON + side);
        status(side) = R0 = PICK_WEAPON;
    }
}

/* On timeout the portrait is accepted even if the player holds the button
 * for a different costume. Otherwise only one player may turn a tile at a time. */
static void press_portrait(kr_ctx *c, unsigned side) {
    spend(ROUTINE);
    port_call(c, 0x8C154720u);
    if (LEAVE || !(FLAGS & CARRY)) return;
    R0 = side ? second_human : first_human;
    if (R0 != STILL_CHOOSING) return;
    uint32_t back = side ? 0x8C154C00u : 0x8C154960u;
    R0 = status(side);
    if (R0 == PICK_WEAPON) has_weapon(side) = 1;
    else {
        if (R0 != CHOOSING) return;
        R4 = side;
        R3 = place(side);
        if (R3 >= RANDOM_BOX) {
            press_box(c, side, back);
            return;
        }
        process_look_for(TIME_UP + side);
        if (!(FLAGS & CARRY)) {
            read_buttons();
            if (LEAVE) return;
            REGISTER(0x8C2F3100u) = R2 & (side ? 32 : 4);
            if (REGISTER(0x8C2F3100u)) {
                process_look_for(FLIPPING + (1 - side));
                if ((FLAGS & CARRY) && R3 == place(1 - side)) return;
                R0 = side;
                port_call(c, 0x8C155900u);
                if (LEAVE) return;
                R5 = R3;
                process_start_once(FLIP, FLIPPING + side);
                return;
            }
        }
        status(side) = R0 = CHOSEN;
        process_start_once(side ? 0x8C1553A0u : 0x8C154F60u, CONFIRM + side);
        port_call_at(c, 0x8C152D40u, back + 0x136);
        if (LEAVE) return;
        process_kill_all_of(BLINK + side);
    }
    selection_sound(c, side, back + 0x154);
}
PORT(8c1548c0, 650000) { press_portrait(c, 0); }
PORT(8c154b60, 650000) { press_portrait(c, 1); }

static void confirm_character(kr_ctx *c, unsigned side) {
    spend(ROUTINE);
    uint32_t *selected = side ? &character_2 : &character_1;
    *selected = R3;
    if (on_hidden(side) && !(REGISTER(0x8C2F3078u) & (side ? 0x2000 : 32))
                        && !(REGISTER(0x8C2F307Cu) & (side ? 64 : 4))) {
        if (*selected == SHINNOK && GLOBAL(uint8_t, 0x8C33620Fu) && !used_hidden) {
            *selected = GORO;
            used_hidden = 1;
        } else if (*selected == REIKO && GLOBAL(uint8_t, 0x8C336211u) && GLOBAL(uint8_t, 0x8C336212u)) {
            *selected = NOOB_SAIBOT;
        } else if (*selected == CYRAX && GLOBAL(uint8_t, 0x8C336213u)) {
            *selected = SEKTOR;
        }
    }
    port_go_on(c, side ? 0x8C155620u : 0x8C1551E0u);
}
PORT(8c155120, 110100) { confirm_character(c, 0); }
PORT(8c155560, 110100) { confirm_character(c, 1); }

/* Two half turns, with a pause on the reverse side. A partner in a pair
 * shares the first fighter's costume number, even though the tile still flips. */
PORT(8c155b40, 250000) {
    spend(ROUTINE);
    const float speed = 0.098174f;
    switch (step_now()) {
    case 0:
        R3 = R5;
        object_find_kind(c, BOARD);
        if (FLAGS & ZERO) {
            process_end();
            return;
        }
        registers_push();
        R0 = 38;
        play_from_list(c, SOUNDS_2, R0);
        if (LEAVE) return;
        registers_pop();
        AR6 = AR0;
        R0 = R3;
        motion_with(R0);
        if (LEAVE) return;
        MOTION(AR1)->flags = R0 = 2;
        AR6 = AR1;
        MOTION(AR6)->spin.y = F0 = speed;
        process_sleep(32, FLIP, 1);
        return;
    case 1:
        MOTION(AR6)->spin.y = F0 = 0.0f;
        process_sleep(20, FLIP, 2);
        return;
    case 2:
        MOTION(AR6)->spin.y = F0 = speed;
        process_sleep(32, FLIP, 3);
        return;
    }
    MOTION(AR6)->spin.y = 0.0f;
    MOTION(AR6)->flags = 0;
    R0 = SELF->id;
    unsigned side = R0 != FLIPPING;
    uint32_t *look = &REGISTER(0x8C315474u + 4 * side);
    if (!teammate(side)) *look = (*look + 1) & 3;
    stack_push(R2);
    switch (*look) {
    case 0: R2 = 3285; break;
    case 1: R2 = 3255; break;
    case 2: R2 = 3270; break;
    case 3: R2 = 3290; break;
    }
    play_numbered(c);
    R2 = stack_pop();
    process_end();
}
