// All settings in one place. Upload the sketch again after a change.
#pragma once

// ---------- Matrix ----------
// Where is LED 0? (looking at the matrix standing upright, 16 wide, 32 high)
//   CORNER_TOP_LEFT, CORNER_TOP_RIGHT, CORNER_BOTTOM_LEFT, CORNER_BOTTOM_RIGHT
#define LED0_CORNER      CORNER_TOP_LEFT

// In which direction does the strip run from LED 0? (always serpentine)
//   DIR_HORIZONTAL = rows of 16 LEDs
//   DIR_VERTICAL   = columns of 32 LEDs
#define LED_DIRECTION    DIR_HORIZONTAL

// If red and green are swapped: use RGB instead of GRB
#define COLOR_ORDER      GRB

// ---------- Power and brightness ----------
#define BRIGHTNESS         40    // 0 to 255
#define MAX_MILLIAMPS    2000    // current limit (for a 3 A power supply)

// ---------- Pins (GPIO numbers) ----------
// ESP32-C3: matrix 4, buttons 5, 6, 7, optional 10.
// ESP8266 (NodeMCU, D1 mini): matrix 4 (D2), buttons 5 (D1), 12 (D6), 13 (D7),
//   optional 14 (D5). Do not use GPIO0, 2, 15 (boot), GPIO16 (no pull-up),
//   GPIO6 to 11 (flash).
#define PIN_MATRIX          4
#define PIN_LEFT            5    // button to GND
#define PIN_ROTATE          6    // button to GND
#define PIN_RIGHT           7    // button to GND
#define PIN_DROP           -1    // optional 4th button (fast drop), to GND. -1 = none

// ---------- Game ----------
#define DEMO_AFTER_SECONDS 120   // idle time before the demo starts

// ---------- Test ----------
#define TEST_MODE           0    // 1 = check matrix and buttons, 0 = play
