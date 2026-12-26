/* Pausing a fight, showing a move list, and returning to the match or title.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { PAUSE = 0x8C15BC80u, MOVE_LIST = 0x8C15AB80u, TITLE_MENU = 0x8C158E40u };
#define which_pad       REGISTER(0x8C336974u)
#define light_level     REGISTER(0x8C337930u)
#define keys            REGISTER(0x8C2F3088u)
#define buttons         REGISTER(0x8C2F308Cu)
#define owner           GLOBAL(uint8_t, 0x8C3378CFu)
#define viewing_moves   REGISTER(0x8C337C9Cu)

static void release_text(void) {
    spend(ROUTINE);
    for (unsigned i = 1; i <= 18; i++) {
        if (i > 1) spend(21);
        AR0 = SELF->local[i];
        object_free(AR0);
        SELF->local[i] = 0;
    }
}
PORT(8c15ab00, 330000) { (void)c; release_text(); }

static void dismiss_pause_page(void) {
    spend(ROUTINE);
    menu_lines_free();
    release_text();
}
PORT(8c15b700, 730100) { (void)c; dismiss_pause_page(); }
PORT(8c15b720, 730100) { (void)c; dismiss_pause_page(); }

static void clear_slots(void) {
    spend(ROUTINE + 19 * 5);
    for (unsigned i = 0; i < 20; i++) SELF->local[i] = 0;
}
PORT(8c15bc40, 119) { (void)c; clear_slots(); }

/* Fade the playfield down, load each fighter's page once, and then
 * exchange pages on Left or Right without loading them again. */
static int fade_down(void) {
    light_level -= 20;
    if ((int32_t)light_level > 0) return 0;
    light_level = 0;
    return 1;
}
static int fade_up(void) {
    light_level += 20;
    if ((int32_t)light_level <= 255) return 0;
    light_level = 256;
    return 1;
}
static void moves_show(kr_ctx *c) {
    int first = AR4 == fighter_1_process;
    F0 = first ? -140.0f : 140.0f;
    R1 = first ? character_1 : character_2;
    uint32_t sheet = REGISTER(0x8C3366CCu + R1 * 8);
    if (sheet) {
        AR1 = REF(sheet);
        port_call_at(c, 0x8C0689E0u, 0x8C15ACB4u);
        if (LEAVE) return;
        AR5 = AR0;
        if (!(FLAGS & ZERO)) show_flat(list_717c, AR0, 0xA2);
    }
    if (!LEAVE) process_sleep(1, MOVE_LIST, 2);
}
static void moves_load(kr_ctx *c) {
    for (unsigned side = 0; side < 2; side++) {
        REGISTER(0x8C2F219Cu) = side;
        uint32_t who = side ? character_2 : character_1;
        AR0 = REF(REGISTER(0x8C3366C8u + who * 8));
        if (AR0) {
            model_read(c);
            if (LEAVE) return;
        }
    }
    game_phase = viewing_moves = 1;
    moves_show(c);
}
static int accepted(kr_ctx *c) {
    port_call(c, which_pad == 1 ? 0x8C158060u : 0x8C1580A0u);
    return c->r[0] != 0;
}
static void click(kr_ctx *c) {
    R2 = 800;
    play_numbered(c);
}
PORT(8c15ab80, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        light_level = 192;
        process_sleep(1, MOVE_LIST, 1);
        break;
    case 1:
        if (fade_down()) moves_load(c);
        else {
            spend(19);
            process_sleep(1, MOVE_LIST, 1);
        }
        break;
    case 2:
        if (fade_up()) process_sleep(1, MOVE_LIST, 3);
        else {
            spend(24);
            process_sleep(1, MOVE_LIST, 2);
        }
        break;
    case 3:
        if (accepted(c)) {
            click(c);
            process_sleep(1, MOVE_LIST, 4);
        } else if (keys & 0x0C0C) {
            AR4 = AR4 == fighter_1_process ? fighter_2_process : fighter_1_process;
            click(c);
            AR0 = AR5;
            object_free(AR0);
            spend(132);
            moves_show(c);
        } else {
            spend(24);
            process_sleep(1, MOVE_LIST, 3);
        }
        break;
    case 4:
        if (fade_down()) {
            AR0 = AR5;
            object_free(AR0);
            game_phase = 4;
            viewing_moves = 0;
            process_sleep(1, MOVE_LIST, 5);
        } else {
            spend(16);
            process_sleep(1, MOVE_LIST, 4);
        }
        break;
    default:
        if (fade_up()) {
            paused_by = PAUSE & 0xFFFFFF;
            process_return(c);
        } else {
            spend(19);
            process_sleep(1, MOVE_LIST, 5);
        }
    }
}

/* Mask the keys belonging to a player. Start is handled separately. */
static void mask_keys(unsigned side) {
    spend(ROUTINE);
    REGISTER(0x8C2F3084u) |= side ? 3 : 0x1800;
    REGISTER(0x8C2F3078u) |= 0x7Fu << (8 * side);
    REGISTER(0x8C2F307Cu) |= 7u << (4 * side);
    keys &= ~(0x5Fu << (8 * side));
    buttons &= ~(3u << (4 * side));
}
static void mask_all(unsigned side) {
    spend(ROUTINE);
    mask_keys(side);
    uint32_t start = side ? 32 : 4;
    REGISTER(0x8C2F3084u) |= start;
    REGISTER(0x8C2F3094u) &= ~start;
    REGISTER(0x8C337900u) |= start;
}
static void mask_other(void) { spend(ROUTINE); mask_keys(owner == 1); }
PORT(8c15b7c0, 24) { (void)c; mask_keys(0); }
PORT(8c15b820, 48) { (void)c; mask_all(0); }
PORT(8c15b860, 24) { (void)c; mask_keys(1); }
PORT(8c15b8c0, 48) { (void)c; mask_all(1); }
PORT(8c15b900, 48) { (void)c; mask_other(); }

static void clear_fight(void) {
    R0 = 0;
    scene_is_plain();
    scene_clear();
}
static void retry(kr_ctx *c) {
    spend(ROUTINE);
    GLOBAL(uint8_t, 0x8C21F040u) = 1;
    clear_fight();
    REGISTER(0x8C315474u) = REGISTER(0x8C31547Cu);
    REGISTER(0x8C315478u) = REGISTER(0x8C315480u);
    character_1 = REGISTER(0x8C3163E0u);
    character_2 = REGISTER(0x8C3163E4u);
    REGISTER(0x8C3162B8u) = REGISTER(0x8C3163E8u);
    REGISTER(0x8C3162C0u) = REGISTER(0x8C3163ECu);
    R0 = the_arena;
    port_call_at(c, 0x8C099320u, 0x8C15BA7Cu);
    if (LEAVE) return;
    kodes_reset();
    if (LEAVE) return;
    process_start(0x8C088F80u, 0x1000);
    paused_by = UINT32_MAX;
    game_phase = R0 = 0;
}
static void quit(kr_ctx *c, int title) {
    spend(ROUTINE);
    if (title) clear_fight();
    process_start(title ? TITLE_MENU : 0x8C088D20u, 0x1000);
    if (LEAVE) return;
    paused_by = UINT32_MAX;
    game_phase = R0 = 2;
    R2 = 0;
    play_numbered(c);
}
PORT(8c15ba20, 4000000) { retry(c); }
PORT(8c15bb20, 1100000) { quit(c, 1); }
PORT(8c15bbc0, 520000) { quit(c, 0); }

/* During play this process polls for Start or a missing controller.
 * While paused, only this routine or the move list may run. */
enum { TWO_PLAYERS = 0x8C336794u, PRACTICE_PAGE = 0x8C336804u, SOLO = 0x8C3368ACu, QUESTION = 0x8C336900u };
#define players          REGISTER(0x8C336978u)
#define missing(side)    REGISTER(0x8C336200u + (side) * 4)
#define leaving(side)    REGISTER(0x8C2E77C4u + (side) * 4)
#define idle_time        REGISTER(0x8C336484u)
#define saved_level      REGISTER(0x8C337934u)
#define start_pressed    REGISTER(0x8C2F3094u)
#define selected         SELF->local[0]
#define own_start        SELF->local[20]
#define skip_title       REGISTER(0x8C336340u)

static void wait_step(uint32_t step, unsigned cycles) {
    spend(cycles);
    process_sleep(1, PAUSE, step);
}

static void use_pad(unsigned side) {
    which_pad = side + 1;
    own_start = side ? 32 : 4;
}
static void accept_sound(kr_ctx *c) {
    R2 = 805;
    play_numbered(c);
}

static uint32_t pause_page(void) {
    return practising ? PRACTICE_PAGE : players == 2 ? TWO_PLAYERS : SOLO;
}
static void page_arguments(kr_ctx *c, uint32_t page) {
    c->r[4] = page;
    c->r[5] = page == PRACTICE_PAGE ? 6 : page == SOLO ? 3 : 4;
}
static void draw_page(kr_ctx *c) {
    paused_by = PAUSE & 0xFFFFFF;
    GLOBAL(uint8_t, 0x8C33678Bu) = which_pad == 1 ? '1' : '2';
    page_arguments(c, pause_page());
    port_call(c, 0x8C15B480u);
    wait_step(3, 0);
}
static void ask_for_confirmation(kr_ctx *c, unsigned action) {
    R5 = action;
    dismiss_pause_page();
    page_arguments(c, QUESTION);
    port_call(c, 0x8C15B480u);
    selected = 2;
    wait_step(8, 0);
}
static int read_page(kr_ctx *c, uint32_t page) {
    page_arguments(c, page);
    port_call(c, 0x8C15B620u);
    c->r[4] = page;
    port_call(c, 0x8C15B740u);
    mask_all(own_start != 32);
    c->r[4] = page;
    port_call(c, 0x8C15B940u);
    port_call(c, 0x8C1580E0u);
    return c->r[0] != 0;
}
static void stop_pause(void) {
    paused_by = 0;
    process_end();
}
static void resume_play(kr_ctx *c) {
    port_call(c, 0x8C1300E0u);
    port_call(c, 0x8C05FE40u);
    wait_step(1, 797);
}
static void leave_practice(kr_ctx *c, uint32_t skip) {
    skip_title = skip;
    quit(c, 0);
    process_end();
}

static void read_answer(kr_ctx *c) {
    if (!read_page(c, QUESTION)) {
        wait_step(8, 37);
        return;
    }
    AR0 = REGISTER(QUESTION + 4 + 28 * selected);
    if (R5 != 2 && R5 != 5 && R5 != 6) {
        wait_step(8, (int32_t)R5 > 5 ? 72 : 66);
    } else if (AR0 == 4) {                         /* No */
        unsigned back = R5 == 5 ? 959 : R5 == 2 ? 895 : 751;
        accept_sound(c);
        spend(back);
        dismiss_pause_page();
        draw_page(c);
    } else if (AR0 != 3) {
        wait_step(8, R5 == 5 ? 282 : R5 == 2 ? 141 : 76);
    } else if (R5 == 5) {                          /* Restart */
        accept_sound(c);
        R0 = 0;
        scene_is_plain();
        retry(c);
        process_end();
    } else if (R5 == 2) {                          /* Quit */
        leaving(0) = leaving(1) = 0;
        accept_sound(c);
        clear_fight();
        wait_step(11, 0);
    } else {                                       /* Practice menu */
        accept_sound(c);
        clear_fight();
        REGISTER(0x8C336208u) = 1;
        leave_practice(c, 1);
    }
}

/* If the other controller went missing while we were waiting, show the
 * same two lines for it before returning to the pause page. */
static void controller_notice(kr_ctx *c, unsigned side) {
    paused_by = PAUSE & 0xFFFFFF;
    idle_time = 0;
    saved_level = light_level;
    dismiss_pause_page();
    c->r[4] = 0x8C17C010u;
    c->fr[4] = 0;
    port_call(c, 0x8C158440u);
    OBJECT(AR0)->position.z = 1.5f;
    AR4 = AR0;
    c->r[4] = 0x8C17C030u;
    c->fr[4] = kr_f_bits(20.0f);
    port_call(c, 0x8C158440u);
    OBJECT(AR0)->position.z = 1.5f;
    AR5 = AR0;
    use_pad(side);
    wait_step(13 + side, 0);
}
static int need_controller(kr_ctx *c, int already_paused) {
    unsigned side;
    if (missing(0) && first_human) side = 0;
    else if (missing(1) && second_human) side = 1;
    else return 0;
    if (already_paused) spend(side ? 185 : 249);
    controller_notice(c, side);
    return 1;
}
static void check_controller(kr_ctx *c, unsigned side) {
    if (leaving(1 - side)) {
        stop_pause();
        return;
    }
    spend(side ? 83 : 20);
    if (missing(side)) wait_step(13 + side, 0);
    else {
        AR0 = AR4;
        object_free(AR0);
        AR0 = AR5;
        object_free(AR0);
        if (need_controller(c, 1)) return;
        spend(1222);
        draw_page(c);
    }
}
static void move_list(kr_ctx *c) { port_call(c, MOVE_LIST); }

static void read_pause_menu(kr_ctx *c) {
    if ((int32_t)++idle_time >= 18000) {
        idle_time = 18000;
        light_level = 128;
    } else light_level = saved_level;
    if (leaving(0) || leaving(1)) {
        stop_pause();
        return;
    }
    if (need_controller(c, 1)) return;
    if (read_page(c, pause_page())) {
        idle_time = 0;
        light_level = saved_level;
        accept_sound(c);
        AR0 = REGISTER(pause_page() + 4 + 28 * selected);
        switch (AR0) {
        case 1:
            dismiss_pause_page();
            resume_play(c);
            return;
        case 2: case 5: case 8:
            ask_for_confirmation(c, AR0 == 8 ? 6 : AR0);
            return;
        case 7:
            dismiss_pause_page();
            AR4 = which_pad == 1 ? fighter_1_process : fighter_2_process;
            paused_by = MOVE_LIST & 0xFFFFFF;
            process_call(c, move_list, PAUSE, 6);
            return;
        }
    }
    if (start_pressed & own_start) {
        accept_sound(c);
        dismiss_pause_page();
        resume_play(c);
    } else wait_step(4, 518);
}

static void during_play(kr_ctx *c, int refresh) {
    if (refresh || GLOBAL(uint8_t, 0x8C3376C8u)) {
        c->r[4] = VIEW(struct process, fighter_1_process)->local[1];
        c->r[5] = VIEW(struct process, fighter_2_process)->local[1];
        port_call(c, 0x8C060220u);
        R0 = 44;
        play_from_list(c, SOUNDS_4, R0);
        if (LEAVE) return;
        GLOBAL(uint8_t, 0x8C3376C8u) = 0;
        port_call(c, 0x8C05FE40u);
    }
    paused_by = 0;
    if (GLOBAL(uint8_t, 0x8C33697Cu)) { wait_step(1, 58); return; }
    if (finishing_move) { wait_step(1, 63); return; }
    if (health_1 == 0.0f) { wait_step(1, 67); return; }
    if (health_2 == 0.0f) { wait_step(1, 71); return; }
    if (need_controller(c, 0)) return;
    int demo = REGISTER(0x8C3377C0u) && !first_human && !second_human;
    int live = !leaving(0) && !leaving(1);
    if ((demo || (live && first_human)) && (start_pressed & 4)) use_pad(0);
    else if ((demo || (live && second_human)) && (start_pressed & 32)) use_pad(1);
    else { wait_step(1, 173); return; }
    idle_time = 0;
    saved_level = light_level;
    R2 = 0;
    play_numbered(c);
    port_call(c, 0x8C0661A0u);
    draw_page(c);
}

PORT(8c15bc80, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        clear_slots();
        players = (first_human != 0) + (second_human != 0);
        wait_step(1, 0);
        break;
    case 1: during_play(c, 0); break;
    case 2: during_play(c, 1); break;
    case 3:
        selected = 1;
        wait_step(4, 0);
        break;
    case 4: read_pause_menu(c); break;
    case 5: dismiss_pause_page(); resume_play(c); break;
    case 6: draw_page(c); break;
    case 7: resume_play(c); break;
    case 8: read_answer(c); break;
    case 9:
        REGISTER(0x8C336208u) = 1;
        leave_practice(c, 1);
        break;
    case 10: leave_practice(c, 1); break;
    case 11: case 12: leave_practice(c, 0); break;
    case 13: check_controller(c, 0); break;
    default: check_controller(c, 1); break;
    }
}
