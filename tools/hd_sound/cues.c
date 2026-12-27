/* Optional private sound-pack builder. Feed the four sound banks in the
 * specified order over stdin. Run the game's own cue assembly exactly once.
 * This helper opens no files and emits only the fourteen length-prefixed
 * mono buffers on stdout. Little-endian hosts, like the player.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "mkg_robot_speech.h"
#include <stdio.h>

#ifdef _WIN32
#include <io.h>
#ifndef _O_BINARY
#define _O_BINARY 0x8000  /* Windows CRT binary mode, including the compact Full toolchain. */
#endif
#endif

enum { PER_BANK = 512, SECTOR_BYTES = 2048 };
static const char *const files[] = {"MENU.KAT", "FX.KAT", "CH_SUBZ.KAT", "CH_SEKT.KAT"};
static const uint32_t lengths[] = {518184, 1016312, 281292, 199060};
static uint8_t banks[4][PER_BANK * SECTOR_BYTES];

int kr_disc_find(const char *name, uint32_t *lba, uint32_t *size) {
    for (unsigned b = 0; b < 4; b++) {
        if (strcmp(name, files[b])) continue;
        *lba = b * PER_BANK;
        *size = lengths[b];
        return 1;
    }
    return 0;
}

uint32_t kr_disc_read(uint32_t lba, uint32_t count, uint8_t *dst) {
    unsigned b = lba / PER_BANK, start = lba % PER_BANK;
    if (b >= 4 || count > PER_BANK - start) return 0;
    memcpy(dst, banks[b] + start * SECTOR_BYTES, count * SECTOR_BYTES);
    return count;
}

int main(void) {
    uint16_t marker = 1;
    if (*(uint8_t *)&marker != 1) return 1;
#ifdef _WIN32
    if (_setmode(_fileno(stdin), _O_BINARY) < 0 || _setmode(_fileno(stdout), _O_BINARY) < 0) return 1;
#endif
    for (unsigned b = 0; b < 4; b++)
        if (fread(banks[b], 1, lengths[b], stdin) != lengths[b]) return 1;
    if (fgetc(stdin) != EOF || ferror(stdin)) return 1;
    for (unsigned i = 0; i < 14; i++) {
        int16_t wave[34000];
        uint32_t n = mkg_robot_pcm(i, wave);
        if (!n || n > 34000 || fwrite(&n, sizeof n, 1, stdout) != 1 ||
            fwrite(wave, 2, n, stdout) != n) return 1;
    }
    return fflush(stdout) == 0 ? 0 : 1;
}
