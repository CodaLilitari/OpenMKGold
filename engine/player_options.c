/* The installed player and command-line player share these same settings.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HEADLESS
#include "player.h"
#include "kr_net.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char stored_paths[24][PATH_BYTES];
static unsigned stored_count;

static const char *installed(const char *name) {
    if (!name || !*name) return NULL;
    if (*name == '/' || *name == '\\' || name[1] == ':') return name;
    if (stored_count == sizeof stored_paths / sizeof *stored_paths) return NULL;
    char *path = stored_paths[stored_count++];
    const char *dir = SDL_GetBasePath();
    int n = snprintf(path, PATH_BYTES, "%s%s", dir ? dir : "", name);
    return n > 0 && n < PATH_BYTES ? path : NULL;
}

static int value(const char *s, unsigned lo, unsigned hi, unsigned *n) {
    if (!s || *s < '0' || *s > '9') return 0;
    errno = 0;
    char *end;
    unsigned long v = strtoul(s, &end, 10);
    if (*end || errno || v < lo || v > hi) return 0;
    *n = (unsigned)v;
    return 1;
}

static int position(const char *s, char separator, unsigned *tick, const char **path) {
    char *end;
    if (!s || *s < '0' || *s > '9') return 0;
    unsigned long v = strtoul(s, &end, 10);
    if (!v || v > 100000000u || *end != separator || !end[1]) return 0;
    *tick = (unsigned)v;
    *path = end + 1;
    return 1;
}

static int host(kr_online_launch_req *room, const char *s) {
    if (room->mode || !s) return 0;
    const char *colon = strrchr(s, ':');
    unsigned port;
    if (!value(colon ? colon + 1 : s, 0, 65535, &port)) return 0;
    if (colon) {
        size_t size = colon - s;
        if (!size || size >= sizeof room->addr) return 0;
        memcpy(room->addr, s, size);
        room->addr[size] = 0;
    }
    room->mode = KR_ONLINE_HOST;
    room->port = (unsigned short)port;
    return 1;
}

/* 0 invalid, 1 flag, 2 option with value. A configuration file describes
 * local devices and presentation, never opens a network connection. */
static int parse(struct mkg_options *o, const char *a, const char *v, int file) {
    kr_online_launch_req *room = &o->session.room;
    if (!*a) return 0;
    if (!file && a[0] != '-') { o->disc = a; return 1; }
    if (!strcmp(a, "--agent-stdio") && !file) return 1;
    if (!strcmp(a, "--mute")) { o->mute = 1; return 1; }
    if (!strcmp(a, "--unthrottled")) { o->fast = 1; return 1; }
    if (!strcmp(a, "--no-vsync")) { o->vsync = 0; return 1; }
    if (!strcmp(a, "--wide")) { o->wide = 1; return 1; }
    if (!strcmp(a, "--scale")) return value(v, 1, 8, &o->scale) * 2;
    if (o->session.agent) return 0;
    if (!strcmp(a, "--hd-sound")) { o->hd_sound = KR_HIFI_AUTO; o->sound_pack = NULL; return 1; }
    if (!strcmp(a, "--filter-sound")) { o->hd_sound = KR_HIFI_FILTER; return 1; }
    if (!strcmp(a, "--original-sound")) { o->hd_sound = KR_HIFI_OFF; return 1; }
    if (!strcmp(a, "--refined")) { o->refined = 1; return 1; }
    if (!strcmp(a, "--original-picture")) { o->refined = 0; return 1; }
    if (!strcmp(a, "--enhanced")) { o->session.classic = 0; return 1; }
    if (!strcmp(a, "--classic")) { o->session.classic = 1; return 1; }
    if (!strcmp(a, "--fullscreen")) { o->fullscreen = 1; return 1; }
    if (!strcmp(a, "--wait-for-textures")) { o->wait = 1; return 1; }
    if (!file && !strcmp(a, "--no-config")) return 1;
    if (!file && !strcmp(a, "--print-bindings")) { o->print = 1; return 1; }
    if (!file && !strcmp(a, "--relay-host")) { room->relay_host = 1; return 1; }
    if (!file && !strcmp(a, "--hidden")) { o->hidden = 1; return 1; }
    if (!v || !*v) return 0;
    if (!file && !strcmp(a, "--preview-intro") && (!strcmp(v, "portable") || !strcmp(v, "hybrid"))) {
        o->preview = v;
        return 2;
    }
    if (!strcmp(a, "--msaa"))
        return value(v, 0, 8, &o->msaa) && (!o->msaa || o->msaa == 2 || o->msaa == 4 || o->msaa == 8) ? 2 : 0;
    if (!strcmp(a, "--ramp")) {
        char *end;
        double ms = strtod(v, &end);
        if (*end || !(ms >= 0 && ms <= 20)) return 0;
        o->ramp = (unsigned)(ms * 44.1 + 0.5);
        return 2;
    }
    const char **path = NULL;
    if (!strcmp(a, "--bindings") && o->binding_count < MAX_BINDINGS) path = &o->bindings[o->binding_count++];
    else if (!strcmp(a, "--states")) path = &o->states;
    else if (!strcmp(a, "--memory")) path = &o->cards;
    else if (!strcmp(a, "--textures")) path = &o->textures;
    else if (!strcmp(a, "--sound-pack")) { o->hd_sound = KR_HIFI_AUTO; path = &o->sound_pack; }
    else if (!strcmp(a, "--dump-textures")) path = &o->dump;
    else if (!strcmp(a, "--cdda")) path = &o->cdda;
    if (path) {
        *path = file ? installed(v) : v;
        return *path ? 2 : 0;
    }
    if (file) return 0;
    if (!strcmp(a, "--disc")) o->disc = v;
    else if (!strcmp(a, "--load-state")) o->load = v;
    else if (!strcmp(a, "--save-state")) return position(v, ':', &o->save_at, &o->save) * 2;
    else if (!strcmp(a, "--frames")) return value(v, 1, 100000000, &o->limit) * 2;
    else if (!strcmp(a, "--shot") && o->shot_count < MAX_SHOTS) {
        unsigned i = o->shot_count++;
        return position(v, '=', &o->shots[i].at, &o->shots[i].path) * 2;
    } else if (!strcmp(a, "--host")) return host(room, v) * 2;
    else if (!strcmp(a, "--join") || !strcmp(a, "--relay")) {
        if (room->mode || SDL_strlcpy(room->addr, v, sizeof room->addr) >= sizeof room->addr) return 0;
        room->mode = !strcmp(a, "--join") ? KR_ONLINE_JOIN : KR_ONLINE_RELAY;
    } else if (!strcmp(a, "--input-delay")) return value(v, 1, 30, &room->delay) * 2;
    else if (!strcmp(a, "--rollback")) return value(v, 0, 30, &room->rollback) * 2;
    else if (!strcmp(a, "--room")) return value(v, 1, 999999999, &room->room) * 2;
    else if (strcmp(a, "--online-players") || strcmp(v, "2")) return 0;
    return 2;
}

static char *trim(char *s) {
    if (!s) return NULL;
    s += strspn(s, " \t\r\n");
    size_t n = strlen(s);
    while (n && strchr(" \t\r\n", s[n-1])) s[--n] = 0;
    return s;
}

static int defaults(struct mkg_options *o) {
    /* Older updaters copy the previous options.txt over the new one.
     * Classic mode used to be a build choice stored only in the marker. */
    char *marker = SDL_LoadFile(installed("setup_complete.txt"), NULL);
    if (marker) {
        for (char *p = strtok(marker, "\r\n"); p; p = strtok(NULL, "\r\n"))
            if (!strcmp(p, "enhanced=0")) o->session.classic = 1;
        SDL_free(marker);
    }
    char *text = SDL_LoadFile(installed("options.txt"), NULL);
    if (!text) return 1;
    for (char *line = strtok(text, "\n"); line; line = strtok(NULL, "\n")) {
        line = trim(line);
        if (!line[0] || line[0] == '#') continue;
        char *field = strpbrk(line, " \t");
        if (field) *field++ = 0;
        field = trim(field);
        if (parse(o, line, field, 1) != (field && *field ? 2 : 1)) {
            fprintf(stderr, "Invalid setting in options.txt: %s\n", line);
            return 0;
        }
    }
    /* A pack can move independently of the installation. Keep saved settings
     * intact and let an explicit --textures argument below override them. */
    SDL_PathInfo info;
    if (o->textures && (!SDL_GetPathInfo(o->textures, &info) || info.type != SDL_PATHTYPE_DIRECTORY)) {
        fprintf(stderr, "Saved texture folder unavailable: %s. Using disc textures.\n", o->textures);
        o->textures = NULL;
    }
    /* Absolute paths in settings refer to the text for the life of the player. */
    return 1;
}

int mkg_options_read(struct mkg_options *o, int argc, char **argv) {
    const char *classic = getenv("KR_CLASSIC_MODE");
    *o = (struct mkg_options){.scale = 2, .vsync = 1};
    o->session.room.delay = 2;
    o->session.room.rollback = 8;
    o->session.room.room = 1000;
    o->session.classic = classic && *classic && *classic != '0';
    int read_settings = 1;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--agent-stdio")) o->session.agent = 1;
        if (!strcmp(argv[i], "--no-config")) read_settings = 0;
    }
    if (!o->session.agent) {
        o->disc = getenv("KR_DISC");
        o->session.hashes = getenv("KR_STATE_HASHES");
        if (read_settings && !defaults(o)) return 0;
    }
    for (int i = 1; i < argc; ) {
        int n = parse(o, argv[i], i + 1 < argc ? argv[i+1] : NULL, 0);
        if (!n) {
            fprintf(stderr, "Usage: %s [DISC] [--classic] [--scale 1..8] [--wide] [--msaa 0|2|4|8]\n"
                            "    [--hd-sound | --sound-pack DIR | --filter-sound | --original-sound] [--refined | --original-picture]\n"
                            "  [--bindings FILE] [--memory DIR] [--states DIR] [--textures DIR]\n"
                            "  [--host [ADDRESS:]PORT | --join ADDRESS | --relay SERVER --room CODE [--relay-host]]\n"
                            "  [--input-delay N] [--rollback N] [--frames N] [--shot N=FILE.ppm]\n"
                            "Invalid option or value: %s\n", argv[0], argv[i]);
            return 0;
        }
        i += n;
    }
    if (o->print) return 1;
    if (o->session.room.mode && (o->load || o->save)) return 0;
    if (o->session.agent) {
        o->fast = o->mute = o->hidden = 1;
        o->vsync = 0;
    } else if (!o->disc) {
        o->disc = trim(SDL_LoadFile(installed("disc.txt"), NULL));
    }
    if (o->preview && (o->session.room.mode || o->session.agent || o->load || o->save)) return 0;
    if (!o->states) o->states = installed("states");
    if (!o->disc || !*o->disc) {
        fprintf(stderr, "Pass your US V1.006 disc image or select one in OpenMKGold setup.\n");
        return 0;
    }
    return 1;
}

/* Online starts from a fresh process, including a fresh stack of game
 * processes, media cursors and game settings. Pass arguments individually. */
int mkg_player_restart(const char *program, struct mkg_options *o, const kr_online_launch_req *room) {
    const char *args[56];
    char scale[12], msaa[12], port[12], code[12], delay[12], depth[12], ramp[24];
    int n = 0;
    args[n++] = program;
    args[n++] = "--no-config";
    args[n++] = o->disc;
    snprintf(scale, sizeof scale, "%u", o->scale);
    snprintf(msaa, sizeof msaa, "%u", o->msaa);
    snprintf(ramp, sizeof ramp, "%.4f", o->ramp / 44.1);
    args[n++] = "--scale"; args[n++] = scale;
    args[n++] = "--msaa"; args[n++] = msaa;
    args[n++] = "--ramp"; args[n++] = ramp;
    if (o->session.classic) args[n++] = "--classic";
    if (o->fullscreen) args[n++] = "--fullscreen";
    if (o->wide) args[n++] = "--wide";
    if (o->hd_sound == KR_HIFI_AUTO && o->sound_pack) {
        args[n++] = "--sound-pack"; args[n++] = o->sound_pack;
    } else if (o->hd_sound) args[n++] = o->hd_sound == KR_HIFI_FILTER ? "--filter-sound" : "--hd-sound";
    if (o->refined) args[n++] = "--refined";
    if (o->mute) args[n++] = "--mute";
    if (o->wait) args[n++] = "--wait-for-textures";
    if (!o->vsync) args[n++] = "--no-vsync";
    for (unsigned i = 0; i < o->binding_count; ++i) {
        args[n++] = "--bindings"; args[n++] = o->bindings[i];
    }
    if (o->textures) { args[n++] = "--textures"; args[n++] = o->textures; }
    if (o->dump) { args[n++] = "--dump-textures"; args[n++] = o->dump; }
    if (o->cards) { args[n++] = "--memory"; args[n++] = o->cards; }
    if (o->states) { args[n++] = "--states"; args[n++] = o->states; }
    if (o->cdda) { args[n++] = "--cdda"; args[n++] = o->cdda; }
    if (room->mode == KR_ONLINE_HOST) {
        snprintf(port, sizeof port, "%u", (unsigned)room->port);
        args[n++] = "--host"; args[n++] = port;
    } else if (room->mode == KR_ONLINE_JOIN) {
        args[n++] = "--join"; args[n++] = room->addr;
    } else if (room->mode == KR_ONLINE_RELAY) {
        snprintf(code, sizeof code, "%u", room->room);
        args[n++] = "--relay"; args[n++] = room->addr;
        args[n++] = "--room"; args[n++] = code;
        if (room->relay_host) args[n++] = "--relay-host";
    }
    if (room->mode) {
        snprintf(delay, sizeof delay, "%u", room->delay);
        snprintf(depth, sizeof depth, "%u", room->rollback);
        args[n++] = "--input-delay"; args[n++] = delay;
        args[n++] = "--rollback"; args[n++] = depth;
    }
    args[n] = NULL;
    SDL_PropertiesID properties = SDL_CreateProperties();
    SDL_Process *child = NULL;
    if (properties && SDL_SetPointerProperty(properties, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, args) &&
        SDL_SetBooleanProperty(properties, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true))
        child = SDL_CreateProcessWithProperties(properties);
    SDL_DestroyProperties(properties);
    if (!child) { fprintf(stderr, "Could not restart OpenMKGold: %s\n", SDL_GetError()); return 0; }
    SDL_DestroyProcess(child);
    return 1;
}
#endif
