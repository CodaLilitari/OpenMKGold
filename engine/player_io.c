/* Offline native snapshots, frame export and texture packs.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HEADLESS
#include "player.h"
#include "kr/kr_state.h"
#include "kr_gl.h"
#include "kr_pack_io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int mkg_textures_start(const struct mkg_options *opt) {
    texture_pack = opt->textures;
    texture_dumps = opt->dump;
    wait_for_textures = opt->wait;
    if (texture_pack && !open_pack()) return 0;
    if (texture_dumps) {
        if (!SDL_CreateDirectory(texture_dumps)) return 0;
        read_uses();
    }
    if (texture_pack && pack.count && !wait_for_textures) start_readers();
    if (texture_pack || texture_dumps)
        kr_gl_texture_hooks_set(&(kr_gl_texture_hooks){texture_pack ? pack_replace : NULL,
                                texture_dumps ? pack_dump : NULL, NULL, texture_dumps ? pack_use : NULL});
    return 1;
}
void mkg_textures_tick(void) { readers_take_in(); }
void mkg_textures_finish(void) {
    stop_readers();
    if (texture_dumps) write_uses();
    if (texture_pack || texture_dumps) {
        fprintf(stderr, "OpenMKGold: %llu replacements, %llu dumped textures, %llu unreadable\n",
                (unsigned long long)kr_gl_statistics()->texture_replacements,
                (unsigned long long)pack_stats.dumped, (unsigned long long)pack_stats.unreadable);
    }
    kr_texpack_free(&pack);
    kr_texpack_cache_free(&pack_images);
    kr_texpack_uses_free(&uses);
    free(dumps.digests);
}

int mkg_picture(const char *filename) {
    unsigned w, h;
    kr_gl_size(&w, &h);
    if (!w || !h) return 0;
    size_t size = (size_t)w * h * 3;
    uint8_t *image = malloc(size);
    if (!image || !kr_gl_read_rgb(image)) { free(image); return 0; }
    SDL_IOStream *file = SDL_IOFromFile(filename, "wb");
    int ok = file && SDL_IOprintf(file, "P6\n%u %u\n255\n", w, h) && SDL_WriteIO(file, image, size) == size;
    if (file && !SDL_CloseIO(file)) ok = 0;
    free(image);
    return ok;
}

static int store(const char *path, const void *bytes, size_t size) {
    char temp[PATH_BYTES];
    int n = snprintf(temp, sizeof temp, "%s.new", path);
    if (n <= 0 || n >= PATH_BYTES) return 0;
    SDL_IOStream *file = SDL_IOFromFile(temp, "wb");
    if (!file) return 0;
    int ok = SDL_WriteIO(file, bytes, size) == size;
    if (!SDL_CloseIO(file)) ok = 0;
    if (ok && SDL_RenamePath(temp, path)) return 1;
    SDL_RemovePath(temp);
    return 0;
}

/* Never restore a baseline snapshot, a different native revision or the
 * other set of gameplay rules. The memory card stays a separate file. */
int mkg_snapshot(kr_ctx *game, const char *path, int save) {
    if (kr_overlay_is_online() || !path) return 0;
    const uint64_t identity = kr_overlay_code_identity();
    const size_t header = 16;
    int ok = 0;
    if (save) {
        kr_ctx saved = *game;
        saved.resume = 1;
        size_t size = kr_state_size();
        uint8_t *data = malloc(size + header);
        if (data) {
            memcpy(data, "MKGOLD01", 8);
            memcpy(data + 8, &identity, 8);
            ok = kr_state_save(&saved, data + header, size) == size && store(path, data, size + header);
            free(data);
        }
    } else {
        size_t n = 0;
        uint8_t *data = SDL_LoadFile(path, &n);
        ok = data && n > header && !memcmp(data, "MKGOLD01", 8) && !memcmp(data + 8, &identity, 8)
             && kr_state_load(game, data + header, n - header);
        if (ok) game->resume = 0;
        SDL_free(data);
    }
    fprintf(stderr, "OpenMKGold: %s %s %s at frame %u\n", save ? "save" : "load",
            path, ok ? "succeeded" : "failed", mkg_frame_number());
    return ok;
}
#endif
