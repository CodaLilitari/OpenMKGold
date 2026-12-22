/* The port's lists, processes, memory blocks and objects (port/) on made-up memory: no game data, no runtime.
 *
 * tools/port check compares every routine with the original on a real disc. This is for everyone else: it checks that
 * the C does what its comments say, and that every compiler agrees.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "../port/mkg_game.h"

#include <stdio.h>
#include <stdlib.h>

/* ---- as much of the runtime as the port needs -------------------------------------------------- */

static uint8_t memory[16 << 20];
uint8_t *kr_ram = memory;
uint8_t kr_ram_pages[4096];
uint64_t kr_cycles, kr_next_event = UINT64_MAX;
static unsigned calls_back, errors, checks;
static uint32_t called[64], seen_mask;

void kr_call(kr_ctx *c, uint32_t target) {
    if (calls_back < 64) called[calls_back] = AR0;
    calls_back++;
    seen_mask = c->sr & KR_SR_IMASK;
    set_flag(CARRY, target == 0x8C100004u && AR0 == called[0] + 8);
}
void kr_trapa(kr_ctx *c, uint32_t code, uint32_t pc) { (void)c; (void)code; (void)pc; errors++; }

#define CHECK(x) do { checks++; if (!(x)) { fprintf(stderr, "test_port.c:%d: %s\n", __LINE__, #x); exit(1); } } while (0)

/* Everything the port writes must be on a page it marked: that is what a rewind puts back. */
static uint8_t before[sizeof memory];
static void remember(void) { memcpy(before, memory, sizeof memory); memset(kr_ram_pages, 0, sizeof kr_ram_pages); }
static void only_marked_pages_changed(void) {
    for (unsigned p = 0; p < 4096; p++)
        if (!kr_ram_pages[p]) CHECK(!memcmp(before + p * 4096u, memory + p * 4096u, 4096));
}

#define DECLARE(address) void port_##address(kr_ctx *c)
DECLARE(8c06b1e0); DECLARE(8c06b300); DECLARE(8c06b3e0); DECLARE(8c06b4e0); DECLARE(8c06b680);
DECLARE(8c087e40); DECLARE(8c088280); DECLARE(8c088440); DECLARE(8c088880); DECLARE(8c0884a0); DECLARE(8c088560);
DECLARE(8c065ba0); DECLARE(8c065b20); DECLARE(8c065b60); DECLARE(8c0889c0); DECLARE(8c088380);
DECLARE(8c069da0); DECLARE(8c06a020); DECLARE(8c067cc0); DECLARE(8c068400);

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
    CHECK(object && OBJECT(object)->owner == 0x1234 && OBJECT(object)->scale.y == 1.0f);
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
    CHECK(object_add_motions(object) && spare_in(MOTIONS) == 4 && MOTION(PART(root)->motion)->owner == 0x1234);

    list_append(SHOWN, object);
    part_free(part_with(object, 5), object);                            /* and the 3 below it */
    CHECK(spare_in(PARTS) == 6 && spare_in(MOTIONS) == 6 && !part_with(object, 3) && !part_with(object, 5));
    object_free(object);
    CHECK(spare_in(PARTS) == 8 && spare_in(MOTIONS) == 8 && spare_in(OBJECTS) == 4);
    CHECK(VIEW(struct list, SHOWN)->count == 0 && VIEW(struct list, USED)->count == 0 && !errors);
}

int main(void) {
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
    printf("PASS %u checks of the port's lists, processes, memory blocks and objects\n", checks);
    return 0;
}
