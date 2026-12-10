// Filters out lone scroll wheel ticks (e.g. when the wheel is barely brushed).
//
// After the wheel has been idle, the first tick is swallowed. If a second tick
// in the same direction arrives within LEEP_WHEEL_CONFIRM_MS, it is sent (just
// the one scroll, not two) and later ticks pass straight through.

// Increase to make the filter more lenient (a slower second tick still counts);
// decrease to make it stricter.
#ifndef LEEP_WHEEL_CONFIRM_MS
#    define LEEP_WHEEL_CONFIRM_MS 500
#endif

static uint16_t wheel_last_tick  = 0;
static bool     wheel_pending    = false;
static bool     wheel_pending_cw = false;
static bool     wheel_active     = false;

// Returning true lets encoder_update_kb (keyboards/ploopyco/ploopyco.c) send the tick.
bool encoder_update_user(uint8_t index, bool clockwise) {
    bool recent     = timer_elapsed(wheel_last_tick) < LEEP_WHEEL_CONFIRM_MS;
    wheel_last_tick = timer_read();

    // Mid-scroll: pass ticks straight through.
    if (wheel_active && recent) {
        return true;
    }
    wheel_active = false;

    // Second tick confirms the scroll: let this one through.
    if (wheel_pending && recent && wheel_pending_cw == clockwise) {
        wheel_pending = false;
        wheel_active  = true;
        return true;
    }

    // First tick after idle (or a direction flip before confirmation): swallow it.
    wheel_pending    = true;
    wheel_pending_cw = clockwise;
    return false;
}
