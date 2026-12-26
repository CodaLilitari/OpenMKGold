/* Which sounds the game plays when. Playing them is the work of the library behind 8c060a60.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

static void play_sound_at(kr_ctx *c, int32_t number, uint32_t back) {
    c->r[4] = (uint32_t)number;
    port_call_at(c, 0x8C060A60u, back);
}
void play_sound(kr_ctx *c, int32_t number) { play_sound_at(c, number, c->pr); }

/* The one that the word at R0 names. Another enhancement stands here. */
void play_at(kr_ctx *c) { port_call(c, 0x8C12FEA0u); }

/* The lists have a sound in each word; 0 is none. */
static int32_t sound_at(uint32_t address) { return *(const int16_t *)port_view(address); }
void play_from_list(kr_ctx *c, int list, uint32_t which) {
    static const struct { uint32_t first, count; } lists[] = {
        [SOUNDS_1] = {0x8C32B4B8, 51}, [SOUNDS_2] = {0x8C32B580, 122}, [SOUNDS_3] = {0x8C32B764, 20}, [SOUNDS_4] = {0x8C32BE30, 66}};
    spend(ROUTINE);
    R0 = which;
    uint32_t at = lists[list].first + 4 * which;
    if (which < lists[list].count && *(const uint32_t *)port_view(at))
        play_sound_at(c, sound_at(at), list == SOUNDS_4 ? 0x8C130022u : c->pr);
}
PORT(8c12fda0, 100000) { play_from_list(c, SOUNDS_1, R0); }
PORT(8c12fe60, 100000) { play_from_list(c, SOUNDS_2, R0); }
PORT(8c130040, 100000) { play_from_list(c, SOUNDS_3, R0); }
PORT(8c130000, 100000) { play_from_list(c, SOUNDS_4, R0); }

void play_numbered(kr_ctx *c) { spend(ROUTINE); play_sound(c, (int16_t)R2); }
PORT(8c12fd80, 4000000) { play_numbered(c); }       /* number 0 stops all of them, which takes 5 ms */

/* One of several, by chance: a list that begins with how many there are. */
void play_one_of(kr_ctx *c, uint32_t list) {
    spend(ROUTINE);
    uint32_t which = random_below(*(const uint32_t *)port_view(list));
    R0 = *(const uint32_t *)port_view(list + 4 + 4 * which);
    play_sound(c, (int16_t)R0);
}
PORT(8c12fd20, 100000) { play_one_of(c, c->r[4]); }
void play_some(kr_ctx *c, uint32_t list) { spend(ROUTINE); play_one_of(c, list); }
PORT(8c1301a0, 100000) { play_some(c, 0x8C32BFC8u); }
PORT(8c1301e0, 100000) { play_some(c, 0x8C32BFECu); }
PORT(8c130200, 100000) { play_some(c, 0x8C32C018u); }
PORT(8c1302a0, 100000) { play_some(c, 0x8C32C0A8u); }
PORT(8c1302c0, 100000) { play_some(c, 0x8C32C0B4u); }
PORT(8c1302e0, 100000) { play_some(c, 0x8C32C0C0u); }
PORT(8c130300, 100000) { play_some(c, 0x8C32C0D0u); }
PORT(8c130320, 100000) { play_some(c, 0x8C32C0E4u); }
PORT(8c130340, 100000) { play_some(c, 0x8C32C0F4u); }
PORT(8c130360, 100000) { play_some(c, 0x8C32C104u); }
PORT(8c1303c0, 100000) { play_some(c, 0x8C32C144u); }
PORT(8c1303e0, 100000) { play_some(c, 0x8C32C158u); }
void play_random_step(kr_ctx *c) { spend(ROUTINE); play_one_of(c, 0x8C32C094u); }
PORT(8c130280, 100000) { play_random_step(c); }
void air_sound(kr_ctx *c) { spend(ROUTINE); play_one_of(c, 0x8C32C164u); }
PORT(8c130400, 100000) { air_sound(c); }
PORT(8c130380, 100000) { spend(ROUTINE); play_one_of(c, 0x8C32C128u); }
PORT(8c1303a0, 100000) { spend(ROUTINE); play_one_of(c, 0x8C32C138u); }

/* The voice of the fighter AR7, for occasion R0. Each occasion has a table by the kind of voice: a sound for each, or,
 * if it begins with 0, a list of several to choose from. */
void play_voice(kr_ctx *c) {
    spend(ROUTINE);
    uint32_t character = SELF->character;
    R1 = (uint32_t)(int32_t)*(const int8_t *)port_view(0x8C32BE18u + (character == GORO ? REPTILE : character));
    uint32_t table = AR0 = *(const uint32_t *)port_view(0x8C32BA98u + 4 * R0);
    R0 = *(const uint32_t *)port_view(table);
    uint32_t at;
    if (R0) {
        at = table + 4 * R1;
    } else {
        AR0 = HALVED(table) + 1 + R1;
        AR0 = *VIEW(uint32_t, AR0);
        if (!AR0) return;
        spend(ROUTINE);
        R0 = random_below(*VIEW(uint32_t, AR0));
        at = ADDRESS(AR0 + 1 + R0);
    }
    if (*(const uint32_t *)port_view(at)) play_sound_at(c, sound_at(at), 0x8C12FFB8u);
}
PORT(8c12ff00, 100000) { play_voice(c); }

/* A sound for the character of the fighter AR7, from list R0. In list 1 it is how he falls. */
void play_by_character(kr_ctx *c) {
    spend(ROUTINE);
    AR0 = *(const uint32_t *)port_view(0x8C32C08Cu + 4 * R0);
    R1 = SELF->character;
    uint32_t at = AR0 + 4 * R1;
    if (*(const uint32_t *)port_view(at)) play_sound_at(c, sound_at(at), 0x8C130258u);
}
PORT(8c130220, 100000) { play_by_character(c); }

/* ---- two sounds that go on for as long as they are wanted -------------------------------------------------- */

#define wanted       GLOBAL(uint32_t, 0x8C32C184u)     /* a bit for each */
#define second_voice GLOBAL(uint32_t, 0x8C2E7820u)
#define last_voice   GLOBAL(uint32_t, 0x8C2E8958u)     /* its number for the sound it started last */

static void want(uint32_t which) { spend(ROUTINE); R0 = which; wanted |= which; R1 = wanted; }
PORT(8c130080, 24) { (void)c; want(R0); }
void wanted_begin(kr_ctx *c) {
    spend(ROUTINE);
    if (!first_voice && wanted & 1) {
        spend(ROUTINE);
        play_sound(c, (int32_t)(R2 = 505));
        first_voice = last_voice;
    }
    if (!second_voice && wanted & 2) {
        spend(ROUTINE);
        play_sound(c, (int32_t)(R2 = 510));
        second_voice = last_voice;
    }
}
PORT(8c1300e0, 200000) { wanted_begin(c); }
void motor_on(kr_ctx *c) {
    if (wanted & 1) return;
    want(1);
    wanted_begin(c);
}
PORT(8c1300c0, 24) { (void)c; spend(ROUTINE); first_voice = 0; }
static void second_off(void) { spend(ROUTINE); R1 = wanted &= ~2u; second_voice = 0; }
void motor_off(void) { spend(ROUTINE); R1 = wanted &= ~1u; first_voice = 0; }
PORT(8c130160, 24) { (void)c; second_off(); }
PORT(8c1452c0, 24) { (void)c; motor_off(); }
void sounds_let_go(void) {
    wanted = 0;
    motor_off();
    second_off();
}
PORT(8c1301c0, 100000) { spend(ROUTINE); play_one_of(c, 0x8C32BFDCu); }                                /* somebody burns */
