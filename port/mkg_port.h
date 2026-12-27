/* OpenMKGold's port: the game's own code, rewritten in C one routine at a time.
 *
 * Mortal Kombat Gold was translated from the arcade's assembly and still works its way. Values pass from routine to
 * routine in the arcade CPU's registers, which are words at fixed addresses, and a pointer to one of its structures
 * is the arcade's: an address counted in 32-bit words. While part of the game is still recompiled, the code here
 * works on the same memory, so either kind of routine can call the other. docs/port.md has the whole method.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_PORT_H
#define MKG_PORT_H

#include "kr/kr.h"

#include <stddef.h>

/* ---- the game's memory ------------------------------------------------------------------------- */

typedef uint32_t ref;                              /* a pointer the arcade way: address / 4, 24 bits */
#define REF(address) (((address) & 0x00FFFFFFu) >> 2)
#define ADDRESS(r)   ((r) << 2)
#define HALVED(address) ((ref)((int32_t)(address) >> 2))   /* as the game's own code does it: the top bit stays */

/* Rewinding and online play copy only the 4 KB pages marked as written, so nothing may be written through a pointer
 * that did not come from port_edit. VIEW gives a const pointer to keep that honest. */
static inline const void *port_view(uint32_t address) { return kr_ram + (address & 0x00FFFFFFu); }
static inline void *port_edit(uint32_t address, uint32_t bytes) {
    uint32_t first = address & 0x00FFFFFFu;
    kr_ram_pages[first >> 12] = 1;
    if (bytes > 4096u) kr_ram_written(first, bytes);
    else if (bytes) kr_ram_pages[((first + bytes - 1u) & 0x00FFFFFFu) >> 12] = 1;
    return kr_ram + first;
}
#define VIEW(type, r) ((const type *)port_view(ADDRESS(r)))
#define EDIT(type, r) ((type *)port_edit(ADDRESS(r), sizeof(type)))
#define GLOBAL(type, address) (*(type *)port_edit((address), sizeof(type)))

/* ---- the arcade CPU's registers ---------------------------------------------------------------- */

#define REGISTER(address) GLOBAL(uint32_t, address)
#define AR0 REGISTER(0x8C2F3104u)
#define AR1 REGISTER(0x8C2F3108u)
#define AR2 REGISTER(0x8C2F310Cu)
#define AR3 REGISTER(0x8C2F3110u)
#define AR4 REGISTER(0x8C2F3114u)
#define AR5 REGISTER(0x8C2F3118u)
#define AR6 REGISTER(0x8C2F311Cu)
#define AR7 REGISTER(0x8C2F3120u)                  /* the running process */
#define R0  REGISTER(0x8C2F3130u)
#define R1  REGISTER(0x8C2F3134u)
#define R2  REGISTER(0x8C2F3138u)
#define R3  REGISTER(0x8C2F313Cu)
#define R4  REGISTER(0x8C2F3140u)
#define R5  REGISTER(0x8C2F3144u)
#define R6  REGISTER(0x8C2F3148u)
#define R7  REGISTER(0x8C2F314Cu)
#define F0  GLOBAL(float, 0x8C2F3130u)             /* the same registers holding a float */
#define F1  GLOBAL(float, 0x8C2F3134u)
#define F2  GLOBAL(float, 0x8C2F3138u)
#define F3  GLOBAL(float, 0x8C2F313Cu)
#define F4  GLOBAL(float, 0x8C2F3140u)
#define F5  GLOBAL(float, 0x8C2F3144u)
#define F6  GLOBAL(float, 0x8C2F3148u)
#define F7  GLOBAL(float, 0x8C2F314Cu)

#define SP  REGISTER(0x8C2F30CCu)                  /* top of the software stack, which grows upwards */
#define IR0 REGISTER(0x8C2F30E4u)                  /* the index registers */
#define IR1 REGISTER(0x8C2F30E8u)
#define RC  REGISTER(0x8C2F30ECu)                  /* the repeat counter: turns a loop has left */
#define FLAGS REGISTER(0x8C2F3128u)                /* of the last comparison or result */
enum { CARRY = 1, ZERO = 4 };
#define TESTED REGISTER(0x8C2F30D0u)               /* what was tested last, now and then */
static inline void set_flag(uint32_t flag, int on) { FLAGS = on ? FLAGS | flag : FLAGS & ~flag; }

/* All eight pointers, for a routine that puts them back when it is done: the original has them on the software stack. */
struct pointers { ref ar[8]; };
#define POINTERS GLOBAL(struct pointers, 0x8C2F3104u)

/* Set when the running process gives up the CPU. Every routine on the way out then returns at once. */
#define LEAVE REGISTER(0x8C2F3074u)

/* ---- standing in for a recompiled routine -------------------------------------------------------- */

/* Virtual time, as the recompiled game counts it: 24 cycles for a routine, and for each jump back in it one for every
 * instruction it goes back over. A replacement takes the same, so the game goes on to the same cycle. */
#ifdef MKG_STANDALONE
/* The host owns the frame clock. Timing annotations only apply to comparisons. */
static inline void spend(unsigned cycles) { (void)cycles; }
#else
static inline void spend(unsigned cycles) { kr_cycles += cycles; }
#endif
#define ROUTINE KR_CYCLES_PER_CALL

/* The arcade's own stack grows upwards. C has no use for it, but some routines hand an address over on it. */
static inline void stack_push(uint32_t value) {
    SP++;
    *EDIT(uint32_t, SP) = value;
}
static inline uint32_t stack_pop(void) {
    uint32_t value = *VIEW(uint32_t, SP);
    SP--;
    return value;
}

static inline struct pointers pointers_push(void) { spend(ROUTINE); return POINTERS; }
static inline void pointers_pop(struct pointers kept) { spend(ROUTINE); POINTERS = kept; }

/* Calls a routine of the game by its address, recompiled or not. An interrupt waits until the port's routine has
 * returned: taking one here would throw away the C function that is calling. */
extern uint64_t mkg_port_went_on;                  /* when a routine first went on in another, for tools/port check */
struct port_hold { uint32_t mask; uint64_t went_on; };
static inline struct port_hold port_holds(kr_ctx *c) {
    struct port_hold now = {c->sr & KR_SR_IMASK, mkg_port_went_on};
    c->sr |= KR_SR_IMASK;
    return now;
}
static inline void port_held(kr_ctx *c, struct port_hold then) {
    c->sr = (c->sr & ~KR_SR_IMASK) | then.mask;
    mkg_port_went_on = then.went_on;
}
static inline void port_call(kr_ctx *c, uint32_t routine) {
    struct port_hold then = port_holds(c);
    kr_call(c, 0x8C000000u | (routine & 0x00FFFFFFu));
    port_held(c, then);
}

/* Some enhancements distinguish calls to the same routine by the return
 * address of the original JSR. Supply that address for just this call.
 * port_call holds interrupts, so a resume never lands on a synthetic frame. */
static inline void port_call_at(kr_ctx *c, uint32_t routine, uint32_t back) {
    uint32_t saved = c->pr;
    c->pr = back;
    port_call(c, routine);
    c->pr = saved;
}

/* The same for one of the port's own that may go on in such a routine, when there is something to do after it. */
static inline void port_hold(kr_ctx *c, void (*routine)(kr_ctx *c)) {
    struct port_hold then = port_holds(c);
    routine(c);
    port_held(c, then);
}

/* The game's matrix code spoils fr12, a register that belongs to whoever calls. A few routines of the original that come
 * to that code put it back, and with this so do the port's. */
static inline void port_keep_fr12(kr_ctx *c, void (*routine)(kr_ctx *c)) {
    uint32_t kept = c->fr[12];
    routine(c);
    c->fr[12] = kept;
}

static inline void port_keep_fr12_13(kr_ctx *c, void (*routine)(kr_ctx *c)) {
    uint32_t kept = c->fr[13];
    port_keep_fr12(c, routine);
    c->fr[13] = kept;
}

/* Goes on in another routine, as the last thing a routine does. Interrupts come in it as ever: nothing waits for it. */
static inline void port_go_on(kr_ctx *c, uint32_t routine) {
    if (!mkg_port_went_on) mkg_port_went_on = kr_cycles;
    kr_call(c, 0x8C000000u | (routine & 0x00FFFFFFu));
}

/* The game's own check of its lists: it stops the arcade machine. */
static inline void game_error(void) {
    spend(ROUTINE);
    kr_trapa(0, 1, 0x8C166B64u);
}

/* PORT(8c087e40, 7900) { ... } stands at that address in the game. The number is the longest the routine takes, in
 * cycles. With mkg_port_exact set, the recompiled routine runs instead when an interrupt is due within that time, and
 * takes it where it always did: the run is then the recompiled game's to the cycle, which is how the port is tested. In
 * play an interrupt waits those few microseconds until the C routine is done.
 *
 * Some routines wait for the disc, and the game needs its interrupts meanwhile: that is when it reads the controllers.
 * Their bounds are at least 4000000, more than a frame, and are left to the recompiled code in play as well. So are two that other
 * recompiled code calls for much longer work than usual: the one that walks a list, and the one that plays a sound. */
enum { PORT_WAITS = 4000000 };
extern int mkg_port_exact;
#ifdef MKG_STANDALONE
/* No generated originals are linked into the native engine. Its frame loop owns
 * input and I/O, so neither a time check nor an interrupt can select a fallback. */
#define PORT(address, longest) void port_##address(kr_ctx *c)
#else
#define PORT(address, longest) \
    void f_##address(kr_ctx *c); \
    static void port_body_##address(kr_ctx *c); \
    void port_##address(kr_ctx *c) { \
        if ((mkg_port_exact || (longest) >= PORT_WAITS) && kr_cycles + (longest) >= kr_next_event) f_##address(c); \
        else port_body_##address(c); \
    } \
    static void port_body_##address(kr_ctx *c)
#endif

#endif
