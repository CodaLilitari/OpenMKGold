/* Non-interactive native player for replay and rendering comparisons.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifdef MKG_HEADLESS
#include "session.h"

void mkg_composite(uint32_t *target);

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned rendered, ticks = 600;
static int failure, captured;
static uint64_t sound_samples, audible_samples;

void mkg_audio_output(const int16_t *stereo, unsigned count) {
    if (mkg_replaying()) return;
    sound_samples += count;
    for (unsigned i = 0; i < count; ++i)
        audible_samples += (stereo[i * 2] | stereo[i * 2 + 1]) != 0;
}
static const char *capture;
static unsigned capture_frame;
static const char *keys[2];
static uint32_t held[4];
static int plugged[4];

static void frame_keys(unsigned p) {
    unsigned long frame, buttons;
    while (keys[p] && *keys[p]) {
        char *end;
        const char *event = keys[p];
        frame = strtoul(event, &end, 10);
        if (end == event || *end != ':') mkg_error("invalid script at tick", mkg_frame_number());
        if (frame > mkg_frame_number()) break;
        event = end + 1;
        buttons = strtoul(event, &end, 16);
        if (end == event || buttons > 0x3FFFFu || (*end && *end != ','))
            mkg_error("invalid buttons at tick", mkg_frame_number());
        held[p] = (uint32_t)buttons;
        keys[p] = *end ? end + 1 : end;
    }
    plugged[p] = p == 0 || keys[p] != NULL;
    mkg_buttons(p, held[p], plugged[p]);
}

int mkg_movie_headless(void) { return kr_overlay_is_online() || !getenv("MKG_DECODE_MOVIES"); }
int mkg_movie_present(const uint32_t *argb, unsigned width, unsigned height,
                      const int16_t *stereo, unsigned samples) {
    (void)argb; (void)width; (void)height; (void)stereo; (void)samples;
    if (kr_overlay_is_online() || mkg_frame_number() >= ticks) return 0;
    if (stereo) mkg_audio_output(stereo, samples);
    mkg_advance_clock();
    mkg_sound_skip();
    frame_keys(0);
    frame_keys(1);
    return 1;
}

void mkg_rumble(unsigned player, int on) { (void)player; (void)on; }

void mkg_render(kr_ctx *c, const kr_scene *scene, const kr_raster_state *state) {
    (void)c;
    if (!mkg_replaying()) rendered++;
    if (!capture || capture_frame != mkg_frame_number()) return;
    static uint32_t pixels[640 * 480];
    kr_raster_stats stats;
    const char *why = NULL;
    if (!kr_rasterize(scene, state, pixels, 640 * 480, &stats, &why)) {
        fprintf(stderr, "Render failed: %s\n", why ? why : "invalid scene");
        failure = 1;
        return;
    }
    mkg_composite(pixels);
    FILE *out = fopen(capture, "wb");
    if (!out) {
        perror(capture);
        failure = 1;
        return;
    }
    fprintf(out, "P6\n640 480\n255\n");
    for (unsigned i = 0; i < 640 * 480; i++) {
        uint32_t argb = pixels[i];
        uint8_t rgb[3] = { (uint8_t)(argb >> 16), (uint8_t)(argb >> 8), (uint8_t)argb };
        if (fwrite(rgb, 1, 3, out) != 3) { failure = 1; break; }
    }
    if (fclose(out)) failure = 1;
    captured = 1;
    fprintf(stderr, "Frame %u, %u nonblack pixels\n", mkg_frame_number(), stats.nonblack);
}

int main(int argc, char **argv) {
    if (argc < 2 || argc > 5) {
        fprintf(stderr, "Usage: %s DISC [TICKS [FRAME.ppm [CAPTURE_TICK]]]\n", argv[0]);
        return 2;
    }
    if (argc > 2) {
        char *end;
        unsigned long value = strtoul(argv[2], &end, 10);
        if (!*argv[2] || *end || value > 10000000ul) return 2;
        ticks = (unsigned)value;
    }
    if (argc >= 4) capture = argv[3];
    capture_frame = argc >= 5 ? (unsigned)strtoul(argv[4], NULL, 10) : ticks;
    keys[0] = getenv("MKG_P1");
    keys[1] = getenv("MKG_P2");
    if (!mkg_load(argv[1])) return 1;
    kr_ctx context;
    const char *host = getenv("MKG_HOST"), *join = getenv("MKG_JOIN");
    const char *depth = getenv("MKG_ROLLBACK"), *delay = getenv("MKG_DELAY");
    struct mkg_session opt = {.hashes = getenv("MKG_HASHES")};
    opt.classic = getenv("KR_CLASSIC_MODE") && !strcmp(getenv("KR_CLASSIC_MODE"), "1");
    if (host || join) {
        if (host && join) return 2;
        opt.room.mode = host ? KR_ONLINE_HOST : KR_ONLINE_JOIN;
        opt.room.delay = delay ? (unsigned)atoi(delay) : 2;
        opt.room.rollback = depth ? (unsigned)atoi(depth) : 8;
        if (host) {
            opt.room.port = (unsigned short)atoi(host);
            snprintf(opt.room.addr, sizeof opt.room.addr, "127.0.0.1");
        } else snprintf(opt.room.addr, sizeof opt.room.addr, "%s", join);
    }
    if (!mkg_connect(&opt) || !mkg_session_start(&context)) return 1;
    while (mkg_frame_number() < ticks && !failure) {
        frame_keys(0);
        frame_keys(1);
        if (!mkg_session_frame(&context, held, plugged)) { failure = 1; break; }
    }
    if (!mkg_session_end(&context)) failure = 1;
    if (getenv("MKG_OBSERVE")) {
        char state[2048];
        mkg_observe(&context, state, sizeof state);
        fprintf(stdout, "%s\n", state);
    }
    mkg_report();
    fprintf(stderr, "Audio: %llu stereo frames, %llu nonzero\n",
            (unsigned long long)sound_samples, (unsigned long long)audible_samples);
    fprintf(stderr, "Frames submitted: %u\n", rendered);
    if (capture && !captured) fprintf(stderr, "Requested frame was never submitted\n");
    return failure || (capture && !captured);
}
#endif
