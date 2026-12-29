// ESP Blockgame - a falling blocks game for a 16x32 WS2812B matrix
// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 suriport
//
// Runs on ESP32-C3 and ESP8266. All settings are in config.h.
#include <FastLED.h>
#include "config.h"
#include "matrix.h"
#include "game.h"
#include "demo.h"

#define GAME_VERSION "1.0"

// Start value for the random generator
uint32_t randomSeedValue() {
#if defined(ESP8266)
  // The ESP8266 random generator is weak without Wi-Fi, so we mix in the
  // time and the open analog input.
  return RANDOM_REG32 ^ (micros() * 2654435761UL) ^ ((uint32_t)analogRead(A0) << 16);
#else
  return esp_random();                  // ESP32: hardware random generator
#endif
}

CRGB leds[NUM_LEDS];

// Sets one pixel. Pixels outside the matrix are ignored.
void setPixel(int x, int y, CRGB color) {
  if (x < 0 || x >= MATRIX_WIDTH || y < 0 || y >= MATRIX_HEIGHT) return;
  leds[XY(x, y)] = color;
}

void fillBox(int x, int y, int w, int h, CRGB color) {
  for (int dy = 0; dy < h; dy++)
    for (int dx = 0; dx < w; dx++)
      setPixel(x + dx, y + dy, color);
}

#if TEST_MODE

const int CHASE_LEDS = 64;              // number of LEDs shown by the chase
const unsigned long STEP_MS = 100;      // time per LED
const unsigned long CHASE_MS = CHASE_LEDS * STEP_MS + 2000;
const unsigned long PICTURE_MS = 8000;

// Part 1: LEDs in strip order, without XY()
void showChase(unsigned long t) {
  int last = min((int)(t / STEP_MS), CHASE_LEDS - 1);
  for (int i = 1; i <= last; i++) leds[i] = CRGB(0, 0, 120);
  leds[0] = CRGB::White;                // LED 0 is white
}

// Part 2: test picture using XY(), checks the settings
void showTestPicture() {
  fillBox(0, 0, 3, 3, CRGB::Red);                               // top left
  fillBox(MATRIX_WIDTH - 3, 0, 3, 3, CRGB::Green);              // top right
  fillBox(0, MATRIX_HEIGHT - 3, 3, 3, CRGB::Blue);              // bottom left
  // A big F in the middle: mirrored pictures are easy to spot
  fillBox(5, 10, 2, 11, CRGB::White);
  fillBox(7, 10, 5, 2, CRGB::White);
  fillBox(7, 14, 3, 2, CRGB::White);
}

void testLoop() {
  static bool wasPressed[4] = { false, false, false, false };
  const int pins[4] = { PIN_LEFT, PIN_ROTATE, PIN_RIGHT, PIN_DROP };
  const char *names[4] = { "left", "rotate", "right", "drop" };

  unsigned long t = millis() % (CHASE_MS + PICTURE_MS);
  FastLED.clear();
  if (t < CHASE_MS) showChase(t);
  else showTestPicture();

  for (int i = 0; i < 4; i++) {
    if (pins[i] < 0) continue;                        // button not present
    bool pressed = digitalRead(pins[i]) == LOW;       // to GND = LOW
    if (pressed) fillBox(4 + i * 3, 26, 2, 2, CRGB::Yellow);
    if (pressed && !wasPressed[i]) {
      Serial.print("Button ");
      Serial.println(names[i]);
    }
    wasPressed[i] = pressed;
  }

  FastLED.show();
  delay(20);                            // also calms button bounce
}

#else   // ---------------- the game ----------------

// ---------- Screen layout ----------
// Columns 0 and 11 are the walls, the last row is the floor.
// The playfield sits between them. The line counter is above (rows 1 to 5).
const int FIELD_X = 1;                              // left column of the field
const int FIELD_Y = MATRIX_HEIGHT - 1 - FIELD_H;    // top row of the field
const int PREVIEW_X = 12;                           // preview right of the field
const int PREVIEW_Y = FIELD_Y;

const CRGB WALL_COLOR = CRGB(40, 40, 40);
const CRGB OVER_COLOR = CRGB(90, 0, 0);

// Piece colors, same order as SHAPES in game.h
const CRGB PIECE_COLORS[PIECES] = {
  CRGB(200, 0, 80),     // bar: pink
  CRGB(0, 40, 200),     // square: blue
  CRGB(220, 80, 0),     // tee: orange
  CRGB(0, 150, 150),    // skew right: turquoise
  CRGB(170, 140, 0),    // skew left: yellow
  CRGB(30, 160, 0),     // hook left: green
  CRGB(110, 0, 200),    // hook right: violet
};

// ---------- Timing (milliseconds) ----------
const unsigned long FALL_MS = 600;            // one cell down
const unsigned long FAST_MS = 50;             // fast drop
const unsigned long HOLD_FAST_MS = 300;       // hold rotate this long for fast drop
const unsigned long DEBOUNCE_MS = 30;         // ignore button bounce
const unsigned long REPEAT_START_MS = 250;    // holding: first repeat
const unsigned long REPEAT_MS = 100;          // holding: time between repeats
const unsigned long OVER_LOCK_MS = 1500;      // after game over: ignore buttons

// Fall time: shorter with every level (10 lines), at least 100 ms
unsigned long fallTime(int level) {
  long ms = (long)FALL_MS - level * 50L;
  return ms < 100 ? 100 : ms;
}

// ---------- Digits (3 wide, 5 high) for the counter ----------
// Each row is a 3 bit number: 1 = lit (left bit = left pixel)
const uint8_t DIGITS[10][5] = {
  { 7, 5, 5, 5, 7 },   // 0
  { 2, 6, 2, 2, 7 },   // 1
  { 7, 1, 7, 4, 7 },   // 2
  { 7, 1, 7, 1, 7 },   // 3
  { 5, 5, 7, 1, 1 },   // 4
  { 7, 4, 7, 1, 7 },   // 5
  { 7, 4, 7, 5, 7 },   // 6
  { 7, 1, 1, 2, 2 },   // 7
  { 7, 5, 7, 5, 7 },   // 8
  { 7, 5, 7, 1, 7 },   // 9
};
const int COUNTER_Y = 1;                      // top row of the counter
const CRGB COUNTER_COLOR = CRGB(90, 90, 90);

// Draws a number (at most 4 digits) centered at the top
void drawNumber(int number) {
  number %= 10000;
  int count = number >= 1000 ? 4 : number >= 100 ? 3 : number >= 10 ? 2 : 1;
  int w = count * 4 - 1;                        // 3 pixels per digit + 1 gap
  int x0 = (MATRIX_WIDTH - w) / 2;
  for (int d = count - 1; d >= 0; d--) {        // from right to left
    int digit = number % 10;
    number /= 10;
    for (int row = 0; row < 5; row++)
      for (int col = 0; col < 3; col++)
        if (DIGITS[digit][row] & (4 >> col))
          setPixel(x0 + d * 4 + col, COUNTER_Y + row, COUNTER_COLOR);
  }
}

// ---------- Buttons ----------
struct Button {
  int pin;
  bool down = false;                   // currently pressed?
  bool pressed = false;                // newly pressed in this pass
  bool repeated = false;               // repeat while held
  unsigned long since = 0;             // pressed since
  unsigned long lastChange = 0;
  unsigned long nextRepeat = 0;

  Button(int p) : pin(p) {}

  void update(unsigned long now) {
    pressed = false;
    repeated = false;
    if (pin < 0) return;                          // button not present
    bool raw = digitalRead(pin) == LOW;           // to GND = LOW
    if (raw != down && now - lastChange > DEBOUNCE_MS) {
      down = raw;
      lastChange = now;
      if (down) {
        pressed = true;
        since = now;
        nextRepeat = now + REPEAT_START_MS;
      }
    } else if (down && now >= nextRepeat) {
      repeated = true;
      nextRepeat = now + REPEAT_MS;
    }
  }

  unsigned long heldFor(unsigned long now) const {
    return down ? now - since : 0;
  }
};

Button btnLeft(PIN_LEFT);
Button btnRotate(PIN_ROTATE);
Button btnRight(PIN_RIGHT);
Button btnDrop(PIN_DROP);               // optional, pin -1 = not present

// ---------- Game state ----------
Game game;
unsigned long lastFall = 0;
unsigned long overSince = 0;
bool redraw = true;
unsigned long lastInput = 0;            // time of the last button press

void newGame() {
  game.start(randomSeedValue());
  lastFall = millis();
  redraw = true;
}

// ---------- Demo mode ----------
const unsigned long DEMO_STEP_MS = 80;        // time between two demo moves
const unsigned long DEMO_OVER_MS = 3000;      // game over in the demo stays this long

bool demoRunning = false;
DemoTarget demoTarget = { 0, 0 };
int demoPlannedPiece = -1;              // for which piece was demoTarget planned?
unsigned long demoLastStep = 0;

// Is the piece already in the planned position?
bool demoAligned() {
  return game.rotation == demoTarget.rotation && game.x == demoTarget.x;
}

void demoStep(unsigned long now) {
  if (demoPlannedPiece != game.pieceCount) {      // new piece: plan again
    demoPlannedPiece = game.pieceCount;
    if (!planDemoMove(game, demoTarget)) {
      demoTarget.rotation = game.rotation;
      demoTarget.x = game.x;
    }
  }
  if (now - demoLastStep < DEMO_STEP_MS) return;
  demoLastStep = now;

  if (game.rotation != demoTarget.rotation) {
    if (game.rotate()) redraw = true;
    else demoTarget.rotation = game.rotation;     // not possible: keep it
  } else if (game.x != demoTarget.x) {
    if (game.move(game.x < demoTarget.x ? +1 : -1)) redraw = true;
    else demoTarget.x = game.x;                   // not possible: keep it
  }
}

// ---------- Drawing ----------
// Draws one cell of the playfield. fx = left to right, fy = top to bottom.
void fieldPixel(int fx, int fy, CRGB color) {
  setPixel(FIELD_X + fx, FIELD_Y + fy, color);
}

void drawWalls() {
  for (int y = FIELD_Y - 1; y < MATRIX_HEIGHT; y++) {
    setPixel(FIELD_X - 1, y, WALL_COLOR);               // left wall
    setPixel(FIELD_X + FIELD_W, y, WALL_COLOR);         // right wall
  }
  for (int x = FIELD_X - 1; x <= FIELD_X + FIELD_W; x++)
    setPixel(x, FIELD_Y + FIELD_H, WALL_COLOR);         // floor
}

void drawGame() {
  FastLED.clear();
  drawWalls();
  drawNumber(game.lines);
  if (demoRunning)                                      // blue dot = demo
    setPixel(MATRIX_WIDTH - 1, MATRIX_HEIGHT - 1, CRGB(0, 0, 120));

  // Locked pieces
  for (int fy = 0; fy < FIELD_H; fy++)
    for (int fx = 0; fx < FIELD_W; fx++) {
      uint8_t value = game.field[fy][fx];
      if (value == 0) continue;
      fieldPixel(fx, fy, game.over ? OVER_COLOR : PIECE_COLORS[value - 1]);
    }

  if (!game.over) {
    // Falling piece
    for (int i = 0; i < 4; i++) {
      int cx, cy;
      pieceCell(game.piece, game.rotation, i, cx, cy);
      fieldPixel(game.x + cx, game.y + cy, PIECE_COLORS[game.piece]);
    }
    // Preview of the next piece
    for (int i = 0; i < 4; i++) {
      int cx, cy;
      pieceCell(game.nextPiece, 0, i, cx, cy);
      setPixel(PREVIEW_X + cx, PREVIEW_Y + cy, PIECE_COLORS[game.nextPiece]);
    }
  }
  FastLED.show();
}

void gameLoop() {
  unsigned long now = millis();
  btnLeft.update(now);
  btnRight.update(now);
  btnRotate.update(now);
  btnDrop.update(now);

  // Remember the last input (for the demo mode)
  if (btnLeft.down || btnRight.down || btnRotate.down || btnDrop.down) lastInput = now;
  bool anyPress = btnLeft.pressed || btnRight.pressed || btnRotate.pressed || btnDrop.pressed;

  if (demoRunning && anyPress) {
    // A button press ends the demo and starts a new game.
    // This press does not move anything yet.
    demoRunning = false;
    newGame();
    delay(10);
    return;
  }
  if (!demoRunning && now - lastInput > DEMO_AFTER_SECONDS * 1000UL) {
    demoRunning = true;
    newGame();
  }

  if (game.over) {
    // Game over: the picture stays.
    // Game: a button press restarts (the first moments are ignored, so that
    // a press during play does nothing). Demo: restarts by itself.
    if (redraw) drawGame();
    redraw = false;
    if (demoRunning) {
      if (now - overSince > DEMO_OVER_MS) newGame();
    } else if (anyPress && now - overSince > OVER_LOCK_MS) {
      newGame();
    }
    delay(10);
    return;
  }

  if (demoRunning) {
    demoStep(now);
  } else {
    if (btnLeft.pressed || btnLeft.repeated) {
      if (game.move(-1)) redraw = true;
    }
    if (btnRight.pressed || btnRight.repeated) {
      if (game.move(+1)) redraw = true;
    }
    if (btnRotate.pressed) {
      if (game.rotate()) redraw = true;
    }
  }

  // Fast drop: 4th button held, or rotate held for a while.
  // The demo drops fast as soon as the piece is in the planned position.
  unsigned long interval = fallTime(game.level());
  if (demoRunning) {
    if (demoAligned()) interval = FAST_MS;
  } else if (btnDrop.down || btnRotate.heldFor(now) > HOLD_FAST_MS) {
    interval = FAST_MS;
  }
  if (now - lastFall >= interval) {
    lastFall = now;
    game.fall();
    redraw = true;
    if (game.over) overSince = now;
  }

  if (redraw) {
    drawGame();
    redraw = false;
  }
  delay(10);
}

#endif

void setup() {
  Serial.begin(115200);
  Serial.println("ESP Blockgame " GAME_VERSION);
  pinMode(PIN_LEFT, INPUT_PULLUP);
  pinMode(PIN_ROTATE, INPUT_PULLUP);
  pinMode(PIN_RIGHT, INPUT_PULLUP);
  if (PIN_DROP >= 0) pinMode(PIN_DROP, INPUT_PULLUP);

  FastLED.addLeds<WS2812B, PIN_MATRIX, COLOR_ORDER>(leds, NUM_LEDS);
  FastLED.setBrightness(BRIGHTNESS);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);

  FastLED.clear();                      // delete the old picture
  FastLED.show();
#if !TEST_MODE
  newGame();
#endif
}

void loop() {
#if TEST_MODE
  testLoop();
#else
  gameLoop();
#endif
}
