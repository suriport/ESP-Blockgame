// SPDX-License-Identifier: GPL-3.0-only
// Tests for the parts without hardware. Run from the repository root:
//   c++ -std=c++17 -I ESP_Blockgame tests/test.cpp -o /tmp/test && /tmp/test
#include <cstdio>
#include <cstdlib>
#include "matrix.h"
#include "game.h"
#include "demo.h"

static int errors = 0;
#define CHECK(cond, text) do { if (!(cond)) { printf("FAIL: %s\n", text); errors++; } } while (0)

static void clearField(Game &g) {
  for (int y = 0; y < FIELD_H; y++)
    for (int x = 0; x < FIELD_W; x++) g.field[y][x] = 0;
}

// Every LED is hit exactly once and neighbors on the strip are neighbors on screen
static void testMatrix() {
  for (int c = 0; c < 4; c++)
    for (int d = 0; d < 2; d++) {
      int px[NUM_LEDS], py[NUM_LEDS], hits[NUM_LEDS] = {0};
      for (int y = 0; y < MATRIX_HEIGHT; y++)
        for (int x = 0; x < MATRIX_WIDTH; x++) {
          int i = ledIndex(x, y, (Corner)c, (Direction)d);
          CHECK(i >= 0 && i < NUM_LEDS, "LED index out of range");
          if (i < 0 || i >= NUM_LEDS) continue;
          hits[i]++;
          px[i] = x;
          py[i] = y;
        }
      for (int i = 0; i < NUM_LEDS; i++) CHECK(hits[i] == 1, "LED not hit exactly once");
      for (int i = 1; i < NUM_LEDS; i++)
        CHECK(abs(px[i] - px[i - 1]) + abs(py[i] - py[i - 1]) == 1, "serpentine broken");
    }
}

static void testPieces() {
  for (int p = 0; p < PIECES; p++)
    for (int r = 0; r < 4; r++) {
      bool used[4][4] = {};
      for (int i = 0; i < 4; i++) {
        int x, y;
        pieceCell(p, r, i, x, y);
        CHECK(x >= 0 && y >= 0 && x < SHAPES[p].n && y < SHAPES[p].n, "cell outside box");
        CHECK(!used[y][x], "cell used twice");
        used[y][x] = true;
      }
    }
}

static void testMovement() {
  Game g;
  g.start(7);
  g.piece = 1;                              // square
  g.x = 4;
  g.y = 0;
  while (g.move(-1)) {}
  CHECK(g.x == 0, "left wall");
  while (g.move(+1)) {}
  CHECK(g.x == FIELD_W - 2, "right wall");
  int steps = 0;
  while (g.fall()) steps++;
  CHECK(steps == FIELD_H - 2, "square falls to the floor");
  CHECK(g.field[FIELD_H - 1][FIELD_W - 1] == 2, "square locked at the bottom");

  // Rotation next to the right wall shifts the piece
  g.start(9);
  g.piece = 0;                              // bar, vertical in the last column
  g.rotation = 1;
  g.x = 7;
  g.y = 0;
  CHECK(g.rotate(), "rotation at the wall");
  CHECK(g.fits(0, g.rotation, g.x, g.y), "rotated bar fits");
}

static void testLines() {
  Game g;
  g.start(5);
  clearField(g);
  for (int y = FIELD_H - 4; y < FIELD_H; y++)
    for (int x = 0; x < FIELD_W - 1; x++) g.field[y][x] = 2;
  g.field[FIELD_H - 5][0] = 6;              // marker on top
  g.piece = 0;
  g.rotation = 1;                           // vertical bar in the last column
  g.x = FIELD_W - 3;
  g.y = 0;
  while (g.fall()) {}
  CHECK(g.lines == 4, "four lines counted");
  CHECK(g.field[FIELD_H - 1][0] == 6, "marker moved down by four");
  g.lines = 10;
  CHECK(g.level() == 1, "level 1 after ten lines");
}

static void testDemo() {
  Game g;
  g.start(2025);
  DemoTarget t = {0, 0};
  int planned = -1, totalLines = 0, pieces = 0;
  while (pieces < 5000) {
    if (g.over) {
      totalLines += g.lines;
      g.start(g.seed);
      planned = -1;
      continue;
    }
    if (planned != g.pieceCount) {
      planned = g.pieceCount;
      pieces++;
      if (!planDemoMove(g, t)) {
        t.rotation = g.rotation;
        t.x = g.x;
      }
    }
    if (g.rotation != t.rotation) {
      if (!g.rotate()) t.rotation = g.rotation;
      g.fall();
    } else if (g.x != t.x) {
      if (!g.move(g.x < t.x ? 1 : -1)) t.x = g.x;
      g.fall();
    } else {
      while (g.fall()) {}
    }
  }
  totalLines += g.lines;
  printf("Demo player: %d pieces, %d lines\n", pieces, totalLines);
  CHECK(totalLines > 1000, "demo player clears lines");
}

int main() {
  testMatrix();
  testPieces();
  testMovement();
  testLines();
  testDemo();
  printf("Errors: %d\n", errors);
  return errors != 0;
}
