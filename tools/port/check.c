/* Checks the port against the recompiled game, call by call.
 *
 * A build with this file wraps every routine of the game. When one that is in C is called, the recompiled one runs first.
 * Then ours runs on a copy of main memory as it was before, with the clock put back, and the two are compared: every word
 * of every page that either wrote, the registers the caller keeps, the result, and the cycles taken. The game goes on from
 * the original's work, so checking does not change a run. If the recompiled one calls others that are in C, those are
 * checked on the way in the same manner, each depth with a copy of memory of its own.
 *
 * The console's libraries talk to the hardware, so what they do cannot be done twice. A routine of the game that calls
 * them only runs for the original. What it changed is noted down, and when ours calls it too it gets the same.
 *
 * Not compared: what is thrown away. That is the SH-4's stack below its pointer, the software stack above its top, and
 * those words of the register page that nothing can read before they are written again (tools/port/registers.py).
 *
 *     PORT_CHECK           check, or play: ours instead of the original, for finding which one changes a run
 *     PORT_CHECK_ONLY      addresses with commas: only these are checked
 *     PORT_CHECK_RANDOM    N: before the game starts, call the routines that take plain numbers N times each at random
 *     PORT_CHECK_PROBE     N: every N frames, call some routines on objects of the running game, then put memory back
 *     PORT_CHECK_MOVES     N: in a fight, make a fighter do one move after the other that no case reaches, for N frames of
 *                          the game's logic each, then put memory back. The hardware takes no part in it.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "check.h"

#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

extern uint64_t mkg_port_went_on;                  /* port/mkg_port.h */

#define RAM_BYTES   (16u << 20)
#define PAGE        4096u
#define PAGES       (RAM_BYTES / PAGE)
#define REGISTERS   0x2F3000u                      /* the register page, in main memory */
#define SCRATCH     0x8CE00000u                    /* where random input goes; memory is put back afterwards */
#define FRAME       0x8C0664A0u                    /* called once a frame */
#define GAME_TICK   0x8C088AE0u                    /* one frame of the game's logic, without drawing it */

enum { OFF, PLAY, CHECK };
enum { DEPTHS = 24 };                              /* routines being checked inside one another */
static struct depth {
    uint8_t *twin;                                 /* the copy of memory */
    uint8_t stale[PAGES];                          /* what the game wrote since that was last brought up to date */
    uint8_t ours[PAGES], theirs[PAGES];            /* what each of the two wrote */
} depths[DEPTHS + 1];                              /* the last is for calls to libraries only */
static unsigned depth, deepest = DEPTHS;
static check_routine *in_ours;                     /* the one whose C is running, or 0 */
static int checking;
static unsigned long random_rounds, probe_frames, move_frames, compared, unmarked;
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

/* The pages the game marked since the last time: every copy is behind there, and each routine being checked wrote them. */
static uint8_t changed[PAGES];                     /* since keep_game */
static void note_pages(void) {
    for (unsigned p = 0; p < PAGES; p += 8) {
        uint64_t eight;
        memcpy(&eight, kr_ram_pages + p, 8);
        if (!eight) continue;
        for (unsigned q = p; q < p + 8; q++) {
            if (!kr_ram_pages[q]) continue;
            changed[q] = 1;
            for (unsigned d = 0; d <= DEPTHS; d++) depths[d].stale[q] = 1;
            for (unsigned d = 0; d < depth && d <= DEPTHS; d++) depths[d].theirs[q] = 1;
        }
    }
    memset(kr_ram_pages, 0, PAGES);
}

/* Brings the copy for this depth up to date. */
static uint8_t *catch_up(struct depth *d) {
    note_pages();
    if (!d->twin) {
        d->twin = calloc(1, RAM_BYTES);
        if (!d->twin) exit(1);
        memset(d->stale, 1, PAGES);
    }
    for (unsigned p = 0; p < PAGES; p++)
        if (d->stale[p]) memcpy(d->twin + p * PAGE, kr_ram + p * PAGE, PAGE);
    memset(d->stale, 0, PAGES);
    return d->twin;
}

/* A write that did not mark its page would be lost by a rewind: now and then, compare everything. */
static void look_for_unmarked(struct depth *d) {
    uint8_t *twin = catch_up(d);
    for (uint32_t o = 0, shown = 0; o < RAM_BYTES; o += 4) {
        if (word_at(kr_ram, o) == word_at(twin, o)) continue;
        unmarked++;
        if (shown++ < 4) fprintf(stderr, "port check: %08x was written without marking its page\n", 0x8C000000u + o);
    }
    memcpy(twin, kr_ram, RAM_BYTES);
}

/* ---- calls that leave the game ----------------------------------------------------------------------- */

enum { CALLS_OUT = 4096, CHANGES = 1 << 20 };
static struct call_out {
    const check_routine *f;
    uint32_t given[8], r0, fr0;
    unsigned first, last;                          /* what it changed */
    uint64_t cycles;
} calls_out[CALLS_OUT];
static struct change { uint32_t offset, value; } changes[CHANGES];
static unsigned call_out_count, change_count, next_call_out;
static int trying;                                 /* a call the game did not make: the libraries must not hear of it */
static int moving;                                 /* and it can be left */
static int simulating;                             /* a move is on trial, with the frames after it */
static sigjmp_buf out;

static void differs(check_routine *f, const char *what, uint32_t which, uint32_t theirs, uint32_t mine);
static void run_original(kr_ctx *c, const check_routine *f, struct depth *d);

static void note_call_out(kr_ctx *c, const check_routine *f) {
    struct depth *d = &depths[depth];
    const uint8_t *before = catch_up(d);
    struct call_out now = {.f = f, .first = change_count};
    for (unsigned i = 0; i < 8; i++) now.given[i] = i < 4 ? c->r[4 + i] : c->fr[i];
    if (trying) {
        now.last = change_count;
        c->r[0] = c->fr[0] = 0;
        if (call_out_count < CALLS_OUT) calls_out[call_out_count++] = now;
        return;
    }
    unsigned count = call_out_count;               /* others it calls in turn are part of this one */
    uint64_t start = kr_cycles;
    run_original(c, f, d);
    if (c->resume) return;                         /* interrupted: whoever waits for it is not compared */
    change_count = now.first;
    for (unsigned p = 0; p < PAGES; p++) {
        if (!d->theirs[p] || !memcmp(kr_ram + p * PAGE, before + p * PAGE, PAGE)) continue;
        for (uint32_t o = p * PAGE; o < (p + 1u) * PAGE; o += 4)
            if (word_at(kr_ram, o) != word_at(before, o) && change_count < CHANGES)
                changes[change_count++] = (struct change){o, word_at(kr_ram, o)};
    }
    now.last = change_count;
    now.r0 = c->r[0];
    now.fr0 = c->fr[0];
    now.cycles = kr_cycles - start;
    call_out_count = count;
    if (call_out_count < CALLS_OUT) calls_out[call_out_count++] = now;
}

/* Ours calls it: it gets what the original's call did. */
static void repeat_call_out(kr_ctx *c, const check_routine *f) {
    if (next_call_out >= call_out_count || calls_out[next_call_out].f != f) {
        differs(in_ours, "calls out", next_call_out, next_call_out < call_out_count ? calls_out[next_call_out].f->address : 0,
                f->address);
        return;
    }
    const struct call_out *then = &calls_out[next_call_out++];
    for (unsigned i = 0; i < 8; i++) {
        uint32_t now = i < 4 ? c->r[4 + i] : c->fr[i];
        if (f->arguments >> i & 1u && now != then->given[i]) differs(in_ours, "argument to", f->address, then->given[i], now);
    }
    for (unsigned i = then->first; i < then->last; i++) poke(changes[i].offset, changes[i].value);
    c->r[0] = then->r0;
    c->fr[0] = then->fr0;
    kr_cycles += then->cycles;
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

/* Runs the original and notes the pages it writes. */
static void run_original(kr_ctx *c, const check_routine *f, struct depth *d) {
    memset(d->theirs, 0, PAGES);
    depth++;
    f->original(c);
    note_pages();
    depth--;
}

/* What a routine was called with, for the notes on it. */
struct entry { uint32_t r4, r5, r6, r7, r15, ar[8], r[8]; };
static struct entry entry_of(const kr_ctx *c) {
    struct entry e = {.r4 = c->r[4], .r5 = c->r[5], .r6 = c->r[6], .r7 = c->r[7], .r15 = c->r[15]};
    memcpy(e.ar, kr_ram + REGISTERS + 0x104u, sizeof e.ar);
    memcpy(e.r, kr_ram + REGISTERS + 0x130u, sizeof e.r);
    return e;
}
static void note_entry(const check_routine *f, const struct entry *e) {
    fprintf(stderr, "port check with: %08x %s: r4 %08x r5 %08x r6 %08x r7 %08x r15 %08x, AR0..7", f->address,
            trying ? "on trial" : "in the game", e->r4, e->r5, e->r6, e->r7, e->r15);
    for (unsigned i = 0; i < 8; i++) fprintf(stderr, " %x", e->ar[i]);
    fprintf(stderr, ", R0..7");
    for (unsigned i = 0; i < 8; i++) fprintf(stderr, " %x", e->r[i]);
    fprintf(stderr, "\n");
}

static void compare(kr_ctx *c, check_routine *f) {
    struct depth *d = &depths[depth];
    uint8_t *twin = catch_up(d), *real = kr_ram;
    const struct entry entry = entry_of(c);
    unsigned long wrong = f->wrong + f->other_time;
    kr_ctx mine = *c;
    uint64_t start = kr_cycles, event = kr_next_event;
    uint32_t stack = c->r[15] & (RAM_BYTES - 1u);
    if (!stack) stack = RAM_BYTES;
    if (!depth) call_out_count = change_count = 0;
    unsigned first_call_out = call_out_count;

    run_original(c, f, d);
    if (c->resume || kr_next_event != event) {     /* an interrupt came in between: nothing to compare */
        f->interrupted++;
        return;
    }
    if (moving && d->theirs[0] && memcmp(kr_ram, twin, PAGE)) siglongjmp(out, 1);  /* it wrote where a null pointer leads */
    uint64_t end = kr_cycles, time = end - start;

    in_ours = f;
    next_call_out = first_call_out;
    kr_ram = twin;
    kr_cycles = start;
    kr_next_event = UINT64_MAX;
    mkg_port_went_on = 0;
    f->ours(&mine);
    uint64_t our_time = kr_cycles - start, own_time = mkg_port_went_on ? mkg_port_went_on - start : our_time;
    kr_cycles = end;
    kr_next_event = event;
    kr_ram = real;
    in_ours = 0;
    memcpy(d->ours, kr_ram_pages, PAGES);
    memset(kr_ram_pages, 0, PAGES);
    for (unsigned p = 0; p < PAGES; p++) d->stale[p] |= d->ours[p];
    if (next_call_out != call_out_count) differs(f, "calls to libraries, after", next_call_out - first_call_out,
                                                 call_out_count - first_call_out, next_call_out - first_call_out);

    f->compared++;
    if (own_time > f->longest && (simulating || !moving)) f->longest = own_time;
    if (time != our_time && f->other_time++ < 2)
        fprintf(stderr, "port check: %08x %s takes %llu cycles, ours %llu\n", f->address, f->name,
                (unsigned long long)time, (unsigned long long)our_time);
    uint32_t software = (word_at(kr_ram, REGISTERS + 0xCCu) * 4u + 4u) & (RAM_BYTES - 1u);
    for (unsigned p = 0; p < PAGES; p++) {
        if (!(d->theirs[p] | d->ours[p]) || !memcmp(kr_ram + p * PAGE, twin + p * PAGE, PAGE)) continue;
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
    if (f->wrong + f->other_time != wrong && f->noted++ < 4) note_entry(f, &entry);
    if (++compared % 200000 == 0) look_for_unmarked(d);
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

/* What is tried may never end, or call something that is not there. Then it is left where it is. */
static uint8_t *real_ram;
static void leave_it(int number) {
    if (!moving) {
        signal(number, SIG_DFL);
        raise(number);
        return;
    }
    siglongjmp(out, 1);
}
static void be_ready_to_leave(void) {
    static char stack[1 << 16];                    /* its own: the other may be used up */
    static int ready;
    if (ready) return;
    ready = 1;
    sigaltstack(&(stack_t){.ss_sp = stack, .ss_size = sizeof stack}, NULL);
    struct sigaction how = {.sa_handler = leave_it, .sa_flags = SA_ONSTACK | SA_NODEFER};
    sigaction(SIGALRM, &how, NULL);
    sigaction(SIGSEGV, &how, NULL);
}
static void is_left(void) {
    kr_ram = real_ram;
    depth = 0;
    in_ours = 0;
}
#define TRY_IT(seconds) (be_ready_to_leave(), real_ram = kr_ram, !sigsetjmp(out, 1) && (moving = 1, alarm(seconds), 1))
static void tried(void) {
    alarm(0);
    moving = 0;
}

static struct { uint8_t *ram; kr_ctx context; uint64_t cycles, event; } kept;

static void keep_game(const kr_ctx *c) {
    kept.ram = malloc(RAM_BYTES);
    if (!kept.ram) exit(1);
    memcpy(kept.ram, kr_ram, RAM_BYTES);
    note_pages();
    memset(changed, 0, PAGES);
    kept.context = *c;
    kept.cycles = kr_cycles;
    kept.event = kr_next_event;
    kr_next_event = UINT64_MAX;
}

static void restore_game(kr_ctx *c) {
    note_pages();
    for (unsigned p = 0; p < PAGES; p++) {
        if (!changed[p]) continue;
        memcpy(kr_ram + p * PAGE, kept.ram + p * PAGE, PAGE);
        for (unsigned d = 0; d <= DEPTHS; d++) depths[d].stale[p] = 1;
        changed[p] = 0;
    }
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
    deepest = 1;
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
    deepest = DEPTHS;
    put_game_back(c);
}

/* A part or an object of the running game, chosen at random. */
static uint32_t arcade_word(uint32_t pointer) { return word_at(kr_ram, pointer << 2); }
enum { POOLS = 0x2F7164u, POOLS_END = 0x2F719Cu };     /* where the game keeps the addresses of its lists and stores */
static int one_of(uint32_t pointer, uint32_t pool, uint32_t count, uint32_t words) {
    uint32_t at = pointer - word_at(kr_ram, pool);
    return at < count * words && at % words == 0;
}
static int is_object(uint32_t pointer) { return one_of(pointer, POOLS, 200, 33); }
static int is_part(uint32_t pointer) { return one_of(pointer, 0x2F718Cu, 450, 19); }
static int lists_are_whole(void) {                 /* are there only objects on the lists of objects? */
    for (uint32_t list = 0x8C2F716Cu; list <= 0x8C2F7188u; list += 4) {
        uint32_t head = word_at(kr_ram, list), link = head ? arcade_word(head + 2u) : 0, n = 0;
        for (uint32_t o = head ? arcade_word(head) : 0; o; o = arcade_word(o + link))
            if (!is_object(o) || ++n > 200) return 0;
    }
    return 1;
}

static uint32_t some_object(void) {
    static uint32_t objects[2048];
    uint32_t n = 0;
    for (uint32_t list = 0x8C2F716Cu; list <= 0x8C2F7184u; list += 4) {
        uint32_t head = word_at(kr_ram, list);
        for (uint32_t o = head ? arcade_word(head) : 0; o && n < 2048; o = arcade_word(o)) objects[n++] = o;
    }
    return n ? objects[dice() % n] : 0;
}

/* One of the 22 weapons: a list of what each is. Its first word is the kind of the object. */
static uint32_t a_weapon(void) { return word_at(kr_ram, 0x8C32F328u + 4u * (dice() % 22u)); }

/* The process in AR7 is in a script: a routine to call, where to go on if it sets carry, and the rest of the script. */
static uint32_t a_script(void) {
    uint32_t process = word_at(kr_ram, 0x8C2F3120u) << 2, whole = 0x8C329540u;         /* the one of a hard fall */
    poke(SCRATCH, 0x8C0E53C0u);
    poke(SCRATCH + 4u, (whole & 0xFFFFFFu) >> 2);
    for (unsigned w = 0; w < 16; w++) poke(SCRATCH + 8u + 4u * w, word_at(kr_ram, whole + 4u * w));
    poke(process + 0x48u, (SCRATCH & 0xFFFFFFu) >> 2);
    return 1;
}

/* Words that stand behind a call, with the arcade's stack pointing at them: an animation and its first picture. */
static uint32_t words_behind(uint32_t animation) {
    uint32_t top = word_at(kr_ram, 0x8C2F30CCu) + 1u;
    poke(SCRATCH, animation);
    poke(SCRATCH + 4u, 0);
    poke(top << 2, (SCRATCH & 0xFFFFFFu) >> 2);
    poke(0x8C2F30CCu, top);
    poke((word_at(kr_ram, 0x8C2F3120u) << 2) + 0x84u, 0);                              /* the process has only begun */
    return animation;
}

/* What a letter in the table of check.py stands for. 0: this object has none, so take another. */
static uint32_t what(char letter, uint32_t object, uint32_t part) {
    static uint32_t side;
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
    case 'f': return word_at(kr_ram, 0x8C316304u + (side = dice() & 4u));  /* a fighter's process */
    case 'g': return word_at(kr_ram, 0x8C3162F4u + side);                  /* and that fighter */
    case 'x': return arcade_word(word_at(kr_ram, 0x8C3162F4u + side) + 9u);     /* and what he is showing */
    case 'w': return a_weapon();
    case 'W': poke((object + 12u) << 2, arcade_word(a_weapon())); return object;       /* an object, now a weapon */
    case 's': return a_script();
    case 'i': return words_behind(arcade_word(word_at(kr_ram, 0x8C3162F4u + side) + 9u));
    case 'b': return dice() & 1u;
    default: return (uint32_t)(letter - '0');
    }
}

/* Fills the registers as the table says: "AR0=o R1=n r4=c". False if this object does not have all of it. */
static int fill_registers(kr_ctx *c, const char *given, uint32_t object, uint32_t part) {
    for (; *given; given += strcspn(given, " "), given += *given == ' ') {
        const char *is = strchr(given, '=');
        unsigned n = (unsigned)(is[-1] - '0');
        uint32_t value = what(is[1], object, part);
        if (!value && !strchr("zkb0", is[1])) return 0;
        if (*given == 'r') c->r[n] = value;
        else if (*given == '8') poke((uint32_t)strtoul(given, NULL, 16), value);
        else poke((*given == 'A' ? 0x8C2F3104u : 0x8C2F3130u) + 4u * n, value);
    }
    return 1;
}

/* A routine for which the table says nothing, and which nothing has called: with a fighter, his process at any of its
 * first steps, and numbers. That may be nonsense for it. Then both do the same nonsense, or it is left. */
#define ANYTHING "AR7=f AR6=g AR5=x AR4=o R0=n R1=n R2=n R4=n R5=n"
enum { ENOUGH = 6, TOO_OFTEN = 60 };               /* calls of such a one, and tries */
#define WAIT_FOREVER 0x8C0A5700u

static int is_done(const check_routine *f) { return !f->given && (f->compared >= ENOUGH || f->tried >= TOO_OFTEN); }
static check_routine *choose(void) {
    static uint32_t candidates[8192], n;
    if (!n)
        for (uint32_t i = 0; i < check_count && n < 8192; i++) {
            const char *given = check_table[i].given;
            if (check_table[i].mode == CHECK && !(given && (*given == 'n' || *given == 'a'))) candidates[n++] = i;
        }
    if (!n) return 0;
    check_routine *f = &check_table[candidates[dice() % n]];
    for (unsigned again = 0; is_done(f) && again < 5000; again++) f = &check_table[candidates[dice() % n]];
    return f;
}
static void prepare(kr_ctx *c) {                   /* who goes back, in either way, waits */
    for (unsigned r = 4; r < 8; r++) c->r[r] = SCRATCH + 64u * r;
    uint32_t process = word_at(kr_ram, 0x8C2F3120u) << 2, top = word_at(kr_ram, 0x8C2F30CCu);
    poke(process + 0x84u, dice() % 4u);            /* its step */
    poke(process + 0x88u, WAIT_FOREVER & 0xFFFFFFu);
    poke(process + 0x04u, ((process & 0xFFFFFFu) + 0x8Cu) >> 2);
    poke((top + 1u) << 2, WAIT_FOREVER);
    poke(0x8C2F30CCu, top + 1u);
    poke(0x8C2F3148u, random_float(2.0f));         /* R6 and R7 mostly hold floats */
    poke(0x8C2F314Cu, random_float(2.0f));
}

static void try_on_objects(kr_ctx *c) {
    if (!choose() || !some_object()) return;
    keep_game(c);
    trying = 1;
    for (unsigned round = 0; round < 600; round++) {
        check_routine *const f = choose();
        restore_game(c);
        uint32_t object = some_object(), part = arcade_word(object + 6u);
        if (!is_object(object) || !is_part(part) || !arcade_word(object + 7u)) continue;   /* with numbers for its parts */
        for (unsigned down = dice() % 6u; down && is_part(arcade_word(part)); down--) {
            part = arcade_word(part);
            for (unsigned along = dice() % 4u; along && is_part(arcade_word(part + 4u)); along--) part = arcade_word(part + 4u);
        }
        for (uint32_t w = 0; w < 8u * 64u; w++) poke(SCRATCH + 4u * w, random_float(2000.0f));
        poke(0x8C2F3074u, 0);
        for (unsigned r = 4; r < 8; r++) c->fr[r] = random_float(2000.0f);
        if (!fill_registers(c, f->given ? f->given : ANYTHING, object, part)) continue;
        if (!f->given) prepare(c);
        f->tried++;
        if (TRY_IT(3)) compare(c, f);
        else is_left();
        tried();
    }
    trying = 0;
    put_game_back(c);
}

/* ---- moves that no case reaches ------------------------------------------------------------------------ */

/* The game's lists of moves, as pointers of the arcade's, and the bits that say which one a move is from. The last list
 * is what a fighter does when he is hit. Then there are the routines that begin a script. */
static const struct { uint32_t list, bits, count; } move_lists[] = {
    {0xC9D7Cu, 1, 89}, {0xCBECBu, 2, 42}, {0xCA420u, 4, 44}, {0xC9DD5u, 8, 5}, {0xC762Cu, 32, 8}, {0xCABC6u, 0, 216}};
#define DO_MOVE 0x8C0E5680u
static struct { uint32_t routine, move; } moves[4096];
static unsigned long move_count, next_move, moves_left;

static void collect_moves(void) {
    for (unsigned i = 0; i < sizeof move_lists / sizeof move_lists[0]; i++)
        for (uint32_t n = 0; n < move_lists[i].count; n++) {
            uint32_t routine = arcade_word(move_lists[i].list + n), bits = move_lists[i].bits;
            if (routine < 0x8C05D6A0u || routine >= 0x8C16E76Cu) continue;
            moves[move_count].routine = bits ? DO_MOVE : routine;
            moves[move_count++].move = bits ? bits << 16 | n : 0;
        }
    for (uint32_t i = 0; i < check_count && move_count < 4096; i++)
        if (check_table[i].begins) moves[move_count++].routine = check_table[i].address;
}

/* A fighter begins a move, and the game goes on from there for a while. */
static void try_a_move(kr_ctx *c, unsigned long number) {
    if (!move_count) collect_moves();
    uint32_t side = (number / move_count + number) & 1u;
    uint32_t routine = moves[number % move_count].routine, move = moves[number % move_count].move;
    keep_game(c);
    trying = 1;
    uint32_t process = word_at(kr_ram, 0x8C316304u + 4 * side) << 2;
    uint32_t fighter = word_at(kr_ram, 0x8C3162F4u + 4 * side) << 2, other = word_at(kr_ram, 0x8C3162F8u - 4 * side) << 2;
    if (dice() & 3u) {                             /* mostly near enough to hit */
        float near = 0.3f + (float)(dice() % 100u) / 60.0f;
        poke(other + 0x54u, kr_f_bits(kr_bits_f(word_at(kr_ram, fighter + 0x54u)) + near));
        poke(other + 0x5Cu, word_at(kr_ram, fighter + 0x5Cu));
    }
    if (!(dice() & 3u)) poke(process + 0x30u, a_weapon());
    poke(process + 0x14u, move);
    poke(process + 0x08u, routine);
    poke(process + 0x204u, routine);
    poke(process + 0x84u, 0);
    poke(process + 0x10u, 1);
    poke(process + 0x208u, (word_at(kr_ram, process + 0x208u) & 0xFFFF0000u) | 1u);
    poke(process + 0x04u, (process & 0xFFFFFFu) / 4u + 0x88u / 4u);
    if (getenv("PORT_CHECK_NAMES")) fprintf(stderr, "port check move: %lu %08x %x side %u\n", number, routine, move, side);
    simulating = 1;
    if (TRY_IT(20)) {
        for (unsigned long frame = 0; frame < move_frames; frame++) {
            if (frame % 6 == 0) {                  /* the players press something: a 0 is a button that is down */
                poke(0x8C2F3078u, 0xFFFFu & ~(dice() & dice()));
                poke(0x8C2F307Cu, 0xFFFFu & ~(dice() & dice() & dice()));
            }
            c->r[4] = 0;
            kr_call(c, GAME_TICK);
        }
    } else {
        is_left();
        moves_left++;
    }
    simulating = 0;
    tried();
    trying = 0;
    put_game_back(c);
}

/* ---- the game's calls -------------------------------------------------------------------------------- */

/* What makes no sense where it is tried can overwrite anything. Then it is chance which of two writes comes first. So on
 * trial a routine is only compared while AR0 can be a pointer, and in a move also while the fighter is an object and the
 * lists of objects are where they were. */
static int makes_no_sense(void) {
    if (!moving) return 0;
    uint32_t ar0 = word_at(kr_ram, 0x8C2F3104u), top = ar0 >> 24;
    if (top && top != 0x8Cu && top != 0xE3u && top != 0xFFu) return 1;
    return simulating && (within(ar0 << 2, REGISTERS, REGISTERS + 0x200u) || !is_object(word_at(kr_ram, 0x8C2F311Cu)) ||
                          memcmp(kr_ram + POOLS, kept.ram + POOLS, POOLS_END - POOLS));
}

void check_enter(kr_ctx *c, check_routine *f) {
    static int started;
    if (moving && c->r[15] < kept.context.r[15] - 0x8000u) siglongjmp(out, 1);         /* calls without end */
    if (simulating && f->address == FRAME && !lists_are_whole()) siglongjmp(out, 1);
    if (!started) {
        started = 1;
        memset(kr_ram_pages, 1, PAGES);
        if (random_rounds) try_random(c);
    }
    if (!in_ours) f->calls++;
    if (!depth && !in_ours && !trying && probe_frames && f->address == FRAME) {
        static unsigned long frames;
        if (++frames % probe_frames == 0) try_on_objects(c);
    }
    if (!depth && !in_ours && !trying && move_frames && f->address == GAME_TICK && word_at(kr_ram, 0x8C31631Cu) == 4 &&
        word_at(kr_ram, 0x8C316304u) && word_at(kr_ram, 0x8C316308u)) {
        static unsigned long frames;
        if (++frames % 4 == 0) try_a_move(c, next_move++);
    }
    if (trying && !depth && !in_ours && f->leaves) {           /* no library hears of it */
        c->r[0] = c->fr[0] = 0;
        return;
    }
    if (f->mode == PLAY || (f->mode == CHECK && in_ours)) f->ours(c);
    else if (f->mode == CHECK && depth < deepest && !makes_no_sense()) compare(c, f);
    else if (f->leaves && in_ours) repeat_call_out(c, f);
    else if (f->leaves && depth && depth <= deepest) note_call_out(c, f);
    else f->original(c);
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
    move_frames = number("PORT_CHECK_MOVES");
    next_move = number("PORT_CHECK_FIRST_MOVE");
    checking = 1;
    for (uint32_t i = 0; i < check_count; i++) {
        char address[16];
        snprintf(address, sizeof address, "%08x", check_table[i].address);
        if (!check_table[i].ours || (only && *only && !strstr(only, address))) continue;
        check_table[i].mode = strcmp(how, "check") ? PLAY : CHECK;
    }
}

/* One line for each routine in C, for tools/port/check.py to add up. */
static void report(void) {
    if (!checking) return;
    for (uint32_t i = 0; i < check_count; i++) {
        const check_routine *f = &check_table[i];
        if (f->ours) fprintf(stderr, "port check total: %08x %s %lu %lu %lu %lu %lu %llu\n", f->address, f->name, f->calls,
                             f->compared, f->interrupted, f->wrong, f->other_time, (unsigned long long)f->longest);
    }
    fprintf(stderr, "port check unmarked: %lu\n", unmarked);
    if (move_frames) fprintf(stderr, "port check moves: up to %lu of %lu, %lu left\n", next_move, move_count, moves_left);
}

/* The headless runner leaves with _Exit, which skips atexit: the linker sends it here first. */
void __real__Exit(int status) __attribute__((noreturn));
void __wrap__Exit(int status) __attribute__((noreturn));
void __wrap__Exit(int status) {
    if (moving) siglongjmp(out, 1);
    report();
    fflush(stderr);
    __real__Exit(status);
}
