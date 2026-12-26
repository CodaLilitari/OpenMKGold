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
struct flat { float x, z; };                       /* a place or a direction on the ground */

/* ---- processes (process.c) ------------------------------------------------------------------------- */

struct process {
    uint32_t unused;                               /* 000: the arcade's link to the next one */
    ref stack;                                     /* 004: top of its own stack, which grows upwards */
    uint32_t routine;                              /* 008: where it goes on */
    uint32_t id;                                   /* 00C */
    int32_t wait;                                  /* 010: frames until then */
    uint32_t r4, r5, r6, r7;                       /* 014: the registers it keeps */
    ref ar4, ar5, ar6;                             /* 024 */
    union {                                        /* 030: for whatever its routine wants to keep */
        uint32_t local[21];
        float number[21];
        struct { uint32_t two[2]; struct vector place, velocity; };        /* where what it makes is to be, and how fast */
        struct {                                   /* where the camera is to be, and when, and its way there */
            uint32_t frames;
            struct vector goal, goal_angles, goal_velocity, goal_spin;
            uint32_t unused13;
            ref starts, stops, starts_turning, stops_turning;
        };
        struct {                                   /* a fighter's */
            ref weapon;                            /* 30: the one in his hand, with animations and moves of its own, or 0 */
            uint32_t character;                    /* 34 */
            ref opponent, opponent_process;        /* 38, 3C */
            ref toward_x, toward_z;                /* 40, 44: where the direction to the opponent is kept */
            ref script;                            /* 48: where in the script of his move he is (moves.c) */
            uint32_t on_landing;                   /* 4C: a routine to call when he reaches the ground, or 0 */
            uint32_t spare[7];                     /* 50: for the move; 60 is what he was doing when he was hit */
            uint32_t otherwise;                    /* 6C: what the computer does if nothing comes up */
            uint32_t unknown70;
            uint32_t doing;                        /* 74: his move or state, by number */
            uint32_t turns;                        /* 78: how often a part of the script is still to be repeated */
            uint32_t blows;                        /* 7C: how many blows he has taken in a row */
            float damage;                          /* 80: and what they took off */
        };
    };
    uint32_t step;                                 /* 084: which part of the routine to go on with */
    uint32_t stack_words[94];                      /* 088 */
    uint32_t guard;                                /* 200 */
    int32_t running;                               /* 204: the routine again; 0 for a free slot, ENDED to be freed */
    int16_t countdown, unused2;                    /* 208: wait, as the scheduler counts it down */
    uint32_t tag;                                  /* 20C: the id again */
    uint32_t next;                                 /* 210: address of the next to run */
};
_Static_assert(sizeof(struct process) == 0x214, "a process is 532 bytes");
#define SELF EDIT(struct process, AR7)
enum { WAS_DOING = 4 };                            /* of the spare ones */

/* While this is set, only processes with that routine run: whoever paused the game. */
#define paused_by GLOBAL(uint32_t, 0x8C336970u)
#define live_count GLOBAL(int32_t, 0x8C30CF68u)    /* how many there are */

/* The step a process's routine goes on with: 0 at first, and again unless it asks for another. */
static inline uint32_t step_now(void) {
    struct process *self = SELF;
    uint32_t step = self->step;
    self->step = 0;
    return step;
}

/* The running process gives up the CPU for some frames, and goes on in a routine at one of its steps. */
static inline void process_sleep(uint32_t frames, uint32_t routine, uint32_t step) {
    struct process *self = SELF;
    self->routine = routine;
    self->step = step;
    AR2 = frames;
    LEAVE = 1;
}

/* Calls a routine that runs over several frames. When it returns, the process goes on in this one at a step. */
void process_return(kr_ctx *c);
static inline void process_call(kr_ctx *c, void (*routine)(kr_ctx *c), uint32_t back, uint32_t step) {
    struct process *self = SELF;
    self->routine = back;
    AR0 = self->stack;
    *EDIT(uint32_t, AR0) = step << 24 | (back & 0xFFFFFF);
    self->stack = ++AR0;
    port_hold(c, routine);
    LEAVE = 1;
}
void process_forget_callers(void);

void process_create(uint32_t routine);
void process_start(uint32_t routine, uint32_t id);
void process_start_once(uint32_t routine, uint32_t id);            /* unless there is one with that id */
void process_end(void);
void process_end_self(void);
void process_restart(void);
void process_find_exact(void);
void process_replace(uint32_t routine, uint32_t id);
void process_start_as_this(uint32_t routine);
void process_kill_others(void);
void process_stop(void);                           /* the process AR2 */
void process_kill_all_of(uint32_t id);
void process_kill_id(uint32_t id);
void process_kill_like(uint32_t id, uint32_t mask);
void process_find_id(uint32_t id);
void process_look_for(uint32_t id);
void process_kill_own(uint32_t id);                /* those that were started for the object AR6 */
void process_push(uint32_t value);                 /* on the running one's own stack */
void registers_aside(void);                        /* the running process keeps its registers on its stack, */
void registers_back(void);                         /* and takes them back */
void registers_push(void);                         /* stack.c: all of them go on the arcade's stack, */
void registers_pop(void);                          /* and come back */
void put_aside_for_text(void);                     /* some of them, around a routine that makes text */
void take_back_after_text(void);
void put_aside_too(void);                          /* fewer of them. They come back in the wrong places: the arcade has a */
void take_back_too(void);                          /* return address on top of them, and Gold has not */

/* ---- chance (chance.c) ----------------------------------------------------------------------------- */

uint32_t random_word(void);
uint32_t random_below(uint32_t n);
int   random_chance(uint32_t in_a_thousand);
float random_float(float limit);
float random_around(float limit);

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
    uint32_t flags;                                /* 34: MIRRORED, HIDDEN, HELD */
    ref model;                                     /* 38 */
    union {
        ref light;                                 /* 3C: the object that lights it, or 0 for the scene's */
        float brightness;                          /* and for a light, how bright it is */
    };
    uint32_t state;                                /* 40: a fighter's: what may be done to him */
    uint32_t hook;                                 /* 44: a routine to call for him every frame, or 0 */
    float ground;                                  /* 48: the height he stands at */
    float fall;                                    /* 4C: how much faster he falls every frame */
    float depth;                                   /* 50: how far away it was drawn last */
    struct vector position;                        /* 54 */
    struct vector angles;                          /* 60 */
    struct vector velocity;                        /* 6C */
    struct vector spin;                            /* 78 */
};
_Static_assert(sizeof(struct object) == 33 * 4, "an object is 33 words");
enum { MIRRORED = 1, HIDDEN = 4, HELD = 0x800 };   /* HIDDEN: it is not drawn. HELD: its parts' motions stand still */

struct part {                                      /* a piece of an object's model */
    struct list children;                          /* 00 */
    struct link siblings;                          /* 10: the list is the parent; next is the object for the first part */
    uint32_t number;                               /* 1C */
    uint32_t flags;                                /* 20: ANIMATED */
    ref mesh;                                      /* 24 */
    ref motion;                                    /* 28 */
    ref particles;                                 /* 2C: the part is drawn once for each */
    struct vector position;                        /* 30 */
    struct vector angles;                          /* 3C */
    float unknown48;                               /* 48 */
};
_Static_assert(sizeof(struct part) == 19 * 4, "a part is 19 words");
enum { PART_SIBLINGS = 4 };                        /* words to a part's link */
enum { UNSEEN = 4, ANIMATED = 0x100 };             /* it is not drawn; the object's animation has angles for it */

struct motion {                                    /* what a part does by itself */
    uint32_t flags;                                /* 00: MOVES, TURNS, SIZED */
    ref script;                                    /* 04: meshes to show one after the other */
    ref next;                                      /* 08: where in it */
    int32_t wait;                                  /* 0C: frames until then */
    uint32_t draw;                                 /* 10: routine that draws the part */
    uint32_t shade;                                /* 14: how bright, up to 255; the process that made it at first */
    union {
        struct { struct vector velocity, spin, point; };   /* 18, 24; 30: a point on the part (PLACED) */
        struct rotation turned;                    /* 18: how the part is turned in the world (TURNED) */
        struct { ref with; uint32_t unused[2]; ref target; uint32_t unused2[2]; uint32_t frames; };    /* for effects:
                                                      whom it stays with, whom it may hit, and for how long */
    };
    struct vector place;                           /* 3C: where that point is in the world */
    float size;                                    /* 48 */
};
_Static_assert(sizeof(struct motion) == 19 * 4, "a motion is 19 words");
/* SCRIPT_OVER is set at the end of its script. */
enum { MOVES = 1, TURNS = 2, PLACED = 4, SIZED = 8, TURNED = 0x10, SCRIPT_OVER = 0x400 };

struct particle {                                  /* one of the places a part is drawn at */
    ref next;
    struct vector position;
    struct vector velocity;
};
_Static_assert(sizeof(struct particle) == 7 * 4, "a particle is 7 words");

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
ref  object_from_model(kr_ctx *c);                 /* AR1; 0, with zero set, if it failed. AR0 has the object */
ref  object_from_model_numbered(kr_ctx *c);        /* the same with numbers and motions for its parts, and in AR6 as well */
void object_draw_solid(void);
void object_unseen(void);                          /* AR0 */
void menu_lines_free(void);                        /* the menu bars and the cursor */
void objects_reset(void);                          /* scene.c */
void scene_clear(void);                            /* and with them all other processes and all sounds */
void scene_is_plain(void);                         /* R0: 0 or 1 (guess: whether there is an arena behind it) */
ref  parts_from_model(void);                       /* AR1; the first of its parts in AR0, or 0 with zero set */
void motion_with(uint32_t number);                 /* that part's motion of object AR6, in AR1 */
void object_free(ref object);
ref  part_create(void);
void part_free(ref part, ref object);
ref  part_with(ref object, uint32_t number);
void part_set_mesh(ref part, ref mesh);
void motion_set_script(ref motion, ref script);
int  object_number_parts(ref object);
int  object_add_motions(ref object);
ref  object_find_part(ref object, uint32_t number);
void object_free_quietly(ref object);
ref  object_find_kind(kr_ctx *c, uint32_t kind);
void find_kind(kr_ctx *c);                         /* AR0 is one of the kind R0, or 0 */
void object_free_kind(kr_ctx *c, uint32_t kind);
void object_free_of_kind(kr_ctx *c);               /* R0 */
void object_hide_of_kind(kr_ctx *c);
void objects_init(void);
void object_start(ref object);
void object_stop(ref object);
void object_animate(ref object, ref animation, int32_t frame);
void object_go_to(ref object, ref other);
void object_stand_still(ref object);
void motions_start_over(void);
void object_stop_turning(ref object);
ref  part_from_mesh(ref mesh);
ref  part_object(ref part);
ref  part_add_motion(ref part);
void part_enter(void);
void part_detach(ref part, ref object);
void part_attach(void);
void part_add_beside(ref part, ref other);
void object_hide(ref object);
void show_flat(ref list, ref object, uint32_t flags);
void picture_set_layer(uint32_t layer);
void objects_free_kind(kr_ctx *c);                 /* all in the world of the kind R0 */
void all_unseen(ref list);                         /* none on the list is drawn any more */
void height_from_part(void);                       /* the object AR6 is as high as its part 4 */
void object_plain(void);
void part_and_motion_with(uint32_t number);
void object_sized(void);
ref  opponent_of(ref object);
static inline void object_leave_list(ref object) { spend(ROUTINE); list_remove(object, 0); }
static inline void object_show(ref list, ref object) { spend(ROUTINE); list_prepend(list, object); }
static inline void object_show_last(ref object) { spend(2 * ROUTINE); list_append(world_objects, object); }
void never_busy(void);

/* Two of the game's own routines that enhancements stand at. C calls them by address, like recompiled ones. */
static inline int object_from_script_at(kr_ctx *c, ref script, uint32_t back) {
    R0 = script;
    port_call_at(c, 0x8C0686E0u, back);
    return !LEAVE && !(FLAGS & ZERO);
}
static inline int object_from_script(kr_ctx *c, ref script) {              /* AR0 and AR6; 0, with zero set, if it failed */
    return object_from_script_at(c, script, c->pr);
}
static inline void object_show_world(kr_ctx *c, ref object) {
    AR0 = object;
    port_call(c, 0x8C067780u);
}
void object_clear_80(void);
void show_in_world(kr_ctx *c);                     /* AR6; AR0 stays */
/* Works out where the points of the parts of object AR6 are, and how those are turned that want to know (struct motion). */
static inline void parts_find_places(kr_ctx *c) { port_call(c, 0x8C166D40u); }

#define the_camera    GLOBAL(ref, 0x8C309A54u)     /* the object the scene is seen from */
#define light_1       GLOBAL(ref, 0x8C309A58u)     /* the scene's two, and one for effects */
#define light_2       GLOBAL(ref, 0x8C309A5Cu)
#define effect_light  GLOBAL(ref, 0x8C309A60u)
#define fighter_1     GLOBAL(ref, 0x8C3162F4u)
#define fighter_2     GLOBAL(ref, 0x8C3162F8u)
#define fighter_1_process GLOBAL(ref, 0x8C316304u)
#define fighter_2_process GLOBAL(ref, 0x8C316308u)
#define character_1   GLOBAL(uint32_t, 0x8C3162B4u)
#define character_2   GLOBAL(uint32_t, 0x8C3162BCu)
#define from_centre_1 GLOBAL(float, 0x8C3162ACu)       /* the square of how far each is from the middle of the arena */
#define from_centre_2 GLOBAL(float, 0x8C3162B0u)
#define edge          GLOBAL(float, 0x8C3161FCu)       /* and that of the edge */
#define first_human   GLOBAL(uint32_t, 0x8C33619Cu)    /* is a player at the controls? 0 if the computer is */
#define second_human  GLOBAL(uint32_t, 0x8C3361A0u)

#define health_1      GLOBAL(float, 0x8C316248u)       /* from 1 down to 0 */
#define health_2      GLOBAL(float, 0x8C31624Cu)
#define run_meter_1   GLOBAL(float, 0x8C316258u)       /* the same: running empties it */
#define run_meter_2   GLOBAL(float, 0x8C31625Cu)
#define run_delay_1   GLOBAL(int32_t, 0x8C316230u)     /* frames until it fills again */
#define run_delay_2   GLOBAL(int32_t, 0x8C316234u)

#define game_phase    GLOBAL(uint32_t, 0x8C31631Cu)    /* 4 is a fight */
#define round_number  GLOBAL(int32_t, 0x8C316260u)
#define round_winner  GLOBAL(uint32_t, 0x8C31622Cu)    /* 1 or 2 once somebody has nothing left */
#define practising     GLOBAL(uint32_t, 0x8C3377A4u)   /* the practice mode: nobody loses health */
#define struck        GLOBAL(uint32_t, 0x8C31623Cu)    /* somebody has been hit in this round */
#define no_blows      GLOBAL(uint32_t, 0x8C316238u)    /* none lands any more */
#define finish_timer  GLOBAL(uint32_t, 0x8C316320u)
enum {                                             /* characters, as in the list of names at 8C3364F4 */
    SCORPION, RAIDEN, SONYA, LIU_KANG, SUB_ZERO, FUJIN, SHINNOK, REIKO, QUAN_CHI, TANYA, REPTILE, KAI,
    JAREK, JAX, CAGE, GORO, KITANA, NOOB_SAIBOT, BARAKA, MILEENA, CYRAX, KUNG_LAO, SEKTOR
};
#define the_arena     GLOBAL(int32_t, 0x8C316264u)
#define arena_radius  GLOBAL(float, 0x8C3161F8u)
#define kodes         GLOBAL(uint32_t, 0x8C316268u)    /* a bit for each that two players can enter before a match */
enum {                                             /* and what the game calls them */
    KODE_NO_THROWS = 1, KODE_FREE_WEAPON = 2, KODE_ARMED = 4, KODE_SILENT = 8, KODE_EXPLOSIVE = 0x10, KODE_RANDOM_WEAPONS = 0x20,
    KODE_NO_POWER = 0x40, KODE_MANY_WEAPONS = 0x80, KODE_CHANGELINGS = 0x100 /* Randper Kombat */, KODE_NO_RAIN = 0x200,
    KODE_WEAPONS_ONLY = 0x400, KODE_NOOB_SAIBOT = 0x800, KODE_RED_RAIN = 0x1000, KODE_NO_MAXIMUM = 0x2000, KODE_ENDLESS_RUN = 0x4000,
};
#define frames_passed GLOBAL(uint32_t, 0x8C309A50u)

/* What the frame works out about the two of them. */
#define apart   GLOBAL(float, 0x8C316284u)         /* the distance on the ground */
#define middle  GLOBAL(struct flat, 0x8C316288u)   /* the place half way */
#define towards (&GLOBAL(struct flat, 0x8C316294u)) /* the direction from the first to the second, then back */
#define sides_swapped GLOBAL(uint32_t, 0x8C31632Cu)    /* the first one stands to the right on the screen */

#define finishing_move GLOBAL(uint32_t, 0x8C316240u)   /* which one is on, or 0 */

/* ---- fighters (fighters.c) --------------------------------------------------------------------------- */

void fighter_stop(ref object);
void fighter_stand(ref object);
void go_towards(float speed);
void go_backwards(float speed);                         /* throws.c */
void fighter_ready(void);
void fighter_free(kr_ctx *c);
void shinnok_again(kr_ctx *c);
void find_winner(void);
void is_woman(void);                               /* carry: the character R0 is one */
int  round_is_over(kr_ctx *c);
void set_moves(void);
void no_moves(void);
void set_hook(uint32_t routine);
void clear_hook(void);
#define SLIDE 0x8C13A0E0u                           /* the hook with which he slides to a stop */
void walks(void);
void go_right(float speed);
void speed_up(float times);
void rise(float up, float fall);
void leap(float ahead, float up, float fall);
void turn_over(void);
void look_straight(void);
void look_ahead(void);
void shift_height(float by);
void settle_height(void);
void own_height(void);
void opponent_height(void);
void own_from_centre(void);
void opponent_safe(void);
void closing_in(void);
void direction_to_opponent(void);
void take_hold(kr_ctx *c);
void hook_timer(void);                             /* throws.c */
void empty_run_meter(void);
void empty_whole_run_meter(void);
void happens_now(uint32_t what);
uint32_t frames_since(uint32_t what);
void test_block_held(void);
void test_left_held(void);
void test_right_held(void);
void holds_back(void);
void opponent_holds_back(kr_ctx *c);
void test_opponent_open(void);
uint32_t opponent_blows(void);
int  opponent_on_right(void);
ref  own_animations(void);
ref  animation_for(ref plain, ref armed);
void animation_of_three(ref plain, ref armed, ref other);
void fighter_ready_kept(void);
void finish_music(kr_ctx *c);
#define FIGHTER_LANDS 0x8C0DAB40u
void fighter_lands(kr_ctx *c);
void face_opponent(void);
void turn_to_opponent(void);
int  looks_at_opponent(void);
void test_in_air(ref fighter);
static inline void he_in_air(void) { spend(ROUTINE); test_in_air(AR0 = AR6); }
void opponent_in_air(void);
void opponent_guards(void);
void opponent_guards_low(void);
void test_down_held(void);
void test_opponent_at_edge(void);
void watch_edge(void);
void both_move_in(void);
void test_at_edge(void);
void stand_as_first(kr_ctx *c);
void opponent_in_front(void);
void before_opponent(kr_ctx *c);                   /* the other way round: he is put there, in front of the opponent */
void opponent_same_way(void);
void look_same_way(ref object);
void onto_line(float side);                        /* throws.c */
void on_spiral(void);                              /* reactions.c: F0 and F1, by the angle F2 and F5 steps from F3 and F4 */
void dust_at(void);
void put_velocity_aside(void);
void take_velocity_back(void);
void put_place_aside(void);
void take_place_back(void);
void test_character(uint32_t which);
void own_costume(void);                            /* match.c */
int  plays_in_pairs(void);
void until_he_fights(kr_ctx *c);                   /* for process_call: until AR6 is one of the two */
void nobody_is_meat(void);
void arena_next(void);
void arena_music(kr_ctx *c);
void somebody_plays(void);                         /* carry: at least one */
void both_are_players(void);                       /* carry */
void choice_is_kept(void);                         /* who fights, for the rounds after this one */
void kodes_reset(void);
void is_hit(kr_ctx *c);                            /* reactions.c */
void is_meat(void);                                /* zero is set if AR6 is not */
void is_fighter(void);                             /* zero is set if the object R0 is one of the two */
void towards_ar5(void);
void test_nearer(void);
void face_away(void);
void from_centre_of(ref object);
void own_process(void);                            /* air.c */
void allow_if_held(uint32_t list);                 /* stances.c */
#define along_line GLOBAL(struct flat, 0x8C31621Cu)    /* the direction of a throw */
void driven(void);
void go_four_ways(void);
void shift_towards(void);
void send_opponent_away(void);
void state_set(uint32_t bits);
void state_clear(uint32_t bits);
int  is_human(ref fighter);
ref  of_player(ref first, ref second);
uint32_t opponent_doing(void);
ref  own_table(uint32_t number);

/* ---- animation (animation.c, playing.c) --------------------------------------------------------------- */

struct animation {
    uint32_t frames;                               /* address of the first */
    int32_t count;
    uint16_t flags;                                /* MOVES_OBJECT */
    uint16_t words;                                /* to a frame */
};
enum { MOVES_OBJECT = 1, POSE_WORDS = 3 };

/* Pictures of the animation of object AR6. */
void frame_show(kr_ctx *c);
void pose(kr_ctx *c);                              /* as its frame says */
void frame_go(kr_ctx *c, uint32_t frame);
void frame_play(kr_ctx *c);
void frame_play_fast(kr_ctx *c);
void frame_play_back(kr_ctx *c);
void frame_run(kr_ctx *c);
void frame_run_new(kr_ctx *c);
void frame_next(void);
void frame_go_next(kr_ctx *c);
void frame_run_back(kr_ctx *c);
void frame_go_on(kr_ctx *c);
void show_first(kr_ctx *c);
void show_last(kr_ctx *c);
void changes_to_ar1(void);
void show_last_of(kr_ctx *c, ref animation);
void show_one_new(kr_ctx *c);
void frame_count_up(void);
void object_step(int32_t step);
void object_settle(ref object);
void both_play(kr_ctx *c, void (*play)(kr_ctx *c));
void object_blend(void);
void part_unpack_places(void);
void motion_step(kr_ctx *c, ref part, ref motion);
void object_set_scripts(void);
void part_unpack_angles(void);                     /* the list AR1 has the angles of the part AR0 and of those that hang from it */
void animation_waits(ref animation);
void animation_hold(void);
void animation_runs(ref animation);
void animation_run(void);
enum { SOMERSAULT = 0x0014D11A, JUMP = 0x0014D123, TURN = 0x0014D126 };

/* For process_call: these return when it is done. */
void play_from_here(kr_ctx *c);
void play_from_here_fast(kr_ctx *c);
void play_fast(kr_ctx *c);
void play_back_from_here(kr_ctx *c);
void play_from_first(kr_ctx *c);
void play_back(kr_ctx *c);
void play_frames(kr_ctx *c);
void play_back_frames(kr_ctx *c);
void show_frame_for(kr_ctx *c);
void play_until(kr_ctx *c);
void play_from_first_until(kr_ctx *c);
void play_until_fast(kr_ctx *c);
void play_back_until(kr_ctx *c);
void play_faster_until(kr_ctx *c);
void play_slowly(kr_ctx *c);
void play_slowly_on(kr_ctx *c);
void play_slowly_frames(kr_ctx *c);
void play_new_fast(kr_ctx *c);
void blend_into(kr_ctx *c);
void blend_into_stand(kr_ctx *c);
void blend_to(kr_ctx *c);
void play_from_frame(kr_ctx *c);
void play_from_next(kr_ctx *c);
void play_new(kr_ctx *c);
void play_new_back(kr_ctx *c);
void play_new_frames(kr_ctx *c);
void play_three(kr_ctx *c);
void play_unless_moved(kr_ctx *c);
void play_new_from_first(kr_ctx *c);
void play_or_think(kr_ctx *c);
void play_then(kr_ctx *c, uint32_t list);          /* throws.c */
void glow_while_above(kr_ctx *c);
void glow_until_lower(kr_ctx *c);
void show_first_picture(kr_ctx *c, ref animation);
void show_last_picture(kr_ctx *c, ref animation);

/* For the running process. */
#define WAIT_FOREVER 0x8C0A5700u
void wait_forever(void);
void wait_for_height(kr_ctx *c);
void wait_to_fall(kr_ctx *c);
void wait_to_land(kr_ctx *c);
void wait_until_rising(kr_ctx *c);                 /* for process_call */

/* ---- moves (moves.c), blows (blows.c), the computer's fighter (drone.c) ---------------------------------- */

#define NEXT_MOVE 0x8C1029A0u                       /* where a process goes on after a move, by address */
#define MOVE_OVER 0x8C1016A0u
void next_move(kr_ctx *c);                         /* states.c */
void move_over(kr_ctx *c);
static inline void doing(uint32_t what) { R0 = SELF->doing = what; }
void doing_1006(void);                             /* after a blow */
void do_script(kr_ctx *c, uint32_t script);
static inline void do_script_held(kr_ctx *c, uint32_t script) {    /* one that comes back to its caller */
    struct port_hold then = port_holds(c);
    do_script(c, script);
    port_held(c, then);
}
void do_move(kr_ctx *c);
#define STATES 0x000C9D7Cu
void put_into(uint32_t state);
void go_into(kr_ctx *c, uint32_t state);
void go_through(kr_ctx *c, uint32_t state);

/* Lists of them. The last one is for missiles. */
enum { BLOWS_1 = 0x000CB744, BLOWS_2 = 0x000CB758, BLOWS_3 = 0x000CB6C9, BLOWS_4 = 0x000CB6FC, BLOWS_FROM_AFAR = 0x000CB726 };
void test_blow(kr_ctx *c);
void try_blow(kr_ctx *c, ref list);
void take_health(kr_ctx *c);
void opponent_reacts(kr_ctx *c);
void opponent_begins(kr_ctx *c);
void for_opponent(kr_ctx *c, uint32_t routine);
void opponent_calls(kr_ctx *c, uint32_t routine);
void bleed(kr_ctx *c);                             /* hits.c */

void opponent_does(kr_ctx *c);
void opponent_suffers(kr_ctx *c);
void opponent_changes_back(kr_ctx *c);
void interrupt_opponent(kr_ctx *c);
void drop_weapon(kr_ctx *c);                       /* reactions.c */

/* What a fighter does by himself (stances.c, air.c). */
void sway(void);
void show_block(void);
void lower_block(kr_ctx *c);
void show_ducked(void);
void find_weapon(void);
void take_weapon(kr_ctx *c);
void stand_anew(kr_ctx *c);
void by_stick(kr_ctx *c, uint32_t list);
void may_finish(void);
void high_punch(kr_ctx *c);
void high_kick(kr_ctx *c);
#define DIZZY 0x8C0FA680u                           /* where the loser waits for the end */
void hop_back(kr_ctx *c);
void jump_back_after(kr_ctx *c);
void ducked_at_once(kr_ctx *c);
void blocking_low(kr_ctx *c);
void low_kick(kr_ctx *c);
void landing(kr_ctx *c);
void somersault(kr_ctx *c);
void tries_from_air(kr_ctx *c, uint32_t list);
void show_frames(kr_ctx *c, uint32_t list);        /* states.c */
void go_down(kr_ctx *c);
void both_ports(void);
uint32_t stick(void);
void jump_right(kr_ctx *c);
void jump_left(kr_ctx *c);

/* Weapons (weapons.c). */
void arm(kr_ctx *c);                               /* he takes his out */
void lose_weapon(kr_ctx *c);
void take_into_hand(kr_ctx *c);
void weapon_comes_down(kr_ctx *c);                        /* the weapon AR4, for process_call */
#define WEAPON_FALLS 0x8C13D980u                    /* the process of one that has been lost */
void weapon_falls(kr_ctx *c);
void begins_to_turn(void);
void turns_on(void);
void turns_no_more(void);
void hook_with(uint32_t list);
void may_throw(kr_ctx *c);                         /* states.c */
void pressed_again(kr_ctx *c);

/* The special moves (specials.c). */
void steered(void);
void slows_down(kr_ctx *c);
void until_higher(kr_ctx *c);
void until_lower(kr_ctx *c);
void bounce_off(kr_ctx *c);
void bounce_off_far(kr_ctx *c);
void opponent_place(void);
void opponent_to_him(void);
void flight_over(kr_ctx *c);
void blades_out(kr_ctx *c);
void blades_in(void);
void may_hit(kr_ctx *c);                           /* goro.c. For process_call: R4 pictures in which the blow R5 may land */
void tears(kr_ctx *c);                             /* fatalities.c */

/* What they throw (shots.c). */
void aims(void);
int missile_from(kr_ctx *c, uint32_t list);        /* AR0; zero is set if there is none left */
void missile_begins(void);
void lets_copies_go(void);
void set_off(void);
void door_opens(void);                             /* on his chest */
void bare_head(void);
void into_right_hand(void);                        /* the model AR1 */
void weapon_by_character(kr_ctx *c);
void hat_again(void);

void after_move(kr_ctx *c);
void look_and_go_on(kr_ctx *c);
void keep_facing(kr_ctx *c);
void forget_seen(void);
int  one_of_these(uint32_t doing);
void drone_sees_through(void);
void drone_begins(kr_ctx *c);

/* ---- sounds (sounds.c) ------------------------------------------------------------------------------- */

enum { SOUNDS_1, SOUNDS_2, SOUNDS_3, SOUNDS_4 };   /* lists of them */
void play_sound(kr_ctx *c, int32_t number);
void play_numbered(kr_ctx *c);
void play_from_list(kr_ctx *c, int list, uint32_t which);
void play_voice(kr_ctx *c);
void play_one_of(kr_ctx *c, uint32_t list);
void play_some(kr_ctx *c, uint32_t list);
void play_by_character(kr_ctx *c);
void play_random_step(kr_ctx *c);
void play_at(kr_ctx *c);                           /* the one in the word R0 */
void air_sound(kr_ctx *c);
void sounds_let_go(void);
#define first_voice  GLOBAL(uint32_t, 0x8C2E781Cu)     /* the library's number for each while it plays, or 0 */
void motor_on(kr_ctx *c);                          /* the noise of a weapon with a motor */
void motor_off(void);
void wanted_begin(kr_ctx *c);                      /* the voices that were asked for */
void controller_shakes(kr_ctx *c, uint32_t strength);                   /* reactions.c */

/* ---- buttons (buttons.c) ------------------------------------------------------------------------------ */

void buttons_reset(void);

/* ---- the camera (camera.c) --------------------------------------------------------------------------- */

void shake(uint32_t how);
void after_finish(uint32_t routine);
float off_centre(ref object);
void camera_does(uint32_t id, uint32_t routine);
void towards_place(void);
void camera_forward(float steps);
void camera_begin(void);
void face_camera(void);
void camera_flies(kr_ctx *c);                      /* camera_work.c. For process_call: to the goal of the process */
void view_numbered(void);                          /* R5, of the fighter AR4 */

/* ---- particles (particles.c) ------------------------------------------------------------------------ */

void particles_init(void);
void part_free_particles(ref part);
void part_step_particles(ref part);
void part_add_particles(ref part, uint32_t wanted);
void particles_scatter(ref box);
void particles_burst(ref first, ref burst);
void particles_carry(void);                        /* those from AR0 on, by the vector AR1 */
void particles_lie_down(void);                     /* those from AR0 on, all at the same height */
void particles_slow(void);                         /* their velocity times the vector AR1 */
void part_drop_particle(void);                     /* AR1 goes from the part AR0 */
void particle_at(void);                            /* AR0, at F1, F2 and F3 */
void process_place(ref process, ref place);
void burst_begin(kr_ctx *c, ref burst);
void particle_place(ref particle, ref at);
void particle_throw(ref particle, ref velocity);
void process_place_at(ref process, ref object);
void process_place_still(ref process);

void picture_begin(float size, float spin, uint32_t draw);         /* projectiles.c */
void picture_leave_world(void);
void purple_blast(void);
void purple_trail(kr_ctx *c);

/* ---- what flies off a fighter (hits.c), effects (effects.c) ----------------------------------------------- */

enum { BLOOD = 194 };                              /* a kind of object */
#define blood_is_on GLOBAL(int8_t, 0x8C3369A5u)    /* a player can turn it off */
float about_length(float x, float y);
void splash_with(uint32_t numbers);
void flash_begin(kr_ctx *c);
#define DROP_DRAW 0x8C073DA0u
void drop_draw(void);
void vanish(void);                                 /* the object AR6 and the running process */
void drops_there(void);                            /* bursts at the place AR0, with the velocity at AR1 */
void ice_there(void);
void ring_there(kr_ctx *c);                        /* where AR6 is: a ring, */
void orange_flash(kr_ctx *c);                      /* and flashes */
void large_flash(kr_ctx *c);
void green_flash(kr_ctx *c);
void slow_flash(kr_ctx *c);
void green_flash_too(kr_ctx *c);
void bursts_slower(void);                          /* with a fifth of its speed */
void pieces_burn(kr_ctx *c);
void pieces_bounce(kr_ctx *c);                     /* burning ones */
void fire_trail(kr_ctx *c);                        /* what the missile AR6 leaves behind */
void skull_trail(kr_ctx *c);
void spark_near(kr_ctx *c);
void swarm_gathers(kr_ctx *c);                     /* around the fighter AR6 */
void splinters_fly(kr_ctx *c);                     /* off him */
void bursts_on_him(void);                          /* on his opponent */
void part_to_object(kr_ctx *c);                    /* part number R0 of AR6 comes off: AR0, or zero is set */
void part_to_model(kr_ctx *c);

void screen_set(uint32_t brightness);
void screen_flashes(void);                         /* effects_moves.c */
void reptile_hurt(void);
void into_the_camera(kr_ctx *c);
void light_gathers(void);                          /* in his hand */
void green_light(kr_ctx *c);                       /* where AR6 is */
void other_light(kr_ctx *c);
void streaks(kr_ctx *c);
#define shadow_is_other GLOBAL(uint32_t, 0x8C309B6Cu)       /* which of the two colours Cage's has */
void whirlwind(void);
void whirled(void);                                /* it is AR6 that it lifts */
void ring_of_flames(void);
void sprays(void);
void mask_off(void);                               /* Scorpion's */
void mask_on(void);
void breathes_fire(void);
void light_rises(void);                          /* it grows and rises between AR6 and the camera */
void mouth_closed(void);
void smoke_rises(void);                            /* from AR6 */
void blood_drops_there(void);                      /* at the place AR0 */
void blood_bursts_there(void);
void burns(void);
void stiffens(void);                               /* nothing moves any more on AR6, and nothing burns */
void burns_no_more(void);
void stops_572(void);
void drop_from(kr_ctx *c);
void pool_there(kr_ctx *c);
void place_as(float sign);                         /* the part AR0 is where AR1 is, or on the other side */
void bursts_to_pieces(kr_ctx *c);                  /* explosion.c. For process_call: his opponent does */
void drop_ahead(kr_ctx *c);

/* ---- the course of a match (rounds.c, continues.c) --------------------------------------------------- */

/* A routine that is still the original's, or where an enhancement stands, as a C function. */
#define RECOMPILED(name, address) static void name(kr_ctx *c) { port_call(c, address); }
void body_for_place(kr_ctx *c);                    /* body_make, and his textures are read again if that is needed */

void after_match(kr_ctx *c);
void is_among_best(void);                          /* best.c. Carry: R0 matches in a row are enough for the list */
void best_begin(void);
void enters_initials(kr_ctx *c);                   /* player R2. For process_call */
void credits(kr_ctx *c);                           /* credits.c. All of these for process_call */
void more_credits(kr_ctx *c);
void names_pass(kr_ctx *c);
void film_of_end(kr_ctx *c);                       /* character R4's */
void screen_gets_dark(kr_ctx *c);                  /* by R1 every frame */
void winner_is_said(kr_ctx *c);                    /* messages.c. For process_call: who has won the round */

/* ---- what a fighter looks like (looks.c) ----------------------------------------------------------- */

void body_make(kr_ctx *c);                         /* AR6 for place R1: character R0 in costume R2; zero is set if there is no room */

/* ---- places for models (places.c) ------------------------------------------------------------------ */

void places_for_two(void);
void place_find(void);                             /* R0, or -1 */
void place_keep(void);
void model_read(kr_ctx *c);                        /* the model AR0 */
void model_read_and_tell(kr_ctx *c);               /* the word AR4 is 1 then */
void model_read_into(kr_ctx *c);                   /* place R1 */

/* ---- text (texts.c) ------------------------------------------------------------------------------------ */

void text_make(void);                              /* AR1 as an object of the kind R0 in the font R1, from F3 and F4 on: AR0 */
void text_make_up_to(void);                        /* its right end is there */
void number_from_left(kr_ctx *c);                  /* the number R0, of the kind R2; R6 is 2 for two digits at least */
void number_up_to(kr_ctx *c);
void number_centred(kr_ctx *c);
int  flat_from_mesh(kr_ctx *c);                    /* bars.c: a flat object from the mesh AR1: 0, with zero set, if there was no room */
void versus_if_two(kr_ctx *c);                     /* versus.c. For process_call: the screen before a match of two players */
void arena_words(void);                            /* rounds.c: AR5 is what there is to know of arena R0 */
void goes_after(ref object, float pull, float most);       /* arenas.c: a point beside AR3, as the process says */
void read_buttons(void);                           /* credits.c: R0 and R1 are what everybody presses, a bit for each button */

/* ---- the top of the screen (bars.c) --------------------------------------------------------------------- */

void clock_show(kr_ctx *c);
void winner_has_one_more(kr_ctx *c);               /* match */
void streaks_show(kr_ctx *c);
void rounds_show(kr_ctx *c);

/* ---- memory blocks (heap.c) ----------------------------------------------------------------------- */

ref  heap_take(uint32_t words);
void heap_give(ref memory);
void heap_init(void);
void words_clear(uint32_t address, int32_t count);

/* ---- lights and the glow (lights.c) ----------------------------------------------------------------------- */

void lights_init(void);
void glow_reset(void);
void glow_add(uint32_t colour);
void glow_add_times(uint32_t colour, uint32_t times);
void glow_from(ref object);
void part_shade(ref motion);
void lit_from_camera(void);                        /* the object AR0, by the light for effects */

/* ---- angles and vectors (vectors.c) --------------------------------------------------------------- */

#define QUARTER_TURN 1.5707963705062866f
#define HALF_TURN    3.1415927410125732f
#define FULL_TURN    6.2831854820251465f           /* the game also keeps them in variables: */

#define VECTOR(r) EDIT(struct vector, r)
#define half_turn  GLOBAL(float, 0x8C316410u)
#define full_turn  GLOBAL(float, 0x8C316414u)
#define minus_turn GLOBAL(float, 0x8C316418u)
#define scratch_a  GLOBAL(ref, 0x8C315544u)        /* two vectors for working out */
#define scratch_b  GLOBAL(ref, 0x8C315548u)
#define scratch_rotation GLOBAL(ref, 0x8C315540u)
#define quarter_turn GLOBAL(float, 0x8C31640Cu)

float angle_wrap(float angle);
void angles_wrap(void);                            /* the three at AR0 */
void angles_half(ref angles);                      /* between half a turn back and half a turn on */
void angles_whole(ref angles);                     /* between none and a whole turn */
static inline float turn_back(float angle) { return angle < 0.0f ? full_turn : minus_turn; }
void angles_add(struct vector *out, const struct vector *a, const struct vector *b);
void vector_add(struct vector *out, const struct vector *a, const struct vector *b);
void vector_subtract(struct vector *out, const struct vector *a, const struct vector *b);
void angles_between(struct vector *out, const struct vector *a, const struct vector *b);
void rotation_from_angles_or_none(struct rotation *out, const struct vector *angles);
void rotate_and_add(struct vector *out, const struct rotation *r, const struct vector *v, const struct vector *add);

/* These are whole routines of the game: they leave the registers as it does, the result in R0 above all. */
float angle_wrap_r0(float angle);
float direction_of(float x, float z);              /* 0 along z, a quarter turn along x */
float sine_of(float angle);                        /* the angle, brought into the turn, is left in R2 */
float cosine_of(float angle);
void sine_and_cosine(void);
float inverse_of(float number);
float root_of(float number);
float divide_of(float a, float b);
void rotation_from_angles(ref out, ref angles);
void rotate(ref out, ref rotation, ref v);
void rotation_upright_of(ref out);                 /* by the angle in R2, about the upright axis */
void vector_negate(ref v);
void vector_normalize(void);                       /* AR0 */
void vector_scale(void);                           /* AR0 is AR1 times F0 */
void vector_middle(void);                          /* AR0 is half way between AR1 and AR2 */
void angles_towards(kr_ctx *c);                    /* AR0: under which angles the place AR1 is seen from AR2 */
void distance_on_ground(void);                     /* F0: from R2 to AR2. AR0 is R2 then */
void vector_limit(struct vector *out, const struct vector *v, float limit);
void vector_vary(void);                            /* AR0: each axis times something from F1 to F2 */

#endif
