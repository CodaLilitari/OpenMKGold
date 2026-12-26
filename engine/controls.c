/* Translate SDL3 events through Katana's keyboard and controller bindings.
 * SPDX-License-Identifier: Apache-2.0 (with the project's AI Attribution Addendum)
 */
#ifndef MKG_HEADLESS
#include "controls.h"
#include "session.h"
#include "kr_input.h"

_Static_assert((int)SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1 == KR_PAD_BUTTONS, "SDL face and direction buttons");
_Static_assert((int)SDL_GAMEPAD_AXIS_RIGHT_TRIGGER + 1 == KR_PAD_AXES, "SDL sticks and triggers");
_Static_assert(KR_INPUT_PORTS == 4, "Dreamcast controller ports");

struct pad {
    SDL_Gamepad *handle;
    SDL_JoystickID id;
    unsigned held, blocked, away, recentre;
};
static struct pad pads[KR_INPUT_PADS];
static int modal, unfocused, networked;
static unsigned local;

static int suppressed(void) {
    return modal || unfocused;
}

static int find_pad(SDL_JoystickID id) {
    for (int i = 0; i < KR_INPUT_PADS; ++i)
        if (pads[i].handle && pads[i].id == id) return i;
    return -1;
}

static void button(int slot, unsigned index, int down) {
    if (slot < 0 || index >= KR_PAD_BUTTONS) return;
    struct pad *pad = &pads[slot];
    unsigned bit = 1u << index;
    if (down) {
        pad->held |= bit;
        if (suppressed()) pad->blocked |= bit;
    } else {
        pad->held &= ~bit;
        pad->blocked &= ~bit;
    }
    kr_input_pad_button(slot, index, down && !(pad->blocked & bit));
}

static void axis(int slot, unsigned index, int value) {
    if (slot < 0 || index >= KR_PAD_AXES) return;
    struct pad *pad = &pads[slot];
    unsigned bit = 1u << index;
    /* A held stick (or trigger) may keep sending motion events. Require a
     * return to centre after the overlay closes before it controls the game. */
    int rest = index >= KR_PAD_LEFT_TRIGGER ? 4096 : 8192;
    if (value > rest || value < -rest) {
        pad->away |= bit;
        if (suppressed()) pad->recentre |= bit;
    } else {
        pad->away &= ~bit;
        pad->recentre &= ~bit;
    }
    kr_input_pad_axis(slot, index, suppressed() || (pad->recentre & bit) ? 0 : value);
}

static void sample_pad(int slot) {
    SDL_Gamepad *pad = pads[slot].handle;
    for (unsigned i = 0; i < KR_PAD_BUTTONS; ++i)
        button(slot, i, SDL_GetGamepadButton(pad, (SDL_GamepadButton)i));
    for (unsigned i = 0; i < KR_PAD_AXES; ++i)
        axis(slot, i, SDL_GetGamepadAxis(pad, (SDL_GamepadAxis)i));
}

static void add_pad(SDL_JoystickID id) {
    if (find_pad(id) >= 0) return;
    for (int i = 0; i < KR_INPUT_PADS; ++i) {
        if (pads[i].handle) continue;
        SDL_Gamepad *handle = SDL_OpenGamepad(id);
        if (handle) {
            pads[i] = (struct pad){.handle = handle, .id = id};
            sample_pad(i);
        }
        return;
    }
}

static void remove_pad(int slot) {
    if (slot < 0 || !pads[slot].handle) return;
    SDL_RumbleGamepad(pads[slot].handle, 0, 0, 0);
    SDL_CloseGamepad(pads[slot].handle);
    pads[slot] = (struct pad){0};
    kr_input_pad_removed(slot);
}

void mkg_controls_close(void) {
    for (int i = 0; i < KR_INPUT_PADS; ++i) remove_pad(i);
    kr_input_release_all();
    modal = unfocused = networked = 0;
    local = 0;
}

int mkg_controls_start(const char *const *paths, unsigned count_paths, int online) {
    /* Keep the shoulder bindings and 20% dead zone of play/controls.txt
     * even when the only supplied file is a local multiplayer profile. */
    static const char game_defaults[] =
        "left-trigger = key:L key:LShift key:Q pad:left-trigger pad:left-shoulder\n"
        "right-trigger = key:O key:LCtrl key:E pad:right-trigger pad:right-shoulder\n"
        "pad-deadzone = 0.20\n";
    mkg_controls_close();
    kr_input_reset();
    if (!kr_input_parse(game_defaults, "OpenMKGold controls")) return 0;
    for (unsigned p = 0; p < count_paths; ++p) {
        size_t bytes = 0;
        SDL_PathInfo info;
        if (!SDL_GetPathInfo(paths[p], &info) || info.type != SDL_PATHTYPE_FILE || info.size >= 16384) {
            fprintf(stderr, "Missing or oversized controls file: %s\n", paths[p]);
            return 0;
        }
        char *text = SDL_LoadFile(paths[p], &bytes);
        if (!text) {
            fprintf(stderr, "Cannot open controls %s: %s\n", paths[p], SDL_GetError());
            return 0;
        }
        int ok = bytes < 16384 && !memchr(text, 0, bytes) && kr_input_parse(text, paths[p]);
        SDL_free(text);
        if (!ok) return 0;
    }
    /* Retain the user's action bindings while routing all local devices to
     * the one controller this peer sends to the network session. */
    if (online && !kr_input_parse("players = 1\nkeyboard = A\npads = auto\n", "online ports")) return 0;
    networked = online;
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    for (int i = 0; ids && i < count; ++i) add_pad(ids[i]);
    SDL_free(ids);
    return 1;
}

static void neutral(void) {
    kr_input_release_all();                     /* clears keyboard, mouse and pending taps */
    for (int i = 0; i < KR_INPUT_PADS; ++i) {
        struct pad *pad = &pads[i];
        if (!pad->handle) continue;
        pad->blocked |= pad->held;
        pad->recentre |= pad->away;
        kr_input_pad_removed(i);                /* also clear the controller's pending taps */
        SDL_RumbleGamepad(pad->handle, 0, 0, 0);
    }
}

void mkg_controls_suppress(int active) {
    if (active && !modal) neutral();
    modal = active != 0;
}

void mkg_controls_event(const SDL_Event *event) {
    switch (event->type) {
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        unfocused = 1;
        neutral();
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        /* A release while the window was in the background may have been
         * dropped. Resample while gated so held controls stay blocked. */
        if (unfocused)
            for (int i = 0; i < KR_INPUT_PADS; ++i)
                if (pads[i].handle) sample_pad(i);
        unfocused = 0;
        break;
    case SDL_EVENT_GAMEPAD_ADDED: add_pad(event->gdevice.which); break;
    case SDL_EVENT_GAMEPAD_REMOVED: remove_pad(find_pad(event->gdevice.which)); break;
    case SDL_EVENT_GAMEPAD_REMAPPED: {
        int slot = find_pad(event->gdevice.which);
        if (slot >= 0) sample_pad(slot);
        break;
    }
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
    case SDL_EVENT_GAMEPAD_BUTTON_UP:
        button(find_pad(event->gbutton.which), event->gbutton.button, event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN);
        break;
    case SDL_EVENT_GAMEPAD_AXIS_MOTION:
        axis(find_pad(event->gaxis.which), event->gaxis.axis, event->gaxis.value);
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
        if (!suppressed() && !event->key.repeat)
            kr_input_key(event->key.scancode, event->type == SDL_EVENT_KEY_DOWN);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (!suppressed()) kr_input_mouse_button(event->button.button, event->type == SDL_EVENT_MOUSE_BUTTON_DOWN);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (!suppressed()) kr_input_mouse_motion(event->motion.xrel, event->motion.yrel);
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        if (!suppressed()) kr_input_mouse_wheel(event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED ?
                                                -event->wheel.y : event->wheel.y);
        break;
    }
}

static uint32_t directions(const kr_input_state *pad) {
    uint32_t buttons = pad->buttons;
    /* The game's cabinet code reads only the digital bits. The kit has
     * already applied the configured radial dead zone to the analog stick. */
    if (!(buttons & 0xC0u)) {
        if (pad->x <= 64) buttons |= 0x40u;
        if (pad->x >= 192) buttons |= 0x80u;
    }
    if (!(buttons & 0x30u)) {
        if (pad->y <= 64) buttons |= 0x10u;
        if (pad->y >= 192) buttons |= 0x20u;
    }
    if (pad->right >= 64) buttons |= 0x10000u;
    if (pad->left >= 64) buttons |= 0x20000u;
    return buttons;
}

void mkg_controls_read(uint32_t held[4], int connected[4]) {
    kr_input_state readings[KR_INPUT_PORTS];
    kr_input_ports(readings);
    int players = kr_input_players();
    for (int i = 0; i < KR_INPUT_PORTS; ++i) {
        connected[i] = i < players;
        held[i] = connected[i] && !suppressed() ? directions(&readings[i]) : 0;
    }
}

void mkg_controls_local_port(unsigned port) {
    local = port;
}

void mkg_rumble(unsigned player, int on) {
    if (mkg_replaying() || (networked && player != local)) return;
    if (on && suppressed()) return;
    unsigned port = networked ? 0u : player;
    for (int i = 0; i < KR_INPUT_PADS; ++i)
        if (pads[i].handle && (unsigned)kr_input_pad_port(i) == port)
            SDL_RumbleGamepad(pads[i].handle, on ? 0x7000 : 0, on ? 0x4000 : 0, on ? 500 : 0);
}
#endif
