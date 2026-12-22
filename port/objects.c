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
void motion_set_script(ref motion, ref script) {
    spend(ROUTINE);
    MOTION(motion)->script = script;
    MOTION(motion)->next = 0;
    MOTION(motion)->wait = 0;
    R0 = 0;
}

/* ---- trails: small extra pieces kept on a chain of their own ---------------------------------------- */

#define spare_effects  GLOBAL(ref, 0x8C32FFDCu)
#define effects_in_use GLOBAL(int32_t, 0x8C335760u)

/* All of them on the spare chain. */
#define SPARE_EFFECTS 0x000CBFF8u
enum { EFFECTS = 800, EFFECT_WORDS = 7 };
static void effects_init(void) {
    spend(ROUTINE);
    effects_in_use = 0;
    *EDIT(int32_t, scratch_a) = -EFFECT_WORDS;
    ref after = 0;
    for (int i = EFFECTS - 1; i >= 0; i--) {
        ref effect = SPARE_EFFECTS + (ref)i * EFFECT_WORDS;
        *EDIT(ref, effect) = after;
        after = effect;
        if (i < EFFECTS - 1 && i) spend(22);
    }
    AR0 = SPARE_EFFECTS;
    AR1 = scratch_a;
    RC = 0xFFFFFFFFu;
    IR0 = (uint32_t)-EFFECT_WORDS;
    spare_effects = R0 = SPARE_EFFECTS;
}

/* Takes that many effects, or as many as there are, from the spare chain: from AR0 to AR1, and R0 says how many. */
static void effects_take(uint32_t wanted) {
    spend(ROUTINE);
    uint32_t taken = 0;
    ref effect = AR0 = spare_effects;
    while (effect) {
        effects_in_use++;
        AR1 = effect;
        uint32_t *words = &GLOBAL(uint32_t, ADDRESS(effect));
        for (int i = 1; i < EFFECT_WORDS; i++) words[i] = 0;
        effect = words[0];
        if (++taken == wanted) {
            words[0] = 0;
            break;
        }
        if (effect) spend(37);
    }
    if (taken) spare_effects = effect;
    R0 = taken;
    set_flag(ZERO, !taken);
}

static void part_add_effects(ref part, uint32_t wanted) {
    spend(ROUTINE);
    uint32_t kept = AR1;
    effects_take(wanted);
    if (R0) {
        *EDIT(ref, AR1) = PART(part)->effects;
        PART(part)->effects = AR0;
    }
    AR1 = kept;
    set_flag(ZERO, !AR0);
}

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

void part_set_mesh(ref part, ref mesh) {
    spend(ROUTINE);
    PART(part)->mesh = mesh;
}

/* How a part and those below it are drawn is the low four bits of the top byte of their flags. */
static void part_set_draw_mode(ref part, uint32_t mode) {
    spend(ROUTINE);
    R1 = (PART(part)->flags & 0xF0FFFFFFu) | mode;
    PART(part)->flags = R1;
}

/* A whole object at once: its first part is drawn one way and all below it another. */
enum { FIRST_PART_MODE = 0x09000000, OTHER_PART_MODE = 0x0A000000 };
static void part_draw_solid(void) {
    spend(ROUTINE);
    ref part = AR0;
    part_set_draw_mode(part, OTHER_PART_MODE);
    R0 = 0x8C066BE0u;
    R1 = PART(part)->children.last;
    if (R1) list_visit(part, R0, part_draw_solid);
}
static void object_draw_solid(void) {
    spend(ROUTINE);
    ref object = AR0, part = R0 = OBJECT(object)->parts;
    if (part) {
        part_set_draw_mode(part, FIRST_PART_MODE);
        R0 = 0x8C066BE0u;
        R1 = PART(part)->children.last;
        if (R1) list_visit(part, R0, part_draw_solid);
    }
    AR0 = object;
}

/* Clears a flag of a part and all below it. */
static void part_clear_80(void) {
    spend(ROUTINE);
    ref part = AR0;
    PART(part)->flags &= ~0x80u;
    R0 = 0x8C066CE0u;
    R1 = PART(part)->children.last;
    if (R1) list_visit(part, R0, part_clear_80);
}
static void object_clear_80(void) {
    spend(ROUTINE);
    ref object = AR0;
    R0 = OBJECT(object)->parts;
    if (R0) {
        AR0 = R0;
        part_clear_80();
    }
    AR0 = object;
}

/* Puts a part beside another one, below the same part. */
static void part_add_beside(ref part, ref beside) {
    spend(ROUTINE);
    ref above = R0 = PART(beside)->siblings.list;
    if (!above) game_error();
    list_prepend(above ? above : beside, part);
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

/* Shows another model with the parts an object already has: its pieces from AR1 on, by their numbers. */
static void object_change_meshes(void) {
    spend(ROUTINE);
    uint32_t head = R1 = *VIEW(uint32_t, AR1);
    R0 = (uint32_t)((int32_t)head >> 20);
    if (head && object_find_part(AR6, R0)) {
        R0 = AR1;
        part_set_mesh(AR0, AR1);
    }
    AR1 += sizeof(struct piece) / 4;
    if (head & NOTHING_BELOW) return;
    for (;;) {
        object_change_meshes();
        if (R1 & LAST_ONE) break;
        spend(10);
    }
    R1 = head;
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

/* The same for an object, with what the original leaves behind: AR0 and carry, and R0 from its walk. */
ref object_find_part(ref object, uint32_t number) {
    spend(ROUTINE);
    ref root = VIEW(struct object, object)->parts;
    ref found = AR0 = part_find(root, number);
    if (found != root) R0 = found ? 0x8C06A340u : 0;               /* its own routine, or none left to look at */
    set_flag(CARRY, found != 0);
    set_flag(ZERO, !found);
    return found;
}

/* Writes a part and those below it into the table at AR1. */
static void part_enter(void) {
    spend(ROUTINE);
    ref part = AR0;
    R0 = PART(part)->number;
    if ((int32_t)R0 > 0) *EDIT(ref, AR1 + R0) = part;
    R0 = 0x8C069D00u;
    R1 = PART(part)->children.last;
    if (R1) list_visit(part, R0, part_enter);
    set_flag(CARRY, 0);
}

/* The highest number in R1, the way the original looks for it. */
static void part_highest(void) {
    spend(ROUTINE);
    ref part = AR0;
    if ((int32_t)R1 < (int32_t)PART(part)->number) R1 = PART(part)->number;
    R0 = PART(part)->children.last;
    if (R0) {
        R0 = 0x8C069B60u;
        list_visit(part, R0, part_highest);
    }
    set_flag(CARRY, 0);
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

/* The motion of the part with that number: AR1, with zero set if there is none. */
static void motion_with(uint32_t number) {
    spend(ROUTINE);
    ref at = OBJECT(AR6)->numbered;
    if ((int32_t)at > 0) {
        at = *VIEW(ref, at + number);
        if ((int32_t)at > 0) at = VIEW(struct part, at)->motion;
    }
    AR1 = at;
    set_flag(ZERO, (int32_t)at == 0);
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
PORT(8c06a280, 9000) { (void)c; object_find_part(AR6, R0); }
PORT(8c06a3e0, 24) { (void)c; motion_with(R0); }
PORT(8c066b20, 12000) { (void)c; object_draw_solid(); }
PORT(8c066be0, 12000) { (void)c; part_draw_solid(); }
PORT(8c066c60, 12000) { (void)c; object_clear_80(); }
PORT(8c066ce0, 12000) { (void)c; part_clear_80(); }
PORT(8c066dc0, 48) { (void)c; spend(ROUTINE); list_prepend(AR1, AR0); }
PORT(8c066de0, 72) { (void)c; part_add_beside(AR0, AR1); }
PORT(8c068300, 120000) { (void)c; object_change_meshes(); }
PORT(8c069b60, 12000) { (void)c; part_highest(); }
PORT(8c069d00, 12000) { (void)c; part_enter(); }
PORT(8c150da0, 17700) { (void)c; effects_init(); }
PORT(8c150e80, 6000) { (void)c; effects_take(R0); }
PORT(8c150fe0, 6000) { (void)c; part_add_effects(AR0, R0); }

/* A part, with those below it, for the object AR6: on the list AR1 and in the object's table. */
PORT(8c069be0, 12000) {
    (void)c;
    spend(ROUTINE);
    uint32_t ar1 = AR1;
    list_prepend(AR1, AR0);
    AR1 = OBJECT(AR6)->numbered;
    if (AR1) part_enter();
    AR1 = ar1;
}
PORT(8c069c80, 12000) {
    (void)c;
    spend(ROUTINE);
    uint32_t ar1 = AR1;
    AR1 = OBJECT(AR6)->numbered;
    part_enter();
    AR1 = ar1;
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

/* The first on any of the lists: AR0. */
#define lists_to_search REF(0x8C2F71D8u)
#define is_of_kind      GLOBAL(uint32_t, 0x8C2F71C8u)     /* routines to call for each object */
#define free_if_of_kind GLOBAL(uint32_t, 0x8C2F71C0u)
PORT(8c067f00, 20000) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    for (ref at = lists_to_search;;) {
        AR0 = *VIEW(ref, at++);
        set_flag(ZERO, !AR0);
        if (!AR0) break;
        AR0 = *VIEW(ref, AR0);
        R1 = R0;
        R0 = is_of_kind;
        list_each(c, AR0, R0);
        if (LEAVE) return;
        R0 = R1;
        set_flag(ZERO, !AR0);
        if (AR0) break;
        spend(46);
    }
    R1 = r1;
    set_flag(ZERO, !AR0);
}
/* Frees all on the world's list. */
PORT(8c067e20, 60000) {
    spend(ROUTINE);
    uint32_t r1 = R1;
    R1 = R0;
    R0 = free_if_of_kind;
    list_each(c, world_objects, R0);
    if (LEAVE) return;
    R1 = r1;
}

/* ---- from a model -------------------------------------------------------------------------------- */

/* The game's own routines that make an object from a whole model, or from one mesh. The enhancements stand at both. */
#define OBJECT_FROM_MODEL 0x8C0685E0u
#define OBJECT_FROM_MESH  0x8C0689E0u

/* An object that failed on the way is freed again. */
static void object_drop(void) {
    object_free(AR0);
    AR0 = AR6 = 0;
}

/* With numbers and motions: AR0 and AR6, or 0 with zero set. */
PORT(8c068900, 60000) {
    spend(ROUTINE);
    uint32_t ar1 = AR1;
    port_call(c, OBJECT_FROM_MODEL);
    if (LEAVE) return;
    AR6 = AR0;
    if (AR0 && !(object_number_parts(AR0) && object_add_motions(AR0))) object_drop();
    AR1 = ar1;
    set_flag(ZERO, !AR0);
}

/* One mesh as part 1, whose motion starts with the script R0. */
PORT(8c068760, 30000) {
    spend(ROUTINE);
    uint32_t ar1 = AR1, ar2 = AR2;
    AR2 = R0;
    port_call(c, OBJECT_FROM_MESH);
    if (LEAVE) return;
    AR6 = AR0;
    if (AR6) {
        AR1 = OBJECT(AR6)->parts;
        PART(AR1)->number = R0 = 1;
        int whole = object_number_parts(AR0) && object_add_motions(AR0);
        if (whole) {
            R0 = 1;
            part_and_motion_with(1);
            whole = !(FLAGS & ZERO);
        }
        if (whole) {
            PART(AR0)->flags |= 0x600;
            motion_set_script(AR1, AR2);
            AR0 = AR6;
        } else {
            object_drop();
        }
    }
    AR2 = ar2;
    AR1 = ar1;
    set_flag(ZERO, !AR0);
}

/* ---- every frame --------------------------------------------------------------------------------- */

/* Moves and turns an object by its own speed. */
PORT(8c068b20, 96) {
    (void)c;
    spend(ROUTINE);
    struct object *o = OBJECT(AR0);
    o->position = (struct vector){o->position.x + o->velocity.x, o->position.y + o->velocity.y, o->position.z + o->velocity.z};
    spend(3 * ROUTINE);
    F0 = angle_wrap(o->angles.x + o->spin.x);
    o->angles.x = F0;
    F0 = angle_wrap(o->angles.y + o->spin.y);
    o->angles.y = F0;
    F0 = angle_wrap(o->angles.z + o->spin.z);
    o->angles.z = F0;
    set_flag(CARRY, 0);
}

/* What the frame does to every object, list by list: the walks call a routine whose address is a variable. */
static int for_all(kr_ctx *c, ref list, uint32_t routine) {
    R0 = routine;
    list_each(c, list, routine);
    return !LEAVE;
}
#define move_object   GLOBAL(uint32_t, 0x8C2F71A8u)
#define animate_object GLOBAL(uint32_t, 0x8C2F71B0u)
#define step_motions  GLOBAL(uint32_t, 0x8C2F71C4u)
PORT(8c0664a0, 2000000) {
    spend(ROUTINE);
    (void)(for_all(c, list_7180, move_object) && for_all(c, list_7184, move_object) && for_all(c, list_7170, move_object) &&
           for_all(c, world_objects, move_object) && for_all(c, list_7174, move_object) &&
           for_all(c, list_7178, move_object) && for_all(c, list_717c, move_object) &&
           for_all(c, moving_objects, animate_object) &&
           for_all(c, list_7180, step_motions) && for_all(c, world_objects, step_motions) &&
           for_all(c, list_7170, step_motions) && for_all(c, list_7174, step_motions) &&
           for_all(c, list_7178, step_motions) && for_all(c, list_717c, step_motions));
}

/* ---- setting up ------------------------------------------------------------------------------------ */

static void empty_list(ref list, uint32_t link) {
    AR1 = link;
    AR3 = list;
    AR4 = 0;
    list_of_all(AR3, AR0, AR1, AR2, 0);
}
static void fill_store(ref store, ref first, uint32_t link, uint32_t words, uint32_t count) {
    AR0 = first;
    AR1 = link;
    AR2 = words;
    AR3 = store;
    AR4 = count;
    store_of_all(AR3, AR0, AR1, AR2, (int32_t)AR4);
}

#define picture_flags GLOBAL(uint32_t, 0x8C309A2Cu)
static void picture_set_layer(uint32_t layer) {
    spend(ROUTINE);
    picture_flags = R0 = (layer & 15) << 20;
}

/* Empties all lists and stores. */
static void objects_init(void) {
    spend(ROUTINE);
    fill_store(object_store, the_objects, 0, sizeof(struct object) / 4, 200);
    empty_list(world_objects, 0);
    empty_list(list_7170, 0);
    empty_list(list_7174, 0);
    empty_list(list_7180, 0);
    empty_list(list_7178, 0);
    empty_list(list_717c, 0);
    empty_list(list_7184, 0);
    empty_list(moving_objects, offsetof(struct object, moving) / 4);
    fill_store(part_store, the_parts, PART_SIBLINGS, sizeof(struct part) / 4, 450);
    fill_store(motion_store, the_motions, 0, sizeof(struct motion) / 4, 200);
    effects_init();
    object_create();
    OBJECT(AR0)->kind = 12;
    GLOBAL(ref, 0x8C309A54u) = AR0;
    spend(ROUTINE);
    list_prepend(list_7184, AR0);
    GLOBAL(uint32_t, 0x8C309A30u) = 0;
    GLOBAL(uint32_t, 0x8C309A78u) = 0;
    GLOBAL(uint32_t, 0x8C309A58u) = 0;
    GLOBAL(uint32_t, 0x8C309A5Cu) = 0;
    GLOBAL(uint32_t, 0x8C309A60u) = 0;
    GLOBAL(uint32_t, 0x8C2F71CCu) = 0x7F000000;
    picture_set_layer(0);
}
PORT(8c066220, 60000) { (void)c; objects_init(); }
PORT(8c066440, 60000) {
    (void)c;
    spend(ROUTINE);
    GLOBAL(uint32_t, 0x8C309A70u) = 0;
    GLOBAL(uint32_t, 0x8C309A50u) = 0;
    GLOBAL(uint32_t, 0x8C309A20u) = 0;
    GLOBAL(uint32_t, 0x8C309A28u) = 0;
    GLOBAL(uint32_t, 0x8C309A74u) = 0;
    GLOBAL(uint32_t, 0x8C309A6Cu) = 1;
    objects_init();
}
PORT(8c06aac0, 24) { picture_set_layer(R0); c->r[0] = picture_flags; }

/* ---- small things ---------------------------------------------------------------------------------- */

PORT(8c0666a0, 24) { (void)c; spend(ROUTINE); R0 = 0; set_flag(ZERO, 1); }
PORT(8c066660, 48) { (void)c; spend(2 * ROUTINE); R0 = 0; set_flag(ZERO, 1); }
PORT(8c067720, 72) {
    spend(ROUTINE);
    uint32_t ar0 = AR0;
    AR0 = AR6;
    port_call(c, 0x8C067780u);                     /* onto the world's list; an enhancement looks on */
    if (!LEAVE) AR0 = ar0;
}

/* The first part's motion belongs to R0 from now on, and is drawn by another routine. */
PORT(8c067b40, 24) {
    (void)c;
    spend(ROUTINE);
    struct motion *m = MOTION(PART(OBJECT(AR0)->parts)->motion);
    m->owner = R0;
    m->draw = R0 = 0x8C167BA0u;
}
PORT(8c065e00, 24) {
    (void)c;
    spend(ROUTINE);
    AR0 = OBJECT(AR6)->parts;
    AR1 = PART(AR0)->motion;
    R0 = MOTION(AR1)->flags |= 8;
}
PORT(8c065e60, 24) { (void)c; spend(ROUTINE); OBJECT(AR6)->position = *VIEW(struct vector, AR2 + 15); }
PORT(8c065ec0, 24) { (void)c; spend(ROUTINE); OBJECT(AR0)->angles = (struct vector){0, 0, 0}; }

/* Clears two flags of every motion the object has. */
PORT(8c06a180, 12000) {
    (void)c;
    spend(ROUTINE);
    ref at = OBJECT(AR6)->numbered;
    int32_t left = (int32_t)*VIEW(uint32_t, at++) - 1;
    while (left >= 0) {
        R0 = *VIEW(ref, at++);
        if ((int32_t)R0 > 0) {
            struct motion *m = MOTION(PART(R0)->motion);
            R0 = m->flags &= ~0x24u;
        }
        if (--left >= 0) spend(32);
    }
    RC = (uint32_t)left;
}

/* The height of part 4 goes to the object itself. */
PORT(8c06aae0, 24) {
    (void)c;
    spend(ROUTINE);
    struct part *p = PART(*VIEW(ref, OBJECT(AR6)->numbered + 4));
    OBJECT(AR6)->position.y = p->position.y;
    p->position.y = F0 = 0.0f;
}

/* Flag 4 of one object, or of all on a list. */
static void object_set_4(void) {
    spend(ROUTINE);
    R0 = OBJECT(AR0)->flags |= 4;
    set_flag(CARRY, 0);
}
static void all_set_4(ref list) {
    spend(ROUTINE);
    list_visit(list, 0x8C06AB60u, object_set_4);
}
PORT(8c06ab60, 24) { object_set_4(); c->r[0] = R0; }
PORT(8c06aba0, 24) { (void)c; spend(ROUTINE); OBJECT(AR0)->flags &= ~4u; set_flag(CARRY, 0); }
PORT(8c06abe0, 12000) { (void)c; all_set_4(list_7174); }
PORT(8c06ac20, 12000) { (void)c; all_set_4(list_7170); }
PORT(8c06ac60, 12000) { (void)c; all_set_4(world_objects); }
PORT(8c06aca0, 12000) { (void)c; all_set_4(list_7178); }
PORT(8c06ace0, 12000) { (void)c; all_set_4(list_7180); }
