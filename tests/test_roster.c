/* Exercise both players, the built-in robots and the optional module against blank RAM.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include <assert.h>
#include "mkg_roster.c"

static int classic, online, mixer;
static unsigned calls, extra, finished, stock;
static uint8_t block[2], run[2];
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
int kr_maple_port_read(unsigned port, uint16_t *buttons, uint8_t *x, uint8_t *y,
                       uint8_t *left, uint8_t *right) {
    assert(port < 2 && !buttons && !x && !y);
    if (left) *left = block[port];
    if (right) *right = run[port];
    return 1;
}
void kr_state_block(const char *name, void *data, size_t size, unsigned flags) {
    if (!strcmp(name, "mkg-robot-audio")) {
        assert(data == &robot_audio && size == sizeof robot_audio && flags == KR_STATE_HOST);
        return;
    }
    assert(strcmp(name, "mkg-roster") == 0 && data == &rs);
    assert(size == sizeof rs && flags == KR_STATE_GAME);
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

static void check_controls(void) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    rs.hidden_slot[0] = 5;
    kr_write32(&c, 0x8c2f307cu, ~0x44u);
    run[0] = block[0] = 128;
    classic = 1;
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood && !rs.purple[0]);
    classic = 0;
    online = 1;
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood && !rs.purple[0]);
    online = 0;
    rs.hidden_slot[0] = 0;
    block[0] = 0;
    run[1] = 255;
    mkg_roster_frame_tick(&c);
    assert(rs.red_blood); /* Simultaneous Run edges toggle just once. */
    mkg_roster_frame_tick(&c);
    assert(rs.red_blood);
    run[0] = run[1] = 0;
    kr_write32(&c, 0x8c2f307cu, ~0u);
    mkg_roster_frame_tick(&c);
    run[1] = 128;
    kr_write32(&c, 0x8c2f307cu, ~0x40u);
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood);
    run[1] = 0;
    kr_write32(&c, 0x8c2f307cu, ~0u);
    stock = 0;
    c.pr = 0x8c0e1e2au;
    mkg_roster_p1_tick(&c);
    c.pr = 0x8c0e298au;
    mkg_roster_p2_tick(&c);
    assert(stock == 0);
    c.pr = 0;
    mkg_roster_p1_tick(&c);
    mkg_roster_p2_tick(&c);
    assert(stock == 2);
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
    /* Run alone still toggles on release. Run first, then Block, must not. */
    block[p] = block[other] = 0;
    kr_write32(&c, 0x8c2f3078u, ~0u);
    kr_write32(&c, 0x8c2f307cu, ~run_bit);
    mkg_roster_frame_tick(&c);
    assert(!rs.red_blood);
    kr_write32(&c, 0x8c2f307cu, ~0u);
    mkg_roster_frame_tick(&c);
    assert(rs.red_blood);
    rs.red_blood = 0;
    kr_write32(&c, 0x8c2f307cu, ~run_bit);
    mkg_roster_frame_tick(&c);
    block[p] = 255;
    kr_write32(&c, 0x8c2f3078u, ~block_bit);
    mkg_roster_frame_tick(&c);
    confirm(&c);
    assert(human_smoke(&c, p) && !rs.purple[p] && !rs.human[other]);
    assert(kr_read32(&c, hid) == 1 && mkg_robot_id(p) == 0 && robot_key(p) == HUMAN_KEY);
    kr_write32(&c, 0x8c2f307cu, ~0u);
    kr_write32(&c, 0x8c2f3078u, ~0u);
    block[p] = 0;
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
    /* All three pieces of the secret are required, on the same side. */
    for (unsigned missing = 0; missing < 3; ++missing) {
        kr_write32(&c, hid, missing != 0);
        kr_write32(&c, 0x8c2f3078u, missing == 1 ? block_bit : ~block_bit);
        kr_write32(&c, 0x8c2f307cu, missing == 2 ? run_bit : ~run_bit);
        block[p] = missing == 1 ? 0 : 255;
        confirm(&c);
        assert(!rs.human[p] && rs.purple[p] == (missing != 1));
    }
    kr_write32(&c, hid, 0);
    kr_write32(&c, 0x8c2f3078u, ~0u);
    kr_write32(&c, 0x8c2f307cu, ~0u);
    block[p] = 0;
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

static void check_pair(unsigned smoke, uint8_t pressure) {
    kr_ctx c = {0};
    memset(&rs, 0, sizeof rs);
    kr_write32(&c, RAM_P1_SLOT, smoke ? 20 : 16);
    kr_write32(&c, RAM_P2_SLOT, smoke ? 16 : 20);
    move(&c, 0, 1, smoke ? 4 : 5);
    move(&c, 1, 1, smoke ? 5 : 4);
    block[smoke] = pressure;
    block[1-smoke] = 255;
    mkg_roster_frame_tick(&c);
    assert(rs.purple[smoke] == (pressure >= 128) && !rs.purple[1-smoke]);
    mkg_roster_p1_confirm(&c);
    mkg_roster_p2_confirm(&c);
    assert(mkg_robot_id(smoke) == 0 && mkg_robot_id(1-smoke) == 4);
    assert(cyber_player(&c, 0) && cyber_player(&c, 1));
    char json[512];
    mkg_roster_agent_state(&c, json, sizeof json);
    assert(strstr(json, "\"cyber_sub_zero\"") &&
           strstr(json, pressure >= 128 ? "\"smoke_purple\"" : "\"smoke\""));
    kr_write32(&c, RAM_P1_STATE, 1);
    kr_write32(&c, RAM_P2_STATE, 1);
    block[0] = block[1] = 0;
    mkg_roster_frame_tick(&c);
    assert(rs.purple[smoke] == (pressure >= 128) && !rs.purple[1-smoke]);
    assert(!handle_dir(&c, smoke, 3));
    kr_write32(&c, RAM_P1_STATE, 0);
    kr_write32(&c, RAM_P2_STATE, 0);
}
#endif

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
    assert(kr_read16(&c, tile + 720) == smoke_palette(0xffe0, 0, 1));
    assert(kr_read16(&c, tile + 848) == smoke_palette(0xffe0, 1, 1));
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
    check_controls();
    check_effects();
#ifndef MKG_EXTRA_FIGHTER
    for (unsigned p = 0; p < 2; ++p) {
        check_pair(p, 127);
        check_pair(p, 128);
        check_human_smoke(p);
    }
    check_human_texture();
#endif
    check_ladder();
    free(kr_ram);
    return 0;
}
