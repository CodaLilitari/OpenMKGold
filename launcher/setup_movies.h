/* Optional video recipes share the setup worker and verify their own inputs.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_SETUP_MOVIES_H
#define MKG_SETUP_MOVIES_H

static const char *const movie_profile[] = {"off", "portable", "hybrid"};
static const char *const movie_setting[] = {"off\n", "portable\n", "hybrid\n"};

static void read_movies(void) {
    char path[1280];
    SDL_snprintf(path, sizeof path, "%s/" MKG_CINEMA_MODE, game_dir);
    st.movie_mode = MOVIE_DISC;
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    if (file) {
        char value[16];
        size_t n = SDL_ReadIO(file, value, sizeof value);
        SDL_CloseIO(file);
        for (int i = MOVIE_PORTABLE; i <= MOVIE_HYBRID; ++i) {
            if (n == strlen(movie_setting[i]) && !memcmp(value, movie_setting[i], n))
                st.movie_mode = i;
        }
    }
    st.movie_recipe = st.movie_mode ? st.movie_mode : MOVIE_PORTABLE;
}

static void count_movies(void) {
    static const struct {
        const char *name;
        unsigned bytes, frames;
        const char *sha;
    } films[] = {
#include "../native/mkg_cinema_index.h"
    };
    char path[1280];
    for (int p = MOVIE_PORTABLE; p <= MOVIE_HYBRID; ++p) {
        st.movies[p] = 0;
        for (size_t i = 0; i < SDL_arraysize(films); ++i) {
            SDL_snprintf(path, sizeof path, "%s/" MKG_CINEMA_DIR "/%s/%s.mkgv",
                         game_dir, movie_profile[p], films[i].name);
            if (file_exists(path)) ++st.movies[p];
        }
    }
}

static void cancel_path(char *path, size_t length) {
    SDL_snprintf(path, length, "%s/.movies-stop-%llu", game_dir, (unsigned long long)st.movie_id);
}

/* Use a unique stop flag. The worker owns any live encoder and removes
 * its scratch directory before the launcher accepts another operation. */
static void request_stop(void) {
    if (SDL_GetAtomicInt(&st.playing_intro)) return;
    char path[1280];
    cancel_path(path, sizeof path);
    if (SDL_CreateDirectory(game_dir) && SDL_SaveFile(path, "1", 1)) {
        SDL_SetAtomicInt(&st.stopping, 1);
        set_status(-1, "STOPPING. KEEPING COMPLETE MOVIES...");
    } else set_status(-1, "CANNOT SAVE THE STOP REQUEST. CHECK FOLDER PERMISSIONS.");
}

static const char *prepare_movies(SDL_IOStream *log, const char *player, const char *disc) {
    setup_python py;
    char script[1280], ticket[32];
    if (!discover_python(&py, NULL, log))
        return "CINEMATIC BUILDS NEED PYTHON 3.10 OR LATER. SEE THE MOVIE GUIDE.";
    const char *profile = movie_profile[st.movie_recipe];
    SDL_snprintf(script, sizeof script, "%stools/movie_pack.py", base_dir);
    SDL_snprintf(ticket, sizeof ticket, "%llu", (unsigned long long)st.movie_id);
    const char *fetch[] = {py.exe, "-I", "-B", "-u", script, "--game", game_dir,
                           "--get-ffmpeg", "--cancel-id", ticket, NULL};
    const char *build[] = {py.exe, "-I", "-B", "-u", script, "--game", game_dir,
                           "--disc", disc, "--player", player, "--profile", profile,
                           st.movie_job == MOVIE_PREVIEW ? "--intro" : "--all",
                           "--cancel-id", ticket, NULL};
    bool getting = st.movie_job == MOVIE_FETCH;
    set_status(3, getting ? "CONTACTING PYPI FOR FFMPEG..." : "CHECKING THE CINEMATIC RECIPE...");
    if (SDL_GetAtomicInt(&st.stopping)) return NULL;
    int rc = setup_run(getting ? fetch : build, log, pack_progress, NULL, 0, getting ? 300000 : 0);
    if (rc == 7 || SDL_GetAtomicInt(&st.stopping)) return NULL;
    if (getting) return rc ? "CANNOT GET FFMPEG. CHECK SETUP LOG OR USE YOUR OWN COPY." : NULL;
    if (rc == 3) return "CINEMATICS NEED THE ORIGINAL US V1.006 MOVIES. CHECK YOUR DISC.";
    if (rc == 5) return "CHOOSE GET FFMPEG OR USE A LOCAL COPY. SEE THE MOVIE GUIDE.";
    if (rc == 6) return "RTX TOOLS UNAVAILABLE. SEE THE MOVIE GUIDE OR SELECT PORTABLE.";
    if (rc == 8) return "LOW DISK SPACE. FREE SPACE AND RESUME TO KEEP COMPLETE MOVIES.";
    if (rc) return "MOVIE BUILD STOPPED. SEE SETUP LOG. COMPLETE MOVIES ARE KEPT.";
    if (st.movie_job == MOVIE_PREVIEW) {
        const char *view[] = {player, "--no-config", "--disc", disc, "--preview-intro", profile, NULL};
        set_status(100, "PLAYING INTRO. PRESS START OR ESC IN THE PREVIEW TO RETURN.");
        SDL_SetAtomicInt(&st.playing_intro, 1);
        if (!SDL_GetAtomicInt(&st.stopping))
            rc = setup_run(view, log, NULL, NULL, 0, 180000);
        SDL_SetAtomicInt(&st.playing_intro, 0);
        if (rc) return "CANNOT PLAY INTRO. CHECK THE DISPLAY AND SETUP LOG.";
    }
    return NULL;
}

#endif
