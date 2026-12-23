/* Lists of the game's objects.
 *
 * An object can be on several lists at once. Each list has its own link somewhere in the object, and says in its head
 * how many words from the object's start that is.
 *
 * The routines leave R0 and RC as the original's do where something may read them afterwards.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* ---- lists that can be walked both ways -------------------------------------------------------- */

/* Makes a list of every object in an array. The last one in memory is the first on the list. */
void list_of_all(ref at, ref object, uint32_t link, uint32_t words, int32_t count) {
    spend(ROUTINE);
    struct list *list = EDIT(struct list, at);
    *list = (struct list){0, 0, link, count};
    set_flag(ZERO, count == 0);
    if (!count) return;
    RC = count > 1 ? 0xFFFFFFFFu : (uint32_t)count;

    list->last = object;
    EDIT(struct link, object + link)->next = 0;
    for (int32_t left = count - 1; left > 0; left--) {
        EDIT(struct link, object + link)->previous = object + words;
        EDIT(struct link, object + link)->list = at;
        EDIT(struct link, object + words + link)->next = object;
        object += words;
        if (left > 1) spend(17);
    }
    EDIT(struct link, object + link)->previous = 0;
    EDIT(struct link, object + link)->list = at;
    list->first = object;
}

void list_append(ref at, ref object) {
    spend(ROUTINE);
    struct list *list = EDIT(struct list, at);
    R0 = list->last;
    *EDIT(struct link, object + list->link) = (struct link){list->last, at, 0};
    if (list->last) EDIT(struct link, list->last + list->link)->next = object;
    else list->first = object;
    list->last = object;
    list->count++;
}

void list_prepend(ref at, ref object) {
    spend(ROUTINE);
    struct list *list = EDIT(struct list, at);
    R0 = list->first;
    *EDIT(struct link, object + list->link) = (struct link){0, at, list->first};
    if (list->first) EDIT(struct link, list->first + list->link)->previous = object;
    else list->last = object;
    list->first = object;
    list->count++;
}

/* Takes an object off the list it is on by that link. */
void list_remove(ref object, uint32_t to_link) {
    spend(ROUTINE);
    struct link *link = EDIT(struct link, object + to_link);
    struct list *list = EDIT(struct list, link->list);
    if (link->next) EDIT(struct link, link->next + to_link)->previous = link->previous;
    else list->last = link->previous;
    if (link->previous) EDIT(struct link, link->previous + to_link)->next = link->next;
    else list->first = link->next;
    list->count--;
    *link = (struct link){0, 0, 0};
    R0 = 0;
}

/* Calls a routine for each object, from the last to the first, with the object in AR0. A routine that returns with
 * carry set stops the walk. AR0 is the object it stopped at, or 0 with zero set. */
static ref walk(ref at, uint32_t routine, void (*visit)(void), kr_ctx *c) {
    spend(ROUTINE);
    ref object = VIEW(struct list, at)->last;
    uint32_t link = VIEW(struct list, at)->link;
    while (object) {
        ref before = VIEW(struct link, object + link)->previous;
        AR0 = object;
        R0 = routine;
        if (visit) visit();
        else port_call(c, routine);
        if (LEAVE) return object;
        if (FLAGS & CARRY) break;
        object = before;
        spend(32);
    }
    if (!object) R0 = 0;
    AR0 = object;
    set_flag(ZERO, object == 0);
    return object;
}
ref list_each(kr_ctx *c, ref at, uint32_t routine) { return walk(at, routine, NULL, c); }

/* The same with a routine that is C already. Its address is what the original leaves in R0. */
ref list_visit(ref at, uint32_t routine, void (*visit)(void)) { return walk(at, routine, visit, NULL); }

/* ---- stores of spare objects: used from the front only -------------------------------------------- */

void store_of_all(ref at, ref object, uint32_t link, uint32_t words, int32_t count) {
    spend(ROUTINE);
    struct store *store = EDIT(struct store, at);
    *store = (struct store){0, link, count};
    if (!count) return;
    RC = count > 1 ? 0xFFFFFFFFu : (uint32_t)count;

    store->first = object;
    for (int32_t left = count - 1; left > 0; left--) {
        *EDIT(struct spare, object + link) = (struct spare){object + words, at};
        object += words;
        if (left > 1) spend(11);
    }
    *EDIT(struct spare, object + link) = (struct spare){0, at};
}

void store_put(ref at, ref object) {
    spend(ROUTINE);
    struct store *store = EDIT(struct store, at);
    R0 = store->first;
    *EDIT(struct spare, object + store->link) = (struct spare){store->first, at};
    store->first = object;
    store->count++;
}

/* Gives 0, with zero set, if the store is empty. Its count is not lowered. */
ref store_take(ref at) {
    spend(ROUTINE);
    struct store *store = EDIT(struct store, at);
    ref object = store->first;
    set_flag(ZERO, object == 0);
    if (object) {
        struct spare *spare = EDIT(struct spare, object + store->link);
        store->first = spare->next;
        *spare = (struct spare){0, 0};
    }
    AR0 = R0 = object;
    return object;
}

PORT(8c06b1e0, 12000) { (void)c; list_of_all(AR3, AR0, AR1, AR2, (int32_t)AR4); }
PORT(8c06b300, 24)    { (void)c; list_append(AR1, AR0); }
PORT(8c06b3e0, 24)    { (void)c; list_prepend(AR1, AR0); }
PORT(8c06b4e0, 24)    { (void)c; list_remove(AR0, AR1); }
PORT(8c06b680, 4000000) { list_each(c, AR0, R0); }   /* that is how all objects are drawn, too: 3 ms */
PORT(8c165c40, 12000) { (void)c; store_of_all(AR3, AR0, AR1, AR2, (int32_t)AR4); }
PORT(8c165d20, 24)    { (void)c; store_put(AR1, AR0); }
PORT(8c165de0, 24)    { (void)c; store_take(AR0); }
