/* Development driver for tools/check_native_fighters.py. Reuse the real
 * headless player, inputs, scheduler and callbacks. This file never enters a
 * release build. Finisher edits mirror tools/port/finish.py.
 * The separate Arcade case shortens each round using the fight clock.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "session.h"
#include <stdio.h>
#include <stdlib.h>

static unsigned at, left_id, right_id, which, started;
static int prepared, finishing, continued;

static int arcade, ending, scores, menu;
static unsigned short_rounds, pictures;
#define FIGHT_CLOCK GLOBAL(int32_t, 0x8C328920u) /* port/rounds.c, clock_runs */

/* Let the scheduler choose every opponent and decide each winner. Give P1
 * more health when the clock starts and let the game handle time running out. */
static int tower_frame(kr_ctx *game, const uint32_t input[4], const int connected[4]) {
    if (!mkg_session_frame(game, input, connected)) return 0;
    if (game_phase == 4 && fighter_1_process && fighter_2_process && !round_winner && FIGHT_CLOCK == 98) {
        if (character_1 != CYRAX || round_number != 1 + (int)(short_rounds % 2) ||
            (short_rounds / 2 == 5 && character_2 != GORO) ||
            (short_rounds / 2 == 6 && character_2 != SHINNOK)) {
            fprintf(stderr, "Unexpected arcade match %u vs %u, round %d\n", character_1, character_2, round_number);
            return 0;
        }
        ++short_rounds;
        FIGHT_CLOCK = 1;
        health_1 = 1.0f;
        health_2 = 0.25f;
    }
    if (game_phase == 10 && round_winner == 1) ending = 1;
    if (ending && game_phase == 12) scores = 1;
    if (scores && game_phase == 2) menu = 1;
    return 1;
}

static int test_frame(kr_ctx *game, const uint32_t input[4], const int connected[4]) {
    if (arcade) return tower_frame(game, input, connected);
    if (mkg_frame_number() == at) {
        if (!fighter_1_process || !fighter_2_process ||
            character_1 != left_id || character_2 != right_id) {
            fprintf(stderr, "Expected %u vs %u, got %u vs %u at tick %u\n",
                    left_id, right_id, character_1, character_2, at);
            return 0;
        }
        health_2 = 0.01f;
        round_number = 2;
        REGISTER(0x8C31626Cu) = 1;  /* first player's wins */
        prepared = 1;
    }
    if (prepared && !started && fighter_1_process && fighter_2_process &&
        round_winner == 1 && VIEW(struct process, fighter_1_process)->routine == 0x8C0E5B40u &&
        VIEW(struct process, fighter_2_process)->routine == 0x8C0FA680u) {
        /* A real strike has left the opponent dizzy. Enter one of the two
         * finishers, without claiming to have tested its input combination. */
        struct process *p = EDIT(struct process, fighter_1_process);
        p->stack = fighter_1_process + 0x88 / 4;
        p->routine = which == 1 ? 0x8C0F7720u : 0x8C0F7740u;
        p->running = (int32_t)p->routine;
        p->step = 0;
        p->wait = p->countdown = 1;
        started = mkg_frame_number();
        fprintf(stderr, "Started %u vs %u, finisher %u, tick %u\n", left_id, right_id, which, started);
    }
    static const uint32_t no_buttons[4];
    if (started && game_phase == 11) finishing = 1;
    if (finishing && game_phase == 7) continued = 1;
    return mkg_session_frame(game, started ? no_buttons : input, connected);
}

#define mkg_session_frame test_frame
#define mkg_movie_present test_movie_present
#define main test_player
#include "../engine/headless.c"
#undef main
#undef mkg_session_frame
#undef mkg_movie_present

int mkg_movie_present(const uint32_t *argb, unsigned width, unsigned height,
                      const int16_t *stereo, unsigned samples) {
    if (arcade && game_phase == 10 && argb && width && height) ++pictures;
    return test_movie_present(argb, width, height, stereo, samples);
}

int main(int argc, char **argv) {
    if (getenv("MKG_HOST") || getenv("MKG_JOIN")) return 2;
    if (getenv("MKG_TEST_ARCADE")) {
        arcade = 1;
        if (test_player(argc, argv)) return 1;
        fprintf(stderr, "Arcade rounds %u, ending %d, movie pictures %u, scores %d, menu %d\n",
                short_rounds, ending, pictures, scores, menu);
        return !(short_rounds == 14 && ending && pictures && scores && menu && audible_samples && rendered);
    }
    const char *fixture = getenv("MKG_TEST_FINISH");
    if (!fixture || sscanf(fixture, "%u %u %u %u", &at, &left_id, &right_id, &which) != 4 ||
        (which != 1 && which != 2)) return 2;
    if (test_player(argc, argv)) return 1;
    fprintf(stderr, "End at %u, mode %u, winner %u, state %u\n", mkg_frame_number(),
            REGISTER(0x8C31631Cu), round_winner, REGISTER(0x8C2F3068u));
    if (!started || !finishing || !continued || mkg_frame_number() < started + 1600 ||
        !audible_samples || !rendered) {
        fprintf(stderr, "Fight %d, finisher %d, continue screen %d\n", prepared, finishing, continued);
        return 1;
    }
    return 0;
}
