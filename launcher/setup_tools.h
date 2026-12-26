/* Interpreter discovery and argument-vector setup commands. No shell.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_SETUP_TOOLS_H
#define MKG_SETUP_TOOLS_H

#include <SDL3/SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include "setup_python_win.h"
#endif

typedef void (*setup_line_fn)(const char *);

typedef struct {
    char exe[4096];
    char version[32];
    SDL_IOStream *log;
    bool too_old;
    Uint64 deadline;
} setup_python;

/* Pump output continuously. A long diagnostic may be clipped in the single
 * status line, but its bytes, including line endings, all go to the log. */
static int setup_run(const char *const *argv, SDL_IOStream *log, setup_line_fn on_line,
                     char *capture, size_t capacity, Uint64 timeout) {
    if (capture) capture[0] = 0;
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_Environment *env = SDL_CreateEnvironment(true);
    SDL_Process *child = NULL;
    if (props && env &&
        SDL_SetEnvironmentVariable(env, "PYTHON_MANAGER_AUTOMATIC_INSTALL", "false", true) &&
        SDL_SetEnvironmentVariable(env, "PYTHONUTF8", "1", true) &&
        SDL_SetEnvironmentVariable(env, "PYTHONIOENCODING", "utf-8", true) &&
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ENVIRONMENT_POINTER, env) &&
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void *)argv) &&
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDIN_NUMBER, SDL_PROCESS_STDIO_NULL) &&
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP) &&
        SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true)) {
        SDL_UnsetEnvironmentVariable(env, "PYLAUNCHER_ALLOW_INSTALL");
        SDL_UnsetEnvironmentVariable(env, "PYLAUNCHER_ALWAYS_INSTALL");
        child = SDL_CreateProcessWithProperties(props);
    }
    SDL_DestroyProperties(props);
    SDL_DestroyEnvironment(env);
    if (!child) {
        if (log) SDL_IOprintf(log, "Could not start process: %s\n", SDL_GetError());
        return -1;
    }
    SDL_IOStream *pipe_out = SDL_GetProcessOutput(child);
    char buf[4096], line[512];
    size_t len = 0, total = 0;
    Uint64 start = SDL_GetTicks();
    int code = -1;
    bool done = false, ok = pipe_out != NULL;
    while (ok) {
        if (timeout && SDL_GetTicks() - start >= timeout) {
            if (log) SDL_IOprintf(log, "Tool check timed out.\n");
            ok = false;
            break;
        }
        size_t n = SDL_ReadIO(pipe_out, buf, sizeof buf);
        if (!n) {
            if (SDL_GetIOStatus(pipe_out) == SDL_IO_STATUS_ERROR) {
                if (log) SDL_IOprintf(log, "Cannot read tool output. %s\n", SDL_GetError());
                ok = false;
                break;
            }
            if (done) break;
            done = SDL_WaitProcess(child, false, &code);
            if (!done) SDL_Delay(12);
            continue;
        }
        if (log && SDL_WriteIO(log, buf, n) != n) { ok = false; break; }
        if (capture) {
            if (n >= capacity - total || memchr(buf, 0, n)) { ok = false; break; }
            memcpy(capture + total, buf, n);
            total += n;
            capture[total] = 0;
        }
        if (on_line) {
            for (size_t i = 0; i < n; i++) {
                if (buf[i] == '\r' || buf[i] == '\n') {
                    if (len) { line[len] = 0; on_line(line); len = 0; }
                } else if (len + 1 < sizeof line) line[len++] = buf[i];
            }
        }
    }
    if (on_line && len) { line[len] = 0; on_line(line); }
    if (!done) SDL_KillProcess(child, true);
    if (log && (!ok || code != 0))
        SDL_IOprintf(log, "Tool %s after %llu ms (exit code %d, 0x%08x).\n",
                     ok ? "failed" : "stopped", (unsigned long long)(SDL_GetTicks() - start),
                     code, (unsigned)code);
    SDL_DestroyProcess(child);
    return ok ? code : -1;
}

static const char *tool_basename(const char *path) {
    const char *name = path;
    for (; *path; ++path)
        if (*path == '/' || *path == '\\') name = path + 1;
    return name;
}

static bool python_filename(const char *path) {
    const char *name = tool_basename(path);
    if (SDL_strncasecmp(name, "python", 6)) return false;
    name += 6;
    if (*name == '3') {
        ++name;
        if (*name == '.') {
            if (isdigit((unsigned char)name[1])) ++name;
        }
        while (isdigit((unsigned char)*name)) ++name;
        if (*name == 't') ++name;
    }
#ifdef _WIN32
    return !SDL_strcasecmp(name, ".exe");
#else
    return !*name;
#endif
}

static void try_python(const char *path, void *context) {
    setup_python *py = context;
    Uint64 now = SDL_GetTicks();
    if (py->exe[0] || now >= py->deadline) return;
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE) return;
    const char *argv[12];
    int i = 0;
    argv[i++] = path;
#ifdef _WIN32
    if (!SDL_strcasecmp(tool_basename(path), "py.exe")) argv[i++] = "-3";
#endif
    argv[i++] = "-I";
    argv[i++] = "-S";
    argv[i++] = "-B";
    argv[i++] = "-c";
    argv[i++] = "import sys; sys.stdout.buffer.write(('MKG %d.%d.%d\\n%s\\n' % "
                "(*sys.version_info[:3],sys.executable)).encode('utf-8'))";
    argv[i] = NULL;
    char out[4608];
    if (py->log) SDL_IOprintf(py->log, "Checking %s\n", path);
    if (setup_run(argv, py->log, NULL, out, sizeof out, SDL_min(4000, py->deadline - now))) return;
    int major, minor, micro;
    char *exe = strchr(out, '\n');
    if (!exe || sscanf(out, "MKG %d.%d.%d", &major, &minor, &micro) != 3) return;
    ++exe;
    exe[strcspn(exe, "\r\n")] = 0;
    if (major != 3 || minor < 10) { py->too_old = true; return; }
    if (!*exe || strlen(exe) >= sizeof py->exe || !SDL_GetPathInfo(exe, &info) ||
        info.type != SDL_PATHTYPE_FILE) return;
    SDL_strlcpy(py->exe, exe, sizeof py->exe);
    SDL_snprintf(py->version, sizeof py->version, "%d.%d.%d", major, minor, micro);
}

/* Avoid implicit current-directory searches and the Windows Store stub. */
static void path_python(setup_python *py, const char *name) {
    const char *env = SDL_getenv("PATH");
#ifdef _WIN32
    const char sep = ';';
#else
    const char sep = ':';
#endif
    while (env && *env && !py->exe[0] && SDL_GetTicks() < py->deadline) {
        const char *next = strchr(env, sep);
        size_t len = next ? (size_t)(next - env) : strlen(env);
        const char *dir = env;
        env = next ? next + 1 : NULL;
        if (len >= 2 && dir[0] == '"' && dir[len - 1] == '"') { dir++; len -= 2; }
        char path[4096];
        if (!len || len + strlen(name) + 2 > sizeof path) continue;
#ifdef _WIN32
        if (len < 3 || dir[1] != ':' || (dir[2] != '\\' && dir[2] != '/')) continue;
        SDL_snprintf(path, sizeof path, "%.*s\\%s", (int)len, dir, name);
        if (SDL_strcasecmp(name, "py.exe") && SDL_strcasestr(path, "\\Microsoft\\WindowsApps\\")) continue;
#else
        if (*dir != '/') continue;
        SDL_snprintf(path, sizeof path, "%.*s/%s", (int)len, dir, name);
#endif
        try_python(path, py);
    }
}

static bool discover_python(setup_python *py, const char *selected, SDL_IOStream *log) {
    SDL_zero(*py);
    py->log = log;
    py->deadline = SDL_GetTicks() + 12000;
    if (selected && *selected) {
        if (python_filename(selected)) try_python(selected, py);
    } else {
#ifdef _WIN32
        /* The Windows release carries an isolated runtime beside the launcher. */
        const char *base = SDL_GetBasePath();
        if (base) {
            char embedded[4096];
            int n = SDL_snprintf(embedded, sizeof embedded, "%spython\\python.exe", base);
            if (n > 0 && (size_t)n < sizeof embedded) try_python(embedded, py);
        }
        path_python(py, "python.exe");
        path_python(py, "py.exe");
        if (!py->exe[0]) windows_python_candidates(try_python, py);
        path_python(py, "python3.exe");
#else
        path_python(py, "python3");
        path_python(py, "python");
#ifdef __APPLE__
        try_python("/opt/homebrew/bin/python3", py);
        try_python("/usr/local/bin/python3", py);
#endif
#endif
    }
    py->log = NULL;
    return py->exe[0] != 0;
}
#endif
