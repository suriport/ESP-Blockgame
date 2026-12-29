// SPDX-License-Identifier: GPL-3.0-only
// Converts a pixel (x, y) into the number of the LED on the strip.
// x = 0 is left, y = 0 is top.
#pragma once
#include <stdint.h>
#include "config.h"

const int MATRIX_WIDTH = 16;
const int MATRIX_HEIGHT = 32;
const int NUM_LEDS = MATRIX_WIDTH * MATRIX_HEIGHT;

enum Corner { CORNER_TOP_LEFT, CORNER_TOP_RIGHT, CORNER_BOTTOM_LEFT, CORNER_BOTTOM_RIGHT };
enum Direction { DIR_HORIZONTAL, DIR_VERTICAL };

inline int ledIndex(int x, int y, Corner corner, Direction direction) {
  // 1. Mirror so that we count from the corner that holds LED 0
  if (corner == CORNER_TOP_RIGHT || corner == CORNER_BOTTOM_RIGHT) x = MATRIX_WIDTH - 1 - x;
  if (corner == CORNER_BOTTOM_LEFT || corner == CORNER_BOTTOM_RIGHT) y = MATRIX_HEIGHT - 1 - y;

  // 2. Serpentine: every second row (or column) runs backwards
  if (direction == DIR_HORIZONTAL) {
    if (y % 2 == 1) x = MATRIX_WIDTH - 1 - x;
    return y * MATRIX_WIDTH + x;
  } else {
    if (x % 2 == 1) y = MATRIX_HEIGHT - 1 - y;
    return x * MATRIX_HEIGHT + y;
  }
}

// Short form using the settings from config.h
inline int XY(int x, int y) {
  return ledIndex(x, y, LED0_CORNER, LED_DIRECTION);
}
