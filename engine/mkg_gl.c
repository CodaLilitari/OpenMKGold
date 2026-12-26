/* Draw into the same target used by the player overlays and texture packs.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_gl.h"

#ifndef MKG_HEADLESS
#include "kr_gl.h"

int mkg_gl_draw(const kr_scene *scene, const kr_raster_state *state) {
    return kr_gl_render_scene(scene, state);
}

int mkg_gl_movie(const uint32_t *argb, unsigned width, unsigned height) {
    return kr_gl_render_argb(argb, width, height);
}
#endif
