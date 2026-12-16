#pragma once

#undef LEEP_MAIN

#include "../../config.h"

#define MS_BTN1 KC_BTN1
#define MS_BTN2 KC_BTN2
#define MS_BTN3 KC_BTN3
#define MS_WHLU KC_WH_U
#define MS_WHLD KC_WH_D
#define MS_WHLL KC_WH_L
#define MS_WHLR KC_WH_R
#define MS_ACL0 KC_ACL0
#define MS_ACL1 KC_ACL1
#define MS_ACL2 KC_ACL2

// Mouse DPI. The stored setting (EEPROM) is an index into PLOOPY_DPI_OPTIONS, and
// PLOOPY_DPI_DEFAULT is the index used when nothing is stored yet.
#define PLOOPY_DPI_OPTIONS { 1200, 1600, 2400 }
#define PLOOPY_DPI_DEFAULT 1

// How long it takes for a tap to become a hold. Primarily added because
// Shift-combinations were too quick and causing a parentheses to be added.
#ifdef TAPPING_TERM
#    undef TAPPING_TERM
#endif
#define TAPPING_TERM 180
// Allows us to define tapping term per key. See link for more details:
// https://github.com/qmk/qmk_firmware/blob/master/docs/tap_hold.md#tapping-term
#define TAPPING_TERM_PER_KEY

// quantum/action.c inserts a delay between registering the Alt modifier and
// sending the base keycode for Alt-modified keys (e.g. RALT(KC_A)); needed
// because some remote desktop clients drop the modifier if the base key
// arrives too quickly after it.
#include "users/leep-frog/v2/leep_alt_delay_v2.h"
#ifndef LEEP_ALT_KEYCODE_DELAY_MS
  #error "Must define LEEP_ALT_KEYCODE_DELAY_MS (include users/leep-frog/v2/leep_alt_delay_v2.h)"
#endif

// Combo setup
// #define FORCE_NKRO
#define COMBO_TERM 40            // Number of milliseconds for combo keys.
#define COMBO_ONLY_FROM_LAYER 1  // Define all combos from the safe layer
// #define COMBO_SHOULD_TRIGGER
