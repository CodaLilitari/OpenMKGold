/* OpenMKGold: In-Game Main Menu "ONLINE" option (underneath "TOURNAMENT") and
 * in-window MK Gold Netplay & Lobbies GUI (LAN auto-discovery + Lobby/Relay server + Direct P2P).
 *
 * Main Menu addresses verified against Mortal Kombat Gold US V1.006 (T-9701N,
 * 1ST_READ.BIN SHA-256 0518524820d8a24d...):
 *   0x8C336368 : original 10-entry main menu table (6 selectable + 4 footer labels)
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
#include "kr/kr_lib.h"
#include "kr/kr_state.h"

#include <ctype.h>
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

/* 7 selectable items + 4 footer labels = 11 entries.
 * Index 4 ("ONLINE") sits directly underneath index 3 ("TOURNAMENT") and uses
 * Eurocom's own unused slot ID 17 (original items used IDs 14, 15, 16, 18, 19, 20). */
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
    { 14, 0, STR_ARCADE,     0.0f,  -10.0f, 1.00f,  0 },
    { 15, 1, STR_TEAM,       0.0f,   10.0f, 1.00f,  0 },
    { 16, 2, STR_ENDURANCE,  0.0f,   30.0f, 1.00f,  0 },
    { 18, 3, STR_TOURNAMENT, 0.0f,   50.0f, 1.00f,  0 },
    { 17, 6, RAM_ONLINE_STR, 0.0f,   70.0f, 1.00f,  0 }, /* ONLINE right underneath TOURNAMENT */
    { 19, 4, STR_PRACTICE,   0.0f,   90.0f, 1.00f,  0 },
    { 20, 5, STR_OPTIONS,    0.0f,  110.0f, 1.00f,  0 },
    { 22, 6, STR_UPDOWN,     0.0f,  171.0f, 1.75f, -1 },
    { 23, 6, STR_TOCHOOSE,   0.0f,  193.0f, 1.75f, -1 },
    { 24, 6, STR_ABUTTON,    0.0f,  171.0f, 1.75f,  1 },
    { 24, 6, STR_SELECT,     0.0f,  193.0f, 1.75f,  1 },
};

static uint32_t menu_item_x[11];      /* cached X written by layout builder */
static uint32_t menu_item_handles[11]; /* exact text object handles for all 11 entries */
static uint32_t menu_sel;             /* 0..6 (state-tracked for determinism) */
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

static void on_all_draw(void) {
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

void mkg_enhancements_ensure_registered(void) {
    if (!state_registered) {
        kr_state_block("mkg-menu", &menu_sel, sizeof menu_sel, KR_STATE_GAME);
        state_registered = 1;
    }
    if (!overlay_registered && kr_overlay_is_player()) {
        kr_overlay_register(on_all_draw, on_all_event, on_all_modal);
        overlay_registered = 1;
    }
}

/* ---- Online Lobby Discovery & Netplay Modal GUI --------------------------------------------------- */

#define MKLB_PORT_LAN    7846u
#define MKLB_PORT_SERVER 7847u
#define MKLB_ANNOUNCE    1u
#define MKLB_LIST        2u
#define MKLB_ROOM_LIST   3u
#define MKLB_REMOVE      4u
#define MAX_LOBBIES      12u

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
    TAB_DIRECT  = 2
};

static struct {
    int open;
    int tab;            /* 0=Lobbies, 1=Create Lobby, 2=Direct Join */
    int focus;          /* focused row within active tab */
    int lobby_sel;      /* highlighted room index in TAB_LOBBIES */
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

    char status[96];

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
    .status = "BROWSE LAN/SERVER LOBBIES OR CREATE A MATCH",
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
static uint16_t get16le(const uint8_t *p) { return (uint16_t)((unsigned)p[0] | ((unsigned)p[1] << 8)); }
static uint32_t get32le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t get64le(const uint8_t *p) { return (uint64_t)get32le(p) | ((uint64_t)get32le(p + 4) << 32); }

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

static void lobby_poll(void) {
    uint64_t now = mkg_now_ms();
    if (!ui.net_ready) lobby_sockets_init();
    if (now - ui.last_probe_ms >= 2000u) lobby_probe();
    lobby_poll_sock(ui.srv_sock, 0, now);
    lobby_poll_sock(ui.lan_sock, 1, now);
    /* Expire stale rooms after 15 s */
    unsigned dst = 0;
    for (unsigned i = 0; i < ui.room_count; i++) {
        if (now - ui.rooms[i].seen_ms <= 15000u) ui.rooms[dst++] = ui.rooms[i];
    }
    ui.room_count = dst;
    if (ui.lobby_sel >= (int)ui.room_count) ui.lobby_sel = ui.room_count ? (int)ui.room_count - 1 : 0;
    if (ui.room_count > 0 && strstr(ui.status, "SEARCHING")) {
        snprintf(ui.status, sizeof ui.status, "FOUND %u OPEN %s - SELECT AND PRESS ENTER/A TO JOIN",
                 ui.room_count, ui.room_count == 1u ? "LOBBY" : "LOBBIES");
    }
}

static void mkg_online_open(void) {
    ui.open = 1;
    ui.focus = 0;
    ui.editing_text = 0;
    ui.room_count = 0;
    ui.last_probe_ms = 0;
    snprintf(ui.status, sizeof ui.status, "%s",
             kr_overlay_is_online() ? kr_overlay_net_status()
                                    : "SEARCHING LAN & LOBBY SERVER FOR OPEN ROOMS...");
    lobby_probe();
}

static void launch_from_lobby(const lobby_entry *e) {
    kr_online_launch_req req;
    memset(&req, 0, sizeof req);
    req.delay = e->delay ? e->delay : 2u;
    req.rollback = e->rollback ? e->rollback : 8u;
    if (e->relay_mode) {
        req.mode = KR_ONLINE_RELAY;
        req.relay_host = 0;
        req.room = e->room_code;
        snprintf(req.addr, sizeof req.addr, "%s", ui.server_addr);
    } else {
        req.mode = KR_ONLINE_JOIN;
        snprintf(req.addr, sizeof req.addr, "%s:%u", e->host_ip, (unsigned)(e->direct_port ? e->direct_port : 7845u));
    }
    snprintf(ui.status, sizeof ui.status, "CONNECTING TO %s...", e->room_name);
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

static char *active_text_field(size_t *cap, int *digits_only) {
    *digits_only = 0;
    if (ui.tab == TAB_LOBBIES && ui.focus == 0) {
        *cap = sizeof ui.server_addr;
        return ui.server_addr;
    }
    if (ui.tab == TAB_CREATE) {
        if (ui.focus == 0) { *cap = sizeof ui.room_name; return ui.room_name; }
        if (ui.focus == 2) {
            *digits_only = 1;
            if (ui.create_relay) { *cap = sizeof ui.room_code_str; return ui.room_code_str; }
            *cap = sizeof ui.host_port_str;
            return ui.host_port_str;
        }
    }
    if (ui.tab == TAB_DIRECT) {
        if (ui.focus == 1) {
            if (ui.join_via_relay) {
                *digits_only = 1;
                *cap = sizeof ui.join_code;
                return ui.join_code;
            }
            *cap = sizeof ui.join_addr;
            return ui.join_addr;
        }
        if (ui.focus == 2 && ui.join_via_relay) {
            *cap = sizeof ui.server_addr;
            return ui.server_addr;
        }
    }
    *cap = 0;
    return NULL;
}

static int tab_max_focus(int tab) {
    if (kr_overlay_is_online()) return 1;
    if (tab == TAB_LOBBIES) return 2;  /* 0=Server addr, 1=Room list, 2=Refresh */
    if (tab == TAB_CREATE)  return 5;  /* 0=Name, 1=Mode, 2=Port/Code, 3=Delay, 4=Rollback, 5=Host Btn */
    return 4;                          /* 0=Mode, 1=Addr/Code, 2=Server(if relay)/noop, 3=Rollback, 4=Join Btn */
}

int mkg_online_is_modal(void) {
    return ui.open;
}

int mkg_online_event(const kr_overlay_event *ev) {
    if (!ui.open || !ev) return 0;
    if (ev->type == KR_EV_TEXT) {
        size_t cap = 0;
        int digits = 0;
        char *buf = active_text_field(&cap, &digits);
        if (buf && cap > 1) {
            size_t len = strlen(buf);
            for (const char *p = ev->text; *p && len + 1 < cap; p++) {
                unsigned char ch = (unsigned char)*p;
                if (ch < 32 || ch >= 127) continue;
                if (digits && !isdigit(ch)) continue;
                buf[len++] = (char)toupper(ch);
            }
            buf[len] = 0;
        }
        return 1;
    }
    if (ev->type == KR_EV_MOUSE_DOWN && ev->mouse_btn == 1) {
        float mx = ev->mouse_x, my = ev->mouse_y;
        /* Tab clicks (y=88..116, 3 tabs across x=68..572) */
        if (!kr_overlay_is_online() && my >= 86.0f && my <= 118.0f && mx >= 68.0f && mx <= 572.0f) {
            int t = (int)((mx - 68.0f) / 168.0f);
            if (t >= 0 && t < 3) { ui.tab = t; ui.focus = 0; }
            return 1;
        }
        /* Close button [ESC] top-right of panel (x=518..572, y=48..72) */
        if (mx >= 514.0f && mx <= 576.0f && my >= 44.0f && my <= 74.0f) {
            ui.open = 0;
            return 1;
        }
        if (kr_overlay_is_online()) {
            if (my >= 240.0f && my <= 278.0f) kr_overlay_leave_online();
            else if (my >= 290.0f && my <= 326.0f) ui.open = 0;
            return 1;
        }
        if (ui.tab == TAB_LOBBIES) {
            if (my >= 132.0f && my <= 160.0f) { ui.focus = 0; return 1; }
            if (my >= 190.0f && my <= 350.0f && ui.room_count > 0) {
                int idx = (int)((my - 190.0f) / 26.0f);
                if (idx >= 0 && idx < (int)ui.room_count) {
                    if (ui.lobby_sel == idx && ui.focus == 1) launch_from_lobby(&ui.rooms[idx]);
                    else { ui.focus = 1; ui.lobby_sel = idx; }
                }
                return 1;
            }
            if (my >= 364.0f && my <= 398.0f) {
                if (mx < 320.0f) { ui.room_count = 0; lobby_probe(); snprintf(ui.status, sizeof ui.status, "REFRESHED LOBBY LIST"); }
                else if (ui.room_count > 0) launch_from_lobby(&ui.rooms[ui.lobby_sel]);
                return 1;
            }
        } else if (ui.tab == TAB_CREATE) {
            if (my >= 352.0f && my <= 392.0f) { launch_create_lobby(); return 1; }
            int row = (int)((my - 134.0f) / 38.0f);
            if (row >= 0 && row <= 4) {
                ui.focus = row;
                if (row == 1) ui.create_relay = !ui.create_relay;
                return 1;
            }
        } else if (ui.tab == TAB_DIRECT) {
            if (my >= 342.0f && my <= 382.0f) { launch_direct_join(); return 1; }
            int row = (int)((my - 140.0f) / 42.0f);
            if (row >= 0 && row <= 3) {
                ui.focus = row;
                if (row == 0) ui.join_via_relay = !ui.join_via_relay;
                return 1;
            }
        }
        return 1;
    }
    if (ev->type == KR_EV_KEY_DOWN || ev->type == KR_EV_PAD_BTN) {
        unsigned k = ev->key;
        if (k == KR_OVK_BACK) {
            ui.open = 0;
            return 1;
        }
        if (k == KR_OVK_BACKSPACE) {
            size_t cap = 0;
            int digits = 0;
            char *buf = active_text_field(&cap, &digits);
            if (buf && buf[0]) buf[strlen(buf) - 1] = 0;
            return 1;
        }
        if (k == KR_OVK_TAB && !kr_overlay_is_online()) {
            ui.tab = (ui.tab + 1) % 3;
            ui.focus = 0;
            return 1;
        }
        if (k == KR_OVK_F5 && ui.tab == TAB_LOBBIES) {
            ui.room_count = 0;
            lobby_probe();
            snprintf(ui.status, sizeof ui.status, "REFRESHED LOBBY LIST");
            return 1;
        }
        int maxf = tab_max_focus(ui.tab);
        if (k == KR_OVK_UP) {
            if (ui.tab == TAB_LOBBIES && ui.focus == 1 && ui.lobby_sel > 0) {
                ui.lobby_sel--;
            } else {
                ui.focus = (ui.focus > 0) ? ui.focus - 1 : maxf;
            }
            return 1;
        }
        if (k == KR_OVK_DOWN) {
            if (ui.tab == TAB_LOBBIES && ui.focus == 1 && ui.lobby_sel + 1 < (int)ui.room_count) {
                ui.lobby_sel++;
            } else {
                ui.focus = (ui.focus < maxf) ? ui.focus + 1 : 0;
            }
            return 1;
        }
        if (k == KR_OVK_LEFT || k == KR_OVK_RIGHT) {
            int dir = (k == KR_OVK_RIGHT) ? 1 : -1;
            if (kr_overlay_is_online()) return 1;
            if (ui.tab == TAB_CREATE && ui.focus == 1) { ui.create_relay = !ui.create_relay; return 1; }
            if (ui.tab == TAB_CREATE && ui.focus == 3) {
                ui.delay += dir;
                if (ui.delay < 1) ui.delay = 1;
                if (ui.delay > 12) ui.delay = 12;
                return 1;
            }
            if (ui.tab == TAB_CREATE && ui.focus == 4) {
                ui.rollback += dir;
                if (ui.rollback < 0) ui.rollback = 0;
                if (ui.rollback > 16) ui.rollback = 16;
                return 1;
            }
            if (ui.tab == TAB_DIRECT && ui.focus == 0) { ui.join_via_relay = !ui.join_via_relay; return 1; }
            if (ui.tab == TAB_DIRECT && ui.focus == 3) {
                ui.join_rollback += dir;
                if (ui.join_rollback < 0) ui.join_rollback = 0;
                if (ui.join_rollback > 16) ui.join_rollback = 16;
                return 1;
            }
            /* Otherwise Left/Right switches tabs cleanly when not on a slider */
            ui.tab = (ui.tab + (dir > 0 ? 1 : 2)) % 3;
            ui.focus = 0;
            return 1;
        }
        if (k == KR_OVK_CONFIRM) {
            if (kr_overlay_is_online()) {
                if (ui.focus == 0) kr_overlay_leave_online();
                else ui.open = 0;
                return 1;
            }
            if (ui.tab == TAB_LOBBIES) {
                if (ui.focus == 1 && ui.room_count > 0) launch_from_lobby(&ui.rooms[ui.lobby_sel]);
                else {
                    ui.room_count = 0;
                    lobby_probe();
                    snprintf(ui.status, sizeof ui.status, "REFRESHING LAN & SERVER LOBBIES...");
                }
            } else if (ui.tab == TAB_CREATE) {
                if (ui.focus == 1) ui.create_relay = !ui.create_relay;
                else launch_create_lobby();
            } else if (ui.tab == TAB_DIRECT) {
                if (ui.focus == 0) ui.join_via_relay = !ui.join_via_relay;
                else launch_direct_join();
            }
            return 1;
        }
    }
    return 1;
}

static void draw_field(float y, const char *label, const char *val, int focused, int editable) {
    uint32_t bg = focused ? 0x3A1114E8u : 0x16121AE0u;
    uint32_t bd = focused ? 0xE5B53BFFu : 0x5C4838CCu;
    kr_overlay_rect(76.0f, y, 488.0f, 28.0f, bg);
    kr_overlay_frame(76.0f, y, 488.0f, 28.0f, focused ? 2.0f : 1.0f, bd);
    kr_overlay_text(88.0f, y + 8.0f, 1.5f, 0xD8C290FFu, label);
    char disp[96];
    if (focused && editable && ((ui.tick / 20u) & 1u))
        snprintf(disp, sizeof disp, "%s_", val);
    else
        snprintf(disp, sizeof disp, "%s", val);
    kr_overlay_text(276.0f, y + 8.0f, 1.5f, focused ? 0xFFFFFFFFu : 0xDCDCDCFFu, disp);
}

static void draw_button(float x, float y, float w, float h, const char *label, int focused) {
    uint32_t bg = focused ? 0x9C1A1AFFu : 0x3B1418F0u;
    uint32_t bd = focused ? 0xFFD24CFFu : 0xA83232FFu;
    kr_overlay_rect(x, y, w, h, bg);
    kr_overlay_frame(x, y, w, h, focused ? 2.5f : 1.5f, bd);
    kr_overlay_text_centered(x + w * 0.5f, y + (h - 12.0f) * 0.5f, 1.6f,
                             focused ? 0xFFF2C0FFu : 0xE8D8B8FFu, label);
}

void mkg_online_draw(void) {
    /* Subtle top-right ping pill whenever playing an online rollback match. */
    if (kr_overlay_is_online() && !ui.open) {
        char pill[64];
        unsigned rtt = kr_overlay_net_rtt();
        unsigned port = kr_overlay_net_port();
        if (rtt) snprintf(pill, sizeof pill, "ONLINE P%u %uMS", port + 1u, rtt);
        else     snprintf(pill, sizeof pill, "ONLINE P%u SYNC", port + 1u);
        kr_overlay_rect(476.0f, 8.0f, 156.0f, 22.0f, 0x10080CC8u);
        kr_overlay_frame(476.0f, 8.0f, 156.0f, 22.0f, 1.5f, 0xD4A238DDu);
        kr_overlay_text_centered(554.0f, 13.0f, 1.3f, 0xFFE28AFFu, pill);
        return;
    }
    if (!ui.open) return;

    ui.tick++;
    if (!kr_overlay_is_online() && ui.tab == TAB_LOBBIES) lobby_poll();

    /* Dim backdrop + MK Gold obsidian/crimson/gold modal frame */
    kr_overlay_rect(-120.0f, 0.0f, 880.0f, 480.0f, 0x050308B8u);
    kr_overlay_rect(56.0f, 34.0f, 528.0f, 412.0f, 0x120B12F2u);
    kr_overlay_frame(56.0f, 34.0f, 528.0f, 412.0f, 3.0f, 0xB82020FFu);
    kr_overlay_frame(60.0f, 38.0f, 520.0f, 404.0f, 1.0f, 0xD9A83EFFu);

    /* Header bar */
    kr_overlay_rect(61.0f, 39.0f, 518.0f, 40.0f, 0x260A0EF5u);
    kr_overlay_text(76.0f, 50.0f, 2.2f, 0xFFD04CFFu, "ONLINE KOMBAT LOBBIES");
    kr_overlay_rect(516.0f, 47.0f, 54.0f, 24.0f, 0x3D1216FFu);
    kr_overlay_frame(516.0f, 47.0f, 54.0f, 24.0f, 1.0f, 0xC89638FFu);
    kr_overlay_text_centered(543.0f, 54.0f, 1.3f, 0xF0E0C0FFu, "ESC");

    if (kr_overlay_is_online()) {
        kr_overlay_text_centered(320.0f, 134.0f, 2.0f, 0xFFE080FFu, "ONLINE SESSION ACTIVE");
        kr_overlay_text_centered(320.0f, 172.0f, 1.5f, 0xE8E8E8FFu, kr_overlay_net_status());
        char stats[64];
        snprintf(stats, sizeof stats, "LOCAL SLOT: PLAYER %u   RTT: %u MS",
                 kr_overlay_net_port() + 1u, kr_overlay_net_rtt());
        kr_overlay_text_centered(320.0f, 202.0f, 1.4f, 0xA8D8A8FFu, stats);
        draw_button(180.0f, 244.0f, 280.0f, 34.0f, "DISCONNECT / OFFLINE", ui.focus == 0);
        draw_button(180.0f, 292.0f, 280.0f, 34.0f, "RESUME MATCH", ui.focus == 1);
        kr_overlay_text_centered(320.0f, 418.0f, 1.2f, 0xB8A890FFu, "ENTER/A: SELECT   ESC/B: BACK");
        return;
    }

    /* 3 Tabs: LOBBIES | CREATE LOBBY | DIRECT JOIN */
    static const char *const tab_names[3] = {"LOBBIES", "CREATE LOBBY", "DIRECT JOIN"};
    for (int t = 0; t < 3; t++) {
        float tx = 68.0f + (float)t * 168.0f;
        int act = (ui.tab == t);
        kr_overlay_rect(tx, 86.0f, 164.0f, 28.0f, act ? 0x84161AFFu : 0x1D131CE8u);
        kr_overlay_frame(tx, 86.0f, 164.0f, 28.0f, act ? 2.0f : 1.0f, act ? 0xFFD04CFFu : 0x5A3A3AFFu);
        kr_overlay_text_centered(tx + 82.0f, 95.0f, 1.4f, act ? 0xFFF4C8FFu : 0xB0A098FFu, tab_names[t]);
    }

    if (ui.tab == TAB_LOBBIES) {
        draw_field(126.0f, "LOBBY SERVER:", ui.server_addr, ui.focus == 0, 1);

        /* Room list table */
        kr_overlay_rect(76.0f, 164.0f, 488.0f, 22.0f, 0x2A1014F0u);
        kr_overlay_text(86.0f, 170.0f, 1.25f, 0xE8C068FFu, "ROOM NAME");
        kr_overlay_text(276.0f, 170.0f, 1.25f, 0xE8C068FFu, "MODE");
        kr_overlay_text(354.0f, 170.0f, 1.25f, 0xE8C068FFu, "CODE");
        kr_overlay_text(424.0f, 170.0f, 1.25f, 0xE8C068FFu, "D/RB");
        kr_overlay_text(494.0f, 170.0f, 1.25f, 0xE8C068FFu, "PLRS");

        kr_overlay_rect(76.0f, 186.0f, 488.0f, 166.0f, 0x0C0910E8u);
        kr_overlay_frame(76.0f, 186.0f, 488.0f, 166.0f, ui.focus == 1 ? 2.0f : 1.0f,
                         ui.focus == 1 ? 0xFFD04CFFu : 0x4E3838CCu);

        if (ui.room_count == 0) {
            kr_overlay_text_centered(320.0f, 242.0f, 1.5f, 0x9C9288FFu, "NO OPEN LOBBIES FOUND YET");
            kr_overlay_text_centered(320.0f, 268.0f, 1.25f, 0x807670FFu,
                                     "CREATE A LOBBY, START TOOLS/LOBBY_SERVER.PY,");
            kr_overlay_text_centered(320.0f, 286.0f, 1.25f, 0x807670FFu,
                                     "OR USE DIRECT JOIN FOR IP:PORT ROLLBACK");
        } else {
            unsigned shown = ui.room_count > 6u ? 6u : ui.room_count;
            for (unsigned i = 0; i < shown; i++) {
                const lobby_entry *r = &ui.rooms[i];
                float ry = 190.0f + (float)i * 26.0f;
                int sel = (ui.focus == 1 && ui.lobby_sel == (int)i);
                if (sel) kr_overlay_rect(79.0f, ry, 482.0f, 24.0f, 0x7A161AE8u);
                else if (i & 1u) kr_overlay_rect(79.0f, ry, 482.0f, 24.0f, 0x16101AC0u);
                uint32_t col = sel ? 0xFFF4C8FFu : 0xDCDCDCFFu;
                char tmp[32];
                snprintf(tmp, sizeof tmp, "%.18s", r->room_name);
                kr_overlay_text(86.0f, ry + 7.0f, 1.3f, col, tmp);
                kr_overlay_text(276.0f, ry + 7.0f, 1.3f, r->relay_mode ? 0x88D8FFFFu : 0x98F098FFu,
                                r->relay_mode ? "RELAY" : (r->is_lan ? "LAN" : "P2P"));
                snprintf(tmp, sizeof tmp, "%04u", (unsigned)r->room_code);
                kr_overlay_text(354.0f, ry + 7.0f, 1.3f, col, tmp);
                snprintf(tmp, sizeof tmp, "%u/%u", (unsigned)r->delay, (unsigned)r->rollback);
                kr_overlay_text(424.0f, ry + 7.0f, 1.3f, col, tmp);
                snprintf(tmp, sizeof tmp, "%u/2", (unsigned)r->players);
                kr_overlay_text(498.0f, ry + 7.0f, 1.3f, col, tmp);
            }
        }
        draw_button(76.0f, 362.0f, 232.0f, 32.0f, "REFRESH [F5]", ui.focus == 2);
        draw_button(332.0f, 362.0f, 232.0f, 32.0f, "JOIN SELECTED", ui.focus == 1 && ui.room_count > 0);
    } else if (ui.tab == TAB_CREATE) {
        char buf[48];
        draw_field(132.0f, "ROOM NAME:", ui.room_name, ui.focus == 0, 1);
        draw_field(170.0f, "CONNECTION:",
                   ui.create_relay ? "< RELAY SERVER (NAT) >" : "< DIRECT / LAN P2P >", ui.focus == 1, 0);
        draw_field(208.0f, ui.create_relay ? "ROOM CODE:" : "HOST UDP PORT:",
                   ui.create_relay ? ui.room_code_str : ui.host_port_str, ui.focus == 2, 1);
        snprintf(buf, sizeof buf, "< %d FRAMES >", ui.delay);
        draw_field(246.0f, "INPUT DELAY:", buf, ui.focus == 3, 0);
        snprintf(buf, sizeof buf, "< %d FRAMES >", ui.rollback);
        draw_field(284.0f, "ROLLBACK WINDOW:", buf, ui.focus == 4, 0);
        draw_button(140.0f, 344.0f, 360.0f, 38.0f, "CREATE & HOST 2P MATCH", ui.focus == 5);
    } else {
        char buf[48];
        draw_field(138.0f, "JOIN MODE:",
                   ui.join_via_relay ? "< RELAY ROOM CODE >" : "< DIRECT IP:PORT >", ui.focus == 0, 0);
        draw_field(180.0f, ui.join_via_relay ? "ROOM CODE:" : "HOST IP:PORT:",
                   ui.join_via_relay ? ui.join_code : ui.join_addr, ui.focus == 1, 1);
        draw_field(222.0f, "RELAY SERVER:", ui.server_addr, ui.focus == 2, ui.join_via_relay);
        snprintf(buf, sizeof buf, "< %d FRAMES >", ui.join_rollback);
        draw_field(264.0f, "ROLLBACK WINDOW:", buf, ui.focus == 3, 0);
        draw_button(140.0f, 338.0f, 360.0f, 38.0f, "JOIN 2P ROLLBACK MATCH", ui.focus == 4);
    }

    /* Footer status & controls hint */
    kr_overlay_rect(61.0f, 404.0f, 518.0f, 37.0f, 0x1D0A0EE8u);
    kr_overlay_text_centered(320.0f, 410.0f, 1.2f, 0xF0C878FFu, ui.status);
    kr_overlay_text_centered(320.0f, 426.0f, 1.1f, 0x9C9084FFu,
                             "TAB: SWITCH TAB   ARROWS: NAVIGATE   TYPE TO EDIT   ENTER/A: GO   ESC: CLOSE");
}

/* ---- Native Main Menu Overrides (0x8C158EE0, 0x8C159040, 0x8C1590E0, 0x8C159160) ------------------ */

/* 0x8C158EE0: MainMenu_Init — builds 7 menu bars + 7 labels (with ONLINE under TOURNAMENT) + 4 footers. */
void mkg_menu_init(kr_ctx *c) {
    mkg_enhancements_ensure_registered();
    if (kr_overlay_classic_mode()) {
        f_8c158ee0(c);
        return;
    }

    /* Write "ONLINE\0" into unused 4-byte-aligned low RAM 0x8C00EE00. */
    static const char online_lbl[] = "ONLINE";
    for (uint32_t i = 0; i < sizeof online_lbl; i++)
        kr_write8(c, RAM_ONLINE_STR + i, (uint8_t)online_lbl[i]);
    kr_write8(c, RAM_ONLINE_STR + 7u, 0u);

    /* 1. Create the 7 dark translucent menu bars (indices 0..6). */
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
    uint32_t menu_obj = decode_handle(kr_read32(c, RAM_MENU_OBJ_H));
    (void)menu_obj;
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
