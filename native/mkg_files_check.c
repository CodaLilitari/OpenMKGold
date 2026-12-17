/* OpenMKGold: check Katana's native file library against the game's own (US V1.006).
 *
 * A build with native/files-check-us-v1.006.csv and this file runs the game on its own
 * Shinobi 1.43 / gdFs 1.07B library as before, and at every external call of a replaced
 * function also runs the native replacement in a second copy of main memory and compares
 * the two (kr_files_check). The library's calls to itself are let through unchecked: they
 * are identified by where they return to. docs/files.md has what the check found.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "kr/kr_files.h"

/* Code of gdFs 1.07B and its ISO 9660 directory routines. The dispatch stubs the game
 * calls through lie in the middle of it (0x8C042198..0x8C042438), and gdFsInit /
 * gdFsFinish call through them instead of jumping. */
#define STUB(pr) ((pr) >= 0x8C042198u && (pr) < 0x8C042438u)
#define INSIDE(pr) ((((pr) >= 0x8C0418B0u && (pr) < 0x8C043768u) || ((pr) >= 0x8C04CC2Au && (pr) < 0x8C04CFC4u)) && !STUB(pr))

#define CHECK(address, native) \
    void f_##address(kr_ctx *c); \
    void mkg_check_##address(kr_ctx *c) { \
        if (INSIDE(c->pr)) f_##address(c); \
        else kr_files_check(c, f_##address, native, #native); \
    }

CHECK(8c0418b4, kr_files_wait)
CHECK(8c041994, kr_files_dir_prepare)
CHECK(8c0419b8, kr_files_close)
CHECK(8c0419f0, kr_files_size)
CHECK(8c041a0a, kr_files_sectors)
CHECK(8c041a3e, kr_files_seek)
CHECK(8c041a8a, kr_files_tell)
CHECK(8c041aa0, kr_files_at_end)
CHECK(8c041ae2, kr_files_read_wait)
CHECK(8c041b70, kr_files_read_unaligned)
CHECK(8c041c48, kr_files_read)
CHECK(8c041f68, kr_files_state)
CHECK(8c041f80, kr_files_transferred)
CHECK(8c041f96, kr_files_stop)
CHECK(8c0420c4, kr_files_error)
CHECK(8c04215c, kr_files_on_file_error)
CHECK(8c04274e, kr_files_interrupt)
CHECK(8c042768, kr_files_frame)
CHECK(8c042ab0, kr_files_start)
CHECK(8c042cb8, kr_files_finish)
CHECK(8c042d1a, kr_files_dir_load)
CHECK(8c042e2a, kr_files_dir_set)
CHECK(8c042e92, kr_files_info)
CHECK(8c042f4c, kr_files_open)
CHECK(8c042fc8, kr_files_open_range)
CHECK(8c04303a, kr_files_serve)
CHECK(8c043066, kr_files_busy)
CHECK(8c04306e, kr_files_drive)
CHECK(8c043100, kr_files_drive_status)
CHECK(8c043138, kr_files_audio_poll)
CHECK(8c0431c8, kr_files_on_error)
CHECK(8c043208, kr_files_audio_play)
CHECK(8c04340c, kr_files_audio_pause)
CHECK(8c0434b6, kr_files_audio_pause)
CHECK(8c043572, kr_files_audio_resume)
