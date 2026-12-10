#include "keyboard_report_util.hpp"
#include "keycode.h"
#include "test_common.hpp"
#include "action_tapping.h"
#include "test_keymap_key.hpp"
#include "leep_keyboard.h"
#include "../../../../users/leep-frog/main.h"
#include "users/leep-frog/keyboard-main/leep_tap_dance_kb.h"
#include "users/leep-frog/keyboard-main/leep_symbol_layer_overlap_kb.h"
#include "users/leep-frog/v2/leep_aliases_v2.h"

// ToggleShift et al. have plain C linkage (defined via the C-compiled
// leep_keyboard.c translation unit), so declare them extern "C" here just
// like test_common.hpp does for quantum.h, otherwise the C++ compiler mangles
// these references and the test binary fails to link.
extern "C" {
#include "users/leep-frog/v2/leep_tap_dance_v2.h"
#include "users/leep-frog/v2/leep_shift_v2.h"
}

using testing::_;
using testing::InSequence;
// See lib/googletest/docs/reference/assertions.md
using ::testing::IsEmpty;

// Define lots of transparent key aliases because LEEP_ADD_KEY creates
// a variable for each key created, so we need different names.
const uint16_t TK_0 = KC_TRANSPARENT;
const uint16_t TK_1 = KC_TRANSPARENT;
const uint16_t TK_2 = KC_TRANSPARENT;
const uint16_t TK_3 = KC_TRANSPARENT;
const uint16_t TK_4 = KC_TRANSPARENT;
const uint16_t TK_5 = KC_TRANSPARENT;
const uint16_t TK_6 = KC_TRANSPARENT;

// We need these go betweens because CK_ABCs are macros and the nested macros pass the initial string values around (not the final macro)
const uint16_t ck_test = CK_TEST;
const uint16_t ck_osm_shft = CK_OSM_SHFT;
const uint16_t ck_unbs = CK_UNBS;

class LeepFrog : public TestFixture {};

class LeepFrogShiftParamTest : public TestFixture, public ::testing::WithParamInterface<uint16_t> {};

#define NEW_ROW = QK_USER_MAX - 1

uint16_t leep_key_layer = 0;
uint16_t leep_key_col = 0;
#define LEEP_ADD_KEY(key) KeymapKey k_##key = KeymapKey(leep_key_layer, leep_key_col++, 0, key); add_key(k_##key);
#define LEEP_ADD_KEY_ONLY(key) add_key(KeymapKey(leep_key_layer, leep_key_col++, 0, key));

#define LEEP_KEY_ROW_ONLY(layer, n, ...) leep_key_layer = layer; leep_key_col = 0; REDUCE_##n(LEEP_ADD_KEY_ONLY, , __VA_ARGS__)
#define LEEP_KEY_ROW(layer, n, ...) leep_key_layer = layer; leep_key_col = 0; REDUCE_##n(LEEP_ADD_KEY, , __VA_ARGS__)

#define CONFIRM_RESET()   \
k_ck_test.press();        \
EXPECT_NO_REPORT(driver); \
RUN_ONE_SCAN_LOOP();      \
/* Confirm the running string is set to confirm this value is actually changing on each run. */ \
EXPECT_STREQ(test_message, "Running tests (waiting for release)..."); \
k_ck_test.release();      \
EXPECT_NO_REPORT(driver); \
RUN_ONE_SCAN_LOOP();      \
EXPECT_STREQ(test_message, "Success!");


/***************************************************
* Helper methods that verify all mocks up to point *
****************************************************/

#define RUN_ONE_SCAN_LOOP() \
  run_one_scan_loop(); \
  VERIFY_AND_CLEAR(driver);


/* NEVER expect anything to happen during idle_for calls.
 *
 * This is because we should only expect things at precise
 * scan loops (i.e. for run_one_scan_loop calls).
 *
 * The below macro basically enforces the above.
 *
 * EXPECT_NO_REPORT(driver);
 * IDLE_FOR_AND_EXPECT_NOTHING(x - 1);
 * EXPECT_*(...);
 * RUN_ONE_SCAN_LOOP
*/
#define IDLE_FOR_AND_EXPECT_NOTHING(duration) \
  VERIFY_AND_CLEAR(driver); /* Clear out expectations to ensure no expectations made outside of this macro */ \
  EXPECT_NO_REPORT(driver); /* Expect nothing to happen in the idle_for call */ \
  idle_for(duration); \
  VERIFY_AND_CLEAR(driver); /* Confirm that nothing happened */

/***************
* Unlock tests *
***************/

TEST_F(LeepFrog, UnlockBehavior) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 3,
      KC_A,
      KC_D,
      ck_test
    )

    // Ignore key before unlocking
    k_KC_A.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // D unlocks
    k_KC_D.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_D.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // A works after unlocking
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // D unlocks
    // Include this, otherwise need to delay for COMBO_TERM
    combo_disable();
    k_KC_D.press();
    EXPECT_REPORT(driver, (KC_D));
    RUN_ONE_SCAN_LOOP();

    k_KC_D.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    combo_enable();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_TransparentKey) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 3,
      KC_A,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      TK_0,
      TK_1,
      TK_2
    )

    // Press and unpress the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the A key, which should be shifted.
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_A));
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_DifferentKey) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 3,
      KC_A,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      KC_B,
      TK_0,
      TK_1
    )

    // Press and unpress the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the A key, which should be shifted.
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_B));
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_OverlappingKeyPresses) {
    TestDriver driver;
    InSequence s;

    LEEP_KEY_ROW(0, 4,
      KC_H,
      KC_I,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 4,
      TK_0,
      TK_1,
      TK_2,
      TK_3
    )

    // Press and unpress the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press H and then press I before releasing H.
    k_KC_H.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_H));
    EXPECT_REPORT(driver, (KC_H));
    RUN_ONE_SCAN_LOOP();

    k_KC_I.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_H.release();
    EXPECT_REPORT(driver, (KC_H, KC_I));
    EXPECT_REPORT(driver, (KC_I));
    RUN_ONE_SCAN_LOOP();

    k_KC_I.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_OverlappingTapDanceKeyPresses) {
    TestDriver driver;
    InSequence s;

    uint16_t td_i = TD_I;

    LEEP_KEY_ROW(0, 4,
      KC_H,
      td_i, // regular KC_I in the other layer
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 4,
      TK_0,
      KC_I,
      TK_2,
      TK_3
    )

    // Press and unpress the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press H and then press I before releasing H.
    k_KC_H.press();
    EXPECT_NO_REPORT(driver);
    EXPECT_REPORT(driver, (KC_RSFT, KC_H));
    EXPECT_REPORT(driver, (KC_H));
    RUN_ONE_SCAN_LOOP();

    k_td_i.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_H.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_td_i.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM - 2);

    EXPECT_REPORT(driver, (KC_I));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(10 * TAPPING_TERM);

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_Hold) {
    TestDriver driver;
    InSequence s;

    uint16_t td_s = TD_S;

    LEEP_KEY_ROW(0, 7,
      td_s, // Tap dance key
      KC_H, // Regular key
      KC_X, // Regular key
      KC_D, // Combo key
      KC_F, // Combo key
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 7,
      TK_0,
      TK_1,
      TK_2,
      TK_3,
      TK_4,
      TK_5,
      TK_6
    )

    // Press and hold the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press the H key, which should be shifted.
    k_KC_H.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_H));
    RUN_ONE_SCAN_LOOP();

    k_KC_H.release();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press the X key, which should be shifted.
    k_KC_X.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_X));
    RUN_ONE_SCAN_LOOP();

    k_KC_X.release();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Overlap the key presses
    k_KC_H.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_H));
    RUN_ONE_SCAN_LOOP();

    k_KC_X.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_H, KC_X));
    RUN_ONE_SCAN_LOOP();

    k_KC_H.release();
    EXPECT_REPORT(driver, (KC_RSFT, KC_X));
    RUN_ONE_SCAN_LOOP();

    k_KC_X.release();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press a tap dance key
    k_td_s.press();
    RUN_ONE_SCAN_LOOP();

    k_td_s.release();
    RUN_ONE_SCAN_LOOP();

    // After a while, should be marked as hold
    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM - 1);
    EXPECT_REPORT(driver, (KC_RSFT, KC_S));
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press a combo key with no combo
    k_KC_F.press();
    EXPECT_NO_REPORT(driver); // No report since would first need combo term to elapse
    RUN_ONE_SCAN_LOOP();

    k_KC_F.release();
    EXPECT_REPORT(driver, (KC_RSFT, KC_F));
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press a combo key with combo
    k_KC_F.press();
    k_KC_D.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_F.release();
    k_KC_D.release();
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_QUOTE));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Release the osm shift key
    k_ck_osm_shft.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_StickyHold) {
    TestDriver driver;
    InSequence s;

    uint16_t td_s = TD_S;

    LEEP_KEY_ROW(0, 7,
      td_s, // Tap dance key
      KC_H, // Regular key
      KC_X, // Regular key
      KC_D, // Combo key
      KC_F, // Combo key
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 7,
      TK_0,
      TK_1,
      TK_2,
      TK_3,
      TK_4,
      TK_5,
      TK_6
    )

    // Press and release the osm shift key twice
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_ck_osm_shft.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the H key, which should be shifted.
    k_KC_H.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_H));
    RUN_ONE_SCAN_LOOP();

    k_KC_H.release();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press the I key, which should be shifted.
    k_KC_X.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_X));
    RUN_ONE_SCAN_LOOP();

    k_KC_X.release();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Overlap the key presses
    k_KC_H.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_H));
    RUN_ONE_SCAN_LOOP();

    k_KC_X.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_H, KC_X));
    RUN_ONE_SCAN_LOOP();

    k_KC_H.release();
    EXPECT_REPORT(driver, (KC_RSFT, KC_X));
    RUN_ONE_SCAN_LOOP();

    k_KC_X.release();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press a tap dance key
    k_td_s.press();
    RUN_ONE_SCAN_LOOP();

    k_td_s.release();
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM - 1);
    EXPECT_REPORT(driver, (KC_RSFT, KC_S));
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press a combo key with no combo
    k_KC_F.press();
    EXPECT_NO_REPORT(driver); // No report since would first need combo term to elapse
    RUN_ONE_SCAN_LOOP();

    k_KC_F.release();
    EXPECT_REPORT(driver, (KC_RSFT, KC_F));
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press a combo key with combo
    k_KC_F.press();
    k_KC_D.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_F.release();
    k_KC_D.release();
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_QUOTE));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Press again to deactivate osm mode.
    k_ck_osm_shft.press();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/**************
* Combo tests *
**************/

TEST_F(LeepFrog, ComboBehavior) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 5,
      KC_D,
      KC_F,
      KC_LSFT,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 5,
      TK_0,
      TK_1,
      TK_2,
      TK_3,
      TK_4
    )

    // Press and release the D and F keys simultaneously
    k_KC_D.press();
    k_KC_F.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_D.release();
    k_KC_F.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_QUOTE));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press and release the D and F keys close together
    k_KC_D.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_F.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_D.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_QUOTE));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_F.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // When left shift is held, it should do un-shifted quote
    k_KC_LSFT.press();
    EXPECT_REPORT(driver, (KC_LSFT));
    RUN_ONE_SCAN_LOOP();

    k_KC_D.press();
    k_KC_F.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_D.release();
    k_KC_F.release();
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_QUOTE));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_LSFT));
    RUN_ONE_SCAN_LOOP();

    k_KC_LSFT.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // When right shift is held, it should do un-shifted quote
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    k_KC_D.press();
    k_KC_F.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_D.release();
    k_KC_F.release();
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_QUOTE));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    k_ck_osm_shft.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, ComboAndOSMTap) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 6,
      KC_A,
      KC_B,
      KC_D,
      KC_F,
      ck_osm_shft,
      ck_test
    )

    uint16_t kc_d = KC_D;
    uint16_t kc_f = KC_F;

    LEEP_KEY_ROW(1, 6,
      TK_0,
      KC_C,
      kc_d,
      kc_f,
      TK_1,
      TK_2
    )

    // Press and unpress the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();
    k_ck_osm_shft.release();
    RUN_ONE_SCAN_LOOP();

    // Press and release the D and F keys simultaneously
    k_KC_D.press();
    k_KC_F.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_D.release();
    k_KC_F.release();
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_QUOTE));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_RSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/******************
* Tap dance tests *
******************/

struct SwapShiftParams {
  std::string name;
  uint16_t    shift_key;
};


class LeepFrogSwapShift : public ::testing::WithParamInterface<SwapShiftParams>, public TestFixture {
protected:
  SwapShiftParams swap_shift_params;

  void SetUp() override {
    swap_shift_params = GetParam();
  }
};

static const SwapShiftParams swap_shift_params[] = {
  SwapShiftParams{
    "KC_LSFT",
    KC_LSFT,
  },
  SwapShiftParams{
    "KC_RSFT",
    KC_RSFT,
  },
};

INSTANTIATE_TEST_CASE_P(
  Layers,
  LeepFrogSwapShift,
  ::testing::ValuesIn(swap_shift_params),
  [](const ::testing::TestParamInfo<SwapShiftParams> info) {
    return info.param.name;
  }
);

TEST_P(LeepFrogSwapShift, TO_OTLK_PressesColonAndSemicolon) {
  TestDriver driver;
  InSequence s;

  uint16_t to_otlk = TO_OTLK;
  uint16_t shift_key = swap_shift_params.shift_key;
  LEEP_KEY_ROW(0, 4,
    to_otlk,
    KC_A,
    shift_key,
    ck_test
  )

  // Without shift, the tap dance key should output a colon.
  k_to_otlk.press();
  RUN_ONE_SCAN_LOOP();
  k_to_otlk.release();
  EXPECT_REPORT(driver, (KC_LSFT));
  EXPECT_REPORT(driver, (KC_LSFT, KC_SCLN));
  EXPECT_REPORT(driver, (KC_LSFT));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_P(LeepFrogSwapShift, TO_OTLK_PressesSemiColon) {
  TestDriver driver;
  InSequence s;

  uint16_t to_otlk = TO_OTLK;
  uint16_t shift_key = swap_shift_params.shift_key;
  LEEP_KEY_ROW(0, 4,
    to_otlk,
    KC_A,
    shift_key,
    ck_test
  )

  // With the parameterized shift key held, the tap dance key should output a semicolon.
  k_shift_key.press();
  // TODO: Why does RSFT not press right away?  I think because of combo, but not sure
  if (shift_key == KC_LSFT) {
    EXPECT_REPORT(driver, (shift_key));
  } else {
    EXPECT_NO_REPORT(driver);
  }
  RUN_ONE_SCAN_LOOP();

  k_to_otlk.press();
  if (shift_key == KC_LSFT) {
    EXPECT_NO_REPORT(driver);
  } else {
    EXPECT_REPORT(driver, (shift_key));
  }
  RUN_ONE_SCAN_LOOP();
  k_to_otlk.release();
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (KC_SCLN));
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (shift_key));
  RUN_ONE_SCAN_LOOP();

  k_shift_key.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_P(LeepFrogSwapShift, TO_OTLK_DoublePressesColon) {
    TestDriver driver;
    InSequence s;

    uint16_t to_otlk = TO_OTLK;
    LEEP_KEY_ROW(0, 4,
      to_otlk,
      KC_A,
      KC_LSFT,
      ck_test
    )

  // Without shift double-tap
  k_to_otlk.press();
  RUN_ONE_SCAN_LOOP();
  k_to_otlk.release();
  EXPECT_REPORT(driver, (KC_LSFT));
  EXPECT_REPORT(driver, (KC_LSFT, KC_SCLN));
  EXPECT_REPORT(driver, (KC_LSFT));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();
  k_to_otlk.press();
  EXPECT_REPORT(driver, (KC_LSFT));
  EXPECT_REPORT(driver, (KC_LSFT, KC_SCLN));
  EXPECT_REPORT(driver, (KC_LSFT));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();
  k_to_otlk.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();

}

TEST_F(LeepFrog, TO_OTLK_DoublePressesSemiColon) {
    TestDriver driver;
    InSequence s;

    uint16_t to_otlk = TO_OTLK;
    LEEP_KEY_ROW(0, 4,
      to_otlk,
      KC_A,
      KC_LSFT,
      ck_test
    )

  // With shift double-tap
  k_KC_LSFT.press();
  EXPECT_REPORT(driver, (KC_LSFT));
  RUN_ONE_SCAN_LOOP();

  // First press
  k_to_otlk.press();
  RUN_ONE_SCAN_LOOP();
  k_to_otlk.release();
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (KC_SCLN));
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (KC_LSFT));
  RUN_ONE_SCAN_LOOP();
  // Second press
  k_to_otlk.press();
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (KC_SCLN));
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (KC_LSFT));
  RUN_ONE_SCAN_LOOP();
  k_to_otlk.release();
  RUN_ONE_SCAN_LOOP();

  // Release shift
  k_KC_LSFT.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, TapDance_CLICK_KC_HOLD_LAYER) {
    TestDriver driver;
    InSequence s;

    uint16_t to_shct = TO_SHCT;
    LEEP_KEY_ROW(0, 3,
      to_shct,
      KC_A,
      ck_test
    )

    LEEP_KEY_ROW(LR_SHORTCUTS, 3,
      TK_0,
      KC_B,
      TK_1
    )

    // Single tap dance just presses the key.
    k_to_shct.press();
    RUN_ONE_SCAN_LOOP();
    k_to_shct.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_9));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    CONFIRM_RESET();

    // Interrupted tap dance
    k_to_shct.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_to_shct.release();
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    CONFIRM_RESET();

    // Interrupted tap dance with inter-woven release
    k_to_shct.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    k_to_shct.release();
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    CONFIRM_RESET();

    // Hold tap dance key with no key press
    k_to_shct.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM+1);

    k_to_shct.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, TapDance_CLICK_KC_HOLD_LAYER_tap_then_hold) {
    TestDriver driver;
    InSequence s;

    uint16_t to_shct = TO_SHCT;
    LEEP_KEY_ROW(0, 3,
      to_shct,
      KC_A,
      ck_test
    )

    LEEP_KEY_ROW(LR_SHORTCUTS, 3,
      TK_0,
      KC_B,
      TK_1
    )

    // Tap tap dance key
    k_to_shct.press();
    RUN_ONE_SCAN_LOOP();
    k_to_shct.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_9));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    EXPECT_NO_REPORT(driver);


    // Then tap again, but hold this time
    k_to_shct.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    EXPECT_TRUE(IS_LAYER_ON(LR_SHORTCUTS));

    // Now press another key in the tap dance layer
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Finally release the tap dance key
    k_to_shct.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, TapDance_CLICK_KC_HOLD_LAYER_tap_then_hold_layer_overlap) {
    TestDriver driver;
    InSequence s;

    uint16_t to_shct = TO_SHCT;
    LEEP_KEY_ROW(0, 3,
      to_shct,
      KC_A,
      ck_test
    )

    LEEP_KEY_ROW(LR_SHORTCUTS, 3,
      TK_0,
      KC_B,
      TK_1
    )

    // Tap tap dance key
    k_to_shct.press();
    RUN_ONE_SCAN_LOOP();
    k_to_shct.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_9));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    EXPECT_NO_REPORT(driver);


    // Then tap again, but hold this time
    k_to_shct.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    EXPECT_TRUE(IS_LAYER_ON(LR_SHORTCUTS));

    // Now press another key in the tap dance layer, but release the tap dance key first
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    // Release the tap dance key before releasing the other key
    k_to_shct.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the other key
    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, TapDance_CLICK_KC_HOLD_LAYER_tap_twice_multiple_times_and_hold) {
    TestDriver driver;
    InSequence s;

    uint16_t to_shct = TO_SHCT;
    LEEP_KEY_ROW(0, 3,
      to_shct,
      KC_A,
      ck_test
    )

    LEEP_KEY_ROW(LR_SHORTCUTS, 3,
      TK_0,
      KC_B,
      TK_1
    )

    // Tap tap dance key
    k_to_shct.press();
    RUN_ONE_SCAN_LOOP();
    k_to_shct.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_9));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    EXPECT_NO_REPORT(driver);

    // Tap tap dance key again
    k_to_shct.press();
    RUN_ONE_SCAN_LOOP();
    k_to_shct.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_9));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    EXPECT_NO_REPORT(driver);

    // Then tap again, but hold this time
    k_to_shct.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    EXPECT_TRUE(IS_LAYER_ON(LR_SHORTCUTS));

    // Now press another key in the tap dance layer, but release the tap dance key first
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    // Release the tap dance key before releasing the other key
    k_to_shct.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the other key
    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, TapDance_CLICK_KC_HOLD_KC) {
    TestDriver driver;
    InSequence s;

    uint16_t td_lcbr = TD_LCBR;
    LEEP_KEY_ROW(0, 3,
      td_lcbr,
      KC_A,
      ck_test
    )

    // Single tap dance just presses the key.
    k_td_lcbr.press();
    RUN_ONE_SCAN_LOOP();
    k_td_lcbr.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_LEFT_BRACKET));
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    CONFIRM_RESET();

    // Interrupted tap dance
    k_td_lcbr.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_REPORT(driver, (KC_LSFT));
    RUN_ONE_SCAN_LOOP();

    k_td_lcbr.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    CONFIRM_RESET();

    // Interrupted tap dance with inter-woven release
    k_td_lcbr.press();
    RUN_ONE_SCAN_LOOP();

    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_LSFT));
    EXPECT_REPORT(driver, (KC_LSFT, KC_A));
    RUN_ONE_SCAN_LOOP();

    k_td_lcbr.release();
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    CONFIRM_RESET();
}

/****************
* Holding tests *
*****************/

TEST_F(LeepFrog, Osm_HoldJustShyOfTappingTerm) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 3,
      KC_A,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      TK_0,
      TK_1,
      TK_2
    )

    // Press the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Wait to register as hold
    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM-1);

    // Unpress the osm shift key
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the A key, which should NOT be shifted.
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_A));
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_HoldLongerThanTappingTerm) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 3,
      KC_A,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      TK_0,
      TK_1,
      TK_2
    )

    // Press the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Wait to register as hold
    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    // Unpress the osm shift key
    k_ck_osm_shft.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the A key, which should NOT be shifted.
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/*****************************
*   OSM too long after tap   *
******************************/

const uint16_t osm_too_long = 10 * TAPPING_TERM;

TEST_F(LeepFrog, Osm_TooLongDelayCancelsOsm) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 3,
      KC_A,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      TK_0,
      TK_1,
      TK_2
    )

    // Press the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Unpress the osm shift key
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Wait a long time
    IDLE_FOR_AND_EXPECT_NOTHING(osm_too_long - 1); // Need minus one because above loop adds one scan loop time

    // Next scan loop (where cross osn_too_long) deactivates osm
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the A key, which should NOT be shifted.
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, Osm_ModeratelyLongDelayStillUsesOsm) {
    TestDriver driver;
    InSequence s;
    LEEP_KEY_ROW(0, 3,
      KC_A,
      ck_osm_shft,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      TK_0,
      TK_1,
      TK_2
    )

    // Press the osm shift key
    k_ck_osm_shft.press();
    EXPECT_REPORT(driver, (KC_RSFT));
    RUN_ONE_SCAN_LOOP();

    // Unpress the osm shift key
    k_ck_osm_shft.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Wait a long time
    IDLE_FOR_AND_EXPECT_NOTHING(osm_too_long - 2); // Need extra minus one because above loop adds one scan loop time
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the A key, which SHOULD be shifted.
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_RSFT, KC_A));
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/*****************************
* Symbol Layer Overlap tests *
******************************/

// TODO: move all of these to parameterized symbol layer tests

TEST_F(LeepFrog, SymbolLayerOverlap_KeyPressAndReleaseAllWhileInSymbolLayer) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_SYMB;

    LEEP_KEY_ROW(LR_BASE, 4,
      to_symb,
      KC_J,
      KC_K,
      ck_test
    )

    LEEP_KEY_ROW(LR_SYMB, 4,
      TK_0,
      KC_1,
      KC_2,
      TK_1
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the other key
    k_KC_2.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the other key
    k_KC_2.release();
    EXPECT_REPORT(driver, (KC_2));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}


TEST_F(LeepFrog, SymbolLayerOverlap_ShortOverlapIsConsideredTyping) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_SYMB;

    LEEP_KEY_ROW(LR_BASE, 3,
      to_symb,
      KC_COMMA,
      ck_test
    )

    LEEP_KEY_ROW(LR_SYMB, 3,
      TK_0,
      KC_2,
      TK_1
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the other key
    k_KC_2.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the other key
    k_KC_2.release();
    EXPECT_REPORT(driver, (TO_SYMB_KEYCODE));
    EXPECT_EMPTY_REPORT(driver);
    EXPECT_REPORT(driver, (KC_COMMA));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, SymbolLayerOverlap_FullOverlapIsConsideredHold) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_SYMB;

    LEEP_KEY_ROW(LR_BASE, 3,
      to_symb,
      KC_COMMA,
      ck_test
    )

    LEEP_KEY_ROW(LR_SYMB, 3,
      TK_0,
      KC_2,
      TK_1
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the other key
    k_KC_2.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the other key
    k_KC_2.release();
    EXPECT_REPORT(driver, (KC_2));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, SymbolLayerOverlap_WorksWithCombo) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_SYMB;

    LEEP_KEY_ROW(LR_BASE, 4,
      to_symb,
      KC_J,
      KC_K,
      ck_test
    )

    LEEP_KEY_ROW(LR_SYMB, 4,
      TK_0,
      KC_1,
      KC_2,
      TK_1
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the combo
    k_KC_1.press();
    k_KC_2.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the combo
    k_KC_1.release();
    k_KC_2.release();
    EXPECT_REPORT(driver, (KC_MINUS));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, SymbolLayerOverlap_PressesKeyIfHeld_SimpleKey) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_ALT;

    LEEP_KEY_ROW(LR_BASE, 4,
      to_symb,
      KC_A,
      KC_B,
      ck_test
    )

    LEEP_KEY_ROW(LR_ALT, 4,
      TK_0,
      KC_1,
      KC_2,
      TK_1
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press another key
    k_KC_A.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Nothing happens for most of hold
    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM - 1);

    // After TAPPING_TERM elapsed, then assume it's a key hold
    EXPECT_REPORT(driver, (KC_1));
    RUN_ONE_SCAN_LOOP();

    // Release key
    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, SymbolLayerOverlap_PressesKeyIfHeld_ModKey) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_ALT;
    const uint16_t alt_f = A(KC_RIGHT);

    LEEP_KEY_ROW(LR_BASE, 3,
      to_symb,
      TK_0,
      ck_test
    )

    LEEP_KEY_ROW(LR_ALT, 3,
      TK_1,
      alt_f,
      TK_2
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press another key
    k_alt_f.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Nothing happens for most of hold
    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM - 1);

    // After TAPPING_TERM elapsed, then assume it's a key hold
    EXPECT_REPORT(driver, (KC_LALT));
    EXPECT_REPORT(driver, (KC_LALT, KC_RIGHT));
    RUN_ONE_SCAN_LOOP();

    // Still holding
    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM);

    // Release key
    k_alt_f.release();
    EXPECT_REPORT(driver, (KC_LALT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/************************************
* Symbol Layer Overlap timing tests *
*************************************/

struct SymbolLayerOverlapTimingParams {
  std::string name;
  uint16_t    in_layer_duration;
  uint8_t     out_layer_duration;
  bool        expect_layer_only;
};


class LeepFrogSymbolLayerOverlapTiming : public ::testing::WithParamInterface<SymbolLayerOverlapTimingParams>, public TestFixture {
protected:
  SymbolLayerOverlapTimingParams symbol_layer_timing_params;

  void SetUp() override {
    symbol_layer_timing_params = GetParam();
  }
};

static const SymbolLayerOverlapTimingParams symbol_layer_timing_params[] = {
  SymbolLayerOverlapTimingParams{"1", 44, 29, false},
  SymbolLayerOverlapTimingParams{"2", 44, 30, false},
  SymbolLayerOverlapTimingParams{"3", 44, 31, false},

  SymbolLayerOverlapTimingParams{"4", 45, 29, true},
  SymbolLayerOverlapTimingParams{"5", 45, 30, false},
  SymbolLayerOverlapTimingParams{"6", 45, 31, false},

  SymbolLayerOverlapTimingParams{"7", 46, 29, true},
  SymbolLayerOverlapTimingParams{"8", 46, 30, true},
  SymbolLayerOverlapTimingParams{"9", 46, 31, false},
};

INSTANTIATE_TEST_CASE_P(
  Layers,
  LeepFrogSymbolLayerOverlapTiming,
  ::testing::ValuesIn(symbol_layer_timing_params),
  [](const ::testing::TestParamInfo<SymbolLayerOverlapTimingParams> info) {
    return info.param.name;
  }
);

TEST_P(LeepFrogSymbolLayerOverlapTiming, RegularKeycode) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_SYMB;

    LEEP_KEY_ROW(LR_BASE, 3,
      to_symb,
      KC_COMMA,
      ck_test
    )

    LEEP_KEY_ROW(LR_SYMB, 3,
      TK_0,
      KC_2,
      TK_1
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the other key
    k_KC_2.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(symbol_layer_timing_params.in_layer_duration);

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(symbol_layer_timing_params.out_layer_duration);

    // Release the other key
    k_KC_2.release();

    // Either expect an overlap result or just a symbol layer result
    if (symbol_layer_timing_params.expect_layer_only) {
      EXPECT_REPORT(driver, (KC_2));
      EXPECT_EMPTY_REPORT(driver);
    } else {
      EXPECT_REPORT(driver, (TO_SYMB_KEYCODE));
      EXPECT_EMPTY_REPORT(driver);
      EXPECT_REPORT(driver, (KC_COMMA));
      EXPECT_EMPTY_REPORT(driver);
    }
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlapTiming, CustomKeycode) {
    TestDriver driver;
    InSequence s;

    const uint16_t to_symb = TO_SYMB;
    const uint16_t custom_keycode = CK_ALTT;

    EXPECT_TRUE(custom_keycode > CUSTOM_KEYCODE_START);
    // TODO: couldn't get includes working to use below line instead of previuos line
    // EXPECT_TRUE(IS_CUSTOM_KEYCODE(custom_keycode));

    LEEP_KEY_ROW(LR_BASE, 3,
      to_symb,
      KC_X,
      ck_test
    )

    LEEP_KEY_ROW(LR_SYMB, 3,
      TK_0,
      custom_keycode,
      TK_1
    )

    // Press the symbol layer key
    k_to_symb.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Press the other key
    k_custom_keycode.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(symbol_layer_timing_params.in_layer_duration);

    // Release the symbol layer key
    k_to_symb.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(symbol_layer_timing_params.out_layer_duration);

    // Release the other key
    k_custom_keycode.release();
    if (symbol_layer_timing_params.expect_layer_only) {
      EXPECT_REPORT(driver, (KC_RCTL));
      EXPECT_REPORT(driver, (KC_RCTL, KC_RSFT));
      EXPECT_REPORT(driver, (KC_RCTL, KC_RSFT, KC_T));
      EXPECT_REPORT(driver, (KC_RCTL, KC_RSFT));
      EXPECT_REPORT(driver, (KC_RCTL));
      EXPECT_EMPTY_REPORT(driver);
    } else {
      EXPECT_REPORT(driver, (TO_SYMB_KEYCODE));
      EXPECT_EMPTY_REPORT(driver);
      EXPECT_REPORT(driver, (KC_X));
      EXPECT_EMPTY_REPORT(driver);
    }
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/***********************
* One hand layer tests *
************************/

struct OneHandLayerParams {
  std::string name;
  uint16_t    combo_keycode_1;
  uint16_t    combo_keycode_2;
  uint16_t    quick_keycode;
};


class LeepFrogOneHandLayer : public ::testing::WithParamInterface<OneHandLayerParams>, public TestFixture {
protected:
  OneHandLayerParams one_hand_layer_params;

  void SetUp() override {
    one_hand_layer_params = GetParam();
  }
};

static const OneHandLayerParams one_hand_layer_params[] = {
  OneHandLayerParams{
    "OH_LEFT",
    KC_RSFT,
    KC_F,
    KC_SLASH,
  },
  OneHandLayerParams{
    "OH_RIGHT",
    KC_SPACE,
    KC_J,
    KC_X,
  },
};

INSTANTIATE_TEST_CASE_P(
  Layers,
  LeepFrogOneHandLayer,
  ::testing::ValuesIn(one_hand_layer_params),
  [](const ::testing::TestParamInfo<OneHandLayerParams> info) {
    return info.param.name;
  }
);

TEST_P(LeepFrogOneHandLayer, QuickOneHandLayerPressesKey) {
    TestDriver driver;
    InSequence s;

    const uint16_t combo_keycode_1 = one_hand_layer_params.combo_keycode_1;
    const uint16_t combo_keycode_2 = one_hand_layer_params.combo_keycode_2;

    LEEP_KEY_ROW(0, 3,
      combo_keycode_1,
      combo_keycode_2,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      KC_1,
      KC_2,
      KC_3
    )

    // Activate the combo one hand left layer
    k_combo_keycode_1.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    k_combo_keycode_2.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM + COMBO_TERM - 3);

    // Release the combo one hand left layer
    k_combo_keycode_2.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    k_combo_keycode_1.release();
    EXPECT_REPORT(driver, (one_hand_layer_params.quick_keycode)); // This should be '/' because it was quick
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_P(LeepFrogOneHandLayer, LongOneHandLayerDoesNotPressKey) {
    TestDriver driver;
    InSequence s;

    const uint16_t combo_keycode_1 = one_hand_layer_params.combo_keycode_1;
    const uint16_t combo_keycode_2 = one_hand_layer_params.combo_keycode_2;

    LEEP_KEY_ROW(0, 3,
      combo_keycode_1,
      combo_keycode_2,
      ck_test
    )

    LEEP_KEY_ROW(1, 3,
      KC_1,
      KC_2,
      KC_3
    )

    // Activate the combo one hand left layer
    k_combo_keycode_1.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    k_combo_keycode_2.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM + COMBO_TERM);

    // Release the combo one hand left layer
    k_combo_keycode_2.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    k_combo_keycode_1.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}


/*********************
* Symbol layer tests *
**********************/

struct SymbolLayerOverlapParams {
  std::string name;
  uint16_t    symbol_keycode;
  uint8_t     layer;
  uint16_t    expected_tap_keycode;
};


class LeepFrogSymbolLayerOverlap : public ::testing::WithParamInterface<SymbolLayerOverlapParams>, public TestFixture {
protected:
  SymbolLayerOverlapParams symbol_layer_params;

  void SetUp() override {
    symbol_layer_params = GetParam();
  }
};

static const SymbolLayerOverlapParams symbol_layer_params[] = {
  SymbolLayerOverlapParams{
    "SYMB",
    TO_SYMB,
    LR_SYMB,
    TO_SYMB_KEYCODE,
  },
  SymbolLayerOverlapParams{
    "ALT",
    TO_ALT,
    LR_ALT,
    TO_ALT_KEYCODE,
  },
};

INSTANTIATE_TEST_CASE_P(
  Layers,
  LeepFrogSymbolLayerOverlap,
  ::testing::ValuesIn(symbol_layer_params),
  [](const ::testing::TestParamInfo<SymbolLayerOverlapParams> info) {
    return info.param.name;
  }
);

TEST_P(LeepFrogSymbolLayerOverlap, SingleTap) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;

  // TODO: Confirm these in CK_TEST logic in main.c
  // EXPECT_TRUE(symbol_handler.resolved_first_symb_press);
  // EXPECT_FALSE(symbol_handler.first_symb_press);

  LEEP_KEY_ROW(0, 2,
    to_symb,
    ck_test
  )

  LEEP_KEY_ROW_ONLY(symbol_layer_params.layer, 2,
    to_symb,
    TK_0
  )

  EXPECT_FALSE(IS_LAYER_ON(symbol_layer_params.layer));

  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_REPORT(driver, (symbol_layer_params.expected_tap_keycode));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_FALSE(IS_LAYER_ON(symbol_layer_params.layer));

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, SingleTapInLayer) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;

  // TODO: Confirm these in CK_TEST logic in main.c
  // EXPECT_TRUE(symbol_handler.resolved_first_symb_press);
  // EXPECT_FALSE(symbol_handler.first_symb_press);

  LEEP_KEY_ROW(0, 3,
    to_symb,
    KC_A,
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 3,
    TK_0,
    KC_1,
    TK_1
  )

  EXPECT_FALSE(IS_LAYER_ON(symbol_layer_params.layer));

  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Press a regular key
  k_KC_1.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Release a regular key
  k_KC_1.release();
  EXPECT_REPORT(driver, (KC_1));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_FALSE(IS_LAYER_ON(symbol_layer_params.layer));

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, TwoSeparateKeyTapsInLayer) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;

  // TODO: Confirm these in CK_TEST logic in main.c
  // EXPECT_TRUE(symbol_handler.resolved_first_symb_press);
  // EXPECT_FALSE(symbol_handler.first_symb_press);

  LEEP_KEY_ROW(0, 4,
    to_symb,
    KC_A,
    KC_B,
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 4,
    TK_0,
    KC_1,
    KC_2,
    TK_1
  )

  EXPECT_FALSE(IS_LAYER_ON(symbol_layer_params.layer));

  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Press the first key
  k_KC_1.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Release the first key
  k_KC_1.release();
  EXPECT_REPORT(driver, (KC_1));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Press the second key
  k_KC_2.press();
  EXPECT_REPORT(driver, (KC_2));
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Release the second key
  k_KC_2.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_TRUE(IS_LAYER_ON(symbol_layer_params.layer));

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  EXPECT_FALSE(IS_LAYER_ON(symbol_layer_params.layer));

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, SingleTapAfterAmbiguousTap) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;

  // TODO: Confirm these in CK_TEST logic in main.c
  // EXPECT_TRUE(symbol_handler.resolved_first_symb_press);
  // EXPECT_FALSE(symbol_handler.first_symb_press);

  LEEP_KEY_ROW(0, 3,
    to_symb,
    KC_W,
    ck_test
  )

  LEEP_KEY_ROW_ONLY(symbol_layer_params.layer, 3,
    to_symb,
    KC_X,
    TK_0
  )

  // First do a cross-over
  // Press the layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Tap other key
  k_KC_W.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  IDLE_FOR_AND_EXPECT_NOTHING(10);

  // Release the layer key
  k_to_symb.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_KC_W.release();
  EXPECT_REPORT(driver, (KC_X));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM * 10);
  RUN_ONE_SCAN_LOOP();

  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_REPORT(driver, (symbol_layer_params.expected_tap_keycode));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, HoldAndPressRegularKey) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;
  const uint16_t to_symb_0 = to_symb;

  LEEP_KEY_ROW(0, 3,
    to_symb,
    KC_X,
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 3,
    to_symb_0,
    KC_Y,
    TK_0
  )


  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_KC_X.press();
  EXPECT_NO_REPORT(driver); // No report since waiting to see if should press in symbol or non-symbol layer
  RUN_ONE_SCAN_LOOP();

  k_KC_X.release();
  EXPECT_REPORT(driver, (KC_Y));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, HoldAndPressRegularKey_DifferentPressKeyAndUnpressKey) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;
  const uint16_t to_symb_0 = to_symb;

  LEEP_KEY_ROW(0, 3,
    to_symb,
    KC_X,
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 3,
    to_symb_0,
    KC_Y,
    TK_0
  )


  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_KC_X.press();
  EXPECT_NO_REPORT(driver); // No report since waiting to see if should press in symbol or non-symbol layer
  RUN_ONE_SCAN_LOOP();

  // Note Y is released here but X is pressed above
  k_KC_Y.release();
  EXPECT_REPORT(driver, (KC_Y));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, OSMLogic) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;

  LEEP_KEY_ROW(0, 3,
    to_symb,
    KC_X,
    ck_test
  )

  LEEP_KEY_ROW_ONLY(symbol_layer_params.layer, 3,
    to_symb,
    KC_Y,
    TK_0
  )


  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_KC_X.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_KC_X.release();
  EXPECT_REPORT(driver, (symbol_layer_params.expected_tap_keycode));
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (KC_X));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}


TEST_P(LeepFrogSymbolLayerOverlap, HoldSecondKey) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;
  const uint16_t to_scroll = TO_SCRR;

  LEEP_KEY_ROW(0, 4,
    to_symb,
    KC_0,
    KC_1,
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 4,
    TK_0,
    to_scroll,
    KC_2,
    TK_1
  )

  LEEP_KEY_ROW(LR_SCROLL, 4,
    TK_2,
    TK_3,
    KC_3,
    TK_4
  )


  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_scroll.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Unpress the symbol layer key
  k_KC_2.press();
  EXPECT_REPORT(driver, (KC_3));
  RUN_ONE_SCAN_LOOP();

  k_KC_3.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_scroll.release();
  RUN_ONE_SCAN_LOOP();

  k_to_symb.release();
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}


TEST_P(LeepFrogSymbolLayerOverlap, HoldSecondKey_AltTab) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;
  const uint16_t to_scroll = TO_SCRR;
  const uint16_t ck_atb = CK_ATB;

  LEEP_KEY_ROW(0, 4,
    to_symb,
    KC_0,
    KC_1,
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 4,
    TK_0,
    to_scroll,
    ck_atb,
    TK_1
  )

  LEEP_KEY_ROW(LR_SCROLL, 4,
    TK_2,
    TK_3,
    KC_X,
    TK_4
  )


  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_scroll.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Unpress the symbol layer key
  k_ck_atb.press();
  EXPECT_REPORT(driver, (KC_X));
  RUN_ONE_SCAN_LOOP();

  IDLE_FOR_AND_EXPECT_NOTHING(20 * TAPPING_TERM);
  RUN_ONE_SCAN_LOOP();

  k_ck_atb.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_scroll.release();
  RUN_ONE_SCAN_LOOP();

  k_to_symb.release();
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, ThirdKeyIsCombo) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_symb = symbol_layer_params.symbol_keycode;

  LEEP_KEY_ROW(0, 4,
    to_symb,
    KC_X,
    KC_J,  // Combo layer key
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 4,
    TK_0,
    KC_1,
    KC_5,
    TK_1
  )

  bool is_alt = (symbol_layer_params.layer == LR_ALT);

  // Press the symbol layer key
  k_to_symb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Press the non-combo key as the second key
  k_KC_1.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Press the non-combo key as the third key
  k_KC_5.press();
  EXPECT_REPORT(driver, (KC_1));
  // TODO: Why is this behavior different for alt vs symbol
  if (is_alt) {
    EXPECT_REPORT(driver, (KC_1, KC_5));
  }
  RUN_ONE_SCAN_LOOP();

  // Release the non-combo key as the second key
  k_KC_1.release();
  if (!is_alt) {
    EXPECT_REPORT(driver, (KC_1, KC_5));
  }
  EXPECT_REPORT(driver, (KC_5));
  RUN_ONE_SCAN_LOOP();

  // Release the non-combo key as the third key
  k_KC_5.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Unpress the symbol layer key
  k_to_symb.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_P(LeepFrogSymbolLayerOverlap, ShiftAsSecondKey) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_overlap_layer = symbol_layer_params.symbol_keycode;
  const uint16_t shift = KC_RSFT;

  LEEP_KEY_ROW(0, 4,
    to_overlap_layer,
    TK_0,
    KC_A,
    ck_test
  )

  LEEP_KEY_ROW(symbol_layer_params.layer, 4,
    TK_1,
    shift,
    KC_1,
    TK_2
  )


  // Press the layer key
  k_to_overlap_layer.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Press the shift key
  k_shift.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Press the other key
  k_KC_1.press();
  EXPECT_REPORT(driver, (KC_RSFT));
  EXPECT_REPORT(driver, (KC_RSFT, KC_1));
  RUN_ONE_SCAN_LOOP();

  k_KC_1.release();
  EXPECT_REPORT(driver, (KC_RSFT));
  RUN_ONE_SCAN_LOOP();

  k_shift.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_overlap_layer.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}



// TEST_P(LeepFrogSymbolLayerOverlap, OSMLogic_CustomKeycode) {
//   TestDriver driver;
//   InSequence s;

//   const uint16_t to_symb = symbol_layer_params.symbol_keycode;

//   LEEP_KEY_ROW(0, 3,
//     to_symb,
//     KC_X,
//     ck_test
//   )

//   LEEP_KEY_ROW_ONLY(symbol_layer_params.layer, 3,
//     to_symb,
//     KC_Y,
//     TK_0
//   )


//   // Press the symbol layer key
//   k_to_symb.press();
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   IDLE_FOR_AND_EXPECT_NOTHING(20 * TAPPING_TERM);
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   k_KC_X.press();
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   IDLE_FOR_AND_EXPECT_NOTHING(20 * TAPPING_TERM);
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   // Unpress the symbol layer key
//   k_to_symb.release();
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   IDLE_FOR_AND_EXPECT_NOTHING(20 * TAPPING_TERM);
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   k_KC_X.release();
//   EXPECT_REPORT(driver, (symbol_layer_params.expected_tap_keycode));
//   EXPECT_EMPTY_REPORT(driver);
//   EXPECT_REPORT(driver, (KC_X));
//   EXPECT_EMPTY_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   CONFIRM_RESET();
// }


/* TODO: Fix this test.

The test is failing due to test setup, but it works when doing this
on the actual keyboard. So appears to just be flaky test logic in QMK itself
*/
// TEST_P(LeepFrogSymbolLayerOverlap, SingleHold) {
//   TestDriver driver;
//   InSequence s;

//   const uint16_t to_symb = symbol_layer_params.symbol_keycode;

//   LEEP_KEY_ROW(0, 2,
//     to_symb,
//     ck_test
//   )

//   LEEP_KEY_ROW_ONLY(LR_SYMB, 2,
//     to_symb,
//     TK_0
//   )

//   // Press the symbol layer key
//   k_to_symb.press();
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM * 100);

//   // Unpress the symbol layer key
//   k_to_symb.release();
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   CONFIRM_RESET();
// }


/***************************
* Specific tap dance tests *
****************************/

// struct TapDanceParams {
//   std::string name;
//   uint16_t    tap_dance_keycode;
//   uint16_t    expected_key_tap;
//   uint16_t    expected_key_hold;
//   uint16_t    expected_layer_hold;
// };


// class LeepFrogTapDances : public ::testing::WithParamInterface<TapDanceParams>, public TestFixture {
// protected:
//   TapDanceParams tap_dance_params;

//   void SetUp() override {
//     tap_dance_params = GetParam();
//   }
// };

// static const TapDanceParams tap_dance_params[] = {
//   TapDanceParams{
//     "TO_ALT",
//     TO_ALT,
//     KC_SPACE,
//     _______,
//     LR_ALT,
//   },
//   // TapDanceParams{
//   //   "CK_SHFT",
//   //   CK_SHFT,
//   //   KC_ENTER,
//   //   KC_RSFT,
//   //   _______,
//   // },
// };

// INSTANTIATE_TEST_CASE_P(
//   Layers,
//   LeepFrogTapDances,
//   ::testing::ValuesIn(tap_dance_params),
//   [](const ::testing::TestParamInfo<TapDanceParams> info) {
//     return info.param.name;
//   }
// );

// TEST_P(LeepFrogTapDances, TapKey) {
//   TestDriver driver;
//   InSequence s;

//   const uint16_t tap_dance_keycode = tap_dance_params.tap_dance_keycode;

//   LEEP_KEY_ROW(0, 2,
//     tap_dance_keycode,
//     ck_test
//   )


//   // Press the tap dance key
//   k_tap_dance_keycode.press();
//   EXPECT_NO_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   // Unpress the tap dance key
//   k_tap_dance_keycode.release();
//   EXPECT_REPORT(driver, (tap_dance_params.expected_key_hold));
//   EXPECT_EMPTY_REPORT(driver);
//   RUN_ONE_SCAN_LOOP();

//   CONFIRM_RESET();
// }

struct SimpleTapDanceParams {
  std::string name;
  uint16_t    tap_dance_keycode;
  uint8_t     layer;
  uint16_t    tap_keycode;
};


class LeepFrogSimpleTapDance : public ::testing::WithParamInterface<SimpleTapDanceParams>, public TestFixture {
protected:
  SimpleTapDanceParams simple_tap_dance_params;

  void SetUp() override {
    simple_tap_dance_params = GetParam();
  }
};

static const SimpleTapDanceParams simple_tap_dance_params[] = {
  SimpleTapDanceParams{
    "TO_ALT",
    TO_ALT,
    LR_ALT,
    TO_ALT_KEYCODE,
  },
  SimpleTapDanceParams{
    "TO_CTRL",
    TO_CTRL,
    LR_CTRL,
    KC_ENTER,
  },
  SimpleTapDanceParams{
    "TO_SYMB",
    TO_SYMB,
    LR_SYMB,
    TO_SYMB_KEYCODE,
  },
};

INSTANTIATE_TEST_CASE_P(
  Layers,
  LeepFrogSimpleTapDance,
  ::testing::ValuesIn(simple_tap_dance_params),
  [](const ::testing::TestParamInfo<SimpleTapDanceParams> info) {
    return info.param.name;
  }
);

TEST_P(LeepFrogSimpleTapDance, IsolatedKeyTap) {
    TestDriver driver;
    InSequence s;

    const uint16_t td_kc = simple_tap_dance_params.tap_dance_keycode;

    LEEP_KEY_ROW(0, 2,
      td_kc,
      ck_test
    )

    LEEP_KEY_ROW(simple_tap_dance_params.layer, 2,
      TK_0,
      TK_1
    )

    k_td_kc.press();
    RUN_ONE_SCAN_LOOP();

    k_td_kc.release();
    EXPECT_REPORT(driver, (simple_tap_dance_params.tap_keycode));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_P(LeepFrogSimpleTapDance, TapKeySeparately) {
    TestDriver driver;
    InSequence s;

    const uint16_t td_kc = simple_tap_dance_params.tap_dance_keycode;

    LEEP_KEY_ROW(0, 3,
      td_kc,
      KC_E,
      ck_test
    )

    LEEP_KEY_ROW(simple_tap_dance_params.layer, 3,
      TK_0,
      KC_X,
      TK_1
    )

    k_KC_E.press();
    EXPECT_REPORT(driver, (KC_E));
    RUN_ONE_SCAN_LOOP();

    k_KC_E.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_td_kc.press();
    RUN_ONE_SCAN_LOOP();

    k_td_kc.release();
    EXPECT_REPORT(driver, (simple_tap_dance_params.tap_keycode));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_P(LeepFrogSimpleTapDance, OverlapKeyTap) {
    TestDriver driver;
    InSequence s;

    const uint16_t td_kc = simple_tap_dance_params.tap_dance_keycode;

    // TODO: Get this to work for LR_CTRL
    if (simple_tap_dance_params.layer == LR_CTRL) {
      GTEST_SKIP() << "TODO: Get this test to work for LR_CTRL";
      return;
    }

    LEEP_KEY_ROW(0, 3,
      td_kc,
      KC_E,
      ck_test
    )

    LEEP_KEY_ROW(simple_tap_dance_params.layer, 3,
      TK_0,
      KC_X,
      TK_1
    )

    k_KC_E.press();
    EXPECT_REPORT(driver, (KC_E));
    RUN_ONE_SCAN_LOOP();

    k_td_kc.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_E.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_td_kc.release();
    EXPECT_REPORT(driver, (simple_tap_dance_params.tap_keycode));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/******************
* Kill line tests *
******************/

TEST_F(LeepFrog, KillLine_ShiftMode_RunsKillAndYank) {
    TestDriver driver;
    InSequence s;

    uint16_t td_kill = CK_KILL;
    LEEP_KEY_ROW(0, 3,
      td_kill,
      KC_A,
      ck_test
    )

    // Enter shift mode directly; the shift-toggle tap dance itself isn't
    // what's under test here.
    EXPECT_REPORT(driver, (KC_RSFT));
    ToggleShift();
    VERIFY_AND_CLEAR(driver);

    // Tap (not hold) the kill-line key.
    k_td_kill.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_td_kill.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // The tap dance doesn't resolve on release alone (it's still waiting to
    // see if this becomes a double-tap); pressing another key interrupts it
    // and forces immediate resolution instead of waiting out TAPPING_TERM.
    // Since shift mode is active, that resolution should run the full
    // kill-and-yank sequence (ctrl+k, paste, enter) instead of a bare
    // ctrl+k -- the same sequence that holding the key runs -- and then the
    // interrupting key (A) is processed normally right after.
    k_KC_A.press();
    // Shift mode is turned off first (releasing RSFT), but that produces no
    // visible report on its own: RSFT was still held as a tap-dance "weak
    // mod" snapshot until cleared right after, so the next visible change is
    // ctrl+k itself.
    // ctrl+k
    EXPECT_REPORT(driver, (KC_RCTL));
    EXPECT_REPORT(driver, (KC_RCTL, KC_K));
    EXPECT_REPORT(driver, (KC_RCTL));
    EXPECT_EMPTY_REPORT(driver);
    // paste
    EXPECT_REPORT(driver, (KC_RSFT));
    EXPECT_REPORT(driver, (KC_RSFT, KC_INSERT));
    EXPECT_REPORT(driver, (KC_RSFT));
    EXPECT_EMPTY_REPORT(driver);
    // enter
    EXPECT_REPORT(driver, (KC_ENTER));
    EXPECT_EMPTY_REPORT(driver);
    // the interrupting key itself
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/*******************
* Ctrl+y key tests *
*******************/

TEST_F(LeepFrog, CtrlY_ShiftMode_PastesAndExitsShiftMode) {
    TestDriver driver;
    InSequence s;

    uint16_t ck_ctly = CK_CTLY;
    LEEP_KEY_ROW(0, 3,
      ck_ctly,
      KC_A,
      ck_test
    )

    EXPECT_REPORT(driver, (KC_RSFT));
    ToggleShift();
    VERIFY_AND_CLEAR(driver);

    k_ck_ctly.press();
    // Shift mode is turned off (releasing RSFT)
    EXPECT_EMPTY_REPORT(driver);
    // paste
    EXPECT_REPORT(driver, (KC_RSFT));
    EXPECT_REPORT(driver, (KC_RSFT, KC_INSERT));
    EXPECT_REPORT(driver, (KC_RSFT));
    EXPECT_EMPTY_REPORT(driver);
    // right arrow
    EXPECT_REPORT(driver, (KC_RIGHT));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    EXPECT_FALSE(IsShiftToggled());

    k_ck_ctly.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

TEST_F(LeepFrog, CtrlY_NotShiftMode_SendsCtrlY) {
    TestDriver driver;
    InSequence s;

    uint16_t ck_ctly = CK_CTLY;
    LEEP_KEY_ROW(0, 3,
      ck_ctly,
      KC_A,
      ck_test
    )

    k_ck_ctly.press();
    EXPECT_REPORT(driver, (KC_RCTL));
    EXPECT_REPORT(driver, (KC_RCTL, KC_Y));
    RUN_ONE_SCAN_LOOP();

    k_ck_ctly.release();
    EXPECT_REPORT(driver, (KC_RCTL));
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

/********************
* Alt feature tests *
*********************/

struct AltFeatureParams {
  std::string name;
  uint16_t    layer_keycode;
  uint8_t     layer;
};


class LeepFrogAltFeature : public ::testing::WithParamInterface<AltFeatureParams>, public TestFixture {
protected:
  AltFeatureParams alt_feature_params;

  void SetUp() override {
    alt_feature_params = GetParam();
  }
};

static const AltFeatureParams alt_feature_params[] = {
  AltFeatureParams{
    "ALT_LAYER",
    TO_ALT,
    LR_ALT,
  },
  AltFeatureParams{
    "SYMB_LAYER",
    TO_SYMB,
    LR_SYMB,
  },
  AltFeatureParams{
    "CTRL_LAYER",
    TO_CTRL,
    LR_CTRL,
  },
};

INSTANTIATE_TEST_CASE_P(
  Layers,
  LeepFrogAltFeature,
  ::testing::ValuesIn(alt_feature_params),
  [](const ::testing::TestParamInfo<AltFeatureParams> info) {
    return info.param.name;
  }
);

TEST_P(LeepFrogAltFeature, DeactivatesAltOnLayerChange) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_layer = alt_feature_params.layer_keycode;
  const uint16_t ck_atb = CK_ATB;

  LEEP_KEY_ROW(0, 3,
    to_layer,
    TK_0,
    ck_test
  )

  LEEP_KEY_ROW(alt_feature_params.layer, 3,
    TK_1,
    ck_atb,
    TK_2
  )

  // TODO: Remove this and logic for when it's true
  bool different = to_layer == TO_SYMB || to_layer == TO_ALT;

  // Press the layer key
  k_to_layer.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Tap the alt+tab key
  k_ck_atb.press();
  if (different) {
    EXPECT_NO_REPORT(driver);
  } else {
    EXPECT_REPORT(driver, (KC_RALT));
    EXPECT_REPORT(driver, (KC_RALT, KC_TAB));
  }
  RUN_ONE_SCAN_LOOP();

  k_ck_atb.release();
  if (different) {
    EXPECT_REPORT(driver, (KC_RALT));
    EXPECT_REPORT(driver, (KC_RALT, KC_TAB));
    EXPECT_REPORT(driver, (KC_RALT));
  } else {
    EXPECT_REPORT(driver, (KC_RALT));
  }
  RUN_ONE_SCAN_LOOP();

  // Release the layer key
  k_to_layer.release();
  EXPECT_EMPTY_REPORT(driver);

  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

// TODO: Change all test names to snake case

TEST_F(LeepFrog, DeactivatesAltOnLayerChangeWhenSymbolLayerOverlap) {
  TestDriver driver;
  InSequence s;

  const uint16_t to_overlap_layer = TO_SYMB;
  const uint16_t ck_atb = CK_ATB;

  LEEP_KEY_ROW(0, 3,
    to_overlap_layer,
    TK_0,
    ck_test
  )

  LEEP_KEY_ROW(LR_SYMB, 3,
    TK_1,
    ck_atb,
    TK_2
  )


  // Press the layer key
  k_to_overlap_layer.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Tap the alt+tab key
  k_ck_atb.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  IDLE_FOR_AND_EXPECT_NOTHING(10);

  // Release the layer key
  k_to_overlap_layer.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_ck_atb.release();
  EXPECT_REPORT(driver, (KC_RALT));
  EXPECT_REPORT(driver, (KC_RALT, KC_TAB));
  EXPECT_REPORT(driver, (KC_RALT));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

/******************************
* Simple custom keycode tests *
*******************************/

TEST_F(LeepFrog, CustomKeycode) {
  TestDriver driver;
  InSequence s;
  LEEP_KEY_ROW(0, 3,
    KC_A,
    ck_unbs,
    ck_test
  )

  k_ck_unbs.press();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_REPORT(driver, (KC_LCTL, KC_BACKSPACE));
  RUN_ONE_SCAN_LOOP();

  k_ck_unbs.release();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, CustomKeycodeHold) {
  TestDriver driver;
  InSequence s;
  LEEP_KEY_ROW(0, 3,
    KC_A,
    ck_unbs,
    ck_test
  )

  k_ck_unbs.press();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_REPORT(driver, (KC_LCTL, KC_BACKSPACE));
  RUN_ONE_SCAN_LOOP();

  IDLE_FOR_AND_EXPECT_NOTHING(10 * TAPPING_TERM);
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_ck_unbs.release();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, CustomKeycodeFromCtrl) {
  TestDriver driver;
  InSequence s;
  const uint16_t to_ctrl = TO_CTRL;
  LEEP_KEY_ROW(0, 3,
    to_ctrl,
    KC_B,
    ck_test
  )

  LEEP_KEY_ROW(LR_CTRL, 3,
    TK_0,
    ck_unbs,
    TK_1
  )

  k_to_ctrl.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_ck_unbs.press();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_REPORT(driver, (KC_LCTL, KC_BACKSPACE));
  RUN_ONE_SCAN_LOOP();

  k_ck_unbs.release();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_ctrl.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, CustomKeycodeFromAlt) {
  TestDriver driver;
  InSequence s;
  const uint16_t to_alt = TO_ALT;
  LEEP_KEY_ROW(0, 3,
    to_alt,
    KC_B,
    ck_test
  )

  LEEP_KEY_ROW(LR_ALT, 3,
    TK_0,
    ck_unbs,
    TK_1
  )

  k_to_alt.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_ck_unbs.press();
  // No report since alt has symbol layer overlap enabled and that needs to
  // wait to see if should press in symbol or non-symbol layer
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_ck_unbs.release();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_REPORT(driver, (KC_LCTL, KC_BACKSPACE));
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_alt.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

struct CtrlXLayerDeferredParams {
  std::string name;
  uint16_t    first_key;
};

class LeepFrogCtrlXLayerDeferred : public ::testing::WithParamInterface<CtrlXLayerDeferredParams>, public TestFixture {
protected:
  CtrlXLayerDeferredParams ctrl_x_layer_deferred_params;

  void SetUp() override {
    ctrl_x_layer_deferred_params = GetParam();
  }
};

// We want multiple test cases here to show this is key-agnostic;
// any arbitrary keycodes are fine.
static const CtrlXLayerDeferredParams ctrl_x_layer_deferred_params[] = {
  CtrlXLayerDeferredParams{"KC_A", KC_A},
  CtrlXLayerDeferredParams{"KC_B", KC_B},
  CtrlXLayerDeferredParams{"KC_1", KC_1},
};

INSTANTIATE_TEST_CASE_P(
  Layers,
  LeepFrogCtrlXLayerDeferred,
  ::testing::ValuesIn(ctrl_x_layer_deferred_params),
  [](const ::testing::TestParamInfo<CtrlXLayerDeferredParams> info) {
    return info.param.name;
  }
);

TEST_P(LeepFrogCtrlXLayerDeferred, SendsCtrlXThenProcessesSecondKeyNormally) {
  TestDriver driver;
  InSequence s;
  const uint16_t to_ctlx = TO_CTLX;
  const uint16_t first_key = ctrl_x_layer_deferred_params.first_key;
  LEEP_KEY_ROW(0, 3,
    to_ctlx,
    first_key,
    ck_test
  )

  // We want to verify that on the second key press we get both deferred Ctrl+X
  // and the pressed key itself processed normally.
  LEEP_KEY_ROW_ONLY(LR_CTRL_X, 3,
    TK_0,
    first_key,
    TK_1
  )

  k_to_ctlx.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_ctlx.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // First key after TO_CTLX should trigger deferred Ctrl+X.
  uint32_t start_time = timer_read32();
  k_first_key.press();
  EXPECT_REPORT(driver, (KC_RCTL));
  EXPECT_REPORT(driver, (KC_RCTL, KC_X));
  EXPECT_REPORT(driver, (KC_RCTL));
  EXPECT_EMPTY_REPORT(driver);
  EXPECT_REPORT(driver, (first_key));
  RUN_ONE_SCAN_LOOP();
  EXPECT_GE(timer_elapsed32(start_time), 30u);

  k_first_key.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, CtrlXLayer_JTriggersShiftModeAndSkipsDeferredCtrlX) {
  TestDriver driver;
  InSequence s;
  const uint16_t to_ctlx = TO_CTLX;
  const uint16_t first_key = KC_A;
  const uint16_t ck_tgsh = CK_TGSH;
  LEEP_KEY_ROW(0, 3,
    to_ctlx,
    first_key,
    ck_test
  )

  LEEP_KEY_ROW(LR_CTRL_X, 3,
    TK_0,
    ck_tgsh,
    TK_1
  )

  k_to_ctlx.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_ctlx.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // CK_TGSH should toggle shift mode, and deferred Ctrl+X should be skipped.
  k_first_key.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_first_key.release();
  EXPECT_REPORT(driver, (KC_RSFT));
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, CtrlXLayer_CopySkipsDeferredCtrlX) {
  TestDriver driver;
  InSequence s;
  const uint16_t to_ctlx = TO_CTLX;
  const uint16_t first_key = KC_A;
  const uint16_t ck_paste = CK_PASTE;
  LEEP_KEY_ROW(0, 3,
    to_ctlx,
    first_key,
    ck_test
  )

  LEEP_KEY_ROW(LR_CTRL_X, 3,
    TK_0,
    ck_paste,
    TK_1
  )

  k_to_ctlx.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_ctlx.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // CK_PASTE should be sent, and deferred Ctrl+X should be skipped.
  k_first_key.press();
  EXPECT_REPORT(driver, (KC_RSFT));
  EXPECT_REPORT(driver, (KC_RSFT, KC_INSERT));
  RUN_ONE_SCAN_LOOP();

  k_first_key.release();
  EXPECT_REPORT(driver, (KC_RSFT));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

// Regression tests for the oneshot layer used by ctrl+x chords (see
// leep_oneshot_v2.c). The oneshot used to track progress by blindly
// counting release events (1st release = the activating key, 2nd release
// = the action key), with no check on *which* key actually released. If
// some unrelated held key (e.g. the physical Ctrl key backing the
// ctrl-layer) released in between, it got miscounted and the LR_CTRL_X
// layer was deactivated before the action key (e.g. J) was ever pressed,
// so the action key fell through to a lower layer instead of CK_TGSH.
// This affected both relative orderings of the two unrelated releases
// identically, which both tests below cover.
TEST_F(LeepFrog, CtrlXLayer_XReleaseThenUnrelatedKeyReleaseBeforeAction) {
  TestDriver driver;
  InSequence s;
  const uint16_t ctrl_key = KC_LCTL;
  const uint16_t to_ctlx = TO_CTLX;
  const uint16_t action_key = KC_J;
  const uint16_t ck_tgsh = CK_TGSH;
  LEEP_KEY_ROW(0, 4,
    ctrl_key,
    to_ctlx,
    action_key,
    ck_test
  )

  LEEP_KEY_ROW(LR_CTRL_X, 4,
    TK_0,
    TK_1,
    ck_tgsh,
    TK_2
  )

  // Hold an unrelated key (standing in for the physical key that holds
  // the ctrl layer open) through the whole sequence.
  k_ctrl_key.press();
  EXPECT_REPORT(driver, (KC_LCTL));
  RUN_ONE_SCAN_LOOP();

  // Tap X (TO_CTLX), activating the LR_CTRL_X oneshot layer.
  k_to_ctlx.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_ctlx.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // Release the unrelated key *after* X, but still before the action key
  // is pressed. This is the second release seen since activation.
  k_ctrl_key.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // The action key should still resolve via LR_CTRL_X to CK_TGSH, not
  // fall through to the plain KC_J mapped on layer 0.
  k_action_key.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_action_key.release();
  EXPECT_REPORT(driver, (KC_RSFT));
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, CtrlXLayer_UnrelatedKeyReleaseThenXReleaseBeforeAction) {
  TestDriver driver;
  InSequence s;
  const uint16_t ctrl_key = KC_LCTL;
  const uint16_t to_ctlx = TO_CTLX;
  const uint16_t action_key = KC_J;
  const uint16_t ck_tgsh = CK_TGSH;
  LEEP_KEY_ROW(0, 4,
    ctrl_key,
    to_ctlx,
    action_key,
    ck_test
  )

  LEEP_KEY_ROW(LR_CTRL_X, 4,
    TK_0,
    TK_1,
    ck_tgsh,
    TK_2
  )

  k_ctrl_key.press();
  EXPECT_REPORT(driver, (KC_LCTL));
  RUN_ONE_SCAN_LOOP();

  // Tap X (TO_CTLX), activating the LR_CTRL_X oneshot layer.
  k_to_ctlx.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // This time release the unrelated key *before* X releases.
  k_ctrl_key.release();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_to_ctlx.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  // The action key should still resolve via LR_CTRL_X to CK_TGSH.
  k_action_key.press();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_action_key.release();
  EXPECT_REPORT(driver, (KC_RSFT));
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

/**********************
* Alt keycode delay   *
***********************
* Some remote desktop clients drop the Alt modifier if the base keycode
* arrives too quickly after it, so Alt-modified keys are delayed by
* LEEP_ALT_KEYCODE_DELAY_MS (quantum/action.c and
* users/leep-frog/v2/leep_alt_delay_v2.c).
*/

// Mirrors the value configured for LEEP_ALT_KEYCODE_DELAY_MS so test intent is
// clear without readers needing to go trace the macro's definition.
#define EXPECTED_LEEP_ALT_KEYCODE_DELAY_MS LEEP_ALT_KEYCODE_DELAY_MS

TEST_F(LeepFrog, AltKeycodeDelay_LeftAltKeymapEntryIsDelayed) {
  TestDriver driver;
  InSequence s;
  const uint16_t alt_d = LALT(KC_D);
  LEEP_KEY_ROW(0, 2, alt_d, ck_test)

  uint32_t start_time = timer_read32();
  k_alt_d.press();
  EXPECT_REPORT(driver, (KC_LALT));
  EXPECT_REPORT(driver, (KC_LALT, KC_D));
  RUN_ONE_SCAN_LOOP();
  EXPECT_GE(timer_elapsed32(start_time), (uint32_t)EXPECTED_LEEP_ALT_KEYCODE_DELAY_MS);

  k_alt_d.release();
  EXPECT_REPORT(driver, (KC_LALT));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, AltKeycodeDelay_RightAltKeymapEntryIsDelayed) {
  TestDriver driver;
  InSequence s;
  const uint16_t alt_d = RALT(KC_D);
  LEEP_KEY_ROW(0, 2, alt_d, ck_test)

  uint32_t start_time = timer_read32();
  k_alt_d.press();
  EXPECT_REPORT(driver, (KC_RALT));
  EXPECT_REPORT(driver, (KC_RALT, KC_D));
  RUN_ONE_SCAN_LOOP();
  EXPECT_GE(timer_elapsed32(start_time), (uint32_t)EXPECTED_LEEP_ALT_KEYCODE_DELAY_MS);

  k_alt_d.release();
  EXPECT_REPORT(driver, (KC_RALT));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, AltKeycodeDelay_NonAltModifierKeymapEntryIsNotDelayed) {
  TestDriver driver;
  InSequence s;
  const uint16_t ctrl_d = LCTL(KC_D);
  LEEP_KEY_ROW(0, 2, ctrl_d, ck_test)

  uint32_t start_time = timer_read32();
  k_ctrl_d.press();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_REPORT(driver, (KC_LCTL, KC_D));
  RUN_ONE_SCAN_LOOP();
  // Only the scan loop's own 1ms tick should have elapsed; a Ctrl-modified
  // key must not get the Alt-only delay.
  EXPECT_LT(timer_elapsed32(start_time), (uint32_t)EXPECTED_LEEP_ALT_KEYCODE_DELAY_MS);

  k_ctrl_d.release();
  EXPECT_REPORT(driver, (KC_LCTL));
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

TEST_F(LeepFrog, AltKeycodeDelay_RegisterCode16IsDelayed) {
  TestDriver driver;
  InSequence s;

  uint32_t start_time = timer_read32();
  EXPECT_REPORT(driver, (KC_RALT));
  EXPECT_REPORT(driver, (KC_RALT, KC_Q));
  register_code16(RALT(KC_Q));
  VERIFY_AND_CLEAR(driver);
  EXPECT_GE(timer_elapsed32(start_time), (uint32_t)EXPECTED_LEEP_ALT_KEYCODE_DELAY_MS);

  EXPECT_REPORT(driver, (KC_RALT));
  EXPECT_EMPTY_REPORT(driver);
  unregister_code16(RALT(KC_Q));
  VERIFY_AND_CLEAR(driver);
}

// Alt-tab mode registers KC_RALT (a plain modifier keycode) on its own, so it
// needs its own delay before the first tab (users/leep-frog/v2/leep_alt_v2.c).
TEST_F(LeepFrog, AltKeycodeDelay_AltTabModeDelaysFirstTabOnly) {
  TestDriver driver;
  InSequence s;
  const uint16_t ck_atb = CK_ATB;
  LEEP_KEY_ROW(0, 3, ck_atb, KC_A, ck_test)

  // First press starts alt-tab mode, so the tab is delayed.
  uint32_t start_time = timer_read32();
  k_ck_atb.press();
  EXPECT_REPORT(driver, (KC_RALT));
  EXPECT_REPORT(driver, (KC_RALT, KC_TAB));
  RUN_ONE_SCAN_LOOP();
  EXPECT_GE(timer_elapsed32(start_time), (uint32_t)EXPECTED_LEEP_ALT_KEYCODE_DELAY_MS);

  k_ck_atb.release();
  EXPECT_REPORT(driver, (KC_RALT));
  RUN_ONE_SCAN_LOOP();

  // Alt is already held, so subsequent tabs are not delayed.
  start_time = timer_read32();
  k_ck_atb.press();
  EXPECT_REPORT(driver, (KC_RALT, KC_TAB));
  RUN_ONE_SCAN_LOOP();
  EXPECT_LT(timer_elapsed32(start_time), (uint32_t)EXPECTED_LEEP_ALT_KEYCODE_DELAY_MS);

  k_ck_atb.release();
  EXPECT_REPORT(driver, (KC_RALT));
  RUN_ONE_SCAN_LOOP();

  // Pressing any other key ends alt-tab mode.
  k_KC_A.press();
  EXPECT_EMPTY_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  k_KC_A.release();
  EXPECT_NO_REPORT(driver);
  RUN_ONE_SCAN_LOOP();

  CONFIRM_RESET();
}

/***************
* Emoji layer *
***************/

TEST_F(LeepFrog, EmojiLayer_Hold) {
    TestDriver driver;
    InSequence s;

    uint16_t to_emoji = TO_EMOJI;
    LEEP_KEY_ROW(0, 3,
      to_emoji,
      KC_A,
      ck_test
    )

    LEEP_KEY_ROW(LR_EMOJI, 3,
      TK_0,
      KC_B,
      TK_1
    )

    // Press and hold the emoji key
    k_to_emoji.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Tap a key twice while holding (both should be in the emoji layer)
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();
    EXPECT_TRUE(IS_LAYER_ON(LR_EMOJI));

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Release the emoji key
    k_to_emoji.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    EXPECT_FALSE(IS_LAYER_ON(LR_EMOJI));

    // Next press is back in the base layer
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

class LeepFrogEmojiTapParamTest : public TestFixture, public ::testing::WithParamInterface<uint16_t> {};

TEST_P(LeepFrogEmojiTapParamTest, EmojiLayer_TapIsOneShot) {
    TestDriver driver;
    InSequence s;

    uint16_t to_emoji = TO_EMOJI;
    LEEP_KEY_ROW(0, 3,
      to_emoji,
      KC_A,
      ck_test
    )

    LEEP_KEY_ROW(LR_EMOJI, 3,
      TK_0,
      KC_B,
      TK_1
    )

    // Tap the emoji key
    k_to_emoji.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    k_to_emoji.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Optionally wait for the tap dance to finish (and reset) on its own
    if (GetParam()) {
      IDLE_FOR_AND_EXPECT_NOTHING(GetParam());
    }

    // Next key is in the emoji layer
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    EXPECT_FALSE(IS_LAYER_ON(LR_EMOJI));

    // Following key is back in the base layer
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}

INSTANTIATE_TEST_CASE_P(
  EmojiTap,
  LeepFrogEmojiTapParamTest,
  ::testing::Values(
    // Press the next key right away (interrupts the tap dance)
    0,
    // Press the next key after the tap dance times out (the emoji key has a
    // longer tapping term; see get_tapping_term)
    TAPPING_TERM + 101
  )
);

/*****************
* Tapping terms *
*****************/

// get_tapping_term receives keycodes (e.g. TD(TDK_...)), not tap dance indices,
// so make sure each per-key override actually matches its key.
TEST_F(LeepFrog, TappingTerm_PerKeyOverrides) {
    keyrecord_t record = {};

    EXPECT_EQ(get_tapping_term(CK_MDPS, &record), TAPPING_TERM + 50);
    EXPECT_EQ(get_tapping_term(TO_EMOJI, &record), TAPPING_TERM + 100);
    EXPECT_EQ(get_tapping_term(TD_A, &record), TAPPING_TERM + 30);

    // Keys without an override use the default.
    EXPECT_EQ(get_tapping_term(KC_A, &record), TAPPING_TERM);
    EXPECT_EQ(get_tapping_term(KC_E, &record), TAPPING_TERM);
}

// A slow tap (held past the default TAPPING_TERM, but within the emoji key's
// longer term) should still activate the one-shot emoji layer.
TEST_F(LeepFrog, EmojiLayer_SlowTapIsOneShot) {
    TestDriver driver;
    InSequence s;

    uint16_t to_emoji = TO_EMOJI;
    LEEP_KEY_ROW(0, 3,
      to_emoji,
      KC_A,
      ck_test
    )

    LEEP_KEY_ROW(LR_EMOJI, 3,
      TK_0,
      KC_B,
      TK_1
    )

    k_to_emoji.press();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    IDLE_FOR_AND_EXPECT_NOTHING(TAPPING_TERM + 50);

    k_to_emoji.release();
    EXPECT_NO_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    // Next key is in the emoji layer
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_B));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();
    EXPECT_FALSE(IS_LAYER_ON(LR_EMOJI));

    // Following key is back in the base layer
    k_KC_A.press();
    EXPECT_REPORT(driver, (KC_A));
    RUN_ONE_SCAN_LOOP();

    k_KC_A.release();
    EXPECT_EMPTY_REPORT(driver);
    RUN_ONE_SCAN_LOOP();

    CONFIRM_RESET();
}
