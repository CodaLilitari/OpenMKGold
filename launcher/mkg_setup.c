/* OpenMKGold native launcher. The portable folder holds the supplied player.
 * A first run or --setup checks the player's own disc and saves their settings.
 * Update checks are opt-in. Installation always asks for confirmation.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#if !defined(_WIN32)
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#ifdef __APPLE__
#ifndef _DARWIN_C_SOURCE
#define _DARWIN_C_SOURCE
#endif
#endif
#endif
#ifndef GL_SILENCE_DEPRECATION
#define GL_SILENCE_DEPRECATION
#endif

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>

#include <ctype.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef MKG_VERSION
#define MKG_VERSION "dev"
#endif

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "setup_tools.h"
#define MKG_LAUNCHER_ONLY
#include "../engine/hd_assets.h"
#include "../native/mkg_cinema.h"

/* ---- Minimal OpenGL 3.3 Core loader (no external GL link dependency) ------------------------------ */

#define SETUP_GL(X) \
    X(void, ActiveTexture, (GLenum)) \
    X(void, AttachShader, (GLuint, GLuint)) \
    X(void, BindBuffer, (GLenum, GLuint)) \
    X(void, BindTexture, (GLenum, GLuint)) \
    X(void, BindVertexArray, (GLuint)) \
    X(void, BlendFunc, (GLenum, GLenum)) \
    X(void, BufferData, (GLenum, GLsizeiptr, const void *, GLenum)) \
    X(void, Clear, (GLbitfield)) \
    X(void, ClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, CompileShader, (GLuint)) \
    X(GLuint, CreateProgram, (void)) \
    X(GLuint, CreateShader, (GLenum)) \
    X(void, Disable, (GLenum)) \
    X(void, DrawArrays, (GLenum, GLint, GLsizei)) \
    X(void, Enable, (GLenum)) \
    X(void, EnableVertexAttribArray, (GLuint)) \
    X(void, GenBuffers, (GLsizei, GLuint *)) \
    X(void, GenTextures, (GLsizei, GLuint *)) \
    X(void, GenVertexArrays, (GLsizei, GLuint *)) \
    X(GLint, GetUniformLocation, (GLuint, const GLchar *)) \
    X(void, LinkProgram, (GLuint)) \
    X(void, PixelStorei, (GLenum, GLint)) \
    X(void, ShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *)) \
    X(void, TexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *)) \
    X(void, TexParameteri, (GLenum, GLenum, GLint)) \
    X(void, Uniform1i, (GLint, GLint)) \
    X(void, Uniform4f, (GLint, GLfloat, GLfloat, GLfloat, GLfloat)) \
    X(void, UseProgram, (GLuint)) \
    X(void, VertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) \
    X(void, Viewport, (GLint, GLint, GLsizei, GLsizei))

static struct {
#define X(ret, name, args) ret (APIENTRY *name) args;
    SETUP_GL(X)
#undef X
    GLuint prog, vao, vbo, white_tex, font_tex;
    GLint u_tint, u_tex;
} gls;

static int load_gl_funcs(void) {
#define X(ret, name, args) \
    gls.name = (ret (APIENTRY *) args)(void *)SDL_GL_GetProcAddress("gl" #name); \
    if (!gls.name) return 0;
    SETUP_GL(X)
#undef X
    return 1;
}

#include "setup_font.h"

static int init_renderer(void) {
    static const char vs_src[] =
        "#version 330 core\n"
        "layout(location=0) in vec2 a_pos;\n"
        "layout(location=1) in vec2 a_uv;\n"
        "out vec2 v_uv;\n"
        "void main(){ gl_Position=vec4(a_pos,0.0,1.0); v_uv=a_uv; }\n";
    static const char fs_src[] =
        "#version 330 core\n"
        "in vec2 v_uv;\n"
        "uniform sampler2D u_tex;\n"
        "uniform vec4 u_tint;\n"
        "out vec4 o_col;\n"
        "void main(){ o_col=texture(u_tex,v_uv)*u_tint; }\n";
    if (!load_gl_funcs()) return 0;
    const char *vsp = vs_src, *fsp = fs_src;
    GLuint vs = gls.CreateShader(GL_VERTEX_SHADER);
    gls.ShaderSource(vs, 1, &vsp, NULL);
    gls.CompileShader(vs);
    GLuint fs = gls.CreateShader(GL_FRAGMENT_SHADER);
    gls.ShaderSource(fs, 1, &fsp, NULL);
    gls.CompileShader(fs);
    gls.prog = gls.CreateProgram();
    gls.AttachShader(gls.prog, vs);
    gls.AttachShader(gls.prog, fs);
    gls.LinkProgram(gls.prog);
    gls.u_tint = gls.GetUniformLocation(gls.prog, "u_tint");
    gls.u_tex = gls.GetUniformLocation(gls.prog, "u_tex");

    gls.GenVertexArrays(1, &gls.vao);
    gls.GenBuffers(1, &gls.vbo);
    gls.BindVertexArray(gls.vao);
    gls.BindBuffer(GL_ARRAY_BUFFER, gls.vbo);
    gls.EnableVertexAttribArray(0);
    gls.VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void *)0);
    gls.EnableVertexAttribArray(1);
    gls.VertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (const void *)(2 * sizeof(float)));

    uint32_t white = 0xFFFFFFFFu;
    gls.GenTextures(1, &gls.white_tex);
    gls.ActiveTexture(GL_TEXTURE0);
    gls.BindTexture(GL_TEXTURE_2D, gls.white_tex);
    gls.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white);
    gls.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gls.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    static uint32_t atlas[FONT_W * FONT_H];
    for (int size = 0; size < FONT_SIZES; ++size)
        for (int ch = 32; ch < 128; ++ch)
            setup_rasterize(atlas, ch, size);
    gls.GenTextures(1, &gls.font_tex);
    gls.BindTexture(GL_TEXTURE_2D, gls.font_tex);
    gls.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gls.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, FONT_W, FONT_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas);
    gls.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    gls.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return 1;
}

#define VW 960.0f
#define VH 600.0f

static void draw_quad(GLuint tex, float x, float y, float w, float h,
                      float u0, float v0, float u1, float v1, uint32_t rgba) {
    float x0 = (x / VW) * 2.0f - 1.0f, x1 = ((x + w) / VW) * 2.0f - 1.0f;
    float y0 = 1.0f - (y / VH) * 2.0f, y1 = 1.0f - ((y + h) / VH) * 2.0f;
    float verts[24] = {
        x0, y0, u0, v0, x1, y0, u1, v0, x0, y1, u0, v1,
        x0, y1, u0, v1, x1, y0, u1, v0, x1, y1, u1, v1,
    };
    gls.UseProgram(gls.prog);
    gls.ActiveTexture(GL_TEXTURE0);
    gls.BindTexture(GL_TEXTURE_2D, tex ? tex : gls.white_tex);
    gls.Uniform1i(gls.u_tex, 0);
    gls.Uniform4f(gls.u_tint,
                  (float)((rgba >> 24) & 255u) / 255.0f,
                  (float)((rgba >> 16) & 255u) / 255.0f,
                  (float)((rgba >> 8) & 255u) / 255.0f,
                  (float)(rgba & 255u) / 255.0f);
    gls.BindVertexArray(gls.vao);
    gls.BindBuffer(GL_ARRAY_BUFFER, gls.vbo);
    gls.BufferData(GL_ARRAY_BUFFER, (GLsizeiptr)sizeof verts, verts, GL_STREAM_DRAW);
    gls.DrawArrays(GL_TRIANGLES, 0, 6);
}

static void draw_rect(float x, float y, float w, float h, uint32_t rgba) {
    draw_quad(0, x, y, w, h, 0, 0, 1, 1, rgba);
}

static void draw_frame(float x, float y, float w, float h, float t, uint32_t rgba) {
    draw_rect(x, y, w, t, rgba);
    draw_rect(x, y + h - t, w, t, rgba);
    draw_rect(x, y + t, t, h - 2.0f * t, rgba);
    draw_rect(x + w - t, y + t, t, h - 2.0f * t, rgba);
}

static int setup_code(unsigned char ch) {
    int code = toupper(ch);
    return code >= 32 && code < 128 && setup_glyph[code].width ? code : '?';
}

static int setup_advance(int code, int size) {
    int height = cap_height[size];
    return (setup_glyph[code].width * height + 12) / 24 + (size == FONT_TITLE ? 4 : 2);
}

static int text_width(const char *text, int size) {
    int width = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p)
        width += setup_advance(setup_code(*p), size);
    return width;
}

/* Each run is measured with the same advances used to draw it. Constrain long
 * paths and compiler messages to the control, leaving the labels at full size. */
static void text_run(float x, float y, float room, bool centered, int size,
                     uint32_t rgba, const char *text) {
    if (!text || !*text) return;
    int width = text_width(text, size);
    float scale = width > room ? room / width : 1.0f;
    if (centered) x -= width * scale * 0.5f;
    int h = cap_height[size], shadow = size == FONT_TITLE ? 3 : 2;
    int pen = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p) {
        int c = setup_code(*p);
        if (c != ' ') {
            int w = (setup_glyph[c].width * h + 23) / 24;
            float left = (float)(int)(x + pen * scale + 0.5f);
            float top = (float)(int)(y + 0.5f);
            float u = (float)((c % 16) * CELL_W + 1) / FONT_W;
            float v = (float)((size * 6 + c / 16 - 2) * CELL_H + 1) / FONT_H;
            float u1 = u + (float)w / FONT_W, v1 = v + (float)h / FONT_H;
            draw_quad(gls.font_tex, left + shadow, top + shadow, w * scale, h,
                      u, v, u1, v1, 0x000000F0u);
            draw_quad(gls.font_tex, left, top, w * scale, h, u, v, u1, v1, rgba);
        }
        pen += setup_advance(c, size);
    }
}

static void draw_text_center(float cx, float y, int size, uint32_t rgba, const char *text) {
    text_run(cx, y, 866, true, size, rgba, text);
}

/* ---- Setup State & Background Extraction/Build Worker --------------------------------------------- */

static char base_dir[1024];
enum { SOUND_OFF, SOUND_AUTO, SOUND_FILTER, SOUND_DISC };
enum { MOVIE_DISC, MOVIE_PORTABLE, MOVIE_HYBRID };
enum { MOVIE_PREVIEW, MOVIE_BUILD, MOVIE_FETCH };
static char game_dir[1100];
static char game_exe[1200];
static char marker_file[1200];
static char update_file[1200];
static char log_file[1200];

static struct {
    char disc_path[2048];
    SDL_AtomicInt dialog;
    SDL_AtomicInt selected;
    int scale;      /* 1 to 3 in setup, up to 8 in a saved options file */
    int msaa;       /* 0, 2, 4, 8 */
    int wide;       /* 1 = 16:9 */
    int refined;    /* presentation filters */
    int hd_sound;   /* host-only sound reconstruction */
    bool sound_pack;    /* optional private sounds-hd folder */
    bool hd_page;
    bool movie_page;
    int movie_mode, movie_recipe, movies[3], movie_job;
    Uint64 movie_id;
    SDL_AtomicInt movie_done, stopping, playing_intro;
    bool hd_ready;
    bool hd_art;
    bool hd_legacy_dir;
    SDL_AtomicInt hd_done;
    SDL_AtomicInt compiling;
    int enhanced;   /* 1 = online menu and extra fighters */
    int recomp;     /* 0 = prebuilt C player, 1 = optional local build */
    int auto_update;
    int configured; /* Check Now needs a saved disc and player. */
    int focus;
    Uint64 setup_started;
    SDL_AtomicInt busy;
    SDL_AtomicInt done_ok;
    SDL_AtomicInt done_err;
    SDL_AtomicInt progress; /* 0..100 */
    SDL_Mutex *mu;
    char status[256];
    char last_log[256];
} st = {
    .scale = 2,
    .msaa = 4,
    .wide = 1,
    .enhanced = 1,
};

static void set_status(int pct, const char *msg) {
    if (pct >= 0) SDL_SetAtomicInt(&st.progress, pct);
    SDL_LockMutex(st.mu);
    SDL_strlcpy(st.status, msg, sizeof st.status);
    SDL_UnlockMutex(st.mu);
}

static int file_exists(const char *p) {
    SDL_PathInfo info;
    return SDL_GetPathInfo(p, &info) && info.type == SDL_PATHTYPE_FILE;
}

/* Independent of disc setup. Closing --setup never rolls this choice back. */
static void toggle_updates(SDL_Window *win) {
    bool ok = false;
    if (st.auto_update) {
        ok = SDL_RemovePath(update_file);
    } else {
        SDL_IOStream *f = SDL_IOFromFile(update_file, "ab");
        if (f) ok = SDL_CloseIO(f);
    }
    st.auto_update = file_exists(update_file);
    if (!ok) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenMKGold",
                                 "Could not save update preferences. Check folder permissions.", win);
        return;
    }
    set_status(-1, st.auto_update
        ? "CHECKS ENABLED. YOU CHOOSE WHETHER TO INSTALL."
        : "UPDATE CHECKS DISABLED. SETTING SAVED.");
}

static void setup_output(const char *line) {
    SDL_LockMutex(st.mu);
    SDL_strlcpy(st.last_log, line, sizeof st.last_log);
    SDL_UnlockMutex(st.mu);
}

/* The recipe runner prints short, machine-readable milestones. Other
 * diagnostics stay in the local log, including any absolute paths. */
static void pack_progress(const char *line) {
    if (strncmp(line, "HD ", 3)) return;
    const char *message = line + 3;
    size_t digits = strspn(message, "0123456789");
    if (!digits || digits > 3 || message[digits] != ' ') return;
    int pct = SDL_atoi(message);
    if (pct > 100) return;
    set_status(5 + pct * 9 / 10, message + digits + 1);
}

#include "setup_movies.h"
#include "setup_install.h"

/* Drain the nonblocking stdout pipe while keeping the install window responsive.
 * The helper writes exactly one UTF-8 line (or nothing for a current release). */
enum update_result { UPDATE_ERROR, UPDATE_OK, UPDATE_SKIPPED, UPDATE_NO_PYTHON };
static enum update_result update_helper(const char *version, bool manual, char *out, size_t capacity) {
    setup_python py;
    if (!version && !manual) {
        SDL_PathInfo stamp;
        SDL_Time now;
        char path[1280];
        SDL_snprintf(path, sizeof path, "%s/last-update-check", game_dir);
        if (SDL_GetPathInfo(path, &stamp) && SDL_GetCurrentTime(&now) &&
            now >= stamp.modify_time && now - stamp.modify_time < INT64_C(86400000000000))
            return UPDATE_SKIPPED;
    }
    if (!discover_python(&py, NULL, NULL)) return UPDATE_NO_PYTHON;
    const char *python = py.exe;
    char tool[1200];
    snprintf(tool, sizeof tool, "%stools/update_gold.py", base_dir);
    const char *args[] = {python, "-I", "-B", tool, version ? "--install" : "--check",
                          version ? version : (manual ? "--force" : NULL), NULL};
    SDL_Process *proc = SDL_CreateProcess(args, true);
    if (!proc) return UPDATE_ERROR;
    SDL_IOStream *pipe_out = SDL_GetProcessOutput(proc);
    /* A progress window may own a second OpenGL context. Give the setup
     * window its own context back after Later, failure or cancellation. */
    SDL_GLContext previous = SDL_GL_GetCurrentContext();
    SDL_Window *parent = previous ? SDL_GL_GetCurrentWindow() : NULL;
    SDL_Window *win = NULL;
    SDL_Renderer *renderer = NULL;
    Uint64 start = SDL_GetTicks();
    bool exited = false, ok = pipe_out != NULL, skipped = false;
    int code = -1;
    size_t used = 0;
    while (ok) {
        char chunk[1024];
        size_t n = SDL_ReadIO(pipe_out, chunk, sizeof chunk);
        if (n) {
            if (n >= capacity - used || memchr(chunk, 0, n)) ok = false;
            else { memcpy(out + used, chunk, n); used += n; }
            continue;
        }
        if (SDL_GetIOStatus(pipe_out) == SDL_IO_STATUS_ERROR) { ok = false; break; }
        if (exited) break;
        exited = SDL_WaitProcess(proc, false, &code);
        if (exited) continue; /* drain any final bytes */
        Uint64 elapsed = SDL_GetTicks() - start;
        if (!version && elapsed >= 15000) { ok = false; break; }
        if (!win && (version || manual || elapsed >= 1200)) {
            win = SDL_CreateWindow(version ? "OpenMKGold - Installing update" :
                                             "OpenMKGold - Checking for updates", 620, 112, 0);
            if (win) renderer = SDL_CreateRenderer(win, NULL);
        }
        if (renderer) {
            SDL_SetRenderDrawColor(renderer, 30, 10, 16, 255);
            SDL_RenderClear(renderer);
            SDL_SetRenderScale(renderer, 1.5f, 1.5f);
            SDL_SetRenderDrawColor(renderer, 255, 210, 76, 255);
            SDL_RenderDebugTextFormat(renderer, 14, 18, "%s %s   %lus",
                                      version ? "Installing OpenMKGold" : "Checking for releases after",
                                      version ? version : MKG_VERSION, (unsigned long)(elapsed / 1000));
            SDL_SetRenderDrawColor(renderer, 238, 222, 200, 255);
            SDL_RenderDebugText(renderer, 14, 43, version ? (st.recomp ? "Updating and rebuilding your recomp."
                                                                              : "Verifying player and copying saves.") :
                                                          "Close to skip this check and play now.");
            SDL_RenderPresent(renderer);
        }
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                if (!version) { ok = false; skipped = true; }
                else if (win) SDL_MinimizeWindow(win);
            }
        }
        SDL_Delay(50);
    }
    if (!exited) SDL_KillProcess(proc, true);
    SDL_DestroyProcess(proc);
    if (renderer) SDL_DestroyRenderer(renderer);
    if (win) SDL_DestroyWindow(win);
    if (parent && SDL_GL_GetCurrentContext() != previous &&
        !SDL_GL_MakeCurrent(parent, previous)) ok = false;
    while (used && isspace((unsigned char)out[used - 1])) used--;
    out[used] = 0;
    if (skipped) return UPDATE_SKIPPED;
    return ok && code == 0 && !strpbrk(out, "\r\n") ? UPDATE_OK : UPDATE_ERROR;
}

static bool release_tag(const char *s) {
    if (*s++ != 'v') return false;
    for (int i = 0; i < 3; ++i) {
        if (i && *s++ != '.') return false;
        if (!isdigit((unsigned char)*s)) return false;
        while (isdigit((unsigned char)*s)) s++;
    }
    return !*s;
}

/* Switch only after the adjacent package has a configured player. Avoid
 * re-entering its launcher and performing another check on this launch. */
static bool use_updated_player(const char *root) {
    char folder[sizeof game_dir], exe[sizeof game_exe], marker[sizeof marker_file];
#ifdef _WIN32
    if (!(isalpha((unsigned char)root[0]) && root[1] == ':' &&
          (root[2] == '\\' || root[2] == '/')) && strncmp(root, "\\\\", 2)) return false;
#else
    if (root[0] != '/') return false;
#endif
    if (strlen(root) >= sizeof base_dir) return false;
    snprintf(folder, sizeof folder, "%s/game", root);
    snprintf(marker, sizeof marker, "%s/setup_complete.txt", folder);
    char *settings = SDL_LoadFile(marker, NULL);
    if (!settings) return false;
    bool recomp, enhanced;
    read_mode(settings, &recomp, &enhanced);
    SDL_free(settings);
    snprintf(exe, sizeof exe, "%s/%s", folder, player_name(recomp, enhanced));
    if (!file_exists(exe)) return false;
    st.recomp = recomp;
    st.enhanced = enhanced;
    SDL_strlcpy(game_dir, folder, sizeof game_dir);
    SDL_strlcpy(game_exe, exe, sizeof game_exe);
    return true;
}

static bool check_updates(bool manual) {
    const char *title = "OpenMKGold updates";
    char tag[48], root[sizeof base_dir], msg[1400];
    enum update_result result = update_helper(NULL, manual, tag, sizeof tag);
    if (result == UPDATE_SKIPPED) return false;
    if (result == UPDATE_NO_PYTHON) {
        if (!manual) return false;
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, title,
            "The optional updater needs Python 3.10 or newer.\n"
            "Check the Windows package or install Python on Linux or macOS.\n"
            "You can continue playing offline.", NULL);
        return false;
    }
    if (manual && result == UPDATE_OK && !strncmp(tag, "exists:", 7) && release_tag(tag + 7)) {
        snprintf(msg, sizeof msg, "The folder for OpenMKGold %s already exists.\n"
                 "Check the neighboring folder before updating.\nYour current installation is unchanged.", tag + 7);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title, msg, NULL);
        return false;
    }
    if (result != UPDATE_OK || (*tag && !release_tag(tag))) {
        if (manual) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, title,
            "Could not check for updates. Your current installation is unchanged.", NULL);
        return false;
    }
    if (!*tag) {
        if (manual) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title,
            "You have the latest stable release or a newer build.", NULL);
        return false;
    }
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Later"},
        {0, 1, "Install and play"}
    };
    snprintf(msg, sizeof msg,
        "OpenMKGold %s is available. You have %s.\n\n"
        "Install beside this folder and copy default VMU saves,\n"
        "standard control profiles and options.txt?\n"
        "Review custom paths before playing.\n"
        "Your current installation stays intact.\n\n"
        "Keep your original disc image available.\n%s",
        tag, MKG_VERSION, st.recomp ? "Your selected recomp will rebuild from your disc. Allow a few minutes."
                                    : "Your native player will be ready after verification.");
    const SDL_MessageBoxData box = {SDL_MESSAGEBOX_INFORMATION, NULL, title, msg, 2, buttons, NULL};
    int choice = 0;
    if (!SDL_ShowMessageBox(&box, &choice) || choice != 1) return false;
    if (update_helper(tag, false, root, sizeof root) != UPDATE_OK || !use_updated_player(root)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, title,
            "Could not prepare the new player.\nCheck your disc, folder permissions and available space.\n"
            "Your current installation is unchanged.", NULL);
        return false;
    }
    snprintf(msg, sizeof msg, "Starting OpenMKGold %s.\nFor future launches, open OpenMKGold in\n\n%s",
             tag, root);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title, msg, NULL);
    return true;
}

static void SDLCALL on_file_picked(void *user, const char *const *files, int filter) {
    (void)user;
    (void)filter;
    if (!files) set_status(0, "CANNOT OPEN FILE PICKER. TRY DRAGGING YOUR DISC HERE.");
    else if (files[0] && files[0][0]) {
        SDL_LockMutex(st.mu);
        st.last_log[0] = 0;
        bool ok = select_path(files[0]);
        SDL_strlcpy(st.status, ok ? (st.hd_page ? "DISC SELECTED. READY TO CHECK YOUR ORIGINAL FILES."
                                                : "DISC SELECTED. CHOOSE A PLAY BUTTON TO SAVE YOUR SETTINGS.")
                                  : "SELECT A .CHD OR .GDI DISC IMAGE WITH A SHORTER PATH.",
                    sizeof st.status);
        SDL_UnlockMutex(st.mu);
        SDL_SetAtomicInt(&st.progress, 0);
        SDL_SetAtomicInt(&st.done_err, !ok);
        if (ok) SDL_SetAtomicInt(&st.selected, 1);
    }
    SDL_SetAtomicInt(&st.dialog, 0);
}

static void launch_game_and_exit(int argc, char **argv, int skip_setup_flag) {
    char *args[64];
    int n = 0;
    args[n++] = game_exe;
    /* VMU cards use a common format. Quick states depend on the engine. */
    if (st.recomp) {
        args[n++] = "--states";
        args[n++] = st.enhanced ? "states-recomp-enhanced" : "states-recomp-original";
    }
    for (int i = 1; i < argc && n < 60; i++) {
        if (skip_setup_flag && strcmp(argv[i], "--setup") == 0) continue;
        if (strcmp(argv[i], "--check-updates") == 0) continue;
        args[n++] = argv[i];
    }
    args[n] = NULL;
#ifdef _WIN32
    /* SDL quotes each Windows argument, including paths with spaces. */
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_Process *player = NULL;
    if (props && SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args) &&
        SDL_SetStringProperty(props, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, game_dir)) {
        player = SDL_CreateProcessWithProperties(props);
    }
    SDL_DestroyProperties(props);
    if (!player) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Could not start OpenMKGold", SDL_GetError(), NULL);
        SDL_Quit();
        _exit(1);
    }
    SDL_DestroyProcess(player);
    SDL_Quit();
    _exit(0);
#else
    SDL_Quit();
    if (chdir(game_dir) != 0) {
        perror("chdir OpenMKGold");
        _exit(1);
    }
    execv(game_exe, args);
    perror("execv OpenMKGold-game");
    _exit(1);
#endif
}

static int SDLCALL setup_worker(void *userdata) {
    bool check_only = userdata != NULL;
    SDL_IOStream *log = SDL_CreateDirectory(game_dir) ? SDL_IOFromFile(log_file, "wb") : NULL;
    const char *failure = NULL;
    if (!log) {
        failure = "CANNOT WRITE GAME/SETUP.LOG. USE A WRITABLE RELEASE FOLDER.";
        setup_output(SDL_GetError());
    } else {
        SDL_IOprintf(log, "OpenMKGold %s - %s\nLocal diagnostics may include personal paths.\n",
                     MKG_VERSION, st.movie_page ? "HD cinematics" :
                     st.hd_page ? "HD packs" : check_only ? "Verify disc" : "One-time setup");
        if (check_only && st.movie_page && st.movie_job == MOVIE_FETCH)
            failure = prepare_movies(log, NULL, NULL);
        else failure = prepare_player(log, check_only);
        SDL_IOprintf(log, "\n%s\n", failure ? failure : "Complete.");
        if (!SDL_CloseIO(log) && !failure)
            failure = "CANNOT FINISH WRITING GAME/SETUP.LOG. CHECK DISK SPACE.";
    }
    if (failure) {
        set_status(0, failure);
        SDL_SetAtomicInt(&st.done_err, 1);
    } else if (check_only && st.movie_page) {
        if (SDL_GetAtomicInt(&st.stopping)) set_status(0, "STOPPED. COMPLETE MOVIES ARE KEPT FOR RESUME.");
        else if (st.movie_job == MOVIE_FETCH) set_status(100, "FFMPEG READY. BUILD AN INTRO TO TRY IT.");
        else if (st.movie_job == MOVIE_PREVIEW)
            set_status(100, "INTRO READY. BUILD THE SET OR CHOOSE PLAYBACK TO USE JUST THE INTRO.");
        else set_status(100, "46 MOVIES READY. RETURN TO SETUP AND CHOOSE PLAY TO SAVE.");
    } else if (check_only && st.hd_page) {
        set_status(100, "HD PACKS READY. CHOOSE PLAY TO SAVE YOUR SETTINGS.");
        setup_output("CHANGE PICTURE AND HD SOUND SEPARATELY AT ANY TIME IN SETUP.");
        SDL_SetAtomicInt(&st.hd_done, 1);
    } else if (check_only) {
        set_status(100, "US V1.006 DISC VERIFIED. READY TO PLAY.");
        setup_output("CHOOSE A PLAY BUTTON TO SAVE YOUR SETTINGS.");
    } else {
        set_status(100, "ONE-TIME SETUP COMPLETE! LAUNCHING OPENMKGOLD...");
        SDL_SetAtomicInt(&st.done_ok, 1);
    }
    if (check_only && st.movie_page) SDL_SetAtomicInt(&st.movie_done, 1);
    SDL_SetAtomicInt(&st.busy, 0);
    return failure != NULL;
}

static void start_setup(bool check_only) {
    if (SDL_GetAtomicInt(&st.busy) || SDL_GetAtomicInt(&st.dialog)) return;
    SDL_LockMutex(st.mu);
    bool have_disc = st.disc_path[0] != 0;
    st.last_log[0] = 0;
    SDL_UnlockMutex(st.mu);
    SDL_SetAtomicInt(&st.done_ok, 0);
    SDL_SetAtomicInt(&st.done_err, 0);
    if (!have_disc && !(st.movie_page && st.movie_job == MOVIE_FETCH)) {
        set_status(0, "CHOOSE YOUR US V1.006 DISC IMAGE FIRST.");
        return;
    }
    if (st.movie_page) {
        st.movie_id = SDL_GetTicksNS() ^ ((Uint64)SDL_rand_bits() << 32);
        SDL_SetAtomicInt(&st.stopping, 0);
    }
    st.setup_started = SDL_GetTicks();
    SDL_SetAtomicInt(&st.progress, 0);
    SDL_SetAtomicInt(&st.busy, 1);
    SDL_Thread *th = SDL_CreateThread(setup_worker, "mkg-setup", check_only ? &st : NULL);
    if (th) SDL_DetachThread(th);
    else {
        set_status(0, "CANNOT START SETUP WORKER. RESTART THE LAUNCHER.");
        SDL_SetAtomicInt(&st.done_err, 1);
        SDL_SetAtomicInt(&st.busy, 0);
    }
}

static void open_setup_text(bool guide) {
    char document[1200];
    SDL_snprintf(document, sizeof document, "%sdocs/cinematics.md", base_dir);
    const char *path = guide ? document : log_file;
    if (!file_exists(path)) {
        set_status(0, guide ? "MISSING DOCS/CINEMATICS.MD. CHECK THE RELEASE FOLDER."
                            : "VERIFY YOUR DISC TO CREATE A SETUP LOG.");
        return;
    }
#ifdef _WIN32
    char viewer[MAX_PATH + 16];
    UINT len = GetSystemDirectoryA(viewer, MAX_PATH);
    if (!len || len >= MAX_PATH) { set_status(0, "OPEN THE FILE IN A TEXT EDITOR."); return; }
    SDL_strlcat(viewer, "\\notepad.exe", sizeof viewer);
#elif defined(__APPLE__)
    const char *viewer = "/usr/bin/open";
#else
    const char *viewer = "xdg-open";
#endif
    const char *args[] = {viewer, path, NULL};
    SDL_Process *child = SDL_CreateProcess(args, false);
    if (child) SDL_DestroyProcess(child);
    else set_status(0, "OPEN THE FILE IN A TEXT EDITOR.");
}

static void draw_btn(float x, float y, float w, float h, const char *label, int focused, int primary) {
    uint32_t bg = primary ? (focused ? 0xB81E1EFFu : 0x861618FFu)
                          : (focused ? 0x44151AFFu : 0x22141CECu);
    uint32_t bd = focused ? 0xFF2828FFu : (primary ? 0xD88C38FFu : 0x6A4848FFu);
    draw_rect(x, y, w, h, bg);
    draw_frame(x, y, w, h, focused ? 2.5f : 1.5f, bd);
    text_run(x + w * 0.5f, y + (h - 16.0f) * 0.5f, w - 44, true, FONT_BUTTON,
                     focused ? 0xFFFFFFFFu : 0xFFF8EDFFu, label);
}

static bool init_paths(void) {
    const char *bp = SDL_GetBasePath();
    if (!bp || SDL_strlcpy(base_dir, bp, sizeof base_dir) >= sizeof base_dir) {
        return false;
    }
    snprintf(game_dir, sizeof game_dir, "%sgame", base_dir);
#ifdef _WIN32
    snprintf(game_exe, sizeof game_exe, "%s/OpenMKGold-game.exe", game_dir);
#else
    snprintf(game_exe, sizeof game_exe, "%s/OpenMKGold-game", game_dir);
#endif
    snprintf(marker_file, sizeof marker_file, "%s/setup_complete.txt", game_dir);
    snprintf(log_file, sizeof log_file, "%s/setup.log", game_dir);
    snprintf(update_file, sizeof update_file, "%sauto-update.txt", base_dir);
    st.auto_update = file_exists(update_file);
    read_movies();
    return true;
}

/* Tab follows reading order. The D-pad can also move within the Play grid. */
enum {
    BROWSE, VERIFY, SCALE, AA, WIDE, PICTURE, HD_SOUND, UPDATES, PACKS, LOG_BUTTON,
    NATIVE_ENHANCED, RECOMP_ENHANCED, NATIVE_CLASSIC, RECOMP_ORIGINAL,
    CHECK_NOW, BUILD_PACKS, BACK, CINEMATICS, RECIPE, PLAYBACK, GET_FFMPEG, GUIDE, PREVIEW, BUILD_MOVIES
};

/* Context help shares the idle footer. Verification and build messages
 * take priority, and changing focus never changes saved settings. */
static const char *setup_hint(int focus) {
    if (st.movie_page) {
        if (SDL_GetAtomicInt(&st.playing_intro)) return "HOLD SPACE OR THE BOTTOM FACE BUTTON TO COMPARE THE DISC PICTURE.";
        if (SDL_GetAtomicInt(&st.busy)) return "ESC OR B TO STOP. RESUME REUSES COMPLETED MOVIES.";
        switch (focus) {
        case PREVIEW: return "HOLD SPACE OR THE BOTTOM FACE BUTTON DURING THE INTRO TO SEE THE ORIGINAL.";
        case PLAYBACK: return "SELECT DISC TO DISABLE HD MOVIES. CHOOSE PLAY IN SETUP TO SAVE.";
        case GET_FFMPEG: return "OPTIONAL DOWNLOAD FROM PYPI. YOU CAN ALSO USE YOUR OWN FFMPEG.";
        case GUIDE: return "OPEN THE LOCAL MOVIE GUIDE FOR FFMPEG AND OPTIONAL RTX REQUIREMENTS.";
        case BUILD_MOVIES: return "BUILDS ONE AT A TIME. YOU CAN STOP AND RESUME LATER.";
        default: return "BUILT LOCALLY FROM YOUR DISC. ORIGINAL SOUND AND TIMING ARE KEPT.";
        }
    }
    if (st.hd_page) return focus == CINEMATICS ? "PREVIEW THE INTRO OR BUILD MOVIES. ART AND SOUND STAY AS THEY ARE."
                             : "ALLOW 350 MB FOR ART AND SOUND. BOTH BUILD OFFLINE.";
    switch (focus) {
    case PACKS: return "BUILD TEXTURES, SOUND AND OPTIONAL HD MOVIES FROM YOUR OWN DISC.";
    case UPDATES: return "CHECK ONCE A DAY. YOU DECIDE WHETHER TO INSTALL AN UPDATE.";
    case AA: return "TRY 4X MSAA FOR SMOOTHER EDGES. LOWER IT IF PLAY SLOWS DOWN.";
    case WIDE: return "16:9 WIDENS THE ARENA AND KEEPS THE SHAPE OF THE HUD.";
    case PICTURE: return st.hd_ready ? "HD PACK ADDS 2X AND 4X TEXTURES TO REFINED GRAPHICS."
                                   : "REFINED SMOOTHS TEXT, EFFECTS AND MOVIES. SEE HD PACKS FOR TEXTURES.";
    case HD_SOUND:
        if (st.hd_sound == SOUND_DISC) return "DISC PACK USES YOUR EXTRACTED RECORDINGS. ALL AUDIO PLAYS AT 48 KHZ.";
        if (st.sound_pack) return "LOCAL PACK USES YOUR FILES. FILTER ONLY SKIPS THEM. BOTH PLAY AT 48 KHZ.";
        if (st.hd_ready) return "DISC PACK USES LOCAL FILES. FILTER ONLY PROCESSES SOUND AT PLAY TIME.";
        return "ENABLE 48 KHZ STEREO FOR VOICES, EFFECTS, MUSIC AND MOVIES.";
    default: return "NATIVE IS READY TO PLAY  /  RECOMP BUILDS FROM YOUR DISC ON FIRST USE";
    }
}

static int selected_button(void) {
    return (st.enhanced ? NATIVE_ENHANCED : NATIVE_CLASSIC) + !!st.recomp;
}

static bool is_play(int id) {
    return id >= NATIVE_ENHANCED && id <= RECOMP_ORIGINAL;
}

static void select_mode(int id) {
    st.recomp = id == RECOMP_ENHANCED || id == RECOMP_ORIGINAL;
    st.enhanced = id == NATIVE_ENHANCED || id == RECOMP_ENHANCED;
}

static void play_selection(void) {
    if (is_play(st.focus)) select_mode(st.focus);
    start_setup(false);
}

static void packs_page(bool show) {
    st.hd_page = show;
    st.focus = show ? (*st.disc_path ? BUILD_PACKS : BROWSE) : PACKS;
    SDL_SetAtomicInt(&st.done_err, 0);
    st.last_log[0] = 0;
    if (show) {
        set_status(0, st.hd_ready ? "ART AND SOUND READY. CHANGE THEM INDIVIDUALLY IN SETUP."
                       : *st.disc_path ? "YOUR ORIGINAL DISC WILL BE CHECKED BEFORE EXTRACTION."
                                       : "SELECT YOUR US V1.006 DISC FOR ART, SOUND OR MOVIES.");
    } else {
        set_status(0, *st.disc_path ? "CHOOSE A PLAY BUTTON TO SAVE YOUR SETTINGS."
                                    : "SELECT YOUR US V1.006 DISC TO BEGIN.");
    }
}

static void movies_page(void) {
    st.hd_page = st.movie_page = true;
    count_movies();
    st.focus = PREVIEW;
    SDL_SetAtomicInt(&st.done_err, 0);
    st.last_log[0] = 0;
    set_status(0, "TRY THE INTRO FIRST. ALLOW 2 GB FREE FOR THE FULL SET.");
}

static void finish_movies(void) {
    if (SDL_GetAtomicInt(&st.stopping)) {
        char path[1280];
        cancel_path(path, sizeof path);
        SDL_RemovePath(path);
        SDL_SetAtomicInt(&st.stopping, 0);
        set_status(0, "STOPPED. COMPLETE MOVIES ARE KEPT FOR RESUME.");
    } else if (!SDL_GetAtomicInt(&st.done_err)) {
        if (st.movie_job == MOVIE_BUILD) st.movie_mode = st.movie_recipe;
        st.focus = st.movie_job == MOVIE_FETCH ? PREVIEW :
                   st.movie_job == MOVIE_BUILD ? BACK : BUILD_MOVIES;
    }
    count_movies();
}

static void run_movies(int job) {
    st.movie_job = job;
    start_setup(true);
}

static void get_movie_tools(SDL_Window *win) {
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Cancel"},
        {0, 1, "Download FFmpeg"}
    };
    const SDL_MessageBoxData box = {
        SDL_MESSAGEBOX_INFORMATION, win, "OpenMKGold - Get FFmpeg",
        "Download the FFmpeg tool from the imageio-ffmpeg package on PyPI?\n"
        "The download is up to 68 MB. Allow 320 MB of free space.\n\n"
        "Setup checks the file and keeps it in game/movie-tools-v1.\n"
        "Nothing is installed system-wide. No disc or game files are uploaded.\n\n"
        "Skip this if FFmpeg is on your PATH or set with MKG_FFMPEG.",
        2, buttons, NULL
    };
    int choice = 0;
    if (SDL_ShowMessageBox(&box, &choice) && choice == 1) run_movies(MOVIE_FETCH);
}

static void change_playback(int direction) {
    int p = st.movie_mode;
    do p = (p + 3 + direction) % 3; while (p && !st.movies[p]);
    st.movie_mode = p;
    SDL_SetAtomicInt(&st.done_err, 0);
    set_status(0, !p && !st.movies[MOVIE_PORTABLE] && !st.movies[MOVIE_HYBRID]
                  ? "PREVIEW THE INTRO OR BUILD MOVIES TO UNLOCK HD PLAYBACK."
                  : "RETURN TO SETUP AND CHOOSE PLAY TO SAVE. MISSING MOVIES USE THE DISC.");
}

static bool leave_page(void) {
    if (!st.hd_page) return false;
    if (st.movie_page) {
        st.movie_page = false;
        packs_page(true);
        st.focus = CINEMATICS;
        set_status(0, "BACK TO SETUP AND PLAY SAVES YOUR MOVIE CHOICE.");
        return true;
    }
    packs_page(false);
    return true;
}

/* Enable both on a successful explicit build. The player and settings
 * are committed only when the player chooses a Play button. */
static void finish_packs(void) {
    st.hd_ready = true;
    enable_disc_packs();
    st.hd_page = false;
    st.focus = selected_button();
}

/* If the installed files went missing, present usable choices. Do not
 * rewrite settings or silently select a different local recording pack. */
static bool missing_packs(void) {
    if (st.hd_ready || (!st.hd_art && st.hd_sound != SOUND_DISC)) return false;
    st.hd_art = false;
    if (st.hd_sound == SOUND_DISC) st.hd_sound = st.sound_pack ? SOUND_FILTER : SOUND_AUTO;
    return true;
}

static void change_sound(int direction) {
    int choices[4] = {SOUND_OFF};
    int n = 1;
    if (st.hd_ready) choices[n++] = SOUND_DISC;
    if (st.sound_pack || !st.hd_ready) choices[n++] = SOUND_AUTO;
    if (st.hd_ready || st.sound_pack) choices[n++] = SOUND_FILTER;
    for (int i = 0; i < n; ++i) {
        if (st.hd_sound == choices[i]) {
            st.hd_sound = choices[(i + n + direction) % n];
            return;
        }
    }
    st.hd_sound = SOUND_OFF;
}

static void activate(SDL_Window *win, int direction) {
    static const SDL_DialogFileFilter disc_filter[] = {{"Dreamcast disc image (.chd, .gdi)", "chd;gdi"}};
    switch (st.focus) {
    case BROWSE:
        SDL_SetAtomicInt(&st.dialog, 1);
        SDL_ShowOpenFileDialog(on_file_picked, NULL, win, disc_filter, 1, NULL, false);
        break;
    case VERIFY: start_setup(true); break;
    case SCALE: st.scale = st.scale > 3 ? 1 : (st.scale + direction + 2) % 3 + 1; break;
    case AA: {
        static const int ms[] = {0, 2, 4, 8};
        int idx = st.msaa == 8 ? 3 : st.msaa == 4 ? 2 : st.msaa == 2 ? 1 : 0;
        st.msaa = ms[(idx + direction + 4) % 4];
        break;
    }
    case WIDE: st.wide = !st.wide; break;
    case PICTURE: {
        int n = st.hd_ready ? 3 : 2;
        int next = ((st.hd_art ? 2 : st.refined) + direction + n) % n;
        st.refined = next != 0;
        st.hd_art = next == 2;
        break;
    }
    case HD_SOUND: change_sound(direction); break;
    case PACKS: packs_page(true); break;
    case BUILD_PACKS: start_setup(true); break;
    case BACK: leave_page(); break;
    case CINEMATICS: movies_page(); break;
    case RECIPE:
        st.movie_recipe = st.movie_recipe == MOVIE_PORTABLE ? MOVIE_HYBRID : MOVIE_PORTABLE;
        SDL_SetAtomicInt(&st.done_err, 0);
        set_status(0, st.movie_recipe == MOVIE_HYBRID
                      ? "RTX NEEDS LOCAL AI TOOLS AND BOTH MODELS. SEE THE MOVIE GUIDE."
                      : "PORTABLE USES THE CPU AND FFMPEG. NO AI MODELS NEEDED.");
        break;
    case PLAYBACK: change_playback(direction); break;
    case GET_FFMPEG: get_movie_tools(win); break;
    case GUIDE: open_setup_text(true); break;
    case PREVIEW: run_movies(MOVIE_PREVIEW); break;
    case BUILD_MOVIES: run_movies(MOVIE_BUILD); break;
    case UPDATES: toggle_updates(win); break;
    case LOG_BUTTON: open_setup_text(false); break;
    case NATIVE_ENHANCED: case NATIVE_CLASSIC:
    case RECOMP_ENHANCED: case RECOMP_ORIGINAL: play_selection(); break;
    case CHECK_NOW:
        if (st.configured && check_updates(true)) {
            set_status(100, "UPDATE READY. STARTING OPENMKGOLD...");
            SDL_SetAtomicInt(&st.done_ok, 1);
        }
        break;
    }
}

static void move_focus(int direction) {
    static const int primary[] = {
        LOG_BUTTON, BROWSE, VERIFY, CHECK_NOW, SCALE, AA, WIDE, PICTURE, HD_SOUND, UPDATES, PACKS,
        NATIVE_ENHANCED, RECOMP_ENHANCED, NATIVE_CLASSIC, RECOMP_ORIGINAL
    };
    static const int packs[] = {LOG_BUTTON, BROWSE, BACK, BUILD_PACKS, CINEMATICS};
    static const int movies[] = {LOG_BUTTON, BROWSE, BACK, RECIPE, PLAYBACK,
                                 GET_FFMPEG, GUIDE, PREVIEW, BUILD_MOVIES};
    const int *order = st.movie_page ? movies : st.hd_page ? packs : primary;
    const int count = st.movie_page ? (int)SDL_arraysize(movies) :
                      st.hd_page ? (int)SDL_arraysize(packs) : (int)SDL_arraysize(primary);
    for (int i = 0; i < count; ++i) {
        if (order[i] != st.focus) continue;
        int next = (i + count + direction) % count;
        if (order[next] == CHECK_NOW && !st.configured) next += direction;
        st.focus = order[next];
        return;
    }
}

static void vertical(int direction) {
    if (st.movie_page) {
        const int columns[2][4] = {{BROWSE, RECIPE, GET_FFMPEG, PREVIEW},
                                   {BACK, PLAYBACK, GUIDE, BUILD_MOVIES}};
        for (int col = 0; col < 2; ++col)
            for (int i = 0; i < 4; ++i)
                if (columns[col][i] == st.focus) {
                    int next = i + direction;
                    st.focus = next < 0 || next > 3 ? LOG_BUTTON : columns[col][next];
                    return;
                }
        st.focus = direction > 0 ? BROWSE : PREVIEW;
    } else if (is_play(st.focus)) {
        int next = st.focus + direction * 2;
        st.focus = is_play(next) ? next : (direction > 0 ? LOG_BUTTON :
                   st.focus == RECOMP_ENHANCED ? PACKS : UPDATES);
    } else if (st.focus == UPDATES && direction > 0) st.focus = NATIVE_ENHANCED;
    else if (st.focus == PACKS && direction > 0) st.focus = RECOMP_ENHANCED;
    else move_focus(direction);
}

static void horizontal(SDL_Window *win, int direction) {
    if (is_play(st.focus)) {
        st.focus = NATIVE_ENHANCED + ((st.focus - NATIVE_ENHANCED) ^ 1);
    } else if ((st.focus >= SCALE && st.focus <= UPDATES) || st.focus == RECIPE ||
               st.focus == PLAYBACK) activate(win, direction);
    else move_focus(direction);
}

static void draw_choice(int id, float x, float y, float w, const char *label, const char *value) {
    bool focus = st.focus == id;
    float split = w > 500 ? 364.0f : 198.0f;
    draw_rect(x, y, w, 36.0f, focus ? 0x3A1218FFu : 0x19121DFFu);
    draw_frame(x, y, w, 36.0f, focus ? 2.0f : 1.0f, focus ? 0xFF2828FFu : 0x564042FFu);
    text_run(x + 18, y + 11, split - 24, false, FONT_LABEL, 0xFFDA87FFu, label);
    text_run(x + (w + split) * 0.5f, y + 11, w - split - 20, true, FONT_LABEL,
             focus ? 0xFFFFFFFFu : 0xEEEAE6FFu, value);
}

static void draw_movies(void) {
    static const char *const values[] = {"< DISC >", "< PORTABLE >", "< RTX HYBRID >"};
    int count = st.movies[st.movie_recipe];
    bool hybrid = st.movie_recipe == MOVIE_HYBRID;
    bool busy = SDL_GetAtomicInt(&st.busy) != 0;
    bool preview = SDL_GetAtomicInt(&st.playing_intro) != 0;
    draw_btn(64, 176, 410, 44, "BROWSE DISC IMAGE", !busy && st.focus == BROWSE, 0);
    draw_btn(486, 176, 410, 44, busy && !preview ? "STOP AND KEEP PROGRESS" : "BACK TO HD PACKS",
             busy ? !preview : st.focus == BACK, 0);
    draw_choice(RECIPE, 64, 232, 410, "RECIPE", values[st.movie_recipe]);
    draw_choice(PLAYBACK, 486, 232, 410, "PLAYBACK", values[st.movie_mode]);
    draw_rect(64, 280, 832, 80, 0x1A101AFFu);
    draw_frame(64, 280, 832, 80, 1.5f, 0x805534FFu);
    char amount[40];
    SDL_snprintf(amount, sizeof amount, "%d / 46 LOCAL", count);
    text_run(86, 294, 532, false, FONT_LABEL, 0xFFDB76FFu, "960 X 720    /    4:3    /    30 FPS");
    text_run(766, 294, 220, true, FONT_LABEL, count ? 0xB8F8B8FFu : 0xF5EEE3FFu, amount);
    text_run(86, 330, 788, false, FONT_SMALL, 0xF5EEE3FFu,
             hybrid ? "NVIDIA RTX + REAL-ESRGAN   /   LOCAL AI TOOLS REQUIRED"
                    : "CPU + FFMPEG   /   CLEANER EDGES WITH THE ORIGINAL FRAME TIMING");
    draw_btn(64, 372, 410, 39, "GET FFMPEG", !busy && st.focus == GET_FFMPEG, 0);
    draw_btn(486, 372, 410, 39, "MOVIE GUIDE", !busy && st.focus == GUIDE, 0);
    if (!busy) {
        draw_btn(64, 429, 410, 54, "PREVIEW INTRO", st.focus == PREVIEW, 1);
        draw_btn(486, 429, 410, 54, count == 46 ? "CHECK AND USE ALL" : count ? "RESUME BUILD" : "BUILD ALL 46",
                 st.focus == BUILD_MOVIES, 1);
    }
}

static void draw_packs(void) {
    draw_btn(64, 176, 410, 44, "BROWSE DISC IMAGE", st.focus == BROWSE, 0);
    draw_btn(486, 176, 410, 44, "BACK TO SETUP", st.focus == BACK, 0);
    draw_rect(64, 236, 832, 172, 0x1A101AFFu);
    draw_frame(64, 236, 832, 172, 1.5f, 0x805534FFu);
    draw_rect(87, 261, 130, 1, 0xB88A46FFu);
    draw_rect(743, 261, 130, 1, 0xB88A46FFu);
    draw_text_center(480, 254, FONT_LABEL, 0xFFDB76FFu,
                     st.hd_ready ? "ART AND SOUND READY" : "FROM YOUR ORIGINAL DISC");
    static const char *const heading[] = {"2X / 4X ART", "48 KHZ SOUND", "MOVIES"};
    const char *const description[] = {
        "4X ARENAS AND PORTRAITS   /   2X FIGHTERS",
        "812 RECORDINGS FOR VOICES AND EFFECTS",
        st.movie_mode == MOVIE_PORTABLE ? "PLAYBACK   /   PORTABLE HD" :
        st.movie_mode == MOVIE_HYBRID ? "PLAYBACK   /   RTX HYBRID" :
        "PLAYBACK   /   DISC     -     TRY HD CINEMATICS"
    };
    for (int i = 0; i < 3; i++) {
        float y = 293 + 40.0f * i;
        if (i) draw_rect(88, y - 14, 784, 1, 0x432B2CFFu);
        text_run(94, y, 209, false, FONT_LABEL, 0xFFDA87FFu, heading[i]);
        text_run(322, y + 1, 550, false, FONT_SMALL, 0xF5EEE3FFu, description[i]);
    }
}

static void draw_options(void) {
    if (st.configured) {
        draw_btn(64, 176, 296, 44, "BROWSE DISC IMAGE", st.focus == BROWSE, 0);
        draw_btn(372, 176, 208, 44, "VERIFY DISC", st.focus == VERIFY, 0);
        draw_btn(592, 176, 304, 44, "CHECK FOR UPDATES", st.focus == CHECK_NOW, 0);
    } else {
        draw_btn(64, 176, 410, 44, "BROWSE DISC IMAGE", st.focus == BROWSE, 0);
        draw_btn(486, 176, 410, 44, "VERIFY DISC", st.focus == VERIFY, 0);
    }

    /* Setup Options */
    char opt_val[96];
    snprintf(opt_val, sizeof opt_val, "< %dX (%dX%d) >", st.scale,
             (st.wide ? 854 : 640) * st.scale, 480 * st.scale);
    const char *msaa_lbl = st.msaa == 0 ? "< OFF >" : st.msaa == 2 ? "< 2X MSAA >"
                         : st.msaa == 4 ? "< 4X MSAA >" : "< 8X MSAA >";
    draw_choice(SCALE, 64, 232, 832, "RESOLUTION SCALE", opt_val);
    draw_choice(AA, 64, 273, 410, "ANTI-ALIASING", msaa_lbl);
    draw_choice(WIDE, 486, 273, 410, "SCREEN", st.wide ? "< 16:9 WIDE >" : "< 4:3 CLASSIC >");
    draw_choice(PICTURE, 64, 314, 410, "PICTURE",
                st.hd_art ? "< HD PACK >" : st.refined ? "< REFINED >" : "< ORIGINAL >");
    draw_choice(HD_SOUND, 486, 314, 410, "HD SOUND",
                !st.hd_sound ? "< OFF >" : st.hd_sound == SOUND_DISC ? "< DISC PACK >" :
                st.hd_sound == SOUND_FILTER ? "< FILTER ONLY >" :
                st.sound_pack ? "< LOCAL PACK >" : "< ON (48 KHZ) >");
    draw_choice(UPDATES, 64, 355, 410, "UPDATES", st.auto_update ? "< ON (ASK) >" : "< OFF >");
    draw_btn(486, 355, 410, 36, st.hd_ready ? "HD PACKS  /  READY" : "BUILD HD PACKS",
             st.focus == PACKS, 0);
}

static int hit_test(float x, float y) {
    if (x < 64 || x > 896) return -1;
    if (y >= 120 && y < 164 && x >= 700) return LOG_BUTTON;
    if (st.hd_page) {
        int side = x < 474 ? 0 : x >= 486 ? 1 : -1;
        if (side < 0) return -1;
        if (y >= 176 && y < 220) return side ? BACK : BROWSE;
        if (st.movie_page) {
            if (y >= 232 && y < 268) return side ? PLAYBACK : RECIPE;
            if (y >= 372 && y < 411) return side ? GUIDE : GET_FFMPEG;
            if (y >= 429 && y < 483) return side ? BUILD_MOVIES : PREVIEW;
        } else if (y >= 429 && y < 483) return side ? CINEMATICS : BUILD_PACKS;
        return -1;
    }
    if (y >= 176 && y < 220) {
        if (st.configured) {
            if (x < 360) return BROWSE;
            if (x >= 372 && x < 580) return VERIFY;
            if (x >= 592) return CHECK_NOW;
        } else {
            if (x < 474) return BROWSE;
            if (x >= 486) return VERIFY;
        }
    } else if (y >= 232 && y < 396 && (int)(y - 232) % 41 < 36) {
        int row = (int)(y - 232) / 41;
        if (row == 0) return SCALE;
        if (row == 3) return x < 474 ? UPDATES : x >= 486 ? PACKS : -1;
        int id = row == 1 ? AA : PICTURE;
        return x < 474 ? id : x >= 486 ? id + 1 : -1;
    } else if (y >= 404 && y < 502 && (int)(y - 404) % 52 < 46) {
        int row = y < 456 ? NATIVE_ENHANCED : NATIVE_CLASSIC;
        if (x < 474) return row;
        if (x >= 486) return row + 1;
    }
    return -1;
}

int main(int argc, char **argv) {
    /* For migration and scripted setup. The same worker handles the GUI. */
    if (argc > 1 && !strcmp(argv[1], "--configure")) {
        if (argc < 3 || argc > 5) return 2;
        SDL_SetMainReady();
        if (!SDL_Init(0) || !init_paths()) return 2;
        restore_setup();
        if (!select_path(argv[2])) return 2;
        bool mode_set = false, packs = false;
        select_mode(NATIVE_ENHANCED);
        for (int i = 3; i < argc; i++) {
            if (!packs && (!strcmp(argv[i], "--hd-packs") || !strcmp(argv[i], "--hd-packs-v2"))) {
                /* The 1.3.0 updater checks the old directory and copies
                 * its settings verbatim. Give it v2 data at that location
                 * on a fresh install, never overwrite an existing pack. */
                packs = true;
                st.hd_legacy_dir = !strcmp(argv[i], "--hd-packs") && !file_exists(marker_file);
                enable_disc_packs();
            } else {
                if (mode_set) return 2;
                if (!strcmp(argv[i], "--classic")) select_mode(NATIVE_CLASSIC);
                else if (!strcmp(argv[i], "--recomp-enhanced")) select_mode(RECOMP_ENHANCED);
                else if (!strcmp(argv[i], "--recomp-original")) select_mode(RECOMP_ORIGINAL);
                else return 2;
                mode_set = true;
            }
        }
        st.mu = SDL_CreateMutex();
        if (!st.mu) return 2;
        int rc = setup_worker(NULL);
        if (rc) fprintf(stderr, "%s\n", st.status);
        SDL_DestroyMutex(st.mu);
        SDL_Quit();
        return rc;
    }
    const char *program = argc && argv[0] ? tool_basename(argv[0]) : "";
    int force_setup = !SDL_strcasecmp(program, "OpenMKGold-Setup.exe") ||
                      !strcmp(program, "OpenMKGold-Setup");
    int manual_check = 0, show_movies = 0;
    int screenshot_only = 0;
    int result = 0;
    const char *shot_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--setup") == 0) force_setup = 1;
        else if (strcmp(argv[i], "--check-updates") == 0) manual_check = 1;
        else if (!strcmp(argv[i], "--cinematics")) show_movies = 1;
        else if ((!strcmp(argv[i], "--setup-shot") || !strcmp(argv[i], "--setup-hd-shot") ||
                  !strcmp(argv[i], "--setup-movies-shot")) && i + 1 < argc) {
            st.movie_page = !strcmp(argv[i], "--setup-movies-shot");
            st.hd_page = st.movie_page || !strcmp(argv[i], "--setup-hd-shot");
            force_setup = 1;
            screenshot_only = 1;
            shot_path = argv[++i];
        }
    }

    if (show_movies) {
        force_setup = 1;
        st.hd_page = st.movie_page = true;
    }

    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "OpenMKGold Setup: SDL_Init failed: %s\n", SDL_GetError());
        if (!screenshot_only)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenMKGold Setup",
                                     "Cannot start the display. Check your video driver and try again.", NULL);
        return 1;
    }

    if (!init_paths()) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenMKGold",
                                 "Unable to resolve the installation folder.", NULL);
        SDL_Quit();
        return 1;
    }

    bool ready = restore_setup();
    st.configured = ready;
    if (!force_setup && ready) {
        if (manual_check || st.auto_update) check_updates(manual_check);
        launch_game_and_exit(argc, argv, 1);
    }

    st.sound_pack = has_sound_pack();
    st.hd_ready = have_disc_packs();
    st.mu = SDL_CreateMutex();
    if (!st.mu) { SDL_Quit(); return 1; }
    if (ready) st.focus = selected_button();
    SDL_strlcpy(st.status, ready ? "CHOOSE A PLAY BUTTON. OPENMKGOLD WILL REMEMBER YOUR CHOICE."
                  : st.disc_path[0] ? "DISC OR PLAYER UNAVAILABLE. CHECK THE PATH AND SAVE AGAIN."
                                    : "SELECT YOUR US V1.006 DISC TO BEGIN.",
                sizeof st.status);

    if (missing_packs() && ready)
        set_status(0, "HD PACKS INCOMPLETE. CHOOSE BUILD HD PACKS OR PLAY WITHOUT THEM.");
    if (st.movie_page) movies_page();
    else if (st.hd_page) packs_page(true);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_Window *win = SDL_CreateWindow("OpenMKGold - One-Time Disc Setup", (int)VW, (int)VH,
                                       SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | (screenshot_only ? SDL_WINDOW_HIDDEN : 0));
    SDL_GLContext gl = win ? SDL_GL_CreateContext(win) : NULL;
    if (!win || !gl || !init_renderer()) {
        fprintf(stderr, "OpenMKGold Setup: OpenGL 3.3 init failed: %s\n", SDL_GetError());
        if (!screenshot_only)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenMKGold Setup",
                "The setup window needs OpenGL 3.3. Check your graphics driver, then try again.", win);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(1);

    /* A connected pad can navigate the complete setup after choosing the image. */
    SDL_Gamepad *pad = NULL;
    int pad_count = 0;
    SDL_JoystickID *pads = SDL_GetGamepads(&pad_count);
    for (int i = 0; pads && i < pad_count && !pad; ++i) pad = SDL_OpenGamepad(pads[i]);
    SDL_free(pads);
    int running = 1;
    bool close_after_stop = false;
    unsigned frames = 0;
    while (running) {
        SDL_Event e;
        if (!SDL_GetAtomicInt(&st.busy) && SDL_CompareAndSwapAtomicInt(&st.hd_done, 1, 0))
            finish_packs();
        if (!SDL_GetAtomicInt(&st.busy) && SDL_CompareAndSwapAtomicInt(&st.movie_done, 1, 0)) {
            finish_movies();
            if (close_after_stop) break;
        }
        if (SDL_CompareAndSwapAtomicInt(&st.selected, 1, 0))
            st.focus = st.movie_page ? PREVIEW : st.hd_page ? BUILD_PACKS : selected_button();
        while (running && SDL_PollEvent(&e)) {
            if (screenshot_only) continue;
            if (e.type == SDL_EVENT_GAMEPAD_ADDED && !pad) pad = SDL_OpenGamepad(e.gdevice.which);
            if (e.type == SDL_EVENT_GAMEPAD_REMOVED && pad && SDL_GetGamepadID(pad) == e.gdevice.which) {
                SDL_CloseGamepad(pad);
                pad = NULL;
            }
            if (st.movie_page && SDL_GetAtomicInt(&st.busy)) {
                bool cancel = (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE) ||
                              (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
                               e.gbutton.button == SDL_GAMEPAD_BUTTON_EAST);
                if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
                    int w, h;
                    if (SDL_GetWindowSize(win, &w, &h) && w > 0 && h > 0)
                        cancel = hit_test(e.button.x * VW / w, e.button.y * VH / h) == BACK;
                }
                if (e.type == SDL_EVENT_QUIT) close_after_stop = true;
                if ((cancel || close_after_stop) && !SDL_GetAtomicInt(&st.stopping)) request_stop();
                continue;
            }
            if (SDL_GetAtomicInt(&st.busy) || SDL_GetAtomicInt(&st.dialog) ||
                SDL_GetAtomicInt(&st.movie_done) || SDL_GetAtomicInt(&st.hd_done) ||
                SDL_GetAtomicInt(&st.done_ok)) continue;
            if (e.type == SDL_EVENT_QUIT) { running = 0; break; }
            if (e.type == SDL_EVENT_DROP_FILE && e.drop.data) {
                const char *files[] = {e.drop.data, NULL};
                on_file_picked(NULL, files, 0);
            } else if (e.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
                switch (e.gbutton.button) {
                case SDL_GAMEPAD_BUTTON_DPAD_UP: vertical(-1); break;
                case SDL_GAMEPAD_BUTTON_DPAD_DOWN: vertical(1); break;
                case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
                case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
                    horizontal(win, e.gbutton.button == SDL_GAMEPAD_BUTTON_DPAD_LEFT ? -1 : 1);
                    break;
                case SDL_GAMEPAD_BUTTON_SOUTH: activate(win, 1); break;
                case SDL_GAMEPAD_BUTTON_START:
                    if (st.hd_page) activate(win, 1);
                    else play_selection();
                    break;
                case SDL_GAMEPAD_BUTTON_EAST: running = leave_page(); break;
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                SDL_Scancode sc = e.key.scancode;
                if (sc == SDL_SCANCODE_ESCAPE) { running = leave_page(); break; }
                if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_DOWN)
                    vertical(sc == SDL_SCANCODE_UP ? -1 : 1);
                else if (sc == SDL_SCANCODE_TAB) move_focus((e.key.mod & SDL_KMOD_SHIFT) ? -1 : 1);
                else if (e.key.repeat) continue;
                else if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_RIGHT) {
                    horizontal(win, sc == SDL_SCANCODE_RIGHT ? 1 : -1);
                } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER ||
                           sc == SDL_SCANCODE_SPACE) activate(win, 1);
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
                int ww, wh;
                if (!SDL_GetWindowSize(win, &ww, &wh) || ww <= 0 || wh <= 0) continue;
                int target = hit_test(e.button.x * VW / ww, e.button.y * VH / wh);
                if (target >= 0) {
                    st.focus = target;
                    activate(win, 1);
                }
            }
        }

        int pw = 0, ph = 0;
        SDL_GetWindowSizeInPixels(win, &pw, &ph);
        gls.Viewport(0, 0, pw, ph);
        gls.Disable(GL_DEPTH_TEST);
        gls.Enable(GL_BLEND);
        gls.BlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        gls.ClearColor(0.05f, 0.03f, 0.06f, 1.0f);
        gls.Clear(GL_COLOR_BUFFER_BIT);

        /* Outer MK Gold obsidian & crimson/gold frame */
        draw_rect(20.0f, 18.0f, 920.0f, 564.0f, 0x120A12FFu);
        draw_frame(20.0f, 18.0f, 920.0f, 564.0f, 3.0f, 0xB81E1EFFu);
        draw_frame(25.0f, 23.0f, 910.0f, 554.0f, 1.5f, 0xD8A83EFFu);

        /* Top Banner */
        draw_rect(27.0f, 25.0f, 906.0f, 78.0f, 0x26080CFFu);
        draw_text_center(480.0f, 36.0f, FONT_TITLE, 0xFFDB76FFu, "MORTAL KOMBAT GOLD");
        draw_text_center(480.0f, 77.0f, FONT_SMALL, 0xF0E6D2FFu,
                         st.movie_page ? "OPENMKGOLD " MKG_VERSION "  /  HD CINEMATICS" :
                         st.hd_page ? "OPENMKGOLD " MKG_VERSION "  /  OPTIONAL HD PACKS"
                                    : "OPENMKGOLD " MKG_VERSION "  /  ONE-TIME DISC SETUP");

        /* Selected Disc Box */
        draw_rect(64.0f, 120.0f, 624.0f, 44.0f, 0x1A121EFFu);
        draw_frame(64.0f, 120.0f, 624.0f, 44.0f, 1.5f, 0x7A5E48FFu);
        text_run(82, 135, 80, false, FONT_LABEL, 0xE0BE70FFu, "DISC:");
        char disc_disp[2048];
        SDL_LockMutex(st.mu);
        bool has_disc = st.disc_path[0] != 0;
        SDL_strlcpy(disc_disp, has_disc ? tool_basename(st.disc_path) : "DROP YOUR .CHD OR .GDI HERE",
                    sizeof disc_disp);
        SDL_UnlockMutex(st.mu);
        if (strlen(disc_disp) > 64) {
            char trunc[72];
            snprintf(trunc, sizeof trunc, "...%s", disc_disp + strlen(disc_disp) - 61);
            text_run(168, 136, 502, false, FONT_SMALL, 0xF4F0E8FFu, trunc);
        } else {
            text_run(168, 136, 502, false, FONT_SMALL, has_disc ? 0xB8F8B8FFu : 0xD9CDBCFFu, disc_disp);
        }

        draw_btn(700, 120, 196, 44, "SETUP LOG", st.focus == LOG_BUTTON, 0);
        if (st.movie_page) draw_movies();
        else if (st.hd_page) draw_packs();
        else draw_options();

        /* Primary Action Button or Progress Bar */
        if (SDL_GetAtomicInt(&st.busy)) {
            int pct = SDL_GetAtomicInt(&st.progress);
            draw_rect(180.0f, 433.0f, 600.0f, 36.0f, 0x1A1018FFu);
            draw_frame(180.0f, 433.0f, 600.0f, 36.0f, 2.0f, 0xFFD24CFFu);
            char pb[64];
            if (SDL_GetAtomicInt(&st.compiling)) {
                /* Local compilation has no reliable percentage. Keep a visible
                 * heartbeat while the compiler is working on a large file. */
                Uint64 ms = SDL_GetTicks() - st.setup_started;
                int offset = (int)(ms % 4000) - 2000;
                draw_rect(184.0f + (float)SDL_abs(offset) * 0.232f, 437.0f, 128.0f, 28.0f, 0x941A1AFFu);
                snprintf(pb, sizeof pb, "BUILDING %s RECOMP   %02u:%02u",
                         st.enhanced ? "ENHANCED" : "ORIGINAL",
                         (unsigned)(ms / 60000), (unsigned)(ms / 1000 % 60));
            } else {
                draw_rect(184.0f, 437.0f, 592.0f * ((float)pct / 100.0f), 28.0f, 0xB81E1EFFu);
                const char *task = st.movie_page ? (st.movie_job == MOVIE_FETCH ? "FFMPEG" : "HD CINEMATICS") :
                                   st.hd_page ? "PREPARING HD PACKS" : "SETTING UP OPENMKGOLD";
                if (SDL_GetAtomicInt(&st.stopping)) SDL_strlcpy(pb, "STOPPING...", sizeof pb);
                else snprintf(pb, sizeof pb, "%s  %d%%", task, pct);
            }
            draw_text_center(480.0f, 444.0f, FONT_LABEL, 0xFFF4D0FFu, pb);
        } else if (st.hd_page && !st.movie_page) {
            draw_btn(64, 429, 410, 54, st.hd_ready ? "USE ART AND SOUND" : "BUILD ART AND SOUND",
                     st.focus == BUILD_PACKS, 1);
            draw_btn(486, 429, 410, 54, "HD CINEMATICS", st.focus == CINEMATICS, 0);
        } else if (!st.movie_page) {
            static const char *const play_labels[] = {
                "PLAY NATIVE ENHANCED PORT", "PLAY ENHANCED RECOMP",
                "PLAY NATIVE CLASSIC PORT", "PLAY ORIGINAL RECOMP"
            };
            for (int i = 0; i < 4; i++) {
                int id = NATIVE_ENHANCED + i;
                draw_btn(i % 2 ? 486 : 64, i / 2 ? 456 : 404, 410, 46,
                         play_labels[i], st.focus == id, selected_button() == id);
            }
        }

        /* Status & Log Strip */
        draw_rect(27.0f, 514.0f, 906.0f, 62.0f, 0x1A0B10FFu);
        char status_copy[256], log_copy[256];
        SDL_LockMutex(st.mu);
        SDL_strlcpy(status_copy, st.status, sizeof status_copy);
        SDL_strlcpy(log_copy, st.last_log, sizeof log_copy);
        SDL_UnlockMutex(st.mu);
        uint32_t scol = SDL_GetAtomicInt(&st.done_err) ? 0xFF6666FFu
                      : SDL_GetAtomicInt(&st.done_ok)  ? 0x80FF98FFu : 0xF0CE7EFFu;
        draw_text_center(480.0f, 524.0f, FONT_SMALL, scol, status_copy);
        if (log_copy[0]) {
            if (strlen(log_copy) > 84) log_copy[84] = 0;
            draw_text_center(480.0f, 548.0f, FONT_FINE, 0xB0A6A0FFu, log_copy);
        } else {
            draw_text_center(480.0f, 548.0f, FONT_FINE, 0xC8BDAAFFu, setup_hint(st.focus));
        }

        frames++;

        if (screenshot_only && frames >= 3 && shot_path) {
            typedef void (APIENTRY *read_px_fn)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
            read_px_fn rp = (read_px_fn)(void *)SDL_GL_GetProcAddress("glReadPixels");
            /* Pack RGB directly. The window can be scaled to a non-multiple of four. */
            size_t row = pw > 0 ? (size_t)pw * 3 : 0;
            uint8_t *rgb = row && ph > 0 ? SDL_calloc(ph, row) : NULL;
            bool ok = false;
            if (rgb && rp) {
                gls.PixelStorei(GL_PACK_ALIGNMENT, 1);
                rp(0, 0, pw, ph, GL_RGB, GL_UNSIGNED_BYTE, rgb);
                SDL_IOStream *pf = SDL_IOFromFile(shot_path, "wb");
                if (pf) {
                    ok = SDL_IOprintf(pf, "P6\n%d %d\n255\n", pw, ph) > 0;
                    for (int y = ph - 1; ok && y >= 0; y--)
                        ok = SDL_WriteIO(pf, rgb + (size_t)y * row, row) == row;
                    if (!SDL_CloseIO(pf)) ok = false;
                }
            }
            SDL_free(rgb);
            if (!ok) {
                fprintf(stderr, "Could not save the setup screenshot. %s\n", SDL_GetError());
                result = 1;
            }
            running = 0;
        }

        SDL_GL_SwapWindow(win);
        if (!SDL_GetAtomicInt(&st.busy) && SDL_GetAtomicInt(&st.done_ok)) {
            SDL_Delay(400);
            if (pad) SDL_CloseGamepad(pad);
            SDL_GL_DestroyContext(gl);
            SDL_DestroyWindow(win);
            launch_game_and_exit(argc, argv, 1);
        }
        SDL_Delay(16);
    }

    if (pad) SDL_CloseGamepad(pad);
    SDL_DestroyMutex(st.mu);
    SDL_GL_DestroyContext(gl);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return result;
}
