/* What becomes of the last opponent of the ladder when he is beaten: he goes up in lightning, his head bursts, and what was
 * in him flies off into the sky.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"
#include "scenes.h"

enum { HEAD = 2 };

/* ---- the camera ------------------------------------------------------------------------------------------------ */

PORT(8c07d680, 9000) {                             /* close to him, and then away */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step != 1) {
        process_sleep(10, 0x8C07D680u, step ? 3 : 1);
        return;
    }
    struct process *self = SELF;
    AR6 = the_camera;
    AR0 = AR7 + offsetof(struct process, goal) / 4;
    AR2 = AR4 + offsetof(struct object, position) / 4;
    AR1 = AR6 + offsetof(struct object, position) / 4;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    self->goal.y = F0 = 0.0f;
    vector_normalize();
    AR1 = AR0;
    F0 = 1.6f;
    vector_scale();
    self->goal.y = F0 = 0.0f;
    AR1 = AR0;
    AR2 = AR4 + offsetof(struct object, position) / 4;
    vector_add(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    self->goal.y = F0 = self->goal.y + -1.4f;
    AR2 = AR0;
    AR1 = AR4 + offsetof(struct object, position) / 4;
    AR0 = AR7 + offsetof(struct process, goal_angles) / 4;
    angles_towards(c);
    self->goal_angles.z = 0.0f;
    self->goal.y = F0 = self->goal.y + -0.9f;
    self->frames = R0 = 100;
    process_start(0x8C07D8E0u, 0);
    EDIT(struct process, AR0)->ar4 = AR7;
    EDIT(struct process, AR0)->ar6 = AR4;
    process_call(c, camera_flies, 0x8C07D680u, 2);
}
PORT(8c07d8e0, 9000) {                             /* he rises, and turns to it */
    spend(ROUTINE);
    if (step_now()) {
        process_end();
        return;
    }
    struct process *self = SELF;
    const struct object *he = VIEW(struct object, AR6);
    self->goal = he->position;
    self->goal_angles.x = 0.0f;
    self->goal_angles.z = -0.35f;
    F0 = VIEW(struct process, AR4)->goal_angles.y;
    if (!((R1 = he->flags) & MIRRORED)) F0 = -F0;
    F0 = F0 - quarter_turn;
    self->goal_angles.y = angle_wrap_r0(F0);
    self->frames = R0 = 80;
    process_call(c, camera_flies, 0x8C07D8E0u, 1);
}

/* ---- the end ----------------------------------------------------------------------------------------------------- */

#define head_is_gone   GLOBAL(uint32_t, 0x8C30BA3Cu)
#define it_is_out      GLOBAL(uint32_t, 0x8C30BA40u)
#define rings_apart    GLOBAL(uint32_t, 0x8C30BA44u)

PORT(8c07da60, 60000) {                            /* it gets dark, and then nothing is left */
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 2) {
        object_free(AR0 = SELF->local[0]);
        process_end();
        return;
    }
    if (!step) {
        process_sleep(37, 0x8C07DA60u, 1);
        return;
    }
    if (step == 1) {
        AR0 = AR6;
        object_leave_list(AR0);
        AR1 = 0x000C26D3;
        port_call(c, 0x8C0689E0u);
        if (LEAVE) return;
        if (!(FLAGS & ZERO)) {
            SELF->local[0] = AR0;
            struct object *screen = OBJECT(AR0);
            screen->kind = 168;
            screen->flags |= 2;
            screen->position.z = F0 = 16.0f;
            object_show_world(c, AR0);
            if (LEAVE) return;
        }
        show_in_world(c);
        if (LEAVE) return;
        AR4 = 29;
        AR5 = 0x000C2BC2;
    } else if ((int32_t)--AR4 >= 0) {
        spend(48);
    } else {
        R0 = 0;
        spend(ROUTINE);
        GLOBAL(uint32_t, 0x8C337B5Cu) = R0;
        all_unseen(list_7170);
        all_unseen(world_objects);
        all_unseen(list_7178);
        all_unseen(list_7180);
        all_unseen(list_7174);
        OBJECT(AR6)->flags &= ~(uint32_t)HIDDEN;
        GLOBAL(uint32_t, 0x8C21FD6Cu) = R0 = 1;
        process_sleep(1, 0x8C07DA60u, 3);
        return;
    }
    screen_set(*VIEW(uint32_t, AR5++));
    process_sleep(2, 0x8C07DA60u, 2);
}
/* The object AR0, if there is one, comes towards the camera. */
static void comes_closer(void) {
    spend(ROUTINE);
    set_flag(ZERO, !AR0);
    if (!AR0) return;
    AR3 = AR0;
    OBJECT(AR3)->position.y = OBJECT(AR3)->position.y + -0.7f;
    AR0 = scratch_a;
    AR1 = the_camera + offsetof(struct object, position) / 4;
    AR2 = AR3 + offsetof(struct object, position) / 4;
    vector_subtract(VECTOR(AR0), VECTOR(AR1), VECTOR(AR2));
    AR1 = AR0;
    AR0 = AR3 + offsetof(struct object, velocity) / 4;
    F0 = 0.02f;
    vector_scale();
}
PORT(8c07dd20, 100) { (void)c; comes_closer(); }
PORT(8c07de00, 9000) {                             /* once it is time, his head shows another mesh */
    (void)c;
    spend(ROUTINE);
    if (step_now()) {
        R0 = head_is_gone;
        if (R0) {
            AR0 = part_with(AR6, R0 = HEAD);
            if (!(FLAGS & ZERO)) {
                R0 = 0x00162D69;
                part_set_mesh(AR0, R0);
            }
            process_end();
            return;
        }
        spend(16);
    }
    process_sleep(1, 0x8C07DE00u, 1);
}
/* Bursts at his head. */
static void bursts_there(kr_ctx *c) {              /* the script AR3 */
    spend(ROUTINE);
    motions_start_over();
    parts_find_places(c);
    if (LEAVE) return;
    part_and_motion_with(R0 = HEAD);
    R4 = 193;
    process_start(BURSTS, 192);
    if (FLAGS & CARRY) return;
    struct process *p = EDIT(struct process, AR0);
    p->ar5 = AR3;
    p->place = MOTION(AR1)->place;
    process_place_still(AR0);
}
static void head_bursts(kr_ctx *c, ref script) { spend(ROUTINE); AR3 = script; bursts_there(c); }
PORT(8c07e340, 70000) { head_bursts(c, 0x000C2D90); }
PORT(8c07e380, 70000) { head_bursts(c, 0x000C2D92); }
PORT(8c07e3c0, 70000) { bursts_there(c); }
static void swells(float by) {                     /* for the drawing of a part */
    spend(ROUTINE);
    if (!paused_by) MOTION(AR1)->size = F0 = MOTION(AR1)->size + by;
}
PORT(8c07e560, 24) { (void)c; swells(0.0015f); }
PORT(8c07e5c0, 24) { (void)c; swells(0.002f); }
PORT(8c07e620, 24) { (void)c; swells(0.0025f); }
PORT(8c07e680, 24) { (void)c; swells(0.015f); }
/* Something swells in his head, faster and faster, and bursts it. */
PORT(8c07dec0, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        AR0 = part_with(AR6, R0 = HEAD);
        if (!(FLAGS & ZERO)) {
            AR2 = AR0;
            SELF->local[0] = R0 = 0;
            AR1 = 0x0015B4B1;
            parts_from_model();
            if (!(FLAGS & ZERO)) part_add_motion(AR0);
        }
        if (FLAGS & ZERO) {
            process_sleep(104, 0x8C07DEC0u, 4);
            return;
        }
        SELF->local[0] = AR0;
        MOTION(AR1)->flags |= SIZED;
        MOTION(AR1)->size = 0.01f;
        AR4 = AR1;
        AR1 = AR2;
        spend(ROUTINE);
        list_prepend(AR1, AR0);
        MOTION(AR4)->draw = R0 = 0x8C07E560u;
        process_sleep(52, 0x8C07DEC0u, 1);
        return;
    case 1:
        MOTION(AR4)->draw = R0 = 0x8C07E5C0u;
        process_sleep(26, 0x8C07DEC0u, 2);
        return;
    case 2:
        MOTION(AR4)->draw = R0 = 0x8C07E620u;
        process_sleep(26, 0x8C07DEC0u, 3);
        return;
    case 3:
        MOTION(AR4)->draw = R0 = 0x8C07E680u;
        step = 4;
        /* fall through */
    case 4:
        play_from_list(c, SOUNDS_2, R0 = 108);
        if (LEAVE) return;
        process_start(0x8C07DE00u, 0);
        green_flash(c);
        if (LEAVE) return;
        comes_closer();
        break;
    case 5:
    case 6:
    case 7:
        large_flash(c);
        if (LEAVE) return;
        head_bursts(c, step == 6 ? 0x000C2D90 : 0x000C2D92);
        break;
    case 8:
        green_flash(c);
        if (LEAVE) return;
        comes_closer();
        break;
    case 9: head_bursts(c, 0x000C2D92); break;
    case 10:
        AR0 = SELF->local[0];
        set_flag(ZERO, !AR0);
        if (AR0) {
            spend(ROUTINE);
            part_free(AR0, part_object(AR0));
        }
        AR5 = 25;
        head_bursts(c, 0x000C2D92);
        if (!LEAVE) process_sleep(1, 0x8C07DEC0u, 11);
        return;
    default:
        if ((int32_t)--AR5 < 0) {
            process_end();
            return;
        }
        spend(24);
        head_bursts(c, 0x000C2D92);
        if (!LEAVE) process_sleep(1, 0x8C07DEC0u, 11);
        return;
    }
    if (!LEAVE) process_sleep(2, 0x8C07DEC0u, step + 1);
}
PORT(8c07e4a0, 300) {                              /* two pictures that others are made of */
    (void)c;
    spend(2 * ROUTINE);
    part_and_motion_with(R0 = 1);
    PART(AR0)->flags |= ALONE;
    MOTION(AR1)->flags |= SIZED | TURNS;
    MOTION(AR1)->size = 0.2f;
    MOTION(AR1)->draw = 0x8C151300u;
    OBJECT(AR6)->velocity.y = F0 = 0.13f;
    process_end();
}
PORT(8c07e6e0, 500) {
    (void)c;
    spend(2 * ROUTINE);
    part_and_motion_with(R0 = 1);
    PART(AR0)->flags |= ALONE | EACH;
    MOTION(AR1)->flags |= SIZED | TURNS;
    MOTION(AR1)->draw = 0x8C151300u;
    MOTION(AR1)->size = random_float(0.5f) + 0.35f;
    MOTION(AR1)->spin.y = random_around(1.0f);
    MOTION(AR1)->spin.z = random_around(1.0f);
    OBJECT(AR6)->velocity.y = F0 = 0.07f;
    process_end();
}

static void stops_113(void) { spend(ROUTINE); process_kill_id(113); }
PORT(8c1339a0, 36100) { (void)c; stops_113(); }
/* How it goes: the screen flickers, and then all of that begins. */
static void one_blend_on(kr_ctx *c) { port_go_on(c, 0x8C097A60u); }
PORT(8c07e800, 4000000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    switch (step) {
    case 0:
        process_kill_all_of(35);
        finish_timer = R0 = 1;
        bars_away();
        stops_113();
        places_for_two();
        AR4 = 0x000C2E8F;
        head_is_gone = 1;
        place_find();
        R1 = R0;
        AR4 = 0x000C2E90;
        AR0 = 0x0015B438;
        model_read_and_tell(c);
        if (LEAVE) return;
        AR1 = 0x0015C903;
        port_call(c, 0x8C0685E0u);
        if (LEAVE) return;
        if (FLAGS & ZERO) break;
        AR4 = AR0;
        struct object *white = OBJECT(AR4);
        white->kind = 629;
        white->position.x = -200.0f;
        white->position.y = F0 = -128.0f;
        show_flat(list_7178, AR0, 0xA2);
        AR5 = 3;
        /* fall through */
    case 2:
        if (step == 2) {
            if ((int32_t)--AR5 < 0) {
                object_free(AR0 = AR4);
                break;
            }
            spend(84);
        }
        play_from_list(c, SOUNDS_2, R0 = 105);
        if (LEAVE) return;
        OBJECT(AR4)->flags &= ~(uint32_t)HIDDEN;
        process_sleep(3, 0x8C07E800u, 1);
        return;
    case 1:
        OBJECT(AR4)->flags = R0 = OBJECT(AR4)->flags | HIDDEN;
        process_sleep(5, 0x8C07E800u, 2);
        return;
    case 3:
        play_from_list(c, SOUNDS_2, R0 = 106);
        if (LEAVE) return;
        AR0 = GLOBAL(ref, 0x8C316290u);
        AR1 = 0x8C07D680u;
        spend(ROUTINE);
        process_restart();
        EDIT(struct process, AR0)->ar4 = AR6;
        process_start(0x8C07DA60u, 0);
        process_start(0x8C07DEC0u, 0);
        OBJECT(AR6)->animation = 0x0014D255;
        OBJECT(AR6)->frame = (int32_t)(R0 = 0);
        R5 = 26;
        process_call(c, one_blend_on, 0x8C07E800u, 4);
        return;
    default:
        do_script(c, 0x8C30B420u);
        return;
    }
    play_from_list(c, SOUNDS_2, R0 = 107);
    if (!LEAVE) process_sleep(1, 0x8C07E800u, 3);
}

/* ---- what was in him ------------------------------------------------------------------------------------------------ */

PORT(8c07f260, 100) {                              /* a halo that grows, more and more slowly */
    (void)c;
    spend(ROUTINE);
    if (!paused_by) MOTION(AR1)->size = F0 = MOTION(AR1)->size + (1.0f - MOTION(AR1)->size) * 0.1f;
    part_shade(AR1);
}
static void halo(kr_ctx *c) {
    spend(ROUTINE);
    struct pointers kept = pointers_push();
    AR4 = AR6;
    if (object_from_script(c, 0x000C2DC8u)) {
        spend(ROUTINE);
        part_and_motion_with(R0 = 1);
        MOTION(AR1)->flags |= SIZED;
        MOTION(AR1)->size = 0.2f;
        MOTION(AR1)->shade = 255;
        MOTION(AR1)->draw = 0x8C07F260u;
        object_go_to(AR6, AR4);
        OBJECT(AR6)->position.y = F0 = OBJECT(AR6)->position.y + -1.75f;
        show_picture();
    }
    if (LEAVE) return;
    pointers_pop(kept);
}
PORT(8c07f140, 9000) { halo(c); }
/* He rises into the sky, slowly turning, and faster and faster. */
static void fades_away(kr_ctx *c) { port_go_on(c, 0x8C092760u); }
PORT(8c07ec00, 100000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    struct object *he = OBJECT(AR6);
    switch (step) {
    case 0:
        he->angles.z = F0 = 4.8f;
        AR0 = GLOBAL(ref, 0x8C316290u);
        AR1 = 0x8C07EFA0u;
        spend(ROUTINE);
        process_restart();
        EDIT(struct process, AR0)->ar4 = AR6;
        process_sleep(40, 0x8C07EC00u, 1);
        return;
    case 1:
        play_from_list(c, SOUNDS_2, R0 = 106);
        if (LEAVE) return;
        halo(c);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, R0 = 105);
        if (!LEAVE) process_sleep(40, 0x8C07EC00u, 2);
        return;
    case 3:
        if ((int32_t)--AR5 < 0) {
            play_from_list(c, SOUNDS_2, R0 = 106);
            if (LEAVE) return;
            AR4 = the_camera;
            break;
        }
        spend(53);
        /* fall through */
    case 2:
        if (step == 2) {
            process_start(0x8C07F2E0u, 0);
            EDIT(struct process, AR0)->ar4 = AR6;
            AR5 = 60;
        }
        he->spin.y = 0.002f + he->spin.y;
        he->velocity.y = he->velocity.y + 0.003f;
        F0 = he->angles.z + 0.03f;
        if (F0 > 6.28f) F0 = 6.28f;
        he->angles.z = F0;
        process_sleep(1, 0x8C07EC00u, 3);
        return;
    case 4:
        F0 = OBJECT(AR4)->position.y;
        if (21.0f > F0) {
            spend(46);
            break;
        }
        OBJECT(AR4)->position.y = 21.0f;
        OBJECT(AR4)->velocity.y = 0.0f;
        play_from_list(c, SOUNDS_2, R0 = 109);
        if (LEAVE) return;
        play_from_list(c, SOUNDS_2, R0 = 105);
        if (!LEAVE) process_sleep(30, 0x8C07EC00u, 5);
        return;
    case 5:
        R1 = 3;
        process_call(c, fades_away, 0x8C07EC00u, 6);
        return;
    case 6:
        R0 = 169;
        objects_free_kind(c);
        if (!LEAVE) process_sleep(6, 0x8C07EC00u, 7);
        return;
    default:
        if ((int32_t)--AR4 < 0) {
            process_end();
            return;
        }
        spend(29);
        process_sleep(6, 0x8C07EC00u, 7);
        return;
    }
    OBJECT(AR4)->velocity.y = F0 = 0.004f + OBJECT(AR4)->velocity.y;       /* the camera follows him */
    process_sleep(1, 0x8C07EC00u, 4);
}
PORT(8c07efa0, 9000) {                             /* the camera looks up at him from below */
    spend(ROUTINE);
    uint32_t step = step_now();
    struct process *self = SELF;
    if (!step) {
        AR0 = self->stack;
        *EDIT(ref, AR0) = AR4;
        self->stack = ++AR0;
        self->goal.y = OBJECT(AR6)->position.y;
        self->goal.x = OBJECT(AR4)->position.x;
        self->goal.z = OBJECT(AR4)->position.z;
        self->goal_angles.x = 4.712f;
        self->goal_angles.y = 0.0f;
        self->goal_angles.z = 0.0f;
        F0 = 0.0f;
        self->frames = R0 = 50;
        process_call(c, camera_flies, 0x8C07EFA0u, 1);
        return;
    }
    if (step == 1) {
        AR0 = self->stack - 1;
        AR4 = *VIEW(ref, AR0);
        self->stack = AR0;
    }
    process_sleep(120, 0x8C07EFA0u, 2);
}
/* Up there is a ring of light, and others come down towards it. */
static void ring_above(kr_ctx *c) {
    spend(ROUTINE);
    if (!object_from_script(c, 0x000C2DD8u)) return;
    struct object *ring = OBJECT(AR6);
    ring->kind = 169;
    ring->light = effect_light;
    ring->velocity.y = -0.33333f;
    ring->spin.z = -0.3f;
    spend(ROUTINE);
    part_and_motion_with(R0 = 1);
    MOTION(AR1)->draw = R0 = 0x8C07F5E0u;
    object_go_to(AR6, AR4);
    ring->position.y = F4;
    show_in_world(c);
}
PORT(8c07f4e0, 9000) { ring_above(c); }
PORT(8c07f5e0, 24) {                               /* one that has passed the camera begins from above again */
    (void)c;
    spend(ROUTINE);
    ref ar2 = AR2, ar6 = AR6;
    AR6 = part_object(AR0);
    AR2 = the_camera;
    F0 = OBJECT(AR6)->position.y + 9.99f;
    if (!(F0 > OBJECT(AR2)->position.y)) OBJECT(AR6)->position.y = F0 = 59.89f + F0;
    AR6 = ar6;
    AR2 = ar2;
}
PORT(8c07f2e0, 200000) {
    spend(ROUTINE);
    uint32_t step = step_now();
    if (step > 1) {
        R0 = *VIEW(uint32_t, AR4);
        if (!R0) {
            process_end();
            return;
        }
        spend(56);
    } else {
        if (step) {
            R0 = it_is_out;
            if (!R0) spend(23), step = 0;
        }
        if (!step) {
            process_sleep(1, 0x8C07F2E0u, 1);
            return;
        }
        if (object_from_script(c, 0x000C2DE3u)) {
            object_go_to(AR6, AR4);
            OBJECT(AR6)->position.y = 25.0f;
            OBJECT(AR6)->spin.z = F0 = -0.1f;
            show_in_world(c);
        }
        if (LEAVE) return;
        AR3 = 6;
        F4 = 60.0f;
        for (;; spend(15)) {
            ring_above(c);
            if (LEAVE) return;
            F4 = F4 - 9.99f;
            if ((int32_t)--AR3 < 0) break;
        }
        AR4 = 0x000C2D97;
    }
    rings_apart = R0 = *VIEW(uint32_t, AR4++);     /* a list of numbers, each with how long */
    AR2 = *VIEW(uint32_t, AR4++);
    process_sleep(AR2, 0x8C07F2E0u, 2);
}
