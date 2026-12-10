#pragma once

#include "../v2/leep_aliases_v2.h"
#include "../v2/leep_music_v2.h"
#include "../v2/leep_tap_dance_v2.h"
#include "../v2/leep_url_v2.h"
#include "../v2/leep_shift_v2.h"
#include "../v2/leep_record_v2.h"
#include "../v2/leep_color_v2.h"
#include "leep_tap_dance_kb.h"
#include "./leep_enum_kb.h"
#include "./leep_symbol_layer_overlap_kb.h"
// #include "record.c"
// #include "shift.c"

// The shift and symbol tap dances change layers which requires special logic.
// If we just use the logic above (SINGLE_TAP, DOUBLE_TAP, etc. cases), then we
// have the following issue:
// - Do tap dance (DOUBLE_TAP_HOLD let's say) to change layer
// - press another key before tapping_term is up
// - the key is pressed in the original layer, not in the layer we are
//   trying to change to.

// SHIFT TAP DANCE
/*int shift_press_count = 0;

void shift_each_press(tap_dance_state_t *state, void *user_data) {
    switch (++shift_press_count) {
        case 1:
            SEND_STRING(SS_DOWN(X_RSFT));
            LEEP_SOLID_COLOR(BLUE, false);
            break;
        case 2:
            layer_on(LR_ONE_HAND);
            SymbolLayerOverlap_reset(&lr_left_handler);
            break;
        case 3:
            SEND_STRING(SS_TAP(X_ENTER) SS_TAP(X_ENTER));
            // Notice no 'break' here, so we just press a third enter
            // by falling to the default case.
        default:
            // Undo previous press and then press again.
            SEND_STRING(SS_DOWN(X_ENTER));
            break;
    }
}

void shift_each_unpress(tap_dance_state_t *state, void *user_data) {
    switch (shift_press_count) {
        case 1:
            SEND_STRING(SS_UP(X_RSFT));
            LEEP_LAYER_COLOR(LR_BASE, false);
            break;
        case 2:
            layer_off(LR_ONE_HAND);
            break;
        default:
            SEND_STRING(SS_UP(X_ENTER));
            break;
    }
}

void shift_finished(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, false)) {
        case SINGLE_TAP:
            SEND_STRING(SS_TAP(X_ENTER));
            break;
        case DOUBLE_TAP:
        case DOUBLE_SINGLE_TAP:
            SEND_STRING(SS_TAP(X_ENTER) SS_TAP(X_ENTER));
            break;
    }
}

void shift_reset(tap_dance_state_t *state, void *user_data) {
    shift_press_count = 0;
}

// SYMB TAP DANCE
int symb_press_count = 0;

void symb_each_press(tap_dance_state_t *state, void *user_data) {
    switch (++symb_press_count) {
        case 1:
            layer_on(LR_SYMB);
            SymbolLayerOverlap_reset(&symbol_handler);
            break;
        case 2:
            layer_on(LR_ONE_HAND);
            SymbolLayerOverlap_reset(&lr_right_handler);
            break;
        case 3:
            SEND_STRING(SS_TAP(X_SPACE) SS_TAP(X_SPACE));
            // Notice no 'break' here, so we just press a third space
            // by falling to the default case.
        default:
            SEND_STRING(SS_DOWN(X_SPACE));
            break;
    }
}

void symb_each_unpress(tap_dance_state_t *state, void *user_data) {
    switch (symb_press_count) {
        case 1:
            layer_off(LR_SYMB);
            break;
        case 2:
            layer_off(LR_ONE_HAND);
            break;
        default:
            SEND_STRING(SS_UP(X_SPACE));
            break;
    }
}

void symb_finished(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, false)) {
        case SINGLE_TAP:
            SEND_STRING(SS_TAP(X_SPACE));
            break;
        case DOUBLE_TAP:
        case DOUBLE_SINGLE_TAP:
            SEND_STRING(SS_TAP(X_SPACE) SS_TAP(X_SPACE));
            break;
    }
}

void symb_reset(tap_dance_state_t *state, void *user_data) {
    symb_press_count = 0;
}*/

// char *universal_backspace = SS_RCTL(SS_TAP(X_BSPACE) SS_RALT(SS_TAP(X_H)));
// Removed ctrl+alt+h. That was used for bash backspace, but realized
// that we can use 'bind' or 'bindkey' in bash environments to bind
// ctrl+backspace to "backward-kill-word" (found with `bind -P | grep word`)
// char *universal_backspace = SS_RCTL(SS_TAP(X_BSPACE));

void TDMarkdownPaste(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        SEND_STRING("]");
        return;
    }

    // Finish markdown link
    if (state->count == 2) {
        SEND_STRING("](" SS_PASTE ")");
        return;
    }

    SEND_STRING(">>" SS_PASTE "]]");
}

void TDOutlookReload(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        // Switch panes
        send_string(SS_RCTL(SS_RSFT(SS_TAP(X_TAB))));
        // Reload
        tap_code16(KC_F5);
        // Swtich panes again
        send_string(SS_RCTL(SS_TAP(X_TAB)));
        return;
    }
    // Otherwise, only reload
    tap_code16(KC_F5);
}

void tda(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, true)) {
        case SINGLE_TAP:
            // Select all
            SEND_STRING(SS_RCTL("a"));
            break;
        case DOUBLE_TAP:
            // Select all and copy
            SEND_STRING(SS_RCTL("ac"));
            SNG_COPY();
            break;
    }
}

void un_tda(tap_dance_state_t *state, void *user_data) {
    unregister_code16(KC_A);
}

void tdb(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, true)) {
        case SINGLE_HOLD:
            SEND_STRING(SS_RCTL("b"));
            break;
        case DOUBLE_HOLD:
            // Bulleted list
            SEND_STRING(SS_RCTL(SS_RSFT("8")));
            break;
        default:
            for (int i = 0; i < state->count; i++) {
                register_code16(KC_B);
            }
            break;
    }
}

void un_tdb(tap_dance_state_t *state, void *user_data) {
    unregister_code16(KC_B);
}

void tdc(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, true)) {
        case SINGLE_HOLD:
            // Copy
            SEND_STRING(SS_RCTL("c"));
            SNG_COPY();
            break;
        case DOUBLE_HOLD:
            URL_COPY();
            break;
        default:
            for (int i = 0; i < state->count; i++) {
                register_code16(KC_C);
            }
            break;
    }
}

void un_tdc(tap_dance_state_t *state, void *user_data) {
    unregister_code16(KC_C);
}

void tdi(tap_dance_state_t *state, void *user_data) {
  if (!state->pressed || state->interrupted) {
    // Dance finished as a tap
    for (int i = 0; i < state->count; i++) {
        tap_code16(KC_I);
    }
    return;
  }

  // Dance ended with a hold
  SEND_STRING(FOCUS_TAB_STRING() SS_TAP(X_RIGHT) SS_DOWN(X_RCTL));
  for (int i = 1; i < state->count; i++) {
    SEND_STRING(SS_TAP(X_LEFT));
  }

  // Go past the break character (e.g. slash or hashtag) when traversed at least once
  if (state->count != 1) {
    SEND_STRING(SS_UP(X_RCTL) SS_TAP(X_LEFT) SS_DOWN(X_RCTL));
  }

  // Copy the remaining string
  SEND_STRING(SS_RSFT(SS_TAP(X_LEFT)) "c" SS_UP(X_RCTL));
}

void tds(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, true)) {
        case SINGLE_HOLD:
            tap_code16(KC_PRINT_SCREEN);
            break;
        default:
            for (int i = 0; i < state->count; i++) {
                register_code16(KC_S);
            }
            break;
    }
}

void un_tds(tap_dance_state_t *state, void *user_data) {
    unregister_code16(KC_S);
}

void tdu(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, true)) {
        case SINGLE_HOLD:
            URL_COPY();
            break;
        default:
            for (int i = 0; i < state->count; i++) {
                register_code16(KC_U);
            }
            break;
    }
}

void un_tdu(tap_dance_state_t *state, void *user_data) {
    unregister_code16(KC_U);
}

void paste_or_type(tap_dance_state_t *state, void *user_data, uint16_t keycode) {
    switch (cur_dance(state, true)) {
        case SINGLE_HOLD:
            SEND_STRING(SS_PASTE);
            break;
        case DOUBLE_HOLD:
            URL_PASTE();
            break;
        case TRIPLE_TAP:
            // Paste without formatting
            SEND_STRING(SS_RCTL(SS_RSFT("v")));
            break;
        default:
            for (int i = 0; i < state->count; i++) {
                register_code16(keycode);
            }
            break;
    }
}

void tdv(tap_dance_state_t *state, void *user_data) {
    paste_or_type(state, user_data, KC_V);
}

void un_tdv(tap_dance_state_t *state, void *user_data) {
    unregister_code16(KC_V);
}

void tdy(tap_dance_state_t *state, void *user_data) {
    paste_or_type(state, user_data, KC_Y);
}

void un_tdy(tap_dance_state_t *state, void *user_data) {
    unregister_code16(KC_Y);
}

void oh_copy(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        SEND_STRING(SS_COPY);
        return;
    }

    URL_COPY();
}

void oh_paste(tap_dance_state_t *state, void *user_data) {
    if (state->count == 1) {
        SEND_STRING(SS_PASTE);
        return;
    }

    URL_PASTE();
}

void scroll_press_left(tap_dance_state_t *state, void *user_data) {
    layer_on(LR_SCROLL);
    if (state->count == 1) {
        return;
    }
    if (state->count == 2) {
        SEND_STRING(SS_RCTL(SS_RGUI(SS_TAP(X_LEFT))));
    }
    SEND_STRING(SS_RCTL(SS_RGUI(SS_TAP(X_LEFT))));
}

void scroll_press_right(tap_dance_state_t *state, void *user_data) {
    layer_on(LR_SCROLL);
    if (state->count == 1) {
        return;
    }
    if (state->count == 2) {
        SEND_STRING(SS_RCTL(SS_RGUI(SS_TAP(X_RIGHT))));
    }
    SEND_STRING(SS_RCTL(SS_RGUI(SS_TAP(X_RIGHT))));
}

void reverse_colon_fn(tap_dance_state_t *state, bool tap, leep_td_value_t *hold_value) {
    if (!tap && !state->pressed) {
        return;
    }

    // If shifted, then unshift
    if (get_mods() & MOD_BIT(KC_LSFT)) {
        SEND_STRING(SS_UP(X_LSFT) ";" SS_DOWN(X_LSFT));
    } else if (get_mods() & MOD_BIT(KC_RSFT)) {
        SEND_STRING(SS_UP(X_RSFT) ";" SS_DOWN(X_RSFT));
    } else {
        SEND_STRING(":");
    }
}


void scroll_unpress(tap_dance_state_t *state, void *user_data) {
    layer_off(LR_SCROLL);
}

void scroll_left_finished(tap_dance_state_t *state, void *user_data) {
    if (cur_dance(state, true) == SINGLE_TAP && !state->interrupted) {
        SEND_STRING(SS_RCTL(SS_RGUI(SS_TAP(X_LEFT))));
    }
}

void scroll_right_finished(tap_dance_state_t *state, void *user_data) {
    if (cur_dance(state, true) == SINGLE_TAP && !state->interrupted) {
        SEND_STRING(SS_RCTL(SS_RGUI(SS_TAP(X_RIGHT))));
    }
}

void ella_mode(tap_dance_state_t *state, void *user_data) {
    switch (cur_dance(state, true)) {
        case TRIPLE_TAP:
            layer_off(LR_ELLA);
            break;
    }
}


// void ctrl_shift_toggle_shift_layer(tap_dance_state_t *state, bool tap, leep_td_value_t *hold_value) {
void ctrl_shift_toggle_shift_layer(tap_dance_state_t *state, bool tap, leep_td_value_t *hold_value) {
    if (!IsShiftToggled()) {
        ToggleShift();
    }
}

void emoji_osm_layer(tap_dance_state_t *state, bool tap, leep_td_value_t *hold_value) {
    OSM_handled(CK_OSM_EMOJI, true);
    OSM_handled(CK_OSM_EMOJI, false);
}

// Only turn the emoji layer off if the hold turned it on. Otherwise, the
// tap dance reset (which also runs after a tap) would undo the OSM layer.
static bool emoji_layer_held = false;

void emoji_hold_layer(tap_dance_state_t *state, bool finished, leep_td_value_t *hold_value) {
    if (finished) {
        layer_on(LR_EMOJI);
        emoji_layer_held = true;
    } else if (emoji_layer_held) {
        layer_off(LR_EMOJI);
        emoji_layer_held = false;
    }
}

tap_dance_action_t tap_dance_actions[] = {
    // Shift toggle
    // [TDK_SHIFT_TOGGLE] = ACTION_TAP_DANCE_FN(TDToggleShift),
    [TDK_SHIFT_TOGGLE] = LEEP_TD_CLICK_KC_HOLD_FN(C(KC_J), TDToggleShift_hold, LEEP_TD_NOVAL()),
    [TDK_CTRL_SHIFT_TOGGLE] = LEEP_TD_CLICK_FN_HOLD_LAYER(ctrl_shift_toggle_shift_layer, LEEP_TD_NOVAL(), LR_CTRL_SHIFT),
    // OSM emoji layer
    [TDK_EMOJI] = LEEP_TD_CLICK_FN_HOLD_FN(emoji_osm_layer, LEEP_TD_NOVAL(), emoji_hold_layer, LEEP_TD_NOVAL()),
    // Kill line
    [TDK_KILL_LINE] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, TDKillLine_finished, TDKillLine_reset),
    // Record 1
    [TDK_MACRO_1] = ACTION_TAP_DANCE_FN(Record1Function),
    // Record 2
    [TDK_MACRO_2] = ACTION_TAP_DANCE_FN(Record2Function),
    // Markdown paste
    [TDK_MARKDOWN_PASTE] = ACTION_TAP_DANCE_FN(TDMarkdownPaste),
    // Outlook reload
    [TDK_OUTLOOK_RELOAD] = ACTION_TAP_DANCE_FN(TDOutlookReload),
    // 'A' tap dance
    [TDK_A] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tda, un_tda),
    // 'B' tap dance
    [TDK_B] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tdb, un_tdb),
    // 'C' tap dance
    [TDK_C] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tdc, un_tdc),
    // 'I' tap dance
    [TDK_I] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tdi, NULL),
    // 'S' tap dance
    [TDK_S] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tds, un_tds),
    // 'U' tap dance
    [TDK_U] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tdu, un_tdu),
    // 'V' tap dance
    [TDK_V] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tdv, un_tdv),
    // 'Y' tap dance
    [TDK_Y] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(NULL, NULL, tdy, un_tdy),
    // One hand copy
    [TDK_OH_COPY] = ACTION_TAP_DANCE_FN(oh_copy),
    // One hand paste
    [TDK_OH_PASTE] = ACTION_TAP_DANCE_FN(oh_paste),
    // Shift layer
    [TDK_SHIFT_LAYER] = LEEP_TD_CLICK_KC_HOLD_HOLD_KC(KC_SPACE, KC_LSFT),
    // Ctrl layer
    [TDK_CTRL_LAYER] = LEEP_TD_CLICK_KC_HOLD_LAYER(TO_CTRL_KEYCODE, LR_CTRL),
    // Alt layer
    [TDK_ALT_LAYER] = LEEP_TD_CLICK_KC_HOLD_LAYER(TO_ALT_KEYCODE, LR_ALT),
    // Symbol layer
    [TDK_SYMB_LAYER] = LEEP_TD_CLICK_KC_HOLD_LAYER(TO_SYMB_KEYCODE, LR_SYMB),
    // Ctrl+Shift layer
    [TDK_CTRL_SHIFT_LAYER] = LEEP_TD_CLICK_KC_HOLD_LAYER(CL(SCLN), LR_CTRL_SHIFT),
    // Tab shift
    [TDK_TAB_SHIFT] = LEEP_TD_CLICK_KC_HOLD_HOLD_KC(KC_TAB, KC_RSFT),
    // Scroll left layer
    [TDK_SCROLL_LEFT] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(scroll_press_left, scroll_unpress, scroll_left_finished, NULL),
    // Scroll right layer
    [TDK_SCROLL_RIGHT] = ACTION_TAP_DANCE_FN_ADVANCED_WITH_RELEASE(scroll_press_right, scroll_unpress, scroll_right_finished, NULL),
    // Outlook or semi-colon
    [TDK_TO_OUTLOOK] = LEEP_TD_CLICK_FN_HOLD_LAYER(reverse_colon_fn, LEEP_TD_NOVAL(), LR_OUTLOOK),
    // Shortcut or no key (for now)
    [TDK_TO_SHORTCUT] = LEEP_TD_CLICK_KC_HOLD_LAYER(TO_SHORTCUT_KEYCODE, LR_SHORTCUTS),
    // Shortcut or no key (for now)
    [TDK_ELLA_MODE] = ACTION_TAP_DANCE_FN(ella_mode),
    // Left bracket shift
    [TDK_LEFT_BRACKET_SHIFT] = LEEP_TD_CLICK_KC_HOLD_HOLD_KC(KC_LCBR, KC_LSFT),
    // Right bracket shift
    [TDK_RIGHT_BRACKET_SHIFT] = LEEP_TD_CLICK_KC_HOLD_HOLD_KC(KC_RCBR, KC_RSFT),
};

bool IsToggleShiftTapDance(uint16_t keycode) {
  return (keycode == TGL_SHF);
}



uint16_t get_tapping_term(uint16_t keycode, keyrecord_t *record) {
    switch (keycode) {
        // Some functions I hold for a bit longer, which causes annoying behavior mid-typing
        case TD_A:
            return TAPPING_TERM + 30;
        case TDK_MARKDOWN_PASTE:
            return TAPPING_TERM + 50;
        // Thumb taps on the emoji key can run past TAPPING_TERM. When that happens
        // (and no other key is pressed), the key acts as a hold, so the one-shot
        // layer never activates and the next key is typed in the base layer.
        // Holding while pressing another key still activates the layer right away
        // (the interrupt ends the dance), so the longer term costs nothing.
        case TO_EMOJI:
            return TAPPING_TERM + 100;
        case CK_MCR1:
        case CK_MCR2:
            // If not recording give extra time to double tap to start recording.
            if (!IsRecording()) {
                return TAPPING_TERM + 200;
            }
    }
    return TAPPING_TERM;
}
