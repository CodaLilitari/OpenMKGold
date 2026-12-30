/* Launcher regression checks. No GUI, disc, installed Python or network needed.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <assert.h>
#include <string.h>

/* Only fixture processes use these callbacks. The production launcher still
 * asks the person running it and has no scripted acceptance path. */
static int questions, notices;
static const char *local_version;
static bool choose(const SDL_MessageBoxData *box, int *answer) {
    if (strstr(box->title, "Get FFmpeg")) {
        assert(!local_version && strstr(box->message, "PyPI") && strstr(box->message, "No disc"));
        assert(box->numbuttons == 2 && box->buttons[0].buttonID == 0);
        assert(box->buttons[0].flags & SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT);
        assert(box->buttons[0].flags & SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT);
        *answer = 0;
        return true;
    }
    assert(local_version && strstr(box->message, local_version));
    assert(box->numbuttons == 2 && box->buttons[0].buttonID == 0);
    assert(box->buttons[0].flags & SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT);
    assert(box->buttons[0].flags & SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT);
    assert(!strcmp(box->buttons[0].text, "Later"));
    assert(!strcmp(box->buttons[1].text, "Install and play"));
    *answer = questions++ ? 1 : 0;
    return true;
}
static bool notice(SDL_MessageBoxFlags flags, const char *title, const char *message, SDL_Window *parent) {
    (void)title;
    (void)parent;
    assert(flags == SDL_MESSAGEBOX_INFORMATION && questions == 2);
    assert(local_version && strstr(message, local_version) && strstr(message, "Starting OpenMKGold"));
    ++notices;
    return true;
}
#define SDL_ShowMessageBox choose
#define SDL_ShowSimpleMessageBox notice
#define main launcher_main
#include "../launcher/mkg_setup.c"
#undef main

static int lines;
static void count_line(const char *s) {
    assert(*s);
    ++lines;
}

int main(int argc, char **argv) {
    if (argc == 3 && !strcmp(argv[1], "--test-local-update")) {
        /* tools/check_native_update.py supplies a local byte stream. Test the
         * real interpreter discovery and the launcher's process handoff. */
        SDL_SetMainReady();
        assert(SDL_Init(SDL_INIT_VIDEO) && file_exists(".fixture") && init_paths());
        local_version = argv[2];
        char reply[1024] = {0};
        assert(release_tag(argv[2]) && !st.auto_update);
        assert(update_helper(NULL, false, reply, sizeof reply) == UPDATE_OK && !reply[0]);
        char original[sizeof game_dir];
        SDL_strlcpy(original, game_dir, sizeof original);
        assert(!check_updates(true) && questions == 1 && !notices && !st.auto_update);
        assert(!strcmp(game_dir, original));
        st.mu = SDL_CreateMutex();
        assert(st.mu);
        toggle_updates(NULL);
        assert(st.auto_update);
        assert(check_updates(false) && questions == 2 && notices == 1);
        assert(update_helper(NULL, false, reply, sizeof reply) == UPDATE_SKIPPED);
        assert(file_exists(game_exe) && SDL_strstr(game_dir, argv[2]));
        const char *expected = SDL_getenv("MKG_EXPECT_MODE");
        if (expected && strcmp(expected, "native")) {
            assert(!strcmp(mode_id(), expected));
            assert(!strcmp(tool_basename(game_exe), player_name(true, st.enhanced)));
        } else assert(!st.recomp && !strcmp(tool_basename(game_exe), PLAYER_NAME));
        SDL_DestroyMutex(st.mu);
        SDL_Quit();
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "--test-hd-install")) {
        /* Optional integration check in a fresh, explicitly marked fixture.
         * Use the same button, worker, staged native player and completion
         * logic as Setup. Never launch the game or install a release. */
        SDL_SetMainReady();
        assert(SDL_Init(0) && init_paths() && file_exists(".fixture"));
        assert(!file_exists(marker_file) && !have_disc_packs());
        st.mu = SDL_CreateMutex();
        assert(st.mu);
        st.focus = PACKS;
        activate(NULL, 1);
        const char *picked[] = {argv[2], NULL};
        on_file_picked(NULL, picked, 0);
        assert(SDL_GetAtomicInt(&st.selected));
        st.focus = hit_test(240, 450);
        assert(st.focus == BUILD_PACKS && st.hd_page);
        activate(NULL, 1);
        while (SDL_GetAtomicInt(&st.busy)) SDL_Delay(20);
        assert(!SDL_GetAtomicInt(&st.done_err) && SDL_GetAtomicInt(&st.hd_done));
        assert(have_disc_packs() && !file_exists(marker_file));
        finish_packs();
        assert(st.hd_art && st.hd_sound == SOUND_DISC && st.focus == NATIVE_ENHANCED);
        assert(!setup_worker(NULL));
        st.hd_sound = SOUND_OFF;
        st.hd_art = false;
        assert(restore_setup() && st.refined && st.hd_art && st.hd_sound == SOUND_DISC);
        SDL_DestroyMutex(st.mu);
        SDL_Quit();
        return 0;
    }
    if (argc == 3 && !strcmp(argv[1], "--verify-disc"))
        return !strcmp(tool_basename(argv[2]), "Good Disc.GDI") ? 0 : 3;
    if (argc > 1 && strcmp(argv[1], "--test-root")) {
        /* Act as a Python launcher, including a too-old interpreter. */
        if (!strcmp(argv[1], "-I")) {
            printf("MKG %s\n%s\n", SDL_getenv("MKG_TEST_VERSION"), argv[0]);
            return 0;
        }
        if (argc != 3 || strcmp(argv[2], "literal & (spaces) %VALUE%")) return 19;
        puts("first diagnostic");
        for (int i = 0; i < 9000; ++i) putchar('a');
        puts("");
        fflush(stdout);
        fputs("last diagnostic", stderr);
        return 7;
    }
    SDL_SetMainReady();
    assert(SDL_Init(0));
    st.mu = SDL_CreateMutex();
    assert(st.mu);
    /* First run, then reopening setup with a working installation. */
    assert(hit_test(65, 185) == 0 && hit_test(550, 185) == 1);
    assert(hit_test(480, 185) == -1 && hit_test(741, 185) == 1);
    assert(hit_test(716, 131) == LOG_BUTTON && hit_test(300, 365) == UPDATES);
    assert(hit_test(300, 415) == NATIVE_ENHANCED && hit_test(740, 415) == RECOMP_ENHANCED);
    assert(hit_test(100, 460) == NATIVE_CLASSIC && hit_test(740, 460) == RECOMP_ORIGINAL);
    assert(hit_test(480, 415) == -1 && hit_test(300, 452) == -1);
    assert(selected_button() == NATIVE_ENHANCED);
    assert(hit_test(150, 226) == -1 && hit_test(70, 268) == -1);
    st.focus = 1;
    move_focus(1);
    assert(st.focus == 2);
    move_focus(-1);
    assert(st.focus == 1);
    st.configured = 1;
    assert(hit_test(365, 185) == -1 && hit_test(490, 185) == 1 && hit_test(750, 185) == CHECK_NOW);
    move_focus(1);
    assert(st.focus == CHECK_NOW);
    move_focus(1);
    assert(st.focus == 2);
    activate(NULL, 1);
    assert(st.scale == 3);
    activate(NULL, -1);
    assert(st.scale == 2);
    st.focus = 3;
    activate(NULL, -1);
    assert(st.msaa == 2);
    st.focus = 4;
    activate(NULL, 1);
    assert(!st.wide);
    assert(hit_test(205, 288) == AA && hit_test(780, 288) == WIDE);
    assert(hit_test(175, 330) == PICTURE && hit_test(704, 330) == HD_SOUND);
    assert(hit_test(480, 330) == -1 && hit_test(480, 288) == -1);
    assert(!st.hd_sound && !st.refined);
    move_focus(1);
    assert(st.focus == PICTURE);
    horizontal(NULL, 1);
    assert(st.refined && !st.hd_sound);
    move_focus(1);
    assert(st.focus == HD_SOUND);
    horizontal(NULL, -1);
    assert(st.hd_sound == SOUND_AUTO && st.refined);
    assert(strstr(setup_hint(HD_SOUND), "48 KHZ") && !strstr(setup_hint(HD_SOUND), "LOCAL PACK"));
    assert(strstr(setup_hint(PICTURE), "REFINED") && strstr(setup_hint(AA), "4X MSAA"));
    st.sound_pack = true;
    assert(strstr(setup_hint(HD_SOUND), "LOCAL PACK") && strstr(setup_hint(HD_SOUND), "FILTER ONLY"));
    horizontal(NULL, 1);
    assert(st.hd_sound == SOUND_FILTER);
    horizontal(NULL, 1);
    assert(st.hd_sound == SOUND_OFF);
    horizontal(NULL, -1);
    assert(st.hd_sound == SOUND_FILTER);
    st.sound_pack = false;
    assert(display_option("--original-sound", true) && !st.hd_sound);
    assert(display_option("--original-picture", true) && !st.refined);
    move_focus(1);
    assert(st.focus == UPDATES);
    move_focus(1);
    assert(st.focus == PACKS && hit_test(614, 370) == PACKS);
    assert(hit_test(480, 367) == -1 && hit_test(651, 393) == -1);
    activate(NULL, 1);
    assert(st.hd_page && st.focus == BROWSE && hit_test(590, 188) == BACK);
    assert(hit_test(240, 450) == BUILD_PACKS && hit_test(249, 379) == -1);
    move_focus(-1);
    assert(st.focus == LOG_BUTTON);
    move_focus(-1);
    assert(st.focus == CINEMATICS && hit_test(720, 450) == CINEMATICS);
    assert(hit_test(480, 450) == -1);
    /* Model a fresh, empty launch. The isolated path fixture is set up later. */
    st.movie_recipe = MOVIE_PORTABLE;
    SDL_strlcpy(game_dir, "empty-fixture", sizeof game_dir);
    activate(NULL, 1);
    assert(st.movie_page && st.hd_page && st.focus == PREVIEW && st.movie_mode == MOVIE_DISC);
    assert(hit_test(120, 250) == RECIPE && hit_test(750, 250) == PLAYBACK);
    assert(hit_test(120, 384) == GET_FFMPEG && hit_test(750, 384) == GUIDE);
    assert(hit_test(120, 452) == PREVIEW && hit_test(750, 452) == BUILD_MOVIES);
    assert(hit_test(480, 250) == -1 && hit_test(560, 354) == -1 && hit_test(560, 426) == -1);
    activate(NULL, 1);
    assert(!SDL_GetAtomicInt(&st.busy) && st.movie_mode == MOVIE_DISC);
    vertical(-1);
    assert(st.focus == GET_FFMPEG);
    activate(NULL, 1);
    assert(!SDL_GetAtomicInt(&st.busy) && st.movie_job != MOVIE_FETCH);
    vertical(-1);
    horizontal(NULL, -1);
    assert(st.focus == RECIPE && st.movie_recipe == MOVIE_HYBRID && st.movie_mode == MOVIE_DISC);
    move_focus(1);
    horizontal(NULL, 1);
    assert(st.focus == PLAYBACK && st.movie_mode == MOVIE_DISC);
    st.movies[MOVIE_HYBRID] = 1;
    horizontal(NULL, 1);
    assert(st.movie_mode == MOVIE_HYBRID);
    horizontal(NULL, -1);
    assert(st.movie_mode == MOVIE_DISC && st.movie_recipe == MOVIE_HYBRID);
    vertical(1);
    vertical(1);
    assert(st.focus == BUILD_MOVIES);
    assert(leave_page() && !st.movie_page && st.hd_page && st.focus == CINEMATICS);
    move_focus(-1);
    assert(st.focus == BUILD_PACKS);
    activate(NULL, 1);
    assert(!SDL_GetAtomicInt(&st.busy) && !st.hd_ready);
    assert(leave_page() && !st.hd_page && st.focus == PACKS && !leave_page());
    pack_progress("HD 48 BUILDING 2X TEXTURES");
    assert(SDL_GetAtomicInt(&st.progress) == 48 && !strcmp(st.status, "BUILDING 2X TEXTURES"));
    pack_progress("HD 199 EXTRA");
    assert(SDL_GetAtomicInt(&st.progress) == 48);
    finish_packs();
    assert(st.hd_ready && st.hd_art && st.hd_sound == SOUND_DISC && st.refined);
    st.focus = PICTURE;
    horizontal(NULL, 1);
    assert(!st.hd_art && !st.refined && st.hd_sound == SOUND_DISC);
    horizontal(NULL, -1);
    assert(st.hd_art && st.refined);
    st.focus = HD_SOUND;
    horizontal(NULL, 1);
    assert(st.hd_sound == SOUND_FILTER && st.hd_art);
    horizontal(NULL, 1);
    assert(st.hd_sound == SOUND_OFF);
    st.sound_pack = true;
    horizontal(NULL, 1);
    assert(st.hd_sound == SOUND_DISC);
    horizontal(NULL, 1);
    assert(st.hd_sound == SOUND_AUTO);
    assert(!display_option("--textures my-folder", true));
    assert(!display_option("--textures hd-v1/textures-more", true));
    assert(!display_option("--textures hd-v2/textures-more", true));
    assert(display_option("--textures hd-v2/textures", true) && st.hd_art);
    assert(display_option("--sound-pack hd-v2/sounds", true) && st.hd_sound == SOUND_DISC);
    st.hd_art = false;
    assert(!display_option("--sound-pack another-folder", true));
    assert(display_option("--sound-pack\thd-v1/sounds \r\n--wide", true));
    assert(st.hd_sound == SOUND_DISC);
    assert(!missing_packs());
    st.hd_ready = false;
    assert(missing_packs() && st.hd_sound == SOUND_FILTER && !st.hd_art && st.refined);
    assert(!missing_packs());
    st.sound_pack = false;
    st.hd_sound = SOUND_DISC;
    assert(missing_packs() && st.hd_sound == SOUND_AUTO && !st.hd_art);
    st.hd_art = true;
    st.hd_sound = SOUND_OFF;
    assert(missing_packs() && !st.hd_sound && !st.hd_art);
    st.refined = st.hd_sound = 0;
    st.focus = UPDATES;
    vertical(1);
    assert(st.focus == NATIVE_ENHANCED);
    horizontal(NULL, 1);
    assert(st.focus == RECOMP_ENHANCED);
    vertical(1);
    assert(st.focus == RECOMP_ORIGINAL);
    for (int i = NATIVE_ENHANCED; i <= RECOMP_ORIGINAL; ++i) {
        select_mode(i);
        assert(selected_button() == i);
        char marker[128];
        SDL_snprintf(marker, sizeof marker, "enhanced=%d\nmode=%s\n", st.enhanced, mode_id());
        bool recomp, enhanced;
        read_mode(marker, &recomp, &enhanced);
        assert(recomp == st.recomp && enhanced == st.enhanced);
    }
    horizontal(NULL, -1);
    assert(st.focus == NATIVE_CLASSIC);
    select_mode(st.focus);
    assert(!st.enhanced && !st.recomp);
    const char *bad[] = {"installer.exe", NULL}, *disc[] = {"My Disc.GDI", NULL};
    on_file_picked(&st, bad, 0);
    assert(!st.disc_path[0] && SDL_GetAtomicInt(&st.done_err));
    on_file_picked(NULL, disc, 0);
    assert(!strcmp(tool_basename(st.disc_path), disc[0]) && !SDL_GetAtomicInt(&st.done_err));
    assert(!disc_name("aaa.chd\n--unsafe") && !disc_name("x.gdi.exe"));
    assert(release_tag("v1.2.0") && !release_tag("v1.2.0-preview"));
    assert(!release_tag("v1..1") && !release_tag("2.0.0"));
    assert(!python_filename("python3.py"));
#ifdef _WIN32
    assert(python_filename("C:\\Program Files\\Python\\python.exe"));
#else
    assert(python_filename("/usr/local/bin/python3.11"));
#endif
    /* The absolute path of this test is the only executable we probe. */
    setup_python py = {0};
    py.deadline = SDL_GetTicks() + 12000;
    assert(SDL_setenv_unsafe("MKG_TEST_VERSION", "3.9.8", 1) == 0);
    try_python(argv[0], &py);
    assert(!py.exe[0] && py.too_old);
    assert(SDL_setenv_unsafe("MKG_TEST_VERSION", "3.10.0", 1) == 0);
    try_python(argv[0], &py);
    assert(py.exe[0] && !strcmp(py.version, "3.10.0"));

    const char *args[] = {argv[0], "emit", "literal & (spaces) %VALUE%", NULL};
    char bytes[10000] = {0};
    SDL_IOStream *log = SDL_IOFromMem(bytes, sizeof bytes);
    assert(log && setup_run(args, log, count_line, NULL, 0, 10000) == 7);
    assert(SDL_CloseIO(log));
    assert(lines == 3 && !strncmp(bytes, "first diagnostic", 16));
    assert(strlen(bytes) > 9020 && strstr(bytes + 9000, "last diagnostic"));
    if (argc == 3 && !strcmp(argv[1], "--test-root")) {
        /* Run from a fresh fixture folder. This executable doubles as the
         * staged player, so the entire install path runs without a disc. */
        assert(!strcmp(argv[2], "fixture") && file_exists(".fixture"));
        assert(init_paths());
        assert(!file_exists(game_exe) && !file_exists(update_file));
        st.focus = UPDATES;
        activate(NULL, 1);
        assert(st.auto_update && file_exists(update_file));
        activate(NULL, 1);
        assert(!st.auto_update && !file_exists(update_file));
        assert(select_path("Good Disc.GDI"));
        st.focus = 1;
        activate(NULL, 1);
        Uint64 until = SDL_GetTicks() + 15000;
        while (SDL_GetAtomicInt(&st.busy) && SDL_GetTicks() < until) SDL_Delay(5);
        assert(!SDL_GetAtomicInt(&st.busy) && !SDL_GetAtomicInt(&st.done_ok));
        assert(!SDL_GetAtomicInt(&st.done_err) && SDL_GetAtomicInt(&st.progress) == 100);
        assert(!file_exists(game_exe) && !file_exists(marker_file));
        st.movie_mode = MOVIE_HYBRID;
        st.focus = NATIVE_CLASSIC;
        activate(NULL, 1);
        until = SDL_GetTicks() + 15000;
        while (SDL_GetAtomicInt(&st.busy) && SDL_GetTicks() < until) SDL_Delay(5);
        assert(!SDL_GetAtomicInt(&st.busy) && SDL_GetAtomicInt(&st.done_ok));
        assert(!SDL_GetAtomicInt(&st.done_err) && file_exists(game_exe));
        st.movie_mode = MOVIE_DISC;
        read_movies();
        assert(st.movie_mode == MOVIE_HYBRID && st.movie_recipe == MOVIE_HYBRID);
        st.movie_mode = MOVIE_DISC;
        st.enhanced = st.wide = 1;
        st.msaa = 8;
        st.disc_path[0] = 0;
        assert(restore_setup() && !st.enhanced && !st.wide && st.msaa == 2);
        assert(!strcmp(tool_basename(st.disc_path), "Good Disc.GDI"));
#ifdef _WIN32
        assert(SDL_RemovePath("game/SDL3.dll") && !restore_setup());
        assert(setup_worker(NULL) == 0 && restore_setup());
#endif
        const char *custom = "# mine\n--mute\n--bindings other.txt\n--wide\n--classic\n--scale 6\n";
        assert(SDL_SaveFile("game/options.txt", custom, strlen(custom)));
        assert(SDL_SaveFile("game/controls.txt", "custom", 6));
        assert(SDL_SaveFile("game/saves/A1.bin", "keep", 4));
        assert(restore_setup() && st.wide && !st.enhanced && st.scale == 6);
        assert(select_path("Wrong.chd"));
        assert(setup_worker(NULL) == 1 && SDL_GetAtomicInt(&st.done_err));
        assert(restore_setup() && !strcmp(tool_basename(st.disc_path), "Good Disc.GDI"));
        char *text = game_text("options.txt");
        assert(text && !strcmp(text, custom));
        SDL_free(text);
        /* Either updater can install this version. Keep the layout it
         * selected when resaving options, without appending both paths. */
        enable_disc_packs();
        for (int old = 0; old < 2; ++old) {
            st.hd_legacy_dir = old;
            assert(options_text(&text));
            assert(strstr(text, old ? "--textures hd-v1/textures" : "--textures hd-v2/textures"));
            assert(strstr(text, old ? "--sound-pack hd-v1/sounds" : "--sound-pack hd-v2/sounds"));
            assert(!strstr(text, old ? "hd-v2/" : "hd-v1/"));
            SDL_free(text);
        }
        st.hd_legacy_dir = st.hd_art = false;
        st.hd_sound = SOUND_OFF;
        st.hd_sound = st.refined = 1;
        st.wide = 0;
        st.enhanced = 1;
        st.scale = 3;
        assert(!setup_worker(NULL));
        st.refined = st.hd_sound = 0;
        assert(restore_setup() && !st.wide && st.enhanced && st.scale == 3);
        assert(st.refined && st.hd_sound);
        text = game_text("options.txt");
        assert(text && strstr(text, "# mine\n--mute\n--bindings other.txt\n"));
        assert(!strstr(text, "--wide") && !strstr(text, "--classic") && !strstr(text, "--scale 6"));
        assert(strstr(text, "--refined\n") && strstr(text, "--hd-sound\n"));
        const char *clip = "game/sounds-hd/"
            "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef.wav";
        assert(SDL_CreateDirectory("game/sounds-hd") && !has_sound_pack());
        assert(SDL_SaveFile("game/sounds-hd/test.wav", "bad", 3) && !has_sound_pack());
        assert(SDL_SaveFile(clip, "short", 5) && !has_sound_pack());
        const uint8_t local[46] = {
            'R','I','F','F', 38,0,0,0, 'W','A','V','E','f','m','t',' ',
            16,0,0,0, 1,0,1,0, 0x80,0xbb,0,0, 0,0x77,1,0,
            2,0,16,0,'d','a','t','a', 2,0,0,0, 0,0
        };
        assert(SDL_SaveFile(clip, local, sizeof local) && has_sound_pack());
        assert(SDL_RemovePath(clip) && !has_sound_pack());
        st.hd_sound = SOUND_FILTER;
        assert(!setup_worker(NULL));
        st.hd_sound = SOUND_OFF;
        assert(restore_setup() && st.hd_sound == SOUND_FILTER);
        char *filter = game_text("options.txt");
        assert(filter && strstr(filter, "--filter-sound\n") && !strstr(filter, "--hd-sound"));
        SDL_free(filter);
        st.refined = st.hd_sound = 0;
        char *original;
        assert(options_text(&original));
        assert(!strstr(original, "--refined") && !strstr(original, "--hd-sound") &&
               !strstr(original, "--filter-sound"));
        SDL_free(original);
        SDL_free(text);
        text = game_text("controls.txt");
        assert(text && !strcmp(text, "custom"));
        SDL_free(text);
        text = game_text("saves/A1.bin");
        assert(text && !strcmp(text, "keep"));
        SDL_free(text);
        assert(SDL_SaveFile("game/last-update-check", "", 0));
        assert(update_helper(NULL, false, bytes, sizeof bytes) == UPDATE_SKIPPED);
        assert(!use_updated_player("relative/path"));
        assert(use_updated_player(base_dir));
        /* The cached builds are stand-ins. This tests every launch choice,
         * including repeated switches, without invoking a compiler. */
        assert(SDL_CopyFile(game_exe, "game/" ORIGINAL_PLAYER));
        assert(SDL_CopyFile(game_exe, "game/" ENHANCED_PLAYER));
        for (int id = RECOMP_ORIGINAL; id >= NATIVE_ENHANCED; --id) {
            select_mode(id);
            assert(setup_worker(NULL) == 0);
            select_mode(id == RECOMP_ENHANCED ? NATIVE_CLASSIC : RECOMP_ENHANCED);
            assert(restore_setup() && selected_button() == id);
            assert(!strcmp(tool_basename(game_exe), player_name(st.recomp, st.enhanced)));
            assert(use_updated_player(base_dir) && selected_button() == id);
            text = game_text("options.txt");
            assert(text && !!strstr(text, "--classic") == !st.enhanced);
            SDL_free(text);
        }
        assert(SDL_RemovePath("game/" ORIGINAL_PLAYER) && SDL_RemovePath("game/" ENHANCED_PLAYER));
        assert(SDL_RemovePath("Good Disc.GDI") && !restore_setup());
    }
    SDL_DestroyMutex(st.mu);
    SDL_Quit();
    return 0;
}
