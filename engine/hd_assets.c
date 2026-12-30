/* One-time extraction from the user's own disc. Read one container at a
 * time. No extracted bank, executable or full-size copy of a movie is saved.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HEADLESS
#include "hd_assets.h"
#include "hd_catalog.h"
#include "kr/kr.h"
#include "kr/kr_disc.h"

#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    FILES = HD_IMAGE_COUNT + HD_SOUND_COUNT + 1,
    MAX_INPUT = 6326337, SECTOR = 2048, HASH_BYTES = 32
};

struct hd_job {
    char staging[HD_PATH];
    char names[FILES][88];
    unsigned used;
    uint8_t image_hashes[SDL_arraysize(images)][HASH_BYTES];
    uint8_t bank_hashes[SDL_arraysize(banks)][HASH_BYTES];
    uint8_t data[MAX_INPUT + SECTOR];
};

static int path_for(char path[HD_PATH], const struct hd_job *job, const char *relative) {
    int n = snprintf(path, HD_PATH, "%s/%s", job->staging, relative);
    return n > 0 && n < HD_PATH;
}

/* Every output has a generated, fixed-alphabet name. Record it before
 * opening so a failed write can be removed, without walking the directory. */
int hd_output(struct hd_job *job, const char *folder, const char *name, char path[HD_PATH]) {
    if (job->used >= FILES) return 0;
    char *relative = job->names[job->used];
    int n = snprintf(relative, sizeof job->names[0], "%s%s%s", folder, *folder ? "/" : "", name);
    SDL_PathInfo info;
    if (n <= 0 || n >= (int)sizeof job->names[0] || !path_for(path, job, relative) ||
        SDL_GetPathInfo(path, &info)) return 0;
    job->used++;
    return 1;
}

static void progress(unsigned n, const char *step) {
    printf("HD %u %s\n", n, step);
    fflush(stdout);
}

static unsigned read_input(struct hd_job *job, const char *file, uint8_t hash[HASH_BYTES]) {
    uint32_t lba, size;
    if (!kr_disc_find(file, &lba, &size) || !size || size > MAX_INPUT) return 0;
    uint32_t n = (size + SECTOR - 1) / SECTOR;
    if (kr_disc_read(lba, n, job->data) != n) return 0;
    kr_sha256(job->data, size, hash);
    return size;
}

static int same_hash(const uint8_t *hash, const char *hex) {
    const char *digits = "0123456789abcdef";
    for (unsigned k = 0; k < HASH_BYTES; k++)
        if (digits[hash[k] >> 4] != hex[2*k] || digits[hash[k] & 15] != hex[2*k + 1]) return 0;
    return 1;
}

static int inventory(struct hd_job *job, const char *const *files, unsigned count,
                     uint8_t hashes[][HASH_BYTES], const char *expected) {
    for (unsigned i = 0; i < count; i++) {
        if (!read_input(job, files[i], hashes[i])) {
            fprintf(stderr, "HD pack cannot read %s\n", files[i]);
            return 0;
        }
    }
    uint8_t digest[HASH_BYTES];
    kr_sha256((const uint8_t *)hashes, count * HASH_BYTES, digest);
    return same_hash(digest, expected);
}

static int build(struct hd_job *job, struct hd_audio *audio) {
    char path[HD_PATH];
    if (!path_for(path, job, "textures") || !SDL_CreateDirectory(path) ||
        !path_for(path, job, "sounds") || !SDL_CreateDirectory(path)) return 0;
    uint8_t hash[HASH_BYTES];
    for (unsigned i = 0; i < SDL_arraysize(images); ++i) {
        if (i % 3 == 0) progress(10 + 61 * i / SDL_arraysize(images), "BUILDING 2X AND 4X TEXTURES");
        unsigned size = read_input(job, images[i], hash);
        if (!size || memcmp(hash, job->image_hashes[i], HASH_BYTES) ||
            !hd_images(job, images[i], job->data, size)) {
            fprintf(stderr, "HD texture recipe failed at %s\n", images[i]);
            return 0;
        }
    }
    if (job->used != HD_IMAGE_COUNT) return 0;
    for (unsigned i = 0; i < SDL_arraysize(banks); ++i) {
        progress(72 + 24 * i / SDL_arraysize(banks), "RESAMPLING SOUND BANKS");
        unsigned size = read_input(job, banks[i], hash);
        if (!size || memcmp(hash, job->bank_hashes[i], HASH_BYTES) ||
            !hd_bank(job, audio, job->data, size)) {
            fprintf(stderr, "HD sound recipe failed at %s\n", banks[i]);
            return 0;
        }
    }
    progress(97, "ASSEMBLING ENHANCED VOICES");
    if (!hd_finish_cues(job, audio) || job->used != FILES - 1) return 0;
    return hd_output(job, "", "complete.txt", path) &&
           SDL_SaveFile(path, MKG_HD_STAMP, sizeof(MKG_HD_STAMP) - 1);
}

static void discard(struct hd_job *job) {
    char path[HD_PATH];
    for (unsigned i = 0; i < job->used; i++)
        if (path_for(path, job, job->names[i])) SDL_RemovePath(path);
    if (path_for(path, job, "textures")) SDL_RemovePath(path);
    if (path_for(path, job, "sounds")) SDL_RemovePath(path);
    SDL_RemovePath(job->staging);
}

int mkg_build_hd(const char *destination) {
    SDL_PathInfo info;
    if (!destination || !*destination || SDL_GetPathInfo(destination, &info)) {
        fputs("HD packs need a new output folder. Existing files were left alone.\n", stderr);
        return 4;
    }
    struct hd_job *job = calloc(1, sizeof *job);
    if (!job) return 1;
    int status = 3;
    progress(1, "VERIFYING ORIGINAL DISC FILES");
    uint8_t boot[HASH_BYTES];
    if (read_input(job, "1ST_READ.BIN", boot) != MAX_INPUT ||
        !same_hash(boot, boot_sha) ||
        !inventory(job, images, SDL_arraysize(images), job->image_hashes, images_sha) ||
        !inventory(job, banks, SDL_arraysize(banks), job->bank_hashes, banks_sha)) {
        fputs("HD packs require unmodified US V1.006 game, image and sound files.\n", stderr);
        goto done;
    }
    status = 1;
    int n = snprintf(job->staging, sizeof job->staging, "%s.building-%llu", destination,
                     (unsigned long long)SDL_GetPerformanceCounter());
    if (n <= 0 || n + 90 >= HD_PATH || SDL_GetPathInfo(job->staging, &info) ||
        !SDL_CreateDirectory(job->staging)) goto done;
    struct hd_audio *audio = hd_sound_start();
    if (audio && build(job, audio) && !SDL_GetPathInfo(destination, &info) &&
        SDL_RenamePath(job->staging, destination)) {
        status = 0;
        progress(100, "165 TEXTURES AND 812 SOUNDS READY");
    } else {
        fprintf(stderr, "Cannot finish HD packs in %s. %s\n", destination, SDL_GetError());
        discard(job);
    }
    free(audio);
done:
    free(job);
    return status;
}
#endif
