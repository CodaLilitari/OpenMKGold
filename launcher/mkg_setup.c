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
 *   - On every subsequent launch, skips setup and boots straight into the
 *     locally built OpenMKGold game binary with all arguments forwarded.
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

/* ---- Clean-room 5x7 ASCII font atlas -------------------------------------------------------------- */

static void glyph_rows(unsigned char ch, uint8_t rows[7]) {
    static const struct { unsigned char c; uint8_t r[7]; } font[] = {
        {' ', {0x00,0x00,0x00,0x00,0x00,0x00,0x00}},
        {'!', {0x04,0x04,0x04,0x04,0x04,0x00,0x04}},
        {'#', {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00}},
        {'%', {0x19,0x1A,0x04,0x04,0x0B,0x13,0x00}},
        {'&', {0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}},
        {'(', {0x02,0x04,0x08,0x08,0x08,0x04,0x02}},
        {')', {0x08,0x04,0x02,0x02,0x02,0x04,0x08}},
        {'+', {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}},
        {',', {0x00,0x00,0x00,0x00,0x00,0x04,0x08}},
        {'-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
        {'.', {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}},
        {'/', {0x01,0x02,0x04,0x04,0x08,0x10,0x00}},
        {'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}},
        {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
        {'2', {0x0E,0x11,0x01,0x06,0x08,0x10,0x1F}},
        {'3', {0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E}},
        {'4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}},
        {'5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
        {'6', {0x0E,0x10,0x1E,0x11,0x11,0x11,0x0E}},
        {'7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
        {'8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}},
        {'9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
        {':', {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}},
        {'<', {0x02,0x04,0x08,0x10,0x08,0x04,0x02}},
        {'=', {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}},
        {'>', {0x08,0x04,0x02,0x01,0x02,0x04,0x08}},
        {'?', {0x0E,0x11,0x02,0x04,0x04,0x00,0x04}},
        {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
        {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
        {'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
        {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
        {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
        {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}},
        {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
        {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
        {'J', {0x07,0x02,0x02,0x02,0x12,0x12,0x0C}},
        {'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11}},
        {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
        {'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}},
        {'N', {0x11,0x19,0x15,0x13,0x11,0x11,0x11}},
        {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
        {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
        {'Q', {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}},
        {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
        {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
        {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
        {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
        {'V', {0x11,0x11,0x11,0x11,0x0A,0x0A,0x04}},
        {'W', {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}},
        {'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
        {'Y', {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}},
        {'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}},
        {'[', {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}},
        {'\\',{0x10,0x08,0x04,0x04,0x02,0x01,0x00}},
        {']', {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}},
        {'_', {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}},
        {'|', {0x04,0x04,0x04,0x04,0x04,0x04,0x04}},
    };
    unsigned char u = (unsigned char)toupper(ch);
    for (size_t i = 0; i < sizeof font / sizeof font[0]; i++) {
        if (font[i].c == u) { memcpy(rows, font[i].r, 7); return; }
    }
    memset(rows, 0, 7);
}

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

    static uint32_t atlas[128 * 48];
    memset(atlas, 0, sizeof atlas);
    for (unsigned ch = 32; ch < 128; ch++) {
        uint8_t rows[7];
        glyph_rows((unsigned char)ch, rows);
        unsigned gx = ((ch - 32u) & 15u) * 8u, gy = ((ch - 32u) >> 4) * 8u;
        for (unsigned r = 0; r < 7; r++)
            for (unsigned c = 0; c < 5; c++)
                if (rows[r] & (1u << (4u - c)))
                    atlas[(gy + r) * 128u + (gx + c + 1u)] = 0xFFFFFFFFu;
    }
    gls.GenTextures(1, &gls.font_tex);
    gls.BindTexture(GL_TEXTURE_2D, gls.font_tex);
    gls.PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    gls.TexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 128, 48, 0, GL_RGBA, GL_UNSIGNED_BYTE, atlas);
    gls.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    gls.TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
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

static void draw_text_raw(float x, float y, float s, uint32_t rgba, const char *text) {
    float cx = x, adv = 6.0f * s, cw = 8.0f * s, ch = 8.0f * s;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        unsigned code = *p;
        if (code < 32u || code >= 128u) code = '?';
        unsigned idx = code - 32u;
        float u0 = (float)((idx & 15u) * 8u) / 128.0f, v0 = (float)((idx >> 4) * 8u) / 48.0f;
        draw_quad(gls.font_tex, cx, y, cw, ch, u0, v0, u0 + 8.0f / 128.0f, v0 + 8.0f / 48.0f, rgba);
        cx += adv;
    }
}

static void draw_text(float x, float y, float s, uint32_t rgba, const char *text) {
    if (!text || !*text) return;
    draw_text_raw(x + s, y + s, s, 0x000000D0u, text);
    draw_text_raw(x, y, s, rgba, text);
}

static void draw_text_center(float cx, float y, float s, uint32_t rgba, const char *text) {
    if (!text || !*text) return;
    draw_text(cx - (float)strlen(text) * 3.0f * s, y, s, rgba, text);
}

/* ---- Setup State & Background Extraction/Build Worker --------------------------------------------- */

static char base_dir[1024];
static char game_dir[1100];
static char game_exe[1200];
static char marker_file[1200];

static struct {
    char disc_path[2048];
    int scale;      /* 1, 2, 3 */
    int msaa;       /* 0, 2, 4, 8 */
    int wide;       /* 1 = 16:9 */
    int enhanced;   /* 1 = Online Menu + Hidden Roster */
    int focus;      /* 0..6 */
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
        args[n++] = argv[i];
    }
    args[n] = NULL;
#ifdef _WIN32
    _chdir(game_dir);
    _spawnv(_P_NOWAIT, game_exe, (const char *const *)args);
    _exit(0);
#else
    if (chdir(game_dir) != 0) { /* ignore */ }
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
        set_status(0, "FAILED TO RUN PYTHON3 / BUILD_GOLD.PY — CHECK PYTHON & C COMPILER.");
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
        set_status(0, "SETUP FAILED — SEE LOG LINE BELOW (NEED US V1.006 DISC, PYTHON3 & GCC/CLANG).");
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
        fprintf(mf, "version=1.0.0\ndisc=%s\nscale=%d\nmsaa=%d\nwide=%d\nenhanced=%d\n",
                disc, st.scale, st.msaa, st.wide, st.enhanced);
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
                          : (focused ? 0x4A181EFFu : 0x22141CECu);
    uint32_t bd = focused ? 0xFFD24CFFu : (primary ? 0xD88C38FFu : 0x6A4848FFu);
    draw_rect(x, y, w, h, bg);
    draw_frame(x, y, w, h, focused ? 2.5f : 1.5f, bd);
    draw_text_center(x + w * 0.5f, y + (h - 16.0f) * 0.5f, 2.0f,
                     focused ? 0xFFF6CCFFu : 0xEAE0D0FFu, label);
}

int main(int argc, char **argv) {
    int force_setup = 0;
    int screenshot_only = 0;
    const char *shot_path = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--setup") == 0) force_setup = 1;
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
    SDL_strlcpy(base_dir, bp ? bp : "./", sizeof base_dir);
    snprintf(game_dir, sizeof game_dir, "%sgame", base_dir);
#ifdef _WIN32
    snprintf(game_exe, sizeof game_exe, "%s/OpenMKGold-game.exe", game_dir);
#else
    snprintf(game_exe, sizeof game_exe, "%s/OpenMKGold-game", game_dir);
#endif
    snprintf(marker_file, sizeof marker_file, "%s/setup_complete.txt", game_dir);

    /* Subsequent launches: skip setup GUI and boot straight into Mortal Kombat Gold! */
    if (!force_setup && file_exists(marker_file) && file_exists(game_exe)) {
        SDL_Quit();
        launch_game_and_exit(argc, argv, 1);
    }

    st.mu = SDL_CreateMutex();
    SDL_strlcpy(st.status, "SELECT OR DRAG-AND-DROP YOUR MK GOLD (US V1.006) .CHD / .GDI / DISC FOLDER.",
                sizeof st.status);

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#ifdef __APPLE__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_Window *win = SDL_CreateWindow("OpenMKGold — One-Time Asset Setup", (int)VW, (int)VH,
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
                else if (sc == SDL_SCANCODE_UP) st.focus = (st.focus > 0) ? st.focus - 1 : 6;
                else if (sc == SDL_SCANCODE_DOWN) st.focus = (st.focus < 6) ? st.focus + 1 : 0;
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
                } else if (sc == SDL_SCANCODE_RETURN || sc == SDL_SCANCODE_KP_ENTER || sc == SDL_SCANCODE_SPACE) {
                    if (st.focus == 0) SDL_ShowOpenFileDialog(on_file_picked, NULL, win, disc_filters, 2, NULL, false);
                    else if (st.focus == 1) SDL_ShowOpenFolderDialog(on_file_picked, NULL, win, NULL, false);
                    else if (st.focus == 2) st.scale = (st.scale % 3) + 1;
                    else if (st.focus == 3) st.msaa = (st.msaa == 0 ? 2 : st.msaa == 2 ? 4 : st.msaa == 4 ? 8 : 0);
                    else if (st.focus == 4) st.wide = !st.wide;
                    else if (st.focus == 5) st.enhanced = !st.enhanced;
                    else if (st.focus == 6) start_setup_build(win);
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
                } else if (my >= 252.0f && my <= 292.0f) { st.focus = 2; st.scale = (st.scale % 3) + 1; }
                else if (my >= 298.0f && my <= 338.0f) {
                    st.focus = 3;
                    st.msaa = (st.msaa == 0 ? 2 : st.msaa == 2 ? 4 : st.msaa == 4 ? 8 : 0);
                }
                else if (my >= 344.0f && my <= 384.0f) { st.focus = 4; st.wide = !st.wide; }
                else if (my >= 390.0f && my <= 430.0f) { st.focus = 5; st.enhanced = !st.enhanced; }
                else if (my >= 448.0f && my <= 502.0f && mx >= 180.0f && mx <= 780.0f) {
                    st.focus = 6;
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
        draw_text_center(480.0f, 38.0f, 3.4f, 0xFFD24CFFu, "MORTAL KOMBAT GOLD");
        draw_text_center(480.0f, 74.0f, 1.8f, 0xE8D2A8FFu, "OPENMKGOLD  -  ONE-TIME DISC ASSET SETUP");

        /* Selected Disc Box */
        draw_rect(64.0f, 120.0f, 832.0f, 44.0f, 0x1A121EFFu);
        draw_frame(64.0f, 120.0f, 832.0f, 44.0f, 1.5f, 0x7A5E48FFu);
        draw_text(78.0f, 134.0f, 1.8f, 0xE0BE70FFu, "DISC:");
        char disc_disp[2048];
        SDL_LockMutex(st.mu);
        SDL_strlcpy(disc_disp, st.disc_path[0] ? st.disc_path : "NONE SELECTED - BROWSE OR DRAG & DROP .CHD / .GDI / FOLDER",
                    sizeof disc_disp);
        SDL_UnlockMutex(st.mu);
        if (strlen(disc_disp) > 64) {
            char trunc[72];
            snprintf(trunc, sizeof trunc, "...%s", disc_disp + strlen(disc_disp) - 61);
            draw_text(168.0f, 135.0f, 1.6f, 0xF4F0E8FFu, trunc);
        } else {
            draw_text(168.0f, 135.0f, 1.6f, st.disc_path[0] ? 0xB8F8B8FFu : 0xB0A498FFu, disc_disp);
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
        const char *opt_labels[4] = {
            "RESOLUTION SCALE:", "HARDWARE ANTI-ALIASING:", "TRUE 16:9 WIDESCREEN:", "ONLINE MENU & HIDDEN ROSTER:"
        };
        const char *opt_vals[4] = {
            opt_val, msaa_lbl,
            st.wide ? "< ON (UNSTRETCHED 2D HUD) >" : "< OFF (CLASSIC 4:3) >",
            st.enhanced ? "< ON (ONLINE + GORO/NOOB/SEKTOR) >" : "< OFF (CLASSIC 1999) >"
        };
        for (int i = 0; i < 4; i++) {
            float ry = 252.0f + (float)i * 46.0f;
            int foc = (st.focus == i + 2);
            draw_rect(64.0f, ry, 832.0f, 38.0f, foc ? 0x3A1218FFu : 0x19121DFFu);
            draw_frame(64.0f, ry, 832.0f, 38.0f, foc ? 2.0f : 1.0f, foc ? 0xFFD24CFFu : 0x564042FFu);
            draw_text(82.0f, ry + 12.0f, 1.7f, 0xDFC48CFFu, opt_labels[i]);
            draw_text(448.0f, ry + 12.0f, 1.7f, foc ? 0xFFFFFFFFu : 0xDCE0E8FFu, opt_vals[i]);
        }

        /* Primary Action Button or Progress Bar */
        if (SDL_GetAtomicInt(&st.busy)) {
            int pct = SDL_GetAtomicInt(&st.progress);
            draw_rect(180.0f, 452.0f, 600.0f, 36.0f, 0x1A1018FFu);
            draw_frame(180.0f, 452.0f, 600.0f, 36.0f, 2.0f, 0xFFD24CFFu);
            draw_rect(184.0f, 456.0f, 592.0f * ((float)pct / 100.0f), 28.0f, 0xB81E1EFFu);
            char pb[64];
            snprintf(pb, sizeof pb, "SETTING UP OPENMKGOLD... %d%%", pct);
            draw_text_center(480.0f, 463.0f, 1.8f, 0xFFF4D0FFu, pb);
        } else {
            draw_btn(180.0f, 448.0f, 600.0f, 52.0f, "EXTRACT ASSETS & COMPLETE ONE-TIME SETUP", st.focus == 6, 1);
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
        draw_text_center(480.0f, 524.0f, 1.5f, scol, status_copy);
        if (log_copy[0]) {
            if (strlen(log_copy) > 84) log_copy[84] = 0;
            draw_text_center(480.0f, 548.0f, 1.3f, 0xB0A6A0FFu, log_copy);
        } else {
            draw_text_center(480.0f, 548.0f, 1.3f, 0x8C8078FFu,
                             "NO COPYRIGHTED GAME FILES ARE SHIPPED - REQUIRES YOUR OWN US V1.006 DISC");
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
            SDL_Quit();
            launch_game_and_exit(argc, argv, 1);
        }
        SDL_Delay(16);
    }

    SDL_DestroyMutex(st.mu);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
