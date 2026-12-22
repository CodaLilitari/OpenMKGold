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

/* Rewinding and online play copy only the 4 KB pages marked as written, so nothing may be written through a pointer
 * that did not come from port_edit. VIEW gives a const pointer to keep that honest. */
static inline const void *port_view(uint32_t address) { return kr_ram + (address & 0x00FFFFFFu); }
static inline void *port_edit(uint32_t address, uint32_t bytes) {
    uint32_t first = address & 0x00FFFFFFu;
    kr_ram_pages[first >> 12] = 1;
    kr_ram_pages[((first + bytes - 1u) & 0x00FFFFFFu) >> 12] = 1;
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

#define IR0 REGISTER(0x8C2F30E4u)                  /* an index register */
#define RC  REGISTER(0x8C2F30ECu)                  /* the repeat counter: turns a loop has left */
#define FLAGS REGISTER(0x8C2F3128u)                /* of the last comparison or result */
enum { CARRY = 1, ZERO = 4 };
static inline void set_flag(uint32_t flag, int on) { FLAGS = on ? FLAGS | flag : FLAGS & ~flag; }

/* Set when the running process gives up the CPU. Every routine on the way out then returns at once. */
#define LEAVE REGISTER(0x8C2F3074u)

/* ---- standing in for a recompiled routine -------------------------------------------------------- */

/* Virtual time, as the recompiled game counts it: 24 cycles for a routine, and for each jump back in it one for every
 * instruction it goes back over. A replacement takes the same, so the game goes on to the same cycle. */
static inline void spend(unsigned cycles) { kr_cycles += cycles; }
#define ROUTINE KR_CYCLES_PER_CALL

/* Calls a routine of the game by its address, recompiled or not. An interrupt waits until the port's routine has
 * returned: taking one here would throw away the C function that is calling. */
static inline void port_call(kr_ctx *c, uint32_t routine) {
    uint32_t mask = c->sr & KR_SR_IMASK;
    c->sr |= KR_SR_IMASK;
    kr_call(c, 0x8C000000u | (routine & 0x00FFFFFFu));
    c->sr = (c->sr & ~KR_SR_IMASK) | mask;
}

/* The game's own check of its lists: it stops the arcade machine. */
static inline void game_error(void) {
    spend(ROUTINE);
    kr_trapa(0, 1, 0x8C166B64u);
}

/* PORT(8c087e40, 7900) { ... } stands at that address in the game. The number is the longest the routine takes, in
 * cycles. With mkg_port_exact set, the recompiled routine runs instead when an interrupt is due within that time, and
 * takes it where it always did: the run is then the recompiled game's to the cycle, which is how the port is tested. In
 * play an interrupt waits those few microseconds until the C routine is done. */
extern int mkg_port_exact;
#define PORT(address, longest) \
    void f_##address(kr_ctx *c); \
    static void port_body_##address(kr_ctx *c); \
    void port_##address(kr_ctx *c) { \
        if (mkg_port_exact && kr_cycles + (longest) >= kr_next_event) f_##address(c); \
        else port_body_##address(c); \
    } \
    static void port_body_##address(kr_ctx *c)

#endif
