/* The game tick and the arcade scheduler. See process.c for how the slots are allocated and linked.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { SLOTS = 64, ENDED = -1, RUNS_DURING_PAUSE = 17 };
#define FIRST_SLOT    0x8C30CF6Cu
#define run_list      REGISTER(0x8C31546Cu)
#define last_routine  REGISTER(0x8C315470u)

static void run_process(kr_ctx *c, uint32_t address, struct process *p) {
    AR7 = REF(address);
    R4 = p->r4;
    R5 = p->r5;
    R6 = p->r6;
    R7 = p->r7;
    AR4 = p->ar4;
    AR5 = p->ar5;
    AR6 = p->ar6;
    last_routine = R0 = p->routine;
    p->running = (int32_t)p->routine;
    LEAVE = 0;
    port_call_at(c, p->routine, 0x8C08810Cu);

    /* A yield is normal here. Only a slot which ended or was freed by its routine
     * skips the save. The process can have changed its entry point in the meantime. */
    if (!p->running || p->running == ENDED) return;
    struct process *self = SELF;
    p->running = (int32_t)self->routine;
    self->r4 = R4;
    self->r5 = R5;
    self->r6 = R6;
    self->r7 = R7;
    self->ar4 = AR4;
    self->ar5 = AR5;
    self->ar6 = AR6;
    self->wait = (int32_t)AR2;
    p->countdown = (int16_t)AR2;
}

/* Follow links as they stand AFTER each process. One started by another may get
 * its first turn this frame. Keep the next link before freeing an ended slot. */
PORT(8c088060, 4000000) {
    spend(ROUTINE);
    for (uint32_t at = run_list; at;) {
        struct process *p = port_edit(at, sizeof *p);
        uint32_t next;
        if (paused_by && paused_by != ((uint32_t)p->running & 0xFFFFFFu) && p->tag != RUNS_DURING_PAUSE) {
            next = p->next;
        } else {
            p->countdown = (int16_t)(p->countdown - 1);
            if (p->countdown <= 0) run_process(c, at, p);
            next = p->next;
            if (p->running == ENDED) {
                c->r[4] = at;
                port_call(c, 0x8C088280u);
            }
        }
        at = next;
        if (at) spend(148);
    }
    LEAVE = 0;
}

/* Wake the first slot for a given routine and tag. Only the short countdown
 * changes. Its saved wait is left alone until the routine runs. */
PORT(8c088220, 906) {
    spend(ROUTINE);
    unsigned slot = 0;
    for (; slot < SLOTS; slot++) {
        if (slot) spend(14);
        uint32_t at = FIRST_SLOT + (uint32_t)sizeof(struct process) * slot;
        const struct process *p = port_view(at);
        if ((uint32_t)p->running == c->r[4] && p->tag == c->r[5]) {
            EDIT(struct process, REF(at))->countdown = 1;
            break;
        }
    }
    c->r[0] = slot;
}

/* Continue a search for id R0 from AR0 itself. A miss clears AR0. */
PORT(8c088660, 1750) {
    (void)c;
    spend(ROUTINE);
    uint32_t at = ADDRESS(AR0);
    for (;;) {
        const struct process *p = port_view(at);
        if (p->running && (R2 = p->id) == R0) {
            AR0 = REF(at);
            FLAGS = (FLAGS | CARRY) & ~(uint32_t)ZERO;
            return;
        }
        at = p->next;
        if (!at) break;
        spend(27);
    }
    AR0 = 0;
    FLAGS = (FLAGS | ZERO) & ~(uint32_t)CARRY;
}

PORT(8c132820, 4000000) {
    spend(ROUTINE);
    REGISTER(0x8C337B38u) = R0 = 0xFEDCBA98u;
    REGISTER(0x8C337B3Cu) = R0 = 0x8A9DCBEFu;
    port_call(c, 0x8C092220u);                     /* heap */
    if (!LEAVE) port_call(c, 0x8C150BC0u);         /* clear the work area */
    if (!LEAVE) port_call(c, 0x8C066440u);         /* set up object stores */
    if (!LEAVE) port_go_on(c, 0x8C0E13C0u);        /* reset the buttons */
}

PORT(8c088a60, 4000000) {
    spend(ROUTINE);
    REGISTER(0x8C316204u) = 2;
    port_call(c, 0x8C087E00u);                     /* clear processes */
    if (!LEAVE) port_call(c, 0x8C0A8400u);         /* scores */
    if (!LEAVE) port_call(c, 0x8C132820u);
    if (!LEAVE) port_call(c, 0x8C08B5C0u);         /* match */
    if (!LEAVE) port_go_on(c, 0x8C0664A0u);        /* first frame */
}

#define active_player GLOBAL(int8_t, 0x8C3378CFu)
enum { MASK_FIRST = 0x8C15B820u, MASK_SECOND = 0x8C15B8C0u };

static void mask_buttons(kr_ctx *c) {
    if (paused_by)
        port_call(c, REGISTER(0x8C336974u) == 2 ? MASK_FIRST : MASK_SECOND);
    if (REGISTER(0x8C3377BCu) == 1)
        port_call(c, active_player == 1 ? MASK_SECOND : MASK_FIRST);
    if (!practising || REGISTER(0x8C336570u) == 2) return;
    if (active_player == 1) {
        REGISTER(0x8C336204u) = 0;
        if (!second_human) port_call(c, MASK_SECOND);
    } else if (active_player == 2) {
        REGISTER(0x8C336200u) = 0;
        if (!first_human) port_call(c, MASK_FIRST);
    }
}

/* A flash returns to neutral by an eighth of the distance each drawn frame. */
static void fade_glow(void) {
    for (unsigned channel = 0; channel < 3; channel++) {
        uint16_t *level = port_edit(0x8C337C60u + 2 * channel, 2);
        *level = (uint16_t)(*level + ((0x8000 - (int)*level) >> 3));
    }
}

PORT(8c088ae0, 4000000) {
    spend(ROUTINE);
    int draw = c->r[4] == 0;
    mask_buttons(c);
    if (!paused_by) {
        port_call(c, 0x8C0E1020u);
        if (LEAVE) return;
        frames_passed++;
        port_call(c, 0x8C0E12A0u);
        if (LEAVE) return;
    }
    port_call(c, 0x8C1581A0u);                     /* both players' menu buttons */
    if (LEAVE) return;
    port_call(c, 0x8C150BA0u);                     /* this frame's processes */
    if (LEAVE) return;
    if (!paused_by) {
        R0 = fighter_1;
        if (R0) {
            port_call(c, 0x8C12EF40u);             /* keep the fighters inside the ring */
            if (LEAVE) return;
        }
        port_call(c, 0x8C08BC40u);
        if (LEAVE) return;
        port_call(c, 0x8C0664A0u);                 /* advance the objects */
        if (LEAVE) return;
    }
    if (draw) {
        port_call(c, 0x8C066620u);
        if (LEAVE) return;
        if (!paused_by) fade_glow();
    }
    if (paused_by == UINT32_MAX) paused_by = 0;
}
