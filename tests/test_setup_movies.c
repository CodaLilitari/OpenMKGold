/* Optional local check with a fresh, unpacked package, a display, FFmpeg
 * and an original disc. Build with the same SDL flags as test_setup_tools.c.
 * Put this test executable and an empty .fixture in the package root,
 * then run it there with the path to your CHD or GDI as its only argument.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <assert.h>
#include <string.h>

/* Keep the real child and command line. Limit just the length of playback
 * and keep its window hidden, so a test never takes over the display. */
static SDL_Process *test_process(SDL_PropertiesID props) {
    const char *const *args = SDL_GetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, NULL);
    if (args && args[0] && args[1] && !strcmp(args[1], "--no-config") &&
        args[2] && args[3] && args[4] && !strcmp(args[4], "--preview-intro")) {
        assert(args[5] && !strcmp(args[5], "portable") && !args[6]);
        const char *view[] = {args[0], args[1], args[2], args[3], args[4], args[5],
                              "--hidden", "--mute", "--unthrottled", "--frames", "90",
                              "--shot", "75=intro.ppm", NULL};
        assert(SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)view));
        return SDL_CreateProcessWithProperties(props);
    }
    return SDL_CreateProcessWithProperties(props);
}
#define SDL_CreateProcessWithProperties test_process
#define main launcher_main
#include "../launcher/mkg_setup.c"
#undef main

static void wait_for_worker(void) {
    while (SDL_GetAtomicInt(&st.busy)) SDL_Delay(20);
    if (SDL_GetAtomicInt(&st.done_err)) fprintf(stderr, "%s\n", st.status);
    assert(!SDL_GetAtomicInt(&st.done_err) && SDL_CompareAndSwapAtomicInt(&st.movie_done, 1, 0));
    finish_movies();
}

int main(int argc, char **argv) {
    assert(argc == 2);
    SDL_SetMainReady();
    assert(SDL_Init(0) && file_exists(".fixture") && init_paths());
    assert(!file_exists(marker_file) && st.movie_mode == MOVIE_DISC && !have_disc_packs());
    assert(!file_exists("intro.ppm"));
    st.mu = SDL_CreateMutex();
    assert(st.mu);
    st.focus = PACKS;
    activate(NULL, 1);
    st.focus = hit_test(645, 450);
    assert(st.focus == CINEMATICS);
    activate(NULL, 1);
    assert(st.movie_page && st.focus == PREVIEW && !st.movies[MOVIE_PORTABLE]);
    const char *picked[] = {argv[1], NULL};
    on_file_picked(NULL, picked, 0);
    assert(SDL_GetAtomicInt(&st.selected));
    st.focus = hit_test(230, 450);
    assert(st.focus == PREVIEW);
    activate(NULL, 1);
    wait_for_worker();
    assert(file_exists("intro.ppm") && st.movies[MOVIE_PORTABLE] == 1);
    assert(st.movie_mode == MOVIE_DISC && !file_exists(marker_file));
    assert(st.focus == BUILD_MOVIES);
    /* Stop a real batch and preserve the one confirmed movie. */
    activate(NULL, 1);
    bool stopped = false;
    while (SDL_GetAtomicInt(&st.busy)) {
        SDL_LockMutex(st.mu);
        bool started = strstr(st.status, "BUILDING") != NULL;
        SDL_UnlockMutex(st.mu);
        if (started && !stopped) {
            request_stop();
            stopped = true;
        }
        SDL_Delay(20);
    }
    assert(stopped && SDL_GetAtomicInt(&st.stopping));
    wait_for_worker();
    char flag[1280];
    cancel_path(flag, sizeof flag);
    assert(!file_exists(flag) && !file_exists(marker_file));
    assert(!SDL_GetAtomicInt(&st.stopping) && st.movies[MOVIE_PORTABLE] >= 1);
    assert(st.movie_mode == MOVIE_DISC);
    st.focus = PLAYBACK;
    activate(NULL, 1);
    assert(st.movie_mode == MOVIE_PORTABLE);
    assert(leave_page() && leave_page() && !st.hd_page);
    assert(!setup_worker(NULL));
    st.movie_mode = MOVIE_DISC;
    read_movies();
    assert(st.movie_mode == MOVIE_PORTABLE && !have_disc_packs());
    SDL_DestroyMutex(st.mu);
    SDL_Quit();
    return 0;
}
