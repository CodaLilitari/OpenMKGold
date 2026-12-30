/* Configure a ready-to-run native player. All paths are UTF-8. The launcher,
 * old update clients and new update clients use the same disc check.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_SETUP_INSTALL_H
#define MKG_SETUP_INSTALL_H

#ifdef _WIN32
#define PLAYER_NAME "OpenMKGold-game.exe"
#define STAGED_NAME "OpenMKGold-%llu.exe"
#else
#define PLAYER_NAME "OpenMKGold-game"
#define STAGED_NAME "OpenMKGold-%llu"
#endif

/* Only these fixed filenames can be selected by a saved preference. */
#ifdef _WIN32
#define MKG_SUFFIX ".exe"
#else
#define MKG_SUFFIX ""
#endif
#define ORIGINAL_PLAYER "OpenMKGold-Original-Recomp" MKG_SUFFIX
#define ENHANCED_PLAYER "OpenMKGold-Enhanced-Recomp" MKG_SUFFIX

static const char *player_name(bool recomp, bool enhanced) {
    if (!recomp) return PLAYER_NAME;
    return enhanced ? ENHANCED_PLAYER : ORIGINAL_PLAYER;
}

static const char *mode_id(void) {
    if (st.recomp) return st.enhanced ? "recomp-enhanced" : "recomp-original";
    return st.enhanced ? "native-enhanced" : "native-classic";
}

static bool marker_has(const char *text, const char *line) {
    if (!text) return false;
    while (*text) {
        size_t n = strcspn(text, "\r\n");
        if (n == strlen(line) && !memcmp(text, line, n)) return true;
        text += n;
        text += strspn(text, "\r\n");
    }
    return false;
}

static void read_mode(const char *marker, bool *recomp, bool *enhanced) {
    bool original = marker_has(marker, "mode=recomp-original");
    *recomp = original || marker_has(marker, "mode=recomp-enhanced");
    *enhanced = *recomp ? !original : !marker_has(marker, "enhanced=0");
}

static bool disc_name(const char *path) {
    if (!path || !*path || strpbrk(path, "\r\n") || strlen(path) >= sizeof st.disc_path) return false;
    const char *ext = strrchr(path, '.');
    return ext && (!SDL_strcasecmp(ext, ".chd") || !SDL_strcasecmp(ext, ".gdi"));
}

static bool select_path(const char *path) {
    if (!disc_name(path)) return false;
    char absolute[sizeof st.disc_path];
    if (path[0] != '/' && path[0] != '\\' && path[1] != ':') {
        char *cwd = SDL_GetCurrentDirectory();
        if (!cwd) return false;
        int n = SDL_snprintf(absolute, sizeof absolute, "%s%s", cwd, path);
        SDL_free(cwd);
        if (n < 0 || (size_t)n >= sizeof absolute) return false;
        path = absolute;
    }
    SDL_strlcpy(st.disc_path, path, sizeof st.disc_path);
    return true;
}

#define HD_OLD_DIR "hd-v1"
#define HD_OLD_ART HD_OLD_DIR "/textures"
#define HD_OLD_SOUND HD_OLD_DIR "/sounds"

static bool option_path(const char *arg, const char *path) {
    size_t n = strcspn(arg, " \t\r\n");
    if (n != strlen(path) || memcmp(arg, path, n)) return false;
    arg += n;
    arg += strspn(arg, " \t");
    return !*arg || *arg == '\r' || *arg == '\n';
}

/* Options can be edited by hand. Reopening setup changes only the
 * settings that it shows. Leave other lines, including custom paths, alone. */
static int display_option(const char *line, bool read) {
    line += strspn(line, " \t");
    size_t len = strcspn(line, " \t\r\n");
    const char *arg = line + len;
    arg += strspn(arg, " \t");
    if (len == 7 && !strncmp(line, "--scale", len)) {
        int n = SDL_atoi(arg);
        if (read && n >= 1 && n <= 8) st.scale = n;
    } else if (len == 6 && !strncmp(line, "--msaa", len)) {
        int n = SDL_atoi(arg);
        if (read && (n == 0 || n == 2 || n == 4 || n == 8)) st.msaa = n;
    } else if (len == 6 && !strncmp(line, "--wide", len)) {
        if (read) st.wide = 1;
    } else if (len == 9 && !strncmp(line, "--refined", len)) {
        if (read) st.refined = 1;
    } else if (len == 18 && !strncmp(line, "--original-picture", len)) {
        if (read) st.refined = 0;
    } else if (len == 10 && !strncmp(line, "--textures", len) &&
               (option_path(arg, MKG_HD_ART) || option_path(arg, HD_OLD_ART))) {
        if (read) st.hd_art = true;
    } else if (len == 12 && !strncmp(line, "--sound-pack", len) &&
               (option_path(arg, MKG_HD_SOUND) || option_path(arg, HD_OLD_SOUND))) {
        if (read) st.hd_sound = SOUND_DISC;
    } else if (len == 10 && !strncmp(line, "--hd-sound", len)) {
        if (read) st.hd_sound = SOUND_AUTO;
    } else if (len == 14 && !strncmp(line, "--filter-sound", len)) {
        if (read) st.hd_sound = SOUND_FILTER;
    } else if (len == 16 && !strncmp(line, "--original-sound", len)) {
        if (read) st.hd_sound = SOUND_OFF;
    } else if (len == 9 && !strncmp(line, "--classic", len)) {
        if (read) st.enhanced = 0;
    } else if (len == 10 && !strncmp(line, "--enhanced", len)) {
        if (read) st.enhanced = 1;
    } else return 0;
    return 1;
}

static char *game_text(const char *name) {
    char path[1280];
    SDL_snprintf(path, sizeof path, "%s/%s", game_dir, name);
    return SDL_LoadFile(path, NULL);
}

/* Keep the independent local sound option available alongside the disc pack.
 * The player validates each recording as it is actually needed. */
static SDL_EnumerationResult SDLCALL find_sound_file(void *user, const char *dir, const char *name) {
    if (strlen(name) != 68 || strspn(name, "0123456789abcdef") != 64 || strcmp(name + 64, ".wav"))
        return SDL_ENUM_CONTINUE;
    char path[1280];
    int n = SDL_snprintf(path, sizeof path, "%s%s", dir, name);
    SDL_PathInfo info;
    if (n < 0 || (size_t)n >= sizeof path || !SDL_GetPathInfo(path, &info) ||
        info.type != SDL_PATHTYPE_FILE || info.size < 46 || info.size > 2 * 1024 * 1024 ||
        (info.size & 1u)) return SDL_ENUM_CONTINUE;
    *(bool *)user = true;
    return SDL_ENUM_SUCCESS;
}

static bool has_sound_pack(void) {
    char path[1280];
    bool found = false;
    SDL_snprintf(path, sizeof path, "%s/sounds-hd", game_dir);
    SDL_EnumerateDirectory(path, find_sound_file, &found);
    return found;
}

/* A fast completeness check when opening Setup. The player also validates
 * individual files as it loads them and falls back to the disc on errors. */
typedef struct {
    const char *suffix;
    unsigned count;
} pack_count;

static SDL_EnumerationResult SDLCALL count_outputs(void *user, const char *dir, const char *name) {
    pack_count *files = user;
    const char *dot = strrchr(name, '.');
    if (!dot || strcmp(dot, files->suffix)) return SDL_ENUM_CONTINUE;
    char path[1280];
    SDL_PathInfo info;
    int n = SDL_snprintf(path, sizeof path, "%s%s", dir, name);
    if (n > 0 && (size_t)n < sizeof path && SDL_GetPathInfo(path, &info) &&
        info.type == SDL_PATHTYPE_FILE && info.size >= 46) ++files->count;
    return SDL_ENUM_CONTINUE;
}

static bool valid_disc_packs(bool legacy_dir) {
    char *stamp = game_text(legacy_dir ? HD_OLD_DIR "/complete.txt" : MKG_HD_DIR "/complete.txt");
    bool ready = stamp && !strcmp(stamp, MKG_HD_STAMP);
    SDL_free(stamp);
    if (!ready) return false;
    char path[1280];
    pack_count art = {".png", 0}, sounds = {".wav", 0};
    SDL_snprintf(path, sizeof path, "%s/%s", game_dir, legacy_dir ? HD_OLD_ART : MKG_HD_ART);
    if (!SDL_EnumerateDirectory(path, count_outputs, &art) || art.count != HD_IMAGE_COUNT) return false;
    SDL_snprintf(path, sizeof path, "%s/%s", game_dir, legacy_dir ? HD_OLD_SOUND : MKG_HD_SOUND);
    return SDL_EnumerateDirectory(path, count_outputs, &sounds) && sounds.count == HD_SOUND_COUNT;
}

/* A legacy installer path can hold a current pack. Require the new
 * completion stamp and both file counts in either location. */
static bool have_disc_packs(void) {
    if (valid_disc_packs(st.hd_legacy_dir)) return true;
    if (!valid_disc_packs(!st.hd_legacy_dir)) return false;
    st.hd_legacy_dir = !st.hd_legacy_dir;
    return true;
}

static void enable_disc_packs(void) {
    st.hd_art = true;
    st.refined = 1;
    st.hd_sound = SOUND_DISC;
}

static bool restore_setup(void) {
    char *disc = game_text("disc.txt");
    if (disc) {
        disc[strcspn(disc, "\r\n")] = 0;
        select_path(disc);
        SDL_free(disc);
    }
    char *marker = game_text("setup_complete.txt");
    bool ready = marker_has(marker, "version=" MKG_VERSION);
    bool recomp, enhanced;
    read_mode(marker, &recomp, &enhanced);
    SDL_free(marker);
    st.recomp = recomp;
    st.enhanced = enhanced;
    char *text = game_text("options.txt");
    if (text) {
        st.wide = 0;
        st.msaa = 0;
        st.refined = st.hd_sound = 0;
        st.hd_art = false;
        const char *p = text;
        while (*p) {
            display_option(p, true);
            p += strcspn(p, "\r\n");
            p += strspn(p, "\r\n");
        }
        SDL_free(text);
    }
#ifdef _WIN32
    /* A moved or partially restored game folder can be missing its private
     * runtime. Reopen setup while the launcher still has its own SDL DLL. */
    char dll[1280];
    SDL_snprintf(dll, sizeof dll, "%s/SDL3.dll", game_dir);
    if (!file_exists(dll)) return false;
#endif
    /* The two recomp executables have different compiled rules. */
    if (recomp) st.enhanced = enhanced;
    SDL_snprintf(game_exe, sizeof game_exe, "%s/%s", game_dir, player_name(recomp, enhanced));
    return ready && *st.disc_path && file_exists(st.disc_path) && file_exists(game_exe);
}

static bool options_text(char **out) {
    char path[1280];
    SDL_snprintf(path, sizeof path, "%s/options.txt", game_dir);
    char *prev = SDL_LoadFile(path, NULL);
    if (!prev && file_exists(path)) return false;
    const char *p = prev ? prev :
        "# OpenMKGold player settings. Command-line arguments take precedence.\n"
        "--bindings controls.txt\n--memory saves\n--states states\n";
    size_t size = strlen(p) + 256;
    char *result = SDL_malloc(size);
    if (!result) { SDL_free(prev); return false; }
    size_t used = 0;
    while (*p) {
        size_t len = strcspn(p, "\n");
        if (!display_option(p, false)) {
            memcpy(result + used, p, len);
            used += len;
            result[used++] = '\n';
        }
        p += len;
        if (*p) ++p;
    }
    SDL_snprintf(result + used, size - used, "--scale %d\n--msaa %d\n%s%s%s%s%s",
                 st.scale, st.msaa, st.wide ? "--wide\n" : "", st.enhanced ? "" : "--classic\n",
                 st.refined ? "--refined\n" : "",
                 st.hd_art ? (st.hd_legacy_dir ? "--textures " HD_OLD_ART "\n" :
                                                  "--textures " MKG_HD_ART "\n") : "",
                 st.hd_sound == SOUND_DISC ? (st.hd_legacy_dir ? "--sound-pack " HD_OLD_SOUND "\n" :
                                                                "--sound-pack " MKG_HD_SOUND "\n") :
                 st.hd_sound == SOUND_FILTER ? "--filter-sound\n" : st.hd_sound ? "--hd-sound\n" : "");
    SDL_free(prev);
    *out = result;
    return true;
}

/* Keep a usable setup if verification fails or a new file cannot be saved.
 * Prepare side files first. The setup marker is the last change committed. */
typedef struct {
    char path[1280];
    char temp[1320];
    char prior[1320];
    bool had_file;
    bool replaced;
} setup_file;

static setup_file *plan_file(setup_file files[], int *count, const char *name) {
    setup_file *f = &files[(*count)++];
    SDL_snprintf(f->path, sizeof f->path, "%s/%s", game_dir, name);
    unsigned long long id = (unsigned long long)SDL_GetTicksNS();
    SDL_snprintf(f->temp, sizeof f->temp, "%s.%llu.new", f->path, id);
    SDL_snprintf(f->prior, sizeof f->prior, "%s.%llu.previous", f->path, id);
    f->had_file = file_exists(f->path);
    return f;
}

static bool commit_files(setup_file files[], int count, SDL_IOStream *log) {
    for (int i = 0; i < count; ++i) {
        setup_file *f = &files[i];
        if (f->had_file && !SDL_CopyFile(f->path, f->prior)) return false;
#ifndef _WIN32
        if (i == 0 && f->had_file && chmod(f->prior, 0755) != 0) return false;
#endif
    }
    for (int i = 0; i < count; ++i) {
        setup_file *f = &files[i];
        if (!SDL_RenamePath(f->temp, f->path)) {
            SDL_IOprintf(log, "Cannot install %s. %s\n", f->path, SDL_GetError());
            for (int j = i - 1; j >= 0; --j) {
                setup_file *back = &files[j];
                if (back->had_file) {
                    if (!SDL_RenamePath(back->prior, back->path)) {
                        SDL_IOprintf(log, "Restore the previous file from %s\n", back->prior);
                        back->prior[0] = 0;
                    }
                } else SDL_RemovePath(back->path);
            }
            return false;
        }
        f->replaced = true;
    }
    return true;
}

/* Both native modes share the prebuilt C player. Recomp modes are built
 * independently on demand from the selected image in this release only. */
static const char *prepare_recomp(const char *disc, SDL_IOStream *log) {
    char player[1280], tool[1200];
    SDL_snprintf(player, sizeof player, "%s/%s", game_dir, player_name(true, st.enhanced));
    if (file_exists(player)) return NULL;
    set_status(50, "FIRST RECOMP BUILD. THIS CAN TAKE SEVERAL MINUTES.");
    setup_python py;
    if (!discover_python(&py, NULL, log))
        return "RECOMP NEEDS PYTHON 3.10 OR NEWER. YOU CAN PLAY NATIVE NOW.";
    SDL_snprintf(tool, sizeof tool, "%stools/recomp_gold.py", base_dir);
    const char *args[] = {py.exe, "-I", "-B", "-u", tool, disc,
                          "--setup-recomp", st.enhanced ? "enhanced" : "original", NULL};
    SDL_SetAtomicInt(&st.compiling, 1);
    int rc = setup_run(args, log, setup_output, NULL, 0, 1950000);
    SDL_SetAtomicInt(&st.compiling, 0);
    if (rc == 2) {
#ifdef _WIN32
        return "FOR RECOMP USE WINDOWS FULL OR X64 MINGW GCC. NATIVE NEEDS NEITHER.";
#else
        return "RECOMP NEEDS A C COMPILER. YOU CAN PLAY NATIVE NOW.";
#endif
    }
    if (rc || !file_exists(player)) return "RECOMP BUILD FAILED. OPEN THE LOG OR CHOOSE A NATIVE PORT.";
    return NULL;
}

static const char *prepare_player(SDL_IOStream *log, bool check_only) {
    const char *failure = "CANNOT WRITE GAME FILES. CHECK FREE SPACE AND PERMISSIONS.";
    char source[1280], disc[sizeof st.disc_path];
    SDL_LockMutex(st.mu);
    SDL_strlcpy(disc, st.disc_path, sizeof disc);
    SDL_UnlockMutex(st.mu);
    if (!disc_name(disc) || !file_exists(disc)) return "SELECT AN AVAILABLE .CHD OR .GDI DISC IMAGE.";
    SDL_snprintf(source, sizeof source, "%ssdl3/" PLAYER_NAME, base_dir);
    if (!file_exists(source)) return "NATIVE PLAYER MISSING. EXTRACT THE FULL ARCHIVE AGAIN.";
    set_status(12, "PREPARING THE NATIVE PLAYER...");
    setup_file files[9] = {0};
    int count = 0;
    char *options = NULL;
#ifdef _WIN32
    char dll[1280], library[1280];
    bool new_dll = false;
#endif
    setup_file *player = plan_file(files, &count, PLAYER_NAME);
    SDL_snprintf(player->temp, sizeof player->temp, "%s/" STAGED_NAME, game_dir,
                 (unsigned long long)SDL_GetTicksNS());
    if (!SDL_CopyFile(source, player->temp)) goto cleanup;
#ifdef _WIN32
    /* The staging player needs its DLL before the very first launch. */
    SDL_snprintf(dll, sizeof dll, "%s/SDL3.dll", game_dir);
    SDL_snprintf(library, sizeof library, "%sSDL3.dll", base_dir);
    new_dll = !file_exists(dll);
    if (new_dll) {
        if (!SDL_CopyFile(library, dll)) goto cleanup;
    } else if (!check_only) {
        setup_file *runtime = plan_file(files, &count, "SDL3.dll");
        if (!SDL_CopyFile(library, runtime->temp)) goto cleanup;
    }
#else
    if (chmod(player->temp, 0755) != 0) goto cleanup;
#endif
    /* The native builder performs the full disc check itself. Only build
     * on an explicit request or when restoring an enabled managed pack. */
    bool wants_hd = check_only ? st.hd_page && !st.movie_page : st.hd_art || st.hd_sound == SOUND_DISC;
    if (wants_hd && !have_disc_packs()) {
        char output[1280];
        SDL_snprintf(output, sizeof output, "%s/%s", game_dir, st.hd_legacy_dir ? HD_OLD_DIR : MKG_HD_DIR);
        const char *build[] = {player->temp, "--build-hd", disc, output, NULL};
        set_status(4, "CHECKING YOUR DISC FOR HD PACKS...");
        int rc = setup_run(build, log, pack_progress, NULL, 0, 600000);
        if (rc || !have_disc_packs()) {
            failure = rc == 3 ? "HD PACKS NEED AN UNMODIFIED US V1.006 DISC."
                    : rc == 4 ? (st.hd_legacy_dir ? "INCOMPLETE PACK. MOVE GAME/" HD_OLD_DIR " ASIDE AND RETRY."
                                                      : "INCOMPLETE PACK. MOVE GAME/" MKG_HD_DIR " ASIDE AND RETRY.")
                              : "CANNOT BUILD HD PACKS. CHECK FREE SPACE AND THE SETUP LOG.";
            goto cleanup;
        }
    } else {
        set_status(35, "CHECKING MORTAL KOMBAT GOLD US V1.006...");
        const char *args[] = {player->temp, "--verify-disc", disc, NULL};
        int rc = setup_run(args, log, setup_output, NULL, 0, 120000);
        if (rc != 0) {
            failure = rc == 3 ? "WRONG OR UNREADABLE DISC. USE MORTAL KOMBAT GOLD US V1.006."
                              : "CANNOT START DISC CHECK. OPEN SETUP LOG FOR DETAILS.";
            goto cleanup;
        }
    }
    if (check_only) {
        failure = st.movie_page ? prepare_movies(log, player->temp, disc) : NULL;
        goto cleanup;
    }
    if (st.recomp) {
        const char *why = prepare_recomp(disc, log);
        if (why) { failure = why; goto cleanup; }
        SDL_snprintf(source, sizeof source, "%s/%s", game_dir,
                     st.enhanced ? "states-recomp-enhanced" : "states-recomp-original");
        if (!SDL_CreateDirectory(source)) goto cleanup;
    }
    set_status(80, "SAVING YOUR SETTINGS...");
    for (int i = 0; i < 2; ++i) {
        SDL_snprintf(source, sizeof source, "%s/%s", game_dir, i ? "states" : "saves");
        if (!SDL_CreateDirectory(source)) goto cleanup;
    }
    const char *profiles[] = {"controls.txt", "controls-2p.txt", "controls-2pads.txt"};
    for (unsigned i = 0; i < SDL_arraysize(profiles); ++i) {
        SDL_snprintf(source, sizeof source, "%s/%s", game_dir, profiles[i]);
        if (file_exists(source)) continue;
        SDL_snprintf(source, sizeof source, "%splay/%s", base_dir, profiles[i]);
        setup_file *profile = plan_file(files, &count, profiles[i]);
        if (!SDL_CopyFile(source, profile->temp)) goto cleanup;
    }
    if (!options_text(&options)) goto cleanup;
    char location[sizeof disc + 2], marker[sizeof disc + 256];
    SDL_snprintf(location, sizeof location, "%s\n", disc);
    SDL_snprintf(marker, sizeof marker,
                 "version=%s\ndisc=%s\nscale=%d\nmsaa=%d\nwide=%d\nenhanced=%d\nnative=1\nmode=%s\n",
                 MKG_VERSION, disc, st.scale, st.msaa, st.wide, st.enhanced, mode_id());
    const char *names[] = {"options.txt", "disc.txt", MKG_CINEMA_MODE, "setup_complete.txt"};
    const char *contents[] = {options, location, movie_setting[st.movie_mode], marker};
    for (unsigned i = 0; i < SDL_arraysize(names); ++i) {
        setup_file *setting = plan_file(files, &count, names[i]);
        if (!SDL_SaveFile(setting->temp, contents[i], strlen(contents[i]))) goto cleanup;
    }
    if (!commit_files(files, count, log)) goto cleanup;
    SDL_snprintf(game_exe, sizeof game_exe, "%s/%s", game_dir, player_name(st.recomp, st.enhanced));
    failure = NULL;
cleanup:
    if (failure) SDL_IOprintf(log, "%s\n%s\n", failure, SDL_GetError());
    for (int i = 0; i < count; ++i) {
        setup_file *f = &files[i];
        if (!f->replaced) SDL_RemovePath(f->temp);
        if (*f->prior && f->had_file) SDL_RemovePath(f->prior);
    }
#ifdef _WIN32
    if (new_dll && (failure || check_only)) SDL_RemovePath(dll);
#endif
    SDL_free(options);
    return failure;
}
#endif
