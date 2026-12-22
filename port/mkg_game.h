/* The game's structures, and the routines the port's files call in one another.
 *
 * Offsets are bytes from the start of the structure. The names are ours unless docs/port.md says otherwise.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_GAME_H
#define MKG_GAME_H

#include "mkg_port.h"

struct vector { float x, y, z; };
struct rotation { float m[9]; };

/* ---- lists (lists.c) ---------------------------------------------------------------------------- */

struct list { ref last, first; uint32_t link; int32_t count; };    /* link: words from an object to its link */
struct link { ref previous, list, next; };
struct store { ref first; uint32_t link; int32_t count; };
struct spare { ref next, store; };

void list_of_all(ref list, ref first, uint32_t link, uint32_t words, int32_t count);
void list_append(ref list, ref object);
void list_prepend(ref list, ref object);
void list_remove(ref object, uint32_t link);
ref  list_each(kr_ctx *c, ref list, uint32_t routine);
ref  list_visit(ref list, uint32_t routine, void (*visit)(void));
void store_of_all(ref store, ref first, uint32_t link, uint32_t words, int32_t count);
void store_put(ref store, ref object);
ref  store_take(ref store);

/* ---- objects (objects.c) ------------------------------------------------------------------------- */

struct object {                                    /* something with a place in the world */
    struct link shown;                             /* 00: on the list it is drawn from */
    struct link moving;                            /* 0C: on the list of those that move by themselves */
    ref parts;                                     /* 18: the part the others hang from */
    ref numbered;                                  /* 1C: how many numbers there are, then the part with each */
    ref owner;                                     /* 20: the process that made it */
    ref animation;                                 /* 24 */
    int32_t frame;                                 /* 28 */
    ref pose;                                      /* 2C: where the frame puts the object */
    uint32_t kind;                                 /* 30 */
    uint32_t flags;                                /* 34: MIRRORED, HELD */
    ref model;                                     /* 38 */
    uint32_t unknown3c[3];                         /* 3C */
    struct vector scale;                           /* 48 */
    struct vector position;                        /* 54 */
    struct vector angles;                          /* 60 */
    struct vector velocity;                        /* 6C */
    struct vector spin;                            /* 78 */
};
_Static_assert(sizeof(struct object) == 33 * 4, "an object is 33 words");
enum { MIRRORED = 1, HELD = 0x800 };               /* HELD: its parts' motions stand still */

struct part {                                      /* a piece of an object's model */
    struct list children;                          /* 00 */
    struct link siblings;                          /* 10: the list is the parent; next is the object for the first part */
    uint32_t number;                               /* 1C */
    uint32_t flags;                                /* 20: ANIMATED */
    ref mesh;                                      /* 24 */
    ref motion;                                    /* 28 */
    ref effects;                                   /* 2C */
    struct vector position;                        /* 30 */
    struct vector angles;                          /* 3C */
    float unknown48;                               /* 48 */
};
_Static_assert(sizeof(struct part) == 19 * 4, "a part is 19 words");
enum { PART_SIBLINGS = 4 };                        /* words to a part's link */
enum { ANIMATED = 0x100 };                         /* the object's animation has angles for it */

struct motion {                                    /* what a part does by itself */
    uint32_t flags;                                /* 00: MOVES, TURNS */
    ref script;                                    /* 04: meshes to show one after the other */
    ref next;                                      /* 08: where in it */
    int32_t wait;                                  /* 0C: frames until then */
    uint32_t draw;                                 /* 10: routine that draws the part */
    ref owner;                                     /* 14 */
    struct vector velocity;                        /* 18 */
    struct vector spin;                            /* 24 */
    float unknown30[7];                            /* 30 */
};
_Static_assert(sizeof(struct motion) == 19 * 4, "a motion is 19 words");
enum { MOVES = 1, TURNS = 2 };

#define OBJECT(r) EDIT(struct object, r)
#define PART(r)   EDIT(struct part, r)
#define MOTION(r) EDIT(struct motion, r)

/* Where the lists and stores are: the game keeps a pointer to each. */
#define the_objects    GLOBAL(ref, 0x8C2F7164u)
#define the_parts      GLOBAL(ref, 0x8C2F718Cu)
#define the_motions    GLOBAL(ref, 0x8C2F7194u)
#define moving_objects GLOBAL(ref, 0x8C2F7188u)
#define object_store   GLOBAL(ref, 0x8C2F7168u)
#define part_store     GLOBAL(ref, 0x8C2F7190u)
#define motion_store   GLOBAL(ref, 0x8C2F7198u)
#define world_objects  GLOBAL(ref, 0x8C2F716Cu)
#define list_7170      GLOBAL(ref, 0x8C2F7170u)
#define list_7174      GLOBAL(ref, 0x8C2F7174u)
#define list_7178      GLOBAL(ref, 0x8C2F7178u)
#define list_717c      GLOBAL(ref, 0x8C2F717Cu)
#define list_7180      GLOBAL(ref, 0x8C2F7180u)
#define list_7184      GLOBAL(ref, 0x8C2F7184u)

ref  object_create(void);
void object_free(ref object);
ref  part_create(void);
void part_free(ref part, ref object);
ref  part_with(ref object, uint32_t number);
void part_set_mesh(ref part, ref mesh);
void motion_set_script(ref motion, ref script);
int  object_number_parts(ref object);
int  object_add_motions(ref object);
ref  object_find_part(ref object, uint32_t number);

/* ---- memory blocks (heap.c) ----------------------------------------------------------------------- */

ref  heap_take(uint32_t words);
void heap_give(ref memory);

/* ---- angles and vectors (vectors.c) --------------------------------------------------------------- */

#define VECTOR(r) EDIT(struct vector, r)
#define half_turn  GLOBAL(float, 0x8C316410u)
#define full_turn  GLOBAL(float, 0x8C316414u)
#define minus_turn GLOBAL(float, 0x8C316418u)
#define scratch_a  GLOBAL(ref, 0x8C315544u)        /* two vectors for working out */
#define scratch_b  GLOBAL(ref, 0x8C315548u)

float angle_wrap(float angle);
static inline float turn_back(float angle) { return angle < 0.0f ? full_turn : minus_turn; }
void angles_add(struct vector *out, const struct vector *a, const struct vector *b);
void vector_add(struct vector *out, const struct vector *a, const struct vector *b);
void vector_subtract(struct vector *out, const struct vector *a, const struct vector *b);
void rotation_from_angles_or_none(struct rotation *out, const struct vector *angles);
void rotate_and_add(struct vector *out, const struct rotation *r, const struct vector *v, const struct vector *add);

#endif
