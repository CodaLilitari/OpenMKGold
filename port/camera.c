/* The camera. It is an object like any other, and the scene is seen from it. In a fight it stands to the side of the
 * two fighters and keeps both in the picture.
 *
 * Angles here are about the upright axis: 0 looks along z.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

#define whole_turn GLOBAL(float, 0x8C31CCECu)
#define beside     GLOBAL(struct flat, 0x8C31627Cu)   /* from the middle to the side the camera is on: length 1 */
#define side       GLOBAL(struct flat, 0x8C316274u)   /* a place on that side */

/* ---- shakes --------------------------------------------------------------------------------------------- */

/* A blow or a fall shakes it: R4 says in which way of several. */
struct shaking { uint32_t times, frames; float height; };
#define SHAKES 0x000C8729u
#define SHAKE  0x8C0DA9E0u
void shake(uint32_t how) {
    R4 = how;
    spend(ROUTINE);
    process_kill_id(32);                           /* one at a time */
    process_start(SHAKE, 32);
}
PORT(8c0da980, 45000) { (void)c; shake(R4); }
PORT(8c0da9e0, 170) {
    (void)c;
    spend(ROUTINE);
    switch (step_now()) {
    case 0:
        R4 = 3 * R4;
        AR0 = R4 + SHAKES;
        R5 = VIEW(struct shaking, AR0)->times;
        R4 = VIEW(struct shaking, AR0)->frames;
        F6 = VIEW(struct shaking, AR0)->height;
        break;
    case 1:
        F0 = OBJECT(AR6)->position.y = OBJECT(AR6)->position.y - F6;
        process_sleep(R4, SHAKE, 2);
        return;
    default:
        if (!--R5) {
            process_end();
            return;
        }
        spend(76);
    }
    AR6 = the_camera;
    F0 = OBJECT(AR6)->position.y = F6 + OBJECT(AR6)->position.y;
    process_sleep(R4, SHAKE, 1);
}

/* The camera's own process shows something else for a while, in a finishing move or anywhere but in phase 2. R0 is for
 * its routine. */
void camera_does(uint32_t id, uint32_t routine) {
    spend(ROUTINE);
    process_find_id(id);
    AR1 = routine;
    spend(ROUTINE);
    process_restart();
}
PORT(8c0a8320, 2600) { camera_does(c->r[4], c->r[5]); }
void after_finish(uint32_t routine) {
    spend(ROUTINE);
    R1 = finishing_move;
    if (!R1) {
        R1 = game_phase;
        if (R1 == 2) return;
    }
    uint32_t which = R0;
    camera_does(18, routine);
    R0 = which;
    EDIT(struct process, AR0)->r5 = which;
    EDIT(struct process, AR0)->ar4 = AR6;
}
PORT(8c0a5760, 2700) { (void)c; after_finish(0x8C0A59C0u); }
PORT(8c0a5800, 2700) { (void)c; after_finish(0x8C0A5900u); }

/* ---- where things are in the picture ------------------------------------------------------------------ */

/* The angle at which the camera would look straight at an object. */
static float angle_to_see(ref object) {
    spend(ROUTINE);
    AR1 = the_camera;
    const struct vector *eye = &OBJECT(AR1)->position, *at = &OBJECT(object)->position;
    F1 = eye->z;
    F2 = at->x - eye->x;
    F3 = at->z - F1;
    return F0 = QUARTER_TURN - direction_of(F2, F3);
}

/* How far an object is from the middle of the picture, as an angle. */
float off_centre(ref object) {
    spend(ROUTINE);
    uint32_t r1 = R1, r2 = R2;
    float d = angle_to_see(object) - OBJECT(the_camera)->angles.y;
    d = (-HALF_TURN > d ? FULL_TURN : 0.0f) + d;
    d = d - (HALF_TURN > d ? 0.0f : FULL_TURN);
    R1 = r1;
    R2 = r2;
    return F0 = 0.0f > d ? -d : d;
}

/* Both fighters: the first in R0 and the second in R1. R2 is how far they may be. */
static void both_off_centre(void) {
    spend(ROUTINE);
    F2 = 0.3f;
    AR0 = fighter_2;
    F1 = off_centre(AR0);
    AR0 = fighter_1;
    off_centre(AR0);
}

/* The square of the way from an object to the middle between the fighters. */
static void far_from_middle(ref object) {
    spend(ROUTINE);
    const struct vector *at = &OBJECT(object)->position;
    F3 = middle.x;
    F5 = (at->x - middle.x) * (at->x - middle.x);
    F6 = (at->z - middle.z) * (at->z - middle.z);
    F4 = F5 + F6;
}

/* Steps back from what the camera sees: x in R0 and z in R1. */
void camera_forward(float steps) {
    spend(ROUTINE);
    F3 = -steps;
    F2 = OBJECT(the_camera)->angles.y;
    sine_and_cosine();
    F0 = F0 * F3;
    F1 = F3 * F1;
}

/* ---- where it goes ------------------------------------------------------------------------------------ */

/* The direction from object AR6 to the place (R4, R5), in the same two: length 1. */
void towards_place(void) {
    spend(ROUTINE);
    const struct vector *at = &OBJECT(AR6)->position;
    F4 = F4 - at->x;
    F5 = F5 - at->z;
    F2 = F5 * F5;
    F0 = F4 * F4;
    F2 = F0 + F2;
    float scale = inverse_of(root_of(F2));
    F4 = F4 * scale;
    F5 = scale * F5;
}

/* Where the camera AR6 should stand: (R4, R5), beside the middle, on the side it is nearer to. The further the fighters
 * are apart, the further away. R0 is the angle it should look at from there. */
static float camera_aim(void) {
    spend(ROUTINE);
    float away = apart * 1.7625f;
    if (7.05f > away) away = 7.05f;
    if (away > 10.5f) away = 10.5f;
    float dx = beside.x * away, dz = away * beside.z;
    struct flat here = {dx + middle.x, dz + middle.z}, there = {-dx + middle.x, -dz + middle.z};
    const struct vector *at = &OBJECT(AR6)->position;
    float to_here = (at->z - here.z) * (at->z - here.z) + (at->x - here.x) * (at->x - here.x);
    float to_there = (at->z - there.z) * (at->z - there.z) + (at->x - there.x) * (at->x - there.x);
    if (to_here > to_there) here = there;
    F4 = here.x;
    F5 = here.z;
    F2 = middle.x - here.x;
    F3 = middle.z - here.z;
    F1 = direction_of(F2, F3) - QUARTER_TURN;
    return angle_wrap_r0(whole_turn - F1);
}

/* How far the camera's angle is from that, in R3. */
static void camera_off_aim(void) {
    spend(ROUTINE);
    uint32_t r0 = R0, r1 = R1, r2 = R2, r5 = R5;
    float aim = angle_wrap_r0(camera_aim());
    float d = angle_wrap_r0(OBJECT(AR6)->angles.y) - aim;
    F3 = 0.0f > d ? -d : d;
    R2 = r2;
    R1 = r1;
    R0 = r0;
    R5 = r5;
}

static void camera_drift(void) {
    spend(ROUTINE);
    camera_aim();
    towards_place();
    F4 = F4 * 0.1f;
    F5 = F5 * 0.1f;
    OBJECT(AR6)->velocity.x = F4;
    OBJECT(AR6)->velocity.z = F5;
}

/* Object AR0 leaves the picture: the camera AR6 goes along the line between the fighters, whichever way brings it back. */
static void camera_catch_up(void) {
    spend(ROUTINE);
    float now = off_centre(AR0);
    struct object *o = OBJECT(AR6);
    F4 = o->position.x;
    F5 = o->position.z;
    o->position.x = towards[0].x * 0.1f + F4;
    F3 = towards[0].z * 0.1f + F5;
    o->position.z = F3;
    float then = off_centre(AR0);
    F1 = now;
    F2 = then > now ? -1.0f : 1.0f;
    o->position.x = F4;
    o->position.z = F5;
    float speed = then - 0.3f;
    speed = (0.0f > speed ? -speed : speed) * 4.285714149475098f;
    F3 = 0.03f > speed ? 0.03f : speed;
    F4 = F2 * (F3 * towards[0].x);
    F5 = F2 * (F3 * towards[0].z);
    o->velocity.x = F4;
    o->velocity.z = F5;
}

/* Up when it is near and both fighters are in the air, and down to eye height again otherwise. Up is negative. */
#define EYE_HEIGHT (-1.5f)
static void camera_height(void) {
    spend(ROUTINE);
    struct object *o = OBJECT(AR6);
    F0 = middle.x;
    F1 = middle.z;
    F2 = (o->position.x - F0) * (o->position.x - F0);
    F3 = (o->position.z - F1) * (o->position.z - F1) + F2;
    if (!(F3 > 55.0f)) {
        AR0 = fighter_1;
        AR1 = fighter_2;
        F1 = OBJECT(AR1)->position.y;
        F0 = OBJECT(AR0)->position.y;
        if (F0 > F1) F0 = F1;
        if (!(F0 > -2.0f)) {
            F1 = o->position.y;
            F0 = -1.8f > F1 ? 0.0f : -0.03f;
            o->velocity.y = F0;
            return;
        }
    }
    F1 = o->position.y;
    float speed = 0.03f;
    if (!(EYE_HEIGHT > F1)) {
        o->position.y = EYE_HEIGHT;
        speed = 0.0f;
    }
    o->velocity.y = F0 = speed;
}

/* ---- round the fighters ------------------------------------------------------------------------------- */

/* The direction of an angle: x in R2 and z in R3. */
static void angle_to_direction(float angle) {
    spend(ROUTINE);
    F3 = sine_of(QUARTER_TURN - angle);
    F2 = cosine_of(F2);
}

/* That many steps along it. */
static void angle_to_place(float angle, float steps) {
    spend(ROUTINE);
    angle_to_direction(angle_wrap_r0(angle));
    F2 = F2 * steps;
    F3 = steps * F3;
}

/* The camera's own angle at its place beside the middle. */
static float angle_beside(void) {
    spend(ROUTINE);
    F2 = beside.x;
    F3 = beside.z;
    F1 = direction_of(F2, F3) - QUARTER_TURN;
    float angle = (whole_turn - F1) - HALF_TURN;
    if (0.0f > angle) angle = whole_turn + angle;
    else if (!(whole_turn > angle)) angle = angle - whole_turn;
    return F0 = angle;
}

/* Seven steps from the origin, at angle R7 and looking back. */
static void camera_circle(void) {
    spend(ROUTINE);
    F7 = -(F7 + QUARTER_TURN);
    F3 = cosine_of(F7);
    sine_of(F2);
    F7 = -F7 - QUARTER_TURN;
    F3 = F3 * 7.0f;
    F0 = F0 * 7.0f;
    struct object *o = OBJECT(AR6);
    o->position.x = F3;
    o->position.z = F0;
    o->angles.y = F7;
}

/* Is a place on that side of the line through the two fighters? */
static int on_the_left(float x, float z, const struct vector *a, const struct vector *b) {
    return 0.0f > (x - a->x) * (b->z - z) - (b->x - x) * (z - a->z);
}

/* A view the process AR7 brings the camera to, from the table at AR0: an angle and a distance from object AR4, then
 * the two angles to look at, the height, and one number more. R7 is 1, or -1 for the view from the other side. If the
 * camera would get to the other side of the fighters, it goes half way round. */
static void view_choose(void) {
    spend(ROUTINE);
    AR1 = the_camera;
    const struct vector *eye = &OBJECT(AR1)->position;
    const struct vector *a = &OBJECT(fighter_1)->position, *b = &OBJECT(fighter_2)->position;
    const struct vector *at = &OBJECT(AR4)->position;
    int left = on_the_left(eye->x, eye->z, a, b);
    float base = angle_beside();
    float x, z;
    for (int again = 0;; again = 1) {
        F6 = VIEW(float, AR0)[1];
        angle_to_place(F7 * *VIEW(float, AR0) + base, F6);
        x = F2 + at->x;
        z = F3 + at->z;
        if (again || finishing_move || on_the_left(x, z, a, b) == left) break;
        base = base + HALF_TURN;
    }
    AR0 += 2;
    const float *view = VIEW(float, AR0);
    struct process *self = SELF;
    self->goal.x = x;
    self->goal.z = z;
    self->goal_angles.x = view[0];
    F1 = F7 * view[1];
    self->goal_angles.y = F1 + base;
    self->goal.y = view[2];
    self->number[18] = view[3];
    AR0 += 4;
    self->goal_angles.z = 0.0f;
    self->frames = R0 = 40;
}

/* The camera is where the process wanted it, and stands still. */
static void camera_arrive(ref camera) {
    spend(ROUTINE);
    struct object *o = OBJECT(camera);
    o->position = SELF->goal;
    o->angles = SELF->goal_angles;
    object_stand_still(camera);
    object_stop_turning(camera);
}

/* ---- setting it up -------------------------------------------------------------------------------------- */

static void camera_reset(void) {
    spend(ROUTINE);
    AR0 = the_camera;
    struct object *o = OBJECT(AR0);
    o->position = o->angles = o->velocity = o->spin = (struct vector){0, 0, 0};
    R0 = 0;
}

/* Where a fight begins, from the arena's table. */
#define arena_view GLOBAL(ref, 0x8C31CCFCu)
void camera_begin(void) {
    spend(ROUTINE);
    AR0 = the_camera;
    AR1 = arena_view;
    OBJECT(AR0)->position = VIEW(struct vector, AR1)[0];
    OBJECT(AR0)->angles = VIEW(struct vector, AR1)[1];
    AR1 += 6;
    GLOBAL(uint32_t, 0x8C31D838u) = 0;
    side = (struct flat){0.0f, F0 = -1.0f};
}

/* ---- where they stand in the game --------------------------------------------------------------------- */

PORT(8c0a5f00, 48) { (void)c; angle_to_see(AR0); }
PORT(8c0a3e60, 72) { (void)c; off_centre(AR0); }
PORT(8c0a3de0, 168) { (void)c; both_off_centre(); }
PORT(8c0a3fe0, 24) { (void)c; far_from_middle(AR6); }
PORT(8c06c4c0, 48) { (void)c; camera_forward(F0); }
PORT(8c0a5300, 72) { (void)c; towards_place(); }
PORT(8c0a5080, 72) { (void)c; camera_aim(); }
PORT(8c0a4f60, 144) { (void)c; camera_off_aim(); }
PORT(8c0a3f60, 168) { (void)c; camera_drift(); }
PORT(8c0a3c40, 168) { (void)c; camera_catch_up(); }
PORT(8c0a4060, 24) { (void)c; camera_height(); }
PORT(8c0a6000, 72) { (void)c; angle_to_direction(F0); }
PORT(8c0a5fa0, 120) { (void)c; angle_to_place(F0, F6); }
PORT(8c0a5260, 48) { (void)c; angle_beside(); }
PORT(8c0a6240, 72) { (void)c; camera_circle(); }
PORT(8c0a5c60, 400) { (void)c; view_choose(); }
PORT(8c0a6a40, 72) { (void)c; camera_arrive(AR6); }
PORT(8c0a53c0, 24) { (void)c; camera_reset(); }
PORT(8c0a5440, 24) { (void)c; camera_begin(); }

/* Object AR6 stops. */
PORT(8c0a5520, 24) {
    (void)c;
    spend(ROUTINE);
    OBJECT(AR6)->spin = OBJECT(AR6)->velocity = (struct vector){0, 0, 0};
    R0 = 0;
}
PORT(8c0a55c0, 24) {
    spend(ROUTINE);
    AR6 = the_camera;
    AR0 = HALVED(c->r[4]);
    OBJECT(AR6)->position = *VIEW(struct vector, AR0);
    AR0 += 3;
    F0 = OBJECT(AR6)->position.z;
}
PORT(8c0a56c0, 24) {
    (void)c;
    spend(ROUTINE);
    AR6 = the_camera;
    OBJECT(AR6)->position.y = F0 = EYE_HEIGHT;
}

/* Three distances from AR1 on, over the frames there are for them: speeds. The frames are R0 less those in which the
 * camera gets going and slows down, at AR2 and AR3, plus how much those two count for. */
PORT(8c0a6420, 98) {
    (void)c;
    spend(ROUTINE);
    const uint32_t *from = VIEW(uint32_t, AR2), *to = VIEW(uint32_t, AR3);
    float frames = kr_bits_f(to[1]) + (kr_bits_f(from[1]) + (float)(int32_t)(R0 - from[0] - to[0]));
    float share = inverse_of(frames);
    const float *in = VIEW(float, AR1);
    float *out = &VECTOR(AR0)->x;
    for (int i = 0; i < 3; i++) {
        out[i] = share * in[i];
        if (i < 2) spend(25);
    }
    F1 = share * in[3];
    RC = 0xFFFFFFFFu;
}

/* The object AR6 turns to the camera. */
void face_camera(void) {
    spend(ROUTINE);
    ref ar1 = AR1;
    AR1 = the_camera;
    F0 = -OBJECT(AR1)->angles.y;
    R1 = OBJECT(AR6)->flags;
    if (R1 & MIRRORED) F0 = OBJECT(AR1)->angles.y;
    OBJECT(AR6)->angles.y = F0;
    AR1 = ar1;
}
PORT(8c1668e0, 24) { (void)c; face_camera(); }
