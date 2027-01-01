/* Exercise both players, the built-in robots and the optional module against blank RAM.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include <assert.h>
#include "mkg_roster.c"

static int classic, online, mixer;
static unsigned calls, extra, finished, stock;
uint64_t kr_cycles;
uint8_t *kr_ram;
uint8_t kr_ram_pages[4096];
uint16_t kr_read16_slow(kr_ctx *c, uint32_t a) {
    (void)c; (void)a; abort();
}
void kr_write16_slow(kr_ctx *c, uint32_t a, uint16_t v) {
    (void)c; (void)a; (void)v; abort();
}
/* The arcade flash sends its quad to the graphics chip through a store queue. */
static uint32_t queue[8], sent[8][8], sends;
void kr_write32_slow(kr_ctx *c, uint32_t a, uint32_t v) {
    (void)c;
    if (a == 0xff000038u || a == 0xff00003cu) { assert(v == 0x10u); return; }
    if (a < 0xe0000000u || a > 0xe000001cu) abort();
    queue[(a & 31u) / 4] = v;
}
void kr_pref(kr_ctx *c, uint32_t a) {
    (void)c;
    assert(a == 0xe0000000u && sends < 8);
    memcpy(sent[sends++], queue, sizeof queue);
}
void kr_ftrv(kr_ctx *c, int n) { (void)c; assert(!n); }   /* the camera looks straight on */
uint32_t kr_read32_slow(kr_ctx *c, uint32_t a) {
    (void)c; (void)a; abort();
}
int kr_overlay_is_player(void) { return 1; }
int kr_overlay_classic_mode(void) { return classic; }
int kr_overlay_is_online(void) { return online; }
static uint8_t shared;
static uint8_t (*probe)(void);
void kr_overlay_register_net_features(uint64_t revision, uint8_t (*cb)(void)) {
    assert(revision && cb && !probe);
    probe = cb;
}
uint8_t kr_overlay_net_features(void) { return shared; }
int kr_mixer_active(void) { return mixer; }
const int32_t *kr_mixer_detail_pcm(const int16_t *s, unsigned n) { (void)s; (void)n; return NULL; }
void kr_mixer_set_preclip(kr_mixer_preclip cb, void *user) { assert(cb && !user); }
int kr_disc_find(const char *name, uint32_t *lba, uint32_t *size) {
    (void)lba; (void)size;
    assert(!strcmp(name, "VS_SE_GE.IMG") || !strcmp(name, "CH_SEKT.KAT"));
    return 0; /* Exercise the ladder fallback crop and unavailable voice clips. */
}
uint32_t kr_disc_read(uint32_t lba, uint32_t n, uint8_t *dst) {
    (void)lba; (void)n; (void)dst; abort();
}
void mkg_enhancements_ensure_registered(void) {}
uint8_t kr_read8_slow(kr_ctx *c, uint32_t a) {
    (void)c; (void)a; abort();
}
void kr_write8_slow(kr_ctx *c, uint32_t a, uint8_t v) {
    (void)c; (void)a; (void)v; abort();
}
void kr_call(kr_ctx *c, uint32_t target) {
    static const uint32_t sequence[] = {0x8C152D40u, FN_PLAY_SFX, 0x8C088440u};
    assert(target == sequence[calls++ % 3]);
    if (target == FN_PLAY_SFX) assert(kr_read32(c, RAM_SFX_ID) == 0x320u);
}
void f_8c1528e0(kr_ctx *c) { (void)c; }
void f_8c1548c0(kr_ctx *c) { (void)c; ++stock; }
void f_8c154b60(kr_ctx *c) { (void)c; ++stock; }
void f_8c05f2c0(kr_ctx *c) { (void)c; }
/* The gate tests run against blank RAM and one synthetic page. */
const unsigned char mkg_crossing_page[CROSS_TEX] = {0xac, 0x55};
static unsigned tower_hit, tower_cues[7], tower_send, tower_sends;
static unsigned tower_trim[KR_MIXER_VOICES], tower_pan[KR_MIXER_VOICES];
static unsigned tower_speed[KR_MIXER_VOICES];
void kr_mixer_cd_send(unsigned left, unsigned right) {
    assert(left == right && left <= 15);
    tower_send = left;
    ++tower_sends;
}
void kr_mixer_level(unsigned voice, unsigned level) {
    assert(voice < KR_MIXER_VOICES);
    tower_trim[voice] = level;
}
void kr_mixer_pan(unsigned voice, unsigned pan) {
    assert(voice < KR_MIXER_VOICES);
    tower_pan[voice] = pan;
}
void kr_mixer_pitch(unsigned voice, unsigned octave, unsigned fraction) {
    assert(voice < KR_MIXER_VOICES && octave >= 13 && octave <= 14 && fraction < 1024);
    tower_speed[voice] = (1024 + fraction) >> (14 - octave);
}
void f_8c060a60(kr_ctx *c) {
    if (tower_hit == 2) {
        assert(!c->resume && stock < 7 && kr_next_event == UINT64_MAX);
        tower_cues[stock] = c->r[4];
        if (c->r[4] >= 100) {  /* CD commands don't consume an effects voice. */
            unsigned v = (kr_read32(c, 0x8c2e783c) + 1) % KR_MIXER_VOICES;
            kr_write32(c, 0x8c2e783c, v);
            kr_write32(c, 0x8c2e8840 + 4*v, c->r[4]/5);
        }
    }
    ++stock;
}
void f_8c0e1020(kr_ctx *c) { (void)c; }
void f_8c1581a0(kr_ctx *c) { (void)c; }
void f_8c16b5c0(kr_ctx *c) { (void)c; }
void f_8c066620(kr_ctx *c) { (void)c; }
void f_8c0fdec0(kr_ctx *c) {
    if (!tower_hit) return;
    unsigned other = kr_read32(c, 0x8c2f3120) == kr_read32(c, 0x8c316304);
    uint32_t proc = crossing_ptr(kr_read32(c, 0x8c316304 + 4*other));
    kr_write32(c, proc + 0x7c, kr_read32(c, proc + 0x7c) + 1);
    kr_write32(c, 0x8c2f314c, tower_hit);
}
void f_8c0689e0(kr_ctx *c) { (void)c; }
void f_8c0686e0(kr_ctx *c) { kr_write32(c, 0x8c2f311cu, 0x2f7208u / 4u); }
void f_8c0685e0(kr_ctx *c) { (void)c; }
/* Observe shared weapon data inside the guest draw, then verify that
 * a second fighter sees the original strip and the original chain. */
enum { TEST_WEAPON = 0x8c600000u, TEST_ROOT = 0x8c2fd928u, TEST_LINK = TEST_ROOT + 76 };
static int inspect_weapon, inspect_chest;
enum { TEST_SUIT = 0x8c720000u, TEST_CHEST = TEST_WEAPON + 0xb0000u };
uint64_t kr_next_event;
enum { CLOSED, MOVING, OPEN };
void f_8c169220(kr_ctx *c) {
    ++stock;
    if (inspect_chest == CLOSED) {
        assert(kr_read32(c, TEST_SUIT + 0x40) == 0x380001u);
        assert(kr_next_event == kr_cycles + 1);
        return;
    }
    /* The first strip poll would otherwise unwind the hook with the
     * cursor still inside temporary storage. */
    assert(kr_next_event > kr_cycles + 105);
    assert(kr_read32(c, TEST_SUIT + 0x40) == ((56 + CHEST_QUADS) << 16 | 1u));
    assert(TEST_SUIT + 0x44 + kr_read32(c, TEST_SUIT + 0x44) == TEST_CHEST);
    assert(kr_read32(c, TEST_CHEST) == 0x12345678u);
    chest_quad q[CHEST_QUADS];
    memcpy(q, kr_ram + (TEST_CHEST & 0xffffffu) + (0xc780 - 0x2a40), sizeof q);
    for (unsigned i = 0; i < CHEST_QUADS; ++i)
        assert(q[i].header[1] == 0x40000u && q[i].header[2] == 6);
    /* The upper and lower lips move apart and project beyond the bore. */
    if (inspect_chest == OPEN) {
        assert(q[1].v[2].y + .2f < q[6].v[2].y);
        assert(q[1].v[2].z < -.26f && q[6].v[2].z < -.26f);
    } else {
        assert(q[1].v[2].y + .2f > q[6].v[2].y);
        assert(q[1].v[2].z > -.27f && q[1].v[2].z < -.26f);
    }
}

static unsigned draw_light;
void f_8c167da0(kr_ctx *c) {
    draw_light = kr_read32(c, 0x8c337930);
    ++stock;
    if (!inspect_weapon) return;
    fork_vertex mesh[FORK_COUNT];
    memcpy(mesh, kr_ram + (TEST_WEAPON & 0xffffffu) + 0xd0320, sizeof mesh);
    if (inspect_weapon == 1 || inspect_weapon == 3) {
        int upper = 0, center = 0, lower = 0;
        for (unsigned i = 0; i < FORK_COUNT; ++i) {
            if (mesh[i].z < .23f) continue;
            upper |= mesh[i].y > .1f;
            lower |= mesh[i].y < -.1f;
            center |= mesh[i].y == 0 && mesh[i].z > .3f;
        }
        assert(upper && center && lower);
        assert(kr_read32(c, TEST_LINK) == 0 && kr_read32(c, TEST_LINK + 36) == 0x15c30bu);
        if (inspect_weapon == 1) {
            assert(kr_bits_f(kr_read32(c, TEST_WEAPON + 0xd1c14u)) < -.5f);
        } else {
            assert(kr_read32(c, TEST_WEAPON + 0xb60) == ROPE_FACES << 16);
            uint32_t offset = 0xb64u + kr_read32(c, TEST_WEAPON + 0xb64);
            assert(offset + sizeof(rope_strip) * ROPE_FACES == 0xd0300u);
            rope_strip wave;
            memcpy(&wave, kr_ram + (TEST_WEAPON & 0xffffffu) + offset, sizeof wave);
            int above = 0, below = 0;
            for (unsigned j = 0; j <= ROPE_STEPS; ++j) {
                float y = wave.vertices[2*j].y;
                if (!j || j == ROPE_STEPS) assert(y == 0);
                above |= y > .05f;
                below |= y < -.05f;
            }
            assert(above && below);
        }
    } else {
        assert(mesh[0].z == 0 && kr_read32(c, TEST_LINK) == 99);
    }
}
static uint32_t input_table, drawn_frame, drawn_record, drawn_color;
static uint32_t spear_pos[3], pose_clip, pose_frame, hit_response, hit_damage;
void f_8c0e3480(kr_ctx *c) { ++stock; input_table = c->r[4]; }
static uint32_t drawn_size, drawn_pivot, drawn_strip, inspect_uv;
void f_8c02aa40(kr_ctx *c) {
    /* The real copy consumes argument registers before the header is sent. */
    ++stock;
    c->r[4] += c->r[6];
    c->r[6] = 0;
}
void f_8c169c80(kr_ctx *c) {
    if (inspect_uv) {
        assert(kr_read32(c, inspect_uv + 120) == kr_f_bits(.5f + .5f / 512));
        assert(kr_read32(c, inspect_uv + 60) == kr_f_bits(.5f / 512));
    }
    if (kr_is_ram(c->r[4])) {
        drawn_size = kr_read32(c, c->r[4] + 4);
        drawn_pivot = kr_read32(c, c->r[4] + 8);
        drawn_strip = kr_read32(c, c->r[4] + 12);
    }
    ++stock;
    drawn_frame = c->r[7];
    drawn_record = c->r[4];
    drawn_color = kr_read32(c, 0x8c337c88u);
}
void f_8c067780(kr_ctx *c) {
    ++stock;
    uint32_t tip = 0x8c000000u + 4 * kr_read32(c, 0x8c2f3104u);
    for (unsigned i = 0; i < 3; ++i) spear_pos[i] = kr_read32(c, tip + 84 + 4*i);
}
void f_8c068f40(kr_ctx *c) {
    ++stock;
    uint32_t body = 0x8c000000u + 4 * kr_read32(c, 0x8c2f311cu);
    pose_clip = kr_read32(c, body + 36);
    pose_frame = kr_read32(c, body + 40);
}
void f_8c14a2c0(kr_ctx *c) {
    ++stock;
    hit_response = kr_read32(c, 0x8c32df04u);
    hit_damage = kr_read32(c, 0x8c32df08u);
}
void f_8c05e320(kr_ctx *c) { (void)c; ++stock; }
void f_8c155120(kr_ctx *c) { (void)c; stock = 1; }
void f_8c155560(kr_ctx *c) { (void)c; stock = 2; }
void f_8c1551e0(kr_ctx *c) { assert(kr_read32(c, RAM_P1_HIDMODE)); finished = 1; }
void f_8c155620(kr_ctx *c) { assert(kr_read32(c, RAM_P2_HIDMODE)); finished = 2; }
#ifdef MKG_EXTRA_FIGHTER
void mkg_extra_confirm(kr_ctx *c, unsigned player) {
    assert(c && !classic && !online);
    extra = player + 1;
}
#endif

static void move(kr_ctx *c, int player, int direction, unsigned expected) {
    unsigned before = calls;
    assert(handle_dir(c, player, direction));
    assert(rs.hidden_slot[player] == expected && calls == before + 3);
}

static void check_player(int p, unsigned count) {
    static const unsigned ids[] = {15, 17, 22, 4, 0};
    static const unsigned above[] = {17, 18, 19, 20, 16};
    static const unsigned below[] = {22, 22, 23, 24, 21};
    kr_ctx ctx = {0};
    uint32_t slot = p ? RAM_P2_SLOT : RAM_P1_SLOT;
    uint32_t fighter = p ? RAM_P2_FIGHTER : RAM_P1_FIGHTER;
    uint32_t hid = p ? RAM_P2_HIDMODE : RAM_P1_HIDMODE;
    void (*confirm)(kr_ctx *) = p ? mkg_roster_p2_confirm : mkg_roster_p1_confirm;
    memset(&rs, 0, sizeof rs);
    kr_write32(&ctx, slot, 16);
    classic = 1;
    rs.pick[p].hidden = rs.hidden_slot[p] = 4;
    assert(!mkg_cyber_selected(p) && row5_count() == 3);
    assert(!handle_dir(&ctx, p, 1));
    stock = 0;
    confirm(&ctx);
    assert(stock == (unsigned)p + 1 && !rs.pick[p].hidden);
    classic = 0;
    assert(row5_count() == count);
    /* Stale locks cannot expose built-ins in a module build or its local slot online. */
    if (count < 5) {
        for (unsigned i = 4; i <= 5; ++i) {
            rs.pick[p].hidden = rs.hidden_slot[p] = i;
            assert(mkg_robot_id(p) == UINT32_MAX && !mkg_cyber_selected(p));
            if (i > count) {
                stock = 0;
                confirm(&ctx);
                assert(stock == (unsigned)p + 1 && !rs.pick[p].hidden);
            }
        }
    }
    rs.hidden_slot[p] = rs.pick[p].hidden = 0;
    move(&ctx, p, 1, count == 5 ? 5 : 1);
    if (count == 5) move(&ctx, p, 3, 1);
    move(&ctx, p, 2, count);
    move(&ctx, p, 3, 1);
    for (unsigned i = 1; i <= count; ++i) {
        kr_write32(&ctx, fighter, 99);
        assert(kr_read32(&ctx, slot) == above[i - 1]);
        stock = extra = finished = 0;
        confirm(&ctx);
        assert(!stock && !kr_read32(&ctx, hid));
        if (count == 4 && i == 4) {
            assert(extra == (unsigned)p + 1 && !finished);
            assert(kr_read32(&ctx, fighter) == 99);
            assert(!mkg_cyber_selected(p));
        } else {
            assert(finished == (unsigned)p + 1 && !extra);
            assert(kr_read32(&ctx, fighter) == ids[i - 1]);
            assert(rs.pick[p].hidden == i);
            assert(mkg_robot_id(p) == (i >= 4 ? ids[i - 1] : UINT32_MAX));
            assert(cyber_player(&ctx, p) == (i >= 4));
        }
        move(&ctx, p, 0, 0);
        assert(kr_read32(&ctx, slot) == above[i - 1]);
        move(&ctx, p, 1, i);
        move(&ctx, p, 1, 0);
        assert(kr_read32(&ctx, slot) == below[i - 1]);
        kr_write32(&ctx, slot, above[i - 1]);
        move(&ctx, p, 1, i);
        if (i < count) move(&ctx, p, 3, i + 1);
    }
    for (unsigned bar = 21; bar <= 24; ++bar) {
        move(&ctx, p, 1, 0);
        kr_write32(&ctx, slot, bar);
        unsigned target = bar == 21 && count == 5 ? 5 : bar - 20;
        move(&ctx, p, 0, target > count ? count : target);
    }
    assert(!rs.hidden_slot[1 - p] && !rs.pick[1 - p].hidden);
}

/* Stand in for retail callbacks, observing the temporary label during layout. */
static const char *expected_label;
void f_8c15cca0(kr_ctx *c) {
    uint32_t label = kr_read32(c, RAM_BLOOD_LABEL);
    if (!expected_label) assert(label == 0x8c3377d0u);
    else {
        assert(label == RAM_BLOOD_TEXT);
        assert(!strcmp((char *)kr_ram + (label & 0xffffffu), expected_label));
    }
}
void f_8c15ca00(kr_ctx *c) {
    kr_write8(c, RAM_BLOOD_ON, !kr_read8(c, RAM_BLOOD_ON));
}

static void check_controls(int network) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    online = network;
    classic = 0;
    kr_write8(&c, RAM_BLOOD_ON, 1);
    kr_write32(&c, RAM_BLOOD_LABEL, 0x8c3377d0u);
    /* The save byte remains boolean. Only this row changes during layout. */
    static const char *labels[] = {NULL, "Blood On  Cyborg Oil", "Blood On  Cyborg Red"};
    unsigned state = 1;
    for (unsigned i = 0; i <= 6; ++i) {
        expected_label = labels[state];
        mkg_options_refresh(&c);
        assert(kr_read32(&c, RAM_BLOOD_LABEL) == 0x8c3377d0u);
        assert(kr_read8(&c, RAM_BLOOD_ON) == (state != 0));
        if (state) assert(rs.red_blood == (state == 2));
        if (i == 6) break;
        c.pr = i < 3 ? OPTIONS_RIGHT_PR : OPTIONS_LEFT_PR;
        state = (state + (i < 3 ? 1 : 2)) % 3;
        mkg_options_blood(&c);
    }
    expected_label = NULL;
    classic = 1;
    mkg_options_refresh(&c);
    mkg_options_blood(&c);
    assert(!kr_read8(&c, RAM_BLOOD_ON));
    mkg_options_blood(&c);
    assert(kr_read8(&c, RAM_BLOOD_ON) == 1 && !rs.red_blood);
    classic = 0;
    /* Run is a normal confirmation again and cannot change either blood setting. */
    for (unsigned red = 0; red < 2; ++red) {
        rs.red_blood = red;
        kr_write32(&c, 0x8c2f307cu, ~0x44u);
        mkg_roster_frame_tick(&c);
        stock = 0;
        c.pr = 0x8c0e1e2au;
        mkg_roster_p1_tick(&c);
        c.pr = 0x8c0e298au;
        mkg_roster_p2_tick(&c);
        kr_write32(&c, 0x8c2f307cu, ~0u);
        mkg_roster_frame_tick(&c);
        assert(stock == 2 && rs.red_blood == red);
    }
}

/* A heavy knockdown allocates a new object. AR6 owns it at entry and
 * points to the new mark at return. The generic emitter owner in AR4 may
 * still name the other fighter. Exercise both roles for every fighter. */
static void check_landing_mark(kr_ctx *c, unsigned side, unsigned expected) {
    uint32_t caller = c->pr;
    kr_write32(c, 0x8c2f311cu, 90 + side);
    kr_write32(c, 0x8c2f3114u, 90 + (1-side));
    kr_write32(c, 0x8c2f3130u, 0x31b538u / 4);
    c->pr = 0x8c093ff2;
    mkg_cyber_particle_spawn(c);
    assert(rs.particle[0] == expected);
    kr_write32(c, 0x8c2f3104, 0x2f7208u / 4);
    kr_write32(c, 0x8c2f7208u + 48, 604);
    kr_write32(c, 0x8c337930, 192);
    mkg_cyber_particle_draw(c);
    assert(draw_light == (expected ? 6u : 192u));
    assert(kr_read32(c, 0x8c337930) == 192);
    /* A dust ring or a different script using this slot stays untinted. */
    kr_write32(c, 0x8c2f7208u + 48, 610);
    mkg_cyber_particle_draw(c);
    assert(draw_light == 192);
    kr_write32(c, 0x8c2f311cu, 90 + side);
    kr_write32(c, 0x8c2f3130u, 0x31b4acu / 4);
    mkg_cyber_particle_spawn(c);
    assert(!rs.particle[0]);
    c->pr = caller;
    kr_write32(c, 0x8c2f3114u, 90 + side);
    kr_write32(c, 0x8c2f3130u, 0x309d3cu / 4u);
}

static void check_all_victims(int network) {
    kr_ctx c = {0};
    c.pr = 0x8c073422u;
    online = network;
    classic = 0;
    kr_write32(&c, 0x8c2f3130u, 0x309d3cu / 4u);
    for (unsigned p = 0; p < 2; ++p) {
        memset(&rs, 0, sizeof rs);
        kr_write32(&c, 0x8c3162f4u, 90);
        kr_write32(&c, 0x8c3162f8u, 91);
        kr_write32(&c, 0x8c2f3114u, 90 + p);
        /* A robot opponent must never determine the victim's blood. */
        kr_write32(&c, RAM_P1_FIGHTER + 8 * (1 - p), 22);
        for (unsigned red = 0; red < 2; ++red) {
            rs.red_blood = red;
            rs.pick[p].hidden = rs.human[p] = 0;
            for (unsigned id = 0; id < 26; ++id) {
                kr_write32(&c, RAM_P1_FIGHTER + 8 * p, id);
                mkg_cyber_particle_spawn(&c);
                assert(rs.particle[0] == (!red && (id == 20 || id == 22) ? ROBOT_OIL : 0));
                check_landing_mark(&c, p, rs.particle[0]);
            }
#ifndef MKG_EXTRA_FIGHTER
            for (unsigned variant = 0; variant < 4; ++variant) {
                rs.pick[p].hidden = variant == 0 ? EXTRA_SLOT : SMOKE_SLOT;
                rs.robot_color[p] = variant == 2;
                rs.human[p] = variant == 3;
                kr_write32(&c, RAM_P1_FIGHTER + 8 * p, variant == 0 ? 4 : 0);
                mkg_cyber_particle_spawn(&c);
                assert(rs.particle[0] == (!red && variant != 3 ? ROBOT_OIL : 0));
                check_landing_mark(&c, p, rs.particle[0]);
            }
#endif
        }
    }
}

static void check_effects(void) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    c.pr = 0x8c073422u;
    kr_write32(&c, 0x8c2f3130u, 0x309d3cu / 4u);
    kr_write32(&c, 0x8c2f3114u, 99);
    kr_write32(&c, 0x8c3162f8u, 99);
    kr_write32(&c, RAM_P2_FIGHTER, 20);
    mkg_cyber_particle_spawn(&c);
    assert(rs.particle[0] == ROBOT_OIL);
    kr_write32(&c, RAM_P2_FIGHTER, 22);
    mkg_cyber_particle_spawn(&c);
    assert(rs.particle[0] == ROBOT_OIL);
    rs.red_blood = 1;
    mkg_cyber_particle_spawn(&c);
    assert(!rs.particle[0]);
    rs.red_blood = 0;
    kr_write32(&c, RAM_P2_FIGHTER, 0);
    mkg_cyber_particle_spawn(&c);
    assert(!rs.particle[0]); /* Ordinary Scorpion. */
#ifndef MKG_EXTRA_FIGHTER
    rs.pick[1].hidden = SMOKE_SLOT;
    mkg_cyber_particle_spawn(&c);
    assert(rs.particle[0] == ROBOT_OIL);
    rs.red_blood = 1;
    c.pr = 0x8c093ca6u;
    kr_write32(&c, 0x8c2f3130u, 0x31b4d8u / 4u);
    mkg_cyber_particle_spawn(&c);
    assert(rs.particle[0] == ROBOT_SMOKE);
    c.pr = 0;
    mkg_cyber_particle_spawn(&c);
    assert(!rs.particle[0]); /* Slot reused by another particle. */
    stock = 0;
    c.r[4] = 26;
    c.pr = 0x8c08dc84u;
    mkg_cyber_movie(&c);
    assert(!stock);
    c.pr = 0;
    mkg_cyber_movie(&c);
    assert(stock == 1);
#endif
    assert(smoke_palette(0xffff, 1, 1) == 0xffff);
    assert(smoke_palette(0xfc00, 0, 1) == smoke_palette(0xfc00, 0, 0));
    assert(smoke_palette(0xfc00, 1, 1) != smoke_palette(0xfc00, 0, 1));
}

#ifndef MKG_EXTRA_FIGHTER
/* Emulate the final phase of the guest task without another cursor tick. */
void f_8c155b40(kr_ctx *c) {
    unsigned p = kr_read32(c, 0x8c00400c) - 0x238u;
    assert(p < 2);
    kr_write32(c, RAM_P1_COSTUME + 4 * p, 1);
    kr_write32(c, 0x8c004084, 0);
}

/* One retail task turns the shared portrait. Either player can arrive
 * second, with a different starting color, or leave before it lands. */
static void check_shared_turn(unsigned p) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    uint32_t counter = RAM_P1_COSTUME + 4 * p;
    uint32_t other = RAM_P1_COSTUME + 4 * (1 - p);
    for (unsigned side = 0; side < 2; ++side) {
        kr_write32(&c, RAM_P1_SLOT + 4 * side, 16);
        kr_write32(&c, RAM_P1_STATE + 4 * side, 0);
        kr_write32(&c, RAM_P1_HIDMODE + 4 * side, 0);
        rs.hidden_slot[side] = SMOKE_SLOT;
    }
    kr_write32(&c, 0x8c2f3120, 0x1000);
    kr_write32(&c, 0x8c2f3104, 0x1000);
    kr_write32(&c, 0x8c004008, 0x8c155b40);
    kr_write32(&c, 0x8c00400c, 0x239 - p);
    kr_write32(&c, 0x8c2f3138, 0x239 - p);
    kr_write32(&c, 0x8c2f3128, 1);
    kr_write32(&c, 0x8c2f3100, 0);
    share_turn(&c, p);
    assert(!rs.cursor[p].flip_slot); /* A regular confirm. */
    kr_write32(&c, 0x8c2f3100, p ? 32 : 4);
    classic = 1;
    share_turn(&c, p);
    classic = 0;
    assert(!rs.cursor[p].flip_slot);
    kr_write32(&c, RAM_P1_HIDMODE + 4 * p, 1);
    rs.hidden_slot[p] = 0;
    share_turn(&c, p);
    assert(!rs.cursor[p].flip_slot);
    rs.hidden_slot[p] = SMOKE_SLOT;
    share_turn(&c, p);
    assert(rs.cursor[p].flip_slot == (SHARED_TURN | 25));
    finish_shared_turn(&c, p, 0);
    kr_write32(&c, RAM_P1_HIDMODE + 4 * p, 0);
    for (unsigned before = 0; before < 5; ++before) {
        kr_write32(&c, counter, before & 3);
        kr_write32(&c, other, 0);
        kr_write32(&c, 0x8c004084, 3);
        if (p) mkg_roster_p2_tick(&c);
        else mkg_roster_p1_tick(&c);
        assert(rs.cursor[p].flip_slot == (SHARED_TURN | 25));
        assert(kr_read32(&c, counter) == (before & 3));
        mkg_roster_flip(&c);
        unsigned after = before < 3 ? before + 1 : 0;
        assert(!rs.cursor[p].flip_slot && kr_read32(&c, other) == 1);
        assert(kr_read32(&c, counter) == after && rs.robot_color[p] == after);
        assert(rs.meat[p] == (before == 3 ? 25 : 0));
    }
    share_turn(&c, p);
    finish_shared_turn(&c, p, 0);
    assert(!rs.cursor[p].flip_slot && !kr_read32(&c, counter));
    share_turn(&c, p);
    rs.hidden_slot[p] = 1;
    finish_shared_turn(&c, p, 1);
    assert(!rs.cursor[p].flip_slot && !kr_read32(&c, counter));
    kr_write32(&c, 0x8c2f3128, 0);
    kr_write32(&c, 0x8c2f3100, 0);
    kr_write32(&c, other, 0);
    memset(&rs, 0, sizeof rs);
}

static void check_smoke_preview(unsigned p) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    portrait_tex[SMOKE_PORTRAIT] = 1;
    portrait_tex[SMOKE_PORTRAIT + 1] = 2;
    portrait_tex[HUMAN_PORTRAIT] = 3;
    portrait_tex[SMOKE_PORTRAIT + 2] = 4;
    portrait_tex[SMOKE_PORTRAIT + 3] = 5;
    rs.hidden_slot[p] = rs.pick[p].hidden = SMOKE_SLOT;
    rs.human[p] = 1;
    assert(robot_tile(SMOKE_SLOT) == 3);
    rs.hidden_slot[1 - p] = SMOKE_SLOT;
    assert(robot_tile(SMOKE_SLOT) == 1);
    kr_write32(&c, 0x8c2f3120, 0x1000);
    kr_write32(&c, 0x8c00400c, 0x238u + 1 - p);
    kr_write32(&c, 0x8c004084, 3);
    rs.cursor[1 - p].flip_slot = SMOKE_SLOT;
    mkg_roster_flip(&c);
    assert(!rs.cursor[1 - p].flip_slot && robot_tile(SMOKE_SLOT) == 2);
    rs.human[p] = 0;
    rs.robot_color[p] = 1;
    rs.robot_color[1 - p] = 0;
    assert(robot_tile(SMOKE_SLOT) == 1);
    rs.hidden_slot[1 - p] = 0;
    assert(robot_tile(SMOKE_SLOT) == 2);
    for (unsigned i = SMOKE_PORTRAIT; i <= HUMAN_PORTRAIT; ++i) portrait_tex[i] = 0;
}

/* A valid mechanical cue must take the same guest path on both peers even
 * when only one can play the sample. Offline, unavailable audio falls back. */
static void check_robot_cue(kr_ctx *c, unsigned speaker) {
    const uint32_t row = 0x8c32b7b0u;
    kr_write32(c, 0x8c32ba98u, row);
    kr_write32(c, 0x8c2f3104u, row);
    kr_write32(c, row, 1);
    kr_write32(c, row + 48, 7375); /* First mechanical combat clip. */
    kr_write8(c, 0x8c3369a7u, 10);
    c->pr = 0x8c12ffb8u;
    for (unsigned mode = 0; mode < 3; ++mode) {
        mixer = mode != 0;
        robot_length[4] = mode != 1; /* Mode 1 must try the absent sound bank. */
        memset(&robot_audio, 0, sizeof robot_audio);
        stock = 0;
        mkg_cyber_voice(c);
        assert(stock == (!online && mode != 2));
        assert(!!robot_audio.player[speaker].gain == (mode == 2));
        assert(!robot_audio.player[1 - speaker].gain);
    }
    robot_length[4] = 0;
    memset(&robot_audio, 0, sizeof robot_audio);
    kr_write8(c, 0x8c3369a7u, 0);
    kr_write32(c, 0x8c32ba98u, 0);
    kr_write32(c, 0x8c2f3104u, 0);
}

static void check_human_smoke(unsigned p) {
    kr_ctx c = {0};
    unsigned other = 1 - p, hid = RAM_P1_HIDMODE + 4 * p;
    uint32_t run_bit = p ? 0x40u : 4u, block_bit = p ? 0x2000u : 0x20u;
    void (*confirm)(kr_ctx *) = p ? mkg_roster_p2_confirm : mkg_roster_p1_confirm;
    memset(&rs, 0, sizeof rs);
    classic = 0;
    kr_write32(&c, RAM_P1_SLOT + 4 * p, 23);
    kr_write32(&c, hid, 1);
    move(&c, p, 0, 3);
    move(&c, p, 3, 4);
    move(&c, p, 3, 5);
    /* Neither a Run tap nor the secret combination affects blood. */
    kr_write32(&c, 0x8c2f3078u, ~0u);
    kr_write32(&c, 0x8c2f307cu, ~run_bit);
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood);
    kr_write32(&c, 0x8c2f307cu, ~0u);
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood);
    kr_write32(&c, 0x8c2f307cu, ~run_bit);
    mkg_roster_frame_tick(&c);
    kr_write32(&c, RAM_P1_COSTUME + 4 * p, 1); /* Flip to the other masked suit. */
    kr_write32(&c, 0x8c2f3078u, ~block_bit);
    mkg_roster_frame_tick(&c);
    confirm(&c);
    assert(human_smoke(&c, p) && rs.robot_color[p] == 1 && !rs.human[other]);
    assert(kr_read32(&c, hid) == 1 && mkg_robot_id(p) == 0 && robot_key(p) == HUMAN_ALT_KEY);
    kr_write32(&c, 0x8c2f307cu, ~0u);
    kr_write32(&c, 0x8c2f3078u, ~0u);
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood && human_smoke(&c, p));
    char json[512];
    mkg_roster_agent_state(&c, json, sizeof json);
    assert(strstr(json, "\"smoke_human\""));

    /* Same underlying fighter on both sides. Blood and voice must follow
     * the victim or speaker, even with the opposite actor in the register. */
    rs.pick[other].hidden = SMOKE_SLOT;
    kr_write32(&c, RAM_P1_FIGHTER + 8 * other, 0);
    mixer = 1;
    for (unsigned side = 0; side < 2; ++side) {
        kr_write32(&c, 0x8c3162f4u + 4 * side, 90 + side);
        kr_write32(&c, 0x8c316304u + 4 * side, 0x5000 + side * 64);
    }
    for (unsigned side = 0; side < 2; ++side) {
        kr_write32(&c, 0x8c2f3114u, 90 + side);
        kr_write32(&c, 0x8c2f3130u, 0x309d3cu / 4);
        c.pr = 0x8c073422u;
        mkg_cyber_particle_spawn(&c);
        assert(rs.particle[0] == (side == p ? 0 : ROBOT_OIL));
        kr_write32(&c, 0x8c2f3130u, 0x31b4d8u / 4);
        c.pr = 0x8c093ca6u;
        mkg_cyber_particle_spawn(&c);
        assert(rs.particle[0] == ROBOT_SMOKE);
        kr_write32(&c, 0x8c2f3120u, 0x5000 + side * 64);
        kr_write32(&c, 0x8c2f311cu, 91 - side);
        unsigned speaker = 2;
        assert(mkg_cyber_voice_group(&c, &speaker) == (side == p ? -1 : 0));
        if (side != p) assert(speaker == side);
        stock = 0;
        c.pr = 0x8c130258u;
        mkg_cyber_voice(&c);
        assert(stock == (side == p));
        if (side == p) {
            c.pr = 0x8c12ffb8u;
            mkg_cyber_voice(&c);
            assert(stock == 2);
        } else check_robot_cue(&c, side);
    }
    mixer = 0;
    kr_write32(&c, RAM_P1_COSTUME + 4 * p, 0);
    /* All three pieces of the secret are required, on the same side. */
    for (unsigned missing = 0; missing < 3; ++missing) {
        kr_write32(&c, hid, missing != 0);
        kr_write32(&c, 0x8c2f3078u, missing == 1 ? block_bit : ~block_bit);
        kr_write32(&c, 0x8c2f307cu, missing == 2 ? run_bit : ~run_bit);
        confirm(&c);
        assert(!rs.human[p] && !rs.robot_color[p]);
    }
    kr_write32(&c, hid, 0);
    kr_write32(&c, 0x8c2f3078u, ~0u);
    kr_write32(&c, 0x8c2f307cu, ~0u);
}

static void check_human_texture(void) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    rs.pick[0].hidden = SMOKE_SLOT;
    rs.human[0] = 1;
    kr_write32(&c, RAM_P1_FIGHTER, 0);
    uint32_t buf = 0x8ca00040u;
    kr_write32(&c, buf - 64, 0x76312e30u);
    kr_write32(&c, buf - 60, 0x40040u);
    kr_write32(&c, buf - 32, 0x01000200u);
    c.r[5] = buf;
    c.pr = 0x8c0618e0u;
    for (unsigned i = 0; i < 3; ++i) {
        unsigned page = i == 2 ? 8 : 6;
        unsigned key = i == 2 ? VS_SZ : i ? SZ_MASKED_ALT : SZ_MAIN;
        uint32_t cache = 0x8c2f2154u + 4 * page;
        uint32_t face = buf + 2 * (i == 2 ? 24 * 512 + 72 :
                                   i ? 142 * 512 + 436 : 132 * 512 + 180);
        c.r[4] = page;
        kr_write16(&c, buf, 0x801f);
        kr_write16(&c, face, 0xfc00);
        kr_write16(&c, face + 16 * 1024, 0xb100);
        kr_write32(&c, cache, key);
        mkg_cyber_upload(&c);
        assert(kr_read16(&c, buf) == 0x801f && kr_read16(&c, face) == 0xfc00);
        kr_write32(&c, cache, HUMAN_KEY | key);
        mkg_cyber_upload(&c);
        assert(kr_read16(&c, buf) == human_gray(0x801f) && human_gray(0x801f) != 0x801f);
        assert(kr_read16(&c, face) == 0x8000);
        if (i < 2) assert(kr_read16(&c, face + 16 * 1024) == 0xb100);
    }
}

static void check_pair(unsigned smoke, unsigned costume) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    kr_write32(&c, RAM_P1_SLOT, smoke ? 20 : 16);
    kr_write32(&c, RAM_P2_SLOT, smoke ? 16 : 20);
    move(&c, 0, 1, smoke ? 4 : 5);
    move(&c, 1, 1, smoke ? 5 : 4);
    kr_write32(&c, RAM_P1_COSTUME + 4 * smoke, costume);
    kr_write32(&c, RAM_P1_COSTUME + 4 * (1 - smoke), 1);
    mkg_roster_frame_tick(&c);
    assert(rs.robot_color[smoke] == costume && rs.robot_color[1-smoke] == 1);
    mkg_roster_p1_confirm(&c);
    mkg_roster_p2_confirm(&c);
    assert(mkg_robot_id(smoke) == 0 && mkg_robot_id(1-smoke) == 4);
    assert(cyber_player(&c, 0) && cyber_player(&c, 1));
    char json[512];
    mkg_roster_agent_state(&c, json, sizeof json);
    static const char *const names[] = {
        "\"smoke\"", "\"smoke_purple\"", "\"smoke_silver\"", "\"smoke_violet\""
    };
    assert(strstr(json, "\"cyber_sub_zero\"") && strstr(json, names[costume]));
    kr_write32(&c, RAM_P1_STATE, 1);
    kr_write32(&c, RAM_P2_STATE, 1);
    kr_write32(&c, RAM_P1_COSTUME + 4 * smoke, costume ^ 1u);
    mkg_roster_frame_tick(&c);
    assert(rs.robot_color[smoke] == costume && rs.robot_color[1-smoke] == 1);
    assert(!handle_dir(&c, smoke, 3));
    kr_write32(&c, RAM_P1_STATE, 0);
    kr_write32(&c, RAM_P2_STATE, 0);
}
#endif

/* Exercise the move hooks through their guest callbacks. The opponent has
 * a separate actor and process even when both fighters share an ID. */
static uint32_t actor_handle(unsigned p) { return 0x2f7208u / 4 + 33 * (1 + p); }
static uint32_t process_handle(unsigned p) { return 0x1000u + 100 * p; }

static uint32_t dispatch_move(kr_ctx *c, uint32_t table) {
    stock = 0;
    c->r[4] = table;
    mkg_special_input(c);
    assert(stock == 1);
    return input_table;
}

static void check_move_lists(kr_ctx *c, unsigned p, unsigned id, int smoke, int cyber) {
    /* Synthetic records, with a canary after Sektor's first move. */
    const uint32_t sektor = 0x8c323a0cu, kick = id ? 0x8c32359cu : 0x8c323434u;
    const uint32_t punch = 0x8c32353cu;
    kr_write32(c, SPECIAL_LK + 22*4, sektor);
    kr_write32(c, SPECIAL_LK + 4*id, kick);
    kr_write32(c, SPECIAL_LP + 16, punch);
    for (unsigned i = 0; i < 40; i += 4) {
        kr_write32(c, sektor + i, 100 + i);
        kr_write32(c, kick + i, i == 24 ? 0 : 200 + i);
        kr_write32(c, punch + i, i == 36 ? 0 : 300 + i);
    }
    kr_write32(c, punch + 32, MKG_CLONE_COMMAND);
    kr_write32(c, 0x8c3227f0u, 0x8c32302cu);
    uint8_t before[0x1400];
    memcpy(before, kr_ram + 0x322700, sizeof before);
    c->pr = p ? 0x8c0e3426u : 0x8c0e3388u;
    kr_write32(c, 0x8c2f313cu, id);
    kr_write32(c, 0x8c2f3078u, ~0u);
    kr_write32(c, 0x8c2f307cu, ~0u);
    uint32_t lk = dispatch_move(c, SPECIAL_LK);
    uint32_t lp = dispatch_move(c, SPECIAL_LP);
    uint32_t cell = 0x8c00eec0u + 144*p;
    if (cyber) {
        assert(lp + 16 == cell && kr_read32(c, cell) == cell + 4);
        for (unsigned i = 0; i < 40; i += 4)
            assert(kr_read32(c, cell + 4 + i) ==
                   (i == 32 ? MKG_BOMB_COMMAND : kr_read32(c, punch + i)));
    } else assert(lp == SPECIAL_LP);
    if (cyber || (smoke && !rs.human[p])) {
        assert(lk + 4*id == cell + 48 && kr_read32(c, cell + 48) == cell + 52);
        for (unsigned i = 0; i < 40; i += 4)
            assert(kr_read32(c, cell + 52 + i) ==
                   kr_read32(c, i < 12 ? sektor + i : kick + i - 12));
    } else assert(lk == SPECIAL_LK);

    /* Block or HK may arrive last. Other buttons and the other player's
     * chord must not borrow the Reptile list. */
    for (unsigned edge = 0; edge < 2; ++edge) {
        uint32_t table = edge ? 0x8c32285cu : 0x8c3227c8u;
        for (unsigned mask = 0; mask < 128; ++mask) {
            kr_write32(c, 0x8c2f3078u, ~((mask << (8*p)) | (0x60u << (8*(1-p)))));
            uint32_t expected = smoke && (mask & 0x71) == 0x60 ? 0x8c3227f0u : table;
            assert(dispatch_move(c, table) == expected);
        }
        kr_write32(c, 0x8c2f3078u, ~(0x60u << (8*p)));
        kr_write32(c, 0x8c2f307cu, ~(4u << (4*p)));
        assert(dispatch_move(c, table) == table);
        kr_write32(c, 0x8c2f307cu, ~0u);
    }
    c->resume = 1;
    assert(dispatch_move(c, SPECIAL_LK) == SPECIAL_LK);
    c->resume = 0;
    kr_write32(c, 0x8c2f311cu, actor_handle(1-p));
    assert(dispatch_move(c, SPECIAL_LK) == SPECIAL_LK);
    assert(dispatch_move(c, 0x8c3227c8u) == 0x8c3227c8u);
    kr_write32(c, 0x8c2f311cu, actor_handle(p));
    assert(!memcmp(before, kr_ram + 0x322700, sizeof before));
    /* Malformed source records must fall through to the native list. */
    kr_write32(c, kick + 24, 1);
    kr_write32(c, punch + 32, 0);
    assert(dispatch_move(c, SPECIAL_LK) == SPECIAL_LK);
    assert(dispatch_move(c, SPECIAL_LP) == SPECIAL_LP);
    kr_write32(c, kick + 24, 0);
    kr_write32(c, punch + 32, MKG_CLONE_COMMAND);
    kr_write32(c, 0x8c2f3078u, ~0u);
}

static void check_fork_draw(kr_ctx *c, int robot) {
    const uint32_t tip = 0x8c2f7208u;
    kr_write32(c, tip + 48, 67);
    kr_write32(c, tip + 56, 0x15c2ebu);
    kr_write32(c, tip + 84, kr_f_bits(5.f));
    kr_write32(c, tip + 24, (TEST_ROOT & 0xffffffu) / 4);
    kr_write32(c, TEST_ROOT, (TEST_LINK & 0xffffffu) / 4);
    kr_write32(c, TEST_ROOT + 36, 0x15c2ebu);
    kr_write32(c, TEST_LINK, 99);
    kr_write32(c, TEST_LINK + 36, 0x15c2f3u);
    kr_write32(c, 0x8c5700c4u, TEST_WEAPON);
    kr_write32(c, TEST_WEAPON + 4, 0xd2040u);
    kr_write32(c, TEST_WEAPON + 0xb04, 0xcf7fcu);
    kr_write32(c, TEST_WEAPON + 0xb60, 0x10000u);
    kr_write32(c, TEST_WEAPON + 0xb64, 0xd107cu);
    kr_write32(c, TEST_WEAPON + 0xd1be4u, 0x000e0001u);
    /* Bad part, outward flight, contact, then retraction. */
    for (int stage = 0; stage < 4; ++stage) {
        kr_write32(c, tip + 108, kr_f_bits(stage <= 1 ? .2f : stage == 2 ? 0.f : -.2f));
        kr_write32(c, tip + 116, 0);
        kr_write32(c, TEST_WEAPON + 0xd0304, stage ? 0x006d0001u : 0);
        inspect_weapon = !robot || !stage ? 2 : stage == 1 ? 3 : 1;
        stock = 0;
        mkg_cyber_particle_draw(c);
        inspect_weapon = 0;
        assert(stock == 1 && kr_read32(c, TEST_LINK) == 99);
        assert(kr_read32(c, TEST_LINK + 36) == 0x15c2f3u);
        assert(kr_read32(c, TEST_WEAPON + 0xb60) == 0x10000u);
        assert(kr_read32(c, TEST_WEAPON + 0xb64) == 0xd107cu);
        for (unsigned i = 0; i < ROPE_FACES * sizeof(rope_strip); i += 4)
            assert(!kr_read32(c, TEST_WEAPON + 0xd0300u - 4u - i));
        for (unsigned i = 0; i < FORK_COUNT * 32; i += 4)
            assert(!kr_read32(c, TEST_WEAPON + 0xd0320 + i));
        for (unsigned i = 0; i < 14; ++i)
            assert(!kr_read32(c, TEST_WEAPON + 0xd1c14 + i * 32));
    }
}

static void check_spear(kr_ctx *c, unsigned p, int smoke) {
    c->pr = 0x8c130022u;
    kr_write32(c, 0x8c2f3120u, process_handle(p));
    stock = 0;
    for (unsigned id = 1090; id <= 1095; id += 5) {
        c->r[4] = id;
        mkg_cyber_voice(c);
    }
    assert(stock == (smoke ? 0u : 2u));
    stock = 0;
    kr_write32(c, 0x8c2f3120u, process_handle(1-p));
    mkg_cyber_voice(c);
    kr_write32(c, 0x8c2f3120u, process_handle(p));
    c->r[4] = 1085;
    mkg_cyber_voice(c);
    c->r[4] = 1090;
    c->pr = 0;
    mkg_cyber_voice(c);
    assert(stock == 3);

    /* Both horizontal axes follow the initial velocity. Preserve Y. */
    const uint32_t body = 0x8c000000u + 4*actor_handle(p), tip = 0x8c2f7208u;
    kr_write32(c, 0x8c2f3104u, 0x2f7208u / 4);
    kr_write32(c, body + 84, kr_f_bits(2.f));
    kr_write32(c, body + 92, kr_f_bits(-3.f));
    kr_write32(c, tip + 108, kr_f_bits(-.125f));
    kr_write32(c, tip + 116, kr_f_bits(.25f));
    for (unsigned launch = 0; launch < 2; ++launch) {
        c->pr = launch ? 0x8c147b36u : 0;
        for (unsigned i = 0; i < 3; ++i) kr_write32(c, tip + 84 + 4*i, kr_f_bits(9.f));
        stock = 0;
        mkg_smoke_spear_launch(c);
        int chest = launch && smoke && !rs.human[p];
        assert(stock == 1 && spear_pos[1] == kr_f_bits(9.f));
        assert(rs.particle[0] == (chest ? ROBOT_HARPOON + p : 0));
        assert(spear_pos[0] == kr_f_bits(chest ? 1.875f : 9.f));
        assert(spear_pos[2] == kr_f_bits(chest ? -2.75f : 9.f));
    }

    check_fork_draw(c, smoke && !rs.human[p]);

    /* The skeleton can use the braced pose without advancing the move. */
    const uint32_t spear = 0x14cdbdu, brace = 0x15638au, desc = 0x8c000000u + 4 * brace;
    kr_write32(c, 0x8c2f3104u, spear);
    kr_write32(c, body + 36, spear);
    kr_write32(c, body + 40, 30);
    kr_write32(c, desc, 0x8c53e8f0u);
    kr_write32(c, desc + 4, 13);
    kr_write32(c, desc + 8, 0x00120000u);
    c->pr = 0x8c098f24u;
    stock = 0;
    mkg_smoke_spear_pose(c);
    int robot = smoke && !rs.human[p];
    assert(stock == 1 && pose_clip == (robot ? brace : spear));
    assert(pose_frame == (robot ? 10u : 30u));
    assert(kr_read32(c, body + 36) == spear && kr_read32(c, body + 40) == 30);
}

static void check_cloak(kr_ctx *c, unsigned p, int smoke) {
    /* Slot zero is reused for visible mist, hidden mist, flash and cloud. */
    const uint32_t slot = 0x8c2f7208u, page = 0x8c900000u, color = 0x7faaaaaau;
    const uint32_t actor = 0x8c000000u + 4 * actor_handle(p);
    static const unsigned tags[] = {ROBOT_SMOKE, ROBOT_HIDDEN_MIST, ROBOT_CLOAK, ROBOT_CLOAK};
    static const unsigned flash[] = {0x3a, 0x3b, 0x3c, 0x3d, 0x1c, 0x1d, 0x1e};
    static const unsigned mist[] = {0x64, 0x66, 0x68, 0x6a, 0x6a, 0x6c, 0x6e};
    kr_write32(c, 0x8c2f3114u, actor_handle(p));
    kr_write32(c, 0x8c337c58u, 0x2f7208u / 4);
    kr_write32(c, 0x8c337c88u, color);
    kr_write32(c, 0x8c58a1c4u, page);
    for (unsigned phase = 0; phase < 4; ++phase) {
        kr_write32(c, actor + 52, phase == 1 ? 4 : 0);
        c->pr = phase < 2 ? 0x8c093ca6u : phase == 2 ? 0x8c071e04u : 0x8c071ea2u;
        uint32_t list = phase < 2 ? 0x31b4d8u : phase == 2 ? 0x30a1f0u : 0x30a8f4u;
        kr_write32(c, 0x8c2f3130u, list / 4);
        mkg_cyber_particle_spawn(c);
        assert(rs.particle[0] == (smoke ? tags[phase] : 0));
        kr_write32(c, slot + 48, phase < 2 ? 0x258 : 70);
        c->pr = 0x8c168af4u;
        unsigned frames = phase < 2 ? 1 : phase == 2 ? 7 : 22;
        for (unsigned i = 0; i < frames; ++i) {
            uint32_t original = phase < 2 ? 0x64 : phase == 2 ? flash[i] : 0xa6 + i;
            const uint32_t source = 0x8ca00000u;
            unsigned mapped = phase == 2 ? mist[i] : 0x64 + i;
            uint32_t record = page + 32 * (1 + mapped);
            kr_write32(c, source + 4, 0x021002d8u);
            kr_write32(c, source + 8, 0xfef8fe94u);
            kr_write32(c, record + 4, 0x00e80088u);
            kr_write32(c, record + 8, 0xff20ff9cu);
            kr_write32(c, record + 12, 0x2154u);
            c->r[7] = original;
            c->r[4] = source;
            stock = 0;
            mkg_cyber_vapor(c);
            assert(kr_read32(c, record + 4) == 0x00e80088u);
            assert(kr_read32(c, record + 8) == 0xff20ff9cu);
            assert(stock == !(smoke && phase == 1));
            assert(kr_read32(c, 0x8c337c88u) == color);
            if (!stock) continue;
            uint32_t expected = phase == 2 ? 0x7faa775au : phase == 3 ? 0x7fe29e78u : 0x7f665544u;
            assert(drawn_color == (smoke ? expected : color));
            if (smoke && phase >= 2) {
                assert(drawn_frame == mapped && drawn_record == record);
                assert(drawn_size == (phase == 2 ? 0x021002d8u : 0x02b80198u));
                assert(drawn_pivot == (phase == 2 ? 0xfef8fe94u : 0xfd60fed4u));
                assert(drawn_strip == 0x2154u);
            } else assert(drawn_record == 0x8ca00000u && drawn_frame == original);
        }
    }
    c->pr = 0;
    mkg_cyber_particle_spawn(c);
    assert(!rs.particle[0]);
}

static void check_bomb(kr_ctx *c, unsigned p, int cyber) {
    const uint32_t task = 0x8c005000u, bomb = 0x8c32def4u, ice = 0x8c32d83cu;
    kr_write32(c, 0x8c2f3120u, 0x5000u / 4);
    kr_write32(c, bomb + 16, 1001);
    kr_write32(c, bomb + 20, 1002);
    kr_write32(c, ice + 16, 2001);
    kr_write32(c, ice + 20, 2002);
    /* Only the short throw targeting the opposing actor AND process
     * borrows ice reactions. The hit resolver sees them for one call. */
    for (unsigned i = 0; i < 7; ++i) {
        c->pr = i == 1 ? 0 : 0x8c14e5f8u;
        c->resume = i == 2;
        kr_write32(c, 0x8c2f3130u, i == 3 ? 23 : 24);
        kr_write32(c, task + 104, i == 4 ? 0x31d : 0x31c);
        kr_write32(c, task + 56, actor_handle(i == 5 ? p : 1-p));
        kr_write32(c, task + 60, process_handle(i == 6 ? p : 1-p));
        stock = 0;
        mkg_freeze_bomb_hit(c);
        assert(stock == 1 && hit_response == (cyber && !i ? 2001u : 1001u));
        assert(hit_damage == (cyber && !i ? 2002u : 1002u));
        assert(kr_read32(c, bomb + 16) == 1001 && kr_read32(c, bomb + 20) == 1002);
        assert(kr_read32(c, ice + 16) == 2001 && kr_read32(c, ice + 20) == 2002);
    }
    kr_write32(c, task + 60, process_handle(1-p));
    kr_write32(c, 0x8c2f3104u, 0xbdf9au);
    c->pr = 0x8c14e26cu;
    mkg_freeze_bomb_spawn(c);
    unsigned slot = robot_particle_slot(0xbdf9au);
    assert(slot < 200 && rs.particle[slot] == (cyber ? ROBOT_BOMB : 0));
    rs.pick[p].hidden = 0;
    mkg_freeze_bomb_spawn(c);
    assert(!rs.particle[slot]);
}

static void launcher_frame(kr_ctx *c, uint32_t body, uint32_t clip, unsigned t, int state) {
    unsigned before = stock;
    uint32_t offset = kr_read32(c, TEST_SUIT + 0x44);
    kr_write32(c, body + 36, clip);
    kr_write32(c, body + 40, t);
    inspect_chest = state;
    kr_next_event = kr_cycles + 1;
    mkg_launcher_part(c);
    assert(stock == before + 1 && kr_next_event == kr_cycles + 1);
    assert(kr_read32(c, TEST_SUIT + 0x40) == 0x380001u);
    assert(kr_read32(c, TEST_SUIT + 0x44) == offset);
}

/* Use synthetic torso records to cover both costume layouts. */
static void check_launcher(kr_ctx *c, unsigned p) {
    memset(&rs, 0, sizeof rs);
    memset(kr_ram, 0, 1u << 24);
    const uint32_t body = 0x8c000000u + 4 * actor_handle(p);
    c->pr = 0x8c168b1au;
    c->r[4] = TEST_SUIT + 0x40;
    kr_write32(c, body + 24, 0xbf7c6u);
    kr_write32(c, 0x8c2f3104u, 0xbf7ecu);
    kr_write32(c, 0x8c2fdfb0u + 20, 0xbf7d9u);
    kr_write32(c, 0x8c2fdf64u + 20, 0xbf7c6u);
    kr_write32(c, 0x8c3162f4u + 4*p, actor_handle(p));
    kr_write32(c, body + 48, p + 1);
    kr_write32(c, 0x8c5700c4u, TEST_WEAPON);
    kr_write32(c, TEST_WEAPON + 4, 0xd2040u);
    kr_write32(c, TEST_SUIT + 0x40, 0x380001u);
    kr_write32(c, 0x8c55d2e4u, TEST_SUIT);
    assert(launcher_amount(0x156387u, 6, 0) == .5f);
    assert(launcher_amount(0x15638au, 7, 0) == .5f);
    const uint32_t trees[] = {0x55d2f8u, 0x55d7f8u, 0x56b2d8u, 0x56b7d8u};
    for (unsigned i = 0; i < 4; ++i) {
        uint32_t offset = i == 3 ? 0x29dcu : 0x29fcu;
        kr_write32(c, RAM_P1_FIGHTER + 8*p, i < 2 ? 22 : 20);
        kr_write32(c, body + 56, 0xe3000000u | (trees[i] / 4));
        kr_write32(c, 0x8c000000u + trees[i] + 68, 0x8c55d2e0u);
        kr_write32(c, TEST_SUIT + 4, i == 3 ? 0x645a0u : 0x636e0u);
        kr_write32(c, TEST_SUIT + 0x44, offset);
        kr_write32(c, TEST_SUIT + 0x44 + offset, 0x12345678u);
        uint8_t *scratch = kr_ram + (TEST_CHEST & 0xffffffu);
        memset(scratch, 0x5a, 0xc000);

        /* Tagged normal launches and untagged, sustained finishers. */
        launcher_frame(c, body, 0xe3156387u, 0, CLOSED);
        launcher_frame(c, body, 0xe3156387u, 6, MOVING);
        launcher_frame(c, body, 0xe3156387u, 12, OPEN);
        launcher_frame(c, body, 0x156387u, 6, MOVING);
        for (unsigned j = 0; j < 25; ++j)
            launcher_frame(c, body, 0x156387u, 19, OPEN);
        launcher_frame(c, body, 0x15638au, 2, OPEN);
        launcher_frame(c, body, 0x15638au, 7, MOVING);
        launcher_frame(c, body, 0x15638au, 12, CLOSED);
        launcher_frame(c, body, 0x1563d5u, 1, CLOSED);
        launcher_frame(c, body, i < 2 ? 0x14cd8du : 0x14cd84u, 12, CLOSED);
        launcher_frame(c, body, 0x14cdbdu, 32, CLOSED);
        for (unsigned j = 0; j < 0xc000; ++j) assert(scratch[j] == 0x5a);
        classic = 1;
        launcher_frame(c, body, 0x156387u, 12, CLOSED);
        classic = 0;
        kr_write32(c, RAM_P1_MEAT + 4*p, 1);
        launcher_frame(c, body, 0x156387u, 12, CLOSED);
        kr_write32(c, RAM_P1_MEAT + 4*p, 0);
        kr_write32(c, body + 24, 0xbf64au); /* another suit's joint tree */
        launcher_frame(c, body, 0x156387u, 12, CLOSED);
        kr_write32(c, body + 24, 0xbf7c6u);
        kr_write32(c, 0x8c3162f4u + 4*p, actor_handle(1-p));
        launcher_frame(c, body, 0x156387u, 12, CLOSED);
        kr_write32(c, 0x8c3162f4u + 4*p, actor_handle(p));
        kr_write32(c, TEST_SUIT + 0x44, offset + 4);
        launcher_frame(c, body, 0x156387u, 12, CLOSED);
    }
#ifndef MKG_EXTRA_FIGHTER
    kr_write32(c, body + 56, 0xe3000000u | (trees[0] / 4));
    kr_write32(c, TEST_SUIT + 4, 0x636e0u);
    kr_write32(c, TEST_SUIT + 0x44, 0x29fcu);
    kr_write32(c, RAM_P1_FIGHTER + 8*p, 4);
    rs.pick[p].hidden = EXTRA_SLOT;
    launcher_frame(c, body, 0xe3156387u, 12, OPEN);
    launcher_frame(c, body, 0x14d294u, 12, CLOSED);
    kr_write32(c, RAM_P1_FIGHTER + 8*p, 0);
    rs.pick[p].hidden = SMOKE_SLOT;
    for (int purple = 0; purple <= 1; ++purple) {
        rs.robot_color[p] = purple;
        launcher_frame(c, body, 0xe314cdbdu, 12, MOVING);
        launcher_frame(c, body, 0xe314cdbdu, 30, OPEN);
        launcher_frame(c, body, 0xe314cdbdu, 60, OPEN);
        launcher_frame(c, body, 0xe314cdbdu, 75, CLOSED);
    }
    rs.human[p] = 1;
    launcher_frame(c, body, 0xe314cdbdu, 30, CLOSED);
    memset(&rs, 0, sizeof rs);
#endif
    inspect_chest = 0;
}

/* Use the two live header layouts, but no disc art. Both store queues
 * must retain unrelated bits, even when the copy changes the arguments. */
static void check_cloak_filter(kr_ctx *c, unsigned p) {
    const uint32_t slot = 0x8c2f7208u, page = 0x8c900000u;
    kr_write32(c, RAM_P1_FIGHTER + 8*p, 10);
    kr_write32(c, 0x8c2f3114u, actor_handle(p));
    kr_write32(c, 0x8c337c58u, 0x2f7208u / 4);
    kr_write32(c, 0x8c58a1c4u, page);
    kr_write32(c, slot + 48, 70);
    c->pr = 0x8c071ea2u;
    kr_write32(c, 0x8c2f3130u, 0x30a8f4u / 4);
    mkg_cyber_particle_spawn(c);
    assert(rs.particle[0] == REPTILE_CLOAK);
    for (unsigned i = 0; i < 8; ++i) {
        unsigned q = (i & 1) * 8;
        c->sq[q] = i == 6 ? 0x828c0002u : 0x828c000au;
        c->sq[2] = c->sq[10] = 0x24900476u;
        rs.particle[0] = i == 0 ? REPTILE_CLOAK : i == 2 ? ROBOT_SMOKE : ROBOT_CLOAK;
        c->pr = i == 3 ? 0 : q ? 0x8c16a034u : 0x8c169e1eu;
        c->r[4] = (i == 4 ? 0x8c000000u : 0xe022c100u) + q * 4;
        c->r[6] = i == 5 ? 16 : q ? 64 : 32;
        classic = i == 7;
        unsigned before = stock;
        mkg_cloak_header(c);
        assert(stock == before + 1);
        assert(c->sq[q + 2] == (i < 2 ? 0x24902476u : 0x24900476u));
        assert(c->sq[10 - q] == 0x24900476u);
        classic = 0;
    }
    /* Check the temporary texture coordinates on both pages of the
     * animation and their restoration for the next object. */
    for (unsigned smoke = 0; smoke < 2; ++smoke) {
        const uint32_t frame = smoke ? 0x64u : 0xa6u;
        const uint32_t strip = page + (smoke ? 0x2e00u : 0x5740u);
        const uint32_t record = page + (frame + 1) * 32;
        rs.particle[0] = smoke ? ROBOT_CLOAK : REPTILE_CLOAK;
        c->pr = 0x8c168af4u;
        c->r[4] = page + (0xa6 + 1) * 32;
        c->r[7] = 0xa6;
        kr_write32(c, 0x8c337c88u, 0xffbfbfbfu);
        kr_write32(c, record + 12, strip - record - 12);
        kr_write32(c, strip + 4, 0x40000u);
        kr_write32(c, strip + 120, kr_f_bits(.5f));
        inspect_uv = strip;
        mkg_cyber_vapor(c);
        inspect_uv = 0;
        assert(drawn_frame == frame && drawn_record == record);
        assert(drawn_color == (smoke ? 0xfffeb187u : 0xffbfbfbfu));
        assert(kr_read32(c, strip + 120) == kr_f_bits(.5f));
        assert(kr_read32(c, strip + 60) == 0);
        assert(kr_read32(c, 0x8c337c88u) == 0xffbfbfbfu);
    }
}

/* Confirm the native Block commands retain priority over the shorter
 * air throw, including Sektor's F,F,D,F,Block finisher. */
static void check_air_throw(kr_ctx *c, unsigned p, unsigned id, int enabled) {
    const uint32_t cyrax = 0x8c323938u;
    uint32_t src = id == 22 ? 0x8c323a44u : id == 20 ? cyrax :
                   id == 4 ? 0x8c323564u : 0x8c323418u;
    kr_write32(c, SPECIAL_BLOCK + 20*4, cyrax);
    kr_write32(c, SPECIAL_BLOCK + 4*id, src);
    for (unsigned i = 0; i < 24; i += 4) kr_write32(c, src + i, 100 + i);
    kr_write32(c, src + 24, 0);
    kr_write32(c, cyrax + 24, 0xdd02u);
    kr_write32(c, cyrax + 28, 0);
    kr_write32(c, cyrax + 32, 0x0054282bu);
    kr_write32(c, cyrax + 36, 0x12345678u);
    kr_write32(c, 0x8c2f313cu, id);
    kr_write32(c, 0x8c2f311cu, actor_handle(p));
    kr_write32(c, 0x8c2f3078u, ~0u);
    c->pr = p ? 0x8c0e3426u : 0x8c0e3388u;
    uint32_t table = dispatch_move(c, SPECIAL_BLOCK);
    if (enabled) {
        uint32_t cell = 0x8c00eec0u + 144*p + 96;
        assert(table + 4*id == cell && kr_read32(c, cell) == cell + 4);
        for (unsigned i = 0; i < 36; i += 4)
            assert(kr_read32(c, cell + 4 + i) == kr_read32(c, (i < 24 ? src : cyrax) + i));
        assert(kr_read32(c, cell + 40) == 0 && kr_read32(c, src + 24) == 0);
        kr_write32(c, 0x8c31622cu, p + 1);
        assert(dispatch_move(c, SPECIAL_BLOCK) == SPECIAL_BLOCK);
        kr_write32(c, 0x8c31622cu, 0);
        classic = 1;
        assert(dispatch_move(c, SPECIAL_BLOCK) == SPECIAL_BLOCK);
        classic = 0;
        kr_write32(c, 0x8c2f311cu, actor_handle(1-p));
        assert(dispatch_move(c, SPECIAL_BLOCK) == SPECIAL_BLOCK);
        kr_write32(c, 0x8c2f311cu, actor_handle(p));
        kr_write32(c, cyrax + 32, 0);
        assert(dispatch_move(c, SPECIAL_BLOCK) == SPECIAL_BLOCK);
    } else assert(table == SPECIAL_BLOCK);
    kr_write32(c, SPECIAL_BLOCK + 4*id, 0);
}

static void check_specials(unsigned p) {
    kr_ctx c = {0};
    memset(kr_ram, 0, 1u << 24);
    for (unsigned side = 0; side < 2; ++side) {
        kr_write32(&c, 0x8c3162f4u + 4 * side, actor_handle(side));
        kr_write32(&c, 0x8c316304u + 4 * side, process_handle(side));
    }
    /* Scorpion, gray, purple and Human Smoke, Cyber and stock Sub-Zero. */
    for (unsigned form = 0; form < 6; ++form) {
        memset(&rs, 0, sizeof rs);
        int smoke = form >= 1 && form <= 3, cyber = form == 4;
        unsigned id = form >= 4 ? 4 : 0;
        rs.pick[p].hidden = smoke ? SMOKE_SLOT : cyber ? EXTRA_SLOT : 0;
        rs.human[p] = form == 3;
        rs.robot_color[p] = form == 2;
#ifdef MKG_EXTRA_FIGHTER
        smoke = cyber = 0;
#endif
        kr_write32(&c, RAM_P1_FIGHTER + 8*p, id);
        kr_write32(&c, RAM_P1_FIGHTER + 8*(1-p), id);
        kr_write32(&c, 0x8c2f311cu, actor_handle(p));
        check_move_lists(&c, p, id, smoke, cyber);
        check_air_throw(&c, p, id, cyber || (smoke && !rs.human[p]));
        check_spear(&c, p, smoke);
        check_cloak(&c, p, smoke);
        check_bomb(&c, p, cyber);
    }
    kr_write32(&c, RAM_P1_FIGHTER + 8*p, 22);
    check_air_throw(&c, p, 22, 1);
    kr_write32(&c, RAM_P1_FIGHTER + 8*p, 20); /* Cyrax's original bomb */
    check_air_throw(&c, p, 20, 0);
    check_bomb(&c, p, 0);
    check_cloak_filter(&c, p);
    check_launcher(&c, p);
    memset(kr_ram, 0, 1u << 24);
}

#ifndef MKG_EXTRA_FIGHTER
/* Fabricated addresses for two independent model pages. The callback
 * sees a replacement record. The next player sees the retail table. */
static unsigned outfit_seat, outfit_calls;
static void fake_outfit_loader(kr_ctx *c) {
    uint32_t page = kr_read32(c, SUIT_PAGES + 4*outfit_seat);
    uint32_t entry = page + SUIT_TAIL;
    uint32_t row = SUIT_ROW + 16*48;
    assert(kr_read32(c, RAM_P1_FIGHTER + outfit_seat*8) == 16);
    for (unsigned i = 0; i < 4; ++i) {
        assert(kr_read32(c, row+12*i) == entry);
        assert(kr_read32(c, row+12*i+4) == entry+32);
        assert(kr_read32(c, row+12*i+8) == entry+1056);
    }
    assert(kr_read32(c, entry+36) == entry);
    assert(kr_read32(c, entry+68) == entry);
    assert(kr_read32(c, entry+1060) == entry);
    assert(kr_read32(c, entry+1092) == 0); /* shorter frozen tree */
    unsigned key = prototype_tag(KI_MK4, 39);
    if (!outfit_calls) {
        assert(kr_read16(c, kr_read32(c, entry)+10) == key);
        kr_write32(c, page+4, prototype_source(KI_MK4)->bytes);
        kr_write32(c, entry+4, page);
        kr_write32(c, SUIT_IDS + 4*outfit_seat, key);
    }
    ++outfit_calls;
}

/* Row 5 can reach versus before the select buttons come up. Only the
 * corresponding active-low bits should survive the scene reset. */
static void check_versus_buttons(void) {
    kr_ctx c = {0};
    for (unsigned picks = 0; picks < 4; ++picks) {
        rs.pick[0].hidden = picks & 1;
        rs.pick[1].hidden = picks & 2;
        kr_write32(&c, 0x8c2f3078u, 0);
        kr_write32(&c, 0x8c2f307cu, 0);
        kr_write32(&c, 0x8c323fe0u, ~1u);
        kr_write32(&c, 0x8c323fe8u, ~4u);
        classic = 1;
        roster_vs_buttons(&c);
        assert(kr_read32(&c, 0x8c323fe0u) == ~1u && kr_read32(&c, 0x8c323fe8u) == ~4u);
        classic = 0;
        roster_vs_buttons(&c);
        assert(kr_read32(&c, 0x8c323fe0u) ==
               ~(1u | (picks & 1 ? 0x20u : 0u) | (picks & 2 ? 0x2000u : 0u)));
        assert(kr_read32(&c, 0x8c323fe8u) ==
               ~(4u | (picks & 1 ? 3u : 0u) | (picks & 2 ? 0x30u : 0u)));
    }
    kr_write32(&c, 0x8c323fe0u, ~0u);
    kr_write32(&c, 0x8c323fe8u, ~0u);
    kr_write32(&c, 0x8c2f3078u, ~0u);
    kr_write32(&c, 0x8c2f307cu, ~1u);
    roster_vs_buttons(&c);
    assert(kr_read32(&c, 0x8c323fe0u) == ~0u && kr_read32(&c, 0x8c323fe8u) == ~1u);
    memset(&rs, 0, sizeof rs);
}

static void check_prototypes(void) {
    kr_ctx c = {0};
    memset(kr_ram, 0, 1u << 24);
    memset(&rs, 0, sizeof rs);
    classic = 0;
    assert(prototype_pixel(CY_LIME, 1, 1, outfit_rgb(30,25,0)) == outfit_rgb(21,26,3));
    assert(prototype_pixel(CY_LIME, 0, 0, outfit_rgb(31,31,0)) == outfit_rgb(22,28,3));
    assert(prototype_pixel(CY_LIME, 0, 0, outfit_rgb(25,25,25)) == outfit_rgb(25,25,25));
    for (unsigned suit = 1; suit < PROTO_COUNT; ++suit) {
        const struct outfit_source *src = prototype_source(suit);
        assert(src->bytes < SUIT_TAIL && src->fighter < 23 && src->suit < 4);
        assert(prototype_pixel(suit, 1, 1, 0x7fffu) == 0x7fffu);
        assert(prototype_tag(suit, src->key) > (HUMAN_ALT_KEY | 255));
        unsigned id = prototype_suits[suit].fighter;
        assert(id < 23 && prototype_suits[suit].name);
        for (unsigned i = 0; i < 2; ++i) {
            kr_write32(&c, RAM_P1_FIGHTER + 8*i, id);
            rs.pick[i].locked = (uint8_t)suit;
        }
        rs.pick[0].preview = rs.pick[1].preview = (uint8_t)(suit | PROTO_SHARED);
        assert((wardrobe_pick(0) & PROTO_INDEX) == suit);
        assert((wardrobe_pick(1) & PROTO_INDEX) == prototype_worn(&c, 1));
        rs.pick[0].preview = rs.pick[1].preview = 0;
        assert(prototype_worn(&c, 0) == suit);
        assert(prototype_worn(&c, 1) != suit);
        assert(!prototype_worn(&c, 1) || prototype_suits[prototype_worn(&c, 1)].fighter == id);
        classic = 1;
        assert(!prototype_worn(&c, 0) && !prototype_worn(&c, 1));
        classic = 0;
        rs.pick[0].locked = 0;
        assert(prototype_worn(&c, 1) == suit);
        kr_write32(&c, RAM_P1_MEAT+4, 1);
        assert(!prototype_worn(&c, 1));
        kr_write32(&c, RAM_P1_MEAT+4, 0);
    }
    uint32_t row = SUIT_ROW + 16*48, source = SUIT_ROW + 9*48;
    uint32_t record = 0x8c600000u, desc = record+32, tree = record+64;
    kr_write32(&c, source, record);
    kr_write32(&c, source+4, tree);
    kr_write32(&c, source+8, tree+64);
    kr_write32(&c, record, desc);
    kr_write16(&c, desc+10, 39);
    for (unsigned i = 0; i < 3; ++i) kr_write32(&c, tree+4+32*i, record);
    kr_write32(&c, 0x8c2f3130u, 16);
    kr_write32(&c, row, 0x8c500000u);
    for (outfit_seat = 0; outfit_seat < 2; ++outfit_seat) {
        unsigned p = outfit_seat;
        uint32_t page = 0x8c700000u + SUIT_ROOM*p;
        kr_write32(&c, SUIT_PAGES + 4*p, page);
        kr_write32(&c, RAM_P1_FIGHTER + 8*p, 16);
        rs.pick[p].locked = KI_MK4;
        rs.pick[1-p].locked = 0;
        outfit_calls = 0;
        assert(!prototype_model(&c, fake_outfit_loader, CYBER_LOAD, p));
        kr_write32(&c, SUIT_PAGES + 4*p + 4, page + SUIT_ROOM);
        assert(prototype_model(&c, fake_outfit_loader, CYBER_LOAD, p));
        assert(kr_read16(&c, desc+10) == 39 && !kr_read32(&c, record+4));
        assert(kr_read32(&c, row) == 0x8c500000u && !kr_read32(&c, row+4));
        assert(prototype_loaded(&c, p));
        assert(prototype_model(&c, fake_outfit_loader, CYBER_BODY, p));
        kr_write32(&c, 0x8c2f311cu, 0x1000 + p);
        kr_write32(&c, 0x8c3162f4u + 4*p, 0x1000 + p);
        assert(prototype_model(&c, fake_outfit_loader, CYBER_PARTS, 7));
        assert(outfit_calls == 3);
        kr_write32(&c, SUIT_IDS + 4*p, 39);
        assert(!prototype_loaded(&c, p));
        assert(!prototype_model(&c, fake_outfit_loader, CYBER_BODY, p));
        assert(kr_read32(&c, tree+4) == record && kr_read32(&c, tree+68) == record);
    }
    memset(kr_ram, 0, 1u << 24);
    memset(&rs, 0, sizeof rs);
}
#endif

/* Exercise the portrait renderer without distributing a mesh or a texture. */
static void check_meat_art(void) {
    meat_canvas *canvas = calloc(1, sizeof *canvas);
    uint8_t *geo = calloc(1, MEAT_GEO_BYTES);
    uint8_t *img = calloc(1, MEAT_IMG_BYTES);
    assert(canvas && geo && img);
    canvas->img = img + 64;
    meat_pose pose = meat_turn((meat_vec){0}, 0, 0, 0);
    const unsigned entry = (37 + 1) * 32;
    geo[entry + 2] = 1; /* One strip, no valid vertices. */
    assert(!meat_part(canvas, geo, 37, pose, 1, 1));
    memset(geo + entry + 4, 0xff, 4);
    assert(!meat_part(canvas, geo, 37, pose, 1, 1));

    /* The nearer surface must cover the one behind it, in either draw order. */
    meat_vertex a = {{1, 1, 0}, {0, 0, 1}, 0, 0}, b = a, d = a;
    b.pos.x = d.pos.y = 8;
    const uint8_t *pixel = canvas->rgb[2 * MEAT_SS + 2];
    /* A lower-right sample must clamp within a 512 by 256 costume
     * page. The second half of this fixture is deliberately dark. */
    img[64 + 2 * 512 * 256 - 1] = 0xfc;
    canvas->img_height = 256;
    assert(meat_sample(canvas, 1, 1).x > .99f);
    canvas->img_height = 0;
    assert(!meat_sample(canvas, 1, 1).x);
    img[65] = 0xfc;
    meat_triangle(canvas, a, b, d);
    assert(pixel[0] > 128 && pixel[1] < 16);
    img[64] = 0xe0;
    img[65] = 0x83;
    a.pos.z = b.pos.z = d.pos.z = -1;
    meat_triangle(canvas, a, b, d);
    assert(pixel[0] > 128 && pixel[1] < 16);
    a.pos.z = b.pos.z = d.pos.z = 1;
    meat_triangle(canvas, a, b, d);
    assert(pixel[1] > 128 && pixel[0] < 16);
    free(img);
    free(geo);
    free(canvas);
}

/* Synthetic appearance rows exercise each kind of repeated costume.
 * The chosen body is a per-player flag, never a fifth guest index. */
static void check_meat(void) {
    kr_ctx c = {0};
    static const unsigned char looks[][4] = {{0,1,0,1}, {0,1,2,1}, {0,1,0,3}};
    for (unsigned p = 0; p < 2; ++p) {
        uint32_t flag = RAM_P1_MEAT + 4 * p, counter = RAM_P1_COSTUME + 4 * p;
        uint32_t hidden = RAM_P1_HIDMODE + 4 * p;
        memset(&rs, 0, sizeof rs);
        classic = online = 0;
        kr_write32(&c, RAM_P1_SLOT + 4 * p, 1);
        kr_write32(&c, flag, 0);
        kr_write32(&c, hidden, 0);
        kr_write8(&c, 0x8c3371f8u, 20);
        for (unsigned row = 0; row < 3; ++row) {
            for (unsigned i = 0; i < 4; ++i)
                kr_write8(&c, 0x8c32ce78u + 80 + i, looks[row][i]);
            unsigned last = row ? row + 1 : 1;
            assert(meat_next_outfit(&c, 1, 0) == 1);
            assert(meat_next_outfit(&c, 1, 1) == (row ? last : 0));
            assert(!meat_next_outfit(&c, 1, last));
            assert(meat_next_outfit(&c, 1, 2) == (row == 1 ? 0 : 1));
            assert(meat_next_outfit(&c, 1, 3) == (row == 1 ? 2 : 0));
            kr_write32(&c, counter, (last + 1) & 3);
            meat_flip_done(&c, p, last);
#ifdef MKG_EXTRA_FIGHTER
            assert(!rs.meat[p]);
#else
            assert(prototype_choice(&c, p) == CY_LIME && !rs.meat[p]);
            assert(!kr_read32(&c, counter) && !kr_read32(&c, flag));
            kr_write32(&c, counter, 1);
            meat_flip_done(&c, p, 0);
            assert(!rs.pick[p].preview);
            assert(rs.meat[p] == 1 && !rs.meat[1 - p]);
            assert(!kr_read32(&c, counter) && !kr_read32(&c, flag));
            kr_write32(&c, counter, 1);
            meat_flip_done(&c, p, 0);
            assert(!rs.meat[p] && !kr_read32(&c, counter));
#endif
        }
        rs.hidden_slot[p] = SMOKE_SLOT;
#ifdef MKG_EXTRA_FIGHTER
        assert(!meat_cell(&c, p));
#else
        assert(meat_cell(&c, p) == 25);
        for (unsigned i = 0; i < 4; ++i) {
            assert(meat_next_outfit(&c, 25, i) == ((i + 1) & 3));
            assert(meat_next_outfit(&c, 24, i) == !(i & 1));
        }
#endif
        for (unsigned mode = 0; mode < 2; ++mode) {
            classic = mode == 0;
            kr_write32(&c, hidden, mode == 1);
            kr_write32(&c, counter, 2);
            meat_flip_done(&c, p, 1);
            assert(!rs.meat[p] && kr_read32(&c, counter) == 2);
        }
        kr_write32(&c, hidden, 0);
        kr_write32(&c, counter, 1);
        meat_flip_done(&c, p, 1); /* Aborted turn. */
        assert(!rs.meat[p]);
#ifndef MKG_EXTRA_FIGHTER
        for (unsigned earned = 0; earned < 2; ++earned) {
            kr_write32(&c, flag, earned);
            for (unsigned i = 0; i < 4; ++i) {
                kr_write32(&c, counter, (i + 1) & 3);
                meat_flip_done(&c, p, i);
                assert(kr_read32(&c, counter) == ((i + 1) & 3));
                assert(rs.meat[p] == (i == 3 ? 25 : 0));
            }
            meat_confirm(&c, p);
            assert(meat_locked(p) && !meat_locked(1 - p));
            assert(kr_read32(&c, flag) == 1 && !oil_victim(&c, p, 20));
            assert(!oil_victim(&c, p, 22) && oil_victim(&c, 1 - p, 22));
            meat_release(&c, p);
            assert(kr_read32(&c, flag) == earned && !rs.meat[p]);
        }
        kr_write32(&c, flag, 0);
        kr_write32(&c, counter, 0);
        meat_flip_done(&c, p, 3);
        assert(handle_dir(&c, p, 3) && !rs.meat[p]);
        meat_confirm(&c, p);
        assert(!kr_read32(&c, flag));
#endif
        kr_write32(&c, counter, 0);
    }
    memset(&rs, 0, sizeof rs);
}

/* Lock both costumes together, then release one without disturbing the other.
 * Exercise Cyrax vs Sektor and Cyber Sub-Zero vs Smoke through the same path. */
static void check_online_meat(int bonus) {
    kr_ctx c = {0};
    const unsigned ids[] = {bonus ? 4u : 20u, bonus ? 0u : 22u};
    online = 1;
    classic = 0;
    memset(&rs, 0, sizeof rs);
    for (unsigned p = 0; p < 2; ++p) {
        unsigned slot = bonus ? EXTRA_SLOT + p : (p ? 3u : 0u);
        kr_write32(&c, RAM_P1_SLOT + p * 4, bonus ? (p ? 16 : 20) : 1);
        kr_write32(&c, RAM_P1_HIDMODE + p * 4, 0);
        kr_write32(&c, RAM_P1_MEAT + p * 4, 0);
        unsigned last = slot == SMOKE_SLOT ? 3 : 1;
        kr_write32(&c, RAM_P1_COSTUME + p * 4, (last + 1) & 3);
        if (bonus) move(&c, p, 1, slot);
        else {
            kr_write8(&c, 0x8c3371f8u, 20);
            for (unsigned i = 0; i < 4; ++i)
                kr_write8(&c, 0x8c32ce78u + 4 * ids[p] + i, i & 1);
            rs.hidden_slot[p] = slot;
        }
        meat_flip_done(&c, p, last);
#ifndef MKG_EXTRA_FIGHTER
        if (!bonus && !p) {
            assert(prototype_choice(&c, p) == CY_LIME);
            kr_write32(&c, RAM_P1_COSTUME, 1);
            meat_flip_done(&c, p, 0);
        }
#endif
        if (p) mkg_roster_p2_confirm(&c);
        else mkg_roster_p1_confirm(&c);
        if (bonus) assert(cyber_player(&c, p) && mkg_robot_id(p) == ids[p]);
#ifdef MKG_EXTRA_FIGHTER
        assert(!rs.meat[p] && !kr_read32(&c, RAM_P1_MEAT + 4 * p));
#else
        assert(meat_locked(p) && (rs.meat[p] & MEAT_SLOT) == (slot ? 20 + slot : 1));
        assert(kr_read32(&c, RAM_P1_MEAT + 4 * p) && !oil_victim(&c, p, ids[p]));
#endif
    }
    meat_release(&c, 0);
    assert(oil_victim(&c, 0, ids[0]));
#ifndef MKG_EXTRA_FIGHTER
    assert(meat_locked(1) && !oil_victim(&c, 1, ids[1]));
#endif
    meat_release(&c, 1);
    assert(oil_victim(&c, 1, ids[1]));
    memset(&rs, 0, sizeof rs);
    online = 0;
}

/* Synthetic US ladder page. Leave the base fighter and all CPU lookups intact. */
static void check_ladder(void) {
    kr_ctx c = {0};
    uint32_t geo = 0x8c995060u, pix = 0x8ca838a0u, slot = 0x8c2f3108u;
    uint32_t g = geo + LADDER_GEO_BYTES, tile = pix + 2 * (444 * 512);
    memset(&rs, 0, sizeof rs);
    classic = online = 0;
    kr_write32(&c, 0x8c578ad0u, geo);
    kr_write32(&c, 0x8c2f2148u, geo);
    kr_write32(&c, 0x8c2f214cu, geo + 0x43800);
    kr_write32(&c, geo, 0x76312e30u);
    kr_write32(&c, geo + 4, 0x9b80);
    kr_write32(&c, geo + 8, 36);
    kr_write32(&c, geo + 0x1c0, 0x10000);
    kr_write32(&c, geo + 0x1c4, 0x8b5c);
    kr_write32(&c, pix - 64, 0x76312e30u);
    kr_write32(&c, pix - 60, 0x80040);
    kr_write32(&c, pix - 32, 0x02000200u);
    uint32_t sektor = pix + 2 * (439 * 512 + 241), cyrax = sektor - 240;
    kr_write16(&c, sektor, 0xfc00);
    kr_write16(&c, cyrax, 0xffe0);
    kr_write16(&c, cyrax + 2 * 57, 0xfde0);
    c.r[4] = 12;
    c.r[5] = pix;
    c.pr = 0x8c0618e0u;
    kr_write32(&c, RAM_P1_FIGHTER, 4);
    kr_write32(&c, RAM_P2_FIGHTER, 0);
    kr_write32(&c, 0x8c2f2184u, 0x42);
    mkg_cyber_upload(&c); /* Ordinary Sub-Zero and Scorpion. */
    assert(!kr_read32(&c, g) && !kr_read16(&c, tile));
    rs.pick[0].hidden = EXTRA_SLOT;
    rs.pick[1].hidden = SMOKE_SLOT;
    classic = 1;
    mkg_cyber_upload(&c);
    classic = 0;
    kr_write32(&c, 0x8c2f2184u, 0x41); /* Character selection reuses page 12. */
    mkg_cyber_upload(&c);
    kr_write32(&c, 0x8c2f2184u, 0x42);
    kr_write32(&c, 0x8c2f214cu, g);
    mkg_cyber_upload(&c); /* Not enough space. */
    assert(!kr_read32(&c, g) && !kr_read16(&c, tile));
    kr_write32(&c, 0x8c2f214cu, geo + 0x43800);
    online = 1;
    mkg_cyber_upload(&c);
#ifdef MKG_EXTRA_FIGHTER
    assert(!kr_read32(&c, g) && !kr_read16(&c, tile));
    (void)slot;
#else
    assert(kr_read16(&c, tile) == cyber_blue(0xfc00));
    /* The left edge reads the rightmost pixel of the original Cyrax crop. */
    assert(kr_read16(&c, tile + 720) == smoke_palette(0xfde0, 0, 1));
    assert(kr_read16(&c, tile + 720 + 2 * 59) == smoke_palette(0xffe0, 0, 1));
    assert(kr_read16(&c, tile + 848) == smoke_palette(0xfde0, 1, 1));
    assert(kr_read16(&c, sektor) == 0xfc00 && kr_read16(&c, cyrax) == 0xffe0);
    assert(!kr_read16(&c, tile + 120) && !kr_read32(&c, g + 3 * LADDER_STRIDE));
    assert(kr_read32(&c, geo + 8) == 36 && kr_read16(&c, g + 72) == 12);
    for (unsigned i = 0; i < 3; ++i) {
        uint32_t original = (i ? 0x579adcu : 0x579b5cu) >> 2;
        kr_write32(&c, 0x8c33619cu, i ? 0 : 1);
        rs.robot_color[1] = i == 2;
        kr_write32(&c, slot, original);
        c.pr = 0x8c0eb2a0u; /* CPU tower. */
        mkg_cyber_hud_name(&c);
        assert(kr_read32(&c, slot) == original);
        c.pr = 0x8c0eab14u;
        mkg_cyber_hud_name(&c);
        assert(kr_read32(&c, slot) == (((g + LADDER_STRIDE * i + 240) & 0xffffffu) >> 2));
    }
    kr_write32(&c, slot, 0x579b5cu >> 2); /* Wrong base sprite for P2. */
    mkg_cyber_hud_name(&c);
    assert(kr_read32(&c, slot) == 0x579b5cu >> 2);
    online = 0;
    rs.human[1] = 1;
    rs.robot_color[1] = 0;
    uint32_t blue = pix + 2 * (317 * 512 + 125);
    kr_write16(&c, blue, 0x801f);
    robot_ladder_upload(&c, pix);
    assert(kr_read16(&c, tile + 720) == human_gray(0x801f));
    assert(kr_read16(&c, blue) == 0x801f);
    kr_write32(&c, slot, 0x579adcu >> 2);
    kr_write32(&c, RAM_P2_FIGHTER, 4);
    mkg_cyber_hud_name(&c);
    assert(kr_read32(&c, slot) == 0x579adcu >> 2);
#endif
    online = 0;
}

void kr_sha256(const void *data, size_t size, uint8_t digest[32]) {
    (void)data; (void)size; memset(digest, 0, 32);
}
void kr_ram_written(uint32_t offset, size_t bytes) { (void)offset; (void)bytes; }
void f_8c08bec0(kr_ctx *c) { (void)c; }
void f_8c099320(kr_ctx *c) { (void)c; }
void f_8c099600(kr_ctx *c) { (void)c; }
void f_8c15a120(kr_ctx *c) { (void)c; ++stock; }
void f_8c15a140(kr_ctx *c) { (void)c; ++stock; }
void f_8c15a1e0(kr_ctx *c) {
    assert(kr_read32(c, ZONE_NAMES + 12*4) == ZONE_TEXT);
    assert(!strcmp((char *)kr_ram + (ZONE_TEXT & 0xffffffu), "The Ladder"));
}

static void check_crossing_mix(kr_ctx *c) {
    /* On wraparound voice 0 holds the hit and voice 63 holds the shout.
     * Ignore shared samples and unrelated commands on the same voices. */
    kr_write32(c, 0x8c2e783c, 0);
    kr_write32(c, 0x8c2e8840, 180/5);
    kr_write32(c, 0x8c2e8840 + 63*4, 7375/5);
    kr_write32(c, 0x8c2ebd50 + (7375/5)*16, 0);
    memset(tower_trim, 0, sizeof tower_trim);
    crossing_sound(c, 14);
    assert(tower_trim[0] == 6 && !tower_trim[63]);
    kr_write32(c, 0x8c2ebd50 + (7375/5)*16, 2);
    crossing_sound(c, 18);
    assert(tower_trim[0] == 30 && tower_trim[63] == 30);
    kr_write32(c, 0x8c2e8840, 175/5);
    crossing_sound(c, 15);
    crossing_sound(c, 32);
    assert(tower_trim[0] == 30 && tower_trim[63] == 30);
    kr_write32(c, 0x8c2e8840, 3265/5);
    crossing_sound(c, 32);
    assert(tower_trim[0] == 12);

    /* Preserve stereo balance, ordinary levels and every other room. */
    int32_t frames[] = {1024, -24576, 50000, -25000, 60000, INT32_MIN};
    kr_write8(c, CROSS_AGE, 0);
    crossing_peaks(frames, 3);
    assert(frames[2] == 50000);
    kr_write8(c, CROSS_AGE, 20);
    classic = 1;
    crossing_peaks(frames, 3);
    classic = 0;
    assert(frames[2] == 50000);
    kr_write8(c, ZONE_ACTIVE, CINDER_ROW + 1);
    crossing_peaks(frames, 3);
    assert(frames[2] == 50000);
    kr_write8(c, ZONE_ACTIVE, DROWNED_LINE + 1);
    crossing_peaks(frames, 3);
    assert(frames[0] == 1024 && frames[1] == -24576);
    assert(frames[2] > 24576 && frames[2] < 32000 && frames[3] == -frames[2]/2);
    assert(frames[5] > -32000 && frames[5] < -24576);
}

static void check_crossing(void) {
    kr_ctx c = {0};
    const uint32_t geo = 0x8c9d8860u, pixels = 0x8ca838a0u;
    const uint32_t process[] = {0x4000, 0x4400}, model[] = {0x5000, 0x5800};
    online = 1;
    kr_write32(&c, ZONE_CURRENT, LADDER);
    kr_write32(&c, NIGHTS_KEY, 0x92);
    arena_select(&c, DROWNED_LINE);
    assert(!kr_read32(&c, NIGHTS_KEY) && !kr_read8(&c, CROSS_AGE));
    kr_write32(&c, NIGHTS_KEY, 0x92);
    kr_write32(&c, NIGHTS_GEO, geo);
    kr_write32(&c, geo, 0x76312e30u);
    kr_write32(&c, geo + 4, 25792);
    kr_write32(&c, geo + 8, 10);
    kr_write32(&c, geo + CROSS_CAP, 0xbadc0de);
    kr_write32(&c, pixels + CROSS_TEX, 0xabc);
    /* Incomplete loads and the wrong buffer stay untouched. */
    assert(crossing_music(&c, 97) == 97);
    crossing_upload(&c, pixels);
    assert(!crossing_geo(&c) && !kr_read16(&c, pixels));
    kr_write32(&c, pixels - 60, CROSS_TEX + 64);
    classic = 1;
    crossing_upload(&c, pixels);
    assert(!crossing_geo(&c) && !kr_read16(&c, pixels));
    classic = 0;
    crossing_upload(&c, pixels);
    assert(crossing_geo(&c) == geo && kr_read16(&c, pixels) == 0x55ac);
    assert(crossing_music(&c, 97) == 78 && crossing_music(&c, 98) == 98);
    assert(kr_read32(&c, geo + CROSS_MESH + 4) == CROSS_START - CROSS_MESH - 4);

    kr_write32(&c, 0x8c31631c, 4);
    for (unsigned i = 0; i < 2; ++i) {
        kr_write32(&c, 0x8c316304 + 4*i, process[i]);
        kr_write32(&c, 0x8c3162f4 + 4*i, model[i]);
        kr_write32(&c, crossing_ptr(process[i]) + 0x74, 265);
        crossing_write(&c, 0x8c316248 + 4*i, 1);
    }
    for (unsigned side = 0; side < 2; ++side) {
        unsigned victim = 1-side;
        uint32_t hp = 0x8c316248 + 4*victim;
        uint32_t target = crossing_ptr(model[victim]);
        uint32_t knockdown = crossing_ptr(process[victim]);
        kr_write32(&c, 0x8c2f3120, process[side]);
        arena_select(&c, DROWNED_LINE);
        unsigned full = side ? 7 : 15;
        kr_write8(&c, 0x8c3369a8, side ? 5 : 10);
        kr_write32(&c, 0x8c2e783c, 0);
        memset(tower_trim, 0, sizeof tower_trim);
        memset(tower_pan, 0, sizeof tower_pan);
        memset(tower_speed, 0, sizeof tower_speed);
        tower_send = full;
        tower_sends = stock = tower_hit = 0;
        mkg_crossing_uppercut(&c);
        assert(!kr_read8(&c, CROSS_AGE));
        tower_hit = 1;
        mkg_crossing_uppercut(&c);
        assert(!kr_read8(&c, CROSS_AGE));
        tower_hit = 2;
        crossing_write(&c, hp, 0);
        mkg_crossing_uppercut(&c);
        assert(!kr_read8(&c, CROSS_AGE));
        crossing_write(&c, hp, 1);
        kr_write32(&c, 0x8c316238, 1);
        mkg_crossing_uppercut(&c);
        assert(!kr_read8(&c, CROSS_AGE));
        kr_write32(&c, 0x8c316238, 0);
        kr_write32(&c, crossing_ptr(process[side]) + 0x74, 264);
        mkg_crossing_uppercut(&c);
        assert(!kr_read8(&c, CROSS_AGE));
        kr_write32(&c, crossing_ptr(process[side]) + 0x74, 265);
        mkg_crossing_uppercut(&c);
        assert(kr_read8(&c, CROSS_AGE) == 1);
        assert(kr_read32(&c, geo + CROSS_ATTACKER) == model[side]);
        assert(!stock && !tower_sends);
        c.resume = 1;
        mkg_crossing_tick(&c);
        assert(kr_read8(&c, CROSS_AGE) == 1 && !kr_read32(&c, CROSS_CLOCK));
        assert(!stock && !tower_sends);
        c.resume = 0;
        kr_write32(&c, knockdown + 8, 0);
        crossing_write(&c, target + 0x4c, 0);
        kr_next_event = kr_cycles + 1;
        for (unsigned age = 2; age <= CROSS_DONE; ++age) {
            if (age == 2+side) {
                kr_write32(&c, knockdown + 8, 0x8c098520u);
                crossing_write(&c, target + 0x4c, .008f);
                crossing_write(&c, target + 0x6c, 1.f);
            }
            kr_write32(&c, 0x8c2f3078, 0x8000);
            kr_write32(&c, 0x8c2f307c, 0);
            mkg_crossing_tick(&c);
            assert(kr_read8(&c, CROSS_AGE) == age);
            assert(kr_next_event == kr_cycles + 1);
            assert(kr_read32(&c, CROSS_CLOCK) == age-1);
            assert(kr_read16(&c, geo + CROSS_MESH + 2) < CROSS_MAX);
            assert(crossing_music(&c, 97) == (age < CROSS_CEILING ? 78u : 75u));
            unsigned drop = age < CROSS_CEILING ? age - 1 : 0;
            assert(tower_send == (full > drop ? full - drop : 0));
            assert(stock == (unsigned)(2*(age >= 19) + (age >= 20) + (age >= 24) +
                                       (age >= 49) + (age >= 90) + (age >= 98)));
            unsigned calls_before = stock, sends_before = tower_sends;
            c.resume = 1;
            mkg_crossing_tick(&c);
            c.resume = 0;
            assert(stock == calls_before && tower_sends == sends_before);
            if (age >= 3) {
                assert(crossing_float(&c, target + 0x4c) == .0048f);
                assert(crossing_float(&c, target + 0x6c) == .6f);
            }
            assert(kr_read32(&c, 0x8c2f3078) == (age <= CROSS_CONTROL ? 0xff7fu : 0x8000u));
            mkg_crossing_stance(&c);
            unsigned jump = age >= CROSS_JUMP && age < CROSS_JUMP+3 ? 1 << (side*8) : 0;
            assert(kr_read32(&c, 0x8c2f3078) == (age <= CROSS_CONTROL ? 0xff7f - jump : 0x8000));
            assert(kr_read32(&c, 0x8c2f307c) == (age <= CROSS_CONTROL ? 0x77u : 0));
        }
        const unsigned expected[] = {75, 545, 770, 785, 775, 530, 420};
        const unsigned trim[] = {0, 6, 3, 6, 6, 12, 20};
        const unsigned speed[] = {0, 896, 896, 1280, 1152, 0, 0};
        const unsigned pan[] = {0, 0, 0, 1, 17, 0, 0};
        assert(!memcmp(tower_cues, expected, sizeof expected));
        assert(!memcmp(tower_trim, trim, sizeof trim));
        assert(!memcmp(tower_speed, speed, sizeof speed));
        assert(!memcmp(tower_pan, pan, sizeof pan));
        assert(kr_read8(&c, 0x8c3369a8) == (side ? 5 : 10));
        mkg_crossing_uppercut(&c);
        assert(kr_read8(&c, CROSS_AGE) == CROSS_DONE);
        assert(kr_read32(&c, geo + CROSS_CAP) == 0xbadc0de);
        assert(kr_read32(&c, pixels + CROSS_TEX) == 0xabc);
    }
    check_crossing_mix(&c);
    /* Rewind first into the fade, then to before the hit. No new audio
     * commands, and the mixer goes back to the player's own setting. */
    stock = 0;
    arena_select(&c, DROWNED_LINE);
    kr_write8(&c, CROSS_AGE, 6);
    mkg_crossing_tick(&c);
    assert(tower_send == 1);
    kr_write8(&c, CROSS_AGE, 2);
    mkg_crossing_tick(&c);
    assert(tower_send == 5);
    kr_write8(&c, CROSS_AGE, 0);
    mkg_crossing_tick(&c);
    assert(tower_send == 7 && !stock);
    kr_write8(&c, CROSS_AGE, 3);
    mkg_crossing_tick(&c);
    kr_write32(&c, 0x8c31622c, 1);
    mkg_crossing_tick(&c);
    assert(tower_send == 7 && !stock && kr_read8(&c, CROSS_AGE) == CROSS_DONE);
    kr_write32(&c, 0x8c31622c, 0);
    kr_write8(&c, 0x8c3369a8, 0);
    kr_write8(&c, CROSS_AGE, 3);
    mkg_crossing_tick(&c);
    arena_select(&c, CINDER_ROW);
    assert(!tower_send && !stock);
    assert(crossing_music(&c, 97) == 75);
    assert(kr_read8(&c, CROSS_AGE) == CROSS_DONE && !kr_read32(&c, CROSS_CLOCK));
    arena_select(&c, LADDER);
    assert(!crossing_geo(&c) && !kr_read32(&c, NIGHTS_KEY) && crossing_music(&c, 97) == 97);
    tower_hit = stock = online = 0;
    memset(kr_ram, 0, 1u << 24);
}

static void check_zones(void) {
    kr_ctx c = {0};
    classic = 1;
    stock = 0;
    mkg_arena_next(&c);
    mkg_arena_prev(&c);
    assert(stock == 2);
    classic = 0;
    online = 1;
    kr_write32(&c, 0x8c33619c, 2);
    arena_roster(&c);
    assert(!rs.zone);
    kr_write32(&c, 0x8c3361a0, 2);
    arena_roster(&c);
    assert(rs.zone == 1 && !arena_step(&c, 0, 3));
    kr_write32(&c, 0x8c5f2a5c + 312, 8);
    assert(!arena_step(&c, 0, 3));
    assert(arena_step(&c, 1, 2) && arena_vs_choice() == LADDER);
    assert(arena_step(&c, 1, 2) && arena_vs_choice() == DROWNED_LINE);
    assert(arena_step(&c, 1, 2) && arena_vs_choice() == CINDER_ROW);
    assert(arena_step(&c, 1, 3) && arena_vs_choice() == DROWNED_LINE);
    assert(arena_step(&c, 1, 3) && arena_vs_choice() == LADDER);
    kr_write32(&c, 0x8c2f3120, 0x1000);
    mkg_arena_match(&c);
    assert(!kr_read32(&c, ZONE_REQUEST) && rs.zone);
    kr_write32(&c, 0x8c004084, 1);
    mkg_arena_match(&c);
    assert(kr_read32(&c, ZONE_REQUEST) == 14 && !rs.zone);
    c.pr = 0x8c08ceba;
    mkg_arena_preload(&c);
    assert(kr_read32(&c, ZONE_CURRENT) == LADDER && kr_read32(&c, ZONE_ARGUMENT) == LADDER);
    arena_roster(&c);
    assert(arena_step(&c, 1, 3) && arena_vs_choice() == WIND);
    mkg_arena_match(&c);
    assert(kr_read32(&c, ZONE_REQUEST) == 14); /* Kode wins. */

    for (int net = 0; net < 2; ++net) {
        online = net;
        for (int i = 0; i < 2; ++i) {
            kr_write32(&c, ZONE_REQUEST, 0);
            rs.zone = 3 + i;
            mkg_arena_match(&c);
            assert(kr_read32(&c, ZONE_REQUEST) == 5);
            kr_write32(&c, ZONE_FLAGS, 0x1201);
            mkg_arena_wind(&c);
            assert(kr_read32(&c, ZONE_FLAGS) == (i ? 0x201u : 0x1001u));
            assert(kr_read32(&c, ZONE_RED) == (unsigned)!i);
        }
    }
    kr_write32(&c, ZONE_NAMES + 12*4, 123);
    mkg_arena_prev(&c);
    assert(arena_practice_choice(&c) == LADDER);
    mkg_arena_practice(&c);
    assert(kr_read32(&c, ZONE_NAMES + 12*4) == 123);
    c.pr = 0x8c15a9de;
    mkg_arena_preload(&c);
    assert(kr_read32(&c, ZONE_CURRENT) == LADDER && kr_read32(&c, ZONE_PRACTICE) == 12);
    mkg_arena_prev(&c);
    assert(arena_practice_choice(&c) == DROWNED_LINE);
    mkg_arena_prev(&c);
    assert(arena_practice_choice(&c) == CINDER_ROW);
    for (unsigned i = 0; i < ZONE_COUNT+1; ++i) {
        mkg_arena_next(&c);
        assert(kr_read32(&c, ZONE_PRACTICE) <= 12 && arena_practice_choice(&c) != SKULL);
    }
    assert(arena_practice_choice(&c) == LADDER);

    /* No disc in this test. Simulate an already verified local cache, then
     * exercise the same inputs with and without a compatible second copy. */
    assert(probe && probe() == MKG_NET_ARCADE_V1);
    shared = MKG_NET_SKULL_V1;
    assert(!skull_available());
    skull_data = calloc(1, SKULL_BYTES);
    assert(skull_data && probe() == (MKG_NET_SKULL_V1 | MKG_NET_ARCADE_V1));
    shared = 0;
    rs.zone = 1;
    assert(arena_step(&c, 1, 2) && arena_vs_choice() == LADDER);
    assert(arena_step(&c, 1, 2) && arena_vs_choice() == DROWNED_LINE);
    shared = MKG_NET_SKULL_V1;
    assert(arena_step(&c, 1, 3) && arena_vs_choice() == SKULL);
    assert(arena_step(&c, 1, 3) && arena_vs_choice() == LADDER);
    assert(arena_step(&c, 1, 2) && arena_vs_choice() == SKULL);
    kr_write32(&c, ZONE_REQUEST, 0);
    mkg_arena_match(&c);
    assert(kr_read8(&c, SKULL_ACTIVE) && kr_read32(&c, ZONE_REQUEST) == LADDER + 1);
    mkg_arena_next(&c);
    assert(arena_practice_choice(&c) == SKULL);
    shared = 0;
    assert(arena_practice_choice(&c) != SKULL);
    online = 0;
    assert(skull_available());
    classic = 1;
    assert(!probe() && !skull_available());
    classic = 0;
    free(skull_data);
    skull_data = NULL;
    memset(kr_ram, 0, 1u << 24);
}

/* Stand-ins for the routines under the arcade effects. One of them can be cut
 * short by an interrupt, at its first instruction or further in. */
enum { NOWHERE, AT_ENTRY, INSIDE };
static uint32_t ran[8], task_function, task_id, walked[4], walks;
static unsigned runs, cut_run, cut;
static int arcade_run(kr_ctx *c, uint32_t address) {
    if (cut && runs == cut_run) {
        c->resume = cut == AT_ENTRY ? address : address + 2;
        if (cut == AT_ENTRY) { cut = NOWHERE; return 0; }
        cut = NOWHERE;
    }
    assert(runs < 8);
    ran[runs++] = address;
    return 1;
}
void f_8c073640(kr_ctx *c) { arcade_run(c, 0x8c073640u); }
void f_8c080120(kr_ctx *c) { arcade_run(c, 0x8c080120u); }
void f_8c0801e0(kr_ctx *c) { arcade_run(c, 0x8c0801e0u); }
void f_8c09a580(kr_ctx *c) { arcade_run(c, 0x8c09a580u); }
void f_8c09a960(kr_ctx *c) { arcade_run(c, 0x8c09a960u); }
void f_8c150a60(kr_ctx *c) {
    if (arcade_run(c, 0x8c150a60u)) { task_function = c->r[4]; task_id = c->r[5]; }
}
void f_8c08a400(kr_ctx *c) { arcade_run(c, 0x8c08a400u); }
void f_8c168260(kr_ctx *c) { arcade_run(c, 0x8c168260u); }
void f_8c168d60(kr_ctx *c) { arcade_run(c, 0x8c168d60u); }
void f_8c118ee0(kr_ctx *c) {
    uint32_t light = arcade_at(kr_read32(c, 0x8c2f3114u)) + 60u;
    kr_write32(c, light, kr_f_bits(arcade_float(c, light) - .05f));
}
void f_8c167c40(kr_ctx *c) {   /* from the tail, by the link two words in */
    uint32_t list = arcade_at(kr_read32(c, 0x8c2f3104u));
    walks = 0;
    for (uint32_t o = kr_read32(c, list + 4); o; o = kr_read32(c, arcade_at(o + kr_read32(c, list + 8) + 2)))
        walked[walks++] = o;
}

/* What kr_call does once an interrupt has unwound every C frame: pick the
 * routine up where it stopped, without its hook, then go by the guest's PR. */
static void arcade_call(kr_ctx *c, void (*hook)(kr_ctx *), uint32_t back) {
    const uint32_t stack = c->r[15];
    runs = 0;
    c->pr = back;
    hook(c);
    for (uint32_t at = c->resume; at && at != back; at = c->resume) {
        c->resume = 0;
        if (at == 0x8c073640u) mkg_arcade_blast(c);
        else if (at == 0x8c080120u) mkg_arcade_organs(c);
        else if (at == 0x8c0801e0u) mkg_arcade_more_organs(c);
        else if (at == 0x8c09a580u) mkg_arcade_prison(c);
        else if (at == 0x8c09a960u) mkg_arcade_steam(c);
        else if (at == 0x8c150a60u) f_8c150a60(c);
        else assert(at & 2u);
        if (!c->resume) c->resume = c->pr;
    }
    c->resume = 0;
    assert(!cut && c->r[15] == stack && c->pr == back);
}

static void check_arcade(void) {
    enum { LIST = 0x8c600000u, OBJECT = 0x8c600100u, PART = 0x8c600200u, LINKS = 4 };
    kr_ctx c = {0};
    c.r[15] = 0x8c00ff80u;
    classic = online = shared = 0;

    /* The switch, its row in Options, and the agreement online. */
    static const char *const labels[] = {"Arcade Effects Disabled", "Arcade Effects Enabled"};
    kr_write32(&c, 0x8c00ee40u, 0x12345678u);
    for (unsigned on = 0; on < 2; ++on) {
        kr_write8(&c, ARCADE_ON, (uint8_t)on);
        assert(arcade_fx(&c) == (int)on);
        arcade_options_label(&c);
        assert(kr_read32(&c, ARCADE_LABEL) == ARCADE_TEXT);
        assert(!strcmp((char *)kr_ram + (ARCADE_TEXT & 0xffffffu), labels[on]));
    }
    assert(kr_read32(&c, 0x8c00ee40u) == 0x12345678u);
    for (unsigned old = 0; old < 2; ++old) {       /* beside an older copy, then in classic mode */
        online = !old;
        classic = old;
        shared = MKG_NET_SKULL_V1;
        kr_write32(&c, ARCADE_LABEL, 0x8c3377d0u);
        kr_write32(&c, ARCADE_TEXT, 0);
        arcade_options_label(&c);
        assert(!arcade_fx(&c) && arcade_net_offer() == (old ? 0 : MKG_NET_ARCADE_V1));
        assert(kr_read32(&c, ARCADE_LABEL) == 0x8c3377d0u && !kr_read32(&c, ARCADE_TEXT));
    }
    classic = 0;
    online = 1;
    shared = MKG_NET_ARCADE_V1;
    assert(arcade_fx(&c));
    online = shared = 0;

    /* Steam and organs come once each, in order, wherever an interrupt lands. */
    kr_write8(&c, ARCADE_BLOOD_ON, 1);
    static const uint32_t organs[] = {0x8c073640u, 0x8c080120u, 0x8c0801e0u};
    static const uint32_t steam[] = {0x8c09a580u, 0x8c150a60u};
    for (unsigned kind = NOWHERE; kind <= INSIDE; ++kind) {
        for (cut_run = 0; cut_run < 3; ++cut_run) {
            cut = kind;
            arcade_call(&c, mkg_arcade_blast, 0x8c081b7eu);
            assert(runs == 3 && !memcmp(ran, organs, sizeof organs));
        }
        for (cut_run = 0; cut_run < 2; ++cut_run) {
            cut = kind;
            task_function = task_id = 0;
            arcade_call(&c, mkg_arcade_prison, 0x8c08c0deu);
            assert(runs == 2 && !memcmp(ran, steam, sizeof steam));
            assert(task_function == 0x8c09a960u && task_id == 0x80u);
        }
    }
    cut = NOWHERE;
    arcade_call(&c, mkg_arcade_steam, 0x8c150000u);       /* the task itself */
    assert(runs == 1 && ran[0] == 0x8c09a960u);
    arcade_call(&c, mkg_arcade_blast, 0x8c074000u);       /* blood from anything else */
    assert(runs == 1);
    kr_write8(&c, ARCADE_BLOOD_ON, 0);
    arcade_call(&c, mkg_arcade_blast, 0x8c081b7eu);
    assert(runs == 1);
    kr_write8(&c, ARCADE_BLOOD_ON, 1);
    kr_write8(&c, ARCADE_ON, 0);
    arcade_call(&c, mkg_arcade_blast, 0x8c081b7eu);
    assert(runs == 1);
    arcade_call(&c, mkg_arcade_prison, 0x8c08c0deu);
    assert(runs == 1);

    /* The winner's two leftovers, and the clone's light after its 75 ticks. */
    for (unsigned on = 0; on < 2; ++on) {
        kr_write8(&c, ARCADE_ON, (uint8_t)on);
        kr_write32(&c, 0x8c2f3140u, 1);
        kr_write32(&c, 0x8c2f3144u, 7);
        arcade_call(&c, mkg_arcade_winner, 0x8c08a000u);
        assert(kr_read32(&c, 0x8c2f3140u) == !on && kr_read32(&c, 0x8c2f3144u) == (on ? 0u : 7u));
        kr_write32(&c, 0x8c2f3114u, (OBJECT & 0xffffffu) >> 2);
        kr_write32(&c, OBJECT + 60, kr_f_bits(1.f));
        for (unsigned tick = 0; tick < 75; ++tick) mkg_arcade_clone(&c);
        float light = arcade_float(&c, OBJECT + 60);
        assert(on ? light > .895f && light < .897f : light < 0);
    }

    /* A list with a flash in it is drawn from its other end. */
    uint32_t o[3];
    for (unsigned i = 0; i < 3; ++i) o[i] = ((0x8c601000u + 0x100u * i) & 0xffffffu) >> 2;
    for (unsigned i = 0; i < 3; ++i) {
        kr_write32(&c, arcade_at(o[i] + LINKS), i < 2 ? o[i + 1] : 0);
        kr_write32(&c, arcade_at(o[i] + LINKS + 2), i ? o[i - 1] : 0);
    }
    kr_write32(&c, LIST, o[0]);
    kr_write32(&c, LIST + 4, o[2]);
    kr_write32(&c, LIST + 8, LINKS);
    for (unsigned flash = 0; flash < 2; ++flash) {
        kr_write32(&c, arcade_at(o[1]) + 56, flash ? (ARCADE_FLASH & 0xffffffu) >> 2 : 0);
        for (unsigned draws = 0; draws < 2; ++draws) {
            kr_write32(&c, 0x8c2f3130u, draws ? 0x8c167da0u : 0x8c06b680u);
            kr_write32(&c, 0x8c2f3104u, (LIST & 0xffffffu) >> 2);
            for (unsigned again = 0; again < 2; ++again) {     /* cut at its first instruction */
                kr_write32(&c, ARCADE_DRAWING, o[again]);
                mkg_arcade_list(&c);
                assert(walks == 3 && walked[1] == o[1] && walked[0] == o[flash && draws ? 0 : 2]);
            }
        }
    }
    assert(kr_read32(&c, LIST) == o[0] && kr_read32(&c, LIST + 4) == o[2]);

    /* The quad: white at FF doubles the picture, and 70 dims it. */
    uint32_t object = arcade_at(o[1]);
    kr_write32(&c, 0x8c223d88u, 0x8c600300u);
    kr_write32(&c, 0x8c600300u, 0x10000000u);
    kr_write32(&c, 0x8c2f3104u, (PART & 0xffffffu) >> 2);
    kr_write32(&c, 0x8c2f3118u, o[1]);
    static const struct { uint32_t rgb555, bright, color; } tint[] = {
        {0x7fff, 0xff, 0xffffffffu}, {0x7fe0, 0xff, 0xffffff00u}, {0x7c00, 0xff, 0xffff0000u}, {0x7fff, 0x70, 0xff707070u}
    };
    for (unsigned i = 0; i < 4; ++i) {
        kr_write32(&c, ARCADE_FLASH + 28, tint[i].rgb555 << 16);
        kr_write32(&c, ARCADE_FLASH - 40, tint[i].bright);
        kr_write32(&c, 0x8c2f3118u, (OBJECT & 0xffffffu) >> 2);     /* something else first */
        arcade_call(&c, mkg_arcade_part, 0x8c1681dau);
        assert(!sends);
        kr_write32(&c, 0x8c2f3118u, o[1]);
        for (unsigned again = 0; again < 2; ++again) arcade_call(&c, mkg_arcade_part, 0x8c1681dau);
        assert(sends == 5 && sent[0][0] == 0x80000000u && sent[4][0] == 0xf0000000u);
        for (unsigned v = 1; v < 5; ++v) assert(sent[v][3] == kr_f_bits(1.f) && sent[v][6] == tint[i].color);
        assert(kr_read32(&c, ARCADE_DRAWING) == object);
        sends = 0;
    }
    kr_write32(&c, 0x8c600300u, 0x8c700000u);                      /* the list is not open */
    kr_write32(&c, ARCADE_DRAWING, 0);
    arcade_call(&c, mkg_arcade_part, 0x8c1681dau);
    assert(!sends);

    /* Blood nearer than Gold draws: a drop moves out and grows, so that it looks
     * the same. Leave it alone if it is far, on the HUD, unmarked or switched off. */
    kr_write32(&c, 0x8c2f3118u, (OBJECT & 0xffffffu) >> 2);
    kr_write32(&c, OBJECT + 48, 0xc1);
    for (unsigned i = 0; i < 6; ++i) {
        static const float at[3] = {.2f, -.1f, .5f};
        for (unsigned j = 0; j < 12; ++j)
            kr_write32(&c, j < 3 ? ARCADE_POSITION + 4*j : ARCADE_ROTATION + 4*(j - 3), kr_f_bits(j < 3 ? at[j] : .4f));
        if (i == 1) kr_write32(&c, ARCADE_POSITION + 8, kr_f_bits(3.f));
        kr_write32(&c, OBJECT + 52, i == 2 ? 2 : 0);
        kr_write32(&c, PART + 32, i == 3 ? 0 : 0x80);
        kr_write8(&c, ARCADE_BLOOD_ON, i != 4);
        arcade_call(&c, mkg_arcade_part, i == 5 ? 0x8c168cc4u : 0x8c1681dau);   /* 5: a part of a part */
        float x = arcade_float(&c, ARCADE_POSITION), z = arcade_float(&c, ARCADE_POSITION + 8);
        float turn = arcade_float(&c, ARCADE_ROTATION + 32);
        if (!i) assert(fabsf(z - 1.25f) < 1e-5f && fabsf(x - .5f) < 1e-5f && fabsf(turn - 1.f) < 1e-5f);
        else assert(z == (i == 1 ? 3.f : .5f) && x == .2f && turn == .4f);
        assert(!kr_read32(&c, ARCADE_DRAWING));
    }

    /* Splats are sprites. Their corners go in front of Gold's HUD, whatever was
     * in the scratch before: at start-up it holds text. */
    kr_write8(&c, ARCADE_BLOOD_ON, 1);
    kr_write32(&c, PART + 32, 0x280);
    c.fr[4] = kr_f_bits(.1f); c.fr[5] = kr_f_bits(.2f); c.fr[6] = kr_f_bits(.5f);
    c.r[4] = 0x8c600400u;
    arcade_call(&c, mkg_arcade_part, 0x8c1681dau);
    assert(kr_read32(&c, ARCADE_DRAWING) == 1);
    c.r[0] = 9;
    arcade_call(&c, mkg_arcade_corner, 0x8c169fb0u);
    assert(!runs && !c.r[0] && fabsf(arcade_float(&c, 0x8c600400u) - 422.4f) < 1e-3f);
    assert(fabsf(arcade_float(&c, 0x8c600404u) - 444.8f) < 1e-3f && fabsf(arcade_float(&c, 0x8c600408u) - 6.2f) < 1e-3f);
    c.fr[6] = kr_f_bits(.05f);
    arcade_call(&c, mkg_arcade_corner, 0x8c169fb0u);
    assert(!runs && c.r[0] == 1);
    kr_write32(&c, ARCADE_DRAWING, 0x41474553u);
    arcade_call(&c, mkg_arcade_corner, 0x8c169fb0u);
    assert(runs == 1);
    memset(kr_ram, 0, 1u << 24);
}

/* Model only the stock loader's equal-parity rule. Verify the active
 * appearance seen inside the hook and both sides after it returns. */
static unsigned loaded_costume[2];
void f_8c1328e0(kr_ctx *c) {
    unsigned p = kr_read32(c, 0x8c2f3134u);
    assert(p < 2);
    unsigned a = kr_read32(c, RAM_P1_COSTUME), b = kr_read32(c, RAM_P1_COSTUME + 4);
    if (kr_read32(c, RAM_P1_FIGHTER) == kr_read32(c, RAM_P2_FIGHTER) && !((a ^ b) & 1u))
        kr_write32(c, RAM_P1_COSTUME + 4, b ^ 1u);
    loaded_costume[p] = kr_read32(c, RAM_P1_COSTUME + 4 * p);
}

static void load_pair(kr_ctx *c, unsigned a, unsigned b, unsigned expected) {
    kr_write32(c, RAM_P1_COSTUME, a);
    kr_write32(c, RAM_P1_COSTUME + 4, b);
    kr_write8(c, 0x8c33620cu, 1);
    for (unsigned p = 0; p < 2; ++p) {
        kr_write32(c, 0x8c2f3130u, kr_read32(c, RAM_P1_FIGHTER + 8 * p));
        kr_write32(c, 0x8c2f3134u, p);
        mkg_cyber_load(c);
        assert(kr_read32(c, RAM_P1_COSTUME) == a);
        assert(kr_read32(c, RAM_P1_COSTUME + 4) == expected);
    }
    assert(loaded_costume[0] == a && loaded_costume[1] == expected);
    kr_write8(c, 0x8c33620cu, 0);
}

/* Both three-outfit row types have two distinct choices of the same parity.
 * Repeated appearances remain ties. Classic and modules retain stock behavior. */
static void check_retail_pairs(void) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    kr_write32(&c, RAM_P1_FIGHTER, 1);
    kr_write32(&c, RAM_P2_FIGHTER, 1);
    uint32_t row = 0x8c32ce78u + 4;
    for (unsigned third = 2; third <= 3; ++third) {
        for (unsigned i = 0; i < 4; ++i) kr_write8(&c, row + i, i == third ? i : i & 1u);
        for (unsigned a = 0; a < 4; ++a) {
            for (unsigned b = 0; b < 4; ++b) {
                int clash = kr_read8(&c, row + a) == kr_read8(&c, row + b);
                load_pair(&c, a, b, meat_enabled() ? b ^ (unsigned)clash : b ^ !((a ^ b) & 1u));
            }
        }
    }
    classic = 1;
    load_pair(&c, 1, 3, 2);
    classic = 0;
    kr_write32(&c, 0x8c21f044u, 1);
    kr_write32(&c, RAM_P1_FIGHTER + 4, 12);
    kr_write32(&c, RAM_P2_FIGHTER + 4, 11);
    load_pair(&c, 1, 3, meat_enabled() ? 3 : 2);
    load_pair(&c, 3, 3, 2);
    for (unsigned p = 2; p < 4; ++p) {
        kr_write32(&c, 0x8c2f3130u, p == 2 ? 12 : 11);
        assert(teams_distinct(&c, p, 1, 3));
    }
    /* Two identical partners share a second, genuinely duplicated look. */
    kr_write32(&c, RAM_P2_FIGHTER + 4, 12);
    for (unsigned i = 0; i < 4; ++i) kr_write8(&c, 0x8c32ce78u + 4 * 12 + i, i & 1);
    load_pair(&c, 1, 3, 2);
    kr_write32(&c, 0x8c21f044u, 0);
}

#ifndef MKG_EXTRA_FIGHTER
/* The texture descriptor follows the requested blue, even when Sektor
 * or another robot occupies the model record that normally supplies it. */
static unsigned expected_suit;
static void inspect_suit(kr_ctx *c) {
    uint32_t record = kr_read32(c, 0x8c32c7b8u);
    assert(record == 0x8c55d2e0u || record == 0x8c55d2ecu);
    uint32_t file = kr_read32(c, record);
    assert(file == 0x8c2f28a4u + 20 * expected_suit);
    assert(kr_read16(c, file + 10) == (expected_suit ? ICE_KEY | SE_ALT : CYBER_KEY | SE_MAIN));
}

static void check_blue_pairs(void) {
    kr_ctx c = {0};
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t record = 0x8c55d2e0u + 12 * i, file = 0x8c2f28a4u + 20 * i;
        kr_write32(&c, 0x8c32cb18u + 12 * i, record);
        kr_write32(&c, record, file);
        kr_write16(&c, file + 10, SE_MAIN + i);
    }
    for (unsigned p = 0; p < 2; ++p) {
        for (unsigned enemy = 0; enemy < 3; ++enemy) {
            for (unsigned a = 0; a < 2; ++a) {
                for (unsigned b = 0; b < 2; ++b) {
                    memset(&rs, 0, sizeof rs);
                    rs.hidden_slot[p] = EXTRA_SLOT;
                    rs.hidden_slot[1-p] = enemy == 0 ? EXTRA_SLOT : enemy == 1 ? SMOKE_SLOT : 3;
                    kr_write32(&c, RAM_P1_FIGHTER + 8 * p, 4);
                    kr_write32(&c, RAM_P1_FIGHTER + 8 * (1-p), enemy == 0 ? 4 : enemy == 1 ? 0 : 22);
                    kr_write32(&c, RAM_P1_COSTUME + 4 * p, a);
                    kr_write32(&c, RAM_P1_COSTUME + 4 * (1-p), b);
                    lock_outfit(&c, p);
                    lock_outfit(&c, 1-p);
                    expected_suit = a ^ (p && !enemy && a == b);
                    assert(robot_color(p) == expected_suit);
                    kr_write32(&c, 0x8c2f3134u, p);
                    kr_write32(&c, 0x8c2f3130u, 4);
                    cyber_model(&c, inspect_suit, CYBER_LOAD);
                    for (unsigned i = 0; i < 2; ++i) {
                        uint32_t file = 0x8c2f28a4u + 20 * i;
                        assert(kr_read32(&c, 0x8c55d2e0u + 12 * i) == file);
                        assert(kr_read16(&c, file + 10) == SE_MAIN + i);
                    }
                }
            }
        }
    }
    memset(&rs, 0, sizeof rs);
}

static void inspect_masked_suit(kr_ctx *c) {
    uint32_t record = kr_read32(c, 0x8c32c6f8u);
    assert(record == 0x8c55b6c0u || record == 0x8c55b6d8u);
    uint32_t file = kr_read32(c, record);
    assert(file == 0x8c2f2570u + 40 * expected_suit);
    assert(kr_read16(c, file + 10) ==
           (expected_suit ? HUMAN_ALT_KEY | SZ_MASKED_ALT : HUMAN_KEY | SZ_MAIN));
}

static void check_masked_pairs(void) {
    kr_ctx c = {0};
    for (unsigned i = 0; i < 2; ++i) {
        uint32_t record = 0x8c55b6c0u + 24 * i, file = 0x8c2f2570u + 40 * i;
        kr_write32(&c, 0x8c32c7b8u + 24 * i, record);
        kr_write32(&c, record, file);
        kr_write16(&c, file + 10, i ? SZ_MASKED_ALT : SZ_MAIN);
        kr_write32(&c, RAM_P1_HIDMODE + 4 * i, 1);
    }
    kr_write32(&c, 0x8c2f3078u, 0);
    kr_write32(&c, 0x8c2f307cu, 0);
    for (unsigned p = 0; p < 2; ++p) {
        for (unsigned mirror = 0; mirror < 2; ++mirror) {
            for (unsigned a = 0; a < 2; ++a) {
                for (unsigned b = 0; b < 2; ++b) {
                    memset(&rs, 0, sizeof rs);
                    rs.hidden_slot[p] = SMOKE_SLOT;
                    rs.hidden_slot[1-p] = mirror ? SMOKE_SLOT : 0;
                    kr_write32(&c, RAM_P1_FIGHTER + 8 * p, 0);
                    kr_write32(&c, RAM_P1_FIGHTER + 8 * (1-p), mirror ? 0 : 4);
                    kr_write32(&c, RAM_P1_COSTUME + 4 * p, a);
                    kr_write32(&c, RAM_P1_COSTUME + 4 * (1-p), mirror ? b : 2 * b);
                    lock_outfit(&c, p);
                    lock_outfit(&c, 1-p);
                    expected_suit = a ^ (p && mirror && a == b);
                    assert(human_smoke(&c, p) && robot_color(p) == expected_suit);
                    /* Two shades of the same face need two live VS records. */
                    assert(human_vs_separate(&c, p) == (!mirror || p == 1));
                    kr_write32(&c, 0x8c2f3134u, p);
                    kr_write32(&c, 0x8c2f3130u, 0);
                    cyber_model(&c, inspect_masked_suit, CYBER_LOAD);
                    for (unsigned i = 0; i < 2; ++i) {
                        uint32_t file = 0x8c2f2570u + 40 * i;
                        assert(kr_read32(&c, 0x8c55b6c0u + 24 * i) == file);
                        assert(kr_read16(&c, file + 10) == (i ? SZ_MASKED_ALT : SZ_MAIN));
                    }
                }
            }
        }
    }
    kr_write32(&c, 0x8c2f3078u, ~0u);
    kr_write32(&c, 0x8c2f307cu, ~0u);
    kr_write32(&c, RAM_P1_HIDMODE, 0);
    kr_write32(&c, RAM_P2_HIDMODE, 0);
    memset(&rs, 0, sizeof rs);
}

static void check_smoke_pairs(void) {
    kr_ctx c = {0};
    static const unsigned keys[] = {SMOKE_KEY, PURPLE_KEY, SILVER_KEY, VIOLET_KEY};
    kr_write32(&c, RAM_P1_HIDMODE, 0);
    kr_write32(&c, RAM_P2_HIDMODE, 0);
    kr_write32(&c, RAM_P1_FIGHTER, 0);
    kr_write32(&c, RAM_P2_FIGHTER, 0);
    for (unsigned i = 0; i < 4; ++i) portrait_tex[SMOKE_PORTRAIT + i] = 100 + i;
    for (unsigned first = 0; first < 2; ++first) {
        for (unsigned a = 0; a < 4; ++a) {
            for (unsigned b = 0; b < 4; ++b) {
                memset(&rs, 0, sizeof rs);
                kr_write32(&c, RAM_P1_COSTUME, a);
                kr_write32(&c, RAM_P1_COSTUME + 4, b);
                rs.hidden_slot[0] = rs.hidden_slot[1] = SMOKE_SLOT;
                rs.robot_color[0] = a;
                rs.robot_color[1] = b;
                unsigned out = a == b ? b ^ 2u : b;
                assert(robot_shared(SMOKE_SLOT) && robot_preview(SMOKE_SLOT, 0) == 100 + a && robot_preview(SMOKE_SLOT, 1) == 100 + out);
                lock_outfit(&c, first);
                assert(robot_color(first) == (first ? b : a));
                lock_outfit(&c, 1 - first);
                assert(robot_color(0) == a && robot_color(1) == out);
                assert(robot_key(0) == keys[a] && robot_key(1) == keys[out]);
                assert(smoke_palette(0xfc00, a, 0) != smoke_palette(0xfc00, out, 0));
                assert(smoke_palette(0xffe0, a, 1) != smoke_palette(0xffe0, out, 1));
                load_pair(&c, a, b, out);
                assert(rs.robot_color[0] == a && rs.robot_color[1] == b);
                assert(robot_color(1) == out);
            }
        }
    }
    for (unsigned i = 0; i < 4; ++i) portrait_tex[SMOKE_PORTRAIT + i] = 0;
    /* Smoke, Scorpion and Human Smoke share a moveset ID, not a costume. */
    rs.human[0] = 1;
    assert(!robot_pair(SMOKE_SLOT) && robot_color(1) == 3);
    load_pair(&c, 1, 3, 3);
    rs.human[0] = 0;
    rs.meat[0] = MEAT_LOCK | 25;
    assert(!robot_pair(SMOKE_SLOT) && robot_color(1) == 3);
    load_pair(&c, 0, 0, 0);
    rs.meat[0] = 0;
    rs.pick[0].hidden = 0;
    assert(!robot_pair(SMOKE_SLOT) && robot_color(1) == 3);
    load_pair(&c, 3, 3, 3);
    /* Same internal ID, different fighters in 2 on 2. A genuine
     * match between the second partners still takes priority. */
    kr_write32(&c, 0x8c21f044u, 1);
    kr_write32(&c, RAM_P1_FIGHTER + 4, 19);
    kr_write32(&c, RAM_P2_FIGHTER + 4, 21);
    for (unsigned p = 0; p < 2; ++p) {
        rs.pick[p].hidden = SMOKE_SLOT;
        rs.pick[1 - p].hidden = 0;
        rs.robot_color[p] = 0;
        load_pair(&c, 0, 0, 0);
    }
    kr_write32(&c, RAM_P2_FIGHTER + 4, 19);
    load_pair(&c, 0, 0, 1);
    kr_write32(&c, 0x8c21f044u, 0);
    memset(&rs, 0, sizeof rs);
}

/* Optional check with a local US V1.006 boot file. Only read the three
 * relevant tables. Determine distinct costumes from the appearance
 * records independently of the selector's four-column index. */
/* The card ID is private to the portrait hooks. It must never become
 * a fifth appearance index, an extra playable fighter or a model key. */
/* Use the actual loader and page-upload hooks with a synthetic swatch.
 * In a mirror match each shared source descriptor must be back in its
 * retail state when we ask the game to load the other fighter. */
static unsigned test_vs_loads;
void f_8c0ec620(kr_ctx *c) {
    uint32_t slot = kr_read32(c, 0x8c2f3104u) << 2;
    assert(slot == 0x8c602000u);
    uint32_t file = kr_read32(c, slot);
    assert(file == 0x8c601000u);
    assert(kr_read16(c, file+10) == portrait_tag(wardrobe_find(8,1),87));
    ++test_vs_loads;
}

static unsigned test_vs_draws;
void f_8c13adc0(kr_ctx *c) {
    uint32_t id = kr_read32(c, 0x8c2f3130u);
    assert(id == 8);
    uint32_t row = 0x8c32e194u + id*16;
    assert(kr_read32(c, row) == 31 && kr_read32(c, row+4) == 32);
    assert(kr_read32(c, row+8) == 33 && kr_read32(c, row+12) == 34);
    ++test_vs_draws;
}

static void check_versus_palettes(void) {
    kr_ctx c = {0};
    memset(kr_ram, 0, 1u << 24);
    memset(&rs, 0, sizeof rs);
    classic = 0;
    unsigned qc = wardrobe_find(8,1), lao = wardrobe_find(21,1);
    assert(!wardrobe_palette(0).key && !wardrobe_palette(CARD_COUNT).key);
    assert(wardrobe_palette(CY_LIME).key == 89 && palette_head(CY_LIME));
    assert(!wardrobe_palette(QC_IVORY).key && !wardrobe_palette(QC_GOLD).key);
    assert(!wardrobe_palette(wardrobe_find(4,1)).key); /* unmasked */
    assert(wardrobe_palette(wardrobe_find(4,2)).key == 74);
    assert(!wardrobe_find(11,0) && wardrobe_find(11,1)); /* Kai already has the sash. */
    unsigned liu = wardrobe_find(3,0), bare = wardrobe_find(3,1);
    uint16_t skin = outfit_rgb(24,17,12), tank = wardrobe_tint(liu,100,130,skin);
    assert(tank != skin && ((tank>>10)&31) > 3*((tank>>5)&31));
    assert(wardrobe_tint(liu,148,160,skin) == skin); /* fist */
    assert(wardrobe_tint(liu,100,90,skin) == skin);  /* neckline */
    assert(wardrobe_tint(bare,100,130,skin) == skin);
    uint16_t black = outfit_rgb(4,4,4);
    assert(wardrobe_tint(wardrobe_find(2,0),80,66,black) != black);
    assert(wardrobe_tint(wardrobe_find(2,1),80,66,black) == black);
    unsigned ice = wardrobe_find(4,2), orange = wardrobe_find(0,1);
    uint16_t scar = outfit_rgb(26,7,5), honey = outfit_rgb(26,19,6);
    assert(wardrobe_tint(ice,75,38,scar) == scar);
    assert(wardrobe_tint(ice,160,65,skin) == skin);
    assert(wardrobe_tint(ice,55,100,skin) == skin);
    assert(wardrobe_tint(ice,211,94,skin) != skin);
    assert(wardrobe_tint(ice,55,126,skin) != skin);
    assert(wardrobe_tint(orange,53,29,honey) == honey);   /* eyes */
    assert(wardrobe_tint(orange,20,118,honey) == honey); /* fingers */
    assert(wardrobe_tint(orange,124,53,honey) != honey);
    assert(wardrobe_tint(wardrobe_find(9,1),48,156,honey) != honey);
    assert(wardrobe_palette(lao).key == 88 && palette_head(lao));
    assert(wardrobe_tint(lao,180,193,outfit_rgb(29,24,3)) == outfit_rgb(29,10,3));
    assert(wardrobe_tint(lao,105,196,outfit_rgb(8,6,1)) == outfit_rgb(8,2,1));
    assert(wardrobe_tint(lao,121,176,skin) == skin);
    unsigned baraka = wardrobe_find(18,1);
    uint16_t silver = outfit_rgb(27,29,29), teal = outfit_rgb(0,13,13);
    assert(wardrobe_tint(baraka,81,56,silver) == silver);   /* teeth */
    assert(wardrobe_tint(baraka,160,161,silver) == silver); /* ribs */
    assert(wardrobe_tint(baraka,122,56,teal) != teal);      /* collar */
    assert(wardrobe_tint(baraka,190,173,teal) != teal);     /* belt */
    assert(wardrobe_head_color(21, 26, 50, outfit_rgb(30,2,2)) == outfit_rgb(30,24,2));
    assert(wardrobe_head_color(21, 26, 14, outfit_rgb(30,2,2)) == outfit_rgb(30,2,2));
    struct vs_palette color = wardrobe_palette(qc);
    assert(color.key == 78 && color.width == 240 && color.height == 188 && !palette_head(qc));
    for (unsigned i = 0; i < 2; ++i) {
        kr_write32(&c, RAM_P1_FIGHTER+8*i, 8);
        kr_write32(&c, RAM_P1_COSTUME+4*i, i);
        kr_write8(&c, 0x8c32ce78u+8*4+i, (uint8_t)i);
    }
    assert(!portrait_worn(&c,0,1) && portrait_worn(&c,1,1) == qc);
    const uint32_t table = 0x8c32e314u, app = 0x8c600000u, proxy = 0x8c602000u;
    kr_write32(&c, table+8*4, app);
    kr_write32(&c, app, app+4096);
    kr_write32(&c, table+19*4, proxy);
    kr_write32(&c, proxy, proxy+4096);
    kr_write16(&c, proxy+4096+10, 87);
    kr_write16(&c, app+4096+10, 77);
    assert(!prototype_vs_load(&c,1) && !test_vs_loads); /* wrong source */
    kr_write16(&c, app+4096+10, 78);
    assert(prototype_vs_load(&c,1) && test_vs_loads == 1);
    assert(kr_read32(&c, proxy) == proxy+4096 && kr_read16(&c, proxy+4096+10) == 87);
    assert(kr_read32(&c, app) == app+4096 && kr_read16(&c, app+4096+10) == 78);
    const uint32_t img = 0x8c700040u, page = 0x8c2f2154u + 4*9;
    c.pr = 0x8c0618e0u;
    kr_write32(&c, img-64, 0x76312e30u);
    kr_write32(&c, img-60, 0x40040u);
    kr_write32(&c, img-32, 0x01000200u);
    uint16_t blue = outfit_rgb(0,6,8), red = outfit_rgb(31,4,4);
    uint32_t arm = img+1024*124+2*200, jewel = img+1024*90+2*102;
    uint32_t wrist = img+1024*90+2*194, head = img+1024*36+2*79;
    uint32_t edge = img+1024*124+2*240, shadow = img+1024*188+2*200;
    kr_write16(&c, arm, blue);
    kr_write16(&c, arm+2, blue & 0x7fff);
    kr_write16(&c, jewel, red);
    kr_write16(&c, wrist, red);
    kr_write16(&c, head, 0xdef7);
    kr_write16(&c, edge, blue);
    kr_write16(&c, shadow, blue);
    kr_write32(&c, page, portrait_tag(lao,87));
    prototype_upload(&c,9,img);
    assert(kr_read16(&c, arm)==blue && !prototype_vs_draw(&c,1));
    kr_write32(&c, page, portrait_tag(qc,87));
    prototype_upload(&c,9,img);
    assert(kr_read16(&c, arm)==outfit_rgb(10,0,1) && kr_read16(&c, jewel)==outfit_rgb(4,31,4));
    assert(kr_read16(&c, arm+2)==(blue & 0x7fff) && kr_read16(&c, wrist)==red);
    assert(kr_read16(&c, head)==0xdef7 && kr_read16(&c, edge)==blue && kr_read16(&c, shadow)==blue);
    uint32_t row = 0x8c32e194u + 8*16, links = 0x8c32e194u + 19*16;
    kr_write32(&c, row, 23);
    kr_write32(&c, row+4, 24);
    kr_write32(&c, row+8, 33);
    kr_write32(&c, row+12, 34);
    kr_write32(&c, links, 31);
    kr_write32(&c, links+4, 32);
    assert(prototype_vs_draw(&c,1) && test_vs_draws == 1);
    assert(kr_read32(&c, row) == 23 && kr_read32(&c, row+4) == 24);
    assert(kr_read32(&c, links) == 31 && kr_read32(&c, links+4) == 32);
}

static void check_wardrobe(void) {
    kr_ctx c = {0};
    memset(kr_ram, 0, 1u << 24);
    memset(&rs, 0, sizeof rs);
    classic = 0;
    unsigned seen[23] = {0}, alts = 0;
    assert(!portrait_source(0) && !portrait_source(CARD_COUNT));
    for (unsigned i = PROTO_COUNT; i < CARD_COUNT; ++i) {
        const struct outfit_source *src = portrait_source(i);
        unsigned id = src->fighter, slot = src->suit;
        assert(id < 23 && slot < 4 && !(seen[id] & (1u << slot)));
        seen[id] |= 1u << slot;
        alts += slot != 0;
        assert(wardrobe_find(id, slot) == i && portrait_fighter(i) == id);
        assert(portrait_rig(i) < sizeof outfit_poses / sizeof outfit_poses[0]);
        assert(src->lba && src->bytes && src->head && src->arm && src->far_arm);
        assert(portrait_tag(i,85) < CYBER_KEY && portrait_tag(i,85) > 255);
        assert(portrait_tag(i,85) != portrait_tag(i-1,85));
        kr_write32(&c, RAM_P1_FIGHTER, id);
        kr_write32(&c, RAM_P1_COSTUME, slot);
        kr_write8(&c, 0x8c32ce78u + id*4 + slot, (uint8_t)slot);
        assert(portrait_worn(&c, 0, 1) == i && !prototype_requested(&c, 0));
        assert(portrait_worn(&c, 0, 0) == (slot ? i : 0));
        classic = 1;
        assert(!portrait_worn(&c, 0, 1) && !portrait_worn(&c, 0, 0));
        classic = 0;
        rs.meat[0] = MEAT_LOCK;
        assert(!portrait_worn(&c, 0, 1));
        rs.meat[0] = 0;
        kr_write32(&c, RAM_P1_MEAT, 1);
        assert(!portrait_worn(&c, 0, 1));
        kr_write32(&c, RAM_P1_MEAT, 0);
    }
    assert(alts == 34);
    for (unsigned i = 0; i < 23; ++i) assert(seen[i] & 2u);
    for (unsigned p = 0; p < 2; ++p) {
        kr_write32(&c, RAM_P1_FIGHTER + 8*p, p ? 18 : 19);
        kr_write32(&c, RAM_P1_COSTUME + 4*p, 1);
    }
    assert(prototype_vs_id(&c, 0) != prototype_vs_id(&c, 1));
    kr_write32(&c, RAM_P1_COSTUME + 4, 0);
    assert(prototype_vs_id(&c, 0) == 21);
    kr_write32(&c, RAM_P1_FIGHTER, 0);
    rs.pick[0].hidden = SMOKE_SLOT;
    assert(!portrait_worn(&c, 0, 1));
    rs.human[0] = 1;
    assert(!portrait_worn(&c, 0, 1));
    memset(&rs, 0, sizeof rs);
    kr_write32(&c, RAM_P1_FIGHTER, 4);
    kr_write32(&c, RAM_P2_FIGHTER, 1);
    kr_write32(&c, RAM_P1_FIGHTER + 4, 3);
    kr_write32(&c, RAM_P2_FIGHTER + 4, 3);
    kr_write32(&c, RAM_P1_COSTUME, 0);
    kr_write32(&c, 0x8c21f044u, 1);
    assert(portrait_worn(&c, 1, 1) == wardrobe_find(1, 1));
    rs.pick[0].partner = LK_BLACK;
    assert(!portrait_worn(&c, 1, 1));
    kr_write32(&c, 0x8c21f044u, 0);
    kr_write32(&c, RAM_P1_FIGHTER, 8);
    kr_write32(&c, RAM_P2_FIGHTER, 8);
    rs.pick[0].locked = rs.pick[1].locked = QC_IVORY;
    assert(portrait_worn(&c, 0, 1) == QC_IVORY && portrait_worn(&c, 1, 1) == QC_GOLD);
    /* A single reflection of the grip, like the chest. Check that
     * rolling either palm leaves the forearm axis and wrist attached. */
    for (int i = 0; i < 2; ++i) {
        meat_pose arm = meat_turn((meat_vec){1,2,3}, 0, i ? 1.379f : .028f, i ? -.429f : -.937f);
        meat_pose g = prototype_grip(arm, i ? 1.91f : 2.223f);
        assert(g.origin.x == 1 && g.origin.y == 2 && g.origin.z == 3);
        assert(g.y.x == arm.y.x && g.y.y == arm.y.y && g.y.z == arm.y.z);
        float det = g.x.x * (g.y.y*g.z.z - g.y.z*g.z.y) -
                    g.x.y * (g.y.x*g.z.z - g.y.z*g.z.x) +
                    g.x.z * (g.y.x*g.z.y - g.y.y*g.z.x);
        assert(fabsf(det + 1) < 1e-5f);
    }
}

static void read_table(FILE *f, unsigned address, unsigned length) {
    assert(!fseek(f, address - 0x8c010000u, SEEK_SET));
    assert(fread(kr_ram + (address & 0xffffffu), 1, length, f) == length);
}

static void check_disc_outfits(const char *path) {
    if (!path || !*path) return;
    kr_ctx c = {0};
    memset(kr_ram, 0, 1u << 24);
    FILE *f = fopen(path, "rb");
    assert(f);
    read_table(f, 0x8c3371f8u, 20);
    read_table(f, 0x8c32c6f8u, 23 * 48);
    read_table(f, 0x8c32ce78u, 23 * 4);
    /* Every retail recolor must use that fighter's actual VS file.
     * Distinct tag blocks keep simultaneous palette picks independent. */
    read_table(f, 0x8c32e314u, 23 * 4);
    unsigned palette_count = 0;
    for (unsigned i = 1; i < CARD_COUNT; ++i) {
        struct vs_palette color = wardrobe_palette(i);
        if (!color.key) continue;
        ++palette_count;
        uint32_t app = kr_read32(&c, 0x8c32e314u + 4*portrait_fighter(i));
        read_table(f, app, 4);
        uint32_t desc = kr_read32(&c, app);
        read_table(f, desc, 12);
        assert(kr_read16(&c, desc+10) == color.key);
        assert(color.width <= 512 && color.width && color.height <= 256 && color.height);
        for (unsigned j = 1; j < i; ++j)
            assert(portrait_tag(i,85) != portrait_tag(j,85));
    }
    assert(palette_count == 22);
    /* Resolve each source key and shoulder/head index directly from
     * the supplied US executable, including Goro's shared geometry. */
    for (unsigned i = PROTO_COUNT; i < CARD_COUNT; ++i) {
        const struct outfit_source *src = portrait_source(i);
        unsigned record = SUIT_ROW + src->fighter * 48 + src->suit * 12;
        uint32_t app = kr_read32(&c, record);
        read_table(f, app, 4);
        uint32_t desc = kr_read32(&c, app);
        read_table(f, desc, 12);
        assert(src->key == kr_read16(&c, desc + 10));
        uint32_t tree = kr_read32(&c, record+4), end = kr_read32(&c, record+8);
        assert(end > tree && end-tree <= 32*32);
        read_table(f, tree, end-tree);
        unsigned parts = 0;
        for (uint32_t node = tree; node < end; node += 32) {
            unsigned part = kr_read32(&c, node+24);
            unsigned pose = kr_read16(&c, node+2);
            if (pose == 32 && src->head == part) parts |= 1;
            if (pose == 80 && src->arm == part) parts |= 2;
            if (pose == 96 && src->far_arm == part) parts |= 4;
        }
        assert(parts == 7);
    }
    fclose(f);

    unsigned seen = 0, total = 0;
    for (unsigned cell = 1; cell <= 23; ++cell) {
        unsigned id = cell <= 20 ? kr_read8(&c, 0x8c3371f8u + cell - 1) : hidden_defs[cell - 21].fighter_id;
        assert(id < 23 && !(seen & (1u << id)));
        seen |= 1u << id;
        const uint8_t *row = kr_ram + 0x32c6f8u + id * 48;
        unsigned first[4], count = 0;
        for (unsigned i = 0; i < 4; ++i) {
            unsigned j = 0;
            while (j < i && memcmp(row + i * 12, row + j * 12, 12)) ++j;
            if (j == i) first[count++] = i;
            assert(kr_read8(&c, 0x8c32ce78u + id * 4 + i) == j);
        }
        total += count;
        for (online = 0; online <= 1; ++online) {
            for (unsigned p = 0; p < 2; ++p) {
                memset(&rs, 0, sizeof rs);
                rs.hidden_slot[p] = cell <= 20 ? 0 : cell - 20;
                kr_write32(&c, RAM_P1_SLOT + 4 * p, cell <= 20 ? cell : hidden_defs[cell - 21].base_slot);
                uint32_t addr = RAM_P1_COSTUME + 4 * p;
                kr_write32(&c, addr, 0);
                for (unsigned i = 0; i < count; ++i) {
                    unsigned before = kr_read32(&c, addr);
                    assert(before == first[i] && !rs.meat[p] && !rs.pick[p].preview);
                    kr_write32(&c, 0x8c33619cu + 4*p, 1);
                    wardrobe_hover(&c);
                    assert((wardrobe_preview[p] & PROTO_INDEX) ==
                           (before ? wardrobe_find(id, before) : 0));
                    kr_write32(&c, 0x8c33619cu + 4*p, 0);
                    kr_write32(&c, addr, (before + 1) & 3u);
                    meat_flip_done(&c, p, before);
                }
                for (unsigned suit = 1; suit < PROTO_COUNT; ++suit) {
                    if (prototype_suits[suit].fighter != id) continue;
                    assert(!kr_read32(&c, addr) && !rs.meat[p]);
                    assert(prototype_choice(&c, p) == suit);
                    kr_write32(&c, addr, 1);
                    meat_flip_done(&c, p, 0);
                }
                assert(rs.meat[p] == cell && !rs.pick[p].preview);
                kr_write32(&c, addr, 1);
                meat_flip_done(&c, p, 0);
                assert(!kr_read32(&c, addr) && !rs.meat[p]);
            }
            kr_write32(&c, RAM_P1_FIGHTER, id);
            kr_write32(&c, RAM_P2_FIGHTER, id);
            /* The individual turn checks reset both cursors. Put the
             * first one back on row five for two-player previews. */
            rs.hidden_slot[0] = rs.hidden_slot[1];
            for (unsigned a = 0; a < 4; ++a)
                for (unsigned b = 0; b < 4; ++b) {
                    unsigned expected = b ^ !memcmp(row + a * 12, row + b * 12, 12);
                    assert(memcmp(row + a * 12, row + expected * 12, 12));
                    kr_write32(&c, RAM_P1_COSTUME, a);
                    kr_write32(&c, RAM_P1_COSTUME + 4, b);
                    unsigned look1 = portrait_worn(&c, 0, 1), look2 = portrait_worn(&c, 1, 1);
                    kr_write32(&c, 0x8c33619cu, 1);
                    kr_write32(&c, 0x8c3361a0u, 1);
                    wardrobe_hover(&c);
                    for (unsigned p = 0; p < 2; ++p) {
                        unsigned slot = kr_read8(&c, 0x8c32ce78u + id*4 + (p ? expected : a));
                        unsigned preview = slot ? ((p ? look2 : look1) | PROTO_SHARED) : 0;
                        assert(wardrobe_pick(p) == preview);
                    }
                    kr_write32(&c, 0x8c33619cu, 0);
                    kr_write32(&c, 0x8c3361a0u, 0);
                    assert(kr_read32(&c, RAM_P1_COSTUME) == a);
                    assert(kr_read32(&c, RAM_P1_COSTUME + 4) == b);
                    load_pair(&c, a, b, expected);
                    assert(look1 == wardrobe_find(id, kr_read8(&c, 0x8c32ce78u + id*4 + a)));
                    assert(look2 == wardrobe_find(id, kr_read8(&c, 0x8c32ce78u + id*4 + expected)));
                    assert(look1 != look2);
                }
        }
    }
    online = 0;
    assert(total == 57);
    printf("US V1.006: %u outfits across 23 fighters, both sides and all mirror pairs passed\n", total);
}
#endif

int main(void) {
    /* A first visit to select must keep earlier checkpoints and both state blocks. */
    kr_ctx c = {.resume = 1};
    assert(kr_state_ring(8 + 4));
    assert(kr_state_checkpoint(&c, 1));
    ensure_roster_init(NULL);
    uint64_t hash = kr_state_hash(&c, KR_STATE_GAME);
    robot_audio.announcer.frame = 3;
    assert(kr_state_hash(&c, KR_STATE_GAME) == hash);
    rs.zone = 2;
    assert(kr_state_hash(&c, KR_STATE_GAME) != hash);
    rs.zone = 0;
    rs.meat[1] = MEAT_LOCK | MEAT_OWNED | 23;
    assert(kr_state_hash(&c, KR_STATE_GAME) != hash);
    rs.meat[1] = 0;
    rs.pick[1].preview = TA_LEOPARD;
    rs.pick[0].locked = KI_MK4;
    rs.pick[1].partner = CY_LIME;
    assert(kr_state_hash(&c, KR_STATE_GAME) != hash);
    rs.red_blood = 1;
    assert(kr_state_hash(&c, KR_STATE_GAME) != hash);
    rs.meat[1] = MEAT_LOCK | MEAT_OWNED | 23;
    rs.zone = 2;
    rs.particle[4] = ROBOT_OIL;
    rs.particle[5] = ROBOT_SMOKE;
    rs.particle[6] = ROBOT_CLOAK;
    rs.particle[7] = ROBOT_HIDDEN_MIST;
    rs.particle[8] = ROBOT_BOMB;
    rs.hidden_slot[0] = SMOKE_SLOT;
    rs.pick[0].hidden = rs.pick[1].hidden = SMOKE_SLOT;
    rs.human[0] = rs.robot_color[1] = 1;
    assert(kr_state_checkpoint(&c, 2));
    assert(kr_state_rewind(&c, 1));
    assert(!rs.zone && !rs.hidden_slot[0] && !robot_audio.announcer.frame);
    assert(!rs.meat[1] && !rs.red_blood && !rs.particle[4] && !rs.particle[5]);
    assert(!rs.particle[6] && !rs.particle[7] && !rs.particle[8]);
    assert(!rs.pick[0].hidden && !rs.pick[1].hidden && !rs.human[0] && !rs.robot_color[1]);
    assert(!rs.pick[1].preview && !rs.pick[0].locked && !rs.pick[1].partner);
    kr_state_ring(0);
    kr_ram = calloc(1, 1u << 24);
    assert(kr_ram);
    check_zones();
    check_crossing();
    check_arcade();
    for (int network = 0; network < 2; ++network) {
        online = network;
        check_retail_pairs();
#ifndef MKG_EXTRA_FIGHTER
        check_blue_pairs();
        check_masked_pairs();
        check_smoke_pairs();
#endif
        for (int p = 0; p < 2; ++p) {
#ifdef MKG_EXTRA_FIGHTER
            check_player(p, network ? 3 : 4);
#else
            check_player(p, 5);
            for (unsigned i = 0; i < 4; ++i) check_pair(p, i);
            check_shared_turn(p);
            check_smoke_preview(p);
            check_human_smoke(p);
#endif
            check_specials(p);
        }
        check_controls(network);
        check_all_victims(network);
    }
    online = 0;
    check_effects();
#ifndef MKG_EXTRA_FIGHTER
    check_human_texture();
    check_online_meat(1);
#endif
    check_meat();
    check_meat_art();
    check_online_meat(0);
    check_ladder();
#ifndef MKG_EXTRA_FIGHTER
    check_versus_buttons();
    check_prototypes();
    check_versus_palettes();
    check_wardrobe();
    check_disc_outfits(getenv("MKG_ROSTER_TEST_BOOT"));
#endif
    free(kr_ram);
    return 0;
}
