/* Checks the port against the recompiled game, call by call.
 *
 * A build with this file wraps every routine of the game. When one that is in C is called, ours runs first, in a second
 * copy of main memory with the clock stopped. Then the recompiled one runs in the real memory, and the two are compared:
 * every word of every page that either wrote, the registers the caller keeps, the result, and the cycles taken. The
 * game goes on from the original's work, so checking does not change a run.
 *
 * Not compared: what is thrown away. That is the SH-4's stack below its pointer, the software stack above its top, and
 * those words of the register page that nothing can read before they are written again (tools/port/registers.py).
 *
 *     PORT_CHECK           check, or play: ours instead of the original, for finding which one changes a run
 *     PORT_CHECK_ONLY      addresses with commas: only these are checked
 *     PORT_CHECK_RANDOM    N: before the game starts, call the routines that take plain numbers N times each at random
 *     PORT_CHECK_PROBE     N: every N frames, call some routines on objects of the running game, then put memory back
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "check.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RAM_BYTES   (16u << 20)
#define PAGE        4096u
#define PAGES       (RAM_BYTES / PAGE)
#define REGISTERS   0x2F3000u                      /* the register page, in main memory */
#define SCRATCH     0x8CE00000u                    /* where random input goes; memory is put back afterwards */
#define FRAME       0x8C0664A0u                    /* called once a frame */
enum { GIVEN = 7 };                                /* AR0, AR1, AR2, AR6, R0, R1 and the SH-4's r4 */

enum { OFF, PLAY, CHECK };
static enum { GAME, IN_ORIGINAL, IN_OURS } where;
static uint8_t *twin, ours_wrote[PAGES];
static unsigned long random_rounds, probe_frames, compared, unmarked;
static unsigned reported;

/* ---- memory --------------------------------------------------------------------------------------- */

static uint32_t word_at(const uint8_t *ram, uint32_t offset) {
    uint32_t v;
    memcpy(&v, ram + (offset & (RAM_BYTES - 1u)), 4);
    return v;
}

static void poke(uint32_t address, uint32_t value) {
    uint32_t offset = address & (RAM_BYTES - 1u);
    memcpy(kr_ram + offset, &value, 4);
    kr_ram_pages[offset / PAGE] = 1;
}

/* Brings the second copy up to date with what the game wrote since the last check. */
static void catch_up(void) {
    for (unsigned p = 0; p < PAGES; p++)
        if (kr_ram_pages[p]) memcpy(twin + p * PAGE, kr_ram + p * PAGE, PAGE);
    memset(kr_ram_pages, 0, PAGES);
}

/* A write that did not mark its page would be lost by a rewind: now and then, compare everything. */
static void look_for_unmarked(void) {
    catch_up();
    for (uint32_t o = 0, shown = 0; o < RAM_BYTES; o += 4) {
        if (word_at(kr_ram, o) == word_at(twin, o)) continue;
        unmarked++;
        if (shown++ < 4) fprintf(stderr, "port check: %08x was written without marking its page\n", 0x8C000000u + o);
    }
    memcpy(twin, kr_ram, RAM_BYTES);
}

/* ---- one call -------------------------------------------------------------------------------------- */

static void differs(check_routine *f, const char *what, uint32_t which, uint32_t theirs, uint32_t mine) {
    if (++f->wrong <= 4 && reported++ < 200)
        fprintf(stderr, "port check: %08x %s, call %lu: %s %08x is %08x, ours %08x\n",
                f->address, f->name, f->calls, what, which, theirs, mine);
}

static int within(uint32_t offset, uint32_t low, uint32_t high) { return offset >= low && offset < high; }

static int is_nan(uint32_t v) { return (v & 0x7F800000u) == 0x7F800000u && (v & 0x7FFFFFu); }

/* May this word differ? */
static int thrown_away(const check_routine *f, uint32_t offset, uint32_t theirs, uint32_t mine, uint32_t stack, uint32_t software) {
    uint32_t low = stack > 0x8000u ? stack - 0x8000u : 0;
    if (within(offset, low, stack) || within(offset, software, software + 0x1000u)) return 1;
    if (is_nan(theirs) && is_nan(mine)) return 1;
    /* both point at a local variable of a routine that has returned */
    if (within(theirs << 2 & (RAM_BYTES - 1u), low, stack) && within(mine << 2 & (RAM_BYTES - 1u), low, stack)) return 1;
    if (!within(offset, REGISTERS, REGISTERS + 0x200u)) return 0;
    uint32_t word = (offset - REGISTERS) / 4;
    return !(f->keep[word / 32] >> word % 32 & 1u);
}

static void compare(kr_ctx *c, check_routine *f) {
    catch_up();
    kr_ctx mine = *c;
    uint64_t start = kr_cycles, event = kr_next_event;
    uint32_t stack = c->r[15] & (RAM_BYTES - 1u);
    uint8_t *real = kr_ram;
    if (!stack) stack = RAM_BYTES;

    where = IN_OURS;
    kr_ram = twin;
    kr_next_event = UINT64_MAX;
    f->ours(&mine);
    uint64_t our_time = kr_cycles - start;
    kr_cycles = start;
    kr_next_event = event;
    kr_ram = real;
    memcpy(ours_wrote, kr_ram_pages, PAGES);
    memset(kr_ram_pages, 0, PAGES);

    where = IN_ORIGINAL;
    f->original(c);
    where = GAME;
    if (c->resume || kr_next_event != event) {     /* an interrupt came in between: nothing to compare */
        f->interrupted++;
        for (unsigned p = 0; p < PAGES; p++) kr_ram_pages[p] |= ours_wrote[p];
        return;
    }

    f->compared++;
    uint64_t time = kr_cycles - start;
    if (time > f->longest) f->longest = time;
    if (time != our_time && f->other_time++ < 2)
        fprintf(stderr, "port check: %08x %s takes %llu cycles, ours %llu\n", f->address, f->name,
                (unsigned long long)time, (unsigned long long)our_time);
    uint32_t software = (word_at(kr_ram, REGISTERS + 0xCCu) * 4u + 4u) & (RAM_BYTES - 1u);
    for (unsigned p = 0; p < PAGES; p++) {
        if (!(kr_ram_pages[p] | ours_wrote[p])) continue;
        kr_ram_pages[p] = 1;                       /* whatever differed is copied before the next check */
        if (!memcmp(kr_ram + p * PAGE, twin + p * PAGE, PAGE)) continue;
        for (uint32_t o = p * PAGE; o < (p + 1u) * PAGE; o += 4) {
            uint32_t a = word_at(kr_ram, o), b = word_at(twin, o);
            if (a != b && !thrown_away(f, o, a, b, stack, software)) differs(f, "word", 0x8C000000u + o, a, b);
        }
    }
    for (unsigned r = 8; r < 16; r++)
        if (c->r[r] != mine.r[r]) differs(f, "SH-4 register", r, c->r[r], mine.r[r]);
    for (unsigned r = 12; r < 16; r++)
        if (c->fr[r] != mine.fr[r]) differs(f, "SH-4 float register", r, c->fr[r], mine.fr[r]);
    if (f->returns & 1 && c->r[0] != mine.r[0]) differs(f, "result", 0, c->r[0], mine.r[0]);
    if (f->returns & 2 && c->fr[0] != mine.fr[0]) differs(f, "float result", 0, c->fr[0], mine.fr[0]);
    if (++compared % 200000 == 0) look_for_unmarked();
}

/* ---- calls the game does not make ------------------------------------------------------------------- */

static uint32_t dice(void) {
    static uint32_t seed = 1;
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

static uint32_t random_float(float limit) {
    static const float size[8] = {0.001f, 0.1f, 1.0f, 3.2f, 7.0f, 50.0f, 1000.0f, 30000.0f};
    float f = ((float)(dice() >> 8) / 8388608.0f - 1.0f) * size[dice() & 7u];
    while (f > limit || f < -limit) f /= 30.0f;
    if (!(dice() & 31u)) f = 0.0f;
    if (!(dice() & 63u)) f = 1.0f;
    return kr_f_bits(f);
}

static struct { uint8_t *ram; kr_ctx context; uint64_t cycles, event; } kept;

static void keep_game(const kr_ctx *c) {
    kept.ram = malloc(RAM_BYTES);
    if (!kept.ram) exit(1);
    memcpy(kept.ram, kr_ram, RAM_BYTES);
    kept.context = *c;
    kept.cycles = kr_cycles;
    kept.event = kr_next_event;
    kr_next_event = UINT64_MAX;
}

static void restore_game(kr_ctx *c) {
    memcpy(kr_ram, kept.ram, RAM_BYTES);
    memset(kr_ram_pages, 1, PAGES);
    *c = kept.context;
    kr_cycles = kept.cycles;
}

static void put_game_back(kr_ctx *c) {
    restore_game(c);
    kr_next_event = kept.event;
    free(kept.ram);
}

/* Routines that work on plain numbers: AR0 to AR6 point at vectors of random floats, and R0 to R7 hold some. */
static void try_random(kr_ctx *c) {
    keep_game(c);
    for (uint32_t i = 0; i < check_count; i++) {
        check_routine *f = &check_table[i];
        int angles = f->given && !strcmp(f->given, "angles");
        if (f->mode != CHECK || !f->given || !(angles || !strcmp(f->given, "numbers"))) continue;
        float limit = angles ? 50.0f : 30000.0f;                           /* past that, sines come from outside the table */
        for (unsigned long round = 0; round < random_rounds; round++) {
            *c = kept.context;
            for (uint32_t w = 0; w < 8u * 64u; w++) poke(SCRATCH + 4u * w, random_float(limit));
            for (uint32_t r = 0; r < 8; r++) {
                uint32_t block = dice() & 15u ? r : dice() & 7u;           /* now and then two are the same */
                poke(0x8C2F3104u + 4u * r, ((SCRATCH & 0xFFFFFFu) + block * 256u) >> 2);
                poke(0x8C2F3130u + 4u * r, random_float(30000.0f));
            }
            if (f->address == 0x8C08EE60u) poke(0x8C2F3138u, ((SCRATCH & 0xFFFFFFu) + 0x700u) >> 2);   /* R2 points */
            poke(0x8C2F30CCu, (SCRATCH + 0x10000u) >> 2);
            poke(0x8C2F3074u, 0);
            poke(0x8C2F3128u, dice() & 15u);
            for (unsigned r = 4; r < 8; r++) c->r[r] = dice();
            for (unsigned r = 0; r < 12; r++) c->fr[r] = random_float(30000.0f);
            compare(c, f);
        }
        fprintf(stderr, "port check: %08x %s: %lu calls with random input, %lu differences\n",
                f->address, f->name, f->compared, f->wrong);
        f->compared = 0;
    }
    put_game_back(c);
}

/* A part or an object of the running game, chosen at random. */
static uint32_t arcade_word(uint32_t pointer) { return word_at(kr_ram, pointer << 2); }

static uint32_t some_object(void) {
    static uint32_t objects[2048];
    uint32_t n = 0;
    for (uint32_t list = 0x8C2F716Cu; list <= 0x8C2F7184u; list += 4) {
        uint32_t head = word_at(kr_ram, list);
        for (uint32_t o = head ? arcade_word(head) : 0; o && n < 2048; o = arcade_word(o)) objects[n++] = o;
    }
    return n ? objects[dice() % n] : 0;
}

/* What a letter in the table of check.py stands for. 0: this object has none, so take another. */
static uint32_t what(char letter, uint32_t object, uint32_t part) {
    switch (letter) {
    case 'o': return object;
    case 'p': return part;
    case 'm': return arcade_word(part) ? arcade_word(object + 14u) : 0;    /* its model, if that has more than one piece */
    case 'M': return arcade_word(part + 10u);                              /* the part's motion */
    case 't': return arcade_word(object + 7u);                             /* its table of numbered parts */
    case 'a': return arcade_word(object + 9u);                             /* its animation */
    case 'z': return arcade_word(object + 10u);                            /* the frame it shows */
    case 'k': return dice() & 1u ? arcade_word(object + 12u) : dice() % 40u;    /* its kind, or a number */
    case 'n': return 1u + dice() % 12u;
    case 'l': return arcade_word(0x8C2F716Cu >> 2);                        /* the world's list */
    case 'c': return dice() & 0xFFFFFFu;                                   /* a colour */
    case 'v': return ((SCRATCH & 0xFFFFFFu) + 256u * (dice() & 7u)) >> 2;  /* numbers */
    case 'r': return FRAME;                                                /* a routine */
    default: return 0;
    }
}

static void try_on_objects(kr_ctx *c) {
    static uint32_t candidates[8192], n;
    if (!n)
        for (uint32_t i = 0; i < check_count && n < 8192; i++)
            if (check_table[i].mode == CHECK && check_table[i].given && strlen(check_table[i].given) == GIVEN) candidates[n++] = i;
    if (!n || !some_object()) return;
    keep_game(c);
    for (unsigned round = 0; round < 120; round++) {
        check_routine *f = &check_table[candidates[dice() % n]];
        restore_game(c);
        uint32_t object = some_object(), part = arcade_word(object + 6u);
        if (!part || !arcade_word(object + 7u)) continue;                  /* it has parts, and numbers for them */
        for (unsigned down = dice() % 6u; down && arcade_word(part); down--) {
            part = arcade_word(part);
            for (unsigned along = dice() % 4u; along && arcade_word(part + 4u); along--) part = arcade_word(part + 4u);
        }
        static const uint32_t where_to[GIVEN] = {0x8C2F3104u, 0x8C2F3108u, 0x8C2F310Cu, 0x8C2F311Cu, 0x8C2F3130u, 0x8C2F3134u, 0};
        for (uint32_t w = 0; w < 8u * 64u; w++) poke(SCRATCH + 4u * w, random_float(2000.0f));
        poke(0x8C2F3074u, 0);
        int complete = 1;
        for (unsigned i = 0; i < GIVEN; i++) {
            uint32_t value = f->given[i] == '.' ? 0 : what(f->given[i], object, part);
            if (f->given[i] == '.') continue;
            if (!value && !strchr("zk", f->given[i])) complete = 0;
            if (where_to[i]) poke(where_to[i], value);
            else c->r[4] = value;
        }
        for (unsigned r = 4; r < 8; r++) c->fr[r] = random_float(2000.0f);
        if (complete) compare(c, f);
    }
    put_game_back(c);
}

/* ---- the game's calls -------------------------------------------------------------------------------- */

void check_enter(kr_ctx *c, check_routine *f) {
    static int started;
    if (!started) {
        started = 1;
        memset(kr_ram_pages, 1, PAGES);
        if (random_rounds) try_random(c);
    }
    f->calls++;
    if (where == GAME && probe_frames && f->address == FRAME) {
        static unsigned long frames;
        if (++frames % probe_frames == 0) try_on_objects(c);
    }
    if (where == IN_ORIGINAL || !f->ours || f->mode == OFF) f->original(c);
    else if (where == IN_OURS || f->mode == PLAY) f->ours(c);
    else compare(c, f);
}

static unsigned long number(const char *name) {
    const char *text = getenv(name);
    return text ? strtoul(text, NULL, 0) : 0;
}

__attribute__((constructor)) static void set_up(void) {
    const char *how = getenv("PORT_CHECK"), *only = getenv("PORT_CHECK_ONLY");
    if (!how) return;
    random_rounds = number("PORT_CHECK_RANDOM");
    probe_frames = number("PORT_CHECK_PROBE");
    twin = calloc(1, RAM_BYTES);
    if (!twin) exit(1);
    for (uint32_t i = 0; i < check_count; i++) {
        char address[16];
        snprintf(address, sizeof address, "%08x", check_table[i].address);
        if (!check_table[i].ours || (only && *only && !strstr(only, address))) continue;
        check_table[i].mode = strcmp(how, "check") ? PLAY : CHECK;
    }
}

/* One line for each routine in C, for tools/port/check.py to add up. */
static void report(void) {
    if (!twin) return;
    for (uint32_t i = 0; i < check_count; i++) {
        const check_routine *f = &check_table[i];
        if (f->ours) fprintf(stderr, "port check total: %08x %s %lu %lu %lu %lu %lu %llu\n", f->address, f->name, f->calls,
                             f->compared, f->interrupted, f->wrong, f->other_time, (unsigned long long)f->longest);
    }
    fprintf(stderr, "port check unmarked: %lu\n", unmarked);
}

/* The headless runner leaves with _Exit, which skips atexit: the linker sends it here first. */
void __real__Exit(int status) __attribute__((noreturn));
void __wrap__Exit(int status) __attribute__((noreturn));
void __wrap__Exit(int status) {
    report();
    fflush(stderr);
    __real__Exit(status);
}
