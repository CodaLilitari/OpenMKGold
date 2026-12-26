/* Tournament setup, the entrants and the knockout bracket.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { SETUP = 0x8C15EA80u, ENTRANTS = 0x8C15F160u, BRACKET = 0x8C15FE80u, SETTINGS = 0x8C337020u };
#define field_size      REGISTER(0x8C337938u)
#define show_cpu        REGISTER(0x8C33701Cu)
#define match_index     REGISTER(0x8C33711Cu)
#define in_tournament   REGISTER(0x8C3377C0u)
#define tournament_key  REGISTER(0x8C2F3088u)
#define chosen          SELF->local[0]
#define help_text(i)    REGISTER(0x8C337AA4u + 4u * (i))
#define border          REGISTER(0x8C337AD4u)

/* The first entries are the players, the rest are winners of earlier rounds.
 * Each has a face on the board and up to three lines of text beside it. */
struct entrant {
    int8_t face, number, in_play, human, skill;
    uint8_t reserved[3];
    ref picture, name, controller, difficulty;
};
_Static_assert(sizeof(struct entrant) == 24, "tournament entry size");
enum { ENTRY_LIST = 0x8C33793Cu };
static struct entrant *entrant(uint32_t n) {
    return &GLOBAL(struct entrant, ENTRY_LIST + 24 * n);
}
static uint32_t face_image(int face) { return REGISTER(0x8C337148u + 4u * face); }
static uint32_t player_name(int n) { return REGISTER(0x8C337128u + 4u * n); }
static uint32_t player_type(int human) { return REGISTER(0x8C337120u + 4u * human); }
static uint32_t skill_label(int skill) { return REGISTER(0x8C33655Cu + 4u * skill); }
static int pressed(kr_ctx *c, uint32_t test) {
    port_call(c, test);
    return c->r[0] != 0;
}
static void play(kr_ctx *c, uint32_t number) {
    R2 = number;
    play_numbered(c);
}
static void centre(kr_ctx *c, uint32_t text, float y) {
    c->r[4] = text;
    c->fr[4] = kr_f_bits(y);
    port_call(c, 0x8C158440u);
}
static void drop(ref object) {
    AR0 = object;
    object_free(object);
}
static int image(kr_ctx *c, uint32_t back) {
    port_call_at(c, 0x8C0689E0u, back);
    if (LEAVE) return 0;
    show_flat(list_7178, AR0, 0xA2);
    return !LEAVE;
}

/* ---- tournament setup -------------------------------------------------------------------------- */
PORT(8c15e860, 24) {
    (void)c;
    spend(ROUTINE);
    int32_t smaller = (int32_t)field_size / 2;
    field_size = smaller < 4 ? 8u : (uint32_t)smaller;
}
PORT(8c15e8a0, 24) {
    (void)c;
    spend(ROUTINE);
    field_size *= 2;
    if ((int32_t)field_size > 8) field_size = 4;
}
PORT(8c15e8c0, 24) { (void)c; spend(ROUTINE); show_cpu = !show_cpu; }

static ref label_slot(unsigned i) {
    return AR7 + (uint32_t)GLOBAL(int8_t, SETTINGS + 36 * i + 16);
}
static void settings_text(kr_ctx *c) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 7; i++) {
        if (i) spend(128);
        uint32_t line = SETTINGS + 36 * i;
        drop(*VIEW(ref, label_slot(i)));
        AR0 = REGISTER(line + 20);
        F0 = GLOBAL(float, line + 28);
        if (i == 2) AR0 = show_cpu ? 0x8C17C364u : 0x8C17C378u;
        /* Park the unused hint off the bottom, both when on the CPU option. */
        if ((i == 5 && (chosen == 1 || chosen == 2)) || (i == 6 && chosen != 1)) F0 = 1000.0f;
        centre(c, AR0, F0);
        struct vector *p = &OBJECT(AR0)->position;
        p->z = GLOBAL(float, line + 32);
        GLOBAL(float, line + 24) = p->x;
        R1 = (uint32_t)GLOBAL(int8_t, line + 16);
        *EDIT(ref, AR7 + R1) = AR0;
    }
}
PORT(8c15e8e0, 710000) { settings_text(c); }

static void setup_open(kr_ctx *c) {
    REGISTER(0x8C32E424u) = 1;
    port_call(c, 0x8C0649A0u);
    if (LEAVE) return;
    for (unsigned i = 0; i < 7; i++) {
        if (i) spend(31);
        if (i < 4) {
            c->r[4] = 0x8C5718ACu;
            c->fr[4] = 0;
            c->fr[5] = kr_f_bits(GLOBAL(float, SETTINGS + i * 36 + 28) - 5.0f);
            c->fr[6] = REGISTER(SETTINGS + i * 36 + 32);
            port_call(c, 0x8C1583A0u);
        }
        *EDIT(ref, label_slot(i)) = 0;
    }
    c->r[4] = 0x8C337DD0u;
    port_call(c, 0x8C158280u);
    chosen = 1;
    field_size = 4;
    AR0 = 0x15E2B0;
    model_read(c);
    if (LEAVE) return;
    port_call(c, 0x8C15CFC0u);
    AR5 = 0;
    play(c, 9);
    process_sleep(1, SETUP, 1);
}
static void setup_read(kr_ctx *c) {
    if (AR5) drop(AR5);
    if (field_size == 4) AR1 = REF(0x8C57A91Cu);
    if (field_size == 8) AR1 = REF(0x8C57A8FCu);
    port_call_at(c, 0x8C0689E0u, 0x8C15EBF6u);
    if (LEAVE) { spend(62); return; }
    AR5 = AR0;
    show_flat(list_7178, AR0, 0xA2);
    if (LEAVE) { spend(72); return; }
    if (!(FLAGS & ZERO)) {
        OBJECT(AR0)->position.x = 0.0f;
        OBJECT(AR0)->position.y = -10.0f;
    }
    settings_text(c);
    c->r[4] = SETTINGS;
    port_call(c, 0x8C15A3E0u);
    c->r[4] = SETTINGS;
    port_call(c, 0x8C15A460u);
    int done = 0;
    if (pressed(c, 0x8C1580E0u)) {
        AR0 = REGISTER(SETTINGS + 36 * chosen + 12);
        if (AR0) {
            play(c, 805);
            port_call_at(c, AR0, 0x8C15EC90u);
            if (LEAVE) return;
        }
        done = FLAGS & CARRY;
    }
    if (done || pressed(c, 0x8C158040u)) {
        play(c, 815);
        settings_text(c);
        R1 = 32;
        process_call(c, screen_gets_dark, SETUP, 2);
    } else {
        spend(159);
        process_sleep(1, SETUP, 1);
    }
}
PORT(8c15ea80, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: setup_open(c); break;
    case 1: setup_read(c); break;
    default:
        REGISTER(0x8C336488u) = REGISTER(0x8C336340u) = 1;
        port_go_on(c, 0x8C159480u);
    }
}

/* ---- choosing entrants ------------------------------------------------------------------------- */
static void help_lines(kr_ctx *c) {
    spend(ROUTINE + 10 * 5);
    for (unsigned i = 0; i < 11; ++i) help_text(i) = 0;
    int shortened = REGISTER(0x8C336200u) || REGISTER(0x8C336204u);
    for (unsigned i = 0; i < (shortened ? 9u : 11u); ++i) {
        if (i) spend(shortened ? 20 : 22);
        unsigned line = shortened && i >= 5 ? i + 2 : i;
        /* The two extra lines explain switching a slot between CPU and human. */
        uint32_t text;
        switch (line) {
        case 0: text = 0x8C17C214u; break;
        case 1: text = 0x8C17C3F0u; break;
        case 2: text = 0x8C17C400u; break;
        case 3: text = 0x8C17C414u; break;
        case 4: text = 0x8C17C424u; break;
        case 5: text = 0x8C17C438u; break;
        case 6: text = 0x8C17C450u; break;
        case 7: text = 0x8C17C460u; break;
        case 8: text = 0x8C17C470u; break;
        case 9: text = 0x8C17C484u; break;
        default: text = 0x8C17C498u; break;
        }
        centre(c, text, i ? (float)i * 25.0f - 103.0f : -100.0f);
        OBJECT(AR0)->position.x = 25.0f;
        OBJECT(AR0)->position.z = 1.5f;
        help_text(i) = AR0;
    }
}
PORT(8c15ee00, 900000) { help_lines(c); }

static void copy_entry(uint32_t to, uint32_t from, int32_t size) {
    spend(ROUTINE);
    for (int32_t i = 0; i < size; i++) {
        if (i) spend(6);
        GLOBAL(uint8_t, to + i) = *(const uint8_t *)port_view(from + i);
    }
}
PORT(8c15f060, 2000) { copy_entry(c->r[4], c->r[5], (int32_t)c->r[6]); }

static void seed_players(void) {
    spend(ROUTINE);
    for (int32_t i = 0; i < (int32_t)field_size; i++) {
        if (i) spend(5);
        entrant(i)->in_play = 1;
    }
}
PORT(8c15f0a0, 59) { (void)c; seed_players(); }

static void bracket_clear(void) {
    spend(ROUTINE);
    for (unsigned i = 0; i < 15; ++i) {
        if (i) spend(22);
        struct entrant *p = entrant(i);
        drop(p->picture);    p->picture = 0;
        drop(p->name);       p->name = 0;
        drop(p->controller); p->controller = 0;
        drop(p->difficulty); p->difficulty = 0;
    }
}
PORT(8c15f0e0, 1100000) { (void)c; bracket_clear(); }

#define depth          SELF->number[1]
#define scroll         SELF->number[2]
#define scroll_target  SELF->number[3]
#define row_y          GLOBAL(float, 0x8C2F30D8u)

static void entrants_open(kr_ctx *c) {
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 13;
    in_tournament = 1;
    menu_lines_free();
    help_lines(c);
    for (unsigned i = 0; i < 7; i++) {
        if (i) spend(18);
        drop(*VIEW(ref, label_slot(i)));
    }
    drop(AR5);
    c->r[4] = ENTRY_LIST;
    c->r[5] = 0;
    c->r[6] = 15 * sizeof(struct entrant);
    port_call(c, 0x8C175670u);
    depth = 10.0f;
    scroll = scroll_target = 0.0f;

    for (int32_t i = 0; i < (int32_t)field_size; i++) {
        if (i) spend(60);
        struct entrant *p = entrant(i);
        p->in_play = 0;
        p->face = (int8_t)((uint16_t)random_word() % 20);
        p->number = (int8_t)i;
        p->skill = 0;
        p->human = i < 2 && !REGISTER(0x8C336200u + 4u * i);
    }
    AR1 = 0x15E97F;
    port_call_at(c, 0x8C0689E0u, 0x8C15F2C4u);
    if (LEAVE) return;
    show_flat(list_717c, AR0, 0xA2);
    if (LEAVE) return;
    border = AR0;
    object_unseen();
    chosen = 0;
    process_sleep(1, ENTRANTS, 1);
}

static ref row_label(kr_ctx *c, uint32_t text, float y) {
    AR0 = text;
    centre(c, text, y);
    OBJECT(AR0)->position.x -= 60.0f;
    return AR0;
}

/* Four rows can be seen at a time. Keep the player numbers, refresh the
 * controls and difficulty, and move the blinking frame over the chosen face. */
static int entrant_row(kr_ctx *c, int32_t i) {
    struct entrant *p = entrant(i);
    drop(p->picture);
    drop(p->controller);
    drop(p->difficulty);
    AR1 = REF(face_image(p->face));
    if (!image(c, 0x8C15F450u)) return 0;
    row_y = (float)i * 184.0f - 256.0f + scroll;
    if (!(FLAGS & ZERO)) OBJECT(AR0)->position = (struct vector){-440.0f, row_y, depth + 3.0f};
    p->picture = AR4 = AR0;
    row_y = row_y * (1.0f / 3.0f) - 16.0f;
    AR0 = border;
    if ((uint32_t)i == chosen) OBJECT(AR0)->position = OBJECT(AR4)->position;
    if (frames_passed & 8) object_unseen();
    else port_call(c, 0x8C06ABA0u);

    AR0 = p->name;
    if (!AR0) p->name = row_label(c, player_name(i), row_y);
    float z = depth * (1.0f / 3.0f) + 1.0f;
    OBJECT(AR0)->position.y = row_y;
    OBJECT(AR0)->position.z = z;
    p->controller = row_label(c, player_type(p->human), row_y + 20.0f);
    OBJECT(AR0)->position.z = z;
    p->difficulty = row_label(c, skill_label(p->skill), row_y + 40.0f);
    OBJECT(AR0)->position.z = z;
    if (p->human) object_unseen();
    return 1;
}

static void rows_move(kr_ctx *c) {
    if ((tournament_key & 0x101) && (int32_t)chosen > 0) {
        play(c, 800);
        chosen--;
        if ((float)(int32_t)chosen * 184.0f + scroll_target < 0.0f) scroll_target += 184.0f;
    }
    if ((tournament_key & 0x202) && (int32_t)chosen < (int32_t)(field_size - 1)) {
        play(c, 800);
        chosen++;
        if ((float)(int32_t)chosen * 184.0f + scroll_target < 736.0f) scroll_target += 184.0f;
        scroll_target -= 184.0f;
    }
}
static void entries_done(kr_ctx *c) {
    play(c, 810);
    drop(border);
    border = 0;
    for (unsigned i = 0; i < 11; i++) {
        if (i) spend(8);
        drop(help_text(i));
    }
    bracket_clear();
    match_index = 0;
    seed_players();
    port_go_on(c, BRACKET);
}

PORT(8c15f160, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        entrants_open(c);
        return;
    }
    if (depth >= 0.5f) depth -= 0.5f;
    scroll += (scroll_target - scroll) * 0.25f;
    for (int32_t i = 0; i < (int32_t)field_size; i++) {
        if (i) spend(353);
        if (!entrant_row(c, i)) return;
    }
    rows_move(c);
    struct entrant *p = entrant(chosen);
    if (pressed(c, 0x8C158000u)) {
        if (++p->skill > 4) p->skill = 0;
        play(c, 805);
    }
    if (tournament_key & 0x404) {
        if (--p->face < 0) p->face = 19;
        play(c, 805);
    }
    if (tournament_key & 0x808) {
        if (++p->face > 19) p->face = 0;
        play(c, 805);
    }
    if (pressed(c, 0x8C158120u)) {
        entries_done(c);
        return;
    }
    if (pressed(c, 0x8C1580E0u) && !REGISTER(0x8C336204u)) {
        p->human = !p->human;
        play(c, 805);
    }
    if (pressed(c, 0x8C158040u)) {
        play(c, 815);
        port_go_on(c, SETUP);
    } else {
        spend(836);
        process_sleep(1, ENTRANTS, 1);
    }
}

/* ---- a match on the bracket -------------------------------------------------------------------- */
static ref caption(kr_ctx *c, uint32_t text, float x, float y, float z) {
    AR0 = c->r[4] = text;
    c->fr[4] = kr_f_bits(x);
    c->fr[5] = kr_f_bits(y);
    port_call(c, 0x8C1584E0u);
    OBJECT(AR0)->position.z = z;
    return AR0;
}

static void bracket_place(kr_ctx *c, struct entrant *p, float x, float y, float z) {
    spend(ROUTINE);
    AR1 = REF(p->in_play == 1 ? face_image(p->face) : 0x8C57A7BCu);
    if (!image(c, 0x8C15FA2Au)) return;
    if (!(FLAGS & ZERO)) OBJECT(AR0)->position = (struct vector){x, y, 3.0f + z};
    p->picture = AR0;
    if (p->in_play != 1) return;
    float left = x * (1.0f / 3.0f) + 48.0f;
    float top = y * (1.0f / 3.0f);
    float layer = 1.0f + z * (1.0f / 3.0f);
    p->name = caption(c, player_name(p->number), left, top - 10.0f, layer);
    p->controller = caption(c, player_type(p->human), left, top + 10.0f, layer);
    p->difficulty = caption(c, skill_label(p->skill), left, 30.0f + top, layer);
    if (p->human) object_unseen();
}
PORT(8c15f9e0, 350000) {
    bracket_place(c, port_edit(c->r[4], sizeof(struct entrant)),
                  kr_bits_f(c->fr[4]), kr_bits_f(c->fr[5]), kr_bits_f(c->fr[6]));
}

static void set_match(kr_ctx *c, const struct entrant *a, const struct entrant *b) {
    spend(ROUTINE);
    REGISTER(0x8C3377C4u) = (uint32_t)a->skill;
    REGISTER(0x8C3377C8u) = (uint32_t)b->skill;
    REGISTER(0x8C3249D4u) = a->human || b->human ? 7 : 10;
    for (unsigned i = 0; i < 2; i++) {
        AR0 = REF(0x8C33619Cu) + i;
        AR1 = REF(0x8C316250u) + i;
        *EDIT(uint32_t, AR1) = 0;
        *EDIT(uint32_t, AR0) = 0;
        if ((i ? b : a)->human) port_call(c, 0x8C158900u);
    }
    port_call(c, 0x8C158880u);
    REGISTER(0x8C21F044u) = 0;
    character_1 = (uint32_t)GLOBAL(int8_t, 0x8C3371F8u + a->face);
    character_2 = (uint32_t)GLOBAL(int8_t, 0x8C3371F8u + b->face);
}
PORT(8c15fba0, 530000) { set_match(c, port_view(c->r[4]), port_view(c->r[5])); }

static void tournament_fight(kr_ctx *c) {
    spend(ROUTINE);
    R0 = the_arena;
    port_call_at(c, 0x8C099320u, 0x8C15FD1Cu);
    if (LEAVE) return;
    kodes_reset();
    if (LEAVE) return;
    AR4 = 0xCD86C;
    GLOBAL(uint8_t, 0x8C33620Cu) = 1;
    R0 = character_1;
    R1 = 0;
    port_call_at(c, 0x8C1328E0u, 0x8C15FD50u);
    if (LEAVE) return;
    R0 = character_2;
    R1 = 1;
    port_call_at(c, 0x8C1328E0u, 0x8C15FD62u);
    if (LEAVE) return;
    GLOBAL(uint8_t, 0x8C33620Cu) = 0;
    port_go_on(c, 0x8C088F80u);
}
PORT(8c15fd00, 4000000) { tournament_fight(c); }
PORT(8c15fdc0, 100000) {
    spend(ROUTINE);
    AR1 = 0x15C8EB;
    port_call_at(c, 0x8C0685E0u, 0x8C15FDE0u);
    if (LEAVE || (FLAGS & ZERO)) return;
    OBJECT(AR0)->position.x = F0 = -265.0f;
    OBJECT(AR0)->position.y = F0 = 115.0f;
    show_flat(list_717c, AR0, 0xA2);
    if (!LEAVE) OBJECT(AR0)->position.z = F0 = 1.3f;
}

/* The bracket keeps a fixed slot for each place. Tables in the player's
 * image pair those places and say where the winner goes. A negative next
 * slot ends the tournament, with the champion in this one. */
enum { CHAMPION = 0x8C160960u };
static uint32_t first_slot(uint32_t match) {
    return REGISTER((field_size == 4 ? 0x8C337198u : 0x8C3371ACu) + match * 4);
}
static int have_champion(void) { return (int32_t)first_slot(match_index + 1) < 0; }

static void bracket_open(kr_ctx *c) {
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 13;
    if (have_champion()) {
        port_go_on(c, CHAMPION);
        return;
    }
    AR0 = 0x15E2B0;
    model_read(c);
    if (LEAVE) return;
    AR0 = 0x162873;
    model_read(c);
    if (LEAVE) return;
    play(c, 9);
    int32_t count = (int32_t)field_size;
    for (int i = 0; i < count; ++i) {
        if (i) spend(25);
        bracket_place(c, entrant(i), -900.0f, (float)(i - count / 2) * 192.0f + 96.0f, 3.0f);
    }
    for (int i = 0; i < count / 2; ++i) {
        if (i) spend(35);
        TESTED = i - count / 4;
        bracket_place(c, entrant(8 + i), -350.0f, (float)(int32_t)TESTED * 355.2f + 177.6f, 3.0f);
    }
    for (int i = 0; i < count / 4; ++i) {
        float y = 0.0f;
        if (count != 4) {
            TESTED = i - count / 8;
            y = (float)(int32_t)TESTED * 499.19998f + 249.59999f;
        }
        bracket_place(c, entrant(12 + i), 200.0f, y, 3.0f);
        spend(43);
    }
    for (int i = 0; i < count / 8; ++i) {
        bracket_place(c, entrant(14 + i), 750.0f, 0.0f, 3.0f);
        spend(17);
    }
    play(c, 720);
    if (LEAVE) return;
    R5 = 0;
    process_sleep(1, BRACKET, 1);
}

/* Move the entire bracket towards the next pair. The portraits use units
 * three times as large as those of the text, and come forward 0.05 at a time. */
static int bracket_zoom(void) {
    AR0 = entrant(first_slot(match_index))->picture;
    struct vector focus = OBJECT(AR0)->position;
    F0 = focus.x;
    F1 = focus.y;
    F2 = focus.z;
    F3 = (-450.0f - F0) * 0.125f;
    F4 = (-100.0f - F1) * 0.125f;
    TESTED = 0;
    for (int i = 0; i < 15; i++) {
        if (i) spend(130);
        const struct entrant *p = entrant(i);
        AR0 = p->picture;
        if (!AR0) continue;
        struct vector *v = &OBJECT(AR0)->position;
        F0 = v->x + F3;
        F1 = v->y + F4;
        F2 = v->z;
        if (F2 > 3.1f) F2 -= 0.05f;
        else TESTED = 1;
        *v = (struct vector){F0, F1, F2};
        F0 = F0 * (1.0f / 3.0f) + 48.0f;
        F1 = F1 * (1.0f / 3.0f) - 4.0f;
        F2 = (F2 - 3.0f) * (1.0f / 3.0f);
        if (!p->in_play) continue;
        AR0 = p->name;
        OBJECT(AR0)->position = (struct vector){F0, F1 - 10.0f, F2 + 1.0f};
        AR0 = p->controller;
        OBJECT(AR0)->position = (struct vector){F0, F1 + 10.0f, F2 + 1.0f};
        AR0 = p->difficulty;
        OBJECT(AR0)->position = (struct vector){F0, F1 + 30.0f, F2 + 1.0f};
    }
    if (F3 < 0.0f) F3 = -F3;
    if (F4 < 0.0f) F4 = -F4;
    return F3 < 1.0f && F4 < 1.0f && TESTED;
}
static void bracket_shake(void) {
    row_y = R5 == 9 ? 0.0f : random_float(0.1f);
    for (int i = 0; i < 15; i++) {
        if (i) spend(43);
        struct entrant *p = entrant(i);
        AR0 = p->picture;
        if (!AR0) continue;
        OBJECT(AR0)->position.z = row_y + 3.0f;
        if (!p->in_play) continue;
        F0 = row_y * (1.0f / 3.0f);
        AR0 = p->name;
        OBJECT(AR0)->position.z = F0 + 1.0f;
        AR0 = p->controller;
        OBJECT(AR0)->position.z = F0 + 1.0f;
    }
    process_sleep(1, BRACKET, 3);
}

static void advance(kr_ctx *c) {
    spend(ROUTINE);
    scene_clear();
    port_call(c, 0x8C13A740u);
    port_call(c, 0x8C0649A0u);
    if (LEAVE) return;
    AR0 = 0x15E2B0;
    model_read(c);
    if (LEAVE) return;
    port_call(c, 0x8C15CFC0u);
    uint32_t source = first_slot(match_index) + (round_winner != 1);
    uint32_t to = REGISTER((field_size == 4 ? 0x8C3371D0u : 0x8C3371DCu) + match_index * 4);
    copy_entry(ENTRY_LIST + to * 24, ENTRY_LIST + source * 24, 24);
    match_index++;
    process_start(BRACKET, 0x1000);
    if (!LEAVE) process_end();
}
PORT(8c160700, 4000000) { advance(c); }

static void versus(kr_ctx *c) { port_call(c, 0x8C13A7E0u); }
static void play_or_skip(kr_ctx *c) {
    if (!show_cpu && !first_human && !second_human) {
        round_winner = (random_word() & 1) ? 1 : 2;
        advance(c);
    } else tournament_fight(c);
}

static void next_match(kr_ctx *c) {
    bracket_clear();
    port_call(c, 0x8C0649A0u);
    if (LEAVE) { spend(32); return; }
    if (have_champion()) {
        port_go_on(c, CHAMPION);
        return;
    }
    uint32_t slot = first_slot(match_index);
    set_match(c, entrant(slot), entrant(slot + 1));
    if (REGISTER(0x8C336780u) == 1) process_call(c, versus, BRACKET, 6);
    else play_or_skip(c);
}

PORT(8c15fe80, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0: bracket_open(c); break;
    case 1:
        if (!pressed(c, 0x8C158160u) && (int32_t)++R5 < 60) {
            spend(33);
            process_sleep(1, BRACKET, 1);
        } else process_sleep(1, BRACKET, 2);
        break;
    case 2:
        if (!bracket_zoom()) {
            spend(341);
            process_sleep(1, BRACKET, 2);
            break;
        }
        R5 = 0;
        play(c, 845);
        if (!LEAVE) bracket_shake();
        break;
    case 3:
        if ((int32_t)++R5 <= 9) {
            spend(104);
            bracket_shake();
            break;
        }
        AR4 = AR5 = 0;
        /* fall through */
    case 4: case 5: next_match(c); break;
    default: play_or_skip(c); break;
    }
}

/* ---- champion ---------------------------------------------------------------------------------- */
#define champion        REGISTER(0x8C31E3E0u)
#define trophy          REGISTER(0x8C31E3E4u)
static void hold_trophy(void) {
    spend(ROUTINE);
    AR1 = 0x162D69;
    parts_from_model();
    if (LEAVE || (FLAGS & ZERO)) return;
    trophy = AR0;
    stack_push(trophy);
    struct part *cup = PART(AR0);
    cup->angles = (struct vector){0.0f, 0.3926991f, 0.0f};
    cup->position.x = 0.0f;
    R0 = 9;
    AR0 = part_with(AR6, R0);
    if (LEAVE) return;
    AR1 = AR0;
    AR0 = stack_pop();
    part_attach();
}
PORT(8c160880, 110000) { (void)c; hold_trophy(); }

static int champion_panel(kr_ctx *c, ref model, float x, uint32_t back) {
    AR1 = model;
    port_call_at(c, 0x8C0689E0u, back);
    if (LEAVE) return 0;
    OBJECT(AR0)->position.x = F0 = x;
    OBJECT(AR0)->position.y = F0 = -128.0f;
    show_flat(list_7180, AR0, 0xC2);
    return !LEAVE;
}
static void champion_open(kr_ctx *c) {
    game_phase = 2;
    REGISTER(0x8C2F3068u) = 1;
    scene_clear();
    port_call(c, 0x8C0649A0u);
    if (LEAVE) return;
    AR0 = 0x162876;
    model_read(c);
    if (LEAVE) return;
    AR0 = 0x15DCB0;
    model_read(c);
    if (LEAVE) return;
    AR1 = 0x15DCB9;
    port_call_at(c, 0x8C0685E0u, 0x8C1609F0u);
    if (LEAVE) return;
    REGISTER(0x8C309A64u) = AR0;
    port_call(c, 0x8C15CF00u);
    OBJECT(REGISTER(0x8C309A64u))->position.y = -1.5f;
    if (!champion_panel(c, 0x15DCC9, -255.0f, 0x8C160A20u) ||
        !champion_panel(c, 0x15DCD1, 0.0f, 0x8C160A5Eu)) return;
    const struct entrant *winner = entrant(first_slot(match_index));
    centre(c, 0x8C17C4A4u, 40.0f);
    centre(c, 0x8C17C4B4u, 90.0f);
    centre(c, 0x8C17C4CCu, 165.0f);
    OBJECT(AR0)->position.z = 1.5f;
    AR0 = player_name(winner->number);
    centre(c, AR0, 65.0f);
    AR6 = c->r[4] = the_camera;
    c->r[5] = 0x8C33720Cu;
    port_call(c, 0x8C158580u);

    R2 = 0;
    character_1 = R0 = (uint32_t)GLOBAL(int8_t, 0x8C3371F8u + winner->face);
    R1 = 0;
    for (unsigned i = 0; i < 8; i++) REGISTER(0x8C2F21A4u + i * 4) = 0;
    GLOBAL(uint8_t, 0x8C33620Cu) = 1;
    port_call(c, 0x8C08C960u);
    if (LEAVE) return;
    GLOBAL(uint8_t, 0x8C33620Cu) = 0;
    champion = AR6;
    struct object *fighter = OBJECT(champion);
    fighter->position.z = -1.5f;
    fighter->light = AR0 = effect_light;
    fighter->flags |= 0x80000;
    AR5 = 0x14CEE0;
    frame_run_new(c);
    if (LEAVE) return;
    port_call(c, 0x8C0869A0u);
    hold_trophy();
    play(c, 9);
    process_sleep(1, CHAMPION, 1);
}

static void glint(kr_ctx *c) {
    motions_start_over();
    if (LEAVE) return;
    parts_find_places(c);
    if (LEAVE) return;
    R0 = 9;
    motion_with(R0);
    if (LEAVE || (FLAGS & ZERO)) return;
    AR1 += 15;
    AR0 = scratch_a;
    *EDIT(struct vector, AR0) = (struct vector){0.0f, 0.01f, 0.0f};
    port_call(c, 0x8C074240u);
    if (LEAVE || !AR0) return;
    AR1 = PART(OBJECT(AR0)->parts)->motion;
    MOTION(AR1)->flags = R0 = MOTION(AR1)->flags | SIZED;
    MOTION(AR1)->size = 0.5f;
    OBJECT(AR0)->position.y += 0.1f;
}
PORT(8c160960, 4000000) {
    spend(ROUTINE);
    if (!step_now()) {
        champion_open(c);
        return;
    }
    AR6 = champion;
    frame_run(c);
    if (LEAVE) return;
    if (FLAGS & ZERO) OBJECT(AR6)->frame = 42;
    if (!(random_word() & 15)) {
        glint(c);
        if (LEAVE) return;
    }
    AR6 = the_camera;
    struct vector *at = &OBJECT(AR6)->position;
    at->y = F0 = (-1.65f - at->y) * 0.03125f + at->y;
    at->z = F0 = (-6.0f - at->z) * 0.03125f + at->z;
    if (!pressed(c, 0x8C158120u)) {
        spend(311);
        process_sleep(1, CHAMPION, 1);
    } else {
        play(c, 805);
        scene_clear();
        process_start(0x8C062260u, 0x1000);
        if (!LEAVE) process_end();
    }
}
