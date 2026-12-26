/* The memory card menu and its modal prompts. The process keeps the text objects until the next page.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum {
    MISSING_PAGE = 0x8C090F80u, LOAD_PAGE = 0x8C091160u, CONFIRM_PAGE = 0x8C091340u,
    SAVE_PAGE = 0x8C091500u, ERASE_PAGE = 0x8C0917A0u, CARD_MENU = 0x8C091A40u,
    CARD_SAVE = 0, CARD_LOAD, CARD_ERASE, CARD_CHECK
};
#define card_status GLOBAL(int32_t, 0x8C21FD4Cu)
#define card_result GLOBAL(int32_t, 0x8C319358u)
#define free_blocks GLOBAL(int32_t, 0x8C31935Cu)
#define card_cursor REGISTER(0x8C33633Cu)
#define directions  REGISTER(0x8C2F3088u)

/* Centred menu text, a little further forward than its bar. */
static void card_text(kr_ctx *c) {
    spend(ROUTINE);
    port_call(c, 0x8C158440u);
    OBJECT(AR0)->position.z = 1.1f;
}
PORT(8c090ee0, 81000) { card_text(c); }

static ref line(kr_ctx *c, uint32_t text, float y) {
    c->r[4] = text;
    c->fr[4] = kr_f_bits(y);
    card_text(c);
    return AR0;
}

static ref prompt(kr_ctx *c, uint32_t text, float y) {
    ref object = line(c, text, -40.0f);
    OBJECT(object)->position.y = y;
    return object;
}

static void clear_page(kr_ctx *c) {
    spend(ROUTINE);
    port_call(c, 0x8C164CC0u);                     /* free the text held by this process */
    menu_lines_free();                              /* and the bars */
}
PORT(8c090f60, 800000) { clear_page(c); }

static void dismiss(kr_ctx *c) {
    clear_page(c);
    menu_lines_free();
}

static int accepted(kr_ctx *c) {
    port_call(c, 0x8C158060u);
    return c->r[0] != 0;
}

static int cancelled(kr_ctx *c) {
    port_call(c, 0x8C158040u);
    return c->r[0] != 0;
}

static int card_present(kr_ctx *c) {
    port_call(c, 0x8C05EB60u);                     /* zero means that a save exists */
    return !c->r[0];
}

static int32_t card_step(kr_ctx *c, unsigned command) {
    c->r[4] = command;
    port_call(c, 0x8C05EBC0u);
    return (int32_t)c->r[0];
}

/* A disconnected, unformatted or full memory card. */
static void missing_card(kr_ctx *c) {
    spend(ROUTINE);
    if (step_now()) {
        if (accepted(c)) process_return(c);
        else process_sleep(1, MISSING_PAGE, 2);
        return;
    }
    if (!card_result) {
        process_return(c);
        return;
    }
    switch (card_status) {
    case -1:
        prompt(c, 0x8C17BAACu, -60);                /* port A, extension 1 */
        prompt(c, 0x8C17BAC8u, -40);
        prompt(c, 0x8C17BADCu, -20);
        prompt(c, 0x8C17BAF8u, 0);
        break;
    case -2: prompt(c, 0x8C17BB14u, -40); break;
    case -3: prompt(c, 0x8C17BB28u, -40); break;
    }
    prompt(c, 0x8C17BB44u, 20);
    process_sleep(1, MISSING_PAGE, 1);
}
PORT(8c090f80, 500000) { missing_card(c); }

static void status_line(kr_ctx *c, unsigned row, uint32_t text) {
    ref object = prompt(c, text, 20.0f * (float)row - 60.0f);
    SELF->local[row] = object;
}

static void result(kr_ctx *c, uint32_t page, uint32_t text) {
    status_line(c, 2, text);
    status_line(c, 3, 0x8C17BB44u);                /* wait for A */
    process_sleep(1, page, page == LOAD_PAGE ? 2 : 3);
}

static void await_return(kr_ctx *c, uint32_t page) {
    if (accepted(c)) {
        process_return(c);
    } else {
        spend(page == LOAD_PAGE ? 25 : 23);
        process_sleep(1, page, page == LOAD_PAGE ? 2 : 3);
    }
}

static void card_load(kr_ctx *c) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        status_line(c, 1, 0x8C17BB60u);
        if (!card_present(c)) result(c, LOAD_PAGE, 0x8C17BB68u);
        else process_sleep(1, LOAD_PAGE, 1);
        break;
    case 1:
        if (!card_step(c, CARD_LOAD)) {
            spend(21);
            process_sleep(1, LOAD_PAGE, 1);
        } else if (card_status == -4) {
            result(c, LOAD_PAGE, 0x8C17BB78u);     /* corrupt */
        } else {
            port_call_at(c, 0x8C090C40u, 0x8C091242u);
            result(c, LOAD_PAGE, 0x8C17BB90u);
        }
        break;
    default: await_return(c, LOAD_PAGE);
    }
}
PORT(8c091160, 4000000) { card_load(c); }

/* R4 identifies the operation on entry and carries the answer on return. */
static void confirm(kr_ctx *c) {
    spend(ROUTINE);
    if (!step_now()) {
        status_line(c, 1, R4 ? 0x8C17BBB8u : 0x8C17BB9Cu);
        status_line(c, 2, 0x8C17BBC0u);
        status_line(c, 3, 0x8C17BBD0u);
        process_sleep(1, CONFIRM_PAGE, 1);
        return;
    }
    if (accepted(c)) {
        spend(101);
        R4 = 0;
    } else if (cancelled(c)) {
        R4 = 1;
    } else {
        spend(35);
        process_sleep(1, CONFIRM_PAGE, 1);
        return;
    }
    dismiss(c);
    process_return(c);
}
PORT(8c091340, 1300000) { confirm(c); }

static void writing(kr_ctx *c, uint32_t page) {
    if (page == SAVE_PAGE) port_call(c, 0x8C090980u);
    else dismiss(c);
    status_line(c, 1, page == SAVE_PAGE ? 0x8C17BC14u : 0x8C17BBB8u);
    process_sleep(1, page, 2);
}

static void card_write(kr_ctx *c, uint32_t page) {
    spend(ROUTINE);
    int save = page == SAVE_PAGE;
    switch (step_now()) {
    case 0:
        if (save) {
            free_blocks = 0;
            /* The disc build takes the second part of this check through the caller's
             * result pointer in r8. Keep it live while the old service is installed. */
            uint32_t kept = c->r[8];
            c->r[8] = 0x8C31935Cu;
            port_call(c, 0x8C05EB80u);
            c->r[8] = kept;
            free_blocks = (int32_t)c->r[0];
            if (free_blocks == -1 || free_blocks == -2) {
                status_line(c, 1, 0x8C17BBE0u);   /* five free blocks needed */
                result(c, page, 0x8C17BBF8u);
                return;
            }
        }
        if (card_present(c)) {
            R4 = !save;
            process_call(c, confirm, page, 1);
        } else if (save) {
            writing(c, page);
        } else {
            status_line(c, 1, 0x8C17BBB8u);
            result(c, page, 0x8C17BB68u);          /* no file to erase */
        }
        break;
    case 1:
        if (R4 == 1) process_return(c);
        else writing(c, page);
        break;
    case 2:
        if (card_step(c, save ? CARD_SAVE : CARD_ERASE)) {
            result(c, page, 0x8C17BB90u);
        } else {
            spend(save ? 9 : 23);
            process_sleep(1, page, 2);
        }
        break;
    default: await_return(c, page);
    }
}
static void card_save(kr_ctx *c) { card_write(c, SAVE_PAGE); }
static void card_erase(kr_ctx *c) { card_write(c, ERASE_PAGE); }
PORT(8c091500, 4000000) { card_save(c); }
PORT(8c0917a0, 4000000) { card_erase(c); }

static void card_sound(kr_ctx *c, unsigned sound) {
    R2 = sound;
    play_numbered(c);
}

static void card_choices(kr_ctx *c) {
    menu_lines_free();
    for (int y = -85; y <= 75; y += 40) {
        c->r[4] = 0x8C5718CCu;
        c->fr[4] = kr_f_bits(0);
        c->fr[5] = kr_f_bits((float)y);
        c->fr[6] = kr_f_bits(1);
        port_call(c, 0x8C1583A0u);
    }
    c->r[4] = 0x8C337DECu;
    port_call(c, 0x8C158280u);
    OBJECT(AR0)->position.z = 1.1f;
    struct process *p = SELF;
    p->local[10] = line(c, 0x8C17BC1Cu, -88);
    p->local[0] = line(c, 0x8C17C4E4u, 160);
    OBJECT(p->local[0])->position.z = 1.5f;
    p->local[1] = line(c, 0x8C17BC28u, 180);
    OBJECT(p->local[1])->position.z = 1.5f;
    p->local[2] = line(c, 0x8C17BC34u, -44);
    p->local[3] = line(c, 0x8C17BC4Cu, 0);
    p->local[4] = line(c, 0x8C17BC64u, 44);
    p->local[5] = line(c, 0x8C17BC80u, 88);
    process_sleep(1, CARD_MENU, 2);
}

static void card_exit(kr_ctx *c) {
    card_sound(c, 815);
    R1 = 32;
    process_call(c, screen_gets_dark, CARD_MENU, 6);
}

static void card_input(kr_ctx *c) {
    const uint32_t *choice = &SELF->local[2];
    AR0 = choice[0];
    AR4 = choice[1];
    AR5 = choice[2];
    AR6 = choice[3];
    for (int i = 0; i < 4; i++) OBJECT(choice[i])->position.y = (float)(44 * (i - 1));
    if (R5 < 4) AR1 = choice[R5];
    struct object *cursor = OBJECT(card_cursor);
    cursor->position.y = OBJECT(AR1)->position.y - 5.0f;
    PART(cursor->parts)->mesh = AR1 = REF(0x8C337DECu);
    if (directions & 0x101) {
        if (--R5 == UINT32_MAX) R5 = 3;
        card_sound(c, 800);
    }
    if (directions & 0x202) {
        if (++R5 == 4) R5 = 0;
        card_sound(c, 800);
    }
    if (accepted(c) && R5 < 4) {
        if (R5 == 3) {
            card_exit(c);
        } else {
            uint32_t selected = R5;
            card_sound(c, 810);
            dismiss(c);
            process_call(c, selected == 0 ? card_load : selected == 1 ? card_save : card_erase, CARD_MENU, selected + 3);
        }
    } else if (cancelled(c)) {
        card_exit(c);
    } else {
        spend(517);
        process_sleep(1, CARD_MENU, 2);
    }
}

PORT(8c091a40, 4000000) {
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R4 = 0;
        card_sound(c, 810);
        REGISTER(0x8C21FD78u) = 0x8C318C78u;
        REGISTER(0x8C21FD48u) = 512;
        port_call(c, 0x8C15BC40u);
        port_call(c, 0x8C0649A0u);
        if (LEAVE) return;
        port_call(c, 0x8C15CFC0u);
        card_result = card_step(c, CARD_CHECK);
        card_result = card_step(c, CARD_CHECK);
        if (card_result == -1) {
            process_call(c, missing_card, CARD_MENU, 1);
        } else {
            R5 = 3;
            card_choices(c);
        }
        break;
    case 1: card_exit(c); break;
    case 2: card_input(c); break;
    case 3:
    case 4:
    case 5:
        dismiss(c);
        spend(644);
        card_choices(c);
        break;
    default:
        REGISTER(0x8C336488u) = 1;
        port_go_on(c, 0x8C15D060u);
    }
}
