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
#include "kr/kr_state.h"

#include <fenv.h>
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

extern uint64_t mkg_port_went_on;                  /* port/mkg_port.h */

#define RAM_BYTES   (16u << 20)
#define PAGE        4096u
#define PAGES       (RAM_BYTES / PAGE)
#define REGISTERS   0x2F3000u                      /* the register page, in main memory */
#define SCRATCH     0x8CE00000u                    /* where random input goes; memory is put back afterwards */
#define STEP        0x8C166B00u                    /* outer call before the scheduler and drawing */
#define FRAME       0x8C0664A0u                    /* called once a frame */
#define GAME_TICK   0x8C088AE0u                    /* one frame of the game's logic, without drawing it */
#define LIST_EACH   0x8C06B680u                    /* calls a routine for each in a list */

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
static unsigned long game_steps;
static kr_ctx *game_context;
static uint32_t saved_spc;
static unsigned long object_tries, object_done, move_tries, move_done;
static unsigned reported;

/* ---- memory --------------------------------------------------------------------------------------- */

static uint32_t word_at(const uint8_t *ram, uint32_t offset) {
    uint32_t v;
    memcpy(&v, ram + (offset & (RAM_BYTES - 1u)), 4);
    return v;
}

static struct change { uint32_t offset, value; } pokes[4096];      /* what a trial began with */
static unsigned poke_count, plain_pokes;           /* those after the plain ones are other values, see try_out */
static int noting_pokes;

static void poke(uint32_t address, uint32_t value) {
    uint32_t offset = address & (RAM_BYTES - 1u);
    if (noting_pokes && poke_count < sizeof pokes / sizeof pokes[0]) pokes[poke_count++] = (struct change){offset, value};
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

/* A headless finisher resumes at the first safe point, after we may
 * already have compared startup routines. Loading replaces all RAM at
 * once, bypassing the per-store marks. Discard every old comparison
 * image before the first call at the restored point. */
int __real_kr_state_load(kr_ctx *, const uint8_t *, size_t);
int __wrap_kr_state_load(kr_ctx *c, const uint8_t *data, size_t size) {
    if (!__real_kr_state_load(c, data, size)) return 0;
    for (unsigned i = 0; i <= DEPTHS; ++i)
        memset(depths[i].stale, 1, PAGES);
    memset(changed, 1, PAGES);
    return 1;
}

/* Brings the copy for this depth up to date. */
static uint8_t *catch_up(struct depth *d) {
    note_pages();
    if (!d->twin) {
        d->twin = calloc(1, RAM_BYTES + PAGE);     /* one page more: see compare */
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

/* ---- what of the originals ran ------------------------------------------------------------------------- */

/* Each stretch of recompiled code without a jump asks for its place in here, and so does each jump that is taken
 * (mark_blocks in check.py). They call check_see while that is 0. It becomes 1 once the stretch has run in a comparison.
 * Routines that are not compared have a 2. */
#define GAME_START  0x8C05D6A0u
#define GAME_END    0x8C16E76Cu
uint8_t check_seen[GAME_END - GAME_START];
void check_see(uint32_t place);
static uint32_t fresh[GAME_END - GAME_START];      /* the ones since the outermost comparison began: it may come to nothing */
static unsigned fresh_count;
static int comparing;                              /* the original that runs is being compared */
void check_see(uint32_t place) {
    if (!comparing) return;
    check_seen[place] = 1;
    fresh[fresh_count++] = place;
}
static void forget_seen(unsigned from) {
    while (fresh_count > from) check_seen[fresh[--fresh_count]] = 0;
}

/* ---- calls that leave the game ----------------------------------------------------------------------- */

enum { CALLS_OUT = 1 << 17, CHANGES = 1 << 22 };   /* reading a model asks thousands of times whether it is there */
static struct call_out {
    const check_routine *f;
    uint32_t given[8], r0, fr0;
    uint32_t spoiled, fr[4];                       /* fr12 to fr15, a bit for each that it did not put back */
    unsigned first, last;                          /* what it changed */
    uint64_t cycles;
} calls_out[CALLS_OUT];
static struct change changes[CHANGES];
static unsigned call_out_count, change_count, next_call_out;
static int no_room;                                /* for all of them: then there is nothing to compare */
static int trying;                                 /* a call the game did not make: the libraries must not hear of it */
int check_on_trial;                                /* and it can be left */
static int simulating;                             /* a move is on trial, with the frames after it */
enum { FINDS_PLACES = 0x8C166D40 };                /* the code that finds where parts are, */
static int finding_places;                         /* and that it is at work */
static sigjmp_buf out;

/* Unmasking interrupts can bring kr_next_event forward even while a
 * synthetic call has disabled the clock. Running that event would advance
 * display, timer and input state outside our RAM copy. Leave the trial
 * before it consumes an event the real game is waiting for. */
static int trial_event(void) {
    if (check_on_trial) siglongjmp(out, 1);
    if (!trying) return 0;
    kr_next_event = UINT64_MAX;                    /* preparing the trial */
    return 1;
}
void __real_kr_event(kr_ctx *);
void __wrap_kr_event(kr_ctx *c) {
    if (!trial_event()) __real_kr_event(c);
}
void __real_kr_event_at(kr_ctx *, uint32_t);
void __wrap_kr_event_at(kr_ctx *c, uint32_t pc) {
    if (!trial_event()) __real_kr_event_at(c, pc);
}

/* Store queues also write normal RAM. Let kr_pref deliver those writes to
 * the comparison copy, including the sprite headers. Only submissions to
 * the live graphics processor must happen once. */
void __real_kr_ta_write(kr_ctx *, uint32_t, const uint32_t [8]);
void __wrap_kr_ta_write(kr_ctx *c, uint32_t address, const uint32_t data[8]) {
    if (!in_ours && !trying) __real_kr_ta_write(c, address, data);
}

/* The queue destinations live outside the copied CPU and RAM. Remember
 * the live value the first time a comparison or trial changes each one. */
static uint32_t queue_control[2];
static unsigned queues_changed;
void __real_kr_write32_slow(kr_ctx *, uint32_t, uint32_t);
void __wrap_kr_write32_slow(kr_ctx *c, uint32_t address, uint32_t value) {
    if ((in_ours || trying) && (address == 0xFF000038u || address == 0xFF00003Cu)) {
        unsigned q = (address >> 2) & 1u;
        if (!(queues_changed & (1u << q))) queue_control[q] = kr_read32(c, address);
        queues_changed |= 1u << q;
    }
    __real_kr_write32_slow(c, address, value);
}
static void restore_queues(kr_ctx *c) {
    for (unsigned q = 0; q < 2; ++q)
        if (queues_changed & (1u << q)) __real_kr_write32_slow(c, 0xFF000038u + q * 4, queue_control[q]);
    queues_changed = 0;
}

/* The reference runner counts actual menu calls, independently of the
 * number of speculative calls to the same routines. */
void __real_kr_trace_hit(uint32_t, const kr_ctx *);
void __wrap_kr_trace_hit(uint32_t address, const kr_ctx *c) {
    if (!trying && !in_ours) __real_kr_trace_hit(address, c);
}

/* A rejected trial leaves by siglongjmp. It must never bypass kr_call's
 * decrement of the open-call count, or the real game stops being able
 * to resume at the outermost call. Dispatch game targets in the sorted
 * checker table directly. Library calls are outside that table and keep
 * the normal dispatch used by the corresponding original routines. */
void __real_kr_call(kr_ctx *c, uint32_t target);
void __wrap_kr_call(kr_ctx *c, uint32_t target) {
    if (!check_on_trial || target < GAME_START || target >= GAME_END) {
        __real_kr_call(c, target);
        return;
    }
    uint32_t lo = 0, hi = check_count;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        if (check_table[mid].address < target) lo = mid + 1;
        else hi = mid;
    }
    if (lo == check_count || check_table[lo].address != target) siglongjmp(out, 1);
    check_enter(c, &check_table[lo]);
}

static void differs(check_routine *f, const char *what, uint32_t which, uint32_t theirs, uint32_t mine);
static void run_original(kr_ctx *c, const check_routine *f, struct depth *d);

static void keep_call_out(const struct call_out *it) {
    if (call_out_count < CALLS_OUT) calls_out[call_out_count++] = *it;
    else no_room = 1;
}
static void note_call_out(kr_ctx *c, const check_routine *f) {
    struct depth *d = &depths[depth];
    const uint8_t *before = catch_up(d);
    struct call_out now = {.f = f, .first = change_count};
    for (unsigned i = 0; i < 8; i++) now.given[i] = i < 4 ? c->r[4 + i] : c->fr[i];
    if (trying) {
        now.last = change_count;
        c->r[0] = c->fr[0] = 0;
        keep_call_out(&now);
        return;
    }
    unsigned count = call_out_count;               /* others it calls in turn are part of this one */
    uint64_t start = kr_cycles;
    memcpy(now.fr, c->fr + 12, sizeof now.fr);
    run_original(c, f, d);
    if (c->resume) return;                         /* interrupted: whoever waits for it is not compared */
    for (unsigned i = 0; i < 4; i++)
        if (c->fr[12 + i] != now.fr[i]) now.spoiled |= 1u << i;
    memcpy(now.fr, c->fr + 12, sizeof now.fr);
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
    if (change_count == CHANGES) no_room = 1;
    call_out_count = count;
    keep_call_out(&now);
}

/* What a routine was called with, for the notes on it. */
struct entry { uint32_t r4, r5, r6, r7, r15, ar[8], r[8]; };

static int within(uint32_t offset, uint32_t low, uint32_t high) { return offset >= low && offset < high; }

/* Is this one of the local variables below the stack of the routine being compared? */
static struct entry ours_began;
static int is_local(uint32_t address) {
    uint32_t offset = address & (RAM_BYTES - 1u), top = ours_began.r15 & (RAM_BYTES - 1u);
    return address >> 24 == 0x8Cu && within(offset, top > 0x8000u ? top - 0x8000u : 0, top);
}

/* Ours calls it: it gets what the original's call did. A buffer among the local variables may be at another place. */
static void repeat_call_out(kr_ctx *c, const check_routine *f) {
    if (next_call_out >= call_out_count || calls_out[next_call_out].f != f) {
        differs(in_ours, "calls out", next_call_out, next_call_out < call_out_count ? calls_out[next_call_out].f->address : 0,
                f->address);
        return;
    }
    const struct call_out *then = &calls_out[next_call_out++];
    uint32_t buffer = 0, moved = 0;
    for (unsigned i = 0; i < 8; i++) {
        uint32_t now = i < 4 ? c->r[4 + i] : c->fr[i];
        if (!(f->arguments >> i & 1u) || now == then->given[i]) continue;
        if (i < 4 && is_local(now) && is_local(then->given[i])) buffer = then->given[i] & (RAM_BYTES - 1u), moved = now - then->given[i];
        else differs(in_ours, "argument to", f->address, then->given[i], now);
    }
    for (unsigned i = then->first; i < then->last; i++) {
        uint32_t offset = changes[i].offset;
        poke(moved && within(offset, buffer, buffer + 0x100u) ? offset + moved : offset, changes[i].value);
    }
    c->r[0] = then->r0;
    if (moved && within(then->r0 & (RAM_BYTES - 1u), buffer, buffer + 0x100u)) c->r[0] += moved;
    c->fr[0] = then->fr0;
    for (unsigned i = 0; i < 4; i++)
        if (then->spoiled >> i & 1u) c->fr[12 + i] = then->fr[i];
    kr_cycles += then->cycles;
}

/* ---- one call -------------------------------------------------------------------------------------- */

enum { NO_INTERRUPT = 0x6E6F6E65 };                /* in SPC, where an interrupt leaves the address it came at */

static void differs(check_routine *f, const char *what, uint32_t which, uint32_t theirs, uint32_t mine) {
    if (++f->wrong <= 4 && reported++ < 200)
        fprintf(stderr, "port check: %08x %s, call %lu: %s %08x is %08x, ours %08x\n",
                f->address, f->name, f->calls, what, which, theirs, mine);
}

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
    for (unsigned i = plain_pokes; trying && i < poke_count; i++)
        fprintf(stderr, "%s %08x = %x", i == plain_pokes ? ", with" : ",", 0x8C000000u + pokes[i].offset, pokes[i].value);
    fprintf(stderr, "\n");
}

static void leave_after(unsigned milliseconds);
enum { LONG_ENOUGH = 50 };                         /* milliseconds for a trial of one routine */
static volatile sig_atomic_t overdue;
static volatile sig_atomic_t trial_signal;

/* Where a null pointer leads. Only the shade and the drawing routine of a motion are written there: a few missiles have
 * no motions, and the game (0x8C067B40) forgets that. */
static int wrote_to_nothing(const uint8_t *before) {
    return memcmp(kr_ram, before, 0x10) || memcmp(kr_ram + 0x18, before + 0x18, PAGE - 0x18);
}

static void compare(kr_ctx *c, check_routine *f) {
    struct depth *d = &depths[depth];
    uint8_t *twin = catch_up(d), *real = kr_ram;
    const struct entry entry = entry_of(c);
    unsigned long wrong = f->wrong + f->other_time;
    kr_ctx mine = *c;
    uint64_t start = kr_cycles;
    uint32_t stack = c->r[15] & (RAM_BYTES - 1u);
    if (!stack) stack = RAM_BYTES;
    if (!depth) call_out_count = change_count = fresh_count = no_room = 0;
    unsigned first_call_out = call_out_count, first_fresh = fresh_count;

    int outside = comparing;
    comparing = 1;
    if (c == game_context && c->spc != NO_INTERRUPT && !trying) saved_spc = c->spc;
    c->spc = NO_INTERRUPT;
    run_original(c, f, d);
    comparing = outside;
    int interrupted = c->resume || c->spc != NO_INTERRUPT;
    if (c->spc == NO_INTERRUPT) c->spc = mine.spc;
    if (interrupted || no_room) {                  /* the handler's work is not the routine's: nothing to compare */
        forget_seen(first_fresh);
        f->interrupted++;
        return;
    }
    if (check_on_trial) {
        if (d->theirs[0] && wrote_to_nothing(twin)) siglongjmp(out, 1);
        memcpy(twin + RAM_BYTES, twin, PAGE);      /* what a senseless pointer to the last words goes on with is the first page */
    }
    uint64_t end = kr_cycles, event = kr_next_event, time = end - start;

    ours_began = entry;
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
    if (!trying && queues_changed) restore_queues(c);
    if (overdue) siglongjmp(out, 1);
    memcpy(d->ours, kr_ram_pages, PAGES);
    memset(kr_ram_pages, 0, PAGES);
    for (unsigned p = 0; p < PAGES; p++) d->stale[p] |= d->ours[p];
    if (next_call_out != call_out_count) differs(f, "calls to libraries, before", calls_out[next_call_out].f->address,
                                                 call_out_count - first_call_out, next_call_out - first_call_out);

    f->compared++;
    if (own_time > f->longest && (simulating || !check_on_trial)) f->longest = own_time;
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
    if (!check_on_trial) {
        signal(number, SIG_DFL);
        raise(number);
    } else if (number == SIGALRM && in_ours && !overdue) {
        overdue = 1;                               /* the original has used up the time: ours gets as much again */
        leave_after(LONG_ENOUGH);
    } else {
        trial_signal = number;
        siglongjmp(out, 1);
    }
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
    if (in_ours) {                                 /* the original came back */
        const char *what = trial_signal == SIGSEGV ? "returns without a memory fault"
                         : trial_signal == SIGALRM ? "returns before timeout" : "returns from trial";
        differs(in_ours, what, 0, 1, 0);
        note_entry(in_ours, &ours_began);
    }
    forget_seen(0);
    comparing = 0;
    kr_ram = real_ram;
    depth = 0;
    in_ours = 0;
}
static void leave_after(unsigned milliseconds) {
    struct itimerval when = {.it_value = {milliseconds / 1000, milliseconds % 1000 * 1000}};
    setitimer(ITIMER_REAL, &when, NULL);
}
#define TRY_IT(milliseconds) \
    (be_ready_to_leave(), real_ram = kr_ram, !sigsetjmp(out, 1) && (check_on_trial = 1, leave_after(milliseconds), 1))
static void tried(void) {
    leave_after(0);
    check_on_trial = overdue = trial_signal = finding_places = 0;
}

static struct { uint8_t *ram; kr_ctx context; uint64_t cycles, event; int rounding; } kept;

static void keep_game(const kr_ctx *c) {
    kept.ram = malloc(RAM_BYTES);
    if (!kept.ram) exit(1);
    memcpy(kept.ram, kr_ram, RAM_BYTES);
    note_pages();
    memset(changed, 0, PAGES);
    kept.context = *c;
    kept.rounding = fegetround();
    kept.cycles = kr_cycles;
    kept.event = kr_next_event;
    kr_next_event = UINT64_MAX;
}

static void restore_game(kr_ctx *c) {
    if (queues_changed) restore_queues(c);
    note_pages();
    for (unsigned p = 0; p < PAGES; p++) {
        if (!changed[p]) continue;
        memcpy(kr_ram + p * PAGE, kept.ram + p * PAGE, PAGE);
        for (unsigned d = 0; d <= DEPTHS; d++) depths[d].stale[p] = 1;
        changed[p] = 0;
    }
    *c = kept.context;
    /* Jumping out of a signal handler can leave the host rounding to nearest even though the
     * restored SH-4 context still says to round towards zero. Start each trial like the real game. */
    if (fegetround() != kept.rounding) fesetround(kept.rounding);
    kr_cycles = kept.cycles;
    kr_next_event = UINT64_MAX;
}

static void put_game_back(kr_ctx *c) {
    restore_game(c);
    if (memcmp(kr_ram, kept.ram, RAM_BYTES)) {
        fprintf(stderr, "port check: trial leaked a change to the running game\n");
        exit(1);
    }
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
enum { POOLS = 0x2F7164u, POOLS_END = 0x2F719Cu, HEAP = 0x319364u };   /* where the game keeps the addresses of its lists */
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

/* All that are on the lists objects are drawn from. */
static uint32_t objects[2048];
static uint32_t find_objects(void) {
    uint32_t n = 0;
    for (uint32_t list = 0x8C2F716Cu; list <= 0x8C2F7184u; list += 4) {
        uint32_t head = word_at(kr_ram, list);
        for (uint32_t o = head ? arcade_word(head) : 0; o && n < 2048; o = arcade_word(o)) objects[n++] = o;
    }
    return n;
}
static uint32_t some_object(void) {
    uint32_t n = find_objects();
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

/* The object becomes a weapon that lies at a fighter's feet. */
static uint32_t weapon_near(uint32_t object, uint32_t fighter) {
    if (!fighter || object == fighter) return 0;
    poke((object + 12u) << 2, 208u + dice() % 23u);
    for (uint32_t word = 27; word < 30; word++) poke((object + word) << 2, 0);         /* it lies still */
    for (uint32_t word = 21; word < 24; word += 2)
        poke((object + word) << 2, kr_f_bits(kr_bits_f(arcade_word(fighter + word)) + (float)(dice() % 90u) / 100.0f));
    return object;
}

/* A script of bursts of particles. Each word has a burst, and how many frames to wait after it. */
static uint32_t some_bursts(void) {
    static const uint32_t scripts[] = {0xC28F1u, 0xC29DAu, 0xC2A38u, 0xC2A1Du, 0xC2BC0u, 0xC2936u, 0xC2969u, 0xC2AF2u,
                                       0xC27DCu, 0xC2827u, 0xC283Du, 0xC2EA7u, 0xC2EC0u, 0xC9EB0u, 0xC9EECu};
    return scripts[dice() % (sizeof scripts / sizeof scripts[0])];
}

/* A list of routines from which the computer's fighter picks one: how many there are, and then the routines. */
static uint32_t some_routines(void) {
    static const uint32_t lists[] = {0x8C31E1A8u, 0x8C31E18Cu, 0x8C31E174u, 0x8C31E36Cu, 0x8C31DC8Cu, 0x8C31D958u, 0x8C31D92Cu,
                                     0x8C31D8D0u};
    return lists[dice() % (sizeof lists / sizeof lists[0])];
}
static uint32_t numbered_routines(void) {          /* the same without the count, and a number that is in it */
    uint32_t list = some_routines();
    poke(0x8C2F3130u, dice() % word_at(kr_ram, list));
    return list + 4u;
}
/* One of the game's own routines prepares a trial. What it writes is noted as part of that. */
static int preparing;
static void let_prepare(kr_ctx *c, uint32_t address) {
    const check_routine *f = check_table;
    while (f->address != address) f++;
    const kr_ctx before = *c;
    preparing = 1;
    f->original(c);
    preparing = 0;
    *c = before;
    note_pages();
    for (unsigned p = 0; p < PAGES; p++)
        for (uint32_t o = p * PAGE; changed[p] && o < (p + 1u) * PAGE; o += 4)
            if (word_at(kr_ram, o) != word_at(kept.ram, o)) poke(o, word_at(kr_ram, o));
}
/* The fighter AR6, whose process is AR7, gets a weapon into his hand. */
static uint32_t armed(kr_ctx *c) {
    uint32_t fighter = word_at(kr_ram, 0x8C2F311Cu), process = word_at(kr_ram, 0x8C2F3120u) << 2;
    if (word_at(kr_ram, process + 0x30u)) return fighter;                              /* he has one */
    poke(0x8C2F3104u, 0xCBCE0u);                   /* the list of those that a player can choose */
    poke(0x8C2F3130u, dice() % 19u);
    let_prepare(c, 0x8C13C380u);
    return fighter;
}
/* The object is a weapon and flies: it turns about a part of its own in the middle. */
static uint32_t turning(kr_ctx *c, uint32_t object) {
    poke((object + 12u) << 2, arcade_word(a_weapon()));
    poke(0x8C2F3104u, object);
    let_prepare(c, 0x8C13CC80u);
    return object;
}
/* A process that holds a rope: two parts of the object, the second with others below it. */
static uint32_t with_rope(uint32_t process, uint32_t object, uint32_t part) {
    uint32_t whole = arcade_word(object + 6u), below = arcade_word(whole);
    if (!below) return 0;
    if (arcade_word(below)) whole = below;
    poke((process << 2) + 0x64u, part);
    poke((process << 2) + 0x68u, whole);
    if (dice() & 1u) poke((arcade_word(whole) + 7u) << 2, 3);
    return process;
}

/* Something that only Goro does, and the fighter is Goro. */
static uint32_t of_goro(uint32_t process) {
    static const uint32_t routines[] = {0x8C0B4740u, 0x8C0B5720u, 0x8C0B3C20u, 0x8C0B58C0u, 0x8C0B5760u, 0x8C0B5960u, 0x8C0B5900u};
    poke((process << 2) + 0x34u, 15);
    return routines[dice() % (sizeof routines / sizeof routines[0])];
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
    case 'h': return 1u + dice() % 20u;           /* a portrait on the character board */
    case 'l': return arcade_word(0x8C2F716Cu >> 2);                        /* the world's list */
    case 'c': return dice() & 0xFFFFFFu;                                   /* a colour */
    case 'V': return SCRATCH + 256u * (dice() & 7u);                      /* the same by byte address */
    case 'v': return ((SCRATCH & 0xFFFFFFu) + 256u * (dice() & 7u)) >> 2;  /* numbers */
    case 'r': return FRAME;                                                /* a routine */
    case 'f': return word_at(kr_ram, 0x8C316304u + (side = dice() & 4u));  /* a fighter's process */
    case 'g': return word_at(kr_ram, 0x8C3162F4u + side);                  /* and that fighter */
    case 'x': return arcade_word(word_at(kr_ram, 0x8C3162F4u + side) + 9u);     /* and what he is showing */
    case 'w': return a_weapon();
    case 'W': poke((object + 12u) << 2, arcade_word(a_weapon())); return object;       /* an object, now a weapon */
    case 'K': return weapon_near(object, word_at(kr_ram, 0x8C3162F4u + side));
    case 's': return a_script();
    case 'i': return words_behind(arcade_word(word_at(kr_ram, 0x8C3162F4u + side) + 9u));
    case 'B': return some_bursts();
    case 'u': return arcade_word(some_bursts()) & 0xFFFFFFu;                /* one of them */
    case 'b': return dice() & 1u;
    case 'L': return some_routines();
    case 'P': return (const uint32_t[]){0xC581Eu, 0xC5811u, 0xC5804u}[dice() % 3u];
    case 'N': return numbered_routines();
    case 'G': return of_goro(word_at(kr_ram, 0x8C316304u + side));
    case 'R': return with_rope(word_at(kr_ram, 0x8C316304u + (side = dice() & 4u)), object, part);
    default: return (uint32_t)(letter - '0');
    }
}

/* Fills the registers as the table says: "AR0=o R1=n r4=c". False if this object does not have all of it. */
static int fill_registers(kr_ctx *c, const char *given, uint32_t object, uint32_t part) {
    for (; *given; given += strcspn(given, " "), given += *given == ' ') {
        const char *is = strchr(given, '=');
        unsigned n = (unsigned)(is[-1] - '0');
        uint32_t value = is[1] == 'A' ? armed(c) : is[1] == 'T' ? turning(c, object) : what(is[1], object, part);
        if (!value && !strchr("zkb0", is[1])) return 0;
        if (*given == 'r') c->r[n] = value;
        else if (*given == '8') poke((uint32_t)strtoul(given, NULL, 16), value);
        else poke((*given == 'A' ? 0x8C2F3104u : 0x8C2F3130u) + 4u * n, value);
    }
    return 1;
}

/* Something that a pointer of the arcade's often points at. */
static uint32_t some_pointer(void) {
    uint32_t object = some_object(), side = dice() & 4u, part = arcade_word(object + 6u), found = 0;
    while (part && dice() & 1u && is_part(arcade_word(part + 4u))) part = arcade_word(part + 4u);
    switch (dice() & 7u) {
    case 0: found = arcade_word(object + 9u); break;                       /* its animation */
    case 1: found = arcade_word(object + 14u); break;                      /* its model */
    case 2: found = word_at(kr_ram, 0x8C3162F4u + side); break;            /* a fighter */
    case 3: found = word_at(kr_ram, 0x8C316304u + side); break;            /* his process */
    case 4: found = ((SCRATCH & 0xFFFFFFu) + 256u * (dice() & 7u)) >> 2; break;        /* numbers */
    case 5: case 6: found = part; break;
    }
    return found ? found : object;
}

/* One that no other pointer register holds. */
static uint32_t pointer_of_its_own(void) {
    uint32_t pointer = 0;
    for (unsigned again = 0, r = 0; r < 8 && again < 20; again++) {
        pointer = some_pointer();
        for (r = 0; r < 8 && word_at(kr_ram, REGISTERS + 0x104u + 4u * r) != pointer; r++) {}
    }
    return pointer;
}

/* A routine for which the table says nothing: with a fighter, his process at any of its first steps, and numbers. That
 * may be nonsense for it. Then both do the same nonsense, or it is left. */
#define ANYTHING "AR7=f AR6=g AR5=x R0=n R1=n R2=n R4=n R5=n"
#define WAIT_FOREVER 0x8C0A5700u

/* Has all of its code run in comparisons? */
static int is_seen(const check_routine *f) {
    for (unsigned i = 0; i < f->block_count; i++)
        if (!check_seen[f->blocks[i] - GAME_START]) return 0;
    return 1;
}

/* Any routine, and every other time one with code that no comparison has reached. */
static check_routine *choose(void) {
    static uint32_t candidates[8192], n;
    if (!n)
        for (uint32_t i = 0; i < check_count && n < 8192; i++) {
            const char *given = check_table[i].given;
            if (check_table[i].mode == CHECK && !(given && (*given == 'n' || *given == 'a'))) candidates[n++] = i;
        }
    if (!n) return 0;
    check_routine *f;
    unsigned again = dice() & 1u ? 60 : 1;
    do f = &check_table[candidates[dice() % n]];
    while (--again && is_seen(f));
    return f;
}
static void prepare(kr_ctx *c) {                   /* who goes back, in either way, waits */
    for (unsigned r = 4; r < 8; r++) c->r[r] = dice() & 1u ? SCRATCH + 64u * r : dice() & 1u ? some_pointer() : dice() % 12u;
    for (unsigned r = 0; r < 5; r++) poke(0x8C2F3104u + 4u * r, pointer_of_its_own());
    uint32_t process = word_at(kr_ram, 0x8C2F3120u) << 2, top = word_at(kr_ram, 0x8C2F30CCu);
    poke(process + 0x84u, dice() % 4u);            /* its step */
    poke(process + 0x88u, WAIT_FOREVER & 0xFFFFFFu);
    poke(process + 0x04u, ((process & 0xFFFFFFu) + 0x8Cu) >> 2);
    poke((top + 1u) << 2, WAIT_FOREVER);
    poke(0x8C2F30CCu, top + 1u);
    poke(0x8C2F3148u, random_float(2.0f));         /* R6 and R7 mostly hold floats */
    poke(0x8C2F314Cu, random_float(2.0f));
}

/* The words that the originals read on trial, with what was in them. */
enum { READS = 1024, SLOTS = 4096 };
static struct { uint32_t offset, value; int own; } reads[READS], first_reads[READS];
static unsigned read_count, first_read_count;
static uint16_t slots[SLOTS];                      /* where each is in the list, plus 1 */
static int noting_reads;
/* The originals ask these on trial. Where the answer is no, the trial makes no sense and is given up: only memory is there,
 * nobody reads what routines that are over left below the stack, only the game's own code is called, and floats that are
 * compared or made whole are numbers. The code that finds where parts are (0x8C166D40) has a vector just below the
 * stack. */
enum { BELOW = 64 };
void check_read(uint32_t address, uint32_t stack), check_write(uint32_t address), check_call(uint32_t target);
void check_floats(float a, float b), check_whole(float a);
void check_floats(float a, float b) { if (a != a || b != b) siglongjmp(out, 1); }
void check_whole(float a) { if (!(a > -2147483648.0f && a < 2147483648.0f)) siglongjmp(out, 1); }
void check_write(uint32_t address) { if (!kr_is_ram(address)) siglongjmp(out, 1); }
void check_call(uint32_t target) { if (target < GAME_START || target >= GAME_END) siglongjmp(out, 1); }
void check_read(uint32_t address, uint32_t stack) {
    check_write(address);
    uint32_t offset = address & (RAM_BYTES - 4u);
    if (offset >= 0xFF0000u && offset + (finding_places ? BELOW : 0u) < (stack & (RAM_BYTES - 1u))) siglongjmp(out, 1);
    if (!noting_reads || read_count == READS || offset < 0x2F0000u || offset >= 0xF00000u) return;    /* tables, the stack */
    if (within(offset, 0x31B39Cu, 0x31B3A8u)) return;                      /* what sprintf goes by: it would read any stack */
    if (word_at(kr_ram, offset) != word_at(depths[0].twin, offset)) return;            /* it was written on the way */
    uint32_t slot = (offset >> 2) * 2654435761u >> 20;
    for (; slots[slot]; slot = (slot + 1u) % SLOTS)
        if (reads[slots[slot] - 1u].offset == offset) return;
    reads[read_count].offset = offset;
    reads[read_count].value = word_at(kr_ram, offset);
    reads[read_count].own = depth == 1;
    slots[slot] = (uint16_t)++read_count;
}

/* Is it one of the links that hold the game's lists, objects, parts, processes and memory blocks together? With one of
 * those wrong, nothing makes sense any more, so they stay. */
static int is_link(uint32_t offset) {
    uint32_t at = offset >> 2, object = at - (word_at(kr_ram, POOLS) & 0xFFFFFFu), part = at - (word_at(kr_ram, 0x2F718Cu) & 0xFFFFFFu);
    /* The steam animation is a list of tagged mesh pointers followed by a
     * routine. A random scalar here can point at the checker's own stack. */
    if (within(offset, 0x31BEDCu, 0x31BF3Cu)) return 1;
    if (within(offset, POOLS, POOLS_END + 4u) || within(offset, HEAP, HEAP + 8u)) return 1;
    if ((object < 200u * 33u && object % 33u < 8u) || (part < 450u * 19u && part % 19u < 7u)) return 1;
    uint32_t process = offset - 0x30CF6Cu;
    if (process < 64u * 0x214u && (process % 0x214u < 8u || process % 0x214u >= 0x200u)) return 1;
    for (uint32_t list = POOLS; list <= POOLS_END; list += 4)
        if (at - (word_at(kr_ram, list) & 0xFFFFFFu) < 4u) return 1;
    for (uint32_t list = HEAP; list <= HEAP + 4u; list += 4) {
        uint32_t head = word_at(kr_ram, list) & 0xFFFFFFu, n = 0;
        if (at - head < 4u) return 1;
        for (uint32_t block = arcade_word(head) & 0xFFFFFFu; block && n < 4096u; n++, block = arcade_word(block) & 0xFFFFFFu)
            if (at - block < 4u) return 1;
    }
    return 0;
}

/* Words of the register page that stay as they are: whether to leave, the stack, the object and the process. */
#define AR(n) (0x104 / 4 + (n))

/* Is it a constant? Those stand in memory as the disc has them, and no routine writes them. The C has them in its code. */
static uint8_t *at_first;                          /* memory when the game began */
static int by_address(const void *one, const void *other) {
    uint32_t a = *(const uint32_t *)one, b = *(const uint32_t *)other;
    return a < b ? -1 : a > b;
}
static int is_constant(uint32_t offset) {
    uint32_t value = word_at(at_first, offset), address = 0x8C000000u + offset;
    return value && value == word_at(kept.ram, offset) &&
           !bsearch(&address, check_written, check_written_count, sizeof address, by_address);
}

/* The same word of another object or part, or of the other fighter's process. *POINTER says whether it holds one. */
static int as_another_has_it(uint32_t offset, uint32_t *value, int *pointer) {
    uint32_t at = offset >> 2, first = word_at(kr_ram, 0x8C316304u), second = word_at(kr_ram, 0x8C316308u);
    uint32_t object = at - (word_at(kr_ram, POOLS) & 0xFFFFFFu), part = at - (word_at(kr_ram, 0x2F718Cu) & 0xFFFFFFu);
    uint32_t other = some_object();
    if (object < 200u * 33u) {
        *pointer = (1u << object % 33u & (1u << 8 | 1u << 9 | 1u << 11 | 1u << 14 | 1u << 17)) != 0;
        *value = arcade_word(other + object % 33u);
    } else if (part < 450u * 19u) {
        *pointer = part % 19u >= 9u && part % 19u < 12u;
        *value = arcade_word(arcade_word(other + 6u) + part % 19u);
    } else if (at - first < 0x80u || at - second < 0x80u) {
        uint32_t word = at - first < 0x80u ? at - first : at - second;
        *pointer = (word >= 9u && word < 13u) || (word >= 14u && word < 20u);
        *value = word == 12u ? a_weapon() : arcade_word((at - first < 0x80u ? second : first) + word);
    } else {                                       /* an object's table of numbered parts: how many, then those */
        for (uint32_t n = find_objects(); n; n--) {
            uint32_t table = arcade_word(objects[n - 1] + 7u), count = table ? arcade_word(table) : 0;
            if (!count || at - (table & 0xFFFFFFu) - 1u >= count) continue;
            *pointer = 1;
            *value = arcade_word(table + 1u + dice() % count);
            return 1;
        }
        return 0;
    }
    return 1;
}

/* Something else for a word to hold: what another has there, nothing, a bit more or less, or a number that stands in the
 * routine's code, since that may be what it looks for. A pointer stays, or becomes none. */
static uint32_t other_value(const check_routine *f, uint32_t offset, uint32_t value) {
    uint32_t another;
    int pointer = 0;
    if (within(offset, REGISTERS + 0x78u, REGISTERS + 0x88u)) return 0xFFFFu & ~(dice() & dice());     /* buttons: 0 is down */
    if (offset == (word_at(kr_ram, REGISTERS + 0x120u) << 2 & (RAM_BYTES - 1u)) + 0x84u && dice() & 1u)
        return dice() % 24u;                       /* the process's step */
    if (as_another_has_it(offset, &another, &pointer) && (pointer || !(dice() & 3u))) return dice() & 3u ? another : 0;
    uint32_t low = value & 0xFFFFFFu, top = value >> 24, exponent = value >> 23 & 0xFFu;
    if (low >= 0x4000u && low < 0x400000u && (top < 0x20u || top == 0x23u || top == 0x8Cu || top == 0xE3u))
        return dice() & 3u ? value : 0;            /* one of the arcade's, or with something else in its top byte */
    int number = exponent > 100u && exponent < 150u;                                   /* a float */
    switch (dice() & 7u) {
    case 0: return 0;
    case 1: return number ? value ^ 0x80000000u : value + 1u;
    case 2: return number ? random_float(100.0f) : value - 1u;
    case 3: return value ^ 1u << (dice() % 14u);
    case 4: return dice() % 48u;
    default: return f->numbers[dice() % f->number_count];
    }
}

/* A trial, and then the same with other values in some of the words that the original read. What leads to code that no
 * comparison has reached stays, and the next changes come on top. So each routine finds the way to its rare branches. */
enum { TURNS = 24 };
static void try_out(kr_ctx *c, check_routine *f) {
    const kr_ctx begin = *c;
    volatile unsigned steady = poke_count;
    plain_pokes = poke_count;
    first_read_count = 0;
    for (volatile unsigned turn = 0; turn < TURNS; turn++) {
        if (turn) {
            if (!first_read_count) break;
            restore_game(c);
            *c = begin;
            noting_pokes = 0;
            for (unsigned i = 0; i < steady; i++) poke(pokes[i].offset, pokes[i].value);
            poke_count = steady;
            noting_pokes = 1;
            for (unsigned n = 1u + dice() % 3u; n; n--) {
                unsigned which = dice() % first_read_count;
                for (unsigned again = 0; !first_reads[which].own && again < 3; again++) which = dice() % first_read_count;
                uint32_t offset = first_reads[which].offset;
                if (is_link(offset) || is_constant(offset)) continue;
                uint32_t value = first_reads[which].value, index = (offset - REGISTERS) / 4u;
                int pointer = index >= AR(0) && index <= AR(7);
                if (index == 0x74 / 4 || index == 0xCC / 4 || index == AR(6) || index == AR(7)) continue;
                if (f->given && *f->given != '+' && index >= AR(0) && index < 0x150 / 4) continue;     /* the table names them */
                poke(offset, pointer ? pointer_of_its_own() : other_value(f, offset, value));
            }
        }
        noting_pokes = 0;
        const unsigned long before = f->compared;
        read_count = 0;
        memset(slots, 0, sizeof slots);
        noting_reads = 1;
        object_tries++;
        f->tried++;
        if (TRY_IT(LONG_ENOUGH)) compare(c, f);
        else is_left();
        tried();
        noting_reads = 0;
        if (f->compared > before) object_done++;
        if (!turn || (f->compared > before && fresh_count)) {
            steady = poke_count;
            first_read_count = read_count;
            memcpy(first_reads, reads, read_count * sizeof reads[0]);
        }
    }
    poke_count = plain_pokes = 0;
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
        poke_count = 0;
        noting_pokes = 1;
        for (uint32_t w = 0; w < 8u * 64u; w++) poke(SCRATCH + 4u * w, random_float(2000.0f));
        poke(0x8C2F3074u, 0);
        for (unsigned r = 4; r < 8; r++) c->fr[r] = random_float(2000.0f);
        int anything = !f->given || *f->given == '+';                                  /* with "+", and then these too */
        int filled = fill_registers(c, anything ? ANYTHING : f->given, object, part);
        if (filled && anything) prepare(c);
        if (filled && f->given && anything) filled = fill_registers(c, f->given + 1, object, part);
        noting_pokes = 0;
        if (filled) try_out(c, f);
    }
    poke_count = plain_pokes = 0;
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
static unsigned long move_count, next_move;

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
    if (!move_count) return;
    move_tries++;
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
    if (!(dice() & 3u)) {
        uint32_t own_object = word_at(kr_ram, 0x8C2F311Cu), own_process = word_at(kr_ram, 0x8C2F3120u);
        poke(0x8C2F311Cu, fighter >> 2);
        poke(0x8C2F3120u, process >> 2);
        armed(c);
        poke(0x8C2F311Cu, own_object);
        poke(0x8C2F3120u, own_process);
    }
    poke(process + 0x14u, move);
    poke(process + 0x08u, routine);
    poke(process + 0x204u, routine);
    poke(process + 0x84u, 0);
    poke(process + 0x10u, 1);
    poke(process + 0x208u, (word_at(kr_ram, process + 0x208u) & 0xFFFF0000u) | 1u);
    poke(process + 0x04u, (process & 0xFFFFFFu) / 4u + 0x88u / 4u);
    if (getenv("PORT_CHECK_NAMES")) fprintf(stderr, "port check move: %lu %08x %x side %u\n", number, routine, move, side);
    simulating = 1;
    if (TRY_IT(20000)) {
        for (unsigned long frame = 0; frame < move_frames; frame++) {
            if (frame % 6 == 0) {                  /* the players press something: a 0 is a button that is down */
                poke(0x8C2F3078u, 0xFFFFu & ~(dice() & dice()));
                poke(0x8C2F307Cu, 0xFFFFu & ~(dice() & dice() & dice()));
            }
            c->r[4] = 0;
            kr_call(c, GAME_TICK);
        }
        move_done++;
    } else {
        is_left();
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
    if (!check_on_trial) return 0;
    uint32_t ar0 = word_at(kr_ram, 0x8C2F3104u), top = ar0 >> 24;
    if (top && top != 0x8Cu && top != 0xE3u && top != 0xFFu) return 1;
    return simulating && (within(ar0 << 2, REGISTERS, REGISTERS + 0x200u) || !is_object(word_at(kr_ram, 0x8C2F311Cu)) ||
                          memcmp(kr_ram + POOLS, kept.ram + POOLS, POOLS_END - POOLS));
}

/* A vblank can interrupt a polygon submission, even with the same game
 * clock. The finisher test can resume both saves to the start of one
 * named logic tick instead of comparing different portions of a scene. */
static void save_tick(void) {
    static int initialized;
    static const char *path;
    static unsigned target;
    if (!initialized) {
        const char *option = getenv("PORT_CHECK_TICK");
        initialized = 1;
        if (!option) return;
        char *end;
        unsigned long value = strtoul(option, &end, 10);
        if (!value || value > UINT32_MAX || *end != ':' || !end[1]) {
            fprintf(stderr, "Expected PORT_CHECK_TICK=NUMBER:FILE\n");
            exit(2);
        }
        target = (unsigned)value;
        path = end + 1;
    }
    if (!path) return;
    uint32_t frame = word_at(kr_ram, 0x8C309A50u);
    if (frame < target) return;
    if (frame != target) {
        fprintf(stderr, "Skipped logic tick %u (reached %u)\n", target, frame);
        exit(1);
    }
    FILE *out = fopen(path, "wb");
    if (!out || fwrite(kr_ram, 1, RAM_BYTES, out) != RAM_BYTES || fclose(out)) {
        perror(path);
        exit(1);
    }
    exit(0);
}

void check_enter(kr_ctx *c, check_routine *f) {
    static int started;
    if (f->address == GAME_TICK && !in_ours && !trying && !check_on_trial && !preparing) save_tick();
    if (preparing) {
        if (f->leaves) c->r[0] = c->fr[0] = 0;
        else f->original(c);
        return;
    }
    if (check_on_trial && c->r[15] < kept.context.r[15] - 0x8000u) siglongjmp(out, 1);         /* calls without end */
    if (simulating && f->address == FRAME && !lists_are_whole()) siglongjmp(out, 1);
    if (check_on_trial && f->address == LIST_EACH && arcade_word(word_at(kr_ram, REGISTERS + 0x104u) + 2u) >= 33u)
        siglongjmp(out, 1);                        /* that is no list */
    if (!started) {
        started = 1;
        at_first = malloc(RAM_BYTES);
        if (!at_first) exit(1);
        memcpy(at_first, kr_ram, RAM_BYTES);
        memset(kr_ram_pages, 1, PAGES);
        if (random_rounds) try_random(c);
    }
    if (!in_ours) f->calls++;
    if (!in_ours && !trying && !depth && !check_on_trial) {
        game_context = c;                         /* headless runner's live CPU */
        if (f->address == STEP) game_steps++;
    }
    /* The scheduler is itself compared now. FRAME and GAME_TICK are nested
     * inside its comparison, so there is no depth-zero point there to save
     * and restore the entire game. Use the start of the outer step instead.
     * Never enter a trial from a trial, or from either side of a comparison. */
    if (f->address == STEP && !depth && !in_ours && !trying && !check_on_trial) {
        static unsigned long frames, fights;
        if (probe_frames && ++frames % probe_frames == 0) try_on_objects(c);
        if (move_frames && word_at(kr_ram, 0x8C31631Cu) == 4 &&
            word_at(kr_ram, 0x8C316304u) && word_at(kr_ram, 0x8C316308u) &&
            ++fights % 4 == 0) try_a_move(c, next_move++);
    }
    if (trying && !depth && !in_ours && f->leaves) {           /* no library hears of it */
        c->r[0] = c->fr[0] = 0;
        return;
    }
    if (f->mode == PLAY || (f->mode == CHECK && in_ours)) f->ours(c);
    else if (f->mode == CHECK && depth < deepest && !makes_no_sense()) compare(c, f);
    else if (f->leaves && in_ours) repeat_call_out(c, f);
    else if (f->leaves && f->mode != CHECK && depth && depth <= deepest) note_call_out(c, f);
    else {
        int outside = comparing, finding = finding_places;
        if (f->mode == CHECK) comparing = 0;       /* the others are part of whoever calls them */
        if (f->address == FINDS_PLACES) finding_places = 1;
        f->original(c);
        finding_places = finding;
        comparing = outside;
    }
}

/* One line for each routine in C, for tools/port/check.py to add up. */
static void report(void) {
    static int reported;
    if (!checking || reported++) return;
    for (uint32_t i = 0; i < check_count; i++) {
        const check_routine *f = &check_table[i];
        if (f->ours) fprintf(stderr, "port check total: %08x %s %lu %lu %lu %lu %lu %llu\n", f->address, f->name, f->calls,
                             f->compared, f->interrupted, f->wrong, f->other_time, (unsigned long long)f->longest);
    }
    for (uint32_t i = 0; i < check_count; i++) {
        const check_routine *f = &check_table[i];
        if (f->mode != CHECK) continue;
        fprintf(stderr, "port check seen:");
        for (unsigned b = 0; b < f->block_count; b++)
            if (check_seen[f->blocks[b] - GAME_START] == 1) fprintf(stderr, " %08x", f->blocks[b]);
        fprintf(stderr, "\n");
    }
    fprintf(stderr, "port check unmarked: %lu\n", unmarked);
    if (probe_frames || move_frames)
        fprintf(stderr, "port check trials: %lu %lu %lu %lu\n", object_tries, object_done, move_tries, move_done);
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
    atexit(report);                                /* a run that stops at a saved state leaves with exit */
    memset(check_seen, 2, sizeof check_seen);
    for (uint32_t i = 0; i < check_count; i++) {
        char address[16];
        snprintf(address, sizeof address, "%08x", check_table[i].address);
        if (!check_table[i].ours || (only && *only && !strstr(only, address))) continue;
        check_table[i].mode = strcmp(how, "check") ? PLAY : CHECK;
        for (unsigned b = 0; b < check_table[i].block_count; b++) check_seen[check_table[i].blocks[b] - GAME_START] = 0;
    }
}

/* The headless runner leaves with _Exit, which skips atexit: the linker sends it here first. */
void __real__Exit(int status) __attribute__((noreturn));
void __wrap__Exit(int status) __attribute__((noreturn));
void __wrap__Exit(int status) {
    if (check_on_trial) siglongjmp(out, 1);
    if (status == 0 && game_context && getenv("PORT_CHECK_VERIFY")) {
        /* A cycle limit may stop us inside run_original, before compare
         * restores the most recent real interrupt address. */
        kr_ctx last = *game_context;
        if (last.spc == NO_INTERRUPT) last.spc = saved_spc;
        fprintf(stderr, "port check game: %lu %016llx\n", game_steps,
                (unsigned long long)kr_state_hash(&last, KR_STATE_GAME));
    }
    report();
    fflush(stderr);
    __real__Exit(status);
}
