/* The port's checker (tools/port/check.c): what is known about each routine of the game.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef PORT_CHECK_H
#define PORT_CHECK_H

#include "kr/kr.h"

enum { TRY_NOT, TRY_NUMBERS, TRY_ANGLES, TRY_ON_PART, TRY_ON_OBJECT };

typedef struct check_routine {
    uint32_t address;
    const char *name;
    kr_fn original, ours;             /* ours is 0 while the routine is not in C */
    uint32_t keep[4];                 /* words of the register page that something may read afterwards, one bit each */
    uint8_t returns;                  /* 1: R0 is a result, 2: FR0 is */
    uint8_t attempt;                  /* how to call it apart from the game */
    uint8_t mode;
    unsigned long calls, compared, interrupted, wrong, other_time;
    uint64_t longest;
} check_routine;

extern check_routine check_table[];
extern const uint32_t check_count;

/* Every routine of the game is replaced by one that comes here. */
void check_enter(kr_ctx *c, check_routine *f);

#endif
