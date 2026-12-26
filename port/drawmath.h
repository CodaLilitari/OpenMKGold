/* The transform shared by Gold's model and particle passes.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_DRAWMATH_H
#define MKG_DRAWMATH_H

#include "mkg_game.h"

#define draw_rotation GLOBAL(struct rotation, 0x8C337BE0u)
#define draw_origin   GLOBAL(struct vector, 0x8C337C04u)
#define draw_view     ((const float *)port_view(0x8C337B8Cu))

float draw_dot(kr_ctx *c, const struct vector *a, const struct vector *b);
struct vector draw_vertex(kr_ctx *c, struct vector p);
struct vector draw_point(kr_ctx *c, struct vector p);
struct vector draw_turn(kr_ctx *c, const struct rotation *r, struct vector p);
void draw_product(kr_ctx *c, const struct rotation *a, struct vector move, const struct rotation *b, struct rotation *out);
void draw_model(kr_ctx *c, const struct rotation *r, struct vector move, const float *projection);

#define draw_camera    GLOBAL(struct rotation, 0x8C338038u)
#define draw_inverse   GLOBAL(struct rotation, 0x8C338138u)
#define draw_eye       GLOBAL(struct vector, 0x8C338238u)
#define draw_fade      REGISTER(0x8C337930u)
#define draw_level     REGISTER(0x8C337C90u)

void draw_scale(struct rotation *matrix, float size);
void draw_resize(kr_ctx *c, ref part, int second);
void draw_lighting(kr_ctx *c);

#endif
