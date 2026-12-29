// SPDX-License-Identifier: GPL-3.0-only
// Game rules without any hardware access (also runs on a PC).
#pragma once
#include <stdint.h>

const int FIELD_W = 10;    // playfield width
const int FIELD_H = 23;    // playfield height
const int PIECES = 7;      // number of different pieces

// A piece consists of 4 cells inside a small box (n x n).
// The numbers are (x, y) inside that box, y = 0 is the top.
struct Shape {
  int n;
  int cells[4][2];
};

const Shape SHAPES[PIECES] = {
  { 4, { {0, 1}, {1, 1}, {2, 1}, {3, 1} } },   // 0 = bar
  { 2, { {0, 0}, {1, 0}, {0, 1}, {1, 1} } },   // 1 = square
  { 3, { {1, 0}, {0, 1}, {1, 1}, {2, 1} } },   // 2 = tee
  { 3, { {1, 0}, {2, 0}, {0, 1}, {1, 1} } },   // 3 = skew right
  { 3, { {0, 0}, {1, 0}, {1, 1}, {2, 1} } },   // 4 = skew left
  { 3, { {0, 0}, {0, 1}, {1, 1}, {2, 1} } },   // 5 = hook left
  { 3, { {2, 0}, {0, 1}, {1, 1}, {2, 1} } },   // 6 = hook right
};

// Cell i (0..3) of a piece with the given rotation (0..3), position in the box.
// One clockwise rotation turns (x, y) into (n-1-y, x).
inline void pieceCell(int piece, int rotation, int i, int &x, int &y) {
  const Shape &s = SHAPES[piece];
  x = s.cells[i][0];
  y = s.cells[i][1];
  for (int r = 0; r < rotation; r++) {
    int nx = s.n - 1 - y;
    int ny = x;
    x = nx;
    y = ny;
  }
}

struct Game {
  uint8_t field[FIELD_H][FIELD_W];   // 0 = empty, otherwise piece number + 1
  int piece = 0;                     // the falling piece
  int rotation = 0;
  int x = 0, y = 0;                  // top left corner of the box in the field
  int nextPiece = 0;                 // preview
  bool over = false;                 // game over
  int lines = 0;                     // number of cleared lines
  int pieceCount = 0;                // counts the pieces (needed by the demo player)
  uint32_t seed = 1;                 // state of the random generator

  int randomBelow(int n) {           // simple random generator (xorshift)
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return (int)(seed % (uint32_t)n);
  }

  void start(uint32_t newSeed) {
    for (int fy = 0; fy < FIELD_H; fy++)
      for (int fx = 0; fx < FIELD_W; fx++) field[fy][fx] = 0;
    seed = newSeed ? newSeed : 1;
    over = false;
    lines = 0;
    pieceCount = 0;
    nextPiece = randomBelow(PIECES);
    spawn();
  }

  // The level rises every 10 lines
  int level() const { return lines / 10; }

  // Does the piece fit at this place? (inside the field, on free cells)
  bool fits(int p, int rot, int px, int py) const {
    for (int i = 0; i < 4; i++) {
      int cx, cy;
      pieceCell(p, rot, i, cx, cy);
      cx += px;
      cy += py;
      if (cx < 0 || cx >= FIELD_W || cy < 0 || cy >= FIELD_H) return false;
      if (field[cy][cx] != 0) return false;
    }
    return true;
  }

  void spawn() {
    piece = nextPiece;
    pieceCount++;
    nextPiece = randomBelow(PIECES);
    rotation = 0;
    x = (FIELD_W - SHAPES[piece].n) / 2;
    y = 0;
    if (!fits(piece, rotation, x, y)) over = true;
  }

  bool move(int dx) {
    if (over || !fits(piece, rotation, x + dx, y)) return false;
    x += dx;
    return true;
  }

  // Rotate clockwise. If there is no room next to a wall, the piece is
  // shifted sideways by 1 or 2 cells.
  bool rotate() {
    if (over) return false;
    int newRotation = (rotation + 1) % 4;
    const int offsets[5] = { 0, -1, 1, -2, 2 };
    for (int k = 0; k < 5; k++) {
      if (fits(piece, newRotation, x + offsets[k], y)) {
        rotation = newRotation;
        x += offsets[k];
        return true;
      }
    }
    return false;
  }

  // One cell down. Returns true if the piece moved.
  // If it cannot move, it is locked in place, full lines are removed
  // and the next piece starts.
  bool fall() {
    if (over) return false;
    if (fits(piece, rotation, x, y + 1)) {
      y++;
      return true;
    }
    lock();
    clearLines();
    spawn();
    return false;
  }

  void lock() {
    for (int i = 0; i < 4; i++) {
      int cx, cy;
      pieceCell(piece, rotation, i, cx, cy);
      field[y + cy][x + cx] = piece + 1;
    }
  }

  // Remove full lines, everything above moves down.
  // Returns the number of removed lines.
  int clearLines() {
    int cleared = 0;
    int fy = FIELD_H - 1;                  // check from bottom to top
    while (fy >= 0) {
      bool full = true;
      for (int fx = 0; fx < FIELD_W; fx++)
        if (field[fy][fx] == 0) full = false;
      if (!full) {
        fy--;
        continue;
      }
      // Move everything above this line down by one
      for (int row = fy; row > 0; row--)
        for (int fx = 0; fx < FIELD_W; fx++) field[row][fx] = field[row - 1][fx];
      for (int fx = 0; fx < FIELD_W; fx++) field[0][fx] = 0;
      cleared++;                           // fy stays: it now holds a new line
    }
    lines += cleared;
    return cleared;
  }
};
