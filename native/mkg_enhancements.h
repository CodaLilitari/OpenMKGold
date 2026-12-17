/* OpenMKGold native enhancements:
 *   - Main Menu "ONLINE" entry right underneath "TOURNAMENT" + in-window Netplay & Lobbies GUI
 *   - Expanded Character Select roster with Goro, Noob Saibot, and Sektor in their own Row 5 slots
 *
 * All enhancements automatically disable under --classic / KR_CLASSIC_MODE=1 (and headless
 * reference runs) so every original deterministic baseline digest stays 100% untouched.
 *
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_ENHANCEMENTS_H
#define MKG_ENHANCEMENTS_H

#include "kr/kr.h"
#include "kr/kr_overlay.h"

/* Ensure the unified OpenMKGold overlay callback is registered with kr_play. */
void mkg_enhancements_ensure_registered(void);

/* Online menu & modal lobby GUI (implemented in mkg_menu_online.c). */
int  mkg_online_is_modal(void);
void mkg_online_draw(void);
int  mkg_online_event(const kr_overlay_event *ev);

/* Expanded hidden character roster overlay (implemented in mkg_roster.c). */
void mkg_roster_draw(void);
int  mkg_roster_event(const kr_overlay_event *ev);

#endif
