/* Objects: whatever has a place in the world, from a fighter to a drop of blood.
 *
 * An object is a tree of parts, the pieces of its model. Parts that have to be found again carry a number, and the
 * object keeps a table of them. A part can have a motion, which moves it, turns it and changes its mesh by a script.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

/* Virtual time for clearing words the way the game's loops do: four at a time, then one at a time. */
static void spend_clearing(int words, unsigned four, unsigned one) {
    for (; words > 3; words -= 4)
        if (words > 7) spend(four);
    for (; words > 1; words--) spend(one);
}

/* ---- motions ----------------------------------------------------------------------------------- */

static ref motion_create(void) {
    spend(ROUTINE);
    uint32_t ar0 = AR0;
    ref motion = store_take(motion_store);
    AR0 = ar0;
    if (motion) {
        *MOTION(motion) = (struct motion){.owner = AR7};
        spend_clearing(6, 11, 5);
        spend_clearing(13, 11, 5);
        R0 = 0;
    }
    AR1 = motion;
    set_flag(ZERO, !motion);
    return motion;
}

static void motion_free(ref motion) {
    spend(ROUTINE);
    if (!motion) game_error();
    set_flag(ZERO, !motion);
    if (motion) store_put(motion_store, motion);
}

/* Gives a motion a script to start on the next frame. */
static void motion_set_script(ref motion, ref script) {
    spend(ROUTINE);
    MOTION(motion)->script = script;
    MOTION(motion)->next = 0;
    MOTION(motion)->wait = 0;
    R0 = 0;
}

/* ---- trails: small extra pieces kept on a chain of their own ---------------------------------------- */

#define spare_effects  GLOBAL(ref, 0x8C32FFDCu)
#define effects_in_use GLOBAL(int32_t, 0x8C335760u)

static void part_free_effects(ref part) {
    spend(ROUTINE);
    ref first = PART(part)->effects;
    R0 = first;
    if (!first) return;
    ref last = first;
    for (;;) {
        effects_in_use--;
        ref next = *VIEW(ref, last);
        if (!next) break;
        last = next;
        spend(15);
    }
    *EDIT(ref, last) = spare_effects;
    spare_effects = R0 = first;
}

/* ---- parts ------------------------------------------------------------------------------------- */

ref part_create(void) {
    spend(ROUTINE);
    ref part = store_take(part_store);
    if (part) {
        *PART(part) = (struct part){0};
        spend_clearing(12, 11, 5);
        spend_clearing(7, 11, 5);
        list_of_all(part, part, PART_SIBLINGS, sizeof(struct part) / 4, 0);
    }
    AR0 = part;
    set_flag(ZERO, !part);
    return part;
}

/* Frees a part and all that hang from it, and takes them out of the object's table. */
void part_free(ref part, ref object) {
    spend(ROUTINE);
    if (!part) game_error();
    set_flag(ZERO, !part);
    if (!part) return;
    struct part *p = PART(part);
    R1 = p->number;
    if ((int32_t)p->number > 0 && object && OBJECT(object)->numbered)
        *EDIT(ref, OBJECT(object)->numbered + p->number) = 0;
    if (p->siblings.list) {
        list_remove(part, PART_SIBLINGS);
    } else if (p->siblings.next) {
        if (p->siblings.next != object) game_error();
        OBJECT(object)->parts = 0;
    }
    while (p->children.last) {
        part_free(p->children.last, object);
        spend(19);
    }
    if (p->effects) part_free_effects(part);
    ref motion = p->motion;
    set_flag(ZERO, !motion);
    if (motion) {
        p->motion = 0;
        motion_free(motion);
    }
    AR0 = part;
    store_put(part_store, part);
    set_flag(CARRY, 0);
}

/* The object a part belongs to. */
static ref part_object(ref part) {
    spend(ROUTINE);
    while (VIEW(struct part, part)->siblings.list) {
        part = VIEW(struct part, part)->siblings.list;
        spend(12);
    }
    R0 = VIEW(struct part, part)->siblings.next;
    return R0;
}

/* Writes a part and those below it into the object's table, or out of it. */
#define keep_hidden_parts GLOBAL(int32_t, 0x8C316240u)
static void part_forget(ref part, ref object) {
    spend(ROUTINE);
    const struct part *p = VIEW(struct part, part);
    R0 = p->number;
    if ((int32_t)p->number <= 0) return;
    R1 = p->flags;
    *EDIT(uint32_t, OBJECT(object)->numbered + p->number) = keep_hidden_parts && p->flags & 0x100 ? 0xFFFFFFFFu : 0;
    for (ref child = R0 = p->children.last; child; child = R0) {
        part_forget(child, object);
        R0 = VIEW(struct part, child)->siblings.previous;
        if (R0) spend(16);
    }
}

/* Takes a part and those below it off its object without freeing them. */
static void part_detach(ref part, ref object) {
    spend(ROUTINE);
    if (!part) game_error();
    set_flag(ZERO, !part);
    if (!part) return;
    const struct part *p = VIEW(struct part, part);
    R0 = p->number;
    if ((int32_t)p->number > 0 && (R0 = object) && (R0 = OBJECT(object)->numbered)) part_forget(part, object);
    R0 = p->siblings.list;
    if (p->siblings.list) {
        list_remove(part, PART_SIBLINGS);
    } else if ((R0 = p->siblings.next)) {
        if (p->siblings.next != object) game_error();
        R0 = OBJECT(object)->parts = 0;
    }
}

static void part_set_mesh(ref part, ref mesh) {
    spend(ROUTINE);
    PART(part)->mesh = mesh;
}

/* How a part and those below it are drawn is the low four bits of the top byte of their flags. */
static void part_set_draw_mode(ref part, uint32_t mode) {
    spend(ROUTINE);
    R1 = (PART(part)->flags & 0xF0FFFFFFu) | mode;
    PART(part)->flags = R1;
}

/* A part for one mesh. The mesh begins with a number and flags. */
static ref part_from_mesh(ref mesh) {
    ref part = part_create();
    if (part) {
        uint32_t head = *VIEW(uint32_t, mesh);
        PART(part)->mesh = mesh;
        PART(part)->number = (uint32_t)((int32_t)head >> 20);
        PART(part)->flags = R0 = (head & 0xFFFFF) | 0x8000000;
        set_flag(ZERO, 0);
    }
    return part;
}

/* The parts of a whole model, which lists its pieces depth first in AR1. */
struct piece { uint32_t head, unknown4[2]; struct vector position; uint32_t unknown18[2]; };
enum { NOTHING_BELOW = 8, LAST_ONE = 16 };
static ref parts_from_model(void) {
    spend(ROUTINE);
    ref part = part_create();
    if (part) {
        const struct piece *piece = VIEW(struct piece, AR1);
        struct part *p = PART(part);
        p->mesh = AR1;
        p->position = piece->position;
        p->number = (uint32_t)((int32_t)piece->head >> 20);
        p->flags = R0 = (piece->head & 0xFFFFF) | 0x8000000;
        AR1 += sizeof(struct piece) / 4;
        while (!(p->flags & NOTHING_BELOW)) {
            ref child = parts_from_model();
            if (!child) {
                spend(ROUTINE);
                part_free(part, part_object(part));
                part = 0;
                break;
            }
            list_prepend(part, child);
            R0 = VIEW(struct part, child)->flags;
            if (R0 & LAST_ONE) break;
            spend(73);
        }
    }
    AR0 = part;
    set_flag(ZERO, !part);
    return part;
}

/* The highest number among a part and those below it, or `highest` if that is more. */
static uint32_t highest_number(ref part, uint32_t highest) {
    spend(ROUTINE);
    const struct part *p = VIEW(struct part, part);
    if ((int32_t)p->number > (int32_t)highest) highest = p->number;
    if (p->children.last) {
        spend(ROUTINE);
        for (ref child = p->children.last; child; child = VIEW(struct part, child)->siblings.previous) {
            highest = highest_number(child, highest);
            spend(32);
        }
    }
    return highest;
}

static void write_numbers(ref part, ref table) {
    spend(ROUTINE);
    const struct part *p = VIEW(struct part, part);
    if ((int32_t)p->number > 0) *EDIT(ref, table + p->number) = part;
    if (p->children.last) {
        spend(ROUTINE);
        for (ref child = p->children.last; child; child = VIEW(struct part, child)->siblings.previous) {
            write_numbers(child, table);
            spend(32);
        }
    }
}

/* The part with a number, found by looking through the tree. */
static ref part_find(ref part, uint32_t number) {
    spend(ROUTINE);
    const struct part *p = VIEW(struct part, part);
    if (p->number == number) return part;
    if (p->children.last) {
        spend(ROUTINE);
        for (ref child = p->children.last; child; child = VIEW(struct part, child)->siblings.previous) {
            ref found = part_find(child, number);
            if (found) return found;
            spend(32);
        }
    }
    return 0;
}

/* The part of the object with a number, from its table. */
ref part_with(ref object, uint32_t number) {
    spend(ROUTINE);
    ref table = OBJECT(object)->numbered;
    ref part = table ? *VIEW(ref, table + number) : 0;
    set_flag(ZERO, !part);
    return part;
}

/* That part's motion as well: AR0 and AR1. Zero is set if either is missing. */
static void part_and_motion_with(uint32_t number) {
    AR0 = part_with(AR6, number);
    if ((int32_t)AR0 <= 0) return;
    AR1 = VIEW(struct part, AR0)->motion;
    set_flag(ZERO, !AR1);
}

/* ---- objects ----------------------------------------------------------------------------------- */

ref object_create(void) {
    spend(ROUTINE);
    ref object = store_take(object_store);
    if (object) {
        *OBJECT(object) = (struct object){.owner = AR7, .scale = {1.0f, 1.0f, 1.0f}};
        spend_clearing(21, 15, 6);
        spend_clearing(12, 11, 5);
        R0 = 0;
    }
    AR0 = object;
    set_flag(ZERO, !object);
    return object;
}

static void object_stop(ref object) {
    spend(ROUTINE);
    R0 = VIEW(struct object, object)->moving.list;
    if (R0) list_remove(object, offsetof(struct object, moving) / 4);
}

static void object_hide(ref object) {
    spend(ROUTINE);
    R0 = VIEW(struct object, object)->shown.list;
    if (!R0) return;
    spend(ROUTINE);
    list_remove(object, offsetof(struct object, shown) / 4);
}

void object_free(ref object) {
    spend(ROUTINE);
    set_flag(ZERO, !object);
    if (object) {
        object_stop(object);
        object_hide(object);
        struct object *o = OBJECT(object);
        if (o->numbered) heap_give(o->numbered);
        R0 = o->numbered = 0;
        set_flag(ZERO, !o->parts);
        if (o->parts) part_free(o->parts, object);
        AR0 = object;
        store_put(object_store, object);
    }
    set_flag(CARRY, 0);
}

/* Makes the object's table of numbered parts. Zero is set if it has none. */
int object_number_parts(ref object) {
    spend(ROUTINE);
    struct object *o = OBJECT(object);
    if (o->numbered) heap_give(o->numbered);
    R1 = highest_number(o->parts, 0);
    set_flag(CARRY, 0);
    if (R1) {
        ref table = o->numbered = heap_take(R1 + 1);
        if (table) {
            memset(port_edit(ADDRESS(table), (R1 + 1) * 4), 0, (R1 + 1) * 4);
            spend_clearing((int)R1 + 1, 15, 6);
            *EDIT(uint32_t, table) = R1;
            write_numbers(o->parts, table);
            set_flag(CARRY, 0);
        }
    }
    AR0 = object;
    R0 = o->numbered;
    R1 = 0;
    set_flag(ZERO, !o->numbered);
    return o->numbered != 0;
}

/* Gives a part a motion if it has none: AR1. */
static ref part_add_motion(ref part) {
    spend(ROUTINE);
    R0 = VIEW(struct part, part)->motion;
    if (R0) {
        set_flag(ZERO, 0);
        return R0;
    }
    return PART(part)->motion = motion_create();
}

/* Gives every numbered part a motion. Zero is set if they run out. */
int object_add_motions(ref object) {
    spend(ROUTINE);
    ref at = VIEW(struct object, object)->numbered;
    uint32_t kept = AR1;
    int ok = 1;
    R1 = *VIEW(uint32_t, at);
    do {
        ref part = *VIEW(ref, ++at);
        R0 = part;
        if ((int32_t)part > 0 && !part_add_motion(part)) ok = 0;
        if (!ok) break;
        if ((int32_t)--R1 > 0) spend(29);
    } while ((int32_t)R1 > 0);
    if (ok) {
        R0 = 1;
        set_flag(ZERO, 0);
    }
    AR0 = object;
    AR1 = kept;
    return ok;
}

/* ---- where they stand in the game: motions, effects and parts ------------------------------------------ */

PORT(8c0666c0, 80) { (void)c; motion_create(); }
PORT(8c066820, 48) { (void)c; motion_free(AR0); }
PORT(8c06aa80, 24) { (void)c; motion_set_script(AR1, R0); }
PORT(8c151120, 600) { (void)c; part_free_effects(AR0); }

PORT(8c0668c0, 110) { (void)c; part_create(); }
PORT(8c066ac0, 24) { (void)c; part_set_draw_mode(AR0, R0); }
PORT(8c066d40, 200) { (void)c; AR6 = part_object(AR0); }
PORT(8c0672a0, 15000) { (void)c; part_free(AR0, AR6); }
PORT(8c066f00, 3000) { (void)c; part_forget(AR0, AR6); }
PORT(8c067040, 3000) { (void)c; part_detach(AR0, AR6); }
PORT(8c066e80, 3300) { (void)c; spend(ROUTINE); part_detach(AR0, part_object(AR0)); }
PORT(8c067220, 15000) { (void)c; spend(ROUTINE); part_free(AR0, part_object(AR0)); }
PORT(8c0682c0, 24) { (void)c; part_set_mesh(AR0, R0); }
PORT(8c068200, 134) { (void)c; spend(ROUTINE); part_from_mesh(AR1); }
PORT(8c068400, 20000) { (void)c; parts_from_model(); }
PORT(8c069fa0, 104) { (void)c; part_add_motion(AR0); }
PORT(8c06a480, 24) { (void)c; AR0 = part_with(AR6, R0); }
PORT(8c06a520, 24) { (void)c; part_and_motion_with(R0); }
PORT(8c06a500, 48) { (void)c; spend(ROUTINE); R0 = 1; part_and_motion_with(1); }
PORT(8c06a280, 9000) {
    (void)c;
    spend(ROUTINE);
    ref root = VIEW(struct object, AR6)->parts;
    AR0 = part_find(root, R0);
    if (AR0 != root) R0 = AR0 ? 0x8C06A340u : 0;                   /* the walk's own routine, or none left to look at */
    set_flag(CARRY, AR0 != 0);
    set_flag(ZERO, !AR0);
}

/* ---- and objects ---------------------------------------------------------------------------------- */

PORT(8c067500, 160) { (void)c; object_create(); }
PORT(8c067cc0, 18000) { (void)c; object_free(AR0); }
PORT(8c067c60, 18000) { (void)c; uint32_t ar0 = AR0; spend(ROUTINE); object_free(AR6); AR0 = ar0; }
PORT(8c0671a0, 18000) { (void)c; uint32_t ar0 = AR0; spend(2 * ROUTINE); object_free(part_object(ar0)); AR0 = ar0; }
PORT(8c067ea0, 18000) { (void)c; spend(ROUTINE); if (R1 == VIEW(struct object, AR0)->kind) object_free(AR0); set_flag(CARRY, 0); }
PORT(8c067bc0, 72) { (void)c; object_hide(AR0); }
PORT(8c067c00, 48) { (void)c; spend(ROUTINE); list_remove(AR0, 0); }
PORT(8c068180, 48) { (void)c; object_stop(AR0); }
PORT(8c068140, 72) { (void)c; spend(ROUTINE); AR0 = AR6; object_stop(AR0); }
PORT(8c069da0, 20000) { (void)c; object_number_parts(AR0); }
PORT(8c06a020, 6000) { (void)c; object_add_motions(AR0); }
PORT(8c06a140, 26000) { (void)c; spend(ROUTINE); if (object_number_parts(AR0)) object_add_motions(AR0); }

/* The lists objects are drawn from. */
PORT(8c0676c0, 48) { (void)c; spend(ROUTINE); list_append(world_objects, AR0); }
PORT(8c0677e0, 48) { (void)c; spend(ROUTINE); list_prepend(list_7170, AR0); }
PORT(8c067840, 48) { (void)c; spend(ROUTINE); list_prepend(list_7184, AR0); }
PORT(8c067a80, 48) { (void)c; spend(ROUTINE); list_append(list_7174, AR0); }
PORT(8c067ae0, 48) { (void)c; spend(ROUTINE); list_prepend(list_7174, AR0); }
PORT(8c0680e0, 48) { (void)c; spend(ROUTINE); list_append(moving_objects, AR0); }
PORT(8c067660, 72) { (void)c; spend(2 * ROUTINE); list_append(world_objects, AR6); }
PORT(8c068080, 72) {
    (void)c;
    spend(ROUTINE);
    R0 = VIEW(struct object, AR6)->moving.list;
    if (R0) return;
    AR0 = AR6;
    spend(ROUTINE);
    list_append(moving_objects, AR0);
}

/* Flat pictures: drawn at depth 1, with flags that say so. */
static void show_flat(ref list, ref object, uint32_t flags) {
    spend(ROUTINE);
    OBJECT(object)->flags |= flags;
    OBJECT(object)->position.z = 1.0f;
    list_prepend(list, object);
}
PORT(8c0678a0, 48) { (void)c; show_flat(list_7178, AR0, 0xA2); }
PORT(8c067940, 48) { (void)c; show_flat(list_717c, AR0, 0xA2); }
PORT(8c0679e0, 48) { (void)c; show_flat(list_7180, AR0, 0xC2); }

/* Finding one by its kind. */
PORT(8c068020, 24) { (void)c; spend(ROUTINE); set_flag(CARRY, R1 == VIEW(struct object, AR0)->kind); }
