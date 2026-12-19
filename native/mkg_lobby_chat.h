/* Private to mkg_menu_online.c. Public lobby chat runs on a separate connected
 * UDP socket while the page is open. No guest RAM or rollback state is used.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_LOBBY_CHAT_H
#define MKG_LOBBY_CHAT_H

enum {
    CHAT_POLL = 5, CHAT_POST = 6, CHAT_HISTORY = 7, CHAT_ACK = 8,
    CHAT_NAME_LEN = 12, CHAT_TEXT_LEN = 60, CHAT_LIMIT = 8,
    CHAT_HEADER = 12, CHAT_ENTRY = CHAT_NAME_LEN + CHAT_TEXT_LEN,
    CHAT_PACKET = CHAT_HEADER + CHAT_LIMIT * CHAT_ENTRY
};

typedef struct {
    char name[CHAT_NAME_LEN + 1], text[CHAT_TEXT_LEN + 1];
} chat_line;

static struct {
    mkg_sock_t sock;
    uint32_t serial, poll_id, post_id;
    uint64_t opened, polled, received, posted, notice_until;
    const char *notice;
    unsigned count;
    int earlier;
    chat_line lines[CHAT_LIMIT], input, pending;
    char server[sizeof ui.server_addr];
} chat = {.sock = MKG_NO_SOCK};

static void chat_close(void) {
    if (chat.sock != MKG_NO_SOCK) mkg_close_sock(chat.sock);
    chat.sock = MKG_NO_SOCK;
    chat.poll_id = chat.post_id = 0;
    chat.notice = NULL;
    chat.count = chat.earlier = 0;
    chat.polled = chat.received = 0;
}

static void chat_open(void) {
    chat_close();
    chat.opened = mkg_now_ms();
    if (!chat.serial) chat.serial = (uint32_t)chat.opened;
    if (strcmp(chat.server, ui.server_addr)) {
        chat.input.text[0] = 0; /* Never carry a draft to another directory. */
        snprintf(chat.server, sizeof chat.server, "%s", ui.server_addr);
    }
    lobby_sockets_init();
    struct sockaddr_in server;
    if (!ui.net_ready) return;
    chat.sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (chat.sock == MKG_NO_SOCK) return;
    if (!parse_host_port(chat.server, MKLB_PORT_SERVER, &server)) {
        chat_close();
        return;
    }
#ifdef _WIN32
    u_long nb = 1;
    int error = ioctlsocket(chat.sock, FIONBIO, &nb);
#else
    int flags = fcntl(chat.sock, F_GETFL, 0);
    int error = flags < 0 || fcntl(chat.sock, F_SETFL, flags | O_NONBLOCK) < 0;
#endif
    if (error || connect(chat.sock, (struct sockaddr *)&server, sizeof server)) chat_close();
}

static void chat_notice(const char *msg, uint64_t now) {
    chat.notice = msg;
    chat.notice_until = now + 2200;
}

static uint32_t chat_request(int type) {
    uint8_t buf[CHAT_PACKET] = {'M','K','L','B',0,0,1,0};
    int size = CHAT_PACKET; /* A poll is as large as its largest possible reply. */
    if (!++chat.serial) ++chat.serial;
    buf[4] = (uint8_t)type;
    put32le(buf + 8, chat.serial);
    if (type == CHAT_POST) {
        size = CHAT_HEADER + CHAT_ENTRY;
        memcpy(buf + CHAT_HEADER, chat.input.name, strlen(chat.input.name));
        memcpy(buf + CHAT_HEADER + CHAT_NAME_LEN, chat.input.text, strlen(chat.input.text));
    }
    return send(chat.sock, (const char *)buf, size, 0) == size ? chat.serial : 0;
}

static int chat_ready(uint64_t now) {
    return chat.received && now - chat.received < 5000;
}

static void chat_submit(void) {
    uint64_t now = mkg_now_ms();
    if (chat.post_id) return;
    if (!chat_ready(now)) { chat_notice("CHAT NOT CONNECTED", now); return; }
    if (!chat.input.text[strspn(chat.input.text, " ")]) { chat_notice("ENTER A MESSAGE", now); return; }
    chat.post_id = chat_request(CHAT_POST);
    if (!chat.post_id) { chat_notice("COULD NOT SEND", now); return; }
    chat.posted = now;
    chat.pending = chat.input;
    chat.notice = NULL;
}

static int chat_read_field(char *out, const uint8_t *src, unsigned width) {
    unsigned n = 0;
    while (n < width && src[n]) {
        if (src[n] < 32 || src[n] > 126) return 0;
        out[n] = (char)src[n];
        n++;
    }
    out[n] = 0;
    return n != 0;
}

static void chat_receive(const uint8_t *buf, int size, uint64_t now) {
    if (size < CHAT_HEADER || memcmp(buf, "MKLB", 4) || get16le(buf + 6) != 1) return;
    uint32_t id = get32le(buf + 8);
    if (!id) return;
    unsigned param = buf[5];
    if (buf[4] == CHAT_ACK && id == chat.post_id && size == CHAT_HEADER && param <= 2) {
        chat.post_id = 0;
        if (param) chat_notice(param == 2 ? "SLOW DOWN" : "CHECK MESSAGE", now);
        else {
            if (!strcmp(chat.input.text, chat.pending.text)) {
                chat.input.text[0] = 0;
                ui.editing_text = 0;
            }
            chat.earlier = 0;
            chat.polled = 0;
            chat.poll_id = 0;
        }
    } else if (buf[4] == CHAT_HISTORY && id == chat.poll_id && param <= CHAT_LIMIT &&
               (unsigned)size == CHAT_HEADER + param * CHAT_ENTRY) {
        chat_line lines[CHAT_LIMIT] = {0};
        for (unsigned i = 0; i < param; i++) {
            const uint8_t *p = buf + CHAT_HEADER + i * CHAT_ENTRY;
            if (!chat_read_field(lines[i].name, p, CHAT_NAME_LEN) ||
                !chat_read_field(lines[i].text, p + CHAT_NAME_LEN, CHAT_TEXT_LEN)) return;
        }
        memcpy(chat.lines, lines, sizeof lines);
        chat.count = param;
        if (param <= 4) chat.earlier = 0;
        chat.received = now;
        chat.poll_id = 0;
    }
}

static void chat_tick(void) {
    if (chat.sock == MKG_NO_SOCK) return;
    uint64_t now = mkg_now_ms();
    for (int i = 0; i < 8; i++) {
        uint8_t buf[CHAT_PACKET + 1];
        int got = (int)recv(chat.sock, (char *)buf, sizeof buf, 0);
        if (got < 0) break;
        chat_receive(buf, got, now);
    }
    if (!chat.polled || now - chat.polled >= (chat.poll_id ? 2200u : 1000u)) {
        chat.poll_id = chat_request(CHAT_POLL);
        chat.polled = now;
    }
    if (chat.post_id && now - chat.posted >= 3000) {
        chat.post_id = 0;
        chat_notice("DELIVERY UNCONFIRMED", now);
    }
}

static const char *chat_status(uint64_t now) {
    if (chat.notice && now < chat.notice_until) return chat.notice;
    if (chat.post_id) return "SENDING...";
    if (chat_ready(now)) return "PUBLIC LOBBY";
    if (chat.sock != MKG_NO_SOCK && now - chat.opened < 4000) return "CONNECTING...";
    return "CHAT UNAVAILABLE";
}

/* A pad can compose a short greeting or challenge without a keyboard.
 * Left/right never discards a custom draft. */
static void chat_phrase(int dir) {
    static const char *const lines[] = {"", "HELLO!", "ANYONE WANT TO PLAY?", "READY?",
                                        "ONE MOMENT", "REMATCH?", "GOOD GAME!"};
    int length = (int)(sizeof lines / sizeof lines[0]);
    for (int i = 0; i < length; i++) {
        if (strcmp(chat.input.text, lines[i])) continue;
        snprintf(chat.input.text, sizeof chat.input.text, "%s", lines[(i + length + dir) % length]);
        return;
    }
}

#endif
