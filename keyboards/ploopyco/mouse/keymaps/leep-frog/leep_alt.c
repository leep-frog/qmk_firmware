#pragma once

bool leep_alt_pressed = false;

bool alt_is_active(void) {
    return leep_alt_pressed;
}

void activate_alt(void) {
    activateScrollSpeed(false);
    bool was_pressed = leep_alt_pressed;
    leep_alt_pressed = true;
    register_code16(KC_RALT);
    // KC_RALT is a plain modifier keycode, so register_code16's alt delay
    // (see leep_alt_delay_v2.c) doesn't apply. Pause here so Alt is observed
    // before the first Tab arrives.
    if (!was_pressed) {
        wait_ms(LEEP_ALT_KEYCODE_DELAY_MS);
    }
}

void deactivate_alt(void) {
    leep_alt_pressed = false;
    unregister_code16(KC_RALT);
}
