/* The native SDL player. The host owns frames, sound and input. Game logic
 * calls mkg_render once per completed scene and advances at 60 ticks/second.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HEADLESS
#include "player.h"
#include "hd_assets.h"
#include "movie.h"
#include "mkg_cinema.h"
#include "controls.h"
#include "mkg_gl.h"
#include "kr/kr_disc.h"
#include "kr/kr_mixer.h"
#include "kr_hifi.h"
#include "kr_gl.h"
#include "kr_input.h"

#include <SDL3/SDL_main.h>
#ifdef _WIN32
#include <wchar.h>
#if __has_include(<locale.h>)
#include <locale.h>
#else
/* Early Windows Full toolchains have _wsetlocale in wchar.h but omit
 * locale.h. This is the UCRT category for character conversion only. */
#define LC_CTYPE 2
#endif
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct mkg_options opt;
static SDL_Window *window;
static SDL_GLContext gl;
static SDL_AudioStream *audio;
static kr_ctx game;
static uint64_t deadline;
static unsigned renders, manual_shot;
static int quit, failed, modal, quick, movie, playing;
static unsigned agent_steps, agent_keys[2];
static const char *script[2];
static uint32_t scripted[2];

static unsigned key_code(SDL_Scancode sc) {
    switch (sc) {
        case SDL_SCANCODE_UP: return KR_OVK_UP;
        case SDL_SCANCODE_DOWN: return KR_OVK_DOWN;
        case SDL_SCANCODE_LEFT: return KR_OVK_LEFT;
        case SDL_SCANCODE_RIGHT: return KR_OVK_RIGHT;
        case SDL_SCANCODE_RETURN:
        case SDL_SCANCODE_KP_ENTER: return KR_OVK_CONFIRM;
        case SDL_SCANCODE_ESCAPE: return KR_OVK_BACK;
        case SDL_SCANCODE_BACKSPACE: return KR_OVK_BACKSPACE;
        case SDL_SCANCODE_TAB: return KR_OVK_TAB;
        case SDL_SCANCODE_DELETE: return KR_OVK_DELETE;
        case SDL_SCANCODE_F5: return KR_OVK_F5;
        case SDL_SCANCODE_F6: return KR_OVK_F6;
        default: return KR_OVK_NONE;
    }
}

static unsigned pad_code(unsigned button) {
    switch (button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: return KR_OVK_UP;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return KR_OVK_DOWN;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return KR_OVK_LEFT;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return KR_OVK_RIGHT;
        case SDL_GAMEPAD_BUTTON_SOUTH:
        case SDL_GAMEPAD_BUTTON_START: return KR_OVK_CONFIRM;
        case SDL_GAMEPAD_BUTTON_EAST:
        case SDL_GAMEPAD_BUTTON_BACK: return KR_OVK_BACK;
        default: return KR_OVK_NONE;
    }
}

static void menu_input(const SDL_Event *ev) {
    kr_overlay_event msg = {0};
    switch (ev->type) {
        case SDL_EVENT_KEY_DOWN:
            if (ev->key.repeat) return;
            msg.type = KR_EV_KEY_DOWN;
            msg.key = key_code(ev->key.scancode);
            break;
        case SDL_EVENT_TEXT_INPUT:
            msg.type = KR_EV_TEXT;
            SDL_strlcpy(msg.text, ev->text.text, sizeof msg.text);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            msg.type = KR_EV_PAD_BTN;
            msg.key = pad_code(ev->gbutton.button);
            break;
        case SDL_EVENT_GAMEPAD_AXIS_MOTION: {
            static int tilt[2];
            unsigned axis = ev->gaxis.axis;
            if (axis > 1) return;
            int old = tilt[axis], v = ev->gaxis.value;
            if (v < -18000) tilt[axis] = -1;
            else if (v > 18000) tilt[axis] = 1;
            else if (v > -9000 && v < 9000) tilt[axis] = 0;
            if (old == tilt[axis] || !tilt[axis]) return;
            msg.type = KR_EV_PAD_BTN;
            msg.key = axis ? (v < 0 ? KR_OVK_UP : KR_OVK_DOWN) : (v < 0 ? KR_OVK_LEFT : KR_OVK_RIGHT);
            break;
        }
        case SDL_EVENT_MOUSE_MOTION:
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            int w, h;
            if (!SDL_GetWindowSize(window, &w, &h)) return;
            int click = ev->type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            msg.type = click ? KR_EV_MOUSE_DOWN : KR_EV_MOUSE_MOVE;
            msg.mouse_btn = click ? ev->button.button : 0;
            kr_gl_window_to_virtual(w, h, click ? ev->button.x : ev->motion.x,
                                    click ? ev->button.y : ev->motion.y, &msg.mouse_x, &msg.mouse_y);
            break;
        }
        default: return;
    }
    kr_overlay_dispatch_event(&msg);
}

static int events(void) {
    int open = kr_overlay_is_modal();
    if (open != modal) {
        modal = open;
        if (modal) SDL_StartTextInput(window);
        else SDL_StopTextInput(window);
        mkg_controls_suppress(modal);
    }
    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_EVENT_QUIT || ev.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) quit = 1;
        if (opt.session.agent) continue;
        if (ev.type == SDL_EVENT_KEY_DOWN && !ev.key.repeat) {
            if (ev.key.scancode == SDL_SCANCODE_F11) {
                opt.fullscreen = !opt.fullscreen;
                SDL_SetWindowFullscreen(window, opt.fullscreen);
                continue;
            }
            if (ev.key.scancode == SDL_SCANCODE_F12) {
                char path[80];
                snprintf(path, sizeof path, "OpenMKGold-%03u.ppm", ++manual_shot);
                if (!mkg_picture(path)) fprintf(stderr, "Could not save %s\n", path);
                continue;
            }
            if (!modal && ev.key.scancode == SDL_SCANCODE_ESCAPE) quit = 1;
            if (!modal && !movie && !kr_overlay_is_online()) {
                if (ev.key.scancode == SDL_SCANCODE_F5) quick = 1;
                if (ev.key.scancode == SDL_SCANCODE_F9) quick = -1;
            }
        }
        if (modal) menu_input(&ev);
        mkg_controls_event(&ev);
    }
    return !quit;
}

static void present(void) {
    int w, h;
    if (!opt.hidden && SDL_GetWindowSizeInPixels(window, &w, &h) && w > 0 && h > 0) {
        kr_gl_present(w, h);
        SDL_GL_SwapWindow(window);
    }
    if (opt.fast) return;
    uint64_t now = SDL_GetTicksNS();
    if (!deadline || now > deadline + 100000000) deadline = now;
    deadline += 16666667u + (mkg_ahead() ? 3000000u : 0);
    if (deadline > now) SDL_DelayPrecise(deadline - now);
}

static void capture_shots(unsigned frame) {
    for (unsigned i = 0; i < opt.shot_count; ++i)
        if (!opt.shots[i].taken && opt.shots[i].at == frame)
            opt.shots[i].taken = mkg_picture(opt.shots[i].path);
}

void mkg_render(kr_ctx *c, const kr_scene *scene, const kr_raster_state *state) {
    (void)c;
    if (mkg_replaying() || quit || failed) return;
    ++renders;
    if (!mkg_gl_draw(scene, state)) {
        const kr_gl_stats *stats = kr_gl_statistics();
        fprintf(stderr, "OpenMKGold: cannot draw frame %u (%s)\n", renders,
                stats->last_error ? stats->last_error : SDL_GetError());
        failed = 1;
        return;
    }
    if (!kr_overlay_classic_mode() && kr_overlay_has_callbacks()) {
        kr_gl_overlay_snapshot();
        kr_overlay_run_draw();
    }
    capture_shots(renders);
}

static void queue_audio(const int16_t *stereo, unsigned count, void *user) {
    (void)user;
    if (!audio) return;
    int rate = opt.hd_sound ? KR_HIFI_RATE : KR_MIXER_RATE;
    /* The device and the display have different clocks. Nudge the host
     * stream, never the simulation, and discard a backlog after a stall. */
    int queued = SDL_GetAudioStreamQueued(audio) / 4;
    if (queued > rate / 4) SDL_ClearAudioStream(audio);
    if (queued < rate / 40) SDL_SetAudioStreamFrequencyRatio(audio, 0.995f);
    else if (queued > rate / 14) SDL_SetAudioStreamFrequencyRatio(audio, 1.005f);
    else SDL_SetAudioStreamFrequencyRatio(audio, 1.0f);
    if (!SDL_PutAudioStreamData(audio, stereo, (int)count * 4)) {
        fprintf(stderr, "OpenMKGold: audio output stopped: %s\n", SDL_GetError());
        SDL_DestroyAudioStream(audio);
        audio = NULL;
    } else if (!playing && queued + (int)count >= rate / 30) {
        playing = SDL_ResumeAudioStreamDevice(audio);
    }
}

void mkg_audio_output(const int16_t *stereo, unsigned count) {
    if (!audio || mkg_replaying() || !count) return;
    if (opt.hd_sound) kr_hifi_output(stereo, count, queue_audio, NULL);
    else queue_audio(stereo, count, NULL);
}

/* Only the explicitly selected offline agent can issue commands. */
static void report_agent(void) {
    char fields[2048];
    mkg_observe(&game, fields, sizeof fields);
    printf("{\"frame\":%u,\"renders\":%u,\"game\":%s}\n", mkg_frame_number(), renders, fields);
    fflush(stdout);
}

static int agent_read(void) {
    if (!agent_steps && mkg_frame_number()) report_agent();
    while (!agent_steps) {
        char line[96], extra;
        if (!fgets(line, sizeof line, stdin) || !strchr(line, '\n')) return 0;
        line[strcspn(line, "\r\n")] = 0;
        if (!strcmp(line, "quit")) return 0;
        if (!strcmp(line, "state")) report_agent();
        else if (!strcmp(line, "shot")) {
            if (mkg_picture("frame.ppm")) report_agent();
            else puts("{\"error\":\"frame unavailable\"}");
        } else {
            unsigned n, a, b;
            if (sscanf(line, "step %6u %6u %6u %c", &n, &a, &b, &extra) == 3 &&
                n && n <= 7200 && a <= 0x3ffff && b <= 0x3ffff) {
                agent_steps = n;
                agent_keys[0] = a;
                agent_keys[1] = b;
            } else puts("{\"error\":\"expected state, shot, step FRAMES P1 P2 or quit\"}");
        }
        fflush(stdout);
    }
    --agent_steps;
    return 1;
}

static int read_players(uint32_t held[4], int plugged[4]) {
    if (!events()) return 0;
    if (opt.session.agent) {
        if (!agent_read()) { quit = 1; return 0; }
        for (unsigned p = 0; p < 2; p++) {
            plugged[p] = 1;
            held[p] = agent_keys[p];
        }
    } else {
        mkg_controls_read(held, plugged);
        for (unsigned i = 0; i < 2; i++) {
            if (!script[i]) continue;
            while (*script[i]) {
                char *end;
                unsigned long tick = strtoul(script[i], &end, 10);
                if (end == script[i] || *end != ':') mkg_error("invalid input time", mkg_frame_number());
                if (tick > mkg_frame_number()) break;
                const char *code = end + 1;
                unsigned long b = strtoul(code, &end, 16);
                if (end == code || b > 0x3ffff || (*end && *end != ','))
                    mkg_error("invalid input mask", mkg_frame_number());
                scripted[i] = (uint32_t)b;
                script[i] = *end ? end + 1 : end;
            }
            plugged[i] = 1;
            held[i] |= scripted[i];
        }
    }
    return 1;
}

/* A network frame must never get stuck inside a media callback where it
 * cannot be checkpointed or rewound. Both peers omit the same movies. */
int mkg_movie_headless(void) { return kr_overlay_is_online(); }
int mkg_movie_refined(void) { return opt.refined; }
int mkg_movie_present(const uint32_t *argb, unsigned width, unsigned height,
                      const int16_t *stereo, unsigned samples) {
    if (kr_overlay_is_online() || quit || (opt.limit && mkg_frame_number() >= opt.limit)) return 0;
    uint32_t held[4] = {0};
    int plugged[4] = {0};
    movie = 1;
    if (!read_players(held, plugged)) { movie = 0; return 0; }
    mkg_advance_clock();
    mkg_sound_skip();
    for (unsigned i = 0; i < 4; i++) mkg_buttons(i, held[i], plugged[i]);
    if (!mkg_gl_movie(argb, width, height)) failed = 1;
    /* In a preview a shot index is a 60 Hz tick. Normal gameplay retains
     * its existing render indices, independent of movie duration. */
    if (opt.preview) {
        static unsigned last_width;
        if (width != last_width) {
            const char *label = width == 320 ? "Disc" :
                                !strcmp(opt.preview, "hybrid") ? "RTX Hybrid" : "Portable HD";
            char title[144];
            SDL_snprintf(title, sizeof title, "OpenMKGold  |  %s  |  %s  |  Start or Esc to return",
                         label, width == 320 ? "Release for HD" : "Hold Space or pad A for disc");
            SDL_SetWindowTitle(window, title);
            last_width = width;
        }
        capture_shots(mkg_frame_number());
    }
    if (stereo) mkg_audio_output(stereo, samples);
    present();
    movie = 0;
    return !failed;
}

static void *procedure(const char *name) {
    return (void *)SDL_GL_GetProcAddress(name);
}

static void sound_init(void) {
    if (opt.mute) return;
    SDL_AudioSpec desired = {.format = SDL_AUDIO_S16, .channels = 2, .freq = opt.hd_sound ? KR_HIFI_RATE : KR_MIXER_RATE};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        audio = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &desired, NULL, NULL);
    if (audio && opt.hd_sound == KR_HIFI_AUTO && opt.sound_pack) kr_hifi_start(opt.sound_pack);
    else if (audio && opt.hd_sound) kr_hifi_installed(opt.hd_sound);
    if (!audio) fprintf(stderr, "OpenMKGold: no sound output: %s\n", SDL_GetError());
}

static int setup_display(void) {
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    unsigned size = opt.scale > 2 ? 2 : opt.scale;
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (opt.hidden) flags |= SDL_WINDOW_HIDDEN;
    if (opt.fullscreen && !opt.hidden) flags |= SDL_WINDOW_FULLSCREEN;
    window = SDL_CreateWindow("OpenMKGold", (int)(opt.wide ? 854 : 640) * (int)size, 480 * (int)size, flags);
    if (!window) return 0;
    gl = SDL_GL_CreateContext(window);
    if (!gl) return 0;
    SDL_GL_SetSwapInterval(opt.vsync && !opt.fast);
    kr_gl_configure(opt.msaa, opt.wide);
    kr_gl_refine(opt.refined);
    return kr_gl_init(procedure, opt.scale);
}

static int waiting(void) {
    static uint64_t last;
    if (SDL_GetTicksNS() - last > 250000000u) {
        last = SDL_GetTicksNS();
        char caption[384];
        snprintf(caption, sizeof caption, "OpenMKGold  |  %s", kr_overlay_net_status());
        SDL_SetWindowTitle(window, caption);
    }
    return events();
}

static int memory(void) {
    if (opt.preview || opt.session.room.mode || opt.session.agent) {
#ifdef _WIN32
        return _putenv_s("KR_MAPLE_MEMORY", "") == 0;
#else
        return unsetenv("KR_MAPLE_MEMORY") == 0;
#endif
    }
    if (!opt.cards) return 1;
    if (!SDL_CreateDirectory(opt.cards)) return 0;
#ifdef _WIN32
    return _putenv_s("KR_MAPLE_MEMORY", opt.cards) == 0;
#else
    return setenv("KR_MAPLE_MEMORY", opt.cards, 1) == 0;
#endif
}

static void snapshots(void) {
    if (opt.save && mkg_frame_number() >= opt.save_at) {
        if (!mkg_snapshot(&game, opt.save, 1)) failed = 1;
        opt.save = NULL;
    }
    if (!quick) return;
    char path[PATH_BYTES];
    int n = snprintf(path, sizeof path, "%s/quick-native.state", opt.states);
    int ok = n > 0 && n < PATH_BYTES && SDL_CreateDirectory(opt.states) && mkg_snapshot(&game, path, quick > 0);
    if (ok && quick < 0 && audio) {
        SDL_ClearAudioStream(audio);
        if (opt.hd_sound) kr_hifi_clear();
    }
    SDL_SetWindowTitle(window, !ok ? "OpenMKGold  |  State unavailable" :
                              quick > 0 ? "OpenMKGold  |  State saved" : "OpenMKGold  |  State loaded");
    quick = 0;
    deadline = 0;
}

/* A double-click has no terminal on Windows. Give the player a way back
 * into setup when a saved path or display setting no longer works. Never
 * block a scripted run or the offline controller on a dialog. */
static int interactive;

static int startup_error(int code, const char *message) {
    fprintf(stderr, "OpenMKGold: %s\n", message);
    if (interactive) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenMKGold", message, window);
    return code;
}

static int run(const char *program) {
    if (!memory()) return startup_error(1, "Cannot open the memory card folder. Check the save path and folder permissions.");
    if (!mkg_load(opt.disc))
        return startup_error(1, "Could not read the US V1.006 disc. Open OpenMKGold-Setup and choose Verify Disc. "
                                "For a GDI, keep its track files together.");
    if (opt.cdda) kr_disc_cdda(opt.cdda);
    if (!setup_display()) {
        fprintf(stderr, "Player setup failed: %s\n", SDL_GetError());
        return startup_error(1, "Cannot start the OpenGL 3.3 renderer. Check your graphics driver, "
                                "then try 1x scale with anti-aliasing off in OpenMKGold-Setup.");
    }
    if (!mkg_textures_start(&opt))
        return startup_error(1, "Cannot open the texture folder. Check --textures or --dump-textures "
                                "and the folder permissions.");
    sound_init();
    kr_mixer_set_ramp(opt.ramp);
    if (!opt.session.agent) {
        script[0] = getenv("MKG_P1");
        script[1] = getenv("MKG_P2");
    }
    if (opt.preview) {
        int ok = mkg_preview_intro(opt.preview);
        mkg_textures_finish();
        fprintf(stderr, "OpenMKGold: intro preview ended after %u ticks\n", mkg_frame_number());
        for (unsigned i = 0; i < opt.shot_count; ++i)
            if (!opt.shots[i].taken) failed = 1;
        return !ok || failed;
    }
    if (!opt.limit) opt.session.pump = waiting;
    if (!mkg_connect(&opt.session)) return quit ? 0 : 1;
    mkg_controls_local_port(kr_overlay_net_port());
    SDL_SetWindowTitle(window, "OpenMKGold");
    if (!mkg_session_start(&game)) return 1;
    if (opt.load && !mkg_snapshot(&game, opt.load, 0)) return 1;
    kr_online_launch_req room;
    int launch = 0;
    while (!failed && !quit && (!opt.limit || mkg_frame_number() < opt.limit)) {
        uint32_t held[4] = {0};
        int plugged[4] = {0};
        if (!read_players(held, plugged)) break;
        if (mkg_restart(&room)) { launch = 1; break; }
        mkg_textures_tick();
        if (!mkg_session_frame(&game, held, plugged)) {
            if (!quit) failed = 1;
            break;
        }
        snapshots();
        present();
    }
    if (!mkg_session_end(&game)) failed = 1;
    if (opt.save) { fprintf(stderr, "Requested save point not reached\n"); failed = 1; }
    for (unsigned i = 0; i < opt.shot_count; i++) {
        if (!opt.shots[i].taken) {
            fprintf(stderr, "Missing capture at render %u\n", opt.shots[i].at);
            failed = 1;
        }
    }
    mkg_report();
    const kr_gl_stats *stats = kr_gl_statistics();
    fprintf(stderr, "OpenMKGold: %u draws, %llu triangles, %llu failed, %llu dropped, %llu unsupported\n",
            renders, (unsigned long long)stats->triangles, (unsigned long long)stats->failed,
            (unsigned long long)stats->dropped, (unsigned long long)stats->unsupported);
    mkg_textures_finish();
    if (launch && !failed && !mkg_player_restart(program, &opt, &room)) failed = 1;
    return failed;
}

int main(int argc, char **argv) {
#ifdef _WIN32
    /* SDL passes UTF-8 paths. Match them in the bindings and VMU file APIs
     * without changing decimal points in configuration or network text. */
    _wsetlocale(LC_CTYPE, L".UTF8");
#endif
    if (argc == 5 && !strcmp(argv[1], "--check-movie"))
        return mkg_cinema_check(argv[2], argv[3], argv[4]) ? 0 : 4;
    if (argc == 4 && !strcmp(argv[1], "--build-hd")) {
        if (!mkg_load(argv[2])) return 3;
        return mkg_build_hd(argv[3]);
    }
    if (argc == 3 && !strcmp(argv[1], "--verify-disc")) {
        /* Setup and upgrades work without a display, audio device or network. */
        if (!mkg_load(argv[2])) return 3;
        puts("Verified Mortal Kombat Gold US V1.006 game data.");
        return 0;
    }
    interactive = argc == 1;
    if (!mkg_options_read(&opt, argc, argv))
        return startup_error(2, "Check game/options.txt and open OpenMKGold-Setup to select the disc again.");
    if (!SDL_Init(opt.print ? 0 : SDL_INIT_VIDEO | (opt.session.agent ? 0 : SDL_INIT_GAMEPAD))) {
        fprintf(stderr, "Could not start SDL: %s\n", SDL_GetError());
        return startup_error(1, "Cannot initialize the display and input devices. Check your graphics driver.");
    }
    int status;
    if (!mkg_controls_start(opt.bindings, opt.binding_count, opt.session.room.mode != 0))
        status = startup_error(2, "Check the bindings in game/options.txt and the selected controls file. "
                                  "The original profiles are in the play folder.");
    else if (opt.print) { kr_input_print(stdout); status = 0; }
    else status = run(argv[0]);
    mkg_controls_close();
    if (audio) SDL_DestroyAudioStream(audio);
    if (opt.hd_sound) kr_hifi_stop();
    if (gl) SDL_GL_DestroyContext(gl);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
    return status;
}
#endif
