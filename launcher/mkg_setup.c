/* OpenMKGold: Original One-Time Asset Setup GUI & Seamless Game Launcher.
 *
 * Clean-room native SDL3 + OpenGL 3.3 Core binary (zero retail game data or
 * recompiled SH-4 code shipped).
 *
 * Behavior:
 *   - On first launch (when game/OpenMKGold-game is not yet built/staged) or
 *     when invoked with --setup, opens an MK Gold-styled native GUI where the
 *     player selects their own Mortal Kombat Gold (US V1.006 / Redump Rev 1)
 *     disc image (.chd / .gdi), optical drive, or extracted tracks folder
 *     (via native file/folder picker or drag-and-drop), configures HD scale,
 *     MSAA, 16:9 widescreen, and enhanced Online Menu / Hidden Roster options,
 *     and runs the one-time asset extraction & local build automatically.
 *   - Subsequent launches skip setup. Release checks require an opt-in or
 *     --check-updates. Installing a release always requires confirmation.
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
#include <direct.h>
#include <process.h>
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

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
static char game_dir[1100];
static char game_exe[1200];
static char marker_file[1200];
static char update_file[1200];

static struct {
    char disc_path[2048];
    int scale;      /* 1, 2, 3 */
    int msaa;       /* 0, 2, 4, 8 */
    int wide;       /* 1 = 16:9 */
    int enhanced;   /* 1 = Online Menu + Hidden Roster */
    int auto_update;
    int focus;      /* 0..7 */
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

static int dir_exists(const char *p) {
    SDL_PathInfo info;
    return SDL_GetPathInfo(p, &info) && info.type == SDL_PATHTYPE_DIRECTORY;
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
        ? "SAVED. CHECKS FOR NEWER RELEASES ONLY. NO REBUILD NEEDED."
        : "CHECKS DISABLED. SAVED NOW - NO REBUILD NEEDED.");
}

/* Drain the nonblocking stdout pipe while keeping the install window responsive.
 * The helper writes exactly one UTF-8 line (or nothing for a current release). */
enum update_result { UPDATE_ERROR, UPDATE_OK, UPDATE_SKIPPED };
static enum update_result update_helper(const char *version, bool manual, char *out, size_t capacity) {
#ifdef _WIN32
    const char *python = "python";
#else
    const char *python = "python3";
#endif
    char tool[1200];
    snprintf(tool, sizeof tool, "%stools/update_gold.py", base_dir);
    const char *args[] = {python, "-I", "-B", tool, version ? "--install" : "--check",
                          version ? version : (manual ? "--force" : NULL), NULL};
    SDL_Process *proc = SDL_CreateProcess(args, true);
    if (!proc) return UPDATE_ERROR;
    SDL_IOStream *pipe_out = SDL_GetProcessOutput(proc);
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
            SDL_RenderDebugText(renderer, 14, 43, version ? "Keep this window open during the local build." :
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
    const char *name = "OpenMKGold-game.exe";
#else
    if (root[0] != '/') return false;
    const char *name = "OpenMKGold-game";
#endif
    if (strlen(root) >= sizeof base_dir) return false;
    snprintf(folder, sizeof folder, "%s/game", root);
    snprintf(exe, sizeof exe, "%s/%s", folder, name);
    snprintf(marker, sizeof marker, "%s/setup_complete.txt", folder);
    if (!file_exists(exe) || !file_exists(marker)) return false;
    SDL_strlcpy(game_dir, folder, sizeof game_dir);
    SDL_strlcpy(game_exe, exe, sizeof game_exe);
    return true;
}

static void check_updates(bool manual) {
    const char *title = "OpenMKGold updates";
    char tag[48], root[sizeof base_dir], msg[1400];
    enum update_result result = update_helper(NULL, manual, tag, sizeof tag);
    if (result == UPDATE_SKIPPED) return;
    if (manual && result == UPDATE_OK && !strncmp(tag, "exists:", 7) && release_tag(tag + 7)) {
        snprintf(msg, sizeof msg, "The folder for OpenMKGold %s already exists.\n"
                 "Check the neighboring folder before updating.\nStarting the current game.", tag + 7);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title, msg, NULL);
        return;
    }
    if (result != UPDATE_OK || (*tag && !release_tag(tag))) {
        if (manual) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, title,
            "Could not check for updates. Starting the current game.", NULL);
        return;
    }
    if (!*tag) {
        if (manual) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title,
            "No newer release is available. Starting the current game.", NULL);
        return;
    }
    const SDL_MessageBoxButtonData buttons[] = {
        {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, "Play current"},
        {0, 1, "Install and play"}
    };
    snprintf(msg, sizeof msg,
        "OpenMKGold %s is available. You have %s.\n\n"
        "Install beside this folder and copy default VMU saves,\n"
        "standard control profiles and options.txt?\n"
        "Review custom paths before playing.\n"
        "Your current installation stays intact.\n\n"
        "Keep your original disc image available.\nRebuilding locally can take several minutes.",
        tag, MKG_VERSION);
    const SDL_MessageBoxData box = {SDL_MESSAGEBOX_INFORMATION, NULL, title, msg, 2, buttons, NULL};
    int choice = 0;
    if (!SDL_ShowMessageBox(&box, &choice) || choice != 1) return;
    if (update_helper(tag, false, root, sizeof root) != UPDATE_OK || !use_updated_player(root)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, title,
            "Could not prepare the new player.\nCheck your disc, compiler and available space.\n"
            "Starting the current game.", NULL);
        return;
    }
    snprintf(msg, sizeof msg, "Starting OpenMKGold %s.\nFor future launches, open OpenMKGold in\n\n%s",
             tag, root);
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, title, msg, NULL);
}

static void SDLCALL on_file_picked(void *user, const char *const *files, int filter) {
    (void)user; (void)filter;
    if (files && files[0] && files[0][0]) {
        SDL_LockMutex(st.mu);
        SDL_strlcpy(st.disc_path, files[0], sizeof st.disc_path);
        SDL_strlcpy(st.status, "DISC SELECTED! CLICK EXTRACT & COMPLETE SETUP TO CONTINUE.", sizeof st.status);
        SDL_UnlockMutex(st.mu);
    }
}

static void launch_game_and_exit(int argc, char **argv, int skip_setup_flag) {
    char *args[64];
    int n = 0;
    args[n++] = game_exe;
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

static void shell_quote(const char *in, char *out, size_t cap) {
    size_t j = 0;
    if (j + 1 < cap) out[j++] = '"';
    for (size_t i = 0; in[i] && j + 3 < cap; i++) {
        if (in[i] == '"') {
            out[j++] = '\\';
            out[j++] = '"';
        } else {
            out[j++] = in[i];
        }
    }
    if (j + 2 <= cap) { out[j++] = '"'; out[j] = 0; }
}

static int SDLCALL setup_worker(void *userdata) {
    (void)userdata;
    char disc[2048];
    SDL_LockMutex(st.mu);
    SDL_strlcpy(disc, st.disc_path, sizeof disc);
    SDL_UnlockMutex(st.mu);

    set_status(15, "VERIFYING DISC & EXTRACTING 1ST_READ.BIN...");

    char tool[1200], sdl_dir[1200];
    snprintf(tool, sizeof tool, "%stools/build_gold.py", base_dir);
    snprintf(sdl_dir, sizeof sdl_dir, "%ssdl3", base_dir);

    char q_tool[2400], q_disc[2400], q_out[2400], q_sdl[2400];
    shell_quote(tool, q_tool, sizeof q_tool);
    shell_quote(disc, q_disc, sizeof q_disc);
    shell_quote(game_dir, q_out, sizeof q_out);
    shell_quote(sdl_dir, q_sdl, sizeof q_sdl);

    char cmd[8192];
#ifdef _WIN32
    const char *py = "python";
#else
    const char *py = "python3";
#endif
    int off = snprintf(cmd, sizeof cmd, "%s -B %s %s --out %s --scale %d --msaa %d",
                       py, q_tool, q_disc, q_out, st.scale, st.msaa);
    if (st.wide && off > 0 && (size_t)off < sizeof cmd)
        off += snprintf(cmd + off, sizeof cmd - (size_t)off, " --wide");
    if (!st.enhanced && off > 0 && (size_t)off < sizeof cmd)
        off += snprintf(cmd + off, sizeof cmd - (size_t)off, " --no-enhancements");
    if (dir_exists(sdl_dir) && off > 0 && (size_t)off < sizeof cmd)
        off += snprintf(cmd + off, sizeof cmd - (size_t)off, " --sdl %s", q_sdl);
#ifdef _WIN32
    if (off > 0 && (size_t)off < sizeof cmd)
        off += snprintf(cmd + off, sizeof cmd - (size_t)off, " --gui");
#endif
    if (off > 0 && (size_t)off < sizeof cmd)
        snprintf(cmd + off, sizeof cmd - (size_t)off, " 2>&1");

    set_status(35, "EXTRACTING ASSETS & BUILDING NATIVE OPENMKGOLD (ONE-TIME STEP)...");
#ifdef _WIN32
    FILE *fp = _popen(cmd, "r");
#else
    FILE *fp = popen(cmd, "r");
#endif
    if (!fp) {
        set_status(0, "FAILED TO RUN PYTHON3 / BUILD_GOLD.PY - CHECK PYTHON & C COMPILER.");
        SDL_SetAtomicInt(&st.done_err, 1);
        SDL_SetAtomicInt(&st.busy, 0);
        return 1;
    }

    char line[512];
    int pct = 35;
    while (fgets(line, sizeof line, fp)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) line[--len] = 0;
        if (!len) continue;
        if (strstr(line, "Verified 1ST_READ.BIN")) pct = 50;
        else if (strstr(line, "Compiling")) pct = 70;
        else if (strstr(line, "Built:")) pct = 92;
        SDL_SetAtomicInt(&st.progress, pct);
        SDL_LockMutex(st.mu);
        SDL_strlcpy(st.last_log, line, sizeof st.last_log);
        SDL_UnlockMutex(st.mu);
    }
#ifdef _WIN32
    int rc = _pclose(fp);
#else
    int status = pclose(fp);
    int rc = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
#endif
    if (rc != 0) {
        set_status(0, "SETUP FAILED - SEE LOG LINE BELOW (NEED US V1.006 DISC, PYTHON3 & GCC/CLANG).");
        SDL_SetAtomicInt(&st.done_err, 1);
        SDL_SetAtomicInt(&st.busy, 0);
        return 1;
    }

    /* Stage built binary as OpenMKGold-game(.exe) beside game_dir & copy bundled SDL3 runtime. */
    char built_path[1200];
#ifdef _WIN32
    snprintf(built_path, sizeof built_path, "%s/OpenMKGold.exe", game_dir);
#else
    snprintf(built_path, sizeof built_path, "%s/OpenMKGold", game_dir);
#endif
    if (file_exists(built_path)) {
        SDL_RemovePath(game_exe);
        SDL_RenamePath(built_path, game_exe);
    }

    FILE *mf = fopen(marker_file, "w");
    if (mf) {
        fprintf(mf, "version=%s\ndisc=%s\nscale=%d\nmsaa=%d\nwide=%d\nenhanced=%d\n",
                MKG_VERSION, disc, st.scale, st.msaa, st.wide, st.enhanced);
        fclose(mf);
    }

    set_status(100, "ONE-TIME SETUP COMPLETE! LAUNCHING OPENMKGOLD...");
    SDL_SetAtomicInt(&st.done_ok, 1);
    SDL_SetAtomicInt(&st.busy, 0);
    return 0;
}

static void start_setup_build(SDL_Window *win) {
    if (SDL_GetAtomicInt(&st.busy)) return;
    SDL_LockMutex(st.mu);
    int have_disc = st.disc_path[0] != 0;
    SDL_UnlockMutex(st.mu);
    if (!have_disc) {
        set_status(0, "PLEASE SELECT YOUR MORTAL KOMBAT GOLD (US V1.006) DISC OR IMAGE FIRST.");
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_WARNING, "OpenMKGold Setup",
                                 "Select your Mortal Kombat Gold (US V1.006) .chd, .gdi, or disc folder first.", win);
        return;
    }
    SDL_SetAtomicInt(&st.done_ok, 0);
    SDL_SetAtomicInt(&st.done_err, 0);
    SDL_SetAtomicInt(&st.busy, 1);
    SDL_Thread *th = SDL_CreateThread(setup_worker, "mkg-setup", NULL);
    if (th) SDL_DetachThread(th);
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

int main(int argc, char **argv) {
    int force_setup = 0;
    int manual_check = 0;
    int screenshot_only = 0;
    const char *shot_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--setup") == 0) force_setup = 1;
        else if (strcmp(argv[i], "--check-updates") == 0) manual_check = 1;
        else if (strcmp(argv[i], "--setup-shot") == 0 && i + 1 < argc) {
            force_setup = 1;
            screenshot_only = 1;
            shot_path = argv[++i];
        }
    }

    SDL_SetMainReady();
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        fprintf(stderr, "OpenMKGold Setup: SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    const char *bp = SDL_GetBasePath();
    if (!bp || SDL_strlcpy(base_dir, bp, sizeof base_dir) >= sizeof base_dir) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "OpenMKGold",
                                 "Unable to resolve the installation folder.", NULL);
        SDL_Quit();
        return 1;
    }
    snprintf(game_dir, sizeof game_dir, "%sgame", base_dir);
#ifdef _WIN32
    snprintf(game_exe, sizeof game_exe, "%s/OpenMKGold-game.exe", game_dir);
#else
    snprintf(game_exe, sizeof game_exe, "%s/OpenMKGold-game", game_dir);
#endif
    snprintf(marker_file, sizeof marker_file, "%s/setup_complete.txt", game_dir);
    snprintf(update_file, sizeof update_file, "%sauto-update.txt", base_dir);
    st.auto_update = file_exists(update_file);

    /* Subsequent launches: skip setup GUI and boot straight into Mortal Kombat Gold! */
    if (!force_setup && file_exists(marker_file) && file_exists(game_exe)) {
        if (manual_check || st.auto_update) check_updates(manual_check);
        launch_game_and_exit(argc, argv, 1);
    }

    st.mu = SDL_CreateMutex();
    SDL_strlcpy(st.status, "CHOOSE YOUR MORTAL KOMBAT GOLD DISC TO BEGIN",
                sizeof st.status);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_Window *win = SDL_CreateWindow("OpenMKGold - One-Time Asset Setup", (int)VW, (int)VH,
                                       SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl = win ? SDL_GL_CreateContext(win) : NULL;
    if (!win || !gl || !init_renderer()) {
        fprintf(stderr, "OpenMKGold Setup: OpenGL 3.3 init failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(1);

    static const SDL_DialogFileFilter disc_filters[] = {
        {"Dreamcast Disc Images (.chd, .gdi)", "chd;gdi"},
        {"All Files", "*"}
    };

    int running = 1;
    unsigned frames = 0;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = 0;
            } else if (e.type == SDL_EVENT_DROP_FILE && e.drop.data) {
                SDL_LockMutex(st.mu);
                SDL_strlcpy(st.disc_path, e.drop.data, sizeof st.disc_path);
                SDL_strlcpy(st.status, "DISC DROPPED! CLICK EXTRACT & COMPLETE SETUP TO CONTINUE.", sizeof st.status);
                SDL_UnlockMutex(st.mu);
            } else if (e.type == SDL_EVENT_KEY_DOWN && !SDL_GetAtomicInt(&st.busy)) {
                SDL_Scancode sc = e.key.scancode;
                if (sc == SDL_SCANCODE_ESCAPE) running = 0;
                else if (sc == SDL_SCANCODE_UP) st.focus = (st.focus > 0) ? st.focus - 1 : 7;
                else if (sc == SDL_SCANCODE_DOWN) st.focus = (st.focus < 7) ? st.focus + 1 : 0;
                else if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_RIGHT) {
                    int d = (sc == SDL_SCANCODE_RIGHT) ? 1 : -1;
                    if (st.focus == 2) { st.scale += d; if (st.scale < 1) st.scale = 3; if (st.scale > 3) st.scale = 1; }
                    else if (st.focus == 3) {
                        static const int ms[4] = {0, 2, 4, 8};
                        int idx = (st.msaa == 8) ? 3 : (st.msaa == 4 ? 2 : (st.msaa == 2 ? 1 : 0));
                        st.msaa = ms[(idx + (d > 0 ? 1 : 3)) % 4];
                    }
                    else if (st.focus == 4) st.wide = !st.wide;
                    else if (st.focus == 5) st.enhanced = !st.enhanced;
                    else if (st.focus == 6 && !e.key.repeat) toggle_updates(win);
                } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE) {
                    if (st.focus == 0) SDL_ShowOpenFileDialog(on_file_picked, NULL, win, disc_filters, 2, NULL, false);
                    else if (st.focus == 1) SDL_ShowOpenFolderDialog(on_file_picked, NULL, win, NULL, false);
                    else if (st.focus == 2) st.scale = (st.scale % 3) + 1;
                    else if (st.focus == 3) st.msaa = (st.msaa == 0 ? 2 : st.msaa == 2 ? 4 : st.msaa == 4 ? 8 : 0);
                    else if (st.focus == 4) st.wide = !st.wide;
                    else if (st.focus == 5) st.enhanced = !st.enhanced;
                    else if (st.focus == 6 && !e.key.repeat) toggle_updates(win);
                    else if (st.focus == 7) start_setup_build(win);
                }
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == 1 && !SDL_GetAtomicInt(&st.busy)) {
                int ww = 0, wh = 0;
                SDL_GetWindowSize(win, &ww, &wh);
                float mx = ww > 0 ? e.button.x * (VW / (float)ww) : 0.0f;
                float my = wh > 0 ? e.button.y * (VH / (float)wh) : 0.0f;
                if (my >= 176.0f && my <= 220.0f) {
                    if (mx >= 64.0f && mx <= 470.0f) {
                        st.focus = 0;
                        SDL_ShowOpenFileDialog(on_file_picked, NULL, win, disc_filters, 2, NULL, false);
                    } else if (mx >= 490.0f && mx <= 896.0f) {
                        st.focus = 1;
                        SDL_ShowOpenFolderDialog(on_file_picked, NULL, win, NULL, false);
                    }
                } else if (mx >= 64.0f && mx <= 896.0f && my >= 232.0f && my < 437.0f) {
                    int row = (int)(my - 232.0f) / 41;
                    if ((int)(my - 232.0f) % 41 >= 36) continue;
                    st.focus = 2 + row;
                    if (row == 0) st.scale = (st.scale % 3) + 1;
                    else if (row == 1) st.msaa = (st.msaa == 0 ? 2 : st.msaa == 2 ? 4 : st.msaa == 4 ? 8 : 0);
                    else if (row == 2) st.wide = !st.wide;
                    else if (row == 3) st.enhanced = !st.enhanced;
                    else toggle_updates(win);
                } else if (my >= 448.0f && my <= 502.0f && mx >= 180.0f && mx <= 780.0f) {
                    st.focus = 7;
                    start_setup_build(win);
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
        draw_text_center(480.0f, 77.0f, FONT_SMALL, 0xF0E6D2FFu, "OPENMKGOLD  /  ONE-TIME DISC SETUP");

        /* Selected Disc Box */
        draw_rect(64.0f, 120.0f, 832.0f, 44.0f, 0x1A121EFFu);
        draw_frame(64.0f, 120.0f, 832.0f, 44.0f, 1.5f, 0x7A5E48FFu);
        text_run(82, 135, 80, false, FONT_LABEL, 0xE0BE70FFu, "DISC:");
        char disc_disp[2048];
        SDL_LockMutex(st.mu);
        SDL_strlcpy(disc_disp, st.disc_path[0] ? st.disc_path : "DROP A .CHD, .GDI OR DISC FOLDER HERE",
                    sizeof disc_disp);
        SDL_UnlockMutex(st.mu);
        if (strlen(disc_disp) > 64) {
            char trunc[72];
            snprintf(trunc, sizeof trunc, "...%s", disc_disp + strlen(disc_disp) - 61);
            text_run(168, 136, 706, false, FONT_SMALL, 0xF4F0E8FFu, trunc);
        } else {
            text_run(168, 136, 706, false, FONT_SMALL, st.disc_path[0] ? 0xB8F8B8FFu : 0xD9CDBCFFu, disc_disp);
        }

        /* Browse Buttons */
        draw_btn(64.0f, 176.0f, 406.0f, 44.0f, "BROWSE DISC IMAGE (.CHD / .GDI)", st.focus == 0, 0);
        draw_btn(490.0f, 176.0f, 406.0f, 44.0f, "BROWSE DISC DRIVE / FOLDER", st.focus == 1, 0);

        /* Setup Options */
        char opt_val[96];
        snprintf(opt_val, sizeof opt_val, "< %dX (%s) >", st.scale,
                 st.scale == 1 ? (st.wide ? "854X480" : "640X480")
                 : st.scale == 2 ? (st.wide ? "1708X960" : "1280X960")
                                 : (st.wide ? "2562X1440" : "1920X1440"));
        const char *msaa_lbl = st.msaa == 0 ? "< OFF >" : st.msaa == 2 ? "< 2X MSAA >"
                             : st.msaa == 4 ? "< 4X MSAA (RECOMMENDED) >" : "< 8X MSAA >";
        const char *opt_labels[5] = {
            "RESOLUTION SCALE", "ANTI-ALIASING", "16:9 WIDESCREEN", "ONLINE & EXTRA FIGHTERS",
            "AUTO UPDATE CHECKS"
        };
        const char *opt_vals[5] = {
            opt_val, msaa_lbl,
            st.wide ? "< ON (UNSTRETCHED 2D HUD) >" : "< OFF (CLASSIC 4:3) >",
            st.enhanced ? "< ON (ENHANCED) >" : "< OFF (CLASSIC 1999) >",
            st.auto_update ? "< ON (ASK BEFORE INSTALLING) >" : "< OFF >"
        };
        for (int i = 0; i < 5; i++) {
            float ry = 232.0f + (float)i * 41.0f;
            int foc = (st.focus == i + 2);
            draw_rect(64.0f, ry, 832.0f, 36.0f, foc ? 0x3A1218FFu : 0x19121DFFu);
            draw_frame(64.0f, ry, 832.0f, 36.0f, foc ? 2.0f : 1.0f, foc ? 0xFF2828FFu : 0x564042FFu);
            text_run(82, ry + 11, 348, false, FONT_LABEL, 0xFFDA87FFu, opt_labels[i]);
            text_run(656, ry + 11, 428, true, FONT_LABEL, foc ? 0xFFFFFFFFu : 0xEEEAE6FFu, opt_vals[i]);
        }

        /* Primary Action Button or Progress Bar */
        if (SDL_GetAtomicInt(&st.busy)) {
            int pct = SDL_GetAtomicInt(&st.progress);
            draw_rect(180.0f, 452.0f, 600.0f, 36.0f, 0x1A1018FFu);
            draw_frame(180.0f, 452.0f, 600.0f, 36.0f, 2.0f, 0xFFD24CFFu);
            draw_rect(184.0f, 456.0f, 592.0f * ((float)pct / 100.0f), 28.0f, 0xB81E1EFFu);
            char pb[64];
            snprintf(pb, sizeof pb, "SETTING UP OPENMKGOLD... %d%%", pct);
            draw_text_center(480.0f, 463.0f, FONT_LABEL, 0xFFF4D0FFu, pb);
        } else {
            draw_btn(180.0f, 448.0f, 600.0f, 52.0f, "EXTRACT ASSETS & COMPLETE ONE-TIME SETUP", st.focus == 7, 1);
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
            draw_text_center(480.0f, 548.0f, FONT_FINE, 0xC8BDAAFFu,
                             "REQUIRES YOUR OWN US V1.006 DISC  /  NO GAME FILES INCLUDED");
        }

        SDL_GL_SwapWindow(win);
        frames++;

        if (screenshot_only && frames >= 3 && shot_path) {
            uint8_t *rgba = malloc((size_t)pw * (size_t)ph * 4u);
            if (rgba) {
                typedef void (APIENTRY *read_px_fn)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *);
                read_px_fn rp = (read_px_fn)(void *)SDL_GL_GetProcAddress("glReadPixels");
                if (rp) {
                    gls.PixelStorei(GL_PACK_ALIGNMENT, 1);
                    rp(0, 0, pw, ph, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
                    FILE *pf = fopen(shot_path, "wb");
                    if (pf) {
                        fprintf(pf, "P6\n%d %d\n255\n", pw, ph);
                        for (int y = ph - 1; y >= 0; y--) {
                            const uint8_t *row = rgba + (size_t)y * (size_t)pw * 4u;
                            for (int x = 0; x < pw; x++) fwrite(row + x * 4, 1, 3, pf);
                        }
                        fclose(pf);
                    }
                }
                free(rgba);
            }
            running = 0;
        }

        if (SDL_GetAtomicInt(&st.done_ok)) {
            SDL_Delay(600);
            SDL_DestroyWindow(win);
            launch_game_and_exit(argc, argv, 1);
        }
        SDL_Delay(16);
    }

    SDL_DestroyMutex(st.mu);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
