/* Offline UI regression test. Run with sh tests/test_online.sh.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>

/* No sockets or DNS. Feed one synthetic lobby reply directly to the parser. */
static unsigned char reply[8 + 12 * 64];
static int pending;
static int receive_reply(void *buf, size_t size) {
    if (!pending) return -1;
    assert(size >= sizeof reply);
    memcpy(buf, reply, sizeof reply);
    pending = 0;
    return sizeof reply;
}
#define socket(...) (-1)
#define recvfrom(fd, buf, len, flags, addr, alen) (memset(addr, 0, *(alen)), receive_reply(buf, len))
#define getaddrinfo(host, svc, hints, res) ((void)(host), (void)(svc), (void)(hints), (void)(res), abort(), -1)
#define sendto(fd, buf, len, flags, addr, alen) ((void)(buf), (void)(addr), abort())
#include "mkg_menu_online.c"

static kr_online_launch_req launched;
static int launches;
int kr_overlay_is_player(void) { return 1; }
int kr_overlay_agent_observer(kr_agent_observer observer) { (void)observer; return 0; }
void kr_overlay_register(void (*draw)(void), int (*event)(const kr_overlay_event *), int (*modal)(void)) {
    (void)draw; (void)event; (void)modal;
}
int kr_overlay_is_online(void) { return 0; }
uint64_t kr_overlay_code_identity(void) { return 42; }
void kr_overlay_leave_online(void) { abort(); }
void kr_overlay_launch_online(const kr_online_launch_req *req) { launched = *req; ++launches; }

static void press(unsigned key) {
    assert(mkg_online_event(&(kr_overlay_event){.type = KR_EV_PAD_BTN, .key = key}));
}
static int selected(void) {
    menu_rows page = page_rows();
    assert(ui.focus >= 0 && ui.focus < page.count);
    return page.row[ui.focus].id;
}
static void click(float x, float y) {
    assert(mkg_online_event(&(kr_overlay_event){.type = KR_EV_MOUSE_DOWN,
           .mouse_btn = 1, .mouse_x = x, .mouse_y = y}));
}
static void click_row(int index) {
    click(320, page_rows().row[index].y + 14);
}
static void open_rooms(void) {
    mkg_online_open();
    assert(selected() == FIND);
    press(KR_OVK_CONFIRM);
    assert(ui.tab == TAB_LOBBIES && selected() == REFRESH);
    assert(ui.srv_sock == -1 && ui.lan_sock == -1);
    memcpy(reply, "MKLB", 4);
    reply[4] = MKLB_ROOM_LIST;
    reply[5] = 12;
    for (unsigned i = 0; i < 12; ++i) {
        unsigned char *p = reply + 8 + i * 64;
        put32le(p, 3000 + i);
        put16le(p + 4, 7000 + i);
        p[6] = i % 2; p[7] = 3; p[8] = 0; p[9] = 1;
        put64le(p + 12, 42);
        strcpy((char *)p + 20, "192.0.2.1");
        snprintf((char *)p + 36, 28, "ROOM %u", i + 1);
    }
    pending = 1;
    lobby_poll_sock(42, 0, mkg_now_ms());
    assert(!pending && ui.room_count == 12);
}
static void lockstep(void) {
    assert(selected() == WINDOW);
    for (int i = 0; i < 18; ++i) press(KR_OVK_LEFT);
    assert(!strcmp(page_rows().row[ui.focus].text, "ROLLBACK  0"));
    press(KR_OVK_DOWN);
}

static void check_browser(void) {
    open_rooms();
    press(KR_OVK_RIGHT);
    assert(ui.pad_hints && selected() == ROOM_BASE + 6);
    press(KR_OVK_DOWN);
    assert(mkg_online_event(&(kr_overlay_event){.type = KR_EV_KEY_DOWN, .key = KR_OVK_F5}));
    assert(!ui.pad_hints && selected() == ROOM_BASE + 7);
    click(516, 124);
    assert(selected() == ROOM_BASE + 1);
    click(575, 124);
    assert(selected() == ROOM_BASE + 7);
    ui.rooms[7].players = 2;
    press(KR_OVK_CONFIRM);
    click(320, BUTTON_Y + 14);
    assert(!launches && ui.open);
    click(322, LIST_Y + 14);
    assert(selected() == ROOM_BASE + 6);
    click(320, BUTTON_Y + 14);
    assert(launches == 1 && !strcmp(launched.addr, "192.0.2.1:7006"));
    launches = 0;

    open_rooms();
    ui.room_count = 8;
    for (int i = 0; i < 5; ++i) press(KR_OVK_DOWN);
    press(KR_OVK_RIGHT);
    assert(selected() == ROOM_BASE + 7); /* short last page */
    press(KR_OVK_DOWN);
    assert(selected() == REFRESH);
    press(KR_OVK_RIGHT);
    assert(selected() == BACK);
    press(KR_OVK_LEFT);
    assert(selected() == REFRESH);
    click(80, BUTTON_Y + 14);
    assert(selected() == REFRESH && ui.room_count == 8);
    click(320, BUTTON_Y + 14);
    assert(!launches);
    click(560, BUTTON_Y + 14);
    assert(ui.tab == TAB_HOME);
    press(KR_OVK_CONFIRM);
    assert(!ui.room_count && selected() == REFRESH);
    press(KR_OVK_UP);
    assert(selected() == SHORTCUTS);
    pending = 1;
    ui.srv_sock = 42; /* use the receive stub to fill an initially empty list */
    ui.last_probe_ms = mkg_now_ms();
    lobby_poll();
    ui.srv_sock = MKG_NO_SOCK;
    assert(!pending && ui.room_count == 12 && selected() == SHORTCUTS);
    press(KR_OVK_RIGHT);
    press(KR_OVK_CONFIRM);
    assert(ui.tab == TAB_CREATE);
    press(KR_OVK_F5);
    click(LIST_X + 2 * TAB_W + 20, TAB_Y + 8);
    assert(ui.tab == TAB_DIRECT);
    press(KR_OVK_F5);
    click(LIST_X + 3 * TAB_W + 20, TAB_Y + 8);
    assert(ui.tab == TAB_CHAT && !launches);
    press(KR_OVK_BACK);
}

static void check_chat(void) {
    mkg_online_open();
    click_row(3);
    assert(ui.tab == TAB_CHAT && selected() == MESSAGE);
    assert(chat.sock == MKG_NO_SOCK && !chat.count);
    press(KR_OVK_RIGHT);
    assert(!strcmp(chat.input.text, "HELLO!"));
    press(KR_OVK_LEFT);
    assert(!*chat.input.text);
    assert(mkg_online_event(&(kr_overlay_event){.type = KR_EV_TEXT, .text = "ready?\n"}));
    press(KR_OVK_RIGHT);
    press(KR_OVK_CONFIRM);
    assert(!chat.post_id && !strcmp(chat.input.text, "READY?"));

    /* Ignore late replies and truncated snapshots. Keep custom drafts, even
     * if a previous send is acknowledged while the player is typing. */
    uint8_t pkt[CHAT_PACKET] = {'M','K','L','B',CHAT_HISTORY,8,1,0};
    for (int i = 0; i < CHAT_LIMIT; i++) {
        uint8_t *entry = pkt + CHAT_HEADER + i * CHAT_ENTRY;
        memset(entry, 'A' + i, CHAT_ENTRY);
    }
    uint64_t now = mkg_now_ms();
    chat.poll_id = 2;
    put32le(pkt + 8, 1);
    chat_receive(pkt, sizeof pkt, now);
    assert(!chat.count);
    put32le(pkt + 8, 2);
    chat_receive(pkt, sizeof pkt - 1, now);
    assert(!chat.count);
    chat_receive(pkt, sizeof pkt, now);
    assert(chat_ready(now) && !chat_ready(now + 5001));
    assert(chat.count == 8 && strlen(chat.lines[7].text) == 60 && chat.lines[7].name[0] == 'H');
    press(KR_OVK_UP);
    press(KR_OVK_UP);
    press(KR_OVK_LEFT);
    assert(selected() == HISTORY && chat.earlier);
    chat.post_id = 3;
    pkt[4] = CHAT_ACK;
    pkt[5] = 0;
    put32le(pkt + 8, 3);
    chat_receive(pkt, CHAT_HEADER, now);
    assert(!chat.post_id && !chat.earlier && !strcmp(chat.input.text, "READY?"));
    chat.post_id = 4;
    chat.pending = chat.input;
    put32le(pkt + 8, 4);
    chat_receive(pkt, CHAT_HEADER, now);
    assert(!*chat.input.text);
    press(KR_OVK_BACK);
    assert(selected() == CHAT && !chat.count);
    strcpy(chat.input.text, "DRAFT");
    strcpy(ui.server_addr, "127.0.0.1:7848");
    press(KR_OVK_CONFIRM);
    assert(!*chat.input.text);
    press(KR_OVK_TAB);
    assert(ui.tab == TAB_LOBBIES && selected() == REFRESH);
    assert(launches == 5);
}

int main(void) {
    /* The player starts rollback before the first guest menu callback. */
    kr_ctx c = {.resume = 1};
    assert(kr_state_ring(8 + 4));
    assert(kr_state_checkpoint(&c, 2246));
    mkg_enhancements_ensure_registered();
    menu_sel = 4;
    assert(kr_state_checkpoint(&c, 2247));
    assert(kr_state_rewind(&c, 2246) && menu_sel == 0);
    kr_state_ring(0);
    assert(!unsetenv("KR_LOBBY_SERVER"));
    check_browser();
    open_rooms();
    for (int i = 0; i < 12; ++i) {
        assert(selected() == ROOM_BASE + i);
        assert(ui.focus == i % 6);
        press(KR_OVK_DOWN);
    }
    assert(selected() == REFRESH);
    press(KR_OVK_UP);
    for (int i = 11; i > 0; --i) {
        assert(selected() == ROOM_BASE + i);
        press(KR_OVK_UP);
    }
    assert(selected() == ROOM_BASE);
    press(KR_OVK_UP); assert(selected() == SHORTCUTS);
    press(KR_OVK_UP); assert(selected() == BACK);
    press(KR_OVK_UP); assert(selected() == REFRESH);
    press(KR_OVK_UP); assert(selected() == ROOM_BASE + 11);
    press(KR_OVK_DOWN); assert(selected() == REFRESH);
    press(KR_OVK_DOWN); assert(selected() == BACK);
    press(KR_OVK_DOWN); assert(selected() == SHORTCUTS);
    press(KR_OVK_DOWN); assert(selected() == ROOM_BASE);
    for (int i = 0; i < 6; ++i) press(KR_OVK_DOWN);
    click_row(5);
    assert(selected() == ROOM_BASE + 11 && !launches);
    click_row(5);
    assert(launches == 1 && launched.mode == KR_ONLINE_RELAY && launched.room == 3011);
    assert(!launched.relay_host && launched.delay == 3 && !launched.rollback);
    open_rooms();
    for (int i = 0; i < 6; ++i) press(KR_OVK_DOWN);
    press(KR_OVK_CONFIRM);
    assert(launches == 2 && launched.mode == KR_ONLINE_JOIN && !launched.rollback);
    assert(!strcmp(launched.addr, "192.0.2.1:7006"));

    mkg_online_open();
    click_row(1);
    assert(ui.tab == TAB_CREATE && page_rows().row[2].id == PORT);
    press(KR_OVK_DOWN);
    press(KR_OVK_RIGHT);
    assert(page_rows().row[2].id == CODE);
    press(KR_OVK_LEFT);
    assert(page_rows().row[2].id == PORT);
    for (int i = 0; i < 3; ++i) press(KR_OVK_DOWN);
    lockstep();
    assert(selected() == HOST);
    press(KR_OVK_CONFIRM);
    assert(launches == 3 && launched.mode == KR_ONLINE_HOST && launched.port == 7845 && !launched.rollback);

    mkg_online_open();
    click_row(2);
    assert(ui.tab == TAB_DIRECT && page_rows().row[1].id == ADDRESS);
    press(KR_OVK_CONFIRM);
    assert(page_rows().row[1].id == CODE && page_rows().row[2].id == SERVER);
    for (int i = 0; i < 3; ++i) press(KR_OVK_DOWN);
    lockstep();
    assert(selected() == JOIN);
    press(KR_OVK_CONFIRM);
    assert(launches == 4 && launched.mode == KR_ONLINE_RELAY && !launched.relay_host);
    assert(launched.room == 1999 && !launched.rollback && !ui.open);
    /* A room expiring ahead of the cursor must not silently change whom we join. */
    open_rooms();
    for (int i = 0; i < 7; ++i) press(KR_OVK_DOWN);
    assert(!strcmp(page_rows().row[ui.focus].text, "ROOM 8"));
    ui.rooms[0].seen_ms -= 16000;
    lobby_poll();
    assert(ui.room_count == 11 && !strcmp(page_rows().row[ui.focus].text, "ROOM 8"));
    press(KR_OVK_CONFIRM);
    assert(launches == 5 && launched.mode == KR_ONLINE_RELAY && launched.room == 3007);
    open_rooms();
    ui.rooms[0].seen_ms -= 16000;
    lobby_poll();
    assert(selected() == REFRESH);
    press(KR_OVK_CONFIRM);
    assert(launches == 5 && ui.open && ui.room_count == 11 && selected() == REFRESH);
    check_chat();
    puts("PASS 12 rooms, paging, shortcuts, refresh, full rooms, expiry, mouse, direct, relay, rollback zero, chat");
}
