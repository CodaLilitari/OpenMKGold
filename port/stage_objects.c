/* Object and animation entries that the enhanced game intercepts. The plain game uses these directly.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "effects.h"

/* The first part leads back to its owner through the link used for siblings elsewhere. A model
 * consumes the full tree at AR1; a mesh consumes just its header and leaves AR1 alone. */
static void make_body(int whole_model) {
    spend(ROUTINE);
    ref saved = AR2;
    ref object = object_create();
    if (object) {
        AR2 = object;
        OBJECT(object)->model = AR1;
        ref root = whole_model ? parts_from_model() : part_from_mesh(AR1);
        if (root) {
            OBJECT(object)->parts = root;
            PART(root)->siblings.next = object;
            AR0 = object;
        } else {
            AR0 = object;
            object_free(object);
            AR0 = 0;
        }
    }
    AR2 = saved;
    set_flag(ZERO, !AR0);
}
PORT(8c0685e0, 116000) { (void)c; make_body(1); }
PORT(8c0689e0, 19000) { (void)c; make_body(0); }
PORT(8c067780, 48) { (void)c; object_show(world_objects, AR0); }

/* An effect script begins with the byte address of its first mesh. */
PORT(8c0686e0, 38000) {
    spend(ROUTINE);
    ref saved = AR1;
    AR1 = REF(*VIEW(uint32_t, R0));
    port_call_at(c, 0x8C068760u, 0x8C068718u);
    if (!LEAVE) AR1 = saved;
}

/* A pose has a displacement and packed angles. The displacement stays on the object until
 * consumed by the animation (or right away if MOVES_OBJECT is set). */
PORT(8c068f40, 6500) {
    spend(ROUTINE);
    ref old_object = AR0, old_part = AR1, old_count = AR2;
    struct object *o = OBJECT(AR6);
    if (!(R0 = o->animation)) {
        game_error();
        return;
    }
    AR1 = o->animation;
    const struct animation *clip = VIEW(struct animation, AR1);
    uint32_t frame = o->frame >= clip->count ? 0u : (uint32_t)o->frame;
    R0 = frame * clip->words;
    o->pose = HALVED(clip->frames) + R0;
    AR2 = clip->words - POSE_WORDS;
    AR1 = o->pose + POSE_WORDS;
    AR0 = o->numbered;
    if (AR0) {
        port_call(c, 0x8C069140u);                 /* unpack the numbered parts */
        if (LEAVE) return;
    }
    AR1 = o->animation;
    R0 = *VIEW(uint32_t, AR1 + 2);
    REGISTER(0x8C2F3100u) = R0 & MOVES_OBJECT;
    if (R0 & MOVES_OBJECT) object_settle(AR6);
    AR0 = old_object;
    AR1 = old_part;
    AR2 = old_count;
}

PORT(8c066620, 4000000) {
    spend(ROUTINE);
    port_call(c, 0x8C167A40u);                     /* draw the frame before advancing its counter */
    if (!LEAVE) REGISTER(0x8C309A20u)++;
}

/* The burst that ends an explosion, with the extra pieces used by the arcade effects. */
PORT(8c073640, 8200) {
    spend(ROUTINE);
    if (blood_is_on) {
        AR5 = REF(0x8C309F88u);
        port_go_on(c, 0x8C0736C0u);
    }
}

static void scatter(ref script) {
    spend(ROUTINE);
    struct pointers saved = pointers_push();
    AR4 = AR6;
    if (bursts(script)) {
        process_place_at(AR0, AR6);
        process_place_still(AR0);
    }
    pointers_pop(saved);
}
PORT(8c080120, 8400) { (void)c; scatter(0x000C2EA7u); }
PORT(8c0801e0, 8400) { (void)c; scatter(0x000C2EC0u); }

/* Shared last steps of pool_there and light_at. Their caller has already saved its registers
 * on the arcade stack. These entries can also be called separately by that convention. */
PORT(8c074a60, 38500) {
    spend(ROUTINE);
    if (object_from_script_at(c, R0, 0x8C074A72u)) {
        struct object *pool = OBJECT(AR6);
        pool->kind = 164;
        pool->position = *VIEW(struct vector, AR1);
        R0 = picture(0, SIZED, F2)->flags;
        show_in_world(c);
        if (!LEAVE) AR0 = AR6;
    }
    if (LEAVE) return;
    AR6 = stack_pop();
    AR1 = stack_pop();
}

PORT(8c075760, 38500) {
    spend(ROUTINE);
    motion_with(R0);
    if (!(FLAGS & ZERO)) {
        AR2 = AR1;
        if (object_from_script_at(c, 0x000C2A8Du, 0x8C0757A2u)) {
            struct object *light = OBJECT(AR6);
            light->kind = 152;
            light->position = VIEW(struct motion, AR2)->place;
            AR0 = light->parts;
            glow(0x100020);
            struct motion *m = picture(0, SIZED, 0.65f);
            m->shade = 255;
            m->draw = 0x8C0758C0u;
            show_picture();
        }
        if (LEAVE) return;
    }
    AR6 = stack_pop();
}
