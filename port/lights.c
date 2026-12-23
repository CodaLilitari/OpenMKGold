/* The glow that explosions and projectiles throw on the scene: a colour, and the place it comes from.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_game.h"

enum { NEUTRAL = 0x8000, BRIGHTEST = 0xFE00 };      /* 256 to a step of an ordinary 8-bit colour */

struct glow {
    uint16_t red, green, blue, unused;
    uint32_t base[3];
    struct vector position;
};
#define the_glow GLOBAL(struct glow, 0x8C337C60u)

static uint16_t brighter(uint16_t now, uint32_t by) {
    uint32_t sum = now + by;
    return (uint16_t)(sum > BRIGHTEST ? BRIGHTEST : sum);
}

/* Adds a colour given as RRGGBB, that many times. It then comes from nowhere in particular. */
void glow_add_times(uint32_t colour, uint32_t times) {
    spend(ROUTINE);
    struct glow *glow = &the_glow;
    glow->red = brighter(glow->red, times * (uint32_t)((int32_t)colour >> 16));
    glow->green = brighter(glow->green, times * (colour >> 8 & 0xFF));
    glow->blue = brighter(glow->blue, times * (colour & 0xFF));
    glow->position = (struct vector){0, 0, 0};
}

PORT(8c065c20, 24) {
    spend(ROUTINE);
    struct glow *glow = &the_glow;
    for (int i = 0; i < 3; i++) glow->base[i] = c->fr[4 + i];
    glow->position = (struct vector){0, 0, 0};
}
void glow_add(uint32_t colour) { glow_add_times(colour, 256); }
PORT(8c065c60, 24) { glow_add(c->r[4]); c->r[0] = 0x8C337C60u; }
PORT(8c065ce0, 24) { glow_add_times(c->r[4], R0); }

/* The glow comes from an object. */
void glow_from(ref object) {
    spend(ROUTINE);
    if (object) the_glow.position = VIEW(struct object, object)->position;
}
PORT(8c065d80, 24) { glow_from(c->r[4]); }

void glow_reset(void) {
    spend(ROUTINE);
    struct glow *glow = &the_glow;
    glow->position = (struct vector){0, 0, 0};
    glow->red = glow->green = glow->blue = NEUTRAL;
}
PORT(8c065dc0, 24) { (void)c; glow_reset(); }

/* ---- the lights: objects that are not drawn ----------------------------------------------------------------- */

static void light_show(ref light, uint32_t kind, float brightness, struct vector position) {
    struct object *o = OBJECT(light);
    o->brightness = brightness;
    o->kind = kind;
    o->position = position;
    AR0 = light;
    object_show(list_7184, light);
}

/* The scene's two, from both sides, and the one for effects. Those that are there stay as they are. */
void lights_init(void) {
    spend(ROUTINE);
    R0 = light_1;
    if (!light_1) {
        light_1 = object_create();
        OBJECT(light_1)->flags |= 8;
        light_show(light_1, 17, 0.9f, (struct vector){-0.31f, -2.0f, -0.32f});
    }
    R0 = light_2;
    if (!light_2) {
        light_2 = object_create();
        OBJECT(light_2)->flags |= 8;
        light_show(light_2, 18, 0.9f, (struct vector){0.31f, -2.0f, -0.32f});
    }
    R0 = effect_light;
    if (!effect_light) {
        effect_light = object_create();
        OBJECT(effect_light)->flags |= 8;
        light_show(effect_light, 19, 0.95f, (struct vector){-24.0f, -48.0f, 0.0f});
    }
}
PORT(8c0ebfe0, 700) { (void)c; lights_init(); }

/* Two more for a fight, straight above. */
PORT(8c08bdc0, 500) {
    (void)c;
    spend(ROUTINE);
    for (uint32_t i = 0; i < 2; i++) {
        object_create();
        GLOBAL(ref, 0x8C21FD64u + 4 * i) = AR0;
        light_show(AR0, 20 + i, 0.5f, (struct vector){0.0f, -20.0f, -20.0f});
    }
}

/* Object AR0 is lit by the effects' light, which stands close behind the camera. */
void lit_from_camera(void) {
    spend(ROUTINE);
    OBJECT(effect_light)->position = (struct vector){0.0f, 0.0f, -9.5f};
    R0 = kr_f_bits(-9.5f);
    OBJECT(AR0)->light = effect_light;
    OBJECT(AR0)->flags |= 0x80000;
}
PORT(8c064900, 24) { (void)c; lit_from_camera(); }
PORT(8c0994c0, 24) { (void)c; spend(ROUTINE); AR0 = effect_light; R0 = OBJECT(AR0)->flags |= 8; }

/* ---- shades -------------------------------------------------------------------------------------------- */

/* The part drawn next is as bright as its motion says: 255 is all of the light there is. */
void part_shade(ref motion) {
    spend(ROUTINE);
    int32_t shade = (int32_t)(GLOBAL(uint32_t, 0x8C337C94u) * MOTION(motion)->shade) >> 8;
    shade = shade < 0 ? 0 : shade > 256 ? 256 : shade;
    GLOBAL(int32_t, 0x8C337C80u) = GLOBAL(int32_t, 0x8C337C84u) = shade;
    uint32_t level = (uint32_t)(shade > 0 ? shade - 1 : 0);
    GLOBAL(uint32_t, 0x8C337C8Cu) = level;
    GLOBAL(uint32_t, 0x8C337C88u) = 0xFF000000u | level << 16 | level << 8 | level;
}
PORT(8c167ba0, 24) { (void)c; part_shade(AR1); }
