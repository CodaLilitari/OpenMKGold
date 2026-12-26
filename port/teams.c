/* Team sizes, the shared or independent character picks, and team matches.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {
    SIZE_PAGE = 0x8C337278u, TEAM_PAGE = 0x8C337350u, PLAYER_PAGE = 0x8C3374A8u,
    SET_SIZE = 0x8C161400u, PICK_FACE = 0x8C1620E0u, SHARED = 0x8C1623E0u, SEPARATE = 0x8C162D80u,
    START_TEAMS = 0x8C163440u, TEAM_OVER = 0x8C163640u
};
#define count(side)       REGISTER(0x8C337218u + 4u * (side))
#define joined(side)      REGISTER(0x8C337220u + 4u * (side))
#define player_count      REGISTER(0x8C337AD8u)
#define member(side)      REGISTER(0x8C337ADCu + 4u * (side))
#define team_winner       REGISTER(0x8C337AE4u)
#define phase(side)       REGISTER(0x8C337AE8u + 4u * (side))
#define menu_owner        GLOBAL(uint8_t, 0x8C3378CFu)
#define keys              REGISTER(0x8C2F3088u)
#define starts            REGISTER(0x8C2F3094u)
#define row               SELF->local[0]
#define face_slot(i)      SELF->local[1 + (i)]
#define selected(side)    (5u * (side) + member(side))
#define face(i)           GLOBAL(int8_t, 0x8C33793Cu + 24u * (i))
#define losses(i)         GLOBAL(uint8_t, 0x8C33793Du + 24u * (i))
#define defeated(i)       GLOBAL(uint8_t, 0x8C33793Eu + 24u * (i))
#define human(i)          GLOBAL(uint8_t, 0x8C33793Fu + 24u * (i))
#define centred_by        GLOBAL(float, 0x8C2F30D8u)

static void play(kr_ctx *c, uint32_t number) {
    R2 = number;
    play_numbered(c);
}
static void speak(kr_ctx *c, uint32_t n) {
    spend(ROUTINE);
    play(c, REGISTER(0x8C337228u + n * 4));
}
PORT(8c160ee0, 100100) { speak(c, c->r[4]); }
static int pressed(kr_ctx *c, uint32_t test) {
    port_call(c, test);
    return c->r[0] != 0;
}
static void drop(ref object) {
    AR0 = object;
    object_free(object);
}
static ref text_slot(uint32_t page, unsigned i) {
    return AR7 + (uint32_t)GLOBAL(int8_t, page + 36 * i + 16);
}
static void drop_lines(uint32_t page, unsigned lines, unsigned cycles) {
    for (unsigned i = 0; i < lines; ++i) {
        if (i) spend(cycles);
        drop(*VIEW(ref, text_slot(page, i)));
    }
}
static void drop_faces(unsigned cycles) {
    for (unsigned side = 0; side < 2; ++side) {
        for (int32_t i = 0; i < (int32_t)count(side); ++i) {
            if (i) spend(side ? 16 : cycles);
            drop(face_slot(side * 5 + i));
        }
    }
}
static void layer(kr_ctx *c, ref model, uint32_t back) {
    AR1 = model;
    port_call_at(c, 0x8C0689E0u, back);
}
static void face_new(kr_ctx *c) {
    spend(ROUTINE);
    layer(c, 0x15EA37, 0x8C161238u);
    if (LEAVE) return;
    show_flat(list_7178, AR0, 0xA2);
    if (!LEAVE) OBJECT(AR0)->position.z = 2.0f;
}
PORT(8c161220, 100000) { face_new(c); }
static void defeat_mark(kr_ctx *c) {
    spend(ROUTINE);
    layer(c, 0x15E977, 0x8C1612B8u);
    if (LEAVE) return;
    c->fr[4] = kr_f_bits(1.2f);
    port_call(c, 0x8C1581E0u);
    show_flat(list_717c, AR0, 0xA2);
    if (!LEAVE) OBJECT(AR0)->position.z = 16.0f;
}
PORT(8c1612a0, 100000) { defeat_mark(c); }
static void face_set(kr_ctx *c) {
    spend(ROUTINE);
    AR1 = REF(REGISTER(0x8C337148u + 4 * R0));
    AR6 = OBJECT(AR0)->parts;
    PART(AR6)->mesh = AR1;
    c->r[0] = R0 * 4;
}
PORT(8c161940, 24) { face_set(c); }

/* On the size page all five faces for either team are ready. Choosing
 * a size just moves the unused ones to the left of the screen. */
static void size_places(void) {
    for (unsigned side = 0; side < 2; side++) {
        int32_t n = (int32_t)count(side);
        centred_by = (float)n * 60.0f - 60.0f;
        for (int i = 0; i < 5; i++) {
            if (i) spend(29);
            AR0 = face_slot(5 * side + i);
            OBJECT(AR0)->position.x = i < n ? (float)i * 120.0f - centred_by : -4000.0f;
            OBJECT(AR0)->position.y = side ? 72.0f : -68.0f;
        }
    }
    process_sleep(1, SET_SIZE, 1);
}
static void bars(kr_ctx *c, int size, int two_pads) {
    uint32_t page = size ? SIZE_PAGE : TEAM_PAGE;
    unsigned lines = size ? 6 : 8;
    for (unsigned i = 0; i < lines; i++) {
        if (i) spend(size ? 34 : 37);
        if (!i || (i >= 3 && i <= (two_pads ? 4u : 5u))) {
            c->r[4] = 0x8C5718CCu;
            c->fr[4] = 0;
            c->fr[5] = kr_f_bits(GLOBAL(float, page + 36 * i + 28) - 5.0f);
            c->fr[6] = REGISTER(page + 36 * i + 32);
            port_call(c, 0x8C1583A0u);
        }
        *EDIT(ref, text_slot(page, i)) = 0;
    }
    c->r[4] = 0x8C337DECu;
    port_call(c, 0x8C158280u);
}
static void team_screen(void) {
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 14;
}
static void size_open(kr_ctx *c) {
    REGISTER(0x8C32E424u) = 1;
    team_screen();
    port_call(c, 0x8C0649A0u);
    if (LEAVE) return;
    AR0 = 0x15E2B0;
    model_read(c);
    if (LEAVE) return;
    port_call(c, 0x8C15CFC0u);
    bars(c, 1, 0);
    for (unsigned i = 0; i < 10; i++) {
        if (i) spend(18);
        R0 = 16;
        face_new(c);
        face_slot(i) = AR0;
    }
    row = 3;
    play(c, 9);
    size_places();
}
static void size_exit(kr_ctx *c) {
    port_call(c, 0x8C1610E0u);
    R1 = 32;
    process_call(c, screen_gets_dark, SET_SIZE, 2);
}
static void size_read(kr_ctx *c) {
    port_call(c, 0x8C1610E0u);
    c->r[4] = SIZE_PAGE;
    port_call(c, 0x8C15A3E0u);
    c->r[4] = SIZE_PAGE;
    port_call(c, 0x8C15A460u);
    if (pressed(c, 0x8C158040u)) {
        play(c, 815);
        size_exit(c);
        return;
    }
    if (player_count != 2) {
        if (!joined(0)) port_call(c, 0x8C15B7C0u);
        if (!joined(1)) port_call(c, 0x8C15B860u);
        port_call(c, 0x8C15B900u);
    }
    if (pressed(c, 0x8C1580E0u)) {
        AR0 = REGISTER(SIZE_PAGE + 12 + 36 * row);
        if ((menu_owner != 1 || joined(0)) && (menu_owner != 2 || joined(1))) {
            if (AR0) {
                port_call_at(c, AR0, 0x8C1617A6u);
                if (LEAVE) return;
            }
            if (FLAGS & CARRY) {
                size_exit(c);
                return;
            }
        }
    }
    for (unsigned side = 0; side < 2; side++) {
        if ((starts & (side ? 32u : 4u)) && !joined(side)) {
            joined(side) = 1;
            player_count = 2;
            play(c, 815);
        }
    }
    spend(356);
    size_places();
}

PORT(8c160f20, 4000000) {
    spend(ROUTINE);
    player_count = 1;
    joined(0) = menu_owner == 1;
    joined(1) = menu_owner != 1;
    port_go_on(c, SET_SIZE);
}
PORT(8c160f80, 4000000) {
    spend(ROUTINE);
    set_flag(CARRY, REGISTER(0x8C336204u) != 0);
    if (FLAGS & CARRY) return;
    player_count = 2;
    port_go_on(c, SET_SIZE);
}
PORT(8c161400, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: size_open(c); break;
    case 1: size_read(c); break;
    default:
        REGISTER(0x8C336488u) = REGISTER(0x8C336340u) = 1;
        port_go_on(c, 0x8C159480u);
    }
}
PORT(8c161320, 4000000) {
    spend(ROUTINE);
    play(c, 810);
    drop_lines(SIZE_PAGE, 6, 15);
    for (unsigned i = 0; i < 10; i++) {
        if (i) spend(14);
        drop(face_slot(i));
    }
    menu_lines_free();
    port_go_on(c, player_count == 2 ? SEPARATE : SHARED);
}
PORT(8c161ba0, 4000000) {
    spend(ROUTINE);
    play(c, 805);
    menu_lines_free();
    drop_lines(TEAM_PAGE, 8, 15);
    drop_faces(15);
    port_go_on(c, START_TEAMS);
}

/* ---- picking fighters -------------------------------------------------------------------------- */
static void prompt(kr_ctx *c, unsigned side, int two_pads) {
    uint32_t text;
    switch (phase(side)) {
    case 0:
        text = two_pads ? (side ? 0x8C17C6E0u : 0x8C17C698u) : (side ? 0x8C17C658u : 0x8C17C618u);
        break;
    case 1:
        text = two_pads ? (side ? 0x8C17C6F8u : 0x8C17C6B0u) : (side ? 0x8C17C670u : 0x8C17C630u);
        break;
    case 2:
        text = two_pads ? (side ? 0x8C17C714u : 0x8C17C6CCu) : (side ? 0x8C17C688u : 0x8C17C648u);
        break;
    default: return;
    }
    c->r[15] -= 4;
    REGISTER(c->r[15]) = text;
    c->r[4] = 0x8C3377D0u;
    port_call(c, 0x8C061D00u);
    c->r[15] += 4;
}
static void team_text(kr_ctx *c, int two_pads) {
    spend(ROUTINE);
    uint32_t page = two_pads ? PLAYER_PAGE : TEAM_PAGE;
    for (unsigned i = 0; i < (two_pads ? 5u : 8u); i++) {
        if (i) spend(131);
        uint32_t line = page + 36 * i;
        drop(*VIEW(ref, text_slot(page, i)));
        if (i == 3 || i == 4) prompt(c, i - 3, two_pads);
        R0 = c->fr[4] = REGISTER(line + 28);
        AR0 = c->r[4] = REGISTER(line + 20);
        port_call(c, 0x8C158440u);
        struct vector *at = &OBJECT(AR0)->position;
        at->z = GLOBAL(float, line + 32);
        GLOBAL(float, line + 24) = at->x;
        R1 = (uint32_t)GLOBAL(int8_t, line + 16);
        *EDIT(ref, AR7 + R1) = AR0;
        at->y = GLOBAL(float, line + 28);
    }
}
PORT(8c161ca0, 850000) { team_text(c, 0); }
PORT(8c162920, 530000) { team_text(c, 1); }

static void make_faces(kr_ctx *c) {
    spend(ROUTINE);
    for (unsigned side = 0; side < 2; side++) {
        int32_t n = (int32_t)count(side);
        centred_by = (float)n * 60.0f - 60.0f;
        for (int32_t i = 0; i < n; i++) {
            if (i) spend(side ? 75 : 69);
            unsigned slot = 5 * side + i;
            R0 = 16;
            face_new(c);
            face_slot(slot) = AR0;
            struct object *o = OBJECT(AR0);
            o->position = (struct vector){(float)i * 120.0f - centred_by, side ? 50.0f : -75.0f, 2.0f};
            o->angles.y = 0.0f;
            R0 = (uint32_t)face(slot);
            face_set(c);
            if (defeated(slot)) {
                defeat_mark(c);
                OBJECT(AR0)->position = (struct vector){(float)i * 120.0f - centred_by, side ? 82.0f : -75.0f, 2.0f};
            }
        }
    }
}
PORT(8c161e40, 2100000) { make_faces(c); }
static void align_faces(void) {
    spend(ROUTINE);
    for (unsigned side = 0; side < 2; side++) {
        for (int32_t i = 0; i < (int32_t)count(side); i++) {
            if (i) spend(11);
            AR0 = face_slot(5 * side + i);
            OBJECT(AR0)->position.y = side ? 82.0f : -78.0f;
        }
    }
}
PORT(8c162040, 112) { (void)c; align_faces(); }

static void hide_frames(unsigned index) {
    for (unsigned i = 0; i < 2; i++) {
        AR5 = SELF->local[index + i];
        OBJECT(AR5)->position = (struct vector){0};
    }
}
static void blink(unsigned side) {
    R0 = selected(side) + 13;
    if (frames_passed & 8) {
        AR0 = *VIEW(ref, AR7 + R0);
        const struct vector *at = &VIEW(struct object, AR0)->position;
        F0 = at->x;
        F1 = at->y;
        F2 = at->z;
        OBJECT(AR5)->position = *at;
    }
}
static void team_frame(void) {
    spend(ROUTINE);
    hide_frames(19);
    if (row == 3 || row == 4) {
        unsigned side = row - 3;
        AR5 = SELF->local[19 + side];
        blink(side);
    }
}
PORT(8c1622e0, 24) { (void)c; team_frame(); }

/* The shared pad can cycle through all twenty portraits. The independent
 * two-pad mode wraps at fifteen, just as it did on this disc. */
static void rotate_face(kr_ctx *c, unsigned left, int span) {
    if (keys & left) {
        play(c, 800);
        if (--face(R1) < 0) face(R1) = (int8_t)(span - 1);
    }
    if (keys & (left << 1)) {
        play(c, 800);
        if (++face(R1) == span) face(R1) = 0;
    }
}
static void pick_face(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) team_screen();
    else {
        team_frame();
        if (row == 3 || row == 4) {
            unsigned side = row - 3;
            AR4 = face_slot(selected(side));
            R1 = selected(side);
        }
        align_faces();
        port_call(c, menu_owner == 1 ? 0x8C15B8C0u : 0x8C15B820u);
        rotate_face(c, 0x404, 20);
        if (pressed(c, 0x8C1580E0u)) {
            speak(c, (uint32_t)face(R1));
            process_return(c);
            return;
        }
        R0 = (uint32_t)face(R1);
        AR0 = AR4;
        face_set(c);
        spend(148);
    }
    process_sleep(1, PICK_FACE, 1);
}
PORT(8c1620e0, 500000) { pick_face(c); }

static void initial_teams(void) {
    for (unsigned i = 0; i < 10; i++) {
        if (i) spend(12);
        face(i) = GLOBAL(int8_t, 0x8C17C7DCu + i);
        losses(i) = defeated(i) = 0;
        human(i) = 1;
    }
    if (player_count == 1) {
        unsigned cpu = joined(0) ? 5 : 0;
        for (unsigned i = 0; i < 5; i++) {
            if (i) spend(5);
            human(cpu + i) = 0;
        }
    }
}
static int frames_new(kr_ctx *c, int two_pads) {
    for (unsigned side = 0; side < 2; side++) {
        uint32_t back = two_pads ? (side ? 0x8C162EDEu : 0x8C162EA2u) : (side ? 0x8C16248Au : 0x8C162450u);
        layer(c, side ? 0x15E987 : 0x15E97F, back);
        if (LEAVE) return 0;
        show_flat(list_717c, AR0, 0xA2);
        if (LEAVE) return 0;
        SELF->local[(two_pads ? 17 : 19) + side] = AR0;
    }
    return 1;
}
static int teams_open(kr_ctx *c, int two_pads) {
    if (!two_pads && !frames_new(c, 0)) return 0;
    bars(c, 0, two_pads);
    initial_teams();
    if (two_pads && !frames_new(c, 1)) return 0;
    make_faces(c);
    phase(0) = phase(1) = 0;
    member(0) = member(1) = team_winner = 0;
    if (two_pads) {
        SELF->local[19] = 3;
        SELF->local[20] = 4;
    } else row = 3;
    port_call(c, 0x8C1581A0u);
    return 1;
}
static void hide_hint(unsigned i) {
    AR0 = SELF->local[i];
    OBJECT(AR0)->position.y = 1000.0f;
    AR0 = SELF->local[i + 1];
    OBJECT(AR0)->position.y = 1000.0f;
}
static int back_to_sizes(kr_ctx *c) {
    if (!pressed(c, 0x8C158040u)) return 0;
    play(c, 815);
    port_go_on(c, SET_SIZE);
    return 1;
}
PORT(8c1623e0, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step == 1) {
        phase(0) = phase(1) = 0;
        play(c, 810);
        process_sleep(1, SHARED, 2);
        return;
    }
    if (!step && !teams_open(c, 0)) return;
    align_faces();
    team_frame();
    if (!joined(0)) port_call(c, 0x8C15B820u);
    if (!joined(1)) port_call(c, 0x8C15B8C0u);
    team_text(c, 0);
    hide_hint(17);
    if (row == 5) {
        c->r[4] = TEAM_PAGE;
        port_call(c, 0x8C15A3E0u);
        AR0 = REGISTER(0x8C33633Cu);
        port_call(c, 0x8C06ABA0u);
    } else {
        AR0 = REGISTER(0x8C33633Cu);
        object_unseen();
    }
    c->r[4] = TEAM_PAGE;
    port_call(c, 0x8C15A460u);
    if (back_to_sizes(c)) return;
    if (pressed(c, 0x8C1580E0u)) {
        if (row == 3 || row == 4) {
            phase(row - 3) = 1;
            play(c, 810);
            team_text(c, 0);
            hide_hint(12);
            process_call(c, pick_face, SHARED, 1);
            return;
        }
        AR0 = REGISTER(TEAM_PAGE + 36 * row + 12);
        if (AR0) port_call_at(c, AR0, 0x8C1628AEu);
        if (LEAVE || (FLAGS & CARRY)) return;
    }
    process_sleep(1, SHARED, 2);
}

/* Each pad moves its own frame. A toggles between choosing a member
 * and cycling his portrait. Start locks that team for the fight. */
static void move_player(kr_ctx *c, unsigned side) {
    unsigned left = 4u << (side * 8);
    if (!phase(side)) {
        if ((keys & left) && (int32_t)member(side) > 0) {
            play(c, 800);
            member(side)--;
        }
        if ((keys & (left << 1)) && (int32_t)member(side) < (int32_t)(count(side) - 1)) {
            play(c, 800);
            member(side)++;
        }
    }
    if (phase(side) == 1) {
        R1 = selected(side);
        rotate_face(c, left, 15);
        R0 = (uint32_t)face(R1);
        AR0 = face_slot(selected(side));
        face_set(c);
    }
}
static void move_players(kr_ctx *c) {
    spend(ROUTINE);
    move_player(c, 0);
    move_player(c, 1);
}
PORT(8c162ac0, 810000) { move_players(c); }

static void player_frame(unsigned side) {
    if (phase(side) == 2) return;
    AR5 = SELF->local[17 + side];
    uint32_t which = SELF->local[19 + side];
    if (which == 3 || which == 4) blink(which - 3);
}
static void toggle_portrait(kr_ctx *c, unsigned side) {
    if (!pressed(c, side ? 0x8C1580A0u : 0x8C158060u)) return;
    if (!phase(side)) {
        phase(side) = 1;
        play(c, 805);
    } else if (phase(side) == 1) {
        phase(side) = 0;
        play(c, 810);
        R1 = selected(side);
        speak(c, (uint32_t)face(R1));
    }
}
PORT(8c162d80, 4000000) {
    spend(ROUTINE);
    if (!step_now() && !teams_open(c, 1)) return;
    align_faces();
    hide_frames(17);
    player_frame(0);
    player_frame(1);
    team_text(c, 1);
    move_players(c);
    toggle_portrait(c, 0);
    toggle_portrait(c, 1);
    if (phase(0) == 2 && phase(1) == 2) {
        drop_faces(16);
        drop_lines(PLAYER_PAGE, 5, 16);
        port_go_on(c, START_TEAMS);
        return;
    }
    for (unsigned side = 0; side < 2; side++) {
        if ((starts & (side ? 32u : 4u)) && phase(side) != 2) {
            phase(side) = 2;
            play(c, 815);
        }
    }
    if (!back_to_sizes(c)) process_sleep(1, SEPARATE, 1);
}

#define first_round   GLOBAL(uint8_t, 0x8C33755Cu)
#define match_number  REGISTER(0x8C32E424u)
static void set_pair(kr_ctx *c, uint32_t one, uint32_t two) {
    c->r[4] = 0x8C33793Cu + 24 * one;
    c->r[5] = 0x8C33793Cu + 24 * two;
    port_call(c, 0x8C15FBA0u);
}
static void next_round(kr_ctx *c, int set) {
    if (set) set_pair(c, selected(0), selected(1));
    R0 = (random_word() & 3) + 3;
    int32_t skill = (int32_t)match_number / 4;
    REGISTER(0x8C324734u) = (uint32_t)(skill > 4 ? 4 : skill);
    REGISTER(0x8C3249D4u) = R0;
    port_go_on(c, 0x8C15FD00u);
}
static void flash_pair(void) {
    align_faces();
    R0 = member(0) + 13;
    R1 = member(1) + 18;
    if ((frames_passed & 8) && (int32_t)R5 <= 284) {
        for (unsigned side = 0; side < 2; side++) {
            AR0 = face_slot(selected(side));
            OBJECT(AR0)->position.y = 2000.0f;
        }
    }
    process_sleep(1, TEAM_OVER, 2);
}
static void centre(kr_ctx *c, uint32_t text, float y) {
    c->r[4] = text;
    c->fr[4] = kr_f_bits(y);
    port_call(c, 0x8C158440u);
}
static void scoreboard(kr_ctx *c) {
    play(c, 74);
    play(c, 79);
    if (LEAVE) { spend(97); return; }
    const float heights[] = {-105.0f, -80.0f, 0.0f, 85.0f};
    for (unsigned n = 0; n < 4; n++) {
        c->r[4] = n ? 0x8C5718ACu : 0x8C57188Cu;
        c->fr[4] = 0;
        c->fr[5] = kr_f_bits(heights[n]);
        c->fr[6] = kr_f_bits(1.0f);
        port_call(c, 0x8C1583A0u);
    }
    centre(c, 0x8C17C75Cu, -100.0f);
    int one = team_winner == 1;
    centre(c, one ? 0x8C17C768u : 0x8C17C784u, -75.0f);
    centre(c, one ? 0x8C17C774u : 0x8C17C794u, 5.0f);
    centre(c, 0x8C17C294u, 90.0f);
    process_sleep(1, TEAM_OVER, 4);
}
static void standings(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        scene_clear();
        if (LEAVE) return;
        if (first_round) first_round = 0;
        else {
            port_call(c, 0x8C0649A0u);
            if (LEAVE) return;
            AR0 = 0x15E2B0;
            model_read(c);
            if (LEAVE) return;
            port_call(c, 0x8C15CFC0u);
        }
        make_faces(c);
        align_faces();
        if (team_winner) scoreboard(c);
        else next_round(c, 1);
        break;
    case 1:
        if (pressed(c, 0x8C158160u)) next_round(c, 1);
        else if ((int32_t)++R5 <= 59) {
            spend(30);
            process_sleep(1, TEAM_OVER, 1);
        } else {
            R5 = 0;
            flash_pair();
        }
        break;
    case 2:
        if (pressed(c, 0x8C158160u)) play(c, 815);
        else if ((int32_t)++R5 <= 299) { spend(89); flash_pair(); return; }
        next_round(c, 1);
        break;
    case 3: next_round(c, 0); break;
    case 4:
        if (!pressed(c, 0x8C1580E0u)) {
            spend(122);
            process_sleep(1, TEAM_OVER, 4);
        } else {
            play(c, 805);
            R1 = 32;
            process_call(c, screen_gets_dark, TEAM_OVER, 5);
        }
        break;
    default:
        REGISTER(0x8C336488u) = 0;
        REGISTER(0x8C336340u) = 0;
        port_go_on(c, 0x8C062260u);
        break;
    }
}
PORT(8c163640, 4000000) { standings(c); }
PORT(8c163440, 4000000) {
    spend(ROUTINE);
    port_call(c, 0x8C158320u);
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 14;
    REGISTER(0x8C3377C0u) = 1;
    REGISTER(0x8C3377CCu) = 1;
    member(0) = member(1) = 0;
    first_round = 1;
    standings(c);
}

static int none_left(unsigned side) {
    int all = 1;
    for (int32_t i = 0; i < (int32_t)count(side); ++i) {
        if (i) spend(9);
        if (!defeated(5 * side + i)) all = 0;
    }
    return all;
}
static void substitute(unsigned side) {
    for (;;) {
        if (++member(side) == count(side)) member(side) = 0;
        if (!defeated(selected(side))) break;
        spend(side ? 17 : 15);
    }
}
PORT(8c1634a0, 4000000) {
    spend(ROUTINE);
    R0 = 0;
    scene_is_plain();
    arena_next();
    uint32_t lost = selected(round_winner == 1);
    defeated(lost) = 1;
    losses(lost)++;
    match_number++;
    if (none_left(0)) team_winner = 2;
    else if (none_left(1)) team_winner = 1;
    else {
        if (round_winner == 2) substitute(0);
        if (round_winner == 1) substitute(1);
        standings(c);
        return;
    }
    member(0) = member(1) = 0;
    standings(c);
}

/* Automatic matches keep a tally by character. The low counter advances
 * even at 23, only the high counter is reset on reaching that value. */
#define auto_face(side)    GLOBAL(uint8_t, 0x8C337565u - (side))
PORT(8c163b00, 4000000) {
    spend(ROUTINE);
    if (!step_now() && (round_winner == 1 || round_winner == 2)) {
        uint32_t winner = round_winner == 1 ? character_1 : character_2;
        REGISTER(0x8C337568u + winner * 4)++;
    }
    scene_clear();
    if (LEAVE) return;
    port_call(c, 0x8C0649A0u);
    if (LEAVE) return;
    REGISTER(0x8C3377C0u) = 1;
    REGISTER(0x8C337560u) = 1;
    if (++auto_face(0) == 23 && ++auto_face(1) == 23) auto_face(1) = 0;
    face(0) = (int8_t)auto_face(0);
    face(1) = (int8_t)auto_face(1);
    human(0) = human(1) = 0;
    set_pair(c, 0, 1);
    port_go_on(c, 0x8C15FD00u);
}
PORT(8c163c20, 24) {
    (void)c;
    spend(ROUTINE);
    if (round_winner == 1) R0 = character_1;
    if (round_winner == 2) R0 = character_2;
    if (R0 == 7) GLOBAL(uint8_t, 0x8C336211u) = 1;
    if (R0 == 6) GLOBAL(uint8_t, 0x8C33620Fu) = 1;
    if (R0 == 20) GLOBAL(uint8_t, 0x8C336213u) = 1;
}
