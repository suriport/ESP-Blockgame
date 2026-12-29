// SPDX-License-Identifier: GPL-3.0-only
// Computer player for the demo mode (no hardware access, also runs on a PC).
//
// Idea: try every rotation and column for the current piece. Every final
// position gets a score, the best one wins.
#pragma once
#include "game.h"

struct DemoTarget {
  int rotation;
  int x;
};

// How good is this final position? Higher = better.
//  + full lines are good
//  - tall stacks are bad
//  - holes (empty cells below a filled cell) are very bad
//  - a jagged surface is bad
inline float rateDrop(const Game &g, int rot, int px, int py) {
  uint8_t b[FIELD_H][FIELD_W];
  for (int fy = 0; fy < FIELD_H; fy++)
    for (int fx = 0; fx < FIELD_W; fx++) b[fy][fx] = g.field[fy][fx];

  for (int i = 0; i < 4; i++) {            // put the piece into the copy
    int cx, cy;
    pieceCell(g.piece, rot, i, cx, cy);
    b[py + cy][px + cx] = 1;
  }

  // Which lines are full? (They would disappear.)
  bool full[FIELD_H];
  int fullCount = 0;
  for (int fy = 0; fy < FIELD_H; fy++) {
    full[fy] = true;
    for (int fx = 0; fx < FIELD_W; fx++)
      if (b[fy][fx] == 0) full[fy] = false;
    if (full[fy]) fullCount++;
  }

  // below[y] = number of not-full lines from row y downwards
  int below[FIELD_H + 1];
  below[FIELD_H] = 0;
  for (int fy = FIELD_H - 1; fy >= 0; fy--)
    below[fy] = below[fy + 1] + (full[fy] ? 0 : 1);

  int height[FIELD_W];
  int holes = 0;
  int sum = 0;
  for (int fx = 0; fx < FIELD_W; fx++) {
    height[fx] = 0;
    bool seen = false;
    for (int fy = 0; fy < FIELD_H; fy++) {
      if (full[fy]) continue;
      if (b[fy][fx] != 0) {
        if (!seen) {
          seen = true;
          height[fx] = below[fy];
        }
      } else if (seen) {
        holes++;
      }
    }
    sum += height[fx];
  }

  int bumps = 0;
  for (int fx = 0; fx + 1 < FIELD_W; fx++) {
    int d = height[fx] - height[fx + 1];
    bumps += d < 0 ? -d : d;
  }

  return -0.51f * sum + 0.76f * fullCount - 0.36f * holes - 0.18f * bumps;
}

// Finds the best position for the current piece.
// Returns false if no position is possible.
inline bool planDemoMove(const Game &g, DemoTarget &target) {
  bool found = false;
  float best = 0;
  for (int rot = 0; rot < 4; rot++) {
    for (int px = -2; px < FIELD_W; px++) {
      if (!g.fits(g.piece, rot, px, 0)) continue;
      int py = 0;
      while (g.fits(g.piece, rot, px, py + 1)) py++;   // let it drop
      float value = rateDrop(g, rot, px, py);
      if (!found || value > best) {
        found = true;
        best = value;
        target.rotation = rot;
        target.x = px;
      }
    }
  }
  return found;
}
