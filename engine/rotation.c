/* Matrix operations shared by the standalone game and the disc-free tests.
 * Adapted from katana-recomp runtime/src/kr_core.c.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "rotation.h"
#include "kr/kr.h"

/* Use the same quarter-wave polynomial as katana-recomp runtime/src/kr_core.c.
 * The native game never links that CPU core. Host sin() near a quarter
 * turn can differ by two float steps under FE_TOWARDZERO and desync a
 * match even before the first hit. Keep axes exact and round once. */
static float turn_sine(uint32_t phase) {
    unsigned step = phase & 0x3FFFu;
    if (phase & 0x4000u) step = 0x4000u - step;
    if (!step) return 0.0f;
    if (step == 0x4000u) return (phase & 0x8000u) ? -1.0f : 1.0f;
    double x = step * (6.283185307179586 / 65536.0);
    double z = x * x;
    double p = -1.0 / 121645100408832000.0;
    p =  1.0 / 355687428096000.0 + z * p;
    p = -1.0 / 1307674368000.0 + z * p;
    p =  1.0 / 6227020800.0 + z * p;
    p = -1.0 / 39916800.0 + z * p;
    p =  1.0 / 362880.0 + z * p;
    p = -1.0 / 5040.0 + z * p;
    p =  1.0 / 120.0 + z * p;
    p = -1.0 / 6.0 + z * p;
    float value = (float)(x * (1.0 + z * p));
    return (phase & 0x8000u) ? -value : value;
}

/* Gold also asks its C library for a sine or cosine (8C1757BC, 8C175418),
 * for the camera in finishing scenes and for pieces that fly off. Host
 * sinf() and cosf() differ in the last bit between systems, at about one
 * angle in forty, and the results are part of the compared state. Take off
 * whole quarter turns, sum the series in doubles and round once. */
float mkg_angle_sine(float angle, unsigned quarters) {
    double x = angle;
    if (!(x > -1e6 && x < 1e6)) return 0.0f;
    double turns = x * 0.6366197723675814;
    int whole = (int)(turns < 0 ? turns - 0.5 : turns + 0.5);
    /* A quarter turn in two parts. The product with the first is exact. */
    x = (x - whole * 1.5707963267341256) - whole * 6.077100506506192e-11;
    double z = x * x, p;
    quarters += (unsigned)whole;
    if (quarters & 1u) {
        p =  1.0 / 20922789888000.0;
        p = -1.0 / 87178291200.0 + z * p;
        p =  1.0 / 479001600.0 + z * p;
        p = -1.0 / 3628800.0 + z * p;
        p =  1.0 / 40320.0 + z * p;
        p = -1.0 / 720.0 + z * p;
        p =  1.0 / 24.0 + z * p;
        p = -1.0 / 2.0 + z * p;
        p =  1.0 + z * p;
    } else {
        p = -1.0 / 1307674368000.0;
        p =  1.0 / 6227020800.0 + z * p;
        p = -1.0 / 39916800.0 + z * p;
        p =  1.0 / 362880.0 + z * p;
        p = -1.0 / 5040.0 + z * p;
        p =  1.0 / 120.0 + z * p;
        p = -1.0 / 6.0 + z * p;
        p = x * (1.0 + z * p);
    }
    return (float)(quarters & 2u ? -p : p);
}

void kr_fsca(kr_ctx *c, int n) {
    kr_setf(c, n, turn_sine(c->fpul));
    kr_setf(c, n + 1, turn_sine(c->fpul + 16384u));
}
void kr_ftrv(kr_ctx *c, int n) {
    float v[4];
    for (int k = 0; k < 4; k++) v[k] = kr_f(c, n + k);
    for (int i = 0; i < 4; i++) {
        float x = kr_xf(c, i) * v[0];
        for (int j = 1; j < 4; j++) x += kr_xf(c, i + j * 4) * v[j];
        kr_setf(c, n + i, x);
    }
}
