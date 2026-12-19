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

/* Keep Goro (15), Noob Saibot (17), and Sektor (22) unlocked across all modes in enhanced play. */
void mkg_ensure_hidden_unlocked(kr_ctx *c);

/* Online menu & modal lobby GUI (implemented in mkg_menu_online.c). */
int  mkg_online_is_modal(void);
void mkg_online_draw(void);
int  mkg_online_event(const kr_overlay_event *ev);

/* Expanded hidden character roster overlay (implemented in mkg_roster.c). */
void mkg_roster_draw(void);
void mkg_roster_agent_state(kr_ctx *c, char *out, unsigned capacity);
void mkg_roster_footer(int red, int smoke);
int  mkg_roster_event(const kr_overlay_event *ev);

#ifdef MKG_EXTRA_FIGHTER
/* Supplied by a local offline module. Draw only within the supplied cell.
 * The module owns confirmation and match setup for player 0 or 1. */
void mkg_extra_draw(float x, float y, float w, float h);
void mkg_extra_confirm(kr_ctx *c, unsigned player);
#endif

#endif
