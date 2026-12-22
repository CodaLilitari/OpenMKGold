/* The port's checker (tools/port/check.c): what is known about each routine of the game.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef PORT_CHECK_H
#define PORT_CHECK_H

#include "kr/kr.h"

typedef struct check_routine {
    uint32_t address;
    const char *name;
    kr_fn original, ours;             /* ours is 0 while the routine is not in C */
    uint32_t keep[4];                 /* words of the register page that something may read afterwards, one bit each */
    uint8_t returns;                  /* 1: R0 is a result, 2: FR0 is */
    const char *given;                /* how to call it apart from the game (tools/port/check.py), or 0 */
    uint8_t leaves;                   /* it calls the console's libraries, so it must not run twice */
    uint8_t arguments;                /* what it takes: a bit each for r4 to r7 and fr4 to fr7 */
    uint8_t begins;                   /* it begins the script of a move */
    const uint32_t *blocks;           /* where each stretch of its code without a jump begins, and its jumps, plus 1 */
    unsigned block_count;
    const uint32_t *numbers;          /* that stand in its code */
    unsigned number_count;
    uint8_t mode;
    unsigned long calls, compared, interrupted, wrong, other_time;
    uint64_t longest;
    unsigned tried;                   /* calls that the game did not make */
    unsigned noted;
} check_routine;

extern check_routine check_table[];
extern const uint32_t check_count;
extern const uint32_t check_written[], check_written_count;      /* the variables that some routine writes, in order */

/* Every routine of the game is replaced by one that comes here. */
void check_enter(kr_ctx *c, check_routine *f);

#endif
