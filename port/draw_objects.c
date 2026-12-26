/* Position each articulated part twice where needed. The game wants weapon
 * and hit positions in world space. The renderer wants them in camera space.
 * Matrices are stacked only at joints that turn. A child without a local
 * rotation can reuse its parent's matrix without multiplying by identity.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "drawmath.h"

enum {
    CAMERA_SPACE = 2, LIGHT_NORMALS = 0x80000,
    ROTATION_DIRTY = 0x10, HAS_ROTATION = 0x20,
    ROTATION_BITS = ROTATION_DIRTY | HAS_ROTATION,
    PART_ZERO = offsetof(struct part, position) / 4,
    PART_ANGLES = offsetof(struct part, angles) / 4,
    OBJECT_ZERO = offsetof(struct object, position) / 4,
    OBJECT_ANGLES = offsetof(struct object, angles) / 4
};

#define transformed  GLOBAL(struct rotation, 0x8C338738u)
#define relative_pos GLOBAL(struct vector, 0x8C338438u)
#define screen_pos   GLOBAL(struct vector, 0x8C338638u)
#define part_pos     GLOBAL(struct vector, 0x8C338538u)
#define owner        REGISTER(0x8C337C58u)
#define player_index GLOBAL(int32_t, 0x8C337C5Cu)
#define object_luma  REGISTER(0x8C337C94u)
#define condition    REGISTER(0x8C2F312Cu)
#define joint_matrix 0x8C338738u
#define local_matrix 0x8C338338u
#define euler_table  0x8C337F34u
#define axis_table   0x8C337F14u

static uint32_t bytes_of(ref p) { return 0x8C000000u | (ADDRESS(p) & 0x00FFFFFFu); }

static int straight(const struct vector *angles) {
    return !(kr_f_bits(angles->x) | kr_f_bits(angles->y) | kr_f_bits(angles->z));
}

/* Mirroring negates the first row, including any zeroes. */
static void mirror(ref at) {
    struct rotation *r = EDIT(struct rotation, at);
    for (int i = 0; i < 3; i++) r->m[i] = -r->m[i];
    FLAGS |= ROTATION_BITS;
}

static ref axis_for(uint32_t flags) {
    return HALVED(euler_table) + (flags >> 24 & 7u) + (flags & ANIMATED ? 8u : 0u);
}

static void turn_joint(kr_ctx *c, ref part, uint32_t flags, ref parent) {
    AR4 += sizeof(struct rotation);
    AR1 = part + PART_ANGLES;
    R1 = *VIEW(uint32_t, axis_for(flags));
    AR0 = HALVED(AR4);
    port_call(c, R1);
    if (LEAVE) return;
    AR2 = AR0;
    AR1 = parent;
    port_call(c, 0x8C167D00u);
}

/* A pose gives an offset from the object's origin. Unguided objects
 * use their position as is. */
static void object_position(kr_ctx *c, ref object) {
    const struct object *o = VIEW(struct object, object);
    R0 = o->pose;
    if (R0) {
        AR2 = R0;
        AR1 = AR3;
        AR3 = object + OBJECT_ZERO;
        port_call(c, 0x8C166C00u);
    } else {
        *VECTOR(AR0) = o->position;
        F0 = o->position.z;
    }
}

static void object_places(kr_ctx *c) {
    spend(ROUTINE);
    stack_push(AR0); stack_push(AR1); stack_push(AR2); stack_push(AR3);
    stack_push(AR4); stack_push(AR5); stack_push(R4);
    const struct object *o = VIEW(struct object, AR6);
    AR5 = o->flags;
    AR1 = AR6 + OBJECT_ANGLES;
    R1 = *VIEW(uint32_t, HALVED(euler_table) + (AR5 >> 24 & 7u));
    AR3 = AR0 = HALVED(joint_matrix);
    port_call(c, R1);
    if (LEAVE) return;
    if (AR5 & MIRRORED) mirror(AR0);
    AR0 = HALVED(c->r[15]);
    object_position(c, AR6);
    if (LEAVE) return;
    AR0 = o->parts;
    AR4 = joint_matrix;
    AR1 = HALVED(joint_matrix);
    AR2 = HALVED(c->r[15]);
    port_call(c, 0x8C166FC0u);
    if (LEAVE) return;
    R4 = stack_pop(); AR5 = stack_pop(); AR4 = stack_pop(); AR3 = stack_pop();
    AR2 = stack_pop(); AR1 = stack_pop(); AR0 = stack_pop();
    set_flag(CARRY, 0);
}

/* The world-space walk hands a pointer to its local position down the tree.
 * Reserve that room on the game's stack for native and original callers alike. */
PORT(8c166d40, 80000) {
    c->r[15] -= 52;
    object_places(c);
    c->r[15] += 52;
}

static void part_places(kr_ctx *c, ref at) {
    spend(ROUTINE);
    ref parent = AR1, origin = AR2, matrices = AR4;
    const struct part *p = VIEW(struct part, at);
    if (straight(&p->angles)) AR4 = bytes_of(parent);
    else {
        R1 = p->flags;
        turn_joint(c, at, R1, parent);
        if (LEAVE) return;
    }

    AR3 = origin;
    AR2 = at + PART_ZERO;
    AR0 = HALVED(c->r[15]);
    port_call(c, 0x8C166C00u);
    if (LEAVE) return;
    AR2 = at;
    AR1 = p->motion;
    if (AR1) {
        ref motion = AR1;
        struct motion *m = MOTION(motion);
        R1 = m->flags;
        if (R1 & PLACED) {
            AR0 = motion + offsetof(struct motion, place) / 4;
            AR3 = HALVED(c->r[15]);
            AR2 = motion + offsetof(struct motion, point) / 4;
            AR1 = HALVED(AR4);
            port_call(c, 0x8C166C00u);
            if (LEAVE) return;
        } else m->place = *VIEW(struct vector, AR0);
        R0 = m->flags;
        if (R0 & TURNED) m->turned = *(const struct rotation *)port_view(AR4);
    }

    AR0 = at;
    AR1 = HALVED(AR4);
    R0 = p->children.last;
    condition = !R0;
    if (R0) {
        AR2 = HALVED(c->r[15]);
        R0 = 0x8C166FC0u;
        list_each(c, AR0, R0);
        if (LEAVE) return;
    }
    AR4 = matrices;
    AR1 = parent;
    AR2 = origin;
    set_flag(CARRY, 0);
}

PORT(8c166fc0, 80000) {
    c->r[15] -= 56;
    part_places(c, AR0);
    c->r[15] += 56;
}

static void camera_product(kr_ctx *c) {
    spend(ROUTINE);
    stack_push(AR1); stack_push(AR2);
    R1 = *VIEW(uint32_t, HALVED(axis_table) + (VIEW(struct object, AR6)->flags >> 24 & 15u));
    AR0 = HALVED(c->r[15]);
    AR1 = AR6 + OBJECT_ANGLES;
    port_call(c, R1);
    if (LEAVE) return;
    R0 = VIEW(struct object, AR6)->flags;
    if (R0 & MIRRORED) mirror(AR0);
    AR2 = AR0;
    AR1 = HALVED(0x8C338038u);
    AR0 = HALVED(0x8C316388u);
    port_call(c, 0x8C167D00u);
    if (LEAVE) return;
    AR0 = HALVED(0x8C316388u);
    AR2 = stack_pop();
    AR1 = stack_pop();
}
PORT(8c167280, 320) {
    c->r[15] -= 68;
    camera_product(c);
    c->r[15] += 68;
}

/* A sprite over the picture is already in camera space. For the world,
 * compose the camera's transform with the object's and subtract the eye. */
static void into_view(kr_ctx *c, const struct object *object) {
    int screen = (AR6 & CAMERA_SPACE) != 0;
    AR1 = AR5 + OBJECT_ANGLES;
    AR3 = AR0 = HALVED(screen ? joint_matrix : local_matrix);
    R4 = 0;
    if (straight(&object->angles)) {
        struct rotation *r = EDIT(struct rotation, AR0);
        *r = (struct rotation){{1,0,0, 0,1,0, 0,0,1}};
        if (AR6 & MIRRORED) {
            r->m[0] = -1.0f;
            FLAGS |= ROTATION_BITS;
        } else R4 = 1;
    } else {
        AR2 = HALVED(euler_table) + (AR6 >> 24 & 7u);
        R1 = *VIEW(uint32_t, AR2);
        port_call(c, R1);
        if (LEAVE) return;
        if (AR6 & MIRRORED) mirror(AR0);
    }

    AR0 = HALVED(screen ? 0x8C338638u : 0x8C338438u);
    object_position(c, AR5);
    if (screen || LEAVE) return;
    draw_rotation = draw_camera;
    if (R4) transformed = draw_camera;
    else {
        AR2 = local_matrix;
        AR0 = joint_matrix;
        draw_product(c, &draw_rotation, draw_origin, port_view(local_matrix), &transformed);
    }
    relative_pos.x -= draw_eye.x;
    relative_pos.y -= draw_eye.y;
    relative_pos.z -= draw_eye.z;
    screen_pos = draw_turn(c, &draw_rotation, relative_pos);
    AR0 = HALVED(0x8C338638u);
}

static void object_light(kr_ctx *c, ref light) {
    AR1 = light;
    if (AR6 & LIGHT_NORMALS) {
        if (light) {
            R0 = VIEW(struct object, light)->flags & 8;
            AR6 |= R0;
            AR0 = AR5;
            draw_lighting(c);
            return;
        }
        AR6 &= ~LIGHT_NORMALS;
    }
    if (!light) object_luma = draw_level;
    else {
        R0 = kr_ftrc_f(VIEW(struct object, light)->brightness * 256.0f);
        int32_t amount = (int32_t)R0;
        object_luma = (amount < 80 ? 80u : amount > 256 ? 256u : R0) * draw_level >> 8;
    }
}

PORT(8c167da0, 2000000) {
    spend(ROUTINE);
    struct object *object = OBJECT(AR0);
    R0 = object->parts;
    if (R0) {
        AR6 = object->flags;
        AR5 = AR0;
        player_index = AR5 == fighter_1 ? 0 : AR5 == fighter_2 ? 1 : -1;
        if (AR6 & HIDDEN) AR0 = R0;
        else {
            FLAGS &= ~ROTATION_BITS;
            into_view(c, object);
            if (LEAVE) return;
            F0 = object->depth = VIEW(struct vector, AR0)->z;
            object_light(c, object->light);
            owner = AR5;
            AR0 = object->parts;
            AR1 = HALVED(joint_matrix);
            AR4 = joint_matrix;
            AR2 = HALVED(0x8C338638u);
            /* The arcade-effects hook uses this address to recognize the root. */
            port_call_at(c, 0x8C168260u, 0x8C1681DAu);
            if (LEAVE) return;
        }
    }
    set_flag(CARRY, 0);
}

/* Forward order rather than list_each's backward walk. A flash overlay can
 * temporarily supply the other end and adjust the link offset by two. */
PORT(8c167c40, 4000000) {
    spend(ROUTINE);
    const struct list *list = VIEW(struct list, AR0);
    uint32_t render = R0, next_link = list->link + 2;
    ref object = list->first;
    for (;;) {
        R0 = object;
        if (!object) break;
        AR0 = object;
        ref next = *VIEW(ref, object + next_link);
        port_call_at(c, render, 0x8C167C9Au);
        if (LEAVE) return;
        if (FLAGS & CARRY) break;
        object = next;
        spend(27);
    }
    AR0 = object;
    set_flag(ZERO, !object);
}

PORT(8c167a40, 4000000) {
    spend(ROUTINE);
    GLOBAL(float, 0x8C337C98u) = 0.0f;
    port_call(c, 0x8C05F840u);
    port_call(c, 0x8C1675E0u);
    draw_level = draw_fade > 256 ? 256 : draw_fade;
    if (!REGISTER(0x8C337C9Cu)) {
        AR0 = HALVED(0x8C309AC8u);
        if (VIEW(struct list, AR0)->last) {
            R0 = 0x8C167DA0u;
            list_each(c, AR0, R0);
            if (LEAVE) return;
        }
        static const uint32_t layers[] = {0x8C309AB8u, 0x8C309A8Cu, 0x8C309A7Cu, 0x8C309A9Cu};
        static const uint32_t caller[] = {0x8C167AB6u, 0x8C167AC8u, 0x8C167ADAu, 0x8C167AECu};
        for (int i = 0; i < 4; i++) {
            AR0 = HALVED(layers[i]);
            R0 = 0x8C167DA0u;
            port_call_at(c, 0x8C167C40u, caller[i]);
            if (LEAVE) return;
        }
    }
    AR0 = HALVED(0x8C309A3Cu);
    R0 = 0x8C167DA0u;
    REGISTER(0x8C337D8Cu) = 1;
    list_each(c, AR0, R0);
    if (LEAVE) return;
    REGISTER(0x8C337D8Cu) = 0;
    if (!REGISTER(0x8C337C9Cu)) port_call(c, 0x8C16B5C0u);
    port_call(c, 0x8C05F880u);
}

/* While off screen a leaf waits several frames between projection attempts.
 * A joint with children still has to position them. */
enum { OFFSCREEN = 0x2000, WAIT_BITS = 0xF00000, WAIT_TICK = 0x100000 };

static int due(struct part *part) {
    R6 = part->flags;
    if (!(R6 & OFFSCREEN)) return 1;
    R1 = WAIT_BITS;
    R0 = (R6 & WAIT_BITS) + WAIT_TICK;
    condition = (int32_t)R0 >= GLOBAL(int32_t, 0x8C309A2Cu);
    if (condition) R0 = 0;
    part->flags = R6 = (R6 & ~WAIT_BITS) | R0;
    if (condition) return 1;
    R2 = part->children.last;
    return R2 != 0;
}

struct bounds { struct vector centre; float radius; };
struct mesh_info {
    uint32_t unused, model, sphere, unused2[3], index;
};

static int in_view(kr_ctx *c, const struct part *part) {
    if (R6 & (WAIT_BITS | UNSEEN)) return 0;
    draw_origin = part_pos;
    if (AR6 & 0x60u) draw_origin.z *= 512.0f;
    AR2 = HALVED(AR4);
    if ((AR6 | R6) & 0x80u) return 1;
    AR0 = part->mesh;
    if (!AR0) return 1;
    const struct mesh_info *mesh = VIEW(struct mesh_info, AR0);
    AR1 = mesh->model;
    R0 = mesh->sphere;
    if (!R0) {
        float z = part_pos.z;
        return !(z < 1.0f || fabsf(part_pos.x) > z * 640.0f || fabsf(part_pos.y) > z * 480.0f);
    }
    if (FLAGS & ROTATION_DIRTY) {
        draw_rotation = *VIEW(struct rotation, AR2);
        FLAGS &= ~ROTATION_DIRTY;
    }
    const struct bounds *box = port_view(R0);
    draw_model(c, &draw_rotation, draw_origin, draw_view);
    struct vector p = draw_point(c, box->centre);
    float scale = p.z > 1.0f ? 2048.0f / (p.z * 5.0f) : 512.0f;
    float x = p.x * scale + 320.0f, y = p.y * scale + 240.0f;
    float r = box->radius * scale;
    return !(x + r < 0.0f || x - r > 640.0f || y + r < 0.0f || y - r > 480.0f ||
             p.z < (REGISTER(0x8C337CA0u) ? 6.0f : 1.0f));
}

/* A billboard may keep its own angles or drop the camera's rotation. Its
 * children still inherit the original matrix. */
static void billboard(kr_ctx *c, ref at) {
    if (!(R6 & 0x1600u)) return;
    if (R6 & 0x1000u) {
        uint32_t n = R6 >> 24 & 15u;
        if (R6 & ANIMATED) n = 16 + (n & 7u);
        R1 = *VIEW(uint32_t, HALVED(axis_table) + n);
        AR1 = at + PART_ANGLES;
        AR2 = AR0 = HALVED(local_matrix);
        port_call_at(c, R1, 0x8C168704u);
        if (LEAVE) return;
        R0 = AR6 | R6;
        if (R0 & MIRRORED) mirror(AR0);
    } else {
        if (AR6 & CAMERA_SPACE) return;
        AR0 = local_matrix;
        struct rotation *local = port_edit(local_matrix, sizeof *local);
        if (FLAGS & ROTATION_BITS) {
            draw_rotation = draw_inverse;
            draw_product(c, &draw_rotation, draw_origin, VIEW(struct rotation, AR2), local);
        } else *local = (struct rotation){{1,0,0, 0,1,0, 0,0,1}};
    }
    FLAGS |= ROTATION_BITS;
    AR2 = HALVED(local_matrix);
}

enum motion_result { DRAW_MESH, JUST_CHILDREN, CANCEL_OBJECT };

static enum motion_result before_mesh(kr_ctx *c, ref at) {
    REGISTER(0x8C337C80u) = object_luma;
    REGISTER(0x8C337C84u) = draw_fade;
    uint32_t shade = (int32_t)draw_fade > 0 ? draw_fade - 1 : 0;
    REGISTER(0x8C337C8Cu) = shade;
    REGISTER(0x8C337C88u) = 0xff000000u | shade | (shade << 8) | (shade << 16);
    AR0 = at;
    AR1 = VIEW(struct part, at)->motion;
    if (!AR1) return DRAW_MESH;
    R0 = VIEW(struct motion, AR1)->draw;
    if (R0) {
        ref matrix = AR2;
        port_call_at(c, R0, 0x8C1688FCu);
        if (LEAVE || !AR0) return CANCEL_OBJECT;
        if (AR0 == (ref)-1) return JUST_CHILDREN;
        AR2 = matrix;
    }
    const struct motion *m = VIEW(struct motion, AR1);
    R0 = m->flags;
    if (R0 & SIZED) {
        struct rotation *r = EDIT(struct rotation, AR2);
        float k = m->size;
        if (FLAGS & ROTATION_BITS) draw_scale(r, k);
        else *r = (struct rotation){{k,0,0, 0,k,0, 0,0,k}};
        FLAGS |= ROTATION_BITS;
    }
    if (game_phase != 9) {
        if (GLOBAL(uint8_t, 0x8C33620Du)) draw_resize(c, at, 0);
        if (GLOBAL(uint8_t, 0x8C337C50u)) draw_resize(c, at, 1);
    }
    return DRAW_MESH;
}

static void draw_mesh(kr_ctx *c, ref at, ref parent) {
    if (FLAGS & ROTATION_DIRTY) draw_rotation = *VIEW(struct rotation, AR2);
    AR0 = at;
    AR3 = VIEW(struct part, at)->mesh;
    if (!AR3) {
        if (AR6 & 0x20000u) port_call_at(c, 0x8C168F20u, 0x8C168A36u);
        return;
    }
    const struct mesh_info *mesh = VIEW(struct mesh_info, AR3);
    AR1 = mesh->model;
    if (!AR1) {
        port_call_at(c, 0x8C16A4E0u, 0x8C168A58u);
        return;
    }
    uint32_t data = REGISTER(AR1 + 4);
    if (!data || (data & 0xc0000000u) == 0xc0000000u) return;
    c->r[4] = data + (mesh->index + 1) * 32;
    int32_t type = GLOBAL(int8_t, c->r[4]);
    GLOBAL(int32_t, 0x8C337C54u) = type;
    if (type & 128) {
        c->r[5] = bytes_of(parent);
        c->r[6] = AR6 & MIRRORED;
        if (REGISTER(0x8C337B84u)) {
            port_call_at(c, 0x8C16A340u, 0x8C168ABCu);
            GLOBAL(float, 0x8C337C98u) += 320.0f;
        } else port_call_at(c, 0x8C169C80u, 0x8C168AF4u);
        return;
    }
    uint32_t flags = AR6;
    c->r[5] = R0 = flags & MIRRORED;
    if (type & 1) {
        port_call_at(c, 0x8C169220u, 0x8C168B1Au);
        if (flags & 0x40000u) {
            AR0 = at;
            c->r[4] = 0x8C338538u;
            port_call_at(c, 0x8C16B3A0u, 0x8C168B2Cu);
        }
    } else if (type & 2) port_call_at(c, 0x8C169480u, 0x8C168B6Cu);
    else if (type & 4) port_call_at(c, 0x8C1696A0u, 0x8C168B6Cu);
    else {
        REGISTER(0x8C33974Cu) = bytes_of(parent);
        port_call_at(c, 0x8C169880u, 0x8C168B6Cu);
    }
}

static void part_tree(kr_ctx *c, ref at, ref parent, ref origin, ref matrices) {
    AR3 = origin;
    struct part *part = PART(at);
    if (straight(&part->angles)) {
        AR4 = bytes_of(parent);
        draw_rotation = *VIEW(struct rotation, parent);
        FLAGS &= ~ROTATION_DIRTY;
    } else {
        turn_joint(c, at, R6, parent);
        if (LEAVE) return;
    }
    AR2 = at + PART_ZERO;
    AR0 = HALVED(0x8C338538u);
    port_call(c, 0x8C166CC0u);
    if (LEAVE) return;
    if (!in_view(c, part)) {
        AR0 = at;
        part->flags = R6 |= OFFSCREEN;
        if (AR6 & 0x4000u) {
            port_call_at(c, 0x8C0671A0u, 0x8C168D08u);
            if (!LEAVE) { owner = 0; spend(137); }
            return;
        }
        spend(203);
    } else {
        part->flags = R6 &= ~OFFSCREEN;
        AR2 = HALVED(AR4);
        billboard(c, at);
        if (LEAVE) return;
        enum motion_result what = before_mesh(c, at);
        if (LEAVE) return;
        if (what == CANCEL_OBJECT) { owner = 0; spend(137); return; }
        if (what == DRAW_MESH) draw_mesh(c, at, parent);
    }

    AR0 = at;
    R0 = part->children.last;
    if (R0) {
        GLOBAL(struct vector, c->r[15]) = part_pos;
        AR1 = HALVED(AR4);
        AR2 = HALVED(c->r[15]);
        R0 = part->children.count;
        if (R0 == 1) {
            AR0 = part->children.last;
            port_call_at(c, 0x8C168260u, 0x8C168BC8u);
        } else {
            R0 = 0x8C168260u;
            port_call_at(c, 0x8C06B680u, 0x8C168BECu);
        }
        if (LEAVE) return;
    }
    AR2 = origin;
    AR1 = parent;
    AR4 = matrices;
}

PORT(8c168260, 2000000) {
    spend(ROUTINE);
    if (owner && due(PART(AR0))) {
        c->r[15] -= 84;
        part_tree(c, AR0, AR1, AR2, AR4);
        c->r[15] += 84;
        if (LEAVE) return;
    }
    set_flag(CARRY, 0);
}
