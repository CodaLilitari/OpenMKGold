/* Launcher regression checks. No GUI, disc, installed Python or network needed.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#define SDL_MAIN_HANDLED
#define main launcher_main
#include "../launcher/mkg_setup.c"
#undef main
#include <assert.h>

static int lines;
static void count_line(const char *s) {
    assert(*s);
    ++lines;
}

int main(int argc, char **argv) {
    if (argc > 1) {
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
    assert(hit_test(65, 185) == 0 && hit_test(550, 185) == 1);
    assert(hit_test(695, 185) == -1 && hit_test(701, 185) == 2);
    assert(hit_test(300, 415) == 7 && hit_test(100, 460) == 8 && hit_test(740, 460) == 9);
    const char *bad[] = {"installer.exe", NULL}, *disc[] = {"My Disc.GDI", NULL};
    on_file_picked(&st, bad, 0);
    assert(!st.python_path[0]);
    on_file_picked(NULL, disc, 0);
    assert(!strcmp(st.disc_path, disc[0]));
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
    SDL_DestroyMutex(st.mu);
    SDL_Quit();
    return 0;
}
