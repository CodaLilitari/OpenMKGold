/* OpenMKGold: what Katana's native save library needs from this game (US V1.006).
 *
 * The library itself is katana-recomp's runtime/lib/kr_backup.c; native/backup-us-v1.006.csv
 * puts its functions at this executable's Shinobi 1.43 backup-library addresses. Starting
 * and stopping are the game's own and are done here: buInit registers its service routine
 * with the system library in the slot whose number it keeps, calls the game's callback once
 * initialized, and buExit takes the slot back when no drive is busy. docs/saves.md documents
 * how every address was read from the US V1.006 executable.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "kr/kr_backup.h"
#include "kr/kr_lib.h"

#define SET_SERVICE  0x8C04DEF6u    /* system library: R4 slot, R5 function, or 0 for none */
#define SERVICE_SLOT 0x8C053EA8u    /* the number of the library's service slot */
#define SERVICE      0x8C046D98u    /* kr_backup_serve, by the table */

/* 0x8C046C48: R4 max files, R5 drives bitmask, R6 auto-mount work area (non-zero in MK Gold),
 * R7 completion callback or 0. Returns 0. */
void mkg_backup_start(kr_ctx *c) {
    uint32_t drives = c->r[5], mount = c->r[6], started = c->r[7];
    kr_backup_start(drives, mount != 0);
    kr_lib_call(c, SET_SERVICE, kr_read32(c, SERVICE_SLOT), SERVICE, 0, 0);
    if (started) kr_lib_call(c, started, 0, 0, 0, 0);
    c->r[0] = 0;
}

/* 0x8C046D2A: -1 while an operation is outstanding (the game polls until 0); else 0. */
void mkg_backup_stop(kr_ctx *c) {
    if (kr_backup_busy()) {
        c->r[0] = 0xFFFFFFFFu;
        return;
    }
    kr_lib_call(c, SET_SERVICE, kr_read32(c, SERVICE_SLOT), 0, 0, 0);
    kr_backup_finish();
    c->r[0] = 0;
}
