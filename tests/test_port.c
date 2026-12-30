/* The port's C (port/) on made-up memory: no game data, no runtime.
 *
 * tools/port check compares every routine with the original on a real disc. This is for everyone else: it checks that
 * the C does what its comments say, and that every compiler agrees.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "../port/mkg_game.h"
#include "../engine/hd_sample.h"
#include "../engine/rotation.h"

#include <fenv.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- as much of the runtime as the port needs -------------------------------------------------- */

static uint8_t memory[16 << 20];
uint8_t *kr_ram = memory;
uint8_t kr_ram_pages[4096];
uint64_t kr_cycles, kr_next_event = UINT64_MAX;
static unsigned calls_back, errors, checks;
static uint32_t called[64], seen_mask, seen_target, seen_back;

void kr_call(kr_ctx *c, uint32_t target) {
    if (calls_back < 64) called[calls_back] = AR0;
    calls_back++;
    seen_mask = c->sr & KR_SR_IMASK;
    seen_target = target;
    seen_back = c->pr;
    set_flag(CARRY, target == 0x8C100004u && AR0 == called[0] + 8);
}
void kr_trapa(kr_ctx *c, uint32_t code, uint32_t pc) { (void)c; (void)code; (void)pc; errors++; }

void kr_ram_written(uint32_t offset, size_t bytes) {
    offset &= 0xFFFFFFu;
    if (bytes > sizeof memory - offset) abort();
    if (!bytes) return;
    for (size_t page = offset >> 12; page <= (offset + bytes - 1) >> 12; ++page)
        kr_ram_pages[page] = 1;
}

/* The draw routines also link into this test. No logic fixture should
 * flush a store queue or write to a device outside of main memory. */
void kr_pref(kr_ctx *c, uint32_t address) {
    (void)c; (void)address;
    abort();
}
void kr_write32_slow(kr_ctx *c, uint32_t address, uint32_t value) {
    (void)c; (void)address; (void)value;
    abort();
}

#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr, "test_port.c:%d: %s\n", __LINE__, #x); exit(1); } } while (0)

/* Everything the port writes must be on a page it marked: that is what a rewind puts back. */
static uint8_t before[sizeof memory];
static void remember(void) { memcpy(before, memory, sizeof memory); memset(kr_ram_pages, 0, sizeof kr_ram_pages); }
static void only_marked_pages_changed(void) {
    for (unsigned p = 0; p < 4096; p++)
        if (!kr_ram_pages[p]) CHECK(!memcmp(before + p * 4096u, memory + p * 4096u, 4096));
}

#define DECLARE(address) void port_##address(kr_ctx *c)
DECLARE(8c061ca0);
DECLARE(8c06b1e0); DECLARE(8c06b300); DECLARE(8c06b3e0); DECLARE(8c06b4e0); DECLARE(8c06b680);
DECLARE(8c087e40); DECLARE(8c088280); DECLARE(8c088440); DECLARE(8c088880); DECLARE(8c0884a0); DECLARE(8c088560);
DECLARE(8c065ba0); DECLARE(8c065b20); DECLARE(8c065b60); DECLARE(8c0889c0); DECLARE(8c088380);
DECLARE(8c069da0); DECLARE(8c06a020); DECLARE(8c067cc0); DECLARE(8c068400);
DECLARE(8c069800); DECLARE(8c068ee0); DECLARE(8c069140); DECLARE(8c06a6e0); DECLARE(8c06a920); DECLARE(8c069340);
DECLARE(8c150da0); DECLARE(8c150fe0); DECLARE(8c151120); DECLARE(8c065dc0); DECLARE(8c065c60);
DECLARE(8c151300); DECLARE(8c165ee0); DECLARE(8c166000); DECLARE(8c166060); DECLARE(8c165f80); DECLARE(8c0a5080);
DECLARE(8c137380); DECLARE(8c1372c0); DECLARE(8c136e40); DECLARE(8c138ee0); DECLARE(8c139200); DECLARE(8c12f9e0);
DECLARE(8c1660c0); DECLARE(8c166160); DECLARE(8c0bd4c0); DECLARE(8c169c80);
DECLARE(8c135280); DECLARE(8c121280); DECLARE(8c122de0); DECLARE(8c122e40); DECLARE(8c1210e0); DECLARE(8c12a3a0); DECLARE(8c150a60);

/* ---- lists --------------------------------------------------------------------------------------- */

enum { LIST = 0x40000, OTHER = 0x40010, STORE = 0x40020, THINGS = 0x41000, LINK = 2, WORDS = 8 };
static ref thing(int i) { return THINGS + (ref)i * WORDS; }

static int listed(ref list, const int *want, int n) {
    const struct list *l = VIEW(struct list, list);
    if (l->count != n) return 0;
    ref at = l->first, previous = 0;
    for (int i = 0; i < n; i++) {
        const struct link *link = VIEW(struct link, at + LINK);
        if (at != thing(want[i]) || link->previous != previous || link->list != list) return 0;
        previous = at;
        at = link->next;
    }
    return !at && l->last == previous;
}
#define LISTED(list, ...) listed(list, (const int[]){__VA_ARGS__}, sizeof((int[]){__VA_ARGS__}) / sizeof(int))

static void lists(void) {
    kr_ctx c = {.sr = 3u << 4};
    list_of_all(LIST, thing(0), LINK, WORDS, 4);
    CHECK(LISTED(LIST, 3, 2, 1, 0) && !(FLAGS & ZERO));
    list_of_all(OTHER, 0, LINK, WORDS, 0);
    CHECK(VIEW(struct list, OTHER)->count == 0 && !VIEW(struct list, OTHER)->first && FLAGS & ZERO);

    list_remove(thing(2), LINK);
    CHECK(LISTED(LIST, 3, 1, 0));
    list_append(OTHER, thing(2));
    CHECK(LISTED(OTHER, 2));
    list_remove(thing(3), LINK);
    list_remove(thing(0), LINK);
    CHECK(LISTED(LIST, 1));
    list_prepend(OTHER, thing(3));
    list_append(OTHER, thing(0));
    CHECK(LISTED(OTHER, 3, 2, 0));
    list_remove(thing(1), LINK);
    CHECK(!VIEW(struct list, LIST)->first && !VIEW(struct list, LIST)->last && !VIEW(struct list, LIST)->count);

    /* The walk goes from the last to the first, with interrupts held back, and stops where the routine says. */
    calls_back = 0;
    CHECK(list_each(&c, OTHER, 0x8C100000u) == 0 && calls_back == 3 && FLAGS & ZERO);
    CHECK(called[0] == thing(0) && called[1] == thing(2) && called[2] == thing(3));
    CHECK(seen_mask == KR_SR_IMASK && c.sr == 3u << 4);
    list_of_all(LIST, thing(0), LINK, WORDS, 4);
    calls_back = 0;
    CHECK(list_each(&c, LIST, 0x8C100004u) == thing(1) && calls_back == 2 && !(FLAGS & ZERO));

    store_of_all(STORE, thing(8), LINK, WORDS, 2);
    CHECK(store_take(STORE) == thing(8) && !(FLAGS & ZERO));
    CHECK(store_take(STORE) == thing(9) && AR0 == thing(9));
    CHECK(store_take(STORE) == 0 && FLAGS & ZERO);
    store_put(STORE, thing(8));
    CHECK(store_take(STORE) == thing(8));
}

/* ---- processes ----------------------------------------------------------------------------------- */

#define PROCESS(i)  (0x8C30CF6Cu + (uint32_t)(i) * 0x214u)
#define FIRST_RUN   GLOBAL(uint32_t, 0x8C31546Cu)
#define LIVE        GLOBAL(int32_t, 0x8C30CF68u)
#define NEXT(i)     GLOBAL(uint32_t, PROCESS(i) + 0x210u)

static void processes(void) {
    kr_ctx c = {.sr = 0};
    AR4 = 44; R5 = 55;
    for (uint32_t i = 0; i < 64; i++) {
        c.r[4] = 0x8C100000u;
        R2 = 0x500 + i;
        port_8c087e40(&c);
        CHECK(AR0 == REF(PROCESS(i)) && !(FLAGS & (CARRY | ZERO)));
    }
    CHECK(LIVE == 64 && FIRST_RUN == PROCESS(0) && NEXT(0) == PROCESS(1) && NEXT(63) == 0);
    CHECK(GLOBAL(uint32_t, PROCESS(7) + 0x24u) == 44 && GLOBAL(uint32_t, PROCESS(7) + 0x18u) == 55);
    port_8c087e40(&c);
    CHECK(AR0 == 0 && (FLAGS & (CARRY | ZERO)) == (CARRY | ZERO) && LIVE == 64);      /* no room */

    c.r[4] = PROCESS(0);
    port_8c088280(&c);
    c.r[4] = PROCESS(5);
    port_8c088280(&c);
    CHECK(LIVE == 62 && FIRST_RUN == PROCESS(1) && NEXT(4) == PROCESS(6));
    R0 = 0x506; R1 = 0xFFFF;
    port_8c0884a0(&c);
    CHECK(AR0 == REF(PROCESS(6)) && FLAGS & CARRY);
    R0 = 0x505; R1 = 0xFFFFFFFFu;
    port_8c088560(&c);
    CHECK(AR0 == 0 && !(FLAGS & CARRY) && FLAGS & ZERO);

    c.r[4] = 0x8C100000u; c.r[5] = 0x506;
    port_8c065ba0(&c);                                     /* there is one already */
    CHECK(LIVE == 62);
    port_8c088880(&c);                                     /* and this one takes its place, in the first free slot */
    CHECK(LIVE == 62 && !GLOBAL(uint32_t, PROCESS(6) + 0x204u) && NEXT(63) == PROCESS(0));

    AR7 = REF(PROCESS(10));
    c.r[4] = 1234;
    port_8c065b20(&c);
    c.r[4] = 5678;
    port_8c065b20(&c);
    port_8c065b60(&c);
    CHECK(c.r[0] == 5678);
    port_8c065b60(&c);
    CHECK(c.r[0] == 1234);

    R0 = 0x510; R1 = 0xFFF0;
    port_8c0889c0(&c);                                     /* 510 to 51F */
    CHECK(LIVE == 46);
    port_8c088440(&c);
    CHECK(LEAVE == 1 && GLOBAL(int32_t, PROCESS(10) + 0x204u) == -1);
    LEAVE = 0;
    port_8c088380(&c);
    CHECK(LIVE == 1 && FIRST_RUN == PROCESS(10) && NEXT(10) == 0);
}

/* ---- objects ------------------------------------------------------------------------------------- */

enum { FREE = 0x50000, USED = 0x50010, OBJECTS = 0x50020, PARTS = 0x50030, MOTIONS = 0x50040, SHOWN = 0x50050,
       MODEL = 0x50100, BLOCKS = 0x51000, HEAP_WORDS = 0x1000, OBJECT_AT = 0x54000, PART_AT = 0x55000, MOTION_AT = 0x56000 };

static int spare_in(ref store) {
    int n = 0;
    for (ref at = VIEW(struct store, store)->first; at; at = *VIEW(ref, at + VIEW(struct store, store)->link)) n++;
    return n;
}

static ref some_object(kr_ctx *c) {
    ref object = object_create();
    CHECK(object);
    AR1 = MODEL;
    port_8c068400(c);
    OBJECT(object)->parts = AR0;
    PART(AR0)->siblings.next = object;
    CHECK(object_number_parts(object) && object_add_motions(object));
    return object;
}

static void objects(void) {
    kr_ctx c = {.sr = 0};
    list_of_all(FREE, 0, 0, 0, 0);
    list_of_all(USED, 0, 0, 0, 0);
    list_of_all(SHOWN, 0, 0, 0, 0);
    GLOBAL(ref, 0x8C319364u) = FREE;
    GLOBAL(ref, 0x8C319368u) = USED;
    GLOBAL(uint32_t, ADDRESS(BLOCKS) + 12) = HEAP_WORDS;
    list_append(FREE, BLOCKS);
    ref a = heap_take(100), b = heap_take(2), d = heap_take(50);
    CHECK(a == BLOCKS + 4 && b == a + 100 + 4 && d == b + 4 + 4);       /* never fewer than four words */
    CHECK(heap_take(HEAP_WORDS) == 0 && FLAGS & ZERO);
    heap_give(a);
    heap_give(d);
    heap_give(b);                                                       /* joins what is on both sides */
    CHECK(VIEW(struct list, FREE)->count == 1 && VIEW(struct list, USED)->count == 0);
    CHECK(GLOBAL(uint32_t, ADDRESS(BLOCKS) + 12) == HEAP_WORDS);

    object_store = OBJECTS;
    part_store = PARTS;
    motion_store = MOTIONS;
    world_objects = SHOWN;
    store_of_all(OBJECTS, OBJECT_AT, 0, sizeof(struct object) / 4, 4);
    store_of_all(PARTS, PART_AT, 0, sizeof(struct part) / 4, 8);
    store_of_all(MOTIONS, MOTION_AT, 0, sizeof(struct motion) / 4, 8);

    /* A model of four pieces: 1, below it 5 and 2, and below 5 a 3. Flags: 8 nothing below, 16 the last one. */
    static const uint32_t heads[4] = {1u << 20 | 16, 5u << 20, 3u << 20 | 16 | 8, 2u << 20 | 16 | 8};
    for (uint32_t i = 0; i < 4; i++) {
        GLOBAL(uint32_t, ADDRESS(MODEL) + i * 32) = heads[i];
        GLOBAL(float, ADDRESS(MODEL) + i * 32 + 12) = (float)i;
    }
    AR7 = 0x1234;
    ref object = object_create();
    CHECK(object && OBJECT(object)->owner == 0x1234 && OBJECT(object)->depth == 1.0f);
    AR1 = MODEL;
    port_8c068400(&c);
    ref root = AR0;
    CHECK(root && spare_in(PARTS) == 4 && AR1 == MODEL + 4 * 8);
    CHECK(PART(root)->number == 1 && PART(root)->children.count == 2);
    OBJECT(object)->parts = root;
    PART(root)->siblings.next = object;
    CHECK(object_number_parts(object) && *VIEW(uint32_t, OBJECT(object)->numbered) == 5);
    CHECK(part_with(object, 1) == root && PART(part_with(object, 3))->position.x == 2.0f);
    CHECK(PART(part_with(object, 3))->siblings.list == part_with(object, 5));
    CHECK(!part_with(object, 4) && FLAGS & ZERO);

    /* The recursive lookup uses the link offset in each list. With the
     * first word as the link and no child below it, the walk ends there,
     * even though the usual sibling link still points at another part. */
    const struct list children = PART(root)->children;
    const ref head_part = children.last;
    const ref neighbor = PART(head_part)->siblings.previous;
    const ref below = PART(head_part)->children.last;
    CHECK(neighbor && children.link == offsetof(struct part, siblings) / 4);
    const uint32_t wanted = PART(neighbor)->number;
    CHECK(object_find_part(object, wanted) == neighbor && (FLAGS & CARRY) && !(FLAGS & ZERO));
    PART(root)->children.link = 0;
    PART(head_part)->children.last = 0;
    const uint64_t started = kr_cycles;
    CHECK(!object_find_part(object, wanted) && !AR0 && !R0 && !(FLAGS & CARRY) && (FLAGS & ZERO));
    CHECK(kr_cycles - started == 128);
    PART(head_part)->children.last = below;
    PART(root)->children = children;
    const ref nested = part_with(object, 3);
    CHECK(object_find_part(object, 3) == nested);

    CHECK(object_add_motions(object) && spare_in(MOTIONS) == 4 && MOTION(PART(root)->motion)->shade == 0x1234);

    list_append(SHOWN, object);
    part_free(part_with(object, 5), object);                            /* and the 3 below it */
    CHECK(spare_in(PARTS) == 6 && spare_in(MOTIONS) == 6 && !part_with(object, 3) && !part_with(object, 5));
    object_free(object);
    CHECK(spare_in(PARTS) == 8 && spare_in(MOTIONS) == 8 && spare_in(OBJECTS) == 4);
    CHECK(VIEW(struct list, SHOWN)->count == 0 && VIEW(struct list, USED)->count == 0 && !errors);
}

/* ---- animations and motions ------------------------------------------------------------------------ */

enum { ANIMATION = 0x50200, FRAMES = 0x50300, SCRIPT = 0x50400, SCRIPTS = 0x50440, SCRATCH = 0x50480, FRAME_WORDS = 8 };
static int near(float a, float b) { return a - b < 1e-4f && b - a < 1e-4f; }

static void animations(void) {
    kr_ctx c = {.sr = 0};
    const float turn = 6.2831855f;
    GLOBAL(float, 0x8C2F715Cu) = turn / 1024;
    GLOBAL(float, 0x8C2F7160u) = turn / 2048;
    half_turn = turn / 2;
    full_turn = turn;
    minus_turn = -turn;
    GLOBAL(float, 0x8C316420u) = 65536 / turn;
    GLOBAL(float, 0x8C316424u) = turn / 65536;
    scratch_a = SCRATCH;
    scratch_b = SCRATCH + 3;
    AR7 = REF(PROCESS(1));

    ref object = some_object(&c);
    static const struct vector pose[2] = {{1, 2, 3}, {5, 5, 5}};
    for (uint32_t f = 0; f < 2; f++) {
        *VECTOR(FRAMES + f * FRAME_WORDS) = pose[f];
        for (uint32_t i = 0; i < 5; i++)
            *EDIT(uint32_t, FRAMES + f * FRAME_WORDS + 3 + i) = (f * 800 + 512) | (i * 100) << 11 | 256u << 22;
    }
    GLOBAL(uint32_t, ADDRESS(ANIMATION)) = ADDRESS(FRAMES);
    GLOBAL(int32_t, ADDRESS(ANIMATION) + 4) = 2;
    GLOBAL(uint32_t, ADDRESS(ANIMATION) + 8) = FRAME_WORDS << 16;

    /* It stays where it stands: what the pose adds is taken off its position, and given back with the next. */
    AR6 = object;
    AR1 = ANIMATION;
    R0 = 0;
    port_8c069800(&c);
    CHECK(OBJECT(object)->position.x == -1 && OBJECT(object)->position.z == -3 && OBJECT(object)->pose == FRAMES);
    AR1 = ANIMATION;
    R0 = 1;
    port_8c069800(&c);
    CHECK(OBJECT(object)->position.x == -5 && OBJECT(object)->pose == FRAMES + FRAME_WORDS && OBJECT(object)->frame == 1);

    static const struct { int32_t step, frame; int past; } steps[] = {{1, 0, 1}, {1, 1, 0}, {-1, 0, 0}, {-1, 1, 1}};
    for (int i = 0; i < 4; i++) {
        AR0 = AR6 = object;
        R0 = (uint32_t)steps[i].step;
        port_8c068ee0(&c);
        CHECK(OBJECT(object)->frame == steps[i].frame && (FLAGS & CARRY) == (uint32_t)steps[i].past);
    }

    /* Angles for the parts that want them, one after the other. */
    ref one = part_with(object, 1), two = part_with(object, 2), three = part_with(object, 3), five = part_with(object, 5);
    PART(one)->flags |= ANIMATED;
    PART(three)->flags |= ANIMATED;
    AR0 = OBJECT(object)->numbered;
    AR1 = FRAMES + 3;
    AR2 = 5;
    port_8c069140(&c);
    CHECK(near(PART(one)->angles.x, turn / 4) && near(PART(one)->angles.y, 0) && near(PART(one)->angles.z, turn / 4));
    CHECK(near(PART(three)->angles.y, turn * 100 / 2048) && PART(two)->angles.x == 0 && PART(five)->angles.x == 0);

    /* Between two frames: half of the way from 512 to 1,312 steps. */
    OBJECT(object)->frame = 0;
    AR4 = ANIMATION;
    R1 = 1;
    F0 = 0.5f;
    port_8c069340(&c);
    CHECK(F0 == 0.5f && OBJECT(object)->pose == AR7 + 20 && VECTOR(AR7 + 20)->x == 3 && VECTOR(AR7 + 20)->y == 3.5f);
    CHECK(near(PART(one)->angles.x, turn * 912 / 2048));

    /* A script: a mesh for three frames, then a routine with a number. */
    static const uint32_t script[] = {3u << 24 | MODEL * 4, 1u << 31 | 1u << 24, 7u << 24 | 0x100000, 0};
    for (uint32_t i = 0; i < 4; i++) *EDIT(uint32_t, SCRIPT + i) = script[i];
    *EDIT(uint32_t, SCRIPTS) = 2u << 24 | SCRIPT * 4;
    *EDIT(uint32_t, SCRIPTS + 1) = 0;
    AR0 = object;
    AR1 = SCRIPTS;
    port_8c06a920(&c);
    ref motion = PART(two)->motion;
    CHECK(MOTION(motion)->script == SCRIPT && !MOTION(PART(one)->motion)->script && AR0 == object && AR1 == SCRIPTS);
    MOTION(motion)->flags = MOVES;
    MOTION(motion)->velocity = (struct vector){1, 0, -2};
    calls_back = 0;
    float x = PART(two)->position.x;
    for (int i = 1; i <= 4; i++) {
        CHECK(calls_back == 0);
        AR0 = two;
        AR1 = motion;
        port_8c06a6e0(&c);
        CHECK(PART(two)->mesh == MODEL && PART(two)->position.x == x + (float)i);
    }
    CHECK(calls_back == 1 && c.r[4] == 7 && MOTION(motion)->next == SCRIPT + 3);
    object_free(object);

    /* Three particles off the spare chain of 800, one step, and back. */
    port_8c150da0(&c);
    ref part = part_create();
    R0 = 3;
    port_8c150fe0(&c);
    CHECK(AR0 == 0xCBFF8u && PART(part)->particles == AR0 && GLOBAL(ref, 0x8C32FFDCu) == AR0 + 21 && GLOBAL(int32_t, 0x8C335760u) == 3);
    struct particle *second = EDIT(struct particle, AR0 + 7);
    second->velocity = (struct vector){1, 2, 3};
    for (int i = 0; i < 3; i++) {
        paused_by = i == 1;
        AR0 = part;
        port_8c151300(&c);
    }
    CHECK(second->position.x == 2 && second->position.z == 6);
    AR0 = part;
    port_8c151120(&c);
    CHECK(GLOBAL(ref, 0x8C32FFDCu) == 0xCBFF8u && GLOBAL(int32_t, 0x8C335760u) == 0);

    /* Light adds up to a limit. */
    port_8c065dc0(&c);
    c.r[4] = 0x7F0010;
    port_8c065c60(&c);
    CHECK(GLOBAL(uint16_t, 0x8C337C60u) == 0xFE00 && GLOBAL(uint16_t, 0x8C337C62u) == 0x8000 && GLOBAL(uint16_t, 0x8C337C64u) == 0x9000);
}

/* ---- a fight ---------------------------------------------------------------------------------------- */

static void fight(void) {
    kr_ctx c = {.sr = 0};

    /* Both sides of an online match draw the same numbers. */
    GLOBAL(uint32_t, 0x8C337B30u) = 0x12345678;
    GLOBAL(uint32_t, 0x8C337B34u) = 0x9ABCDEF0;
    static const uint32_t draws[] = {20, 28};
    for (int i = 0; i < 2; i++) {
        R0 = 100;
        port_8c165ee0(&c);
        CHECK(R0 == draws[i]);
    }
    unsigned hits = 0;
    for (int i = 0; i < 4000; i++) {
        F0 = 2.0f;
        port_8c166000(&c);
        CHECK(F0 >= 0 && F0 <= 2);
        F0 = 2.0f;
        port_8c166060(&c);
        CHECK(F0 >= -2 && F0 <= 2);
        R0 = 250;
        port_8c165f80(&c);
        hits += FLAGS & CARRY;
    }
    CHECK(hits > 800 && hits < 1200);

    /* The first fighter on the left, the second on the right, and the camera in front. */
    fighter_1 = object_create();
    fighter_2 = object_create();
    the_camera = object_create();
    OBJECT(fighter_1)->position = (struct vector){-1, 0, 0};
    OBJECT(fighter_2)->position = (struct vector){1, -3, 0};
    OBJECT(the_camera)->position = (struct vector){0, 0, -5};
    OBJECT(fighter_1)->ground = 0;
    towards[0] = (struct flat){1, 0};
    middle = (struct flat){0, 0};
    GLOBAL(struct flat, 0x8C31627Cu) = (struct flat){0, -1};
    apart = 2;
    AR6 = the_camera;
    port_8c0a5080(&c);
    CHECK(F4 == 0 && F5 == -7.05f);                                     /* never nearer than that */

    AR7 = REF(PROCESS(2));
    SELF->opponent = fighter_2;
    SELF->toward_x = 0xC58A5;
    SELF->toward_z = 0xC58A6;
    AR6 = fighter_1;
    port_8c137380(&c);
    CHECK(FLAGS & CARRY);
    port_8c1372c0(&c);
    CHECK(FLAGS & CARRY);
    OBJECT(fighter_1)->flags |= MIRRORED;
    port_8c1372c0(&c);
    CHECK(!(FLAGS & CARRY));

    /* The first player's block button: a 0 in the arcade's port. Only a player has one. */
    REGISTER(0x8C2F3078u) = 0xFFFF & ~32u;
    REGISTER(0x8C2F307Cu) = 0xFFFF;
    port_8c136e40(&c);
    CHECK(!(FLAGS & CARRY));
    GLOBAL(uint32_t, 0x8C33619Cu) = GLOBAL(uint32_t, 0x8C3361A0u) = 1;
    port_8c136e40(&c);
    CHECK(FLAGS & CARRY);
    AR6 = fighter_2;
    port_8c136e40(&c);
    CHECK(!(FLAGS & CARRY));

    AR6 = fighter_1;
    F0 = 0.25f;
    port_8c138ee0(&c);
    CHECK(OBJECT(fighter_1)->velocity.x == 0.25f && OBJECT(fighter_1)->velocity.z == 0);

    /* The edge of the arena, 4 from the middle. One step too far, and he is back where he was last inside. */
    GLOBAL(float, 0x8C3161FCu) = 16;
    AR2 = fighter_1;
    AR3 = REF(0x8C3162ACu);
    OBJECT(fighter_1)->position.x = 3.75f;
    port_8c12f9e0(&c);
    CHECK(OBJECT(fighter_1)->position.x == 3.75f && GLOBAL(float, 0x8C3162ACu) == 3.75f * 3.75f);
    OBJECT(fighter_1)->position.x = 4;
    port_8c12f9e0(&c);
    CHECK(OBJECT(fighter_1)->position.x == 3.75f && OBJECT(fighter_1)->velocity.x == 0);
    OBJECT(fighter_1)->position.y = -2;
    port_8c139200(&c);
    CHECK(OBJECT(fighter_1)->position.y == 0);

    /* What is pushed on the arcade's stack comes off it again. */
    uint32_t sp = SP = 0x60000, ar3 = AR3;
    port_8c1660c0(&c);
    AR3 = 0;
    port_8c166160(&c);
    CHECK(AR3 == ar3 && SP == sp);
}

/* What a blow takes off, and what is remembered about it. The fighters and their processes are those of fight(). */
static void blows(void) {
    kr_ctx c = {0};
    AR7 = fighter_1_process = REF(PROCESS(20));
    fighter_2_process = REF(PROCESS(21));
    AR6 = fighter_1;
    struct process *me = EDIT(struct process, AR7), *him = EDIT(struct process, fighter_2_process);
    memset(me, 0, sizeof *me);
    memset(him, 0, sizeof *him);
    me->opponent = fighter_2;
    me->opponent_process = fighter_2_process;
    him->character = SONYA;
    health_1 = health_2 = 1.0f;
    round_winner = practising = 0;
    GLOBAL(float, 0x8C31620Cu) = GLOBAL(float, 0x8C316210u) = 1.0f;

    F0 = 0.25f;
    port_8c135280(&c);
    CHECK(health_2 == 0.75f && health_1 == 1.0f && him->damage == 0.25f && struck == 1);
    him->character = GORO;                                              /* only half of it */
    F0 = 0.25f;
    port_8c135280(&c);
    CHECK(health_2 == 0.625f && him->damage == 0.375f);
    him->character = SONYA;
    AR6 = fighter_2;                                                    /* the next ones hurt him less */
    F0 = 0.5f;
    port_8c121280(&c);
    AR6 = fighter_1;
    CHECK(GLOBAL(float, 0x8C316210u) == 0.5f && GLOBAL(float, 0x8C31620Cu) == 1.0f);
    F0 = 0.25f;
    port_8c135280(&c);
    CHECK(health_2 == 0.5f);
    practising = 1;
    F0 = 0.25f;
    port_8c135280(&c);
    CHECK(health_2 == 0.5f);
    practising = 0;
    GLOBAL(float, 0x8C316210u) = 7.0f;                                  /* out of its range: all of it */
    F0 = 0.75f;
    port_8c135280(&c);
    CHECK(health_2 == 0.0f && round_winner == 1);
    health_2 = 1.0f;
    F0 = 0.25f;
    port_8c135280(&c);                                                  /* the round is over */
    CHECK(health_2 == 1.0f);
    round_winner = 0;

    port_8c122e40(&c);
    port_8c122e40(&c);
    CHECK(me->blows == 2 && R0 == 2);
    port_8c122de0(&c);
    port_8c122de0(&c);
    port_8c122de0(&c);
    CHECK(me->blows == 0 && R0 == 0);
    me->spare[WAS_DOING] = 0x2001;
    port_8c1210e0(&c);
    CHECK(FLAGS & CARRY);
    me->spare[WAS_DOING] = 0x2003;
    port_8c1210e0(&c);
    CHECK(!(FLAGS & CARRY));

    round_winner = 1;                                                   /* the winner has not lost while the process that */
    c.r[4] = 0x8C08B100u;                                               /* ends the round is still in its first routine */
    c.r[5] = 0x1000;
    port_8c150a60(&c);
    R1 = 0;
    port_8c12a3a0(&c);
    CHECK(AR0 && !(FLAGS & CARRY));
    if (AR0) EDIT(struct process, AR0)->routine = 0x8C08B200u;
    port_8c12a3a0(&c);
    CHECK(FLAGS & CARRY);
    round_winner = 0;
}

/* A call can have the right target and still lose an enhancement if the
 * hook cannot identify its caller. Exercise the actual port entries. */
DECLARE(8c133c00); DECLARE(8c13ad40); DECLARE(8c13ad80); DECLARE(8c10f300);
DECLARE(8c0eaac0); DECLARE(8c0e3340); DECLARE(8c0e33e0); DECLARE(8c130000);

static void check_hook(kr_ctx *c, kr_fn fn, uint32_t target, uint32_t back) {
    uint32_t old = c->pr, mask = c->sr & KR_SR_IMASK;
    calls_back = 0;
    fn(c);
    CHECK(calls_back == 1 && seen_target == target && seen_back == back);
    CHECK(seen_mask == KR_SR_IMASK && (c->sr & KR_SR_IMASK) == mask && c->pr == old);
}

static void hook_callers(void) {
    kr_ctx c = {.pr = 0x8C001234u};
    LEAVE = 0;
    character_1 = 0;
    character_2 = 1;
    R0 = 0;
    GLOBAL(uint32_t, 0x8C32CB80u) = 0x8C134000u;
    check_hook(&c, port_8c133c00, 0x8C134000u, 0x8C133C4Cu);
    check_hook(&c, port_8c13ad40, 0x8C13ADC0u, 0x8C13AD60u);
    check_hook(&c, port_8c13ad80, 0x8C13ADC0u, 0x8C13AD9Eu);
    FLAGS = ZERO;     /* Stop after the sprite request. */
    GLOBAL(uint32_t, 0x8C3285FCu) = GLOBAL(uint32_t, 0x8C328600u) = 0;
    check_hook(&c, port_8c10f300, 0x8C0689E0u, 0x8C10F386u);
    GLOBAL(uint32_t, 0x8C3285FCu) = 0xffffffffu;
    check_hook(&c, port_8c10f300, 0x8C0689E0u, 0x8C10F41Eu);
    check_hook(&c, port_8c0eaac0, 0x8C0689E0u, 0x8C0EAB14u);
    fighter_1_process = fighter_2_process = 0;
    check_hook(&c, port_8c0e3340, 0x8C0E3480u, 0x8C0E3388u);
    check_hook(&c, port_8c0e33e0, 0x8C0E3480u, 0x8C0E3426u);
    R0 = 0;
    GLOBAL(uint32_t, 0x8C32BE30u) = 123;
    check_hook(&c, port_8c130000, 0x8C060A60u, 0x8C130022u);
}

/* In Raiden's second finisher the director hides one fighter and sleeps.
 * 8C0BD572 writes the fighter to AR6. AR0 belongs to the previous process. */
static void hide_dismembered_fighter(void) {
    kr_ctx c = {0};
    const ref fighter = REF(0x8C400000u), other = REF(0x8C410000u);
    AR7 = REF(0x8C420000u);
    SELF->step = 2;
    SELF->local[13] = fighter;
    AR0 = other;
    AR6 = 0;
    OBJECT(fighter)->flags = MIRRORED;
    OBJECT(other)->flags = 0;
    LEAVE = 0;
    port_8c0bd4c0(&c);
    CHECK(AR0 == other && AR6 == fighter);
    CHECK(OBJECT(other)->flags == 0 && OBJECT(fighter)->flags == (MIRRORED | HIDDEN));
    CHECK(R0 == (MIRRORED | HIDDEN) && AR2 == 5 && LEAVE);
    CHECK(SELF->step == 3 && SELF->routine == 0x8C0BD4C0u);
}

static void decimal_labels(void) {
    kr_ctx c = {0};
    int previous = fegetround();
    CHECK(previous >= 0 && fesetround(FE_TOWARDZERO) == 0);
    port_8c061ca0(&c);
    CHECK(!memcmp(port_view(c.r[0]), "0", 2));
    c.r[4] = (uint32_t)-123456;
    port_8c061ca0(&c);
    CHECK(!memcmp(port_view(c.r[0]), "-123456", 8));
    /* A large synthetic argument exposed that Gold takes the quotient in
     * single precision. The last byte can be outside the ASCII digits. */
    c.r[4] = 0x8CE00180u;
    port_8c061ca0(&c);
    CHECK(!memcmp(port_view(c.r[0]), "-193147648\xB0", 12));
    CHECK(fesetround(FE_TONEAREST) == 0);
    port_8c061ca0(&c);
    CHECK(!memcmp(port_view(c.r[0]), "-193147664\x10", 12));
    CHECK(fesetround(previous) == 0);
}

/* The sprite scratch words keep the two bank bits of the arcade word
 * pointer even though the 16 MiB backing store aliases the banks. */
static void sprite_references(void) {
    kr_ctx c = {0};
    c.r[4] = 0x8C500000u;
    R6 = 64;                                       /* skip the first draw */
    AR0 = 0x12380140u;
    PART(AR0)->particles = 0x128D9AC0u;
    port_8c169c80(&c);                             /* outside the drawable part pool */
    CHECK(REGISTER(0x8C339750u) == 0x8CE00500u);
    CHECK(REGISTER(0x8C339754u) == 0x8E366B00u);
    AR0 = 0x12B80140u;
    PART(AR0)->particles = 0;
    port_8c169c80(&c);
    CHECK(REGISTER(0x8C339750u) == 0x8EE00500u);
    CHECK(REGISTER(0x8C339754u) == 0x8E366B00u && !AR0);
}

/* The same two reference hashes as katana-recomp/tests/test_fsca.c. Run the
 * actual native rotation code in both modes without the SH-4 runtime. */
static uint32_t rotation_hash(int rounding) {
    kr_ctx registers = {0};
    int previous = fegetround();
    CHECK(previous >= 0 && fesetround(rounding) == 0);
    uint32_t hash = 0;
    for (unsigned i = 0; i < 65536; ++i) {
        registers.fpul = 0xBEEF0000u | i;
        kr_fsca(&registers, 2);
        hash = (hash * 65599u + registers.fr[2]) * 65599u + registers.fr[3];
    }
    CHECK(fesetround(previous) == 0);
    return hash;
}

/* The library's sine and cosine from -8 to 16, more than a turn below zero and
 * two above. Every system has to get the same bits, and the right ones to
 * within one step. Judge that with rounding to nearest: toward zero, even
 * sin() of the Windows C runtime is further off. The system's own functions
 * are only counted. What is volatile keeps each call in its rounding mode. */
static uint32_t angle_sine_hash(int rounding) {
    int previous = fegetround();
    uint32_t hash = 0;
    unsigned astray = 0;
    double worst = 0;
    CHECK(previous >= 0);
    for (int i = -65536; i <= 131072; ++i) {
        volatile float angle = (float)i / 8192.0f;           /* exact in either mode */
        volatile float own[2];
        volatile double exact[2];
        CHECK(fesetround(rounding) == 0);
        float value[2] = {mkg_angle_sine(angle, 0), mkg_angle_sine(angle, 1)};
        own[0] = sinf(angle);
        own[1] = cosf(angle);
        CHECK(fesetround(FE_TONEAREST) == 0);
        exact[0] = sin(angle);
        exact[1] = cos(angle);
        uint32_t bits[2];
        memcpy(bits, value, sizeof bits);
        hash = (hash * 65599u + bits[0]) * 65599u + bits[1];
        for (int k = 0; k < 2; k++) worst = fmax(worst, fabs(value[k] - exact[k]));
        astray += value[0] != own[0] || value[1] != own[1];
    }
    CHECK(worst < 5.97e-8);
    CHECK(mkg_angle_sine(0.0f, 0) == 0.0f && mkg_angle_sine(0.0f, 1) == 1.0f);
    CHECK(mkg_angle_sine(HUGE_VALF, 0) == 0.0f && mkg_angle_sine(1.0f, 4) == mkg_angle_sine(1.0f, 0));
    CHECK(fesetround(previous) == 0);
    printf("sine and cosine %s: within %.2g, this system's own differ from ours at %.1f%% of the angles\n",
           rounding == FE_TOWARDZERO ? "toward zero" : "to nearest", worst, astray / 1966.09);
    return hash;
}

/* The Prison draws steam with additive blending. The strip of padding
 * between it and a blue effect must not borrow blue even at zero alpha.
 * The one opaque pixel must also survive a maximum alpha-test threshold. */
static void hd_samples(void) {
    const uint32_t hd_edge[] = {0xff1830ffu, 0, 0x00080808u};
    const uint32_t hd_white = 0xffffffffu;
    const uint32_t hd_ramp[] = {0xff202020u, 0xffe0e0e0u};
    for (int dx = -1; dx <= 1; dx += 2)
        for (int dy = -1; dy <= 1; dy += 2) {
            for (int x = 0; x < 3; ++x)
                CHECK(hd_sample(hd_edge, 3, 1, x, 0, dx, dy) == hd_edge[x]);
            CHECK(hd_sample(&hd_white, 1, 1, 0, 0, dx, dy) == hd_white);
        }
    unsigned a = hd_sample(hd_ramp, 2, 1, 0, 0, 1, -1) & 255u;
    unsigned b = hd_sample(hd_ramp, 2, 1, 1, 0, -1, 1) & 255u;
    CHECK(32 < a && a < b && b < 224);
    CHECK(a + b == 256);
    for (int j = 0; j < 4; ++j) {
        unsigned prev = 0;
        for (int i = 0; i < 12; ++i) {
            CHECK(hd_sample4(hd_edge, 3, 1, i, j) == hd_edge[i / 4]);
            if (i < 4) CHECK(hd_sample4(&hd_white, 1, 1, i, j) == hd_white);
            if (i >= 8) continue;
            unsigned left = hd_sample4(hd_ramp, 2, 1, i, j) & 255u;
            unsigned right = hd_sample4(hd_ramp, 2, 1, 7 - i, j) & 255u;
            CHECK(left >= prev && left >= 32 && left <= 224 && left + right == 256);
            prev = left;
        }
    }
    /* Never sharpen across the edge of a packed sprite. */
    uint32_t cross[9] = {0, 0xff202020, 0, 0xff303030, 0xffb0b0b0, 0xffededed, 0, 0, 0};
    CHECK(hd_detail(cross + 4, 3, 70) == cross[4]);
    cross[7] = 0xff404040;
    CHECK(hd_detail(cross + 4, 3, 70) == 0xffbfbfbfu);
    cross[5] = cross[3];
    cross[7] = cross[1];
    CHECK(hd_detail(cross + 4, 3, 70) == cross[4]);
}

int main(void) {
    hd_samples();
    CHECK(rotation_hash(FE_TONEAREST) == 0x8C289600u);
    CHECK(rotation_hash(FE_TOWARDZERO) == 0x0DCE8200u);
    CHECK(angle_sine_hash(FE_TONEAREST) == 0xB71027CBu);
    CHECK(angle_sine_hash(FE_TOWARDZERO) == 0x6A62458Eu);
    CHECK(REF(0x8C2F3104u) == 0xBCC41u && ADDRESS(REF(0x8C2F3104u)) == 0x2F3104u);
    remember();
    port_edit(0x8C123FFCu, 8);                                          /* across the end of a page */
    CHECK(kr_ram_pages[0x122] == 0 && kr_ram_pages[0x123] && kr_ram_pages[0x124] && !kr_ram_pages[0x125]);
    remember();
    lists();
    only_marked_pages_changed();
    remember();
    processes();
    only_marked_pages_changed();
    remember();
    objects();
    only_marked_pages_changed();
    remember();
    animations();
    only_marked_pages_changed();
    remember();
    fight();
    only_marked_pages_changed();
    remember();
    blows();
    only_marked_pages_changed();
    remember();
    hook_callers();
    only_marked_pages_changed();
    remember();
    hide_dismembered_fighter();
    only_marked_pages_changed();
    remember();
    decimal_labels();
    only_marked_pages_changed();
    remember();
    sprite_references();
    only_marked_pages_changed();
    printf("PASS %u checks of the port's rotations, lists, processes, memory blocks, objects, animations, fighters, blows, decimal labels, sprite references and HD samples\n", checks);
    return 0;
}
