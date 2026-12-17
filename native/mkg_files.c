/* OpenMKGold: what Katana's native file library needs from this game (US V1.006).
 *
 * The library itself is katana-recomp's runtime/lib/kr_files.c; native/files-us-v1.006.csv
 * puts its functions at this executable's Shinobi 1.43 / gdFs 1.07B addresses. Two things
 * are the game's own and are done here: the library registers itself with the system
 * library (syChain) to run once a frame and on the drive's interrupt, and removes both
 * handlers when shut down. docs/files.md documents how every address was read from the
 * US V1.006 executable.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#include "kr/kr_files.h"
#include "kr/kr_lib.h"

#include <stdlib.h>

#define CALL_ON_EVENT 0x8C045CA0u    /* syChainAddHandler: R4 event, R5 fn, R6 priority, R7 arg */
#define CALL_NO_MORE  0x8C045FA8u    /* syChainDeleteHandler: R4 handle from CALL_ON_EVENT */
#define FRAME_CALL    0x8C055420u    /* where gdFs 1.07B keeps the two chain handles */
#define DRIVE_CALL    0x8C055424u
#define EVERY_FRAME   0x0900u
#define DRIVE_EVENT   0x0A40u
#define ON_FRAME      0x8C042768u    /* kr_files_frame, by the table */
#define ON_DRIVE      0x8C04274Eu    /* kr_files_interrupt */

/* 0x8C042AB0: R4 files, R5 work area, R6 directory entries, R7 directory buffer. */
void mkg_files_start(kr_ctx *c) {
    uint32_t arg[4] = {c->r[4], c->r[5], c->r[6], c->r[7]};
    if (!kr_read32(c, FRAME_CALL))
        kr_write32(c, FRAME_CALL, kr_lib_call(c, CALL_ON_EVENT, EVERY_FRAME, ON_FRAME, 80, arg[1]));
    if (!kr_read32(c, DRIVE_CALL))
        kr_write32(c, DRIVE_CALL, kr_lib_call(c, CALL_ON_EVENT, DRIVE_EVENT, ON_DRIVE, 16, arg[1]));
    for (int i = 0; i < 4; i++) c->r[4 + i] = arg[i];
    kr_files_instant(getenv("MKG_INSTANT_FILES") != NULL);
    kr_files_start(c);
}

/* 0x8C042CB8. */
void mkg_files_finish(kr_ctx *c) {
    for (uint32_t at = FRAME_CALL; at <= DRIVE_CALL; at += 4) {
        uint32_t call = kr_read32(c, at);
        if (call) kr_lib_call(c, CALL_NO_MORE, call, 0, 0, 0);
        kr_write32(c, at, 0);
    }
    kr_files_finish(c);
}
