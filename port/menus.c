/* Gold's menus. The two players share the highlight. Which one accepted the choice decides who plays.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* The first four groups combine both players. The last four keep the controller words separate.
 * Every entry holds three byte addresses. A held button is zero at the source, one in the history,
 * and one in the middle word for just the frame on which it went down. */
struct button_group { uint32_t source, pressed, held; };
#define menu_keys    REGISTER(0x8C2F3088u)
#define menu_actions REGISTER(0x8C2F308Cu)
#define menu_extra   REGISTER(0x8C2F3090u)
#define menu_starts  REGISTER(0x8C2F3094u)
#define accepted_by  GLOBAL(uint8_t, 0x8C3378CFu)

static void menu_read_buttons(void) {
    spend(ROUTINE);
    const struct button_group *groups = port_view(0x8C336238u);
    for (unsigned i = 0; i < 8; i++) {
        if (i) spend(16);
        struct button_group g = groups[i];
        uint32_t down = ~REGISTER(g.source);
        REGISTER(g.pressed) = down & ~REGISTER(g.held);
        REGISTER(g.held) = down;
    }
}
PORT(8c1581a0, 136) { menu_read_buttons(); c->r[0] = 8; }

static int menu_back(void) {
    spend(ROUTINE);
    return (menu_actions & 0x22) || (menu_keys & 0x4040);
}
static int menu_cancel(void) { spend(ROUTINE); return !!(menu_actions & 0x22); }
static int player_accepts(unsigned player) {
    spend(ROUTINE);
    return (menu_actions & (player == 1 ? 1 : 16)) || (menu_starts & (player == 1 ? 4 : 32));
}
static int menu_accept(void) {
    spend(ROUTINE);
    if (player_accepts(1)) accepted_by = 1;
    else if (player_accepts(2)) accepted_by = 2;
    else return 0;
    return 1;
}
static int menu_start(void) { spend(ROUTINE); return !!(menu_starts & 0x24); }
static int menu_any(void) { spend(ROUTINE); return menu_keys || menu_actions || menu_starts || menu_extra; }

PORT(8c158000, 24) { c->r[0] = menu_back(); }
PORT(8c158040, 24) { c->r[0] = menu_cancel(); }
PORT(8c158060, 24) { c->r[0] = player_accepts(1); }
PORT(8c1580a0, 24) { c->r[0] = player_accepts(2); }
PORT(8c1580e0, 72) { c->r[0] = menu_accept(); }
PORT(8c158120, 24) { c->r[0] = menu_start(); }
PORT(8c158160, 24) { c->r[0] = menu_any(); }

/* ---- the menus' lines of text --------------------------------------------------------------------------------- */

#define line_count GLOBAL(int32_t, 0x8C336298u)
#define line(i)    GLOBAL(ref, 0x8C33629Cu + 4 * (uint32_t)(i))
#define cursor     GLOBAL(ref, 0x8C33633Cu)
void menu_lines_free(void) {
    spend(ROUTINE);
    for (int32_t i = 0; i < line_count; i++) {
        AR0 = line(i);
        object_free(AR0);
        line(i) = 0;
        if (i + 1 < line_count) spend(11);
    }
    AR0 = cursor;
    cursor = 0;
    object_free(AR0);
    line_count = 0;
}
PORT(8c158320, 400000) { (void)c; menu_lines_free(); }


/* The cursor and the bars belong to different flat lists. The cursor stays hidden until it is placed. */
static void menu_size(float scale) {
    spend(ROUTINE);
    ref object = AR0;
    if (!object_number_parts(object)) return;
    object_add_motions(object);
    AR0 = OBJECT(object)->parts;
    AR1 = PART(AR0)->motion;
    R0 = MOTION(AR1)->flags |= SIZED;
    MOTION(AR1)->size = scale;
    AR0 = object;
}
PORT(8c1581e0, 90000) { menu_size(kr_bits_f(c->fr[4])); }

static void menu_cursor(kr_ctx *c, uint32_t model) {
    spend(ROUTINE);
    if (cursor) return;
    AR1 = REF(model);
    port_call(c, 0x8C0689E0u);                     /* also used by the enhanced roster */
    if (LEAVE || !AR0) return;
    cursor = AR0;
    show_flat(list_717c, AR0, 0xA2);
    OBJECT(AR0)->position = (struct vector){0.0f, -4000.0f, 1.35f};
}
PORT(8c158280, 100000) { menu_cursor(c, c->r[4]); }

static void menu_bar(kr_ctx *c, uint32_t model, float x, float y, float z) {
    spend(ROUTINE);
    AR1 = REF(model);
    port_call(c, 0x8C0689E0u);
    if (LEAVE || !AR0) return;
    uint32_t index = (uint32_t)line_count;
    line(index) = AR0;
    line_count = (int32_t)(index + 1);
    show_flat(list_7178, AR0, 0xA2);
    OBJECT(AR0)->position = (struct vector){x, y, z};
}
PORT(8c1583a0, 100000) { menu_bar(c, c->r[4], kr_bits_f(c->fr[4]), kr_bits_f(c->fr[5]), kr_bits_f(c->fr[6])); }

/* Both text forms use font 4. The centred one must still pass through the banner enhancement. */
static void menu_text(kr_ctx *c, uint32_t text, float x, float y, int centred) {
    spend(ROUTINE);
    put_aside_too();
    if (LEAVE) return;
    AR1 = REF(text);
    R0 = 0xA000;
    R1 = 4;
    F3 = x;
    F4 = y;
    if (centred) port_call(c, 0x8C0DA140u);
    else text_make();
    if (!LEAVE) take_back_too();
}
static void menu_centre(kr_ctx *c, uint32_t text, float y) { menu_text(c, text, 0.0f, y, 1); }
PORT(8c158440, 80000) { menu_centre(c, c->r[4], kr_bits_f(c->fr[4])); }
PORT(8c1584e0, 80000) { menu_text(c, c->r[4], kr_bits_f(c->fr[4]), kr_bits_f(c->fr[5]), 0); }

/* The object is a word pointer, but the coordinates are at a byte address. */
static void menu_position(ref object, uint32_t point) {
    spend(ROUTINE);
    struct vector *to = &OBJECT(object)->position;
    const struct vector *from = port_view(point);
    to->x = from->x;
    to->y = from->y;
    to->z = from->z;
}
PORT(8c158580, 24) { menu_position(c->r[4], c->r[5]); }

/* ---- the demonstration --------------------------------------------------------------------------------------- */

enum { DEMO_WORDS = 0x8C1585C0u, WATCH_START = 0x8C158720u, GAME_OVER = 0x8C088D20u, MENU_ID = 0x1000 };
#define leave_demo GLOBAL(uint32_t, 0x8C336340u)

/* AR4 keeps the byte address of the second line's height. Moving it out of view makes the prompt blink. */
PORT(8c1585c0, 200000) {
    spend(ROUTINE);
    if (!step_now()) {
        menu_centre(c, 0x8C17BCF0u, -100.0f);
        menu_centre(c, 0x8C17BCFCu, 135.0f);
        OBJECT(AR0)->position.z = 1.25f;
        AR4 = 0x8C000000u | ADDRESS((AR0 + 22) & 0xFFFFFFu);
    } else {
        float *height = port_edit(AR4, sizeof(float));
        int visible = *height == 135.0f;
        *height = visible ? 500.0f : 135.0f;
        spend(visible ? 29 : 31);
    }
    process_sleep(15, DEMO_WORDS, 1);
}

static void back_to_title(void) {
    spend(ROUTINE);
    R0 = 0;
    scene_is_plain();
    process_start(GAME_OVER, MENU_ID);
    if (!LEAVE) process_end();
}
PORT(8c1586c0, 9000) { (void)c; back_to_title(); }

PORT(8c158720, 600000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        process_sleep(1, WATCH_START, 1);
        break;
    case 1:
        if (!(menu_starts & 0x24)) {
            spend(20);
            process_sleep(1, WATCH_START, 1);
            break;
        }
        R2 = 0;
        play_numbered(c);
        R2 = 72;
        play_numbered(c);
        process_kill_others();
        R1 = 6;
        process_call(c, screen_gets_dark, WATCH_START, 2);
        break;
    default:
        leave_demo = REGISTER(0x8C2F3068u) == 17;
        scene_clear();
        back_to_title();
        break;
    }
}

/* ---- from the menu to a game -------------------------------------------------------------------------------- */

#define in_pairs    GLOBAL(uint32_t, 0x8C21F044u)
#define endurance   GLOBAL(uint32_t, 0x8C3377A8u)
#define body_loads  GLOBAL(uint8_t, 0x8C33620Cu)
#define second_unavailable     GLOBAL(uint32_t, 0x8C336204u)
enum { FIRST_ARENA = 0x8C088D60u, BEGIN_MATCH = 0x8C088F80u, PRACTICE_MENU = 0x8C15A600u };

static void scores_reset(void) {
    spend(ROUTINE);
    R0 = 0;
    GLOBAL(uint32_t, 0x8C3249D4u) = 0;
    GLOBAL(uint32_t, 0x8C3249D8u) = 0;
    if (!GLOBAL(uint32_t, 0x8C3377C0u) && !GLOBAL(uint32_t, 0x8C3377CCu))
        GLOBAL(uint32_t, 0x8C32E424u) = 0;
    REGISTER(0x8C2F3020u) = 0;
    GLOBAL(uint32_t, 0x8C31CBA8u) = 0;
    REGISTER(0x8C2F3028u) = 15;
    GLOBAL(uint32_t, 0x8C316250u) = 0;
    GLOBAL(uint32_t, 0x8C316254u) = 0;
    GLOBAL(uint32_t, 0x8C3361A4u) = 0;
}
PORT(8c0654c0, 24) { (void)c; scores_reset(); }

static void new_game(void) {
    spend(ROUTINE);
    R0 = GLOBAL(uint32_t, 0x8C32C180u) = 0;
    scene_clear();
    if (LEAVE) return;
    scores_reset();
    SELF->id = R0 = MENU_ID;
}
PORT(8c158880, 510000) { (void)c; new_game(); }

/* AR1 is the player's winning streak, AR0 the state that tells selection to wait for a human. */
static void player_ready(void) {
    spend(ROUTINE);
    *EDIT(uint32_t, AR1) = R0 = 0;
    *EDIT(uint32_t, AR0) = R0 = 2;
}
PORT(8c158900, 24) { (void)c; player_ready(); }

static void join_menu_game(unsigned player) {
    AR0 = REF(0x8C33619Cu) + (player - 1);
    AR1 = REF(0x8C316250u) + (player - 1);
    player_ready();
}
static void start_game(kr_ctx *c, int pairs) {
    new_game();
    in_pairs = pairs;
    R2 = 0;
    play_numbered(c);
    port_go_on(c, FIRST_ARENA);
}
static void against_computer(kr_ctx *c, int pairs) {
    spend(ROUTINE);
    join_menu_game(accepted_by == 1 ? 1 : 2);
    start_game(c, pairs);
}
static void two_player_game(kr_ctx *c, int pairs) {
    spend(ROUTINE);
    set_flag(CARRY, second_unavailable != 0);
    if (second_unavailable) return;
    join_menu_game(1);
    join_menu_game(2);
    start_game(c, pairs);
}
PORT(8c158940, 4000000) { against_computer(c, 0); }
PORT(8c158cc0, 4000000) { against_computer(c, 1); }
PORT(8c158a80, 4000000) { two_player_game(c, 0); }
PORT(8c158d60, 4000000) { two_player_game(c, 1); }

static void start_endurance(kr_ctx *c, int limited) {
    spend(ROUTINE);
    endurance = 1;
    GLOBAL(uint32_t, 0x8C3377ACu) = 1;
    if (limited) {
        GLOBAL(uint32_t, 0x8C3377BCu) = 1;
        GLOBAL(uint32_t, 0x8C3377B4u) = 0;
        GLOBAL(uint32_t, 0x8C3377B8u) = 0;
    }
    against_computer(c, 0);
}
PORT(8c1589e0, 4000000) { start_endurance(c, 0); }
PORT(8c158a20, 4000000) { start_endurance(c, 1); }

PORT(8c158b40, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        set_flag(CARRY, 0);
        endurance = 1;
        GLOBAL(uint32_t, 0x8C3377ACu) = 1;
        GLOBAL(uint32_t, 0x8C3377B0u) = 1;
        join_menu_game(1);
        join_menu_game(2);
        new_game();
        in_pairs = 0;
        character_1 = 0;
        character_2 = 0;
        arena_next();
    }
    R2 = 0;
    play_numbered(c);
    R0 = (uint32_t)the_arena;
    port_call(c, 0x8C099320u);                     /* arena and roster enhancements also load here */
    if (LEAVE) return;
    kodes_reset();
    if (LEAVE) return;
    AR4 = REF(0x8C3361B0u);
    body_loads = 1;
    R0 = character_1;
    R1 = 0;
    port_call(c, 0x8C1328E0u);
    if (LEAVE) return;
    R0 = character_2;
    R1 = 1;
    port_call(c, 0x8C1328E0u);
    if (LEAVE) return;
    body_loads = 0;
    port_go_on(c, BEGIN_MATCH);
}

PORT(8c158e40, 4000000) {
    spend(ROUTINE);
    leave_demo = 0;
    join_menu_game(accepted_by == 1 ? 1 : 2);
    new_game();
    in_pairs = 0;
    port_go_on(c, PRACTICE_MENU);
}
