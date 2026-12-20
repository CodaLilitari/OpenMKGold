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
void kr_write32_slow(kr_ctx *c, uint32_t a, uint32_t v) {
    (void)c; (void)a; (void)v; abort();
}
uint32_t kr_read32_slow(kr_ctx *c, uint32_t a) {
    (void)c; (void)a; abort();
}
int kr_overlay_is_player(void) { return 1; }
int kr_overlay_classic_mode(void) { return classic; }
int kr_overlay_is_online(void) { return online; }
int kr_mixer_active(void) { return mixer; }
void kr_mixer_set_preclip(kr_mixer_preclip cb, void *user) { assert(cb && !user); }
int kr_disc_find(const char *name, uint32_t *lba, uint32_t *size) {
    (void)lba; (void)size;
    assert(!strcmp(name, "VS_SE_GE.IMG"));
    return 0; /* Exercise the ladder-only fallback crop. */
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
void f_8c060a60(kr_ctx *c) { (void)c; ++stock; }
void f_8c0689e0(kr_ctx *c) { (void)c; }
void f_8c0686e0(kr_ctx *c) { kr_write32(c, 0x8c2f311cu, 0x2f7208u / 4u); }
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
    rs.locked_hidden[p] = rs.hidden_slot[p] = 4;
    assert(!mkg_cyber_selected(p) && row5_count() == 3);
    assert(!handle_dir(&ctx, p, 1));
    stock = 0;
    confirm(&ctx);
    assert(stock == (unsigned)p + 1 && !rs.locked_hidden[p]);
    classic = 0;
    assert(row5_count() == count);
    /* A saved offline lock must not enable a robot online or in a module build. */
    if (count < 5) {
        for (unsigned i = 4; i <= 5; ++i) {
            rs.locked_hidden[p] = rs.hidden_slot[p] = i;
            assert(mkg_robot_id(p) == UINT32_MAX && !mkg_cyber_selected(p));
            if (i > count) {
                stock = 0;
                confirm(&ctx);
                assert(stock == (unsigned)p + 1 && !rs.locked_hidden[p]);
            }
        }
    }
    rs.hidden_slot[p] = rs.locked_hidden[p] = 0;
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
            assert(rs.locked_hidden[p] == i);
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
    assert(!rs.hidden_slot[1 - p] && !rs.locked_hidden[1 - p]);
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
            rs.locked_hidden[p] = rs.human[p] = 0;
            for (unsigned id = 0; id < 26; ++id) {
                kr_write32(&c, RAM_P1_FIGHTER + 8 * p, id);
                mkg_cyber_particle_spawn(&c);
                assert(rs.particle[0] == (!red && (id == 20 || id == 22) ? ROBOT_OIL : 0));
            }
#ifndef MKG_EXTRA_FIGHTER
            for (unsigned variant = 0; variant < 4; ++variant) {
                rs.locked_hidden[p] = variant == 0 ? EXTRA_SLOT : SMOKE_SLOT;
                rs.purple[p] = variant == 2;
                rs.human[p] = variant == 3;
                kr_write32(&c, RAM_P1_FIGHTER + 8 * p, variant == 0 ? 4 : 0);
                mkg_cyber_particle_spawn(&c);
                assert(rs.particle[0] == (!network && !red && variant != 3 ? ROBOT_OIL : 0));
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
    rs.locked_hidden[1] = SMOKE_SLOT;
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

static void check_smoke_preview(unsigned p) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    human_tex = 3;
    purple_tex = 2;
    rs.hidden_slot[p] = rs.locked_hidden[p] = SMOKE_SLOT;
    rs.human[p] = 1;
    assert(smoke_preview(1) == 3);
    rs.hidden_slot[1 - p] = SMOKE_SLOT;
    assert(smoke_preview(1) == 1);
    kr_write32(&c, 0x8c2f3120, 0x1000);
    kr_write32(&c, 0x8c00400c, 0x238u + 1 - p);
    kr_write32(&c, 0x8c004084, 3);
    rs.cursor[1 - p].flip_slot = SMOKE_SLOT;
    mkg_roster_flip(&c);
    assert(!rs.cursor[1 - p].flip_slot && smoke_preview(1) == 2);
    rs.human[p] = 0;
    rs.purple[p] = 1;
    rs.purple[1 - p] = 0;
    assert(smoke_preview(1) == 1);
    rs.hidden_slot[1 - p] = 0;
    assert(smoke_preview(1) == 2);
    human_tex = purple_tex = 0;
}

static void check_human_smoke(unsigned p) {
    kr_ctx c = {0};
    unsigned other = 1 - p, hid = RAM_P1_HIDMODE + 4 * p;
    uint32_t run_bit = p ? 0x40u : 4u, block_bit = p ? 0x2000u : 0x20u;
    void (*confirm)(kr_ctx *) = p ? mkg_roster_p2_confirm : mkg_roster_p1_confirm;
    memset(&rs, 0, sizeof rs);
    online = classic = 0;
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
    kr_write32(&c, RAM_P1_COSTUME + 4 * p, 1); /* Human overrides the alternate. */
    kr_write32(&c, 0x8c2f3078u, ~block_bit);
    mkg_roster_frame_tick(&c);
    confirm(&c);
    assert(human_smoke(&c, p) && !rs.purple[p] && !rs.human[other]);
    assert(kr_read32(&c, hid) == 1 && mkg_robot_id(p) == 0 && robot_key(p) == HUMAN_KEY);
    kr_write32(&c, 0x8c2f307cu, ~0u);
    kr_write32(&c, 0x8c2f3078u, ~0u);
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood && human_smoke(&c, p));
    char json[512];
    mkg_roster_agent_state(&c, json, sizeof json);
    assert(strstr(json, "\"smoke_human\""));

    /* Same underlying fighter on both sides. Blood and voice must follow
     * the victim or speaker, even with the opposite actor in the register. */
    rs.locked_hidden[other] = SMOKE_SLOT;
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
        }
    }
    mixer = 0;
    kr_write32(&c, RAM_P1_COSTUME + 4 * p, 0);
    /* All three pieces of the secret are required, on the same side. */
    for (unsigned missing = 0; missing < 3; ++missing) {
        kr_write32(&c, hid, missing != 0);
        kr_write32(&c, 0x8c2f3078u, missing == 1 ? block_bit : ~block_bit);
        kr_write32(&c, 0x8c2f307cu, missing == 2 ? run_bit : ~run_bit);
        confirm(&c);
        assert(!rs.human[p] && !rs.purple[p]);
    }
    kr_write32(&c, hid, 0);
    kr_write32(&c, 0x8c2f3078u, ~0u);
    kr_write32(&c, 0x8c2f307cu, ~0u);
}

static void check_human_texture(void) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    rs.locked_hidden[0] = SMOKE_SLOT;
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
    assert(rs.purple[smoke] == (costume & 1u) && !rs.purple[1-smoke]);
    mkg_roster_p1_confirm(&c);
    mkg_roster_p2_confirm(&c);
    assert(mkg_robot_id(smoke) == 0 && mkg_robot_id(1-smoke) == 4);
    assert(cyber_player(&c, 0) && cyber_player(&c, 1));
    char json[512];
    mkg_roster_agent_state(&c, json, sizeof json);
    assert(strstr(json, "\"cyber_sub_zero\"") &&
           strstr(json, costume & 1u ? "\"smoke_purple\"" : "\"smoke\""));
    kr_write32(&c, RAM_P1_STATE, 1);
    kr_write32(&c, RAM_P2_STATE, 1);
    kr_write32(&c, RAM_P1_COSTUME + 4 * smoke, costume ^ 1u);
    mkg_roster_frame_tick(&c);
    assert(rs.purple[smoke] == (costume & 1u) && !rs.purple[1-smoke]);
    assert(!handle_dir(&c, smoke, 3));
    kr_write32(&c, RAM_P1_STATE, 0);
    kr_write32(&c, RAM_P2_STATE, 0);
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
            kr_write32(&c, counter, (last + 1) & 3);
            meat_flip_done(&c, p, last);
#ifdef MKG_EXTRA_FIGHTER
            assert(!rs.meat[p]);
#else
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
        assert(meat_cell(&c, p) == 25 && !meat_next_outfit(&c, 25, 1));
#endif
        for (unsigned mode = 0; mode < 3; ++mode) {
            online = mode == 0;
            classic = mode == 1;
            kr_write32(&c, hidden, mode == 2);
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
            kr_write32(&c, counter, 2);
            meat_flip_done(&c, p, 1);
            assert(rs.meat[p] == 25);
            meat_confirm(&c, p);
            assert(meat_locked(p) && !meat_locked(1 - p));
            assert(kr_read32(&c, flag) == 1 && !oil_victim(&c, p, 20));
            assert(!oil_victim(&c, p, 22) && oil_victim(&c, 1 - p, 22));
            meat_release(&c, p);
            assert(kr_read32(&c, flag) == earned && !rs.meat[p]);
        }
        kr_write32(&c, flag, 0);
        kr_write32(&c, counter, 2);
        meat_flip_done(&c, p, 1);
        assert(handle_dir(&c, p, 3) && !rs.meat[p]);
        meat_confirm(&c, p);
        assert(!kr_read32(&c, flag));
#endif
        kr_write32(&c, counter, 0);
    }
    memset(&rs, 0, sizeof rs);
}

/* Mirror the shared input path on both ports, including a fifth-row
 * fighter and a regular portrait. Only the stock grid is available online. */
static void check_online_meat(void) {
    kr_ctx c = {0};
    online = 1;
    classic = 0;
    memset(&rs, 0, sizeof rs);
    assert(row5_count() == HIDDEN_COUNT);
    for (unsigned p = 0; p < 2; ++p) {
        kr_write32(&c, RAM_P1_SLOT + p * 4, 1);
        kr_write32(&c, RAM_P1_HIDMODE + p * 4, 0);
        kr_write32(&c, RAM_P1_MEAT + p * 4, 0);
        kr_write32(&c, RAM_P1_COSTUME + p * 4, 2);
        kr_write8(&c, 0x8c3371f8u, 20);
        unsigned id = p ? 22 : 20;
        for (unsigned i = 0; i < 4; ++i)
            kr_write8(&c, 0x8c32ce78u + 4 * id + i, i & 1);
        rs.hidden_slot[p] = p ? 3 : 0;
        meat_flip_done(&c, p, 1);
        meat_confirm(&c, p);
#ifdef MKG_EXTRA_FIGHTER
        assert(!rs.meat[p] && !kr_read32(&c, RAM_P1_MEAT + 4 * p));
#else
        assert(meat_locked(p) && (rs.meat[p] & MEAT_SLOT) == (p ? 23 : 1));
        assert(kr_read32(&c, RAM_P1_MEAT + 4 * p) && !oil_victim(&c, p, id));
#endif
    }
    meat_release(&c, 0);
    assert(oil_victim(&c, 0, 20));
#ifndef MKG_EXTRA_FIGHTER
    assert(meat_locked(1) && !oil_victim(&c, 1, 22));
#endif
    meat_release(&c, 1);
    assert(oil_victim(&c, 1, 22));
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
    rs.locked_hidden[0] = EXTRA_SLOT;
    rs.locked_hidden[1] = SMOKE_SLOT;
    online = 1;
    mkg_cyber_upload(&c);
    online = 0;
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
        rs.purple[1] = i == 2;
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
    rs.human[1] = 1;
    rs.purple[1] = 0;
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
}

int main(void) {
    /* A first visit to select must keep earlier checkpoints and both state blocks. */
    kr_ctx c = {.resume = 1};
    assert(kr_state_ring(8 + 4));
    assert(kr_state_checkpoint(&c, 1));
    ensure_roster_init(NULL);
    uint64_t hash = kr_state_hash(&c, KR_STATE_GAME);
    robot_audio.announcer.frame = 3;
    assert(kr_state_hash(&c, KR_STATE_GAME) == hash);
    rs.meat[1] = MEAT_LOCK | MEAT_OWNED | 23;
    assert(kr_state_hash(&c, KR_STATE_GAME) != hash);
    rs.meat[1] = 0;
    rs.red_blood = 1;
    assert(kr_state_hash(&c, KR_STATE_GAME) != hash);
    rs.meat[1] = MEAT_LOCK | MEAT_OWNED | 23;
    rs.particle[4] = ROBOT_OIL;
    rs.hidden_slot[0] = 2;
    assert(kr_state_checkpoint(&c, 2));
    assert(kr_state_rewind(&c, 1));
    assert(!rs.hidden_slot[0] && !robot_audio.announcer.frame);
    assert(!rs.meat[1] && !rs.red_blood && !rs.particle[4]);
    kr_state_ring(0);
    kr_ram = calloc(1, 1u << 24);
    assert(kr_ram);
    for (int p = 0; p < 2; ++p) {
        online = 0;
#ifdef MKG_EXTRA_FIGHTER
        check_player(p, 4);
#else
        check_player(p, 5);
#endif
        online = 1;
        check_player(p, 3);
    }
    for (int network = 0; network < 2; ++network) {
        check_controls(network);
        check_all_victims(network);
    }
    online = 0;
    check_effects();
#ifndef MKG_EXTRA_FIGHTER
    for (unsigned p = 0; p < 2; ++p) {
        for (unsigned i = 0; i < 4; ++i) check_pair(p, i);
        check_smoke_preview(p);
        check_human_smoke(p);
    }
    check_human_texture();
#endif
    check_meat();
    check_meat_art();
    check_online_meat();
    check_ladder();
    free(kr_ram);
    return 0;
}
