/* What the files about the computer's fighter share: drone.c, thinking.c, answers.c and goro.c.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_DRONE_H
#define MKG_DRONE_H

#include "mkg_game.h"

#define difficulty   GLOBAL(int32_t, 0x8C3249D4u)      /* as set, from 0 */
#define decided      GLOBAL(uint32_t, 0x8C31E3DCu)     /* he has thought of something */
#define fight_began  GLOBAL(uint32_t, 0x8C316208u)     /* the frame it did */

/* drone.c */
void plan_take_up(void);
void note(uint32_t doing);
void go_on(kr_ctx *c);
void take_up_and_go_on(kr_ctx *c);
void drone_answers(void);
int  run_too_long(void);
void run_over(kr_ctx *c);
void run_at_opponent(kr_ctx *c);
int  opponent_does_one(void);
void in_the_air(kr_ctx *c);
void then_12(kr_ctx *c);
void near_enough(kr_ctx *c);
void close_in(kr_ctx *c);
void move_from_list(kr_ctx *c, uint32_t list);
void move_b(kr_ctx *c);
enum { RUNNING = 0x0014D12C, STARTS_TO_RUN = 0x0014D14A };              /* animations */

/* drone_moves.c: what he can do, and ways to wait. Those with a routine and a step come back to it. */
void one_of(kr_ctx *c, uint32_t list);
void one_by_number(kr_ctx *c, uint32_t list);
void run_up(kr_ctx *c, uint32_t routine, uint32_t step, float distance, uint32_t frames);
void walk_up_to(kr_ctx *c);
void walk_up(kr_ctx *c, uint32_t routine, uint32_t step, float distance, uint32_t frames);
void go_back(kr_ctx *c, uint32_t routine, uint32_t step, float distance, uint32_t frames);
void duck(kr_ctx *c);
void leap_over(kr_ctx *c);
void ducked_kick(kr_ctx *c);
void look_out(kr_ctx *c);
void watch(kr_ctx *c, uint32_t routine, uint32_t on);
void stand_still(void);
void walk_away(void);
void walk_closer(void);
void missile_comes(void);
void own_missile_gone(void);
void wait_for_missile(kr_ctx *c);
void wait_until_near(kr_ctx *c);
void wait_out_blow(kr_ctx *c);
void in_air_until_near(kr_ctx *c);
void in_air_until_low(kr_ctx *c);
void run_through(kr_ctx *c);
void run_there(kr_ctx *c);
void walk_there(kr_ctx *c);
void wait_for(kr_ctx *c, uint32_t list);
void wait_while(kr_ctx *c, uint32_t list);
void back_off_until(kr_ctx *c, uint32_t list);
void opponent_moves(void);
void opponent_closing_in(void);
void opponent_ducks(void);
void opponent_rises(void);
void blow_would_land(kr_ctx *c);
void from_edge(void);
void goro_instead(kr_ctx *c, uint32_t routine);

void jump_at_him(kr_ctx *c);
void get_up(kr_ctx *c);
void uppercut_him(kr_ctx *c);
void knee_him(kr_ctx *c);
void sweep_him(kr_ctx *c);
void block_it(kr_ctx *c);
void block_missile(kr_ctx *c);
void throw_or_punch(kr_ctx *c);
void throw_him(kr_ctx *c);
void throw_or_knee(kr_ctx *c);

/* thinking.c, answers.c, goro.c */
#define DRONE_BEGINS 0x8C0A8420u
void thinks(kr_ctx *c);
void run_and_knee(kr_ctx *c);
void run_and_punch(kr_ctx *c);
void run_and_throw(kr_ctx *c);
void run_and_throw_or_knee(kr_ctx *c);
void run_and_strike(kr_ctx *c);
void run_and_uppercut(kr_ctx *c);
void run_and_think(kr_ctx *c);
void run_blocking(kr_ctx *c);
void jump_and_uppercut(kr_ctx *c);
void jump_over(kr_ctx *c);
void duck_where_he_lands(kr_ctx *c);
void pause_and_run(kr_ctx *c);
void after_missile(kr_ctx *c);
void move_c(kr_ctx *c);
void finish_him(kr_ctx *c);
void may_miss_it(kr_ctx *c);
void leap_or_air_move(kr_ctx *c);
void may_finish_him(kr_ctx *c);
#define GORO_THINKS 0x8C0B3DE0u
void weapons_hop(void);

#endif
