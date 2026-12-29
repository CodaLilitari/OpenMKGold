/* SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum) */
#ifndef OPENMKGOLD_ROTATION_H
#define OPENMKGOLD_ROTATION_H

/* The sine of an angle in radians, that many quarter turns further on.
 * One quarter gives the cosine. The same bits on every system. */
float mkg_angle_sine(float angle, unsigned quarters);

#endif
