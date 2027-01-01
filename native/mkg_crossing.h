/* Drowned Line and Cinder Row. Original geometry for Gold US V1.006.
 * See docs/arenas.md for the disc hash, page contract and input trace.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_CROSSING_H
#define MKG_CROSSING_H

#include "kr/kr_mixer.h"

extern const unsigned char mkg_crossing_page[];
extern void f_8c0fdec0(kr_ctx *);
extern void f_8c060a60(kr_ctx *);

/* The contact, clock and shattered deck travel with a rollback snapshot.
 * The original floor stays at Y=0 in both rooms. The scenery moves past
 * the camera during the launch. Never teleport the fighters in simulation. */
#define CROSS_AGE    0x8c00eea3u
#define CROSS_CLOCK  0x8c00eeacu
enum {
    CROSS_CHIPS = 14, CROSS_CEILING = 19, CROSS_SHORTEST_FLIGHT = 35,
    CROSS_DECK = 37, CROSS_FALL = 80,
    CROSS_JUMP = 85, CROSS_CONTROL = 123, CROSS_DONE = 149,
    CROSS_CAP = 128 * 1024, CROSS_TEX = 512 * 512 * 2,
    CROSS_MESH = 32 + 9 * 32, CROSS_START = 32 + 10 * 32 + 9 * 128,
    CROSS_FOCUS_X = 12, CROSS_FOCUS_Z = 16, CROSS_STATIC = 20, CROSS_ATTACKER = 24,
    CROSS_JUMP_X = 40, CROSS_JUMP_Z = 44
};

static int crossing_zone(unsigned zone) {
    return zone == DROWNED_LINE || zone == CINDER_ROW;
}

/* Gold's music slider (0..10) feeds sixteen 3 dB CD send levels. Duck
 * only the disc, leaving the hit, voices and landing on the effects bus.
 * The mixer send is host state outside rollback. Derive it from the
 * restored age, and also release it if a correction takes the hit away. */
static int crossing_dimmed;

static void crossing_volume(kr_ctx *c, unsigned age) {
    unsigned drop = age && age < CROSS_CEILING ? age - 1 : 0;
    if (!drop && !crossing_dimmed) return;
    unsigned volume = kr_read8(c, 0x8c3369a8u);
    unsigned send = volume <= 10 ? (volume * 127 / 10) >> 3 : 15;
    send = send > drop ? send - drop : 0;
    kr_mixer_cd_send(send, send);
    crossing_dimmed = drop != 0;
}

/* The stock command advances Gold's shared voice cursor even on muted peers.
 * Only change the mix of the new voice. The send still follows Effects. */
static void crossing_cue(kr_ctx *c, unsigned command, unsigned trim,
                         unsigned eighths, unsigned pan) {
    const uint32_t cursor = 0x8c2e783cu;
    unsigned prev = kr_read32(c, cursor);
    kr_ctx cue = *c;
    cue.resume = 0;
    cue.r[4] = command;
    /* This scratch context cannot resume. Recomp can interrupt a sound at
     * 8C177D92, after the cursor moved but before key-on. Defer the poll
     * just for this command and retain any earlier deadline. */
    uint64_t next = kr_next_event;
    kr_next_event = UINT64_MAX;
    f_8c060a60(&cue);
    if (next < kr_next_event) kr_next_event = next;
    unsigned voice = kr_read32(c, cursor);
    if (voice == prev || command < 100) return;
    if (trim) kr_mixer_level(voice, trim);  /* 0.375 dB per step */
    if (pan) kr_mixer_pan(voice, pan);
    /* FX.KAT uses 11025 Hz here, two octaves below the 44100 Hz mixer.
     * In pitch units, 7/8 speed is (1 + 768/1024) one octave lower. */
    if (eighths == 7) kr_mixer_pitch(voice, 13, 768);
    else if (eighths > 8) kr_mixer_pitch(voice, 14, (eighths-8)*128);
}

/* The loud hit and shout start together. Give their attack room, then
 * fade just their tails into the ceiling strike. Gold keeps command / 5
 * per voice at 8C2E8840. The sound table in engine/audio.c identifies
 * banks 1 and 2 as the fighters. The announcer follows on tick 31 or
 * 32 depending on which fighter hit. Check IDs before trimming voices. */
static void crossing_sound(kr_ctx *c, unsigned age) {
    int strike = age >= CROSS_CHIPS && age < CROSS_CEILING;
    int praise = age >= 31 && age <= 34;
    if (strike || praise) {
        unsigned voice = kr_read32(c, 0x8c2e783cu) % KR_MIXER_VOICES;
        unsigned id = kr_read32(c, 0x8c2e8840u + 4*voice);
        if (strike && id == 180/5) {
            unsigned trim = 6 * (age - CROSS_CHIPS + 1);
            kr_mixer_level(voice, trim);
            unsigned actor = (voice + KR_MIXER_VOICES - 1) % KR_MIXER_VOICES;
            unsigned sound = kr_read32(c, 0x8c2e8840u + 4*actor);
            if (sound < 1639) {
                unsigned bank = kr_read32(c, 0x8c2ebd50u + 16*sound);
                if (bank == 1 || bank == 2) kr_mixer_level(actor, trim);
            }
        } else if (praise && id >= 3265/5 && id <= 3310/5) {
            kr_mixer_level(voice, 12);  /* praise over the falling debris */
        }
    }
    /* The large pieces start hitting the roof after 35 ticks of flight.
     * Keep the initial fracture centered and scatter the returns 3 dB
     * either side. All four recordings stay in the shared bank. */
    switch (age) {
    case CROSS_CEILING:
        crossing_cue(c, 75, 0, 8, 0);    /* Cinder Row's quiet lead-in */
        crossing_cue(c, 545, 6, 7, 0);   /* heavy contact */
        break;
    case CROSS_CEILING + 1: crossing_cue(c, 770, 3, 7, 0); break;  /* split */
    case CROSS_CEILING + 5: crossing_cue(c, 785, 6, 10, 1); break; /* rolling stone */
    case CROSS_CHIPS + CROSS_SHORTEST_FLIGHT:
        crossing_cue(c, 775, 6, 9, 17);  /* first pieces hit the roof */
        break;
    case CROSS_JUMP + 5: crossing_cue(c, 530, 12, 8, 0); break;    /* striker jumps */
    case CROSS_JUMP + 13: crossing_cue(c, 420, 20, 8, 0); break;   /* hatch settles */
    }
}

/* A shout, praise and the ceiling can all peak together. The original
 * sound path narrows the stereo sum straight to int16. Only during the
 * crossing, bend peaks above 24576 toward 32000 with one gain for both
 * channels. No envelope state to leak across a pause or rollback. */
static void crossing_peaks(int32_t *sum, unsigned count) {
    if (!kr_ram || kr_read8(NULL, ZONE_ACTIVE) != DROWNED_LINE + 1 ||
        kr_read32(NULL, ZONE_CURRENT) != LADDER) return;
    unsigned age = kr_read8(NULL, CROSS_AGE);
    if (!age || age >= CROSS_CONTROL || kr_overlay_classic_mode()) return;
    const int64_t knee = 24576, room = 32000 - knee;
    for (unsigned i = 0; i < count; ++i, sum += 2) {
        int64_t l = sum[0], r = sum[1];
        int64_t peak = l < 0 ? -l : l, other = r < 0 ? -r : r;
        if (other > peak) peak = other;
        if (peak <= knee) continue;
        int64_t over = peak - knee;
        int64_t top = knee + over * room / (room + over);
        sum[0] = (int32_t)(l * top / peak);
        sum[1] = (int32_t)(r * top / peak);
    }
}

static void arena_select(kr_ctx *c, unsigned zone) {
    crossing_volume(c, 0);
    int was = crossing_zone(kr_read8(c, ZONE_ACTIVE) - 1u);
    if (was != crossing_zone(zone) && kr_read32(c, NIGHTS_KEY) == 0x92)
        kr_write32(c, NIGHTS_KEY, 0);
    skull_select(c, zone == SKULL);
    kr_write8(c, ZONE_ACTIVE, zone < ZONE_COUNT ? zone + 1 : 0);
    if (!was && !crossing_zone(zone)) return;
    kr_write8(c, CROSS_AGE, zone == CINDER_ROW ? CROSS_DONE : 0);
    kr_write32(c, CROSS_CLOCK, 0);
}

static uint32_t crossing_geo(kr_ctx *c) {
    if (!crossing_zone(kr_read8(c, ZONE_ACTIVE) - 1u) ||
        kr_overlay_classic_mode() || kr_read32(c, NIGHTS_KEY) != 0x92) return 0;
    uint32_t geo = kr_read32(c, NIGHTS_GEO);
    if (!kr_is_ram(geo) || (geo & 0xffffffu) > 0x1000000u - CROSS_CAP ||
        kr_read32(c, geo) != 0x76312e30u || kr_read32(c, geo + 4) != CROSS_CAP ||
        kr_read32(c, geo + 8) != 10) return 0;
    return geo;
}

typedef struct { float x, y, z; } cross_point;
typedef struct { float x, y, w, h; } cross_tile;
typedef struct {
    uint32_t mode;
    uint16_t parity, count;
    uint32_t page, reserved[5];
    struct { cross_point normal, p; float u, v; } vertex[4];
} cross_strip;
_Static_assert(sizeof(cross_strip) == 160, "NIGHTS strip format");
enum { CROSS_MAX = (CROSS_CAP - CROSS_START) / sizeof(cross_strip) };
typedef struct {
    uint8_t *data;
    unsigned page, n;
} cross_builder;

static cross_point crossing_point(int side, float x, float y, float z) {
    switch (side & 3) {
    case 1: return (cross_point){z, y, -x};
    case 2: return (cross_point){-x, y, -z};
    case 3: return (cross_point){-z, y, x};
    default: return (cross_point){x, y, z};
    }
}

/* Input order TL, BL, TR, BR in texture space. NIGHTS is negative Y up. */
static void crossing_quad(cross_builder *b, cross_point a, cross_point d,
                          cross_point e, cross_point f, cross_point n,
                          cross_tile t, int cutout) {
    if (b->n >= CROSS_MAX) return;
    float u0 = (t.x + .5f) / 512, u1 = (t.x + t.w - .5f) / 512;
    float v0 = (t.y + .5f) / 512, v1 = (t.y + t.h - .5f) / 512;
    uint32_t mode = cutout ? 0x10000u : 0;
    cross_strip s = {mode, 1, 4, mode | b->page, {0}, {
        {n, a, u0, v0}, {n, d, u0, v1}, {n, e, u1, v0}, {n, f, u1, v1}
    }};
    memcpy(b->data + CROSS_START + b->n++ * sizeof s, &s, sizeof s);
}

static void crossing_panel(cross_builder *b, int side, float l, float r, float top,
                           float bottom, float z, cross_tile t, int cutout) {
    crossing_quad(b, crossing_point(side, l, top, z), crossing_point(side, l, bottom, z),
                  crossing_point(side, r, top, z), crossing_point(side, r, bottom, z),
                  crossing_point(side, 0, 0, -1), t, cutout);
}

static void crossing_floor(cross_builder *b, float x, float z, float y, float size,
                           cross_tile t) {
    crossing_quad(b, (cross_point){x, y, z+size}, (cross_point){x, y, z},
                  (cross_point){x+size, y, z+size}, (cross_point){x+size, y, z},
                  (cross_point){0, -1, 0}, t, 0);
}

/* Leave the sight lines through the central bay open. The ribs are real
 * inset faces so that a sidestep changes the silhouette. */
static void crossing_pier(cross_builder *b, int side, float x, float z, float y,
                          float w, float height, unsigned style) {
    cross_tile t = {336 + style * 44, 376, 44, 136};
    crossing_panel(b, side, x-w, x+w, y-height, y, z, t, 0);
    int dir = x > 0 ? 1 : -1;
    float edge = dir * x - w;
    t.x += dir > 0 ? 35 : 0;
    t.w = 9;
    float a = dir > 0 ? -z - .46f : z;
    crossing_panel(b, side + dir, a, a+.46f, y-height, y, edge, t, 0);
}

/* Reserve the central third of the panorama for the fighting camera.
 * The upper and lower extension strips cover tilt, including finishers.
 * Return along the two edges of the picture to close the corners. */
static void crossing_sky(cross_builder *b, int s, int upper, float y, int travel) {
    float top = y - (upper ? 10.48f : 7.84f);
    float width = upper ? 12.25f : 14.65f;
    float bottom = top + width * (upper ? 1 : 168.0f / 256);
    float v = upper ? 168 : 0;
    for (int j = -1; j <= 1; ++j) {
        float l = j < 0 ? -18 : j > 0 ? width : -width;
        float r = j < 0 ? -width : j > 0 ? 18 : width;
        float w = j ? (r-l)*256 / width : 512;
        float u = j > 0 ? 512-w : 0;
        if (j) {
            float tmp = l;
            l = r;
            r = tmp;
        }
        crossing_panel(b, s, l, r, top, bottom, 18, (cross_tile){u,v,w,168}, 0);
        if (upper || !travel)
            crossing_panel(b, s, l, r, top, top-11, 18, (cross_tile){u,v,w,44}, 0);
        if (!upper || !travel)
            crossing_panel(b, s, l, r, bottom+8, bottom, 18, (cross_tile){u,v+151,w,17}, 0);
    }
    if (!upper && !travel) {
        for (int i = -2; i < 2; ++i)
            crossing_panel(b, s, i*8.7f, i*8.7f+8.7f, y-10.35f, y-7.5f,
                           17.4f, (cross_tile){2,0,131,20}, 0);
    }
}

static void crossing_room(cross_builder *b, int upper, float y, int travel) {
    const cross_tile deck = {upper ? 168 : 0, 336, 168, 168};
    const cross_tile lip = {upper ? 475 : 338, 494, 29, 15};
    const cross_tile rail = {upper ? 243 : 26, upper ? 369 : 365, 16, 6};
    for (int side = 0; side < 4; ++side) {
        crossing_sky(b, side, upper, y, travel);
        for (int i = -1; i <= 1; i += 2) {
            crossing_pier(b, side, i*5.1f, 7.82f, y+.22f, upper ? .5f : .8f,
                          upper ? 4.83f : 6.65f, upper ? 2 : 1);
            crossing_pier(b, side, i*3.83f, 7.6f, y+.1f, .21f,
                          upper ? 2.02f : 6.7f, upper ? 3 : 0);
        }
        for (int i = -2; i < 2; ++i) {
            float x = i*4.2f;
            crossing_panel(b, side, x, x+4.2f, y, y+.53f, 8.4f, lip, 0);
            crossing_panel(b, side, x, x+4.2f, y-.14f, y+.03f, 7.53f, rail, 0);
            if (!upper) {
                crossing_panel(b, side, x, x+4.2f, y-6.9f, y-6.34f, 7.56f, lip, 0);
                crossing_panel(b, side, x, x+4.2f, y-.22f, y+.62f, 11.5f, lip, 0);
            }
        }
    }
    if (upper && travel) return;
    for (int z = -3; z < 3; ++z)
        for (int x = -3; x < 3; ++x)
            crossing_floor(b, x*2.8f, z*2.8f, y, 2.8f, deck);
}

static void crossing_train(cross_builder *b, unsigned clock, float y) {
    /* Two coupled cars stop out of sight between runs. Use an integer
     * counter instead of integrating position between rollback frames. */
    for (int s = 0; s < 4; ++s) {
        float front = ((clock + 85*s + 140) % 530) * .203f - 18;
        for (int i = 0; i < 2; ++i) {
            float r = front - 13.94f*i, l = r - 13.8f;
            if (r < -18 || l > 18) continue;
            crossing_panel(b, s, l, r, y-3.26f, y-.12f, 11.1f,
                           (cross_tile){336,336,176,40}, 1);
        }
    }
}

/* Fine drips and spray catch the light in front of the spillway.
 * Keep them behind the train and clear of the fighting silhouette. */
static void crossing_spray(cross_builder *b, unsigned clock, float y) {
    for (int j = 0; j < 84; ++j) {
        int s = j % 4;
        unsigned i = (clock + j*43) % 60;
        float t = i / 60.f;
        float x = (j*7 % 27 - 13) * .12f;
        float h = y-3.25f + 4.5f*t*t;
        float w = .011f + (j%4)*.004f;
        crossing_panel(b, s, x-w, x+w, h-.085f-t*.21f, h, 17.55f,
                       (cross_tile){245+j%8,119,4,15}, 0);
    }
}

static void crossing_embers(cross_builder *b, unsigned clock, float y) {
    /* An amber, tapering fleck lifted by the updraught. */
    for (int j = 0; j < 96; ++j) {
        unsigned f = (clock + j*73) % 155;
        float x = (j*71 % 103 - 52)*.17f + f*.008f;
        float h = y - f*(.024f + (j % 5)*.005f);
        float w = (.011f + (j%4)*.004f) * (155-f) / 125;
        float z = 11.5f + (j%9)*.48f;
        int side = j%4;
        crossing_quad(b, crossing_point(side, x-w, h-w*2, z),
                      crossing_point(side, x, h, z),
                      crossing_point(side, x+w, h-w*5, z),
                      crossing_point(side, x+w, h-w, z),
                      crossing_point(side, 0, 0, -1),
                      (cross_tile){j%3 ? 142 : 163, j%3 ? 236 : 260, 3, 3}, 0);
    }
}

static float crossing_ease(float t) {
    return t < 0 ? 0 : t > 1 ? 1 : t*t*(3-2*t);
}

static float crossing_coord(const uint8_t *data, unsigned pos) {
    float value;
    memcpy(&value, data + pos, sizeof value);
    return value >= -8 && value <= 8 ? value : 0;
}

/* During the upward sweep the ceiling is a ring of torn metal with
 * an open centre. Do not pass a solid plane across the camera. */
static void crossing_break(cross_builder *b, int age, float rise, unsigned front) {
    float x = crossing_coord(b->data, CROSS_FOCUS_X);
    float z = crossing_coord(b->data, CROSS_FOCUS_Z);
    float y = rise-11;
    float r = .78f + 1.9f * (1 - crossing_ease((age-26)/10.f));
    for (int j = 0; j < 32; ++j) {
        int side = j / 8, col = j % 8;
        cross_point p = crossing_point(-side, x, 0, z);
        float edge = r*(1 + (j*17 % 13)*.029f);
        float a = (col-4) * .25f, c = a + .25f;
        float tilt = r*(.05f + (j%5)*.065f);
        float zh = p.z + edge;
        float inner = y - tilt;
        float l = p.x + a*edge, h = p.x + c*edge;
        cross_point u = crossing_point(side, l, inner, zh);
        cross_point v = crossing_point(side, h, inner, zh);
        /* Leave the camera-facing sector open until the lens has cleared
         * the floor. The other three sides form the splintering aperture. */
        if (age < 34 && (unsigned)side == front) continue;
        for (int row = 1; row <= 4; ++row) {
            float radius = edge + (12-edge)*row*.25f;
            cross_point left = crossing_point(side, p.x+a*radius, y, p.z+radius);
            cross_point right = crossing_point(side, p.x+c*radius, y, p.z+radius);
            float w = radius*13;
            crossing_quad(b, left, u, right, v, (cross_point){0,-1,0},
                          (cross_tile){252-w*.5f,336,w,168}, 0);
            u = left;
            v = right;
        }
        crossing_panel(b, side, l, h, inner, inner+.16f, zh,
                       (cross_tile){339,494,28,14}, 0);
    }
}

/* A turn in 64 steps. The smooth parabola keeps the rotating rubble
 * independent of the host's trigonometry library. */
static float crossing_wave(unsigned phase) {
    float x = (phase & 31) * (1.f / 16) - 1;
    return phase & 32 ? x*x - 1 : 1 - x*x;
}

/* A broken face, a dark underside and a narrow edge that catches light. */
static void crossing_chip(cross_builder *b, float x, float y, float z, int j, int tick,
                          float size) {
    unsigned angle = j * 23 + tick * (1 + j%4);
    float s = crossing_wave(angle), c = crossing_wave(angle+16);
    float p = crossing_wave(13*j + tick), q = crossing_wave(13*j + tick + 16);
    float dx = size * c, dy = size * s;
    float w = j % 4 ? .6f : .24f;
    float u = s * size * w, v = c * size * w;
    cross_point a = {x-dx*q-u, y-dy*q+v, z-size*p};
    cross_point d = {x-dx*q+u, y-dy*q-v, z-size*p};
    cross_point e = {x+dx*q-u*.5f, y+dy*q+v*.5f, z+size*p};
    cross_point f = {x+dx*q+u*.2f, y+dy*q-v*.2f, z+size*p};
    cross_point tip = {x-u*.32f, y+v*.32f, z+size*.58f};
    cross_tile chip = {j%3 ? 190 + (j*7)%83 : 30, j%3 ? 393 : 378, 19, 14};
    cross_tile edge = {j%4 ? 208 : 346, j%4 ? 369 : 492, 23, 7};
    cross_point n = {0, 0, -1};
    crossing_quad(b, a, d, e, f, n, chip, 0);
    crossing_quad(b, d, tip, f, tip, n, edge, 0);
    crossing_quad(b, a, tip, e, tip, n, (cross_tile){200,465,9,8}, 0);
}

/* Leave a buckled hatch over the shaft. The cracked metal kicks up a
 * second time as the attacker clears it, then settles flush to the deck. */
static void crossing_hatch(cross_builder *b, int age) {
    if (age < CROSS_DECK || age >= CROSS_DONE) return;
    float x = crossing_coord(b->data, CROSS_JUMP_X);
    float z = crossing_coord(b->data, CROSS_JUMP_Z);
    float open = crossing_ease((CROSS_DONE-age)/25.f);
    float kick = crossing_ease((age-CROSS_JUMP+3)/7.f) *
                 crossing_ease((CROSS_JUMP+29-age)/24.f);
    float r = (.77f + .2f*kick)*open;
    cross_point center = {x,-.011f,z}, up = {0,-1,0};
    for (int j = 0; j < 24; ++j) {
        unsigned l = j*64/24, h = (j+1)*64/24;
        float ax = crossing_wave(l), az = crossing_wave(l+16);
        float bx = crossing_wave(h), bz = crossing_wave(h+16);
        float in = (.67f + (j*13 % 7)*.037f)*r;
        float out = (1.13f + (j*17 % 11)*.023f)*r;
        float y = -.018f - (.035f + (j*13%9)*.016f + kick*(j%5)*.086f)*open;
        cross_point a = {x+ax*r,-.012f,z+az*r};
        cross_point d = {x+bx*r,-.012f,z+bz*r};
        cross_point e = {x+ax*in,y,z+az*in};
        cross_point f = {x+bx*in,y*.74f,z+bz*in};
        cross_point g = {x+ax*out,-.01f,z+az*out};
        cross_point i = {x+bx*out,-.01f,z+bz*out};
        crossing_quad(b, a, center, d, center, up, (cross_tile){4,8,10,12}, 0);
        crossing_quad(b, a, e, d, f, up, (cross_tile){14,114,6,31}, 0);
        crossing_quad(b, e, g, f, i, up, (cross_tile){180+j%7*18,350,23,52}, 0);
        if (j%3)
            crossing_quad(b, g, a, e, e, up, (cross_tile){262,395,3,43}, 0);
    }
}

static void crossing_burst(cross_builder *b, int age) {
    if (age < CROSS_CHIPS || age >= CROSS_DONE) return;
    float x0 = crossing_coord(b->data, CROSS_FOCUS_X);
    float z0 = crossing_coord(b->data, CROSS_FOCUS_Z);
    /* The first wave is dislodged by the victim. Smaller chips lift
     * as the attacker comes through and scatter across the rooftop. */
    for (int j = 0; j < 72; ++j) {
        int jump = j >= 46;
        int f = age - (jump ? CROSS_JUMP+2 : CROSS_CHIPS) - j%(jump ? 5 : 9);
        if (f < 0) continue;
        int flight = jump ? 19 + j*11%23 : CROSS_SHORTEST_FLIGHT + j*17%52;
        int bounce = 9 + j%9;
        if (f >= flight + bounce + 9) continue;
        float t = (float)f / flight;
        float h = jump ? 0 : 4.4f;
        float speed = jump ? 2.2f + (j*7%17)*.4f : 6.4f + (j*5%13)*.93f;
        float height = (1-t) * (h + speed*t);
        float size = (.045f + (j*17%13)*.011f) * (jump ? .62f : 1.f);
        if (f >= flight) {
            float k = (float)(f-flight) / bounce;
            height = k < 1 ? k*(1-k)*(.58f + (j%7)*.15f) : 0;
            size *= 1 - crossing_ease((f-flight-bounce)/9.f);
            t = 1 + (t-1)*.46f;
        }
        float radius = (.12f + t*(2.6f + (j*11%18)*.23f)) * (jump ? .48f : 1.f);
        float x = (jump ? crossing_coord(b->data, CROSS_JUMP_X) : x0) +
                  radius*crossing_wave(j*19);
        float z = (jump ? crossing_coord(b->data, CROSS_JUMP_Z) : z0) +
                  radius*crossing_wave(j*19+16)*.64f;
        crossing_chip(b, x, -height-size*.33f, z, j, f < flight+bounce ? f : flight+bounce, size);
    }
}

static float crossing_rise(unsigned age);

static void crossing_scene(kr_ctx *c, uint32_t geo, unsigned age, unsigned clock,
                           int initial, int rebuild) {
    uint32_t base = geo & 0xffffffu;
    cross_builder b = {kr_ram + base, initial ? 0u : 13u, 0};
    int travel = age && age < CROSS_DECK;
    float rise = crossing_rise(age);
    int upper = age >= CROSS_DECK;
    unsigned kept = kr_read32(c, geo + CROSS_STATIC);
    if (travel || rebuild || !kept || kept >= CROSS_MAX) {
        if (!upper) crossing_room(&b, 0, rise, age > 7);
        if (age > 7) crossing_room(&b, 1, rise-11, travel);
        if (travel && age > 7) {
            uint32_t camera = 0x8c000000u | ((kr_read32(c, 0x8c309a54u) & 0x3fffffu) << 2);
            uint32_t cx = kr_read32(c, camera + 0x54), cz = kr_read32(c, camera + 0x5c);
            float dx, dz;
            memcpy(&dx, &cx, 4);
            memcpy(&dz, &cz, 4);
            dx -= crossing_coord(b.data, CROSS_FOCUS_X);
            dz -= crossing_coord(b.data, CROSS_FOCUS_Z);
            unsigned front = fabsf(dx) > fabsf(dz) ? (dx > 0 ? 1 : 3) : (dz > 0 ? 0 : 2);
            crossing_break(&b, (int)age, rise, front);
            for (int s = 0; s < 4; ++s) {
                for (int i = -3; i < 3; ++i) {
                    float left = i*5.5f;
                    crossing_panel(&b, s, left, left+5.5f, rise-11, rise-7.5f, 16.5f,
                                   (cross_tile){0,0,130,71}, 0);
                }
            }
        }
        kr_write32(c, geo + CROSS_STATIC, travel ? 0 : b.n);
        kept = 0;
    } else {
        b.n = kept;
    }
    if (!upper) crossing_train(&b, clock, rise);
    if (age >= CROSS_CEILING) crossing_embers(&b, clock, rise-11);
    if (age < 12) crossing_spray(&b, clock, rise);
    crossing_hatch(&b, (int)age);
    crossing_burst(&b, (int)age);
    kr_write16(c, geo + CROSS_MESH + 2, b.n);
    kr_ram_written(base + CROSS_START + kept * sizeof(cross_strip),
                   (b.n - kept) * sizeof(cross_strip));
}

static void crossing_upload(kr_ctx *c, uint32_t buf) {
    if (!crossing_zone(kr_read8(c, ZONE_ACTIVE)-1u) || kr_overlay_classic_mode() ||
        kr_read32(c, NIGHTS_KEY) != 0x92) return;
    uint32_t geo = kr_read32(c, NIGHTS_GEO);
    uint32_t off = geo & 0xffffffu, pixels = buf & 0xffffffu;
    if (!kr_is_ram(geo) || !kr_is_ram(buf) || off > 0x1000000u - CROSS_CAP ||
        pixels > 0x1000000u - CROSS_TEX || pixels < off + CROSS_CAP + 64 ||
        kr_read32(c, geo) != 0x76312e30u || kr_read32(c, geo + 4) != 25792 ||
        kr_read32(c, geo + 8) != 10 || kr_read32(c, buf - 60) != 524352) return;
    memset(kr_ram + off, 0, CROSS_CAP);
    kr_ram_written(off, CROSS_CAP);
    kr_write32(c, geo, 0x76312e30u);
    kr_write32(c, geo + 4, CROSS_CAP);
    kr_write32(c, geo + 8, 10);
    for (unsigned i = 0; i <= 9; ++i) {
        uint32_t part = geo + 32 + i*32, strip = geo + 352 + i*128;
        kr_write32(c, part + 4, strip - part - 4);
        if (i == 9) break;
        /* The cloud objects continue to address these nine parts. Keep
         * their indices valid with one zero-area triangle each. */
        kr_write16(c, part + 2, 1);
        kr_write32(c, strip, 0x10000);
        kr_write16(c, strip + 6, 3);
        kr_write32(c, strip + 8, 0x10000);
    }
    crossing_scene(c, geo, kr_read8(c, CROSS_AGE), kr_read32(c, CROSS_CLOCK), 1, 1);
    memcpy(kr_ram + pixels, mkg_crossing_page, CROSS_TEX);
    kr_ram_written(pixels, CROSS_TEX);
}

static uint32_t crossing_ptr(uint32_t handle) {
    return 0x8c000000u | ((handle & 0x3fffffu) << 2);
}

/* 8C0FDEC0 is also called for other attacks. Only a normal uppercut
 * (action 265) which actually increments the other fighter's blow count
 * can break through. A block, whiff or a KO stays on the platform. */
void mkg_crossing_uppercut(kr_ctx *c) {
    uint32_t geo = crossing_geo(c);
    uint32_t proc = kr_read32(c, 0x8c2f3120u);
    unsigned other = proc == kr_read32(c, 0x8c316304u) ? 1 :
                     proc == kr_read32(c, 0x8c316308u) ? 0 : 2;
    if (!geo || kr_read8(c, CROSS_AGE) || kr_read32(c, ZONE_CURRENT) != LADDER ||
        !proc || other == 2 || kr_read32(c, crossing_ptr(proc) + 0x74) != 265 ||
        kr_read32(c, 0x8c31631cu) != 4 || kr_read32(c, 0x8c31622cu) ||
        kr_read32(c, 0x8c316238u)) {
        f_8c0fdec0(c);
        return;
    }
    uint32_t victim = crossing_ptr(kr_read32(c, 0x8c316304u + 4*other));
    uint32_t blows = kr_read32(c, victim + 0x7c);
    f_8c0fdec0(c);
    uint32_t hp = kr_read32(c, 0x8c316248u + 4*other);
    if (kr_read32(c, victim + 0x7c) != blows + 1 || kr_read32(c, 0x8c2f314cu) != 2 ||
        !hp || hp >> 31 ||
        kr_read32(c, 0x8c31622cu) || crossing_geo(c) != geo) return;
    uint32_t obj = crossing_ptr(kr_read32(c, 0x8c3162f4u + 4*other));
    kr_write32(c, geo + CROSS_FOCUS_X, kr_read32(c, obj + 0x54));
    kr_write32(c, geo + CROSS_FOCUS_Z, kr_read32(c, obj + 0x5c));
    uint32_t actor = kr_read32(c, 0x8c3162f4u + 4*(1-other));
    kr_write32(c, geo + CROSS_ATTACKER, actor);
    kr_write32(c, geo + CROSS_JUMP_X, kr_read32(c, crossing_ptr(actor) + 0x54));
    kr_write32(c, geo + CROSS_JUMP_Z, kr_read32(c, crossing_ptr(actor) + 0x5c));
    kr_write8(c, CROSS_AGE, 1);
}

extern void f_8c16b5c0(kr_ctx *);
extern void f_8c167da0(kr_ctx *);

/* Under the moving deck the lower fighter and the first shadow cannot
 * float in the path of the lens. Restore shadows when each actor appears. */
void mkg_crossing_shadow(kr_ctx *c) {
    unsigned age = kr_read8(c, CROSS_AGE);
    if (age > 6 && age < CROSS_JUMP + 5) {
        uint32_t geo = crossing_geo(c);
        if (geo) {
            unsigned side = kr_read32(c, geo + CROSS_ATTACKER) == kr_read32(c, 0x8c3162f8u);
            kr_write32(c, 0x8c33a3d8u + side*4, 0);
            if (age < CROSS_FALL - 10) kr_write32(c, 0x8c33a3d8u + (1-side)*4, 0);
        }
    }
    f_8c16b5c0(c);
}

static float crossing_float(kr_ctx *c, uint32_t addr) {
    uint32_t v = kr_read32(c, addr);
    float f;
    memcpy(&f, &v, 4);
    return f;
}

static void crossing_write(kr_ctx *c, uint32_t addr, float f) {
    uint32_t v;
    memcpy(&v, &f, 4);
    kr_write32(c, addr, v);
}

static float crossing_rise(unsigned age) {
    return 11 * crossing_ease(((int)age-4) / (float)(CROSS_DECK-4));
}

/* The attacker stays downstairs. The lip lets the player see the second
 * fighter come up from below during the first part of the real jump. */
static int crossing_lower(kr_ctx *c, uint32_t handle) {
    unsigned age = kr_read8(c, CROSS_AGE);
    if (age <= 4 || age >= CROSS_JUMP + 13 || !handle) return 0;
    uint32_t geo = crossing_geo(c);
    if (!geo || handle != kr_read32(c, geo + CROSS_ATTACKER)) return 0;
    float offset = age < CROSS_JUMP ? crossing_rise(age) :
                   3.5f * (1 - crossing_ease((age-CROSS_JUMP) / 13.f));
    uint32_t pos = crossing_ptr(handle) + 0x58;
    uint32_t y = kr_read32(c, pos);
    crossing_write(c, pos, crossing_float(c, pos) + offset);
    f_8c167da0(c);
    kr_write32(c, pos, y);
    return 1;
}

/* Follow the launch, then return to the fight camera in time for impact.
 * Camera coordinates are display-only. Keep the two pad directions, ring
 * limits and hit tests in the regular world coordinate system. */
extern void f_8c066620(kr_ctx *);
void mkg_crossing_camera(kr_ctx *c) {
    unsigned age = kr_read8(c, CROSS_AGE);
    uint32_t geo = age && age < CROSS_DONE ? crossing_geo(c) : 0;
    if (!geo) {
        f_8c066620(c);
        return;
    }
    unsigned side = kr_read32(c, geo + CROSS_ATTACKER) == kr_read32(c, 0x8c3162f8u);
    uint32_t striker = crossing_ptr(kr_read32(c, geo + CROSS_ATTACKER));
    uint32_t victim = crossing_ptr(kr_read32(c, 0x8c3162f4u + 4*(1-side)));
    uint32_t cam = crossing_ptr(kr_read32(c, 0x8c309a54u));
    uint32_t x = kr_read32(c, cam + 0x54);
    uint32_t y = kr_read32(c, cam + 0x58);
    uint32_t z = kr_read32(c, cam + 0x5c);
    float pan = crossing_ease(age / 19.f) * (.34f * crossing_ease((98-(int)age) / 35.f) +
                .15f * crossing_ease((CROSS_DONE-age) / 37.f));
    float dx = crossing_float(c, victim + 0x54) - crossing_float(c, striker + 0x54);
    float dz = crossing_float(c, victim + 0x5c) - crossing_float(c, striker + 0x5c);
    float lift = crossing_ease(age / 11.f) * crossing_ease((CROSS_FALL-(int)age) / 15.f);
    float follow = crossing_ease(((int)age-CROSS_JUMP)/15.f) *
                   crossing_ease((CROSS_CONTROL-(int)age)/17.f);
    float ease = .24f * crossing_ease(((int)age-59)/23.f) *
                 crossing_ease((CROSS_DONE-age)/33.f);
    float pad_x = (crossing_float(c, cam + 0x54) - crossing_float(c, striker + 0x54))*ease;
    float pad_z = (crossing_float(c, cam + 0x5c) - crossing_float(c, striker + 0x5c))*ease;
    float dy = crossing_float(c, victim + 0x58) + .40f - crossing_float(c, cam + 0x58);
    crossing_write(c, cam + 0x54, crossing_float(c, cam + 0x54) + dx*pan + pad_x);
    crossing_write(c, cam + 0x5c, crossing_float(c, cam + 0x5c) + dz*pan + pad_z);
    crossing_write(c, cam + 0x58, crossing_float(c, cam + 0x58) +
                   (dy < 0 ? dy*lift : 0) - follow*.37f);
    f_8c066620(c);
    kr_write32(c, cam + 0x54, x);
    kr_write32(c, cam + 0x58, y);
    kr_write32(c, cam + 0x5c, z);
}

/* Keep Gold's normal stop/pause/resume and round cues. Only the fight
 * loop on the explicitly selected room is reassigned. */
static unsigned crossing_music(kr_ctx *c, unsigned command) {
    if (command == 97 && kr_read32(c, ZONE_CURRENT) == LADDER && crossing_geo(c))
        return kr_read8(c, CROSS_AGE) < CROSS_CEILING ? 78 : 75;
    return command;
}

/* The normal 53-frame knockdown uses 8C098520. Stretch its airborne
 * portion from 48 to 80 ticks to give the camera time to follow it.
 * Hold the contact pose for two of every five ticks. Leave damage,
 * recovery animation and landing response to the original routines. */
static void crossing_flight(kr_ctx *c, uint32_t geo, unsigned age) {
    unsigned side = kr_read32(c, geo + CROSS_ATTACKER) == kr_read32(c, 0x8c3162f8u);
    unsigned t = age-1;
    if (t <= CROSS_FALL) {
        uint32_t victim = crossing_ptr(kr_read32(c, 0x8c316304u + (1-side)*4));
        uint32_t obj = crossing_ptr(kr_read32(c, 0x8c3162f4u + (1-side)*4));
        /* Their processes run in slot order. P1 can already have had a
         * turn on the impact tick. Wait for the knockdown to set gravity,
         * then keep the stock horizontal travel over the longer flight. */
        if (t <= 3 && kr_read32(c, victim + 8) == 0x8c098520u &&
            crossing_float(c, obj + 0x4c) == .008f) {
            crossing_write(c, obj + 0x4c, .0048f);
            crossing_write(c, obj + 0x6c, .6f * crossing_float(c, obj + 0x6c));
            crossing_write(c, obj + 0x74, .6f * crossing_float(c, obj + 0x74));
        }
        if ((t%5 == 1 || t%5 == 3) && kr_read32(c, victim + 8) == 0x8c098520u &&
            kr_read16(c, victim + 0x208) == 1) kr_write16(c, victim + 0x208, 2);
    }
    if (t < CROSS_CONTROL) {
        /* Ignore combat input during the crossing. Keep Start and the
         * independent menu pads live. */
        kr_write32(c, 0x8c2f3078u, kr_read32(c, 0x8c2f3078u) | 0x7f7fu);
        kr_write32(c, 0x8c2f307cu, kr_read32(c, 0x8c2f307cu) | 0x77u);
    }
}

/* After the button queue and Practice have sampled edges, the normal
 * stance reads the held stick. Give just the stance a neutral jump. The
 * scripted follow-up must not enter a special move or show an Up icon. */
extern void f_8c1581a0(kr_ctx *);
void mkg_crossing_stance(kr_ctx *c) {
    f_8c1581a0(c);
    unsigned age = kr_read8(c, CROSS_AGE);
    if (age < CROSS_JUMP || age >= CROSS_JUMP + 3 || kr_read32(c, 0x8c336970u)) return;
    uint32_t geo = crossing_geo(c);
    if (!geo || kr_read32(c, ZONE_CURRENT) != LADDER) return;
    unsigned side = kr_read32(c, geo + CROSS_ATTACKER) == kr_read32(c, 0x8c3162f8u);
    kr_write32(c, 0x8c2f3078u, kr_read32(c, 0x8c2f3078u) & ~(1u << (8*side)));
}

/* 8C0E1020 samples both controllers once per active tick, before the
 * process scheduler. This includes headless and rollback replay ticks.
 * Pause skips this call entirely. Never advance on an object draw. */
extern void f_8c0e1020(kr_ctx *);
void mkg_crossing_tick(kr_ctx *c) {
    if (!c->resume) {
        uint32_t geo = kr_read32(c, ZONE_CURRENT) == LADDER ? crossing_geo(c) : 0;
        unsigned age = 0;
        if (geo) {
            unsigned clock = kr_read32(c, CROSS_CLOCK) + 1;
            kr_write32(c, CROSS_CLOCK, clock);
            age = kr_read8(c, CROSS_AGE);
            if (age && age < CROSS_DONE) {
                if (kr_read32(c, 0x8c31631cu) != 4 || kr_read32(c, 0x8c31622cu))
                    age = CROSS_DONE;
                else {
                    ++age;
                    crossing_flight(c, geo, age);
                }
                kr_write8(c, CROSS_AGE, age);
                crossing_sound(c, age);
            }
            crossing_scene(c, geo, age, clock, 0, clock == 1 || age == CROSS_DECK);
        }
        crossing_volume(c, age);
    }
    f_8c0e1020(c);
}

#endif
