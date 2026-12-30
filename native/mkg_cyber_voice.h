/* US V1.006, 1ST_READ.BIN SHA-256
 * 0518524820d8a24d6978b494cf71a319635bbe6f8ad2c8941cf85bfa41d1e37a
 * Include after mkg_cyber_selected, mkg_robot_id and mkg_cyber_actor.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_CYBER_VOICE_H
#define MKG_CYBER_VOICE_H

#include "kr/kr_disc.h"
#include "kr/kr_overlay.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void f_8c060a60(kr_ctx *c);

#include "kr/kr_mixer.h"
#include "kr/kr_state.h"
#include "mkg_robot_speech.h"

extern void f_8c12fea0(kr_ctx *c);

typedef struct {
    unsigned clip, frame, gain;
} mkg_robot_cursor;

static struct {
    mkg_robot_cursor announcer, pending, player[2];
} robot_audio;
static int16_t robot_wave[14][34000];
static unsigned robot_length[14];
static unsigned robot_winner; /* transient guard for the nested 12FEA0 call */

/* A replacement skips the guest sound call. Peers must take the same
 * branch even if only one has a working host audio device or PCM cache. */
static int robot_replace_cues(void) {
    return !kr_overlay_classic_mode() && (kr_overlay_is_online() || kr_mixer_active());
}

static void mkg_robot_mix(int32_t *sum, unsigned count, void *user) {
    (void)user;
    if (!(robot_audio.announcer.gain | robot_audio.player[0].gain |
          robot_audio.player[1].gain)) return;
    if (kr_overlay_classic_mode() || !kr_mixer_active()) {
        memset(&robot_audio, 0, sizeof robot_audio);
        return;
    }
    /* Interpolate four output frames per 11,025 Hz sample. A second
     * simultaneous selection waits for the first name to finish. */
    for (unsigned k = 0; k < 3; ++k) {
        mkg_robot_cursor *v = k ? &robot_audio.player[k-1] : &robot_audio.announcer;
        unsigned current = 14;
        const int32_t *wave = NULL;
        for (unsigned i = 0; i < count && v->gain; ++i) {
            unsigned n = v->clip < 14 ? robot_length[v->clip] : 0;
            if (v->frame >= 4u * n || v->gain > 32768u) {
                v->gain = 0;
                break;
            }
            unsigned j = v->frame / 4u;
            const int16_t *s = robot_wave[v->clip];
            if (current != v->clip) {
                current = v->clip;  /* a pending name can start inside this block */
                wave = kr_mixer_detail_pcm(s, n);
            }
            int x;
            if (wave) x = wave[v->frame];
            else {
                x = s[j];
                int next = j + 1u < n ? s[j+1] : 0;
                x += (next - x) * (int)(v->frame % 4u) / 4;
            }
            x = (int)((int64_t)x * v->gain / 32768);
            sum[2*i] += x;
            sum[2*i+1] += x;
            if (++v->frame == 4u * n) {
                v->gain = 0;
                if (!k && robot_audio.pending.gain) {
                    *v = robot_audio.pending;
                    robot_audio.pending.gain = 0;
                }
            }
        }
    }
}

static int mkg_robot_play(kr_ctx *c, unsigned p, unsigned clip) {
    if (p >= 2 || clip >= 14 || !robot_replace_cues()) return 0;
    if (!kr_mixer_active()) return 1;
    /* Gold 060840 scales a 120-level sample by SFX volume (0..10), then
     * 05FF60 divides by eight for the driver's 3 dB send control. */
    static const unsigned gain[11] = {
        0, 260, 519, 734, 1464, 2068, 4125, 5827, 11627, 16423, 32768
    };
    unsigned volume = kr_read8(c, 0x8C3369A7u);
    if (!volume) {
        memset(&robot_audio, 0, sizeof robot_audio);
        return 1;
    }
    if (volume > 10) return kr_overlay_is_online();
    if (!robot_length[clip]) robot_length[clip] = mkg_robot_pcm(clip, robot_wave[clip]);
    if (!robot_length[clip]) return kr_overlay_is_online();
    kr_mixer_set_preclip(mkg_robot_mix, NULL);
    mkg_robot_cursor voice = {clip, 0, gain[volume]};
    if (clip >= 4) robot_audio.player[p] = voice;
    else if (clip < 2 && robot_audio.announcer.gain && robot_audio.announcer.clip < 2)
        robot_audio.pending = voice;
    else {
        robot_audio.pending.gain = 0;
        robot_audio.announcer = voice;
    }
    if (getenv("MKG_CYBER_TRACE"))
        fprintf(stderr, "[cyber] audio p%u clip=%u samples=%u sfx=%u\n",
                p+1, clip, robot_length[clip], volume);
    return 1;
}

static void robot_announce(kr_ctx *c, unsigned p, int wins) {
    if (p < 2 && cyber_player(c, p))
        mkg_robot_play(c, p, (wins ? 2u : 0u) + (mkg_robot_id(p) == 0));
}

/* The win task picks a banner by winner ID, waits, and announces it via
 * 12FEA0. Keep its cue lookup, status checks and other call sites intact. */
void mkg_cyber_win(kr_ctx *c) {
    unsigned saved = robot_winner;
    robot_winner = 0;
    if (!c->resume && c->pr == 0x8C09C45Cu && robot_replace_cues()) {
        unsigned side = kr_read32(c, 0x8C31622Cu);
        if (side >= 1 && side <= 2 && cyber_player(c, side - 1)) robot_winner = side;
    }
    f_8c12fea0(c);
    robot_winner = saved;
}

/* 12ff00 has already made the base fighter's usual random draw. Recover the
 * corresponding event and use the same roll for Sektor's group (12).
 * Some Sektor entries are deliberately silent. Event 2 contains a list
 * handle even though the surrounding table contains immediate IDs. */
static int mkg_cyber_voice_id(kr_ctx *c, unsigned group) {
    uint32_t key = kr_read32(c, 0x8C2F3104u);
    for (unsigned i = 0; i < 13; ++i) {
        uint32_t row = kr_read32(c, 0x8C32BA98u + 4 * i);
        if (row < 0x8C32B7B0u || row > 0x8C32BDE0u) continue;
        int list = !kr_read32(c, row);
        if (key != (list ? kr_read32(c, row + 4 + 4 * group) : row)) continue;
        uint32_t id = kr_read32(c, row + (list ? 52 : 48));
        if (id && (list || i == 2)) {
            if (id < 0xCAE00u || id > 0xCB000u) return -1;
            uint32_t addr = 0x8C000000u + 4 * id;
            uint32_t count = kr_read32(c, addr);
            if (!count || count > 5) return -1;
            uint32_t roll = kr_read32(c, 0x8C337B30u) & 65535u;
            id = kr_read32(c, addr + 4 + 4 * ((count * roll) >> 16));
        }
        if (!id) return 0;
        return id >= 7375 && id <= 7420 && id % 5 == 0 ? (int)id : -1;
    }
    return -1;
}

/* 2F3120 is a process, not the actor handle checked by mkg_cyber_actor.
 * The primary processes are paired with 3162F4/F8 (0DAB58..74). Secondary
 * processes copy the ID but keep the owning actor in 2F311C (084100..38).
 * A primary process takes priority over a stale actor register. */
static int mkg_cyber_voice_group(kr_ctx *c, unsigned *player) {
    uint32_t process = kr_read32(c, 0x8C2F3120u);
    if (!process) return -1;
    uint32_t obj = 0x8C000000u | ((process & 0x003FFFFFu) << 2);
    uint32_t fighter = kr_read32(c, obj + 52);
    if (fighter != 4 && fighter != 0) return -1;
    uint32_t actor = kr_read32(c, 0x8C2F311Cu);
    for (unsigned p = 0; p < 2; ++p) {
        if (process == kr_read32(c, 0x8C316304u + 4 * p)) {
            actor = kr_read32(c, 0x8C3162F4u + 4 * p);
            break;
        }
    }
    if (!actor || !mkg_cyber_actor(c, actor)) return -1;
    for (unsigned p = 0; p < 2; ++p)
        if (actor == kr_read32(c, 0x8C3162F4u + 4 * p) && mkg_robot_id(p) == fighter &&
            !rs.human[p]) {
            *player = p;
            return fighter == 4 ? 3 : 0; /* 32BE18 + fighter, group 0 is Scorpion */
        }
    return -1;
}

static int mkg_smoke_spear_line(kr_ctx *c);

/* Only replace a resolved victory cue from the winning task, or the
 * existing actor-voice paths. Offline, missing media keeps the original call. */
void mkg_cyber_voice(kr_ctx *c) {
    if (mkg_smoke_spear_line(c)) return;
    if (!c->resume && robot_winner && c->pr == 0x8C12FECEu) {
        unsigned p = robot_winner - 1;
        int smoke = mkg_robot_id(p) == 0;
        if (c->r[4] == (smoke ? 3175u : 3190u) &&
            mkg_robot_play(c, p, smoke ? 3u : 2u)) return;
    }
    if (!c->resume && (c->pr == 0x8C12FFB8u || c->pr == 0x8C130258u) &&
        robot_replace_cues()) {
        unsigned player = 0;
        int group = mkg_cyber_voice_group(c, &player);
        if (group >= 0) {
            int id = c->pr == 0x8C130258u ? 0 : mkg_cyber_voice_id(c, (unsigned)group);
            if (getenv("MKG_CYBER_TRACE"))
                fprintf(stderr, "[cyber] voice p%u cue %d\n", player+1, id);
            if (!id || (id > 0 && mkg_robot_play(c, player, 4u + (unsigned)(id - 7375) / 5u)))
                return;
        }
    }
    if (!c->resume) c->r[4] = crossing_music(c, c->r[4]);
    f_8c060a60(c);
}
#endif
