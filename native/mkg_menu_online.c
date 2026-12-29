/* OpenMKGold: In-Game Main Menu "ONLINE" option (underneath "TOURNAMENT") and
 * full-screen Mortal Kombat Gold Online Kombat Lobbies UI (LAN auto-discovery +
 * Lobby/Relay server + Direct P2P), rendered with runtime-decoded /OPT_GEO.IMG
 * dark dragon-medallion marble, smoked-stone bevel bars, crimson selection frames,
 * and proportional /MK4FONT2.IMG + /MK4FONT2.GEO typography from the player's disc.
 *
 * Main Menu addresses verified against Mortal Kombat Gold US V1.006 (T-9701N,
 * 1ST_READ.BIN SHA-256 0518524820d8a24d...):
 *   0x8C336368 : original 10-entry main menu table (6 selectable at 22.0f pitch + 4 footers)
 *   0x8C158EE0 : MainMenu_Init (creates bar & text objects; uses slot IDs 14,15,16,18,19,20; ID 17 unused!)
 *   0x8C159040 : MainMenu_UpdateLayout (updates X/Y/scale of menu text objects)
 *   0x8C1590E0 : MainMenu_UpdateHighlight (moves crimson selection frame to active item)
 *   0x8C159160 : MainMenu_HandleNav (Up/Down navigation, cursor SFX 0x0320, idle timer 0x0708)
 *   0x8C159480 : MainMenu_Loop (reads *(obj+48) -> table[idx].fn; NULL fn safely stays on menu)
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifdef _WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0600
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
typedef SOCKET mkg_sock_t;
#define MKG_NO_SOCK INVALID_SOCKET
#define mkg_close_sock closesocket
#else
#if !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
typedef int mkg_sock_t;
#define MKG_NO_SOCK (-1)
#define mkg_close_sock close
#endif

#include "mkg_enhancements.h"
#ifdef MKG_RECOMP_CINEMA
#include "mkg_cinema.h"
#endif
#include "kr/kr_disc.h"
#include "kr/kr_lib.h"
#include "kr/kr_state.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Original recompiled Main Menu functions (kept by recompile.py even when overridden). */
extern void f_8c158ee0(kr_ctx *c);
extern void f_8c159040(kr_ctx *c);
extern void f_8c1590e0(kr_ctx *c);
extern void f_8c159160(kr_ctx *c);

/* Game helper functions & RAM addresses (US V1.006). */
#define FN_MENU_ADD_BAR   0x8C1583A0u
#define FN_MENU_SET_FONT  0x8C158280u
#define FN_MENU_ADD_TEXT  0x8C158440u
#define FN_MENU_CONFIRM   0x8C1580E0u
#define FN_PLAY_SFX       0x8C12FD80u

#define RAM_MENU_OBJ_H    0x8C2F3120u
#define RAM_MENU_TEXT_H   0x8C2F3104u
#define RAM_MENU_Y_TMP    0x8C2F3130u
#define RAM_MENU_ID_TMP   0x8C2F3134u
#define RAM_MENU_SFX_ID   0x8C2F3138u
#define RAM_MENU_IDLE     0x8C2F3144u
#define RAM_MENU_EDGE     0x8C2F3088u
#define RAM_MENU_HL_H     0x8C33633Cu
#define RAM_MENU_BAR_TEX  0x8C57186Cu
#define RAM_MENU_FONT_DSC 0x8C337D98u
#define RAM_ONLINE_STR    0x8C00EE00u /* unused Dreamcast low-RAM scratch (4-byte aligned, untouched by game) */

/* Original string addresses in 1ST_READ.BIN. */
#define STR_ARCADE        0x8C17BD08u
#define STR_TEAM          0x8C17BD10u
#define STR_ENDURANCE     0x8C17BD18u
#define STR_TOURNAMENT    0x8C17BD24u
#define STR_PRACTICE      0x8C17BD30u
#define STR_OPTIONS       0x8C17BD3Cu
#define STR_UPDOWN        0x8C17BD44u
#define STR_TOCHOOSE      0x8C17BD4Cu
#define STR_ABUTTON       0x8C17BD58u
#define STR_SELECT        0x8C17BD64u

/* Disc LBAs for US V1.006 (T-9701N) Options marble backdrop & menu font atlas. */
#define LBA_OPT_GEO_IMG   524917u
#define OPT_IMG_SECTORS   257u     /* 524,352 bytes = 64B header + 512x512x2 */
#define LBA_MK4FONT2_IMG  239195u
#define FONT2_IMG_SECTORS 17u      /* 32,832 bytes  = 64B header + 128x128x2 */
#define LBA_MK4FONT2_GEO  239187u
#define FONT2_GEO_SECTORS 8u       /* 16,160 bytes  = 32B header + 84 glyph metrics & UV quads */

/* 7 selectable items at Eurocom's native 22.0f row pitch (so smoked translucent bars meet
 * cleanly edge-to-edge without overlap stripes) + 4 footer labels = 11 entries.
 * Index 4 ("ONLINE") sits directly underneath index 3 ("TOURNAMENT") and uses Eurocom's
 * unused slot ID 17 (original items used IDs 14, 15, 16, 18, 19, 20). */
typedef struct {
    uint8_t  slot_id;
    uint8_t  orig_idx; /* maps to original 0x8C336368 entry (6 = NULL fn -> stay on menu) */
    uint32_t str_addr;
    float    x;
    float    y;
    float    scale;
    int      footer_side; /* 0=center, -1=left(-240), +1=right(+240) */
} mkg_menu_item;

static const mkg_menu_item menu_items[11] = {
    { 14, 0, STR_ARCADE,     0.0f,   -9.0f, 1.00f,  0 },
    { 15, 1, STR_TEAM,       0.0f,   12.0f, 1.00f,  0 },
    { 16, 2, STR_ENDURANCE,  0.0f,   33.0f, 1.00f,  0 },
    { 18, 3, STR_TOURNAMENT, 0.0f,   54.0f, 1.00f,  0 },
    { 17, 6, RAM_ONLINE_STR, 0.0f,   75.0f, 1.00f,  0 }, /* ONLINE right underneath TOURNAMENT */
    { 19, 4, STR_PRACTICE,   0.0f,   96.0f, 1.00f,  0 },
    { 20, 5, STR_OPTIONS,    0.0f,  117.0f, 1.00f,  0 },
    { 22, 6, STR_UPDOWN,     0.0f,  171.0f, 1.75f, -1 },
    { 23, 6, STR_TOCHOOSE,   0.0f,  193.0f, 1.75f, -1 },
    { 24, 6, STR_ABUTTON,    0.0f,  171.0f, 1.75f,  1 },
    { 24, 6, STR_SELECT,     0.0f,  193.0f, 1.75f,  1 },
};

static uint32_t menu_item_x[11];       /* cached X written by layout builder */
static uint32_t menu_item_handles[11]; /* exact text object handles for all 11 entries */
static uint32_t menu_sel;              /* 0..6 (state-tracked for determinism) */
static int state_registered;

static uint32_t decode_handle(uint32_t h) {
    return 0x8C000000u | ((h & 0x00FFFFFFu) << 2);
}

static uint32_t f2u(float f) {
    uint32_t u = 0;
    memcpy(&u, &f, 4);
    return u;
}

static float u2f(uint32_t u) {
    float f = 0.0f;
    memcpy(&f, &u, 4);
    return f;
}

static void sync_game_menu_index(kr_ctx *c) {
    uint32_t obj = decode_handle(kr_read32(c, RAM_MENU_OBJ_H));
    uint32_t mapped = (menu_sel < 7u) ? (uint32_t)menu_items[menu_sel].orig_idx : 0u;
    kr_write32(c, obj + 48u, mapped);
}

/* ---- Unified overlay dispatch --------------------------------------------------------------------- */

static int overlay_registered;
static int agent_driver;

static void on_all_draw(void) {
#ifdef MKG_RECOMP_CINEMA
    if (mkg_cinema_draw()) return;
#endif
    mkg_roster_draw();
    mkg_online_draw();
}

static int on_all_event(const kr_overlay_event *ev) {
    if (mkg_online_is_modal()) return mkg_online_event(ev);
    return mkg_roster_event(ev);
}

static int on_all_modal(void) {
    return mkg_online_is_modal();
}

static void register_menu_state(void) {
    kr_state_block("mkg-menu", &menu_sel, sizeof menu_sel, KR_STATE_GAME);
    state_registered = 1;
}

/* kr_play opens its rollback ring before entering guest code. Registering
 * any block later frees that ring. Keep headless reference timing unchanged. */
__attribute__((constructor)) static void register_player_menu(void) {
    if (kr_overlay_is_player()) register_menu_state();
}

void mkg_enhancements_ensure_registered(void) {
    if (!state_registered) register_menu_state();
    if (!overlay_registered && kr_overlay_is_player()) {
        kr_overlay_register(on_all_draw, on_all_event, on_all_modal);
        agent_driver = kr_overlay_agent_observer(mkg_roster_agent_state);
        overlay_registered = 1;
    }
}

/* ---- Runtime-decoded MK Gold Menu Font (/MK4FONT2.IMG + /MK4FONT2.GEO) & Backdrop (/OPT_GEO.IMG) -- */

#define MKG_FONT_GLYPHS 65u
#define MKG_ATLAS_W     512u
#define MKG_ATLAS_H     160u
#define MKG_CELL_SZ     32u

typedef struct {
    uint8_t valid;
    float   w, h;
    float   xo, yo;
    float   adv;
    float   u0, v0, u1, v1;
} mkg_glyph;

static unsigned opt_backdrop_tex;
static unsigned mk4_font_tex;
static mkg_glyph mk4_glyphs[MKG_FONT_GLYPHS];
static int online_art_loaded;

static uint16_t get16le(const uint8_t *p) { return (uint16_t)((unsigned)p[0] | ((unsigned)p[1] << 8)); }
static uint32_t get32le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t get64le(const uint8_t *p) { return (uint64_t)get32le(p) | ((uint64_t)get32le(p + 4) << 32); }
static float getf32le(const uint8_t *p) { return u2f(get32le(p)); }

static uint32_t argb1555_rgba(uint16_t v, int alpha_bit) {
    uint32_t a = (!alpha_bit || (v & 0x8000u)) ? 0xFF000000u : 0u;
    uint32_t r = ((uint32_t)(v >> 10) & 31u) * 255u / 31u;
    uint32_t g = ((uint32_t)(v >> 5) & 31u) * 255u / 31u;
    uint32_t b = ((uint32_t)v & 31u) * 255u / 31u;
    return a | (b << 16) | (g << 8) | r;
}

static void load_online_art_once(void) {
    if (online_art_loaded || !kr_overlay_is_player()) return;
    online_art_loaded = 1;

    /* 1. Decode /OPT_GEO.IMG top half (400x256 dark obsidian & gold-dragon medallion marble). */
    uint8_t *opt_buf = malloc((size_t)OPT_IMG_SECTORS * 2048u);
    if (opt_buf) {
        if (kr_disc_read(LBA_OPT_GEO_IMG, OPT_IMG_SECTORS, opt_buf) == OPT_IMG_SECTORS &&
            memcmp(opt_buf, "0.1v", 4) == 0) {
            const uint8_t *pix = opt_buf + 64u;
            uint32_t *bg = malloc(400u * 256u * sizeof(uint32_t));
            if (bg) {
                for (unsigned y = 0; y < 256u; y++) {
                    for (unsigned x = 0; x < 400u; x++) {
                        size_t off = ((size_t)y * 512u + (size_t)x) * 2u;
                        bg[y * 400u + x] = argb1555_rgba(get16le(pix + off), 0);
                    }
                }
                opt_backdrop_tex = kr_overlay_create_texture(400u, 256u, bg);
                free(bg);
            }
        }
        free(opt_buf);
    }

    /* 2. Decode /MK4FONT2.IMG (128x128 ARGB1555) + /MK4FONT2.GEO into a padded 512x160 RGBA atlas
     *    (16x5 cells of 32x32 each, 2px transparent moat around every glyph for clean bilinear magnification). */
    uint8_t *fimg = malloc((size_t)FONT2_IMG_SECTORS * 2048u);
    uint8_t *fgeo = malloc((size_t)FONT2_GEO_SECTORS * 2048u);
    uint32_t *atlas = calloc((size_t)MKG_ATLAS_W * MKG_ATLAS_H, sizeof(uint32_t));
    if (fimg && fgeo && atlas &&
        kr_disc_read(LBA_MK4FONT2_IMG, FONT2_IMG_SECTORS, fimg) == FONT2_IMG_SECTORS &&
        kr_disc_read(LBA_MK4FONT2_GEO, FONT2_GEO_SECTORS, fgeo) == FONT2_GEO_SECTORS &&
        memcmp(fimg, "0.1v", 4) == 0 && memcmp(fgeo, "0.1v", 4) == 0) {
        uint32_t count = get32le(fgeo + 8u);
        if (count > MKG_FONT_GLYPHS) count = MKG_FONT_GLYPHS;
        const uint8_t *pix = fimg + 64u;

        for (uint32_t i = 0; i < count; i++) {
            const uint8_t *rec = fgeo + 32u + (size_t)i * 32u;
            uint32_t wh = get32le(rec + 4u);
            uint32_t xy = get32le(rec + 8u);
            unsigned gw = wh & 0xFFFFu;
            unsigned gh = (wh >> 16) & 0xFFFFu;
            int16_t xo = (int16_t)(uint16_t)(xy & 0xFFFFu);
            int16_t yo = (int16_t)(uint16_t)((xy >> 16) & 0xFFFFu);
            float adv = getf32le(rec + 24u);

            size_t vbase = 0x0AD4u + (size_t)i * 0xA0u;
            if (vbase + 0x80u > (size_t)FONT2_GEO_SECTORS * 2048u) break;
            float u_min = 128.0f, v_min = 128.0f, u_max = 0.0f, v_max = 0.0f;
            for (unsigned v = 0; v < 4u; v++) {
                float u = getf32le(fgeo + vbase + (size_t)v * 32u + 4u) * 128.0f;
                float t = getf32le(fgeo + vbase + (size_t)v * 32u + 8u) * 128.0f;
                if (u < u_min) u_min = u;
                if (u > u_max) u_max = u;
                if (t < v_min) v_min = t;
                if (t > v_max) v_max = t;
            }
            unsigned sx0 = (unsigned)(u_min + 0.5f);
            unsigned sy0 = (unsigned)(v_min + 0.5f);
            unsigned sx1 = (unsigned)(u_max + 0.5f) + 1u;
            unsigned sy1 = (unsigned)(v_max + 0.5f) + 1u;
            if (sx1 > 128u) sx1 = 128u;
            if (sy1 > 128u) sy1 = 128u;
            if (sx0 >= sx1 || sy0 >= sy1) continue;

            unsigned cw = sx1 - sx0, ch = sy1 - sy0;
            if (cw > MKG_CELL_SZ - 4u) cw = MKG_CELL_SZ - 4u;
            if (ch > MKG_CELL_SZ - 4u) ch = MKG_CELL_SZ - 4u;
            unsigned ax0 = (i % 16u) * MKG_CELL_SZ + 2u;
            unsigned ay0 = (i / 16u) * MKG_CELL_SZ + 2u;

            for (unsigned py = 0; py < ch; py++) {
                for (unsigned px = 0; px < cw; px++) {
                    size_t off = ((size_t)(sy0 + py) * 128u + (size_t)(sx0 + px)) * 2u;
                    atlas[(ay0 + py) * MKG_ATLAS_W + (ax0 + px)] = argb1555_rgba(get16le(pix + off), 1);
                }
            }

            mkg_glyph *g = &mk4_glyphs[i];
            g->valid = 1u;
            g->w = (float)(gw ? gw : cw);
            g->h = (float)(gh ? gh : ch);
            g->xo = (float)xo;
            g->yo = (float)yo;
            g->adv = (i == 64u) ? 7.0f : (adv > 1.0f ? adv : (float)cw);
            g->u0 = (float)ax0 / (float)MKG_ATLAS_W;
            g->v0 = (float)ay0 / (float)MKG_ATLAS_H;
            g->u1 = (float)(ax0 + cw) / (float)MKG_ATLAS_W;
            g->v1 = (float)(ay0 + ch) / (float)MKG_ATLAS_H;
        }
        mk4_font_tex = kr_overlay_create_texture(MKG_ATLAS_W, MKG_ATLAS_H, atlas);
    }
    free(atlas);
    free(fgeo);
    free(fimg);
}

static int mk4_char_index(unsigned char ch, float *extra_yo) {
    *extra_yo = 0.0f;
    unsigned char u = (unsigned char)toupper(ch);
    if (u >= '0' && u <= '9') return (int)(u - '0');
    if (u >= 'A' && u <= 'Z') return 10 + (int)(u - 'A');
    if (u >= 33u && u <= 47u) return 36 + (int)(u - 33u);
    if (u >= 58u && u <= 64u) return 51 + (int)(u - 58u);
    if (u >= 91u && u <= 93u) return 58 + (int)(u - 91u);
    if (u == '_') { *extra_yo = 6.0f; return 48; } /* '-' shifted down to baseline underscore */
    if (u == '{') return 61;
    if (u == '|') return 59;
    if (u == '}') return 62;
    if (u == '~') return 63;
    if (u == ' ') return 64;
    return -1;
}

static float mkg_font_measure(float scale, const char *text) {
    if (!text || !*text) return 0.0f;
    if (!mk4_font_tex) return (float)strlen(text) * 6.0f * scale * 1.45f;
    float w = 0.0f;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        float eyo = 0.0f;
        int gi = mk4_char_index(*p, &eyo);
        if (gi < 0 || !mk4_glyphs[gi].valid) w += 7.0f * scale;
        else w += (mk4_glyphs[gi].adv + 0.5f) * scale;
    }
    return w;
}

/* Draw proportional native MK Gold menu text (cap-top at y, cap height = 12 * scale).
 * Falls back gracefully to kr_overlay_text when running without disc font data. */
static void mkg_font_draw(float x, float y, float scale, uint32_t rgba, const char *text) {
    if (!text || !*text || scale <= 0.0f) return;
    if (!mk4_font_tex) {
        kr_overlay_text(x, y, scale * 1.45f, rgba, text);
        return;
    }
    float baseline = y + 12.0f * scale;
    float cx = x;
    for (const unsigned char *p = (const unsigned char *)text; *p; p++) {
        float eyo = 0.0f;
        int gi = mk4_char_index(*p, &eyo);
        if (gi < 0 || !mk4_glyphs[gi].valid) {
            cx += 7.0f * scale;
            continue;
        }
        const mkg_glyph *g = &mk4_glyphs[gi];
        if (gi != 64) {
            kr_overlay_blit_uv(mk4_font_tex,
                               cx + g->xo * scale,
                               baseline + (g->yo + eyo) * scale,
                               g->w * scale,
                               g->h * scale,
                               g->u0, g->v0, g->u1, g->v1, rgba);
        }
        cx += (g->adv + 0.5f) * scale;
    }
}

static void mkg_font_draw_centered(float cx, float y, float scale, uint32_t rgba, const char *text) {
    if (!text || !*text) return;
    float w = mkg_font_measure(scale, text);
    mkg_font_draw(cx - w * 0.5f, y, scale, rgba, text);
}

static void mkg_font_draw_right(float rx, float y, float scale, uint32_t rgba, const char *text) {
    if (!text || !*text) return;
    float w = mkg_font_measure(scale, text);
    mkg_font_draw(rx - w, y, scale, rgba, text);
}

/* ---- Online Lobby Discovery & Netplay Screen Logic ------------------------------------------------ */

#define MKLB_PORT_LAN    7846u
#define MKLB_PORT_SERVER 7847u
#define MKLB_ANNOUNCE    1u
#define MKLB_LIST        2u
#define MKLB_ROOM_LIST   3u
#define MKLB_REMOVE      4u
#define MAX_LOBBIES      12u
#define VISIBLE_ROOMS    6

typedef struct {
    uint32_t room_code;
    uint16_t direct_port;
    uint8_t  relay_mode;
    uint8_t  delay;
    uint8_t  rollback;
    uint8_t  players;
    uint8_t  is_lan;
    uint64_t identity;
    char     host_ip[20];
    char     room_name[32];
    uint64_t seen_ms;
} lobby_entry;

enum {
    TAB_LOBBIES = 0,
    TAB_CREATE  = 1,
    TAB_DIRECT  = 2,
    TAB_CHAT    = 3,
    TAB_HOME    = 4
};

static struct {
    int open;
    int tab;            /* current menu page */
    int focus;          /* focused row within active tab */
    int lobby_sel;      /* highlighted room index in TAB_LOBBIES */
    int shortcut;       /* destination when the browser's tab strip has focus */
    int pad_hints;      /* show prompts for the last navigation device */
    unsigned refreshed; /* time of an explicit refresh, in menu ticks */
    int editing_text;   /* 1 while typing into a text input field */
    unsigned tick;

    /* Create Lobby fields */
    char room_name[28];
    int  create_relay;  /* 0 = Direct/LAN UDP, 1 = Lobby Relay Server (NAT) */
    char host_port_str[8];
    char room_code_str[8];
    int  delay;
    int  rollback;

    /* Direct Join & Server fields */
    char server_addr[64]; /* Lobby / Relay server host:port */
    char join_addr[64];   /* Direct host:port */
    char join_code[8];    /* Relay room code */
    int  join_via_relay;  /* 0 = Direct IP:Port, 1 = Relay Room Code */
    int  join_rollback;


    /* Non-blocking UDP sockets for LAN discovery + Lobby Server */
    mkg_sock_t lan_sock;
    mkg_sock_t srv_sock;
    int net_ready;
    uint64_t last_probe_ms;
    lobby_entry rooms[MAX_LOBBIES];
    unsigned room_count;
} ui = {
    .open = 0,
    .tab = TAB_LOBBIES,
    .room_name = "MK GOLD KOMBAT",
    .create_relay = 0,
    .host_port_str = "7845",
    .room_code_str = "1999",
    .delay = 2,
    .rollback = 8,
    .server_addr = "127.0.0.1:7847",
    .join_addr = "127.0.0.1:7845",
    .join_code = "1999",
    .join_via_relay = 0,
    .join_rollback = 8,
    .lan_sock = MKG_NO_SOCK,
    .srv_sock = MKG_NO_SOCK,
};

static uint64_t mkg_now_ms(void) {
#ifdef _WIN32
    return (uint64_t)GetTickCount64();
#else
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u;
#endif
}

static void put16le(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void put32le(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static void put64le(uint8_t *p, uint64_t v) { put32le(p, (uint32_t)v); put32le(p + 4, (uint32_t)(v >> 32)); }

static int parse_host_port(const char *spec, unsigned short def_port, struct sockaddr_in *out) {
    char host[128];
    const char *colon = strrchr(spec, ':');
    unsigned long port = def_port;
    size_t len = colon ? (size_t)(colon - spec) : strlen(spec);
    if (colon) {
        char *end = NULL;
        port = strtoul(colon + 1, &end, 10);
        if (!colon[1] || !end || *end || !port || port > 65535) return 0;
    }
    if (!len || len >= sizeof host) return 0;
    memcpy(host, spec, len);
    host[len] = 0;
    struct addrinfo hints;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    struct addrinfo *res = NULL;
    char svc[16];
    snprintf(svc, sizeof svc, "%lu", port);
    if (getaddrinfo(host, svc, &hints, &res) != 0 || !res) return 0;
    memcpy(out, res->ai_addr, sizeof *out);
    freeaddrinfo(res);
    return 1;
}

static void lobby_sockets_init(void) {
    if (ui.net_ready) return;
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return;
#endif
    ui.srv_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (ui.srv_sock != MKG_NO_SOCK) {
        int bcast = 1;
        setsockopt(ui.srv_sock, SOL_SOCKET, SO_BROADCAST, (const char *)&bcast, sizeof bcast);
#ifdef _WIN32
        u_long nb = 1;
        ioctlsocket(ui.srv_sock, FIONBIO, &nb);
#else
        fcntl(ui.srv_sock, F_SETFL, fcntl(ui.srv_sock, F_GETFL, 0) | O_NONBLOCK);
#endif
    }
    ui.lan_sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (ui.lan_sock != MKG_NO_SOCK) {
        int reuse = 1;
        setsockopt(ui.lan_sock, SOL_SOCKET, SO_REUSEADDR, (const char *)&reuse, sizeof reuse);
        struct sockaddr_in bind_addr;
        memset(&bind_addr, 0, sizeof bind_addr);
        bind_addr.sin_family = AF_INET;
        bind_addr.sin_addr.s_addr = htonl(INADDR_ANY);
        bind_addr.sin_port = htons((uint16_t)MKLB_PORT_LAN);
        if (bind(ui.lan_sock, (struct sockaddr *)&bind_addr, sizeof bind_addr) != 0) {
            mkg_close_sock(ui.lan_sock);
            ui.lan_sock = MKG_NO_SOCK;
        } else {
#ifdef _WIN32
            u_long nb = 1;
            ioctlsocket(ui.lan_sock, FIONBIO, &nb);
#else
            fcntl(ui.lan_sock, F_SETFL, fcntl(ui.lan_sock, F_GETFL, 0) | O_NONBLOCK);
#endif
        }
    }
    ui.net_ready = 1;
}

#include "mkg_lobby_chat.h"

static void lobby_upsert(const lobby_entry *e) {
    for (unsigned i = 0; i < ui.room_count; i++) {
        if (ui.rooms[i].room_code == e->room_code && ui.rooms[i].is_lan == e->is_lan &&
            strcmp(ui.rooms[i].host_ip, e->host_ip) == 0) {
            ui.rooms[i] = *e;
            return;
        }
    }
    if (ui.room_count < MAX_LOBBIES) ui.rooms[ui.room_count++] = *e;
}

static void lobby_send_announce(uint32_t room_code, const char *room_name, uint16_t direct_port,
                                uint8_t relay_mode, uint8_t delay, uint8_t rollback) {
    lobby_sockets_init();
    if (ui.srv_sock == MKG_NO_SOCK) return;
    uint8_t pkt[56];
    memset(pkt, 0, sizeof pkt);
    memcpy(pkt, "MKLB", 4);
    pkt[4] = (uint8_t)MKLB_ANNOUNCE;
    put32le(pkt + 8, room_code);
    put16le(pkt + 12, direct_port);
    pkt[14] = relay_mode;
    pkt[15] = delay;
    pkt[16] = rollback;
    pkt[17] = 1;
    put64le(pkt + 20, kr_overlay_code_identity());
    size_t nlen = strlen(room_name);
    if (nlen > 27) nlen = 27;
    memcpy(pkt + 28, room_name, nlen);

    /* Always broadcast on LAN (UDP 7846) for zero-config local discovery. */
    struct sockaddr_in bcast;
    memset(&bcast, 0, sizeof bcast);
    bcast.sin_family = AF_INET;
    bcast.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    bcast.sin_port = htons((uint16_t)MKLB_PORT_LAN);
    sendto(ui.srv_sock, (const char *)pkt, (int)sizeof pkt, 0, (struct sockaddr *)&bcast, sizeof bcast);

    /* Also announce to configured Lobby/Relay server when reachable. */
    struct sockaddr_in srv;
    if (ui.server_addr[0] && parse_host_port(ui.server_addr, (unsigned short)MKLB_PORT_SERVER, &srv))
        sendto(ui.srv_sock, (const char *)pkt, (int)sizeof pkt, 0, (struct sockaddr *)&srv, sizeof srv);
}

static void lobby_probe(void) {
    lobby_sockets_init();
    if (ui.srv_sock == MKG_NO_SOCK) return;
    uint8_t req[8] = {'M','K','L','B', (uint8_t)MKLB_LIST, 0, 0, 0};

    struct sockaddr_in srv;
    if (ui.server_addr[0] && parse_host_port(ui.server_addr, (unsigned short)MKLB_PORT_SERVER, &srv))
        sendto(ui.srv_sock, (const char *)req, (int)sizeof req, 0, (struct sockaddr *)&srv, sizeof srv);

    struct sockaddr_in bcast;
    memset(&bcast, 0, sizeof bcast);
    bcast.sin_family = AF_INET;
    bcast.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    bcast.sin_port = htons((uint16_t)MKLB_PORT_LAN);
    sendto(ui.srv_sock, (const char *)req, (int)sizeof req, 0, (struct sockaddr *)&bcast, sizeof bcast);
    ui.last_probe_ms = mkg_now_ms();
}

static void lobby_poll_sock(mkg_sock_t s, int is_lan, uint64_t now) {
    if (s == MKG_NO_SOCK) return;
    uint8_t buf[1500];
    for (int k = 0; k < 16; k++) {
        struct sockaddr_in from;
        socklen_t flen = sizeof from;
        int got = (int)recvfrom(s, (char *)buf, (int)sizeof buf, 0, (struct sockaddr *)&from, &flen);
        if (got < 8) break;
        if (memcmp(buf, "MKLB", 4) != 0) continue;
        uint8_t ptype = buf[4];
        if (ptype == MKLB_ROOM_LIST) {
            unsigned cnt = buf[5];
            size_t off = 8;
            for (unsigned i = 0; i < cnt && off + 64u <= (size_t)got; i++, off += 64u) {
                lobby_entry e;
                memset(&e, 0, sizeof e);
                e.room_code = get32le(buf + off + 0);
                e.direct_port = get16le(buf + off + 4);
                e.relay_mode = buf[off + 6];
                e.delay = buf[off + 7];
                e.rollback = buf[off + 8];
                e.players = buf[off + 9];
                e.identity = get64le(buf + off + 12);
                memcpy(e.host_ip, buf + off + 20, 15);
                memcpy(e.room_name, buf + off + 36, 27);
                e.is_lan = 0;
                e.seen_ms = now;
                lobby_upsert(&e);
            }
        } else if (ptype == MKLB_ANNOUNCE && got >= 56) {
            lobby_entry e;
            memset(&e, 0, sizeof e);
            e.room_code = get32le(buf + 8);
            e.direct_port = get16le(buf + 12);
            e.relay_mode = buf[14];
            e.delay = buf[15];
            e.rollback = buf[16];
            e.players = buf[17];
            e.identity = get64le(buf + 20);
            uint32_t ip = ntohl(from.sin_addr.s_addr);
            snprintf(e.host_ip, sizeof e.host_ip, "%u.%u.%u.%u",
                     (ip >> 24) & 255u, (ip >> 16) & 255u, (ip >> 8) & 255u, ip & 255u);
            memcpy(e.room_name, buf + 28, 27);
            e.is_lan = (uint8_t)is_lan;
            e.seen_ms = now;
            lobby_upsert(&e);
        }
    }
}

static int page_size(void) {
    int left = (int)ui.room_count - ui.lobby_sel / VISIBLE_ROOMS * VISIBLE_ROOMS;
    return left < VISIBLE_ROOMS ? left : VISIBLE_ROOMS;
}

static void lobby_poll(void) {
    int selected = ui.lobby_sel;
    int button = ui.focus - page_size(); /* Refresh, Back, shortcuts, or negative for a room */
    int empty = !ui.room_count;
    uint64_t now = mkg_now_ms();
    if (!ui.net_ready) lobby_sockets_init();
    if (now - ui.last_probe_ms >= 2000u ||
        (ui.room_count == 0 && (ui.tick == 12u || ui.tick == 36u)))
        lobby_probe();
    lobby_poll_sock(ui.srv_sock, 0, now);
    lobby_poll_sock(ui.lan_sock, 1, now);
    /* Upsert never reorders entries. Track the selected entry through
     * compaction so an expiring neighbour cannot change the join target. */
    unsigned dst = 0;
    int moved = -1;
    for (unsigned i = 0; i < ui.room_count; i++) {
        if (now - ui.rooms[i].seen_ms > 15000u) continue;
        if ((int)i == selected) moved = (int)dst;
        ui.rooms[dst++] = ui.rooms[i];
    }
    ui.room_count = dst;
    ui.lobby_sel = moved >= 0 ? moved : 0;
    if (empty && button == 0) ui.focus = 0;
    else if (button >= 0) ui.focus = page_size() + button;
    else ui.focus = moved >= 0 ? moved % VISIBLE_ROOMS : page_size(); /* expired -> Refresh */
}

static void mkg_online_open(void) {
    if (agent_driver) return;
    ui.open = 1;
    ui.tab = TAB_HOME;
    ui.lobby_sel = 0;
    ui.tick = 0;
    ui.focus = 0;
    ui.editing_text = 0;
    ui.room_count = 0;
    ui.last_probe_ms = 0;
    const char *srv_env = getenv("KR_LOBBY_SERVER");
    if (srv_env && srv_env[0])
        snprintf(ui.server_addr, sizeof ui.server_addr, "%s", srv_env);
}

static void launch_from_lobby(const lobby_entry *e) {
    kr_online_launch_req req;
    memset(&req, 0, sizeof req);
    req.delay = e->delay ? e->delay : 2u;
    req.rollback = e->rollback; /* zero selects lockstep */
    if (e->relay_mode) {
        req.mode = KR_ONLINE_RELAY;
        req.relay_host = 0;
        req.room = e->room_code;
        snprintf(req.addr, sizeof req.addr, "%s", ui.server_addr);
    } else {
        req.mode = KR_ONLINE_JOIN;
        snprintf(req.addr, sizeof req.addr, "%s:%u", e->host_ip, (unsigned)(e->direct_port ? e->direct_port : 7845u));
    }
    ui.open = 0;
    kr_overlay_launch_online(&req);
}

static void launch_create_lobby(void) {
    unsigned port = (unsigned)strtoul(ui.host_port_str, NULL, 10);
    if (!port || port > 65535) port = 7845u;
    uint32_t code = (uint32_t)strtoul(ui.room_code_str, NULL, 10);
    if (!code) code = 1999u;
    lobby_send_announce(code, ui.room_name[0] ? ui.room_name : "MK GOLD KOMBAT",
                        (uint16_t)port, (uint8_t)ui.create_relay, (uint8_t)ui.delay, (uint8_t)ui.rollback);
    kr_online_launch_req req;
    memset(&req, 0, sizeof req);
    req.delay = (unsigned)ui.delay;
    req.rollback = (unsigned)ui.rollback;
    if (ui.create_relay) {
        req.mode = KR_ONLINE_RELAY;
        req.relay_host = 1;
        req.room = code;
        snprintf(req.addr, sizeof req.addr, "%s", ui.server_addr);
    } else {
        req.mode = KR_ONLINE_HOST;
        req.port = (unsigned short)port;
    }
    ui.open = 0;
    kr_overlay_launch_online(&req);
}

static void launch_direct_join(void) {
    kr_online_launch_req req;
    memset(&req, 0, sizeof req);
    req.delay = 2u;
    req.rollback = (unsigned)ui.join_rollback;
    if (ui.join_via_relay) {
        req.mode = KR_ONLINE_RELAY;
        req.relay_host = 0;
        req.room = (uint32_t)strtoul(ui.join_code, NULL, 10);
        if (!req.room) req.room = 1999u;
        snprintf(req.addr, sizeof req.addr, "%s", ui.server_addr);
    } else {
        req.mode = KR_ONLINE_JOIN;
        snprintf(req.addr, sizeof req.addr, "%s", ui.join_addr[0] ? ui.join_addr : "127.0.0.1:7845");
    }
    ui.open = 0;
    kr_overlay_launch_online(&req);
}

/* The browser uses the same focus model as Options. Its table and actions
 * have wider hit targets, and the top shortcuts form one horizontal row. */
enum {
    FIND, CREATE, DIRECT, SERVER, BACK, REFRESH, HOST, JOIN, LEAVE, RESUME,
    NAME, TRANSPORT, CODE, PORT, DELAY, WINDOW, ADDRESS,
    CHAT, NICK, MESSAGE, SEND_CHAT, HISTORY, SHORTCUTS, ROOM_BASE
};
enum {
    LIST_X = 32, LIST_W = 576, LIST_Y = 164, ROW_H = 28,
    TAB_Y = 78, TAB_W = LIST_W / TAB_HOME, BUTTON_Y = 367, BUTTON_W = LIST_W / 3
};
typedef struct {
    int id;
    float y, width;
    char text[128];
} menu_row;

typedef struct {
    menu_row row[VISIBLE_ROOMS + 3];
    int count;
} menu_rows;

static void add_row(menu_rows *m, int id, float y, float width, const char *name, const char *value) {
    menu_row *r = &m->row[m->count++];
    r->id = id;
    r->y = y;
    r->width = width;
    snprintf(r->text, sizeof r->text, "%s%s%s", name, value ? "  " : "", value ? value : "");
}

static menu_rows page_rows(void) {
    menu_rows m = {0};
    char buf[48];
    if (kr_overlay_is_online()) {
        add_row(&m, RESUME, 230, 410, "RESUME KOMBAT", NULL);
        add_row(&m, LEAVE, 258, 410, "DISCONNECT", NULL);
    } else if (ui.tab == TAB_HOME) {
        add_row(&m, FIND,   150, 410, "FIND LOBBY", NULL);
        add_row(&m, CREATE, 178, 410, "CREATE LOBBY", NULL);
        add_row(&m, DIRECT, 206, 410, "DIRECT JOIN", NULL);
        add_row(&m, CHAT,   234, 410, "LOBBY CHAT", NULL);
        add_row(&m, SERVER, 262, 410, "SERVER", ui.server_addr);
        add_row(&m, BACK,   298, 288, "EXIT", NULL);
    } else if (ui.tab == TAB_CHAT) {
        add_row(&m, HISTORY, 241, 410, chat.earlier ? "EARLIER MESSAGES" : "RECENT MESSAGES", NULL);
        add_row(&m, NICK, 269, 410, "NAME", *chat.input.name ? chat.input.name : "PLAYER");
        add_row(&m, MESSAGE, 297, 528, "SAY", chat.input.text);
        add_row(&m, SEND_CHAT, 331, 288, "SEND", NULL);
        add_row(&m, BACK, 359, 288, "BACK", NULL);
    } else if (ui.tab == TAB_LOBBIES) {
        unsigned first = ui.lobby_sel / VISIBLE_ROOMS * VISIBLE_ROOMS;
        for (unsigned i = first; i < ui.room_count && i < first + VISIBLE_ROOMS; ++i) {
            const lobby_entry *e = &ui.rooms[i];
            add_row(&m, ROOM_BASE + (int)i, LIST_Y + ROW_H * (i - first), LIST_W, e->room_name, NULL);
        }
        add_row(&m, REFRESH, BUTTON_Y, BUTTON_W - 6, "REFRESH  F5", NULL);
        add_row(&m, BACK, BUTTON_Y, BUTTON_W - 6, "BACK", NULL);
        add_row(&m, SHORTCUTS, TAB_Y, LIST_W, "", NULL);
    } else if (ui.tab == TAB_CREATE) {
        add_row(&m, NAME, 124, 410, "NAME", ui.room_name);
        add_row(&m, TRANSPORT, 152, 410, "CONNECTION", ui.create_relay ? "RELAY" : "DIRECT");
        if (ui.create_relay) add_row(&m, CODE, 180, 410, "ROOM CODE", ui.room_code_str);
        else add_row(&m, PORT, 180, 410, "PORT", ui.host_port_str);
        snprintf(buf, sizeof buf, "%d", ui.delay);
        add_row(&m, DELAY, 208, 410, "INPUT DELAY", buf);
        snprintf(buf, sizeof buf, "%d", ui.rollback);
        add_row(&m, WINDOW, 236, 410, "ROLLBACK", buf);
        add_row(&m, HOST, 280, 288, "HOST MATCH", NULL);
        add_row(&m, BACK, 308, 288, "BACK", NULL);
    } else {
        add_row(&m, TRANSPORT, 152, 410, "CONNECTION", ui.join_via_relay ? "RELAY" : "DIRECT");
        if (ui.join_via_relay) {
            add_row(&m, CODE, 180, 410, "ROOM CODE", ui.join_code);
            add_row(&m, SERVER, 208, 410, "SERVER", ui.server_addr);
        } else add_row(&m, ADDRESS, 180, 410, "HOST", ui.join_addr);
        snprintf(buf, sizeof buf, "%d", ui.join_rollback);
        add_row(&m, WINDOW, ui.join_via_relay ? 236 : 208, 410, "ROLLBACK", buf);
        add_row(&m, JOIN, 280, 288, "JOIN MATCH", NULL);
        add_row(&m, BACK, 308, 288, "BACK", NULL);
    }
    return m;
}

static void switch_page(int tab) {
    if (ui.tab == TAB_CHAT) chat_close();
    ui.tab = tab;
    ui.focus = 0;
    ui.editing_text = 0;
    ui.lobby_sel = 0;
    if (tab == TAB_CHAT) {
        chat_open();
        ui.focus = 2;
    } else if (tab == TAB_LOBBIES) {
        ui.shortcut = TAB_LOBBIES;
        ui.refreshed = 0;
        ui.room_count = 0;
        ui.tick = 0;
        lobby_probe();
    }
}

static void refresh_rooms(void) {
    if (ui.tab != TAB_LOBBIES) switch_page(TAB_LOBBIES);
    else {
        /* Retain live rooms and the current target during discovery. */
        lobby_probe();
        ui.refreshed = ui.tick + 1;
    }
}

static void browse_page(int dir) {
    if (ui.room_count <= VISIBLE_ROOMS) return;
    int pages = ((int)ui.room_count + VISIBLE_ROOMS - 1) / VISIBLE_ROOMS;
    int page = (ui.lobby_sel / VISIBLE_ROOMS + pages + dir) % pages;
    int target = page * VISIBLE_ROOMS + ui.lobby_sel % VISIBLE_ROOMS;
    if (target >= (int)ui.room_count) target = (int)ui.room_count - 1;
    ui.lobby_sel = target;
    ui.focus = target % VISIBLE_ROOMS;
}

static void menu_back(void) {
    if (ui.tab == TAB_HOME || kr_overlay_is_online()) ui.open = 0;
    else {
        int previous = ui.tab;
        switch_page(TAB_HOME);
        ui.focus = previous;
    }
}

static char *edit_field(int id, size_t *cap) {
    switch (id) {
    case NICK:    *cap = sizeof chat.input.name; return chat.input.name;
    case MESSAGE: *cap = sizeof chat.input.text; return chat.input.text;
    case NAME:    *cap = sizeof ui.room_name; return ui.room_name;
    case ADDRESS: *cap = sizeof ui.join_addr; return ui.join_addr;
    case PORT:    *cap = 6; return ui.host_port_str;
    case CODE:    *cap = 5; return ui.tab == TAB_CREATE ? ui.room_code_str : ui.join_code;
    case SERVER:  *cap = sizeof ui.server_addr; return ui.server_addr;
    default: *cap = 0; return NULL;
    }
}

static void adjust_item(int id, int dir) {
    if (id == SHORTCUTS) ui.shortcut = (ui.shortcut + TAB_HOME + dir) % TAB_HOME;
    else if (id >= ROOM_BASE) browse_page(dir);
    else if (id == REFRESH || id == BACK) {
        if (ui.tab == TAB_LOBBIES) ui.focus = page_size() + (id == REFRESH);
    } else if (id == MESSAGE) {
        if (ui.editing_text && *chat.input.text) return;
        chat_phrase(dir);
        ui.editing_text = 0;
    } else if (id == HISTORY && chat.count > 4) {
        chat.earlier = !chat.earlier;
    } else if (id == TRANSPORT) {
        int *mode = ui.tab == TAB_CREATE ? &ui.create_relay : &ui.join_via_relay;
        *mode = !*mode;
    } else if (id == WINDOW || id == DELAY) {
        int *v = id == DELAY ? &ui.delay : ui.tab == TAB_CREATE ? &ui.rollback : &ui.join_rollback;
        int next = *v + dir;
        if (next >= (id == DELAY ? 1 : 0) && next <= (id == DELAY ? 12 : 16)) *v = next;
    }
}

static void move_focus(const menu_rows *m, int dir) {
    int next = ui.focus + dir;
    /* Cross a page boundary before moving on to Refresh or Back. */
    if (ui.tab == TAB_LOBBIES && !kr_overlay_is_online()) {
        if (ui.room_count && dir < 0 && m->row[ui.focus].id == REFRESH) {
            ui.lobby_sel = (int)ui.room_count - 1;
            ui.focus = ui.lobby_sel % VISIBLE_ROOMS;
            return;
        }
        if (m->row[ui.focus].id >= ROOM_BASE) {
            int target = ui.lobby_sel + dir;
            if (target >= 0 && target < (int)ui.room_count) {
                ui.lobby_sel = target;
                ui.focus = target % VISIBLE_ROOMS;
                return;
            }
        }
        if (next < 0) next = m->count - 1;
        if (next >= m->count) {
            ui.focus = ui.lobby_sel = 0;
            return;
        }
        if (m->row[next].id == SHORTCUTS) ui.shortcut = TAB_LOBBIES;
        if (m->row[next].id >= ROOM_BASE) ui.lobby_sel = m->row[next].id - ROOM_BASE;
    }
    ui.focus = (next + m->count) % m->count;
}

int mkg_online_is_modal(void) { return ui.open; }

int mkg_online_event(const kr_overlay_event *ev) {
    if (!ui.open || !ev) return 0;
    if (ev->type == KR_EV_PAD_BTN) ui.pad_hints = 1;
    else if (ev->type == KR_EV_KEY_DOWN || ev->type == KR_EV_MOUSE_DOWN) ui.pad_hints = 0;
    menu_rows m = page_rows();
    if (ui.focus >= m.count) ui.focus = 0;
    unsigned key = ev->key;
    if (ev->type == KR_EV_MOUSE_DOWN && ev->mouse_btn == 1) {
        int browser = !kr_overlay_is_online() && ui.tab == TAB_LOBBIES;
        float x = ev->mouse_x, y = ev->mouse_y;
        if (browser && y >= 110 && y < 138 && x >= 489 && x < LIST_X + LIST_W) {
            browse_page(x < 549 ? -1 : 1);
            return 1;
        }
        if (browser && y >= BUTTON_Y && y < BUTTON_Y + ROW_H &&
            x >= LIST_X + BUTTON_W + 3 && x < LIST_X + 2 * BUTTON_W - 3) {
            if (m.row[ui.focus].id >= ROOM_BASE && ui.rooms[ui.lobby_sel].players < 2)
                launch_from_lobby(&ui.rooms[ui.lobby_sel]);
            return 1;
        }
        int i;
        for (i = 0; i < m.count; i++) {
            const menu_row *r = &m.row[i];
            float cx = 320;
            if (browser && r->id == REFRESH) cx -= BUTTON_W;
            if (browser && r->id == BACK) cx += BUTTON_W;
            if (x >= cx - r->width / 2 && x < cx + r->width / 2 &&
                y >= r->y && y < r->y + ROW_H) break;
        }
        if (i == m.count) return 1;
        int was_focused = i == ui.focus;
        ui.focus = i;
        ui.editing_text = 0;
        if (m.row[i].id == SHORTCUTS) ui.shortcut = (int)(x - LIST_X) / TAB_W;
        if (m.row[i].id >= ROOM_BASE) {
            ui.lobby_sel = m.row[i].id - ROOM_BASE;
            if (!was_focused) return 1;
        }
        key = KR_OVK_CONFIRM;
    } else if (ev->type != KR_EV_KEY_DOWN && ev->type != KR_EV_PAD_BTN && ev->type != KR_EV_TEXT)
        return 1;

    int id = m.row[ui.focus].id;
    size_t cap;
    char *field = edit_field(id, &cap);
    if (ev->type == KR_EV_TEXT) {
        if (field) {
            size_t n = strlen(field);
            for (const char *p = ev->text; *p && n + 1 < cap; p++) {
                unsigned char ch = (unsigned char)*p;
                if (ch < 32 || ch >= 127 || ((id == PORT || id == CODE) && !isdigit(ch))) continue;
                field[n++] = (char)toupper(ch);
            }
            field[n] = 0;
            ui.editing_text = 1;
        }
    } else if (key == KR_OVK_BACKSPACE || key == KR_OVK_DELETE) {
        if (field && *field) {
            field[key == KR_OVK_DELETE ? 0 : strlen(field) - 1] = 0;
            ui.editing_text = 1;
        }
    } else if (key == KR_OVK_BACK) {
        if (ui.editing_text) ui.editing_text = 0;
        else menu_back();
    } else if (key == KR_OVK_UP || key == KR_OVK_DOWN) {
        ui.editing_text = 0;
        move_focus(&m, key == KR_OVK_UP ? -1 : 1);
    } else if (key == KR_OVK_F5 && !kr_overlay_is_online()) {
        refresh_rooms();
    } else if (key == KR_OVK_TAB && !kr_overlay_is_online()) {
        switch_page(ui.tab == TAB_HOME ? TAB_LOBBIES : (ui.tab + 1) % TAB_HOME);
    } else if (key == KR_OVK_LEFT || key == KR_OVK_RIGHT) {
        adjust_item(id, key == KR_OVK_LEFT ? -1 : 1);
    } else if (key == KR_OVK_CONFIRM) {
        if (id == SEND_CHAT || (id == MESSAGE && ev->type != KR_EV_MOUSE_DOWN)) chat_submit();
        else if (field) ui.editing_text = !ui.editing_text;
        else if (id == BACK || id == RESUME) menu_back();
        else if (id == LEAVE) kr_overlay_leave_online();
        else if (id == FIND) switch_page(TAB_LOBBIES);
        else if (id == REFRESH) refresh_rooms();
        else if (id == SHORTCUTS) {
            if (ui.shortcut == TAB_LOBBIES) ui.focus = ui.lobby_sel % VISIBLE_ROOMS;
            else switch_page(ui.shortcut);
        }
        else if (id == CREATE) switch_page(TAB_CREATE);
        else if (id == DIRECT) switch_page(TAB_DIRECT);
        else if (id == CHAT) switch_page(TAB_CHAT);
        else if (id == HOST) launch_create_lobby();
        else if (id == JOIN) launch_direct_join();
        else if (id >= ROOM_BASE) {
            const lobby_entry *e = &ui.rooms[id - ROOM_BASE];
            if (e->players < 2) launch_from_lobby(e);
        }
        else adjust_item(id, 1);
    }
    return 1;
}

/* The Options screen uses a 410-unit stack, a 28-unit row pitch, a compact
 * exit row and a single red frame. Keep text within the same inset at 1x. */
static void centered_line(float y, float scale, float limit, const char *s) {
    float w = mkg_font_measure(scale, s);
    if (w > limit) scale *= limit / w;
    mkg_font_draw_centered(320, y - 6 * scale, scale, 0xFFFFFFFFu, s);
}

static void draw_row(const menu_row *r, int selected) {
    float x = 320 - r->width * 0.5f, y = r->y, w = r->width;
    kr_overlay_rect(x, y, w, 28, 0x96969633u);
    kr_overlay_rect(x, y, w, 5, 0xDEDEDE2Du);
    kr_overlay_rect(x, y + 5, 5, 23, 0xDEDEDE2Du);
    kr_overlay_rect(x + 5, y + 23, w - 5, 5, 0x15151548u);
    if (selected) kr_overlay_frame(x, y - 2, w, 32, 4, 0xFF0808FFu);
    const char *s = r->text;
    char edit[128];
    if ((selected && ui.editing_text) || (r->id == MESSAGE && mkg_font_measure(1, s) > w - 26)) {
        /* Keep the trailing characters visible as a long address is edited. */
        int clipped = 0;
        while (*s && mkg_font_measure(1.0f, s) > w - 62) { s++; clipped = 1; }
        snprintf(edit, sizeof edit, "%s%.120s%s", clipped ? "..." : "", s,
                 selected && ui.editing_text && ui.tick % 48 < 24 ? "_" : " ");
        s = edit;
    }
    centered_line(y + 14, w == 288 ? 1.45f : 1.25f, w - 26, s);
}

/* Use the disc font's proportional advances. Keep a consistent size across
 * the table, with the complete highlighted name below the list. */
static void browser_label(float x, float cy, float w, float scale, uint32_t color, const char *s) {
    char clipped[80];
    float width = mkg_font_measure(scale, s);
    if (width > w) scale = fmaxf(0.81f, scale * w / width);
    if (mkg_font_measure(scale, s) > w + 0.01f) {
        size_t n = strlen(s);
        if (n > sizeof clipped - 4) n = sizeof clipped - 4;
        memcpy(clipped, s, n);
        do {
            memcpy(clipped + --n, "...", 4);
        } while (n && mkg_font_measure(scale, clipped) > w);
        s = clipped;
    }
    mkg_font_draw(x, cy - 6 * scale, scale, color, s);
}

static void browser_cell(float cx, float cy, float w, float scale, uint32_t color, const char *s) {
    float width = mkg_font_measure(scale, s);
    if (width > w) scale *= w / width;
    mkg_font_draw_centered(cx, cy - 6 * scale, scale, color, s);
}

static void browser_button(float cx, float y, float w, const char *s, int focused, int active, int disabled) {
    float x = cx - w / 2;
    kr_overlay_rect(x, y, w, ROW_H, focused ? 0x620F13D0u : active ? 0x442F13DFu : 0x161619D8u);
    kr_overlay_rect(x, y, w, 3, 0xDEDEDE3Au);
    kr_overlay_rect(x, y + 3, 3, ROW_H - 3, 0xDEDEDE29u);
    kr_overlay_rect(x, y + ROW_H - 3, w, 3, active ? 0xE8B650FFu : 0x00000083u);
    if (focused) kr_overlay_frame(x, y - 1, w, ROW_H + 2, 3, 0xFF0808FFu);
    browser_cell(cx, y + ROW_H / 2, w - 12, 0.99f,
                 disabled ? 0x99999CFFu : active ? 0xFFDA79FFu : 0xFFFFFFFFu, s);
}

static void draw_browser(const menu_rows *m) {
    const uint32_t gold = 0xFFD472FFu, white = 0xFFFFFFFFu;
    static const char *const tabs[TAB_HOME] = {"FIND LOBBY", "CREATE LOBBY", "DIRECT JOIN", "LOBBY CHAT"};
    int id = m->row[ui.focus].id;
    const lobby_entry *room = id >= ROOM_BASE ? &ui.rooms[id - ROOM_BASE] : NULL;
    int pages = ((int)ui.room_count + VISIBLE_ROOMS - 1) / VISIBLE_ROOMS;
    int refreshing = ui.refreshed && ui.tick - ui.refreshed < 55;
    char buf[96];
    centered_line(57, 1.53f, 460, "ONLINE KOMBAT");
    for (int t = 0; t < TAB_HOME; ++t) {
        browser_button(LIST_X + TAB_W * t + TAB_W / 2, TAB_Y, TAB_W - 4, tabs[t],
                       id == SHORTCUTS && t == ui.shortcut, t == TAB_LOBBIES, 0);
    }

    /* Keep the source, count and page visible even with focus off the list. */
    kr_overlay_rect(LIST_X, 112, LIST_W, 220, 0x08080ACCu);
    snprintf(buf, sizeof buf, "LAN%s%s", *ui.server_addr ? " + " : "", ui.server_addr);
    browser_label(43, 125, 316, 0.89f, white, buf);
    snprintf(buf, sizeof buf, "%u ROOM%s", ui.room_count, ui.room_count == 1 ? "" : "S");
    mkg_font_draw_right(pages > 1 ? 477 : 595, 120, 0.87f, gold, refreshing ? "REFRESHING" : buf);
    if (pages > 1) {
        snprintf(buf, sizeof buf, "<  %d / %d  >", ui.lobby_sel / VISIBLE_ROOMS + 1, pages);
        browser_cell(549, 125, 106, 0.93f, white, buf);
    }
    static const struct { const char *title; float cx, width; } columns[] = {
        {"MODE", 277, 76}, {"CODE", 350, 60}, {"DELAY", 417, 62},
        {"ROLLBACK", 493, 82}, {"SLOTS", 571, 55}
    };
    kr_overlay_rect(LIST_X, 139, LIST_W, 25, 0x4B341DBC);
    kr_overlay_rect(LIST_X, 162, LIST_W, 2, 0xD5A656D0u);
    browser_label(44, 151, 189, 0.85f, gold, "ROOM NAME");
    for (unsigned c = 0; c < sizeof columns / sizeof columns[0]; ++c)
        browser_cell(columns[c].cx, 151, columns[c].width, 0.85f, gold, columns[c].title);

    for (int i = 0; i < page_size(); ++i) {
        const menu_row *row = &m->row[i];
        const lobby_entry *e = &ui.rooms[row->id - ROOM_BASE];
        int selected = i == ui.focus;
        float y = row->y, cy = y + ROW_H / 2;
        uint32_t ink = selected ? white : e->players >= 2 ? 0xB9B8B7FFu : 0xEEEDEAFFu;
        kr_overlay_rect(LIST_X, y, LIST_W, ROW_H, selected ? 0x670D13CCu :
                        i % 2 ? 0x68687130u : 0x98989F39u);
        kr_overlay_rect(LIST_X, y, LIST_W, 1, 0xFFFFFF23u);
        if (selected) kr_overlay_frame(LIST_X, y, LIST_W, ROW_H, 3, 0xFF0808FFu);
        browser_label(44, cy, 192, 0.95f, ink, *e->room_name ? e->room_name : "UNNAMED");
        char code[12], delay[4], rollback[4], slots[6];
        snprintf(code, sizeof code, "%04u", (unsigned)e->room_code);
        snprintf(delay, sizeof delay, "%u", e->delay ? (unsigned)e->delay : 2u);
        snprintf(rollback, sizeof rollback, "%u", (unsigned)e->rollback);
        snprintf(slots, sizeof slots, "%u/2", (unsigned)e->players);
        const char *values[] = {e->relay_mode ? "RELAY" : e->is_lan ? "LAN" : "DIRECT",
                                code, delay, rollback, slots};
        for (unsigned c = 0; c < sizeof columns / sizeof columns[0]; ++c) {
            uint32_t tint = c == 0 ? (e->relay_mode ? 0xA5DFFFFFu : 0xABEDB6FFu) : ink;
            browser_cell(columns[c].cx, cy, columns[c].width, 0.92f, tint, values[c]);
        }
    }
    if (!ui.room_count) {
        centered_line(226, 1.23f, 518, ui.tick < 90 || refreshing ? "SEARCHING..." : "NO OPEN LOBBIES");
        browser_cell(320, 262, 520, 0.93f, gold, "CREATE A LOBBY OR JOIN A HOST DIRECTLY");
    }
    if (room) {
        centered_line(349, 1.02f, LIST_W - 16, *room->room_name ? room->room_name : "UNNAMED");
    } else {
        centered_line(349, 0.90f, LIST_W - 16, id == SHORTCUTS ? "LEFT/RIGHT TO CHOOSE A TAB" :
                      id == BACK ? "RETURN TO ONLINE KOMBAT" : "SEARCH LAN AND LOBBY SERVER");
    }
    int full = room && room->players >= 2;
    browser_button(320 - BUTTON_W, BUTTON_Y, BUTTON_W - 6, m->row[page_size()].text, id == REFRESH, 0, 0);
    browser_button(320, BUTTON_Y, BUTTON_W - 6, full ? "ROOM FULL" : "JOIN MATCH", 0, room && !full, !room || full);
    browser_button(320 + BUTTON_W, BUTTON_Y, BUTTON_W - 6, "BACK", id == BACK, 0, 0);
    const char *hint = room && pages > 1 ? "UP/DOWN ROOM   LEFT/RIGHT PAGE" :
                       id == SHORTCUTS ? "DOWN TO BROWSE" : "UP/DOWN TO CHOOSE";
    mkg_font_draw(36, 412, 0.81f, white, hint);
    const char *action = ui.pad_hints ? (full ? "B BACK" : room ? "A JOIN    B BACK" : "A SELECT    B BACK") :
                            (full ? "ESC BACK" : room ? "ENTER JOIN    ESC BACK" : "ENTER SELECT    ESC BACK");
    mkg_font_draw_right(604, 412, 0.81f, white, action);
}

static void chat_print(float x, float y, float w, uint32_t color, const char *s) {
    float width = mkg_font_measure(0.82f, s);
    mkg_font_draw(x, y, width > w ? 0.82f * w / width : 0.82f, color, s);
}

static void draw_chat(void) {
    uint64_t now = mkg_now_ms();
    centered_line(91, 0.86f, 520, chat_status(now));
    kr_overlay_rect(56, 102, 528, 132, 0x00000076u);
    if (!chat.count) {
        centered_line(164, 1.0f, 500, chat_ready(now) ? "NO MESSAGES YET" : "CHECK LOBBY SERVER");
        return;
    }
    unsigned end = chat.earlier ? chat.count - 4 : chat.count;
    unsigned first = end > 4 ? end - 4 : 0;
    for (unsigned i = first; i < end; ++i) {
        const chat_line *line = &chat.lines[i];
        float y = 108 + 32 * (i - first);
        chat_print(65, y, 115, 0xFFD65CFFu, line->name);
        if (mkg_font_measure(0.82f, line->text) <= 385) {
            chat_print(189, y, 385, 0xFFFFFFFFu, line->text);
        } else {
            size_t n = strlen(line->text), split = n / 2;
            for (size_t d = 0; d < n / 6; d++) {
                if (line->text[split + d] == ' ') { split += d; break; }
                if (line->text[split - d] == ' ') { split -= d; break; }
            }
            char head[CHAT_TEXT_LEN + 1];
            memcpy(head, line->text, split);
            head[split] = 0;
            chat_print(189, y, 385, 0xFFFFFFFFu, head);
            chat_print(189, y + 14, 385, 0xFFFFFFFFu, line->text + split + (line->text[split] == ' '));
        }
    }
}

/* The VS selector uses the same disc font as the menu. The arrows are
 * solid wedges so the layout also works with the fallback glyph set. */
void mkg_zone_bar(const char *name) {
    load_online_art_once();
    kr_overlay_rect(0, 455, 640, 25, 0x171325ffu);
    if (opt_backdrop_tex)
        kr_overlay_blit_uv(opt_backdrop_tex, 0, 455, 640, 25, 0, 0.02f, 1, 0.09f, 0xb5a8d8ffu);
    kr_overlay_rect(0, 455, 640, 1, 0x9482acffu);
    kr_overlay_rect(0, 456, 640, 1, 0x231f33ffu);
    uint32_t gold = 0xffc442ffu;
    for (int i = 0; i < 7; ++i) {
        kr_overlay_rect(166 + i, 468 - i, 1, 1 + 2 * i, gold);
        kr_overlay_rect(474 - i, 468 - i, 1, 1 + 2 * i, gold);
    }
    browser_cell(85, 468, 148, 0.92f, gold, "KOMBAT ZONE");
    browser_cell(320, 468, 280, 1.06f, 0xffffffffu, name);
    browser_cell(555, 468, 153, 0.84f, gold, "START + LEFT/RIGHT");
}

void mkg_online_draw(void) {
    int online = kr_overlay_is_online();
    if (!ui.open && !online) return;
    load_online_art_once();
    char buf[128];
    if (!ui.open) {
        unsigned rtt = kr_overlay_net_rtt();
        if (rtt) snprintf(buf, sizeof buf, "P%u  %u MS", kr_overlay_net_port() + 1, rtt);
        else snprintf(buf, sizeof buf, "P%u  SYNC", kr_overlay_net_port() + 1);
        mkg_font_draw_right(626, 10, 0.80f, 0xFFFFFFFFu, buf);
        return;
    }
    ui.tick++;
    if (!online && ui.tab == TAB_LOBBIES) lobby_poll();
    if (!online && ui.tab == TAB_CHAT) chat_tick();

    kr_overlay_rect(-200, 0, 1040, 480, 0x000000FFu);
    if (opt_backdrop_tex) kr_overlay_blit(opt_backdrop_tex, 1, 35, 638, 410, 0xFFFFFFFFu);
    else kr_overlay_rect(1, 35, 638, 410, 0x181818FFu);
    menu_rows m = page_rows();
    if (ui.focus >= m.count) ui.focus = 0;
    if (!online && ui.tab == TAB_LOBBIES) {
        draw_browser(&m);
        return;
    }
    const char *title = online ? "ONLINE SESSION" :
        ui.tab == TAB_CREATE ? "CREATE LOBBY" :
        ui.tab == TAB_DIRECT ? "DIRECT JOIN" : ui.tab == TAB_CHAT ? "LOBBY CHAT" : "ONLINE KOMBAT";
    centered_line(ui.tab == TAB_HOME ? 107 : ui.tab == TAB_CHAT ? 64 : 81, 1.70f, 470, title);
    for (int i = 0; i < m.count; i++) if (i != ui.focus) draw_row(&m.row[i], 0);
    draw_row(&m.row[ui.focus], 1);
    int id = m.row[ui.focus].id;
    if (online) {
        centered_line(167, 1.0f, 470, kr_overlay_net_status());
        snprintf(buf, sizeof buf, "PLAYER %u    %u MS", kr_overlay_net_port() + 1, kr_overlay_net_rtt());
        centered_line(194, 1.0f, 470, buf);
    } else if (ui.tab == TAB_CHAT) {
        draw_chat();
    }
    size_t cap;
    const char *hint = id == MESSAGE ? (ui.editing_text ? "ENTER TO SEND" : "LEFT/RIGHT QUICK CHAT") :
                       id == HISTORY ? "LEFT/RIGHT HISTORY" :
                       id == TRANSPORT || id == WINDOW || id == DELAY ? "LEFT/RIGHT TO CHANGE" :
                       edit_field(id, &cap) ? "TYPE TO EDIT" : "UP/DOWN TO CHOOSE";
    mkg_font_draw(42, 409, 0.87f, 0xFFFFFFFFu, hint);
    mkg_font_draw_right(598, 409, 0.87f, 0xFFFFFFFFu,
                        id == MESSAGE || id == SEND_CHAT ? "A SEND    B BACK" : "A SELECT    B BACK");
}

/* ---- Native Main Menu Overrides (0x8C158EE0, 0x8C159040, 0x8C1590E0, 0x8C159160) ------------------ */

/* 0x8C158EE0: MainMenu_Init — builds 7 menu bars + 7 labels (with ONLINE under TOURNAMENT) + 4 footers. */
void mkg_menu_init(kr_ctx *c) {
    mkg_enhancements_ensure_registered();
    if (kr_overlay_classic_mode()) {
        f_8c158ee0(c);
        return;
    }

    /* Guarantee Goro, Noob Saibot, and Sektor are already unlocked before entering ANY game mode. */
    mkg_ensure_hidden_unlocked(c);

    /* Write "ONLINE\0" into unused 4-byte-aligned low RAM 0x8C00EE00. */
    static const char online_lbl[] = "ONLINE";
    for (uint32_t i = 0; i < sizeof online_lbl; i++)
        kr_write8(c, RAM_ONLINE_STR + i, (uint8_t)online_lbl[i]);
    kr_write8(c, RAM_ONLINE_STR + 7u, 0u);

    /* 1. Fit seven menu bars on a 21-unit pitch. */
    for (uint32_t i = 0; i < 7u; i++) {
        c->r[4] = RAM_MENU_BAR_TEX;
        c->fr[4] = f2u(0.0f);
        c->fr[5] = f2u(menu_items[i].y - 5.0f);
        c->fr[6] = f2u(1.0f);
        kr_lib_call(c, FN_MENU_ADD_BAR, c->r[4], 0, 0, 0);
    }

    /* 2. Set active menu font descriptor. */
    kr_lib_call(c, FN_MENU_SET_FONT, RAM_MENU_FONT_DSC, 0, 0, 0);

    /* 3. Create all 11 menu text objects (0..6 selectable, 7..10 footer hints). */
    uint32_t menu_obj = decode_handle(kr_read32(c, RAM_MENU_OBJ_H));
    for (uint32_t i = 0; i < 11u; i++) {
        c->fr[4] = f2u(menu_items[i].y);
        kr_write32(c, RAM_MENU_Y_TMP, f2u(menu_items[i].y));
        kr_write32(c, RAM_MENU_TEXT_H, menu_items[i].str_addr);
        kr_lib_call(c, FN_MENU_ADD_TEXT, menu_items[i].str_addr, 0, 0, 0);

        uint32_t th = kr_read32(c, RAM_MENU_TEXT_H);
        uint32_t tobj = decode_handle(th);
        if (menu_items[i].footer_side != 0) {
            float cur_x = u2f(kr_read32(c, tobj + 84u));
            cur_x += (menu_items[i].footer_side < 0) ? -240.0f : 240.0f;
            kr_write32(c, tobj + 84u, f2u(cur_x));
        }
        kr_write32(c, tobj + 88u, f2u(menu_items[i].y));
        kr_write32(c, tobj + 92u, f2u(menu_items[i].scale));
        menu_item_x[i] = kr_read32(c, tobj + 84u);
        menu_item_handles[i] = th;

        uint32_t sid = menu_items[i].slot_id;
        kr_write32(c, RAM_MENU_ID_TMP, sid);
        if (i != 4u) kr_write32(c, menu_obj + sid * 4u, th);
    }

    /* Default cursor to ARCADE (0) and sync *(menu_obj + 48). */
    menu_sel = 0u;
    sync_game_menu_index(c);

    /* Optional automated screenshot / QA hook to open the Online Lobbies GUI immediately. */
    const char *auto_open = getenv("KR_OPEN_ONLINE_MENU");
    if (auto_open && auto_open[0] && auto_open[0] != '0') {
        menu_sel = 4u; /* Highlight ONLINE under TOURNAMENT */
        sync_game_menu_index(c);
        if (auto_open[0] == '2') mkg_online_open();
    }
}

/* 0x8C159040: MainMenu_UpdateLayout — keeps all 11 text objects positioned every frame. */
void mkg_menu_update_layout(kr_ctx *c) {
    mkg_enhancements_ensure_registered();
    if (kr_overlay_classic_mode()) {
        f_8c159040(c);
        return;
    }
    for (uint32_t i = 0; i < 11u; i++) {
        uint32_t th = menu_item_handles[i];
        if (!th) continue;
        kr_write32(c, RAM_MENU_TEXT_H, th);
        uint32_t tobj = decode_handle(th);
        kr_write32(c, RAM_MENU_Y_TMP, kr_read32(c, tobj + 88u));
        kr_write32(c, tobj + 84u, menu_item_x[i]);
        kr_write32(c, tobj + 88u, f2u(menu_items[i].y));
        kr_write32(c, tobj + 92u, f2u(menu_items[i].scale));
        kr_write32(c, tobj + 108u, 0u);
        kr_write32(c, tobj + 112u, 0u);
    }
}

/* 0x8C1590E0: MainMenu_UpdateHighlight — positions crimson border box on selected item (0..6). */
void mkg_menu_update_highlight(kr_ctx *c) {
    mkg_enhancements_ensure_registered();
    if (kr_overlay_classic_mode()) {
        f_8c1590e0(c);
        return;
    }
    uint32_t idx = (menu_sel < 7u) ? menu_sel : 0u;
    uint32_t th = menu_item_handles[idx];
    if (!th) return;
    kr_write32(c, RAM_MENU_TEXT_H, th);
    uint32_t tobj = decode_handle(th);
    uint32_t hl_obj = decode_handle(kr_read32(c, RAM_MENU_HL_H));
    float ty = u2f(kr_read32(c, tobj + 88u));
    uint32_t ts = kr_read32(c, tobj + 92u);
    kr_write32(c, hl_obj + 88u, f2u(ty - 5.0f));
    kr_write32(c, hl_obj + 92u, ts);
}

/* 0x8C159160: MainMenu_HandleNav — Up/Down across all 7 entries + Confirm on ONLINE (index 4). */
void mkg_menu_nav(kr_ctx *c) {
    mkg_enhancements_ensure_registered();
    if (kr_overlay_classic_mode()) {
        f_8c159160(c);
        return;
    }
    mkg_ensure_hidden_unlocked(c);
    if (ui.open) {
        /* Keep attract-mode timer fresh while the Online Lobbies GUI is open. */
        kr_write32(c, RAM_MENU_IDLE, 0x0708u);
        sync_game_menu_index(c);
        return;
    }

    uint32_t edge = kr_read32(c, RAM_MENU_EDGE);
    if (edge & 0x0101u) { /* Up */
        menu_sel = (menu_sel == 0u) ? 6u : (menu_sel - 1u);
        kr_write32(c, RAM_MENU_Y_TMP, menu_sel);
        sync_game_menu_index(c);
        kr_write32(c, RAM_MENU_SFX_ID, 0x0320u);
        kr_lib_call(c, FN_PLAY_SFX, 0, 0, 0, 0);
        kr_write32(c, RAM_MENU_IDLE, 0x0708u);
    }
    if (edge & 0x0202u) { /* Down */
        menu_sel = (menu_sel + 1u) % 7u;
        kr_write32(c, RAM_MENU_Y_TMP, menu_sel);
        sync_game_menu_index(c);
        kr_write32(c, RAM_MENU_SFX_ID, 0x0320u);
        kr_lib_call(c, FN_PLAY_SFX, 0, 0, 0, 0);
        kr_write32(c, RAM_MENU_IDLE, 0x0708u);
    }

    /* If ONLINE (index 4, directly underneath TOURNAMENT) is highlighted and player presses A/Start,
     * play confirm sound and launch our in-window Netplay & Lobbies GUI! */
    if (menu_sel == 4u) {
        sync_game_menu_index(c);
        uint32_t pressed = kr_lib_call(c, FN_MENU_CONFIRM, 0, 0, 0, 0);
        if (pressed) {
            kr_write32(c, RAM_MENU_SFX_ID, 0x0321u);
            kr_lib_call(c, FN_PLAY_SFX, 0, 0, 0, 0);
            kr_write32(c, RAM_MENU_IDLE, 0x0708u);
            mkg_online_open();
        }
    }
}
