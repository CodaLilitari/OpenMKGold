/* Both players run the same C frame function. The only guesses are pad
 * readings. A correction always starts between ticks, never inside a call.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "session.h"
#include "kr_net.h"
#include "kr/kr_state.h"
#include "native_revision.h"
#ifdef MKG_ENHANCED
#include "mkg_enhancements.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { HISTORY = 64, MAX_ROLLBACK = 30, FINGERPRINT = 30 };
static kr_net *net;
static struct mkg_session options;
static kr_online_launch_req restart;
static int pending, replay, error;
static uint64_t rule_revision;
static uint8_t (*offer)(void);
static kr_agent_observer observe;
static FILE *hashes;

struct record {
    uint32_t buttons[2];
    uint64_t digest;
};
static struct record history[HISTORY];
static unsigned confirmed, corrections, repeated;

/* These registration functions are called before main by the enhancements.
 * Only consult settings once the host has processed the command line. */
int kr_overlay_is_player(void) { return 1; }
int kr_overlay_classic_mode(void) { return options.classic; }
int kr_overlay_is_online(void) { return net != NULL; }
unsigned kr_overlay_net_port(void) { return net ? kr_net_port(net) : 0; }
unsigned kr_overlay_net_rtt(void) { return net ? kr_net_rtt(net) : 0; }
const char *kr_overlay_net_status(void) { return net ? kr_net_status(net) : ""; }
uint8_t kr_overlay_net_features(void) { return net ? kr_net_features(net) : 0; }
void kr_overlay_register_net_features(uint64_t revision, uint8_t (*probe)(void)) {
    rule_revision = revision;
    offer = probe;
}
uint64_t kr_overlay_code_identity(void) {
    return MKG_NATIVE_REVISION ^ (options.classic ? UINT64_C(0x434c415353494301) : rule_revision);
}
int kr_overlay_agent_observer(kr_agent_observer callback) {
    observe = callback;
    return options.agent;
}
void mkg_observe(kr_ctx *game, char *out, unsigned size) {
    if (!size) return;
    if (observe) observe(game, out, size);
    else snprintf(out, size, "null");
}
void kr_overlay_launch_online(const kr_online_launch_req *req) {
    if (req && !options.agent && !net) {
        pending = 1;
        restart = *req;
    }
}
void kr_overlay_leave_online(void) {
    if (net) {
        pending = 1;
        restart = (kr_online_launch_req){0};
    }
}
int mkg_restart(kr_online_launch_req *req) {
    if (pending) *req = restart;
    return pending;
}
int mkg_replaying(void) { return replay; }
int mkg_ahead(void) { return net && kr_net_ahead(net, mkg_frame_number()) > 1.0; }

static int connection_error(void) {
    fprintf(stderr, "OpenMKGold online: %s\n", kr_net_status(net));
    if (kr_net_desync(net))
        fprintf(stderr, "Different game states at frame %llu\n", (unsigned long long)kr_net_desync(net));
    error = 1;
    return 0;
}

static int poll(unsigned ms) {
    if (ms && options.pump && !options.pump()) return 0;
    if (kr_net_poll(net, ms) && !kr_net_desync(net)) return 1;
    return connection_error();
}

int mkg_connect(const struct mkg_session *settings) {
    options = *settings;
#ifndef MKG_ENHANCED
    options.classic = 1;
#else
    mkg_enhancements_ensure_registered();
#endif
    if (options.hashes) {
        hashes = fopen(options.hashes, "w");
        if (!hashes) { perror(options.hashes); return 0; }
    }
    const kr_online_launch_req *room = &options.room;
    if (!room->mode) return 1;
    if (options.agent || room->rollback > MAX_ROLLBACK) return 0;
    /* Saved configuration and cards are local to one computer. */
#ifdef _WIN32
    if (_putenv_s("KR_MAPLE_MEMORY", "")) return 0;
#else
    if (unsetenv("KR_MAPLE_MEMORY")) return 0;
#endif
    char why[256] = {0};
    uint64_t version = kr_overlay_code_identity();
    switch (room->mode) {
        case KR_ONLINE_HOST:
            net = kr_net_host(room->addr[0] ? room->addr : NULL, room->port, 2, room->delay,
                              version, why, sizeof why);
            break;
        case KR_ONLINE_JOIN:
            net = kr_net_join(room->addr, version, why, sizeof why);
            break;
        case KR_ONLINE_RELAY:
            net = kr_net_relay(room->addr, room->room, room->relay_host, room->delay,
                               version, why, sizeof why);
            break;
        default: return 0;
    }
    if (!net) { fprintf(stderr, "OpenMKGold online: %s\n", why); return 0; }
    uint8_t features = offer && !options.classic ? offer() : 0;
    kr_net_offer(net, features);
    if (room->mode == KR_ONLINE_HOST)
        fprintf(stderr, "Hosting two players on UDP port %u\n", (unsigned)kr_net_listening(net));
    while (!kr_net_ready(net)) if (!poll(16)) return 0;
    if (kr_net_players(net) != 2) return 0;
    fprintf(stderr, "OpenMKGold online: %s, delay %u rollback %u, features local=%02x shared=%02x\n",
            kr_net_status(net), kr_net_delay(net), room->rollback, features, kr_net_features(net));
    return 1;
}

/* The kit expects a nonzero resume marker. Here there is only one place to
 * resume, namely the top of the next call to mkg_step. Never dispatch it. */
static int checkpoint(const kr_ctx *c, unsigned tick) {
    kr_ctx saved = *c;
    saved.resume = 1;
    return kr_state_checkpoint(&saved, tick);
}
int mkg_session_start(kr_ctx *game) {
    mkg_start(game);
    if (net && options.room.rollback) {
        kr_state_verify_pages(getenv("MKG_VERIFY_PAGES") != NULL);
        if (!kr_state_ring(options.room.rollback + 3) || !checkpoint(game, 0)) {
            fprintf(stderr, "Could not start the native rewind buffer.\n");
            return 0;
        }
    }
    return 1;
}

static void record_hash(unsigned frame, uint64_t digest) {
    if (hashes && fprintf(hashes, "%u %016llx\n", frame, (unsigned long long)digest) < 0) error = 1;
    if (net && !(frame % FINGERPRINT)) kr_net_fingerprint(net, frame, digest);
}
static uint32_t input(unsigned player, unsigned frame) {
    kr_net_pad pad;
    if (!kr_net_reading(net, player, frame, &pad) &&
        !kr_net_reading(net, player, kr_net_known(net, player), &pad))
        mkg_error("input outside retained history", frame);
    return pad.buttons | ((uint32_t)(pad.right >= 64) << 16) | ((uint32_t)(pad.left >= 64) << 17);
}

static int simulate(kr_ctx *game, unsigned frame) {
    struct record *r = &history[frame % HISTORY];
    for (unsigned p = 0; p < 2; p++) {
        r->buttons[p] = input(p, frame);
        mkg_buttons(p, r->buttons[p], 1);
    }
    if (!mkg_step(game) || mkg_frame_number() != frame) return 0;
    if (hashes || !(frame % FINGERPRINT)) r->digest = kr_state_hash(game, KR_STATE_GAME);
    if (options.room.rollback && !checkpoint(game, frame)) return 0;
    return 1;
}

static uint64_t known(void) {
    uint64_t a = kr_net_known(net, 0), b = kr_net_known(net, 1);
    return a < b ? a : b;
}

/* Re-simulate all subsequent guesses using the latest confirmed inputs.
 * Only confirmed frames contribute to the shared check and diagnostic log. */
static int confirm(kr_ctx *game) {
    unsigned head = mkg_frame_number();
    uint64_t sure = known();
    if (sure > head) sure = head;
    unsigned other = kr_net_port(net) ^ 1u;
    for (unsigned f = confirmed + 1; f <= sure; f++) {
        if (history[f % HISTORY].buttons[other] == input(other, f)) continue;
        if (!kr_state_rewind(game, f - 1)) return 0;
        game->resume = 0;
        replay = 1;
        corrections++;
        for (unsigned i = f; i <= head; i++) {
            if (!simulate(game, i)) { replay = 0; return 0; }
            repeated++;
        }
        replay = 0;
        break;
    }
    while (confirmed < sure) {
        confirmed++;
        record_hash(confirmed, history[confirmed % HISTORY].digest);
    }
    return !error;
}

int mkg_session_frame(kr_ctx *game, const uint32_t held[4], const int plugged[4]) {
    if (!net) {
        for (unsigned i = 0; i < 4; i++) mkg_buttons(i, held[i], plugged[i]);
        if (!mkg_step(game)) return 0;
        if (hashes) record_hash(mkg_frame_number(), kr_state_hash(game, KR_STATE_GAME));
        return !error;
    }
    unsigned f = mkg_frame_number() + 1;
    uint32_t b = plugged[0] ? held[0] : 0;
    kr_net_pad pad = {(uint16_t)b, 128, 128, b & 0x20000u ? 255 : 0, b & 0x10000u ? 255 : 0};
    kr_net_local(net, (uint64_t)f + kr_net_delay(net), &pad);
    if (!poll(0)) return 0;
    while (f > known() + options.room.rollback) if (!poll(2)) return 0;
    if (!confirm(game) || !simulate(game, f) || !confirm(game)) {
        fprintf(stderr, "OpenMKGold online: frame %u could not be completed\n", f);
        error = 1;
        return 0;
    }
    return 1;
}

int mkg_session_end(kr_ctx *game) {
    if (net) {
        if (!error && !pending && !options.pump) {
            /* A timed run samples F + delay at tick F. Receiving F alone
             * can leave the other side several ticks short when we close.
             * The last readings and the peer's goodbye can arrive in one
             * poll. Accept that only with every input and no desync. */
            uint64_t last = (uint64_t)mkg_frame_number() + kr_net_delay(net);
            while (known() < last) {
                int active = kr_net_poll(net, 2);
                if (kr_net_desync(net) || (!active && known() < last)) {
                    connection_error();
                    break;
                }
            }
            if (!error && !confirm(game)) error = 1;
        }
        fprintf(stderr, "OpenMKGold online: %u confirmed, %u rollbacks, %u replayed, %lu unmarked\n",
                confirmed, corrections, repeated, kr_state_unmarked());
        if (kr_state_unmarked()) error = 1;
        kr_net_close(net);
        net = NULL;
        kr_state_ring(0);
    }
    if (hashes && fclose(hashes)) error = 1;
    return !error;
}
