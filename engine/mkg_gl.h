/* Native window rendering. The host owns the context and presentation.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_GL_H
#define MKG_GL_H

#ifndef MKG_HEADLESS
#include "kr_raster.h"

int mkg_gl_draw(const kr_scene *scene, const kr_raster_state *state);
int mkg_gl_movie(const uint32_t *argb, unsigned width, unsigned height);
#endif

#endif
