/* Choices shared by Options, Cheats, Practice and the team menus.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define difficulty      REGISTER(0x8C316204u)
#define rounds_to_win   REGISTER(0x8C3369A0u)
#define continues       REGISTER(0x8C3369ACu)
#define versus_enabled  REGISTER(0x8C336780u)
#define jump_pack       GLOBAL(uint8_t, 0x8C3369A4u)
#define effects_volume  GLOBAL(uint8_t, 0x8C3369A7u)
#define music_volume    GLOBAL(uint8_t, 0x8C3369A8u)

/* The caller clears carry first. A step past the end sets it, suppressing the click. */
static void adjust(uint32_t *value, int direction, int32_t limit) {
    spend(ROUTINE);
    int32_t before = (int32_t)*value;
    if (direction < 0 ? before > limit : before < limit) *value += (uint32_t)direction;
    else FLAGS |= CARRY;
}
PORT(8c15c8c0, 24) { (void)c; adjust(&difficulty,    -1, 0); }
PORT(8c15c900, 24) { (void)c; adjust(&difficulty,     1, 5); }
PORT(8c15c940, 24) { (void)c; adjust(&rounds_to_win, -1, 2); }
PORT(8c15c980, 24) { (void)c; adjust(&rounds_to_win,  1, 9); }
PORT(8c15cb00, 24) { (void)c; adjust(&continues,     -1, 0); }
PORT(8c15cb40, 24) { (void)c; adjust(&continues,      1, 9); }

PORT(8c15c9c0, 24) { (void)c; spend(ROUTINE); versus_enabled = !versus_enabled; }
PORT(8c15c9e0, 24) { (void)c; spend(ROUTINE); jump_pack = !jump_pack; }
PORT(8c15ca00, 24) { (void)c; spend(ROUTINE); blood_is_on = !blood_is_on; }
PORT(8c15ca20, 24) { (void)c; spend(ROUTINE); uint8_t *other = &GLOBAL(uint8_t, 0x8C3369A6u); *other = !*other; }

/* Both sliders make the driver reapply the music level, including at a limit. */
static void volume(kr_ctx *c, uint8_t *level, int direction) {
    spend(ROUTINE);
    if (direction < 0 ? *level != 0 : *level < 10) *level = (uint8_t)(*level + direction);
    else FLAGS |= CARRY;
    c->r[4] = music_volume;
    port_go_on(c, 0x8C060C80u);
}
PORT(8c15cb80, 40000) { volume(c, &effects_volume, -1); }
PORT(8c15cbc0, 40000) { volume(c, &effects_volume,  1); }
PORT(8c15cc20, 40000) { volume(c, &music_volume,   -1); }
PORT(8c15cc60, 40000) { volume(c, &music_volume,    1); }

/* ---- the cheat menu ----------------------------------------------------------------------------- */

#define easy_endings    REGISTER(0x8C33621Cu)
#define easy_first      REGISTER(0x8C336220u)
#define easy_second     REGISTER(0x8C336224u)
#define easy_pit        REGISTER(0x8C336228u)
#define danger_enabled  REGISTER(0x8C336214u)
#define cheat_kode      REGISTER(0x8C33622Cu)

PORT(8c15d640, 24) { (void)c; spend(ROUTINE); easy_endings = !easy_endings; }
PORT(8c15d660, 24) { (void)c; spend(ROUTINE); easy_first = !easy_first; }
PORT(8c15d680, 24) { (void)c; spend(ROUTINE); danger_enabled = !danger_enabled; }
PORT(8c15d6a0, 24) { (void)c; spend(ROUTINE); if ((int32_t)cheat_kode < 30) cheat_kode++; }
PORT(8c15d6c0, 24) { (void)c; spend(ROUTINE); if ((int32_t)cheat_kode > 0) cheat_kode--; }
PORT(8c15d6e0, 24) { (void)c; spend(ROUTINE); easy_second = !easy_second; }
PORT(8c15d700, 24) { (void)c; spend(ROUTINE); easy_pit = !easy_pit; }

/* ---- practice ------------------------------------------------------------------------------------ */

#define zone            REGISTER(0x8C3364B8u)
#define trainee         REGISTER(0x8C3364F0u)
#define partner         REGISTER(0x8C3364F4u)
#define training_level  REGISTER(0x8C336558u)
#define opponent_mode   REGISTER(0x8C336570u)
#define show_info       GLOBAL(uint8_t, 0x8C336574u)

static void cycle(uint32_t *choice, int direction, unsigned count) {
    spend(ROUTINE);
    *choice += (uint32_t)direction;
    if (direction < 0 && *choice == UINT32_MAX) *choice = count - 1;
    if (direction > 0 && *choice == count) *choice = 0;
}
static void practice_fighter(uint32_t *who, int direction) {
    cycle(who, direction, KUNG_LAO + 1);
    if (*who == GORO || *who == NOOB_SAIBOT) *who += (uint32_t)direction;
}
static void practice_partner(int direction) {
    cycle(&opponent_mode, direction, 3);
    if (opponent_mode == 2 && (REGISTER(0x8C336200u) || REGISTER(0x8C336204u)))
        opponent_mode = direction > 0 ? 0 : 1;     /* human requires two controllers */
}
PORT(8c159f40, 24) { (void)c; practice_fighter(&trainee, -1); }
PORT(8c159f80, 24) { (void)c; practice_fighter(&partner, -1); }
PORT(8c159fc0, 24) { (void)c; practice_fighter(&trainee,  1); }
PORT(8c15a000, 24) { (void)c; practice_fighter(&partner,  1); }
PORT(8c15a040, 24) { (void)c; cycle(&training_level, -1, 5); }
PORT(8c15a060, 24) { (void)c; cycle(&training_level,  1, 5); }
PORT(8c15a080, 24) { (void)c; practice_partner(1); }
PORT(8c15a0c0, 24) { (void)c; practice_partner(-1); }
PORT(8c15a100, 24) { spend(ROUTINE); show_info ^= 1; c->r[0] = (uint32_t)(int8_t)show_info; }
PORT(8c15a120, 24) { (void)c; cycle(&zone, -1, 13); }
PORT(8c15a140, 24) { (void)c; cycle(&zone,  1, 13); }

/* ---- team size and position --------------------------------------------------------------------- */

#define size_left     REGISTER(0x8C337218u)
#define size_right    REGISTER(0x8C33721Cu)
#define member_left   REGISTER(0x8C337ADCu)
#define member_right  REGISTER(0x8C337AE0u)

PORT(8c160fe0, 24) { (void)c; adjust(&size_left,  -1, 1); }
PORT(8c161020, 24) { (void)c; adjust(&size_left,   1, 5); }
PORT(8c161060, 24) { (void)c; adjust(&size_right, -1, 1); }
PORT(8c1610a0, 24) { (void)c; adjust(&size_right,  1, 5); }

static void member(uint32_t *who, unsigned count, int direction) {
    adjust(who, direction, direction < 0 ? 0 : (int32_t)(count - 1));
}
static void both_members(int direction) {
    spend(ROUTINE);
    member(&member_left, size_left, direction);
    TESTED = FLAGS;
    FLAGS &= ~CARRY;
    member(&member_right, size_right, direction);
    if (SELF->local[0] == 3) FLAGS = TESTED;       /* keep the limit of the highlighted team */
}
PORT(8c1619a0, 24) { (void)c; member(&member_left,  size_left, -1); }
PORT(8c1619e0, 24) { (void)c; member(&member_left,  size_left,  1); }
PORT(8c161a20, 24) { (void)c; member(&member_right, size_right, -1); }
PORT(8c161a60, 24) { (void)c; member(&member_right, size_right,  1); }
PORT(8c161aa0, 72) { (void)c; both_members(-1); }
PORT(8c161b20, 72) { (void)c; both_members(1); }

/* ---- changing a line ---------------------------------------------------------------------------- */

/* A menu of settings uses one 36-byte record per line. A process owns the text objects,
 * referenced by word offsets inside it. Always read the label from the table, since the
 * enhanced menus replace a couple of those pointers just for the duration of a refresh. */
struct setting {
    int8_t up, down;
    uint8_t unused[2];
    uint32_t left, right, select;
    int8_t slot;
    uint8_t pad[3];
    uint32_t label;
    float x, y, z;
};
_Static_assert(sizeof(struct setting) == 36, "setting layout");

static const struct setting *current(uint32_t base) {
    return port_view(base + 36 * SELF->local[0]);
}
static ref setting_text(const struct setting *item) {
    return AR7 + (uint32_t)item->slot;
}
PORT(8c15a3e0, 24) {
    spend(ROUTINE);
    AR0 = *VIEW(ref, setting_text(current(c->r[4])));
    const struct object *label = VIEW(struct object, AR0);
    struct object *cursor = OBJECT(REGISTER(0x8C33633Cu));
    cursor->position.y = label->position.y - 5.0f;
    cursor->position.z = label->position.z;
}

#define keys REGISTER(0x8C2F3088u)
static void click(kr_ctx *c, uint32_t sound) {
    R2 = sound;
    play_numbered(c);
}
PORT(8c159f00, 50000) {
    spend(ROUTINE);
    click(c, 810);
    c->r[0] = FLAGS |= CARRY;
}

PORT(8c15a460, 500000) {
    spend(ROUTINE);
    uint32_t base = c->r[4];
    for (unsigned down = 0; down < 2; ++down) {
        if (!(keys & (0x101u << down))) continue;
        const struct setting *item = current(base);
        R0 = (uint32_t)(down ? item->down : item->up);
        if (R0 != UINT32_MAX) {
            SELF->local[0] = R0;
            click(c, 800);
        }
        R5 = 0x1C20;
    }
    for (unsigned right = 0; right < 2; ++right) {
        if (!(keys & (0x404u << right))) continue;
        const struct setting *item = current(base);
        AR0 = right ? item->right : item->left;
        if (AR0) {
            FLAGS &= ~CARRY;
            /* The enhancement for Blood needs to know which way the player pressed. */
            port_call_at(c, AR0, right ? 0x8C15A58Eu : 0x8C15A52Eu);
            if (LEAVE) return;
            if (!(FLAGS & CARRY)) click(c, 805);
        }
        R5 = 0x1C20;
    }
}

/* ---- building the labels ----------------------------------------------------------------------- */

#define LABEL_BUFFER 0x8C3377D0u
static void label_choice(kr_ctx *c, uint32_t heading, uint32_t names, uint32_t value) {
    c->r[4] = LABEL_BUFFER;
    c->r[5] = heading;
    c->r[6] = *(const uint32_t *)port_view(names + 4 * value);
    port_call(c, 0x8C061E00u);
}
static void label_number(kr_ctx *c, uint32_t format, uint32_t value) {
    c->r[4] = LABEL_BUFFER;
    c->r[5] = format;
    c->r[6] = value;
    port_call(c, 0x8C061E60u);
}

static void option_label(kr_ctx *c, unsigned row) {
    switch (row) {
    case 2: label_choice(c, 0x8C17BF4Cu, 0x8C336988u, difficulty); break;
    case 3: label_number(c, 0x8C17C0ECu, rounds_to_win); break;
    case 4: label_number(c, 0x8C17C100u, continues); break;
    case 5: label_choice(c, 0x8C17C110u, 0x8C336980u, versus_enabled); break;
    case 6: label_choice(c, 0x8C17C11Cu, 0x8C336980u, (uint32_t)(int8_t)jump_pack); break;
    case 7: label_choice(c, 0x8C17C128u, 0x8C336980u, (uint32_t)blood_is_on); break;
    case 8: label_number(c, 0x8C17C130u, 10 * effects_volume); break;
    case 9: label_number(c, 0x8C17C144u, 10 * music_volume); break;
    }
}
static void cheat_label(kr_ctx *c, unsigned row) {
    switch (row) {
    case 1: label_choice(c, 0x8C17C160u, 0x8C336230u, easy_endings); break;
    case 2: label_choice(c, 0x8C17C170u, 0x8C336230u, easy_first); break;
    case 3: label_choice(c, 0x8C17C180u, 0x8C336230u, easy_second); break;
    case 4: label_choice(c, 0x8C17C190u, 0x8C336230u, easy_pit); break;
    case 5: label_choice(c, 0x8C17C1A4u, 0x8C336230u, danger_enabled); break;
    case 6: {
        /* Unlike the other menus this line uses the game's printf-style call. */
        uint32_t stack = c->r[15];
        c->r[15] = stack - 8;
        GLOBAL(uint32_t, stack - 8) = 0x8C17C1ACu;
        GLOBAL(uint32_t, stack - 4) = cheat_kode;
        c->r[4] = LABEL_BUFFER;
        port_call(c, 0x8C17580Cu);
        c->r[15] = stack;
        break;
    }
    }
}
static void team_label(kr_ctx *c, unsigned row) {
    if (row == 3) label_choice(c, 0x8C17C554u, 0x8C337120u, REGISTER(0x8C337220u));
    if (row == 4) label_choice(c, 0x8C17C564u, 0x8C337120u, REGISTER(0x8C337224u));
}
static void practice_label(kr_ctx *c, unsigned row) {
    switch (row) {
    case 1: label_choice(c, 0x8C17BF34u, 0x8C3364F8u, trainee); break;
    case 2: label_choice(c, 0x8C17BF40u, 0x8C3364F8u, partner); break;
    case 3: label_choice(c, 0x8C17BF4Cu, 0x8C33655Cu, training_level); break;
    case 4: label_choice(c, 0x8C17BF58u, 0x8C336578u, opponent_mode); break;
    case 5: label_choice(c, 0x8C17BF64u, 0x8C3364BCu, zone); break;
    case 6: label_choice(c, 0x8C17BF74u, 0x8C336230u, (uint32_t)(int8_t)show_info); break;
    }
}

typedef void (*label_builder)(kr_ctx *, unsigned);
static void show_settings(kr_ctx *c, uint32_t base, unsigned count, unsigned cycles, label_builder label) {
    spend(ROUTINE);
    for (unsigned i = 0; i < count; ++i) {
        if (i) spend(cycles);
        struct setting *item = &GLOBAL(struct setting, base + 36 * i);
        AR0 = *VIEW(ref, setting_text(item));
        object_free(AR0);
        if (!label) continue;
        label(c, i);
        AR0 = c->r[4] = item->label;
        R0 = c->fr[4] = kr_f_bits(item->y);
        port_call(c, 0x8C158440u);
        OBJECT(AR0)->position.z = item->z;
        item->x = OBJECT(AR0)->position.x;
        R1 = (uint32_t)item->slot;
        *EDIT(ref, AR7 + R1) = AR0;
    }
}
PORT(8c15cca0, 1600000) { show_settings(c, 0x8C3369B0u, 13, 231, option_label); }
PORT(8c15d720, 1000000) { show_settings(c, 0x8C336BA4u, 8, 167, cheat_label); }
PORT(8c1610e0, 800000)  { show_settings(c, 0x8C337278u, 6, 97, team_label); }
PORT(8c15a1e0, 1100000) { show_settings(c, 0x8C336584u, 9, 164, practice_label); }
PORT(8c15a160, 180000)  { show_settings(c, 0x8C336584u, 9, 15, NULL); }

/* ---- settings pages ------------------------------------------------------------------------------ */

enum {
    MAIN_PAGE = 0x8C159480u, OPTIONS_PAGE = 0x8C15D060u, CHEAT_PAGE = 0x8C15D920u, PRACTICE_PAGE = 0x8C15A600u,
    OPTIONS = 0x8C3369B0u, CHEATS = 0x8C336BA4u, PRACTICE = 0x8C336584u,
    BROAD_BAR = 0x8C57186Cu, SMALL_BAR = 0x8C5718CCu, BROAD_FRAME = 0x8C337D98u, SMALL_FRAME = 0x8C337DECu
};
#define page_number    REGISTER(0x8C2F3068u)
#define row_index      SELF->local[0]
#define accepted_by    GLOBAL(uint8_t, 0x8C3378CFu)
#define saved_player   REGISTER(0x8C3378F8u)

static void configure_player(kr_ctx *c, unsigned player) {
    spend(ROUTINE);
    click(c, 810);
    SELF->local[20] = player;
    game_phase = 2;
    page_number = 15;
    port_go_on(c, 0x8C15E360u);
}
PORT(8c15ca40, 4000000) { configure_player(c, 1); }
PORT(8c15caa0, 4000000) { configure_player(c, 2); }

PORT(8c15cf00, 40000) {
    spend(ROUTINE);
    OBJECT(AR0)->position = (struct vector){0};
    OBJECT(AR0)->kind = R0 = 9;
    port_call_at(c, 0x8C067780u, 0x8C15CF3Eu);
    if (LEAVE) return;
    AR6 = AR0;
    AR0 = c->r[4] = effect_light;
    OBJECT(AR0)->light = R0 = kr_f_bits(0.9f);
    c->r[5] = 0x8C336344u;
    port_call(c, 0x8C158580u);
    AR0 = c->r[4] = the_camera;
    c->r[5] = 0x8C336350u;
    port_call(c, 0x8C158580u);
}
static void backdrop(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = REF(0x8C5772CCu);
    model_read(c);
    if (LEAVE) return;
    AR1 = REF(0x8C577364u);
    port_call_at(c, 0x8C0689E0u, 0x8C15CFF4u);
    if (LEAVE) return;
    show_flat(list_7180, AR0, 0xC2);
    if (LEAVE) return;
    AR4 = AR0;
    AR5 = 0;
}
PORT(8c15cfc0, 4000000) { backdrop(c); }

static void setting_bars(kr_ctx *c, uint32_t base, unsigned count) {
    int options = base == OPTIONS;
    for (unsigned i = 0; i < count; i++) {
        if (i) spend(options ? 42 : 26);
        const struct setting *item = port_view(base + 36 * i);
        c->r[4] = options && i == 12 ? BROAD_BAR : SMALL_BAR;
        if (options) TESTED = c->r[4];
        c->fr[4] = 0;
        c->fr[5] = kr_f_bits(item->y - 5.0f);
        c->fr[6] = kr_f_bits(item->z);
        port_call(c, 0x8C1583A0u);
        *EDIT(ref, setting_text(item)) = 0;
    }
    c->r[4] = options ? BROAD_FRAME : SMALL_FRAME;
    port_call(c, 0x8C158280u);
}
static int navigate_settings(kr_ctx *c, uint32_t base) {
    c->r[4] = base;
    port_call(c, 0x8C15A3E0u);
    c->r[4] = base;
    port_call(c, 0x8C15A460u);
    port_call(c, 0x8C1580E0u);
    return c->r[0] != 0;
}
static int back_pressed(kr_ctx *c) {
    port_call(c, 0x8C158040u);
    return c->r[0] != 0;
}
static void return_to_menu(kr_ctx *c, int faded) {
    if (faded) REGISTER(0x8C336488u) = 1;
    REGISTER(0x8C336340u) = 1;
    port_go_on(c, MAIN_PAGE);
}
static void leave_settings(kr_ctx *c, uint32_t page, unsigned step) {
    R1 = 32;
    process_call(c, screen_gets_dark, page, step);
}

PORT(8c15d060, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        port_call(c, 0x8C0649A0u);
        if (LEAVE) return;
        game_phase = 2;
        page_number = 1;
        backdrop(c);
        click(c, 81);
        setting_bars(c, OPTIONS, 13);
        row_index = 12;
        REGISTER(0x8C3378FCu) = 0;
        break;
    case 1:
        port_call_at(c, 0x8C15CCA0u, 0x8C15D166u);
        AR1 = REF(row_index == 12 ? BROAD_FRAME : SMALL_FRAME);
        AR0 = OBJECT(REGISTER(0x8C33633Cu))->parts;
        PART(AR0)->mesh = AR1;
        if (navigate_settings(c, OPTIONS)) {
            AR0 = current(OPTIONS)->select;
            if (AR0) {
                port_call_at(c, AR0, 0x8C15D1E8u);
                if (LEAVE) return;
            }
            if (FLAGS & CARRY) {
                port_call_at(c, 0x8C15CCA0u, 0x8C15D224u);
                leave_settings(c, OPTIONS_PAGE, 2);
                return;
            }
        }
        if (back_pressed(c)) {
            click(c, 815);
            return_to_menu(c, 0);
            return;
        }
        spend(93);
        break;
    default:
        return_to_menu(c, 1);
        return;
    }
    process_sleep(1, OPTIONS_PAGE, 1);
}

PORT(8c15d920, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        GLOBAL(uint8_t, 0x8C33620Fu) = 1;
        GLOBAL(uint8_t, 0x8C336211u) = GLOBAL(uint8_t, 0x8C336212u) = GLOBAL(uint8_t, 0x8C336213u) = 1;
        port_call(c, 0x8C0649A0u);
        if (LEAVE) return;
        backdrop(c);
        setting_bars(c, CHEATS, 8);
        row_index = 5;
        break;
    case 1: {
        port_call(c, 0x8C15D720u);
        int close = 0;
        if (navigate_settings(c, CHEATS)) {
            AR0 = current(CHEATS)->select;
            if (AR0) {
                port_call_at(c, AR0, 0x8C15DA4Au);
                if (LEAVE) return;
            }
            close = FLAGS & CARRY;
        }
        if (close || back_pressed(c)) {
            click(c, 815);
            port_call(c, 0x8C15D720u);
            leave_settings(c, CHEAT_PAGE, 2);
            return;
        }
        spend(65);
        break;
    }
    default:
        return_to_menu(c, 1);
        return;
    }
    process_sleep(1, CHEAT_PAGE, 1);
}

/* Practice uses the shared load path, but keeps both portraits from the Practice menu
 * instead of showing character select. The arena hook recognizes this particular call. */
static void begin_practice(kr_ctx *c) {
    port_call(c, 0x8C15A160u);
    port_call(c, 0x8C0649A0u);
    if (LEAVE) return;
    accepted_by = (uint8_t)saved_player;
    character_1 = trainee;
    character_2 = partner;
    the_arena = (int32_t)zone;
    REGISTER(0x8C324734u) = REGISTER(0x8C3249D4u) = training_level;
    if (opponent_mode != 1) {
        if (!second_human) {
            AR0 = REF(0x8C3361A0u);
            AR1 = REF(0x8C316254u);
            port_call(c, 0x8C158900u);
        }
        if (!first_human) {
            AR0 = REF(0x8C33619Cu);
            AR1 = REF(0x8C316250u);
            port_call(c, 0x8C158900u);
        }
    }
    R0 = (uint32_t)the_arena;
    port_call_at(c, 0x8C099320u, 0x8C15A9DEu);
    if (LEAVE) return;
    kodes_reset();
    if (LEAVE) return;
    AR4 = 0xCD86C;
    GLOBAL(uint8_t, 0x8C33620Cu) = 1;
    R0 = character_1;
    R1 = 0;
    port_call_at(c, 0x8C1328E0u, 0x8C15AA12u);
    if (LEAVE) return;
    R0 = character_2;
    R1 = 1;
    port_call_at(c, 0x8C1328E0u, 0x8C15AA24u);
    if (LEAVE) return;
    GLOBAL(uint8_t, 0x8C33620Cu) = 0;
    game_phase = 4;
    practising = 1;
    port_go_on(c, 0x8C088F80u);
}
PORT(8c15a600, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        practising = 0;
        game_phase = 2;
        page_number = 1;
        saved_player = (uint32_t)(int8_t)accepted_by;
        backdrop(c);
        click(c, 81);
        R5 = 0x1C20;
        setting_bars(c, PRACTICE, 9);
        row_index = 7;
        break;
    case 1: {
        port_call(c, 0x8C15B900u);
        port_call_at(c, 0x8C15A1E0u, 0x8C15A70Cu);
        int accepted = navigate_settings(c, PRACTICE);
        unsigned step = 0;
        if (accepted && row_index == 7) step = 4;
        else if (accepted && row_index == 8) step = 2;
        else if (back_pressed(c)) step = 3;
        if (step) {
            click(c, step == 4 ? 810 : 815);
            port_call_at(c, 0x8C15A1E0u, step == 4 ? 0x8C15A8D0u : step == 2 ? 0x8C15A752u : 0x8C15A7BCu);
            leave_settings(c, PRACTICE_PAGE, step);
            return;
        }
        spend(106);
        break;
    }
    case 2: case 3:
        return_to_menu(c, 1);
        return;
    default:
        begin_practice(c);
        return;
    }
    process_sleep(1, PRACTICE_PAGE, 1);
}

/* ---- configure controller ---------------------------------------------------------------------- */

/* The controller settings and the live button translator store the same two words,
 * in opposite orders. Look up a physical button by its *default* binding. This leaves
 * other buttons alone even when the user has assigned them the same move. */
struct binding { uint32_t group, mask; };
struct button_entry { struct binding chosen, initial; };
struct live_button {
    uint32_t button, pad;
    uint32_t mask, group;
    uint32_t initial_mask, initial_group;
};
struct move_option { uint32_t name; int16_t group[2]; uint32_t mask[2]; };
_Static_assert(sizeof(struct button_entry) == 16, "controller setting");
_Static_assert(sizeof(struct live_button) == 24, "input translator");
_Static_assert(sizeof(struct move_option) == 16, "available move");

enum { BUTTONS = 0x8C336EDCu, CONFIGURE = 0x8C15E360u };
static unsigned pad_index(void) { return SELF->local[20] == 1 ? 0 : 1; }
static struct button_entry *binding(unsigned pad, unsigned n) {
    return &GLOBAL(struct button_entry, (pad ? 0x8C336DACu : 0x8C336CDCu) + 16 * n);
}
static struct live_button *live_button(unsigned n) {
    return &GLOBAL(struct live_button, 0x8C33A4A0u + 24 * n);
}
static const struct move_option *move_option(unsigned n) { return port_view(0x8C336E7Cu + 16 * n); }
static void bind_button(struct binding original, struct binding choice) {
    spend(ROUTINE);
    for (unsigned n = 0; ; ++n) {
        struct live_button *b = live_button(n);
        if (b->button == UINT32_MAX) return;
        if (n) spend(25);
        if (b->initial_mask != original.mask || b->initial_group != original.group) continue;
        b->mask = choice.mask;
        b->group = choice.group;
        return;
    }
}
PORT(8c15dba0, 1000) {
    bind_button((struct binding){c->r[5], c->r[4]}, (struct binding){c->r[7], c->r[6]});
}

PORT(8c15dc00, 100000) {
    spend(ROUTINE);
    unsigned pad = pad_index();
    for (unsigned n = 0; ; ++n) {
        struct live_button *b = live_button(n);
        if (b->button == UINT32_MAX) break;
        if (n) spend(pad ? 45 : 26);
        if (b->pad != pad) continue;
        if (b->initial_group == 3 && b->initial_mask == (pad ? 0x4000u : 0x8000u)) {
            b->group = 1;
            b->mask = pad ? 0x2000 : 0x20;
        } else {
            b->group = b->initial_group;
            b->mask = b->initial_mask;
        }
    }
    for (unsigned i = 0; i < 13; ++i) {
        if (i) spend(11);
        struct button_entry *b = binding(pad, i);
        b->chosen = b->initial;
    }
    click(c, 810);
}

static unsigned binding_index(unsigned pad, struct binding value, unsigned cycles) {
    for (unsigned i = 0; i < 6; ++i) {
        if (i) spend(cycles);
        const struct move_option *m = move_option(i);
        if ((uint32_t)m->group[pad] == value.group && m->mask[pad] == value.mask) return i;
    }
    return 6;
}
static void next_binding(int left) {
    spend(ROUTINE);
    unsigned n = REGISTER(0x8C336CC4u + 4 * row_index);
    if (n == UINT32_MAX) return;
    unsigned pad = pad_index();
    struct button_entry *b = binding(pad, n);
    unsigned current_index = binding_index(pad, b->chosen, 148);
    if (current_index == 6) return;
    const struct move_option *m = move_option((current_index + (left ? 5 : 1)) % 6);
    b->chosen = (struct binding){ (uint32_t)m->group[pad], m->mask[pad] };
    bind_button(b->initial, b->chosen);
}
PORT(8c15dd80, 1800) { next_binding((int16_t)c->r[4] != 0); }
PORT(8c15df40, 1824) { (void)c; spend(ROUTINE); next_binding(1); }
PORT(8c15df60, 1824) { (void)c; spend(ROUTINE); next_binding(0); }

static uint32_t binding_name(unsigned n) {
    spend(ROUTINE);
    unsigned pad = pad_index();
    unsigned index = binding_index(pad, binding(pad, n)->chosen, 34);
    if (index == 6) return 0x8C17C20Cu;
    if (pad) spend(71);
    return move_option(index)->name;
}
PORT(8c15df80, 265) { c->r[0] = binding_name(c->r[4]); }

static struct setting *button_row(unsigned i) {
    return &GLOBAL(struct setting, BUTTONS + 36 * i);
}
static void button_icons(kr_ctx *c) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 6; ++i) {
        if (i) spend(42);
        const struct setting *item = button_row(i);
        AR1 = HALVED(item->select);               /* the first six rows have a model here */
        port_call_at(c, 0x8C0689E0u, 0x8C15E0D0u);
        if (LEAVE) return;
        if (FLAGS & ZERO) continue;
        show_flat(list_717c, AR0, 0xA2);
        if (LEAVE) return;
        OBJECT(AR0)->position = (struct vector){-160.0f, item->y, 1.0f};
    }
}
PORT(8c15e0a0, 600000) { button_icons(c); }

static void button_labels(kr_ctx *c) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 8; ++i) {
        if (i) spend(192);
        struct setting *item = button_row(i);
        AR0 = *VIEW(ref, setting_text(item));
        object_free(AR0);
        R0 = kr_f_bits(item->y);
        AR0 = item->label;
        if (i < 6) {
            c->r[6] = binding_name(REGISTER(0x8C336CC4u + 4 * i));
            c->r[4] = LABEL_BUFFER;
            c->r[5] = 0x8C17C214u;
            port_call(c, 0x8C061E00u);
        }
        c->r[4] = AR0;
        if (item->slot == 13) {
            c->fr[4] = R0;
            port_call(c, 0x8C158440u);
        } else {
            c->fr[4] = kr_f_bits(-140.0f);
            c->fr[5] = R0;
            port_call(c, 0x8C1584E0u);
        }
        OBJECT(AR0)->position.z = item->z;
        item->x = OBJECT(AR0)->position.x;
        R1 = (uint32_t)item->slot;
        *EDIT(ref, AR7 + R1) = AR0;
    }
}
PORT(8c15e160, 900000) { button_labels(c); }

static void button_bar(kr_ctx *c, uint32_t model, float x, float y, float z) {
    c->r[4] = model;
    c->fr[4] = kr_f_bits(x);
    c->fr[5] = kr_f_bits(y);
    c->fr[6] = kr_f_bits(z);
    port_call(c, 0x8C1583A0u);
}

PORT(8c15e360, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        port_call(c, 0x8C0649A0u);
        if (LEAVE) return;
        backdrop(c);
        button_bar(c, SMALL_BAR, 0, -115, 1);
        c->r[4] = pad_index() ? 0x8C17C218u : 0x8C17C0A0u;
        c->fr[4] = kr_f_bits(-110.0f);
        port_call(c, 0x8C158440u);
        for (unsigned i = 0; i < 8; ++i) {
            if (i) spend(36);
            const struct setting *item = button_row(i);
            button_bar(c, i < 6 ? 0x8C57188Cu : SMALL_BAR, i < 6 ? -80.0f : 0.0f,
                       item->y - 5.0f, item->z);
            *EDIT(ref, setting_text(item)) = 0;
        }
        c->r[4] = 0x8C337DB4u;
        port_call(c, 0x8C158280u);
        button_icons(c);
        row_index = 7;
    } else {
        button_labels(c);
        int editable = row_index < 6;
        AR1 = editable ? REF(0x8C337DB4u) : REF(SMALL_FRAME);
        AR0 = REGISTER(0x8C33633Cu);
        OBJECT(AR0)->position.x = GLOBAL(float, 0x8C2F30D8u) = editable ? -80.0f : 0.0f;
        AR0 = OBJECT(AR0)->parts;
        PART(AR0)->mesh = AR1;
        int close = 0;
        if (navigate_settings(c, BUTTONS) && (int32_t)row_index > 5) {
            AR0 = current(BUTTONS)->select;
            if (AR0) {
                port_call_at(c, AR0, 0x8C15E52Au);
                if (LEAVE) return;
            }
            close = FLAGS & CARRY;
        }
        if (close || back_pressed(c)) {
            port_go_on(c, OPTIONS_PAGE);
            return;
        }
        spend(117);
    }
    process_sleep(1, CONFIGURE, 1);
}
