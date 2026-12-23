/* The game's processes: the arcade's cooperative scheduler.
 *
 * Whatever goes on in the game is a process: a fighter's move, a flame, a menu. It has a routine, an id, a few
 * registers of its own and a small stack. Once a frame the scheduler runs them all in the order they were made. A
 * routine goes on from the step it stopped at, and stops by setting LEAVE.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { PROCESSES = 64, GUARD = 0x12345678, ENDED = -1 };

#define SLOTS      0x8C30CF6Cu
#define run_list   GLOBAL(uint32_t, 0x8C31546Cu)   /* address of the first to run */

static const struct process *process_at(uint32_t address) { return port_view(address); }
static struct process *process_edit(uint32_t address) { return port_edit(address, sizeof(struct process)); }
static uint32_t slot(int i) { return SLOTS + (uint32_t)i * sizeof(struct process); }

/* ---- making and ending them -------------------------------------------------------------------- */

/* A new process at the end of the run list, with the id in R2 and its maker's AR4 to AR6 and R4 to R7. AR0 is the
 * process and carry and zero are clear, or AR0 is 0 and both are set when all the slots are taken. */
void process_create(uint32_t routine) {
    spend(ROUTINE);
    uint32_t last = run_list;
    while (last && process_at(last)->next) {
        last = process_at(last)->next;
        spend(8);
    }
    int i = 0;
    while (process_at(slot(i))->running) {
        if (++i == PROCESSES) {
            AR0 = 0;
            FLAGS |= CARRY | ZERO;
            return;
        }
        spend(116);
    }
    struct process *p = process_edit(slot(i));
    if (last) process_edit(last)->next = slot(i);
    else run_list = slot(i);
    p->next = 0;
    live_count++;

    AR0 = REF(slot(i));
    p->stack = R0 = AR0 + offsetof(struct process, stack_words) / 4;
    p->routine = AR2;
    p->running = (int32_t)routine;
    p->id = p->tag = R2;
    p->wait = p->countdown = 0;
    p->r4 = R4;
    p->r5 = R5;
    p->r6 = R6;
    p->r7 = R7;
    p->ar4 = AR4;
    p->ar5 = AR5;
    p->ar6 = AR6;
    memset(p->local, 0, sizeof p->local);
    p->step = 0;
    p->guard = GUARD;
    FLAGS &= ~(uint32_t)(CARRY | ZERO);
}

/* Takes a process off the run list and frees its slot. */
static void process_free(uint32_t address) {
    spend(ROUTINE);
    struct process *p = process_edit(address);
    if (run_list == address) {
        run_list = p->next;
    } else {
        int before = 0;
        while (process_at(slot(before))->next != address) {
            if (++before == PROCESSES) return;
            spend(8);
        }
        process_edit(slot(before))->next = p->next;
        spend(28);
    }
    p->running = 0;
    p->next = 0;
    live_count--;
}

/* Ends process AR2, if it is one. */
static void process_kill(void) {
    spend(ROUTINE);
    if (process_at(ADDRESS(AR2))->running) process_free(0x8C000000u | ADDRESS(AR2));
}

/* The running process ends: the scheduler frees it when its routine has returned. */
void process_end_self(void) {
    spend(ROUTINE);
    if (!process_at(ADDRESS(AR7))->running) return;
    process_edit(ADDRESS(AR7))->running = ENDED;
    LEAVE = 1;
}

void process_end(void) {
    spend(ROUTINE);
    process_end_self();
    LEAVE = 1;
}

/* Ends every process but the running one. */
void process_kill_others(void) {
    spend(ROUTINE);
    for (int i = 0; i < PROCESSES; i++) {
        if (i) spend(20);
        if (!process_at(slot(i))->running) continue;
        AR0 = REF(slot(i));
        if (AR0 != AR7) process_free(slot(i));
    }
}

/* Ends every process whose id is R0 in the bits of R1. AR0 and R2 are left with the last one looked at. */
static void process_kill_all(void) {
    spend(ROUTINE);
    R0 &= R1;
    for (int i = 0; i < PROCESSES; i++) {
        if (i) spend(31);
        if (!process_at(slot(i))->running) continue;
        AR0 = REF(slot(i));
        R2 = process_at(slot(i))->id & R1;
        if (R2 == R0) process_free(slot(i));
    }
}

/* Process AR0 starts over with the routine in AR1, on the next frame. */
void process_restart(void) {
    spend(ROUTINE);
    if (!AR0) return;
    struct process *p = EDIT(struct process, AR0);
    p->routine = AR1;
    p->running = (int32_t)AR1;
    p->step = 0;
    p->wait = p->countdown = 1;
    p->stack = R0 = AR0 + offsetof(struct process, stack_words) / 4;
}

/* ---- finding them ------------------------------------------------------------------------------ */

/* The first process whose id is R0 in the bits of R1: AR0, with carry set. Carry is clear if there is none, and AR0
 * and R2 are left with the last one looked at. */
static void process_find(void) {
    spend(ROUTINE);
    R0 &= R1;
    for (uint32_t at = run_list; at; at = process_at(at)->next) {
        if (at != run_list) spend(29);
        if (!process_at(at)->running) continue;
        AR0 = REF(at);
        R2 = process_at(at)->id & R1;
        if (R2 == R0) {
            set_flag(CARRY, 1);
            return;
        }
    }
    set_flag(CARRY, 0);
}

/* The first process whose id is R0 & R1: AR0, with carry set and zero clear, or AR0 = 0 and the other way round. */
void process_find_exact(void) {
    spend(ROUTINE);
    R0 &= R1;
    uint32_t found = 0;
    for (uint32_t at = run_list; at && !found; at = process_at(at)->next) {
        if (at != run_list) spend(37);
        if (process_at(at)->running && process_at(at)->id == R0) found = REF(at);
    }
    AR0 = found;
    set_flag(CARRY, found != 0);
    set_flag(ZERO, found == 0);
}

/* ---- in one call ------------------------------------------------------------------------------- */

/* The game reaches the routines above through a second set of entry points. */
static void through(void (*routine)(void)) {
    spend(ROUTINE);
    routine();
}

void process_start(uint32_t routine, uint32_t id) {
    AR2 = routine;
    R2 = id;
    spend(ROUTINE);
    process_create(routine);
}

/* Starts a process in place of any that has its id. R0 to R2 are kept; zero is set if there was no room. */
void process_replace(uint32_t routine, uint32_t id) {
    spend(ROUTINE);
    uint32_t r0 = R0, r1 = R1, r2 = R2;
    for (;;) {
        R0 = id;
        R1 = 0xFFFF;
        through(process_find);
        if (!(FLAGS & CARRY)) break;
        AR2 = AR0;
        through(process_kill);
        spend(29);
    }
    process_start(routine, id);
    R0 = r0;
    R1 = r1;
    R2 = r2;
    set_flag(ZERO, AR0 == 0);
}

/* Starts a process unless there is one with its id already. */
void process_start_once(uint32_t routine, uint32_t id) {
    spend(ROUTINE);
    R0 = id;
    R1 = 0xFFFF;
    through(process_find);
    if (!(FLAGS & CARRY)) process_start(routine, id);
}

/* The process with an id: AR0, with zero set if there is none. */
void process_find_id(uint32_t id) {
    R0 = id;
    R1 = 0xFFFFFFFFu;
    spend(ROUTINE);
    through(process_find_exact);
}
void process_start_as_this(uint32_t routine) {      /* with the running one's id */
    AR2 = routine;
    spend(2 * ROUTINE);
    R2 = SELF->id;
    process_create(routine);
}
void process_kill_like(uint32_t id, uint32_t mask) {       /* every one whose id has these bits */
    R0 = id;
    R1 = mask;
    through(process_kill_all);
}
void process_kill_id(uint32_t id) { process_kill_like(id, 0xFFFFFFFFu); }

/* ---- the running process's stack ----------------------------------------------------------------- */

void process_push(uint32_t value) {
    spend(ROUTINE);
    struct process *self = EDIT(struct process, AR7);
    *EDIT(uint32_t, self->stack) = value;
    AR0 = ++self->stack;
}

static uint32_t process_pop(void) {
    spend(ROUTINE);
    struct process *self = EDIT(struct process, AR7);
    AR0 = --self->stack;
    return *VIEW(uint32_t, AR0);
}

/* ---- where they stand in the game ---------------------------------------------------------------- */

PORT(8c087e40, 7900) { process_create(c->r[4]); }
PORT(8c088020, 24)   { spend(ROUTINE); process_edit(ADDRESS(AR7))->tag = c->r[4]; }
PORT(8c088280, 600)  { process_free(c->r[4]); }
PORT(8c088380, 36000) { (void)c; process_kill_others(); }
PORT(8c088400, 624)  { (void)c; process_kill(); }
PORT(8c088440, 48)   { (void)c; process_end(); }
PORT(8c088460, 24)   { (void)c; process_end_self(); }
PORT(8c0884a0, 1900) { (void)c; process_find(); }
PORT(8c088560, 2400) { (void)c; process_find_exact(); }
PORT(8c0887e0, 24)   { (void)c; process_restart(); }
PORT(8c088880, 12000) { process_replace(c->r[4], c->r[5]); }
PORT(8c0889c0, 36000) { (void)c; process_kill_all(); }

PORT(8c150a60, 7924) { process_start(c->r[4], c->r[5]); }
PORT(8c150aa0, 7924) { (void)c; spend(ROUTINE); process_create(AR2); }
PORT(8c150ac0, 1924) { (void)c; through(process_find); }
void process_stop(void) { through(process_kill); }
PORT(8c150ae0, 648)  { (void)c; process_stop(); }
PORT(8c150b00, 2448) { (void)c; process_find_id(R0); }
PORT(8c150b20, 2424) { (void)c; through(process_find_exact); }
PORT(8c150b40, 72)   { (void)c; spend(ROUTINE); through(process_end_self); }
PORT(8c150b60, 48)   { (void)c; through(process_end_self); }
PORT(8c150b80, 48)   { (void)c; through(process_restart); }
PORT(8c0a8300, 72)   { spend(ROUTINE); AR1 = c->r[4]; through(process_restart); }
PORT(8c150be0, 36024) { (void)c; through(process_kill_all); }

/* The one with an id, but R0 and R1 stay: carry says whether there is one. */
void process_look_for(uint32_t id) {
    uint32_t r0 = R0, r1 = R1;
    spend(ROUTINE);
    R0 = id;
    R1 = 0xFFFF;
    through(process_find);
    R0 = r0;
    R1 = r1;
}
PORT(8c065a20, 1950) { process_look_for(c->r[4]); }
/* From the process AR0 on, one with the id R0 that belongs to the object AR6: carry, or zero and AR0 is 0. */
static void process_find_own(void) {
    spend(ROUTINE);
    for (uint32_t at = ADDRESS(AR0); at; at = process_at(at)->next) {
        if (process_at(at)->running) {
            AR0 = REF(at);
            R2 = process_at(at)->id;
            if (R2 == R0 && process_at(at)->ar6 == AR6) {
                FLAGS = (FLAGS | CARRY) & ~(uint32_t)ZERO;
                return;
            }
        }
        if (process_at(at)->next) spend(35);
    }
    AR0 = 0;
    FLAGS = (FLAGS & ~(uint32_t)CARRY) | ZERO;
}
PORT(8c088720, 2400) { (void)c; process_find_own(); }
PORT(8c150c40, 2448) { (void)c; R0 = R1 & R0; through(process_find_own); }
void process_kill_own(uint32_t id) {
    spend(ROUTINE);
    ref ar0 = AR0;
    R2 = id;
    process_find_id(id);
    while (!(FLAGS & ZERO)) {
        if (EDIT(struct process, AR0)->ar6 == AR6) {
            AR2 = AR0;
            through(process_kill);
            spend(35);
            process_find_id(id);
            continue;
        }
        set_flag(ZERO, !AR0);
        if (!AR0) break;
        R1 = 0xFFFFFFFFu;
        R0 = id;
        through(process_find_own);
        if (!(FLAGS & ZERO)) spend(51);
    }
    AR0 = ar0;
}
PORT(8c150c80, 40000) { (void)c; process_kill_own(R0); }
/* Ends every process with an id. */
void process_kill_all_of(uint32_t id) {
    spend(ROUTINE);
    uint32_t r1 = R1, ar0 = AR0, ar2 = AR2;
    for (;;) {
        R0 = id;
        R1 = 0xFFFF;
        through(process_find);
        if (!(FLAGS & CARRY)) break;
        AR2 = AR0;
        through(process_kill);
        spend(24);
    }
    AR2 = ar2;
    AR0 = ar0;
    R1 = r1;
}
PORT(8c065940, 40000) { process_kill_all_of(c->r[4]); }

/* The running process forgets where it was to return to. */
void process_forget_callers(void) {
    spend(ROUTINE);
    R0 = SELF->stack = AR7 + offsetof(struct process, stack_words) / 4;
}
PORT(8c136500, 24) { (void)c; process_forget_callers(); }

/* Its registers go on its own stack, and come back. */
#define W0E4 REGISTER(0x8C2F30E4u)
#define W0E8 REGISTER(0x8C2F30E8u)
void registers_aside(void) {
    spend(ROUTINE);
    const uint32_t kept[] = {R0, R1, R2, R3, R4, R5, AR1, AR2, AR3, W0E4, W0E8};
    for (unsigned i = 0; i < sizeof kept / 4; i++) process_push(kept[i]);
}
PORT(8c093120, 288) { (void)c; registers_aside(); }
void registers_back(void) {
    spend(ROUTINE);
    W0E8 = process_pop();
    W0E4 = process_pop();
    AR3 = process_pop();
    AR2 = process_pop();
    AR1 = process_pop();
    R5 = process_pop();
    R4 = process_pop();
    R3 = process_pop();
    R2 = process_pop();
    R1 = process_pop();
    R0 = process_pop();
}
PORT(8c0931c0, 288) { (void)c; registers_back(); }

/* AR1 goes on the process's stack and the others on the arcade's, around a routine that makes an object. Whatever that
 * one leaves on the arcade's stack stays there. Zero is set if there is no object in AR0. */
static void keep_ar1(void) {
    AR0 = SELF->stack;
    *EDIT(uint32_t, AR0) = AR1;
    SELF->stack = ++AR0;
}
static void give_ar1_back(void) {
    AR1 = *VIEW(uint32_t, --SELF->stack);
    set_flag(ZERO, !AR0);
}
void put_aside_too(void) {
    spend(ROUTINE);
    keep_ar1();
    stack_push(R1);
    stack_push(R3);
    stack_push(R4);
}
PORT(8c094160, 24) { (void)c; put_aside_too(); }
void take_back_too(void) {
    spend(ROUTINE);
    uint32_t left = stack_pop();
    R4 = stack_pop();
    R3 = stack_pop();
    R1 = stack_pop();
    stack_push(left);
    give_ar1_back();
}
PORT(8c0941e0, 24) { (void)c; take_back_too(); }
void put_aside_for_text(void) {
    spend(ROUTINE);
    keep_ar1();
    stack_push(R0);
    stack_push(R1);
    stack_push(R2);
    stack_push(R3);
    stack_push(R4);
    stack_push(R6);
}
PORT(8c0942a0, 24) { (void)c; put_aside_for_text(); }
void take_back_after_text(void) {
    spend(ROUTINE);
    R6 = stack_pop();
    R4 = stack_pop();
    R3 = stack_pop();
    R2 = stack_pop();
    R1 = stack_pop();
    R0 = stack_pop();
    give_ar1_back();
}
PORT(8c094360, 24) { (void)c; take_back_after_text(); }

/* The process goes back to where it was called from: a step in the top byte, and the routine. A plain address has 8C
 * there, and that is step 0. */
void process_return(kr_ctx *c) {
    spend(ROUTINE);
    struct process *self = SELF;
    AR0 = --self->stack;
    uint32_t back = *VIEW(uint32_t, AR0), step = back >> 24;
    self->step = step > 139 ? step - 140 : step;
    R0 = back & 0xFFFFFF;
    port_go_on(c, R0);
}
PORT(8c088300, 24) { process_return(c); }
PORT(8c065ba0, 9900) { process_start_once(c->r[4], c->r[5]); }

PORT(8c065f00, 7950) { process_start_as_this(c->r[4]); }

PORT(8c065aa0, 24) { process_push(c->fr[4]); }
PORT(8c065ae0, 24) { c->fr[0] = process_pop(); }
PORT(8c065b20, 24) { process_push(c->r[4]); }
PORT(8c065b60, 24) { c->r[0] = process_pop(); }
