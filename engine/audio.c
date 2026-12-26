/* Sound commands in the US V1.006 game. Read the disc's KAT effects directly
 * into the software mixer. Music is streamed by the disc reader at play time.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "game.h"
#include "kr/kr_disc.h"
#include "kr/kr_mixer.h"
#include "kr/kr_state.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BANK_BYTES = 1024 * 1024, BANKS = 3, FILES = 25, SAMPLES = 1639 };
static uint8_t sample_data[BANKS * BANK_BYTES];
static uint8_t changed[sizeof sample_data / KR_STATE_PAGE];
static uint32_t bank_length[BANKS];
static int32_t loaded[BANKS];
static int quiet, trace_audio;

#define track         REGISTER(0x8C2E77F8u)
#define saved_track   REGISTER(0x8C2E77FCu)
#define repeats       REGISTER(0x8C2E7800u)
#define saved_repeat  REGISTER(0x8C2E7804u)
#define cd_action     REGISTER(0x8C2E7808u)
#define cd_delay      REGISTER(0x8C2E780Cu)
#define volume_set    REGISTER(0x8C2E7818u)
#define bank_id(i)    GLOBAL(int32_t, 0x8C2E7824u + 4 * (i))
#define voice_cursor  REGISTER(0x8C2E783Cu)
#define in_fight      REGISTER(0x8C2E8940u)
#define cd_volume     REGISTER(0x8C2E8954u)
#define sample_info(i) GLOBAL(struct sample_info, 0x8C2EBD4Cu + 16 * (i))
struct sample_info { int32_t type, bank, index, level; };

static uint32_t little32(const uint8_t *p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static void output(const int16_t *pcm, unsigned count, void *unused) {
    (void)unused;
    if (!quiet) mkg_audio_output(pcm, count);
}
void mkg_sound_frame(void) {
    kr_mixer_render(kr_audio_tick());
    if (cd_delay) --cd_delay;
}
void mkg_sound_skip(void) {
    /* Movie audio goes directly to the host. Keep the mixer clock in step. */
    quiet = 1;
    kr_mixer_render(kr_audio_tick());
    quiet = 0;
}

static void set_volume(unsigned volume) {
    unsigned send = volume <= 10 ? ((volume * 127) / 10) >> 3 : 15;
    kr_mixer_cd_send(send, send);
}
GAME(8c060c80, mkg_music_volume) {
    cd_volume = c->r[4];
    volume_set = 1;
    set_volume(cd_volume);
    c->r[0] = 1;
}

static void play_track(unsigned number, int repeat) {
    if (trace_audio)
        fprintf(stderr, "music %u track %u loop %d\n", mkg_frame_number(), number, !!repeat);
    repeats = repeat ? UINT32_MAX : 0;
    if (number && !kr_disc_audio_play(number, number, repeats))
        fprintf(stderr, "OpenMKGold: could not start disc track %u\n", number);
    track = number;
    cd_action = 1;
    cd_delay = 30;
}

static void suspend_track(unsigned action) {
    saved_track = track;
    saved_repeat = repeats;
    cd_action = action;
    cd_delay = 30;
    kr_disc_audio_pause();
}
GAME(8c05fd20, mkg_start_music) {
    play_track(c->r[4], c->r[5] != 0);
    c->r[0] = 0;
}
GAME(8c05fd80, mkg_stop_music) { suspend_track(2); c->r[0] = 0; }
GAME(8c05fde0, mkg_pause_music) { suspend_track(3); c->r[0] = 0; }
GAME(8c05fe40, mkg_resume_music) {
    track = saved_track;
    repeats = saved_repeat;
    if (cd_action == 3) kr_disc_audio_resume();
    else if (cd_action == 2) play_track(track, repeats != 0);
    cd_action = 4;
    cd_delay = 30;
    c->r[0] = 0;
}
GAME(8c05fee0, mkg_music_status) {
    c->r[0] = cd_delay ? 0 : kr_disc_audio_state();
}

static void silence(void) {
    for (unsigned i = 0; i < KR_MIXER_VOICES; ++i) {
        kr_mixer_key_off(i);
        kr_mixer_close(i);
    }
    voice_cursor = 0;
    suspend_track(3);
}
GAME(8c060920, mkg_silence) { silence(); c->r[0] = 0; }

/* A KAT begins with a little-endian sample count followed by 44-byte
 * descriptors. The game has a separate list of command/volume pairs in the
 * same order, terminated by -1. Recordings can override the shared effects. */
static void read_bank(unsigned slot, unsigned file) {
    if (slot >= BANKS || file >= FILES) mkg_error("invalid sound bank", file);
    const char *name = port_view(REGISTER(0x8C2EB9C8u + file * 4));
    uint8_t *data = sample_data + BANK_BYTES * slot;
    if (!mkg_read_file(name, data, BANK_BYTES, &bank_length[slot]) ||
        bank_length[slot] < 4 || little32(data) > (bank_length[slot] - 4) / 44)
        mkg_error("invalid sound bank on disc", file);
    memset(changed + slot * (BANK_BYTES / KR_STATE_PAGE), 1, BANK_BYTES / KR_STATE_PAGE);
    loaded[slot] = (int32_t)file;
}

static void map_bank(unsigned slot, int32_t file, int add) {
    if (file < 0) return;
    if (file >= FILES) mkg_error("invalid bank index", (unsigned)file);
    uint32_t list = REGISTER(0x8C2EB964u + file * 4);
    for (unsigned i = 0; ; ++i, list += 8) {
        uint32_t code = REGISTER(list);
        if (code == UINT32_MAX) break;
        if (i >= 1024 || (add && i >= little32(sample_data + slot * BANK_BYTES)))
            mkg_error("sound list exceeds bank", file);
        if (code < 100) continue;
        unsigned sound = code / 5;
        if (sound >= SAMPLES) mkg_error("invalid sound number", code);
        struct sample_info *entry = &sample_info(sound);
        entry->bank = add ? (int32_t)slot : -1;
        entry->index = add ? (int32_t)i : -1;
        if (add) entry->level = REGISTER(list + 4);
    }
    bank_id(slot) = add ? file : -1;
}

static void load_bank(unsigned slot, unsigned file) {
    suspend_track(2);
    if (loaded[slot] != (int32_t)file) read_bank(slot, file);
    map_bank(slot, (int32_t)file, 1);
}

static void change_banks(int32_t one, int32_t two) {
    if (bank_id(1) == one && (one == 1 || bank_id(2) == two)) return;
    silence();
    map_bank(2, bank_id(2), 0);
    map_bank(1, bank_id(1), 0);
    load_bank(1, (unsigned)one);
    if (two >= 0) load_bank(2, (unsigned)two);
    in_fight = two >= 0;
}
GAME(8c0601c0, mkg_menu_sounds) { (void)c; change_banks(1, -1); }
GAME(8c060220, mkg_fighter_sounds) {
    change_banks((int32_t)c->r[4] + 2, (int32_t)c->r[5] + 2);
}

void mkg_sound_reset(void) {
    trace_audio = getenv("MKG_NATIVE_SOUND") != NULL;
    kr_state_block_pages("effects", sample_data, sizeof sample_data, KR_STATE_HOST, changed);
    kr_state_block("effect-banks", loaded, sizeof loaded, KR_STATE_HOST);
    kr_state_block("effect-lengths", bank_length, sizeof bank_length, KR_STATE_HOST);
    kr_mixer_reset(sample_data, sizeof sample_data);
    kr_mixer_set_sink(output, NULL);
    set_volume(volume_set ? cd_volume : 10);
    for (int i = 0; i < BANKS; ++i) loaded[i] = bank_id(i) = -1;
    REGISTER(0x8C2E894Cu) = 1;
    load_bank(0, 0);
    change_banks(1, -1);
}

static void play_sample(unsigned slot, unsigned sample, unsigned level) {
    if (slot >= BANKS || bank_id(slot) < 0) return;
    /* After rewinding across a change of fighters the cache may be newer
     * than the restored game. Refill it using the restored bank identities. */
    if (loaded[slot] != bank_id(slot)) read_bank(slot, (unsigned)bank_id(slot));
    unsigned base = slot * BANK_BYTES;
    const uint8_t *data = sample_data + base;
    if (sample >= little32(data)) return;
    const uint8_t *desc = data + 4 + 44 * sample;
    uint32_t offset = little32(desc + 4), length = little32(desc + 8);
    if (offset > bank_length[slot] || length > bank_length[slot] - offset)
        mkg_error("invalid sound data", sample);
    unsigned voice = voice_cursor;
    if (level > 127) level = 127;
    if (trace_audio)
        fprintf(stderr, "sfx %u bank %d sample %u voice %u length %u send %u\n",
                mkg_frame_number(), bank_id(slot), sample, voice, length, level >> 3);
    kr_mixer_key_off(voice);
    kr_mixer_close(voice);
    uint32_t rate = little32(desc + 12);
    if (rate < 8000 || rate > 44100 || little32(desc + 20) != 4)
        mkg_error("unsupported sample format", sample);
    unsigned octave = 0;
    while (rate < 44100) { rate *= 2; --octave; }
    unsigned pitch = ((octave & 15u) << 11) | ((rate - 44100) * 1024 / 44100);
    kr_mixer_open(voice, base + offset, length, KR_MIXER_ADPCM, pitch);
    kr_mixer_send(voice, level >> 3);
    kr_mixer_pan(voice, 16);
    kr_mixer_key_on(voice, 0);
}

GAME(8c060a60, mkg_sound_command) {
    int command = (int16_t)c->r[4];
    if (command <= 0) {
        if (!command) silence();
        return;
    }
    unsigned n = (unsigned)command;
    int special = n == 60 || n == 61 || n == 72 || n == 74;
    if (n < 100 && !special) {
        play_track(REGISTER(0x8C2EBA2Cu + 8 * n), REGISTER(0x8C2EBA30u + 8 * n) != 0);
        return;
    }
    if (n >= 5500 && n <= 5520 && !(n % 5)) {
        play_track(39 + (n - 5500) / 5, 0);
        return;
    }
    unsigned id = special ? n : n / 5;
    if (id >= SAMPLES) return;
    voice_cursor = (voice_cursor + 1) % KR_MIXER_VOICES;
    const struct sample_info *s = &sample_info(id);
    unsigned level = (uint32_t)s->level * GLOBAL(uint8_t, 0x8C3369A7u) / 10;
    if (special) {
        if (n < 72 || !in_fight) play_sample(n >= 72, n == 61 || n == 74, level);
    } else if (s->bank >= 0 && s->index >= 0) {
        play_sample((unsigned)s->bank, (unsigned)s->index, level);
        REGISTER(0x8C2E8840u + voice_cursor * 4) = id;
    }
}
