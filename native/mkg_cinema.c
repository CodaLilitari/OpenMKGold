/* Shared video-only pack reader for the C port and the optional recomp.
 * A file holds one 30 Hz MPEG-1 elementary stream. Check its 64 KiB pieces
 * before decoding, so long endings start without loading or hashing the
 * whole movie. See docs/cinematics.md for the MKGV1 format.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_cinema.h"
#include "kr/kr.h"
#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    WIDTH = MKG_CINEMA_WIDTH, HEIGHT = MKG_CINEMA_HEIGHT,
    CHUNK = 65536, MAX_CHUNKS = 2048
};
static const struct source {
    const char *name;
    unsigned bytes, frames;
    const char *sha;
} sources[] = {
#include "mkg_cinema_index.h"
};

struct stream {
    SDL_IOStream *file;
    unsigned remaining, index, pos, end;
    int failed;
    uint8_t hashes[MAX_CHUNKS * 32];
    uint8_t sector[CHUNK];
};

static uint32_t be32(const uint8_t *s) {
    return (uint32_t)s[0] << 24 | (uint32_t)s[1] << 16 | (uint32_t)s[2] << 8 | s[3];
}

static int packet(struct stream *s) {
    if (s->failed || !s->remaining) return 0;
    unsigned n = s->remaining < CHUNK ? s->remaining : CHUNK;
    s->failed = 1;
    if (s->index >= MAX_CHUNKS || SDL_ReadIO(s->file, s->sector, n) != n) return 0;
    uint8_t actual[32];
    kr_sha256(s->sector, n, actual);
    if (memcmp(actual, s->hashes + s->index * 32, 32)) return 0;
    ++s->index;
    s->remaining -= n;
    s->pos = 0;
    s->end = n;
    s->failed = 0;
    return 1;
}

static int read_bytes(struct stream *s, uint8_t *out, unsigned n) {
    /* The decoder uses this for the four-byte sequence header only. */
    if (s->pos == s->end && !packet(s)) return 0;
    if (n > s->end - s->pos) return 0;
    memcpy(out, s->sector + s->pos, n);
    s->pos += n;
    return 1;
}

#include "mkg_mpeg.h"

struct mkg_cinema {
    struct video video;
    uint32_t argb[LUMA];
    const struct source *entry;
    unsigned next;
    int failed;
};

void mkg_cinema_close(struct mkg_cinema *film) {
    if (!film) return;
    if (film->video.input.file) SDL_CloseIO(film->video.input.file);
    free(film);
}

static int header(struct stream *s, const struct source *entry, char profile) {
    uint8_t buf[80], digest[32];
    if (SDL_ReadIO(s->file, buf, sizeof buf) != sizeof buf || memcmp(buf, "MKGV1", 5) ||
        buf[5] != (uint8_t)profile || buf[6] != '\r' || buf[7] != '\n' ||
        be32(buf + 40) != entry->frames) return 0;
    for (unsigned i = 0; i < 32; ++i) {
        static const char hex[] = "0123456789abcdef";
        if (hex[buf[i + 8] >> 4] != entry->sha[2*i] ||
            hex[buf[i + 8] & 15] != entry->sha[2*i + 1]) return 0;
    }
    s->remaining = be32(buf + 44);
    if (!s->remaining || s->remaining > MAX_CHUNKS * CHUNK) return 0;
    unsigned size = ((s->remaining + CHUNK - 1) / CHUNK) * 32;
    if (SDL_GetIOSize(s->file) != (Sint64)(sizeof buf + size + s->remaining) ||
        SDL_ReadIO(s->file, s->hashes, size) != size) return 0;
    kr_sha256(s->hashes, size, digest);
    return !memcmp(buf + 48, digest, 32);
}

/* Use a fixed profile identifier and the catalog's basename. Never treat
 * the contents of a settings file or a string from RAM as a path. */
static const char *saved_profile(const char *base) {
    char path[4096], value[16] = {0};
    if (SDL_snprintf(path, sizeof path, "%s" MKG_CINEMA_MODE, base) >= (int)sizeof path) return NULL;
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    if (!file) return NULL;
    size_t n = SDL_ReadIO(file, value, sizeof value);
    SDL_CloseIO(file);
    if (n == 9 && !memcmp(value, "portable\n", 9)) return "portable";
    if (n == 7 && !memcmp(value, "hybrid\n", 7)) return "hybrid";
    return NULL;
}

struct mkg_cinema *mkg_cinema_open(const char *name, unsigned bytes, unsigned frames,
                                    const char *path, const char *profile) {
    if (!name) return NULL;
    if (*name == '/' || *name == '\\') ++name;
    const struct source *entry = NULL;
    for (unsigned i = 0; i < SDL_arraysize(sources); ++i)
        if (!SDL_strcasecmp(name, sources[i].name)) { entry = sources + i; break; }
    if (!entry || (bytes && bytes != entry->bytes) || (frames && frames != entry->frames)) return NULL;
    const char *base = SDL_GetBasePath();
    if (!profile && !path && base) profile = saved_profile(base);
    if (!profile || (strcmp(profile, "portable") && strcmp(profile, "hybrid"))) return NULL;
    char local[4096];
    if (!path) {
        if (!base) return NULL;
        int n = SDL_snprintf(local, sizeof local, "%s" MKG_CINEMA_DIR "/%s/%s.mkgv", base, profile, entry->name);
        if (n <= 0 || n >= (int)sizeof local) return NULL;
        path = local;
    }
    SDL_IOStream *file = SDL_IOFromFile(path, "rb");
    if (!file) return NULL;
    struct mkg_cinema *film = calloc(1, sizeof *film);
    if (!film) { SDL_CloseIO(file); return NULL; }
    struct stream *stream = &film->video.input;
    stream->file = file;
    film->entry = entry;
    if (!header(stream, entry, *profile == 'p' ? 'P' : 'H') || !video_open(&film->video)) {
        fprintf(stderr, "OpenMKGold: invalid HD video for %s; using disc\n", entry->name);
        mkg_cinema_close(film);
        return NULL;
    }
    fprintf(stderr, "OpenMKGold: HD movie %s (%s, %u frames)\n", entry->name, profile, entry->frames);
    return film;
}

/* The native player requests one frame twice. The recompiled player
 * may also repeat a frame or advance by several pictures. */
const uint32_t *mkg_cinema_picture(struct mkg_cinema *film, unsigned frame) {
    if (!film || film->failed) return NULL;
    if (frame >= film->entry->frames) frame = film->entry->frames - 1;
    if (frame + 1 < film->next || frame > film->next + 30) goto bad;
    while (film->next <= frame) {
        const struct image *image = next_picture(&film->video);
        if (!image || film->video.input.failed) goto bad;
        if (film->next++ == frame) convert(image, film->argb, 1);
    }
    return film->argb;
bad:
    fprintf(stderr, "OpenMKGold: falling back to disc for %s at frame %u\n", film->entry->name, frame);
    film->failed = 1;
    return NULL;
}

int mkg_cinema_check(const char *name, const char *path, const char *profile) {
    struct mkg_cinema *film = mkg_cinema_open(name, 0, 0, path, profile);
    if (!film) return 0;
    struct stream *s = &film->video.input;
    unsigned n = 0;
    while (n <= film->entry->frames && next_picture(&film->video)) ++n;
    int ok = n == film->entry->frames && !s->failed && !s->remaining &&
             s->pos == s->end && film->video.code == 0xB7;
    if (!ok) fprintf(stderr, "OpenMKGold: decoded %u/%u HD pictures, next code %d, %u unread bytes\n",
                     n, film->entry->frames, film->video.code, s->remaining + s->end - s->pos);
    mkg_cinema_close(film);
    return ok;
}
