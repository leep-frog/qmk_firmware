#pragma once

// Delay (ms) inserted between registering the Alt modifier and sending the
// base keycode for Alt-modified keycodes (e.g. RALT(KC_A)). Override in
// config.h to tune for a specific remote desktop client.
#ifndef LEEP_ALT_KEYCODE_DELAY_MS
#    define LEEP_ALT_KEYCODE_DELAY_MS 20
#endif

// SS_DELAY stringizes its argument without expanding it, so route through
// another macro to expand LEEP_ALT_KEYCODE_DELAY_MS first. This means the
// value must be a plain integer literal (e.g. 20, not (10 * 2)).
#define _LEEP_SS_DELAY(ms) SS_DELAY(ms)
#define LEEP_ALT_KEYCODE_DELAY_STRING() _LEEP_SS_DELAY(LEEP_ALT_KEYCODE_DELAY_MS)
