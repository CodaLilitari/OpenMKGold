/* Text: what is written over a fight and in the menus. A text is a flat object with a single part, and that is drawn once
 * for each letter: its particles are the letters.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

struct letter { ref next; float x, y; ref mesh; uint32_t unused[3]; };
_Static_assert(sizeof(struct letter) == sizeof(struct particle), "a letter is a particle");
struct letter_mesh { uint32_t unknown[3]; float width; };

#define THE_FONTS   REF(0x8C321A50u)               /* the lists of their letters */
#define LETTER_GAPS REF(0x8C321A3Cu)               /* what is left free between two in each */
#define as_wide_as_they_are GLOBAL(int8_t, 0x8C3375A8u)        /* 0: all take the same room */
enum { FLAT_TEXT = 0x20000 };

/* The mesh AR1 for the letter R0 of the font AR2. A font begins with ranges of letters, the first and the last of each, up
 * to a 0. The meshes follow after one more word. */
static uint32_t font_word(uint32_t i) { return *VIEW(uint32_t, AR2 + i); }
static void letter_of_font(void) {
    spend(ROUTINE);
    int32_t letter = (int32_t)R0;
    uint32_t i = 0, before = 0, first;
    while ((first = font_word(i)) && !(letter >= (int32_t)first && letter <= (int32_t)font_word(i + 1))) {
        before += font_word(i + 1) - first + 1;
        i += 2;
        spend(31);
    }
    if (first) {
        before += R0 - first;
        for (i += 2; font_word(i); i++) spend(14);
    } else {
        before = 0;
        spend(35);
    }
    R3 = 0;
    AR1 = font_word(before + i + 2);
}
PORT(8c0d9e40, 1000) { (void)c; letter_of_font(); }

static uint32_t length_of(const uint8_t *text) {
    spend(ROUTINE);
    uint32_t n = 0;
    while (text[n]) n++;
    if (n) spend(5 * (n - 1));
    return n;
}
PORT(8c0d9f20, 1000) { c->r[0] = length_of(port_view(c->r[4])); }

/* The text AR1 as an object of the kind R0, in the font R1 and with its left end at F3 and F4: AR0, or zero is set. F1 is how
 * long it has become. */
void text_make(void) {
    spend(ROUTINE);
    ref ar2 = AR2;
    uint32_t kind = R0, font = R1;
    const uint8_t *text = VIEW(uint8_t, AR1);
    float gap = VIEW(float, LETTER_GAPS)[font];
    ref object = object_create();
    if (object) {
        struct object *it = OBJECT(object);
        it->kind = kind;
        it->position.x = F3;
        it->position.y = F4;
        it->flags |= FLAT_TEXT;
        show_flat(list_717c, AR0, 0xA2);
        part_create();
        PART(AR0)->mesh = 0;
        it->parts = AR0;
        PART(AR0)->siblings.next = object;
        R0 = length_of(text);
        part_add_particles(AR0, R0);
        F1 = 0.0f;
        for (;; text++) {
            struct letter *here = EDIT(struct letter, AR0);
            here->x = F1;
            here->y = 0.0f;
            R0 = *text;
            AR2 = VIEW(uint32_t, THE_FONTS)[font];
            letter_of_font();
            here->mesh = AR1;
            float width = VIEW(struct letter_mesh, AR1)->width;
            if (as_wide_as_they_are) {
                F1 = F1 + (width + gap);
            } else {
                F1 = F1 + (0.03f + gap);
                here->x = here->x - width * 0.5f;
            }
            AR0 = here->next;
            if (!AR0) break;
            spend(76);
        }
        AR0 = object;
    }
    AR2 = ar2;
}
PORT(8c0d9f40, 60000) { (void)c; text_make(); }

/* The same with its right end there. */
void text_make_up_to(void) {
    spend(ROUTINE);
    uint32_t font = R1;
    text_make();
    if (!(FLAGS & ZERO)) {
        struct object *it = OBJECT(AR0);
        F0 = it->position.x;
        it->position.x = F0 - F1 * 512.0f;
    }
    R1 = font;
}
PORT(8c0da1c0, 60000) { (void)c; text_make_up_to(); }

/* The number R0 as a text, AR0: with two digits at least if R6 is 2. */
#define NUMBER_TEXT 0x8C31B720u
static void number_as_text(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = REF(NUMBER_TEXT);
    uint32_t stack = c->r[15];
    c->r[15] = stack - 8;
    GLOBAL(uint32_t, stack - 8) = R6 == 2 ? 0x8C31B39Cu : 0x8C31B3A4u;         /* %02d or %d */
    GLOBAL(uint32_t, stack - 4) = R0;
    c->r[4] = NUMBER_TEXT;
    port_call(c, 0x8C17580Cu);                     /* sprintf */
    c->r[15] = stack;
}
PORT(8c092f40, 20000) { number_as_text(c); }

/* The number R0 as an object of the kind R2 in the font R1, at F3 and F4: AR0, or zero is set. */
static void number_make(kr_ctx *c, void (*make)(kr_ctx *c)) {
    spend(ROUTINE);
    uint32_t digits = R6;
    ref ar1 = AR1;
    number_as_text(c);
    if (LEAVE) return;
    AR1 = AR0;
    R0 = R2;
    make(c);
    if (LEAVE) return;
    AR1 = ar1;
    R6 = digits;
    set_flag(ZERO, !AR0);
}
static void make(kr_ctx *c) { (void)c; text_make(); }
static void make_up_to(kr_ctx *c) { (void)c; text_make_up_to(); }
static void make_centred(kr_ctx *c) { port_call(c, 0x8C0DA140u); }              /* an enhancement stands here */
void number_from_left(kr_ctx *c) { number_make(c, make); }
PORT(8c092d00, 80000) { number_from_left(c); }
void number_centred(kr_ctx *c) { number_make(c, make_centred); }
PORT(8c092dc0, 80000) { number_centred(c); }
void number_up_to(kr_ctx *c) { number_make(c, make_up_to); }
PORT(8c092e80, 80000) { number_up_to(c); }

/* Text for the arcade program has a letter in each word. AR1 is where it goes, with a letter in each byte. */
PORT(8c092fa0, 1000) {
    (void)c;
    spend(ROUTINE);
    const uint32_t *from = VIEW(uint32_t, AR0);
    for (uint32_t i = 0;; i++) {
        *(uint8_t *)port_edit(ADDRESS(AR1) + i, 1) = (uint8_t)from[i];
        if (!from[i]) break;
        spend(8);
    }
}
