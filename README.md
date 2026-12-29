# ESP Blockgame

A small falling blocks game for a 16x32 WS2812B LED matrix, driven by an ESP32-C3
(or ESP8266) and three buttons.

Version 1.0

## Features

- 7 different pieces, move and rotate (the piece is shifted away from a wall if needed)
- Fast drop by holding the rotate button, or with an optional 4th button
- Playfield 10 x 23, preview of the next piece, line counter
- Speed increases every 10 lines
- Demo mode: after 2 minutes without input the controller plays by itself
- Matrix wiring is configurable (position of LED 0, direction, color order)

## Hardware

| Part | Note |
|---|---|
| ESP32-C3 board (or ESP8266: NodeMCU, D1 mini) | |
| WS2812B matrix, 16 x 32, serpentine wiring | a single panel, mounted upright; tiled panels are not supported |
| 3 push buttons (optional: a 4th one) | |
| Level shifter 3.3 V to 5 V, e.g. 74AHCT125 | MOSFET based "I2C level shifters" are too slow |
| 5 V power supply, 3 A | the software limits the matrix to 2 A |

### Wiring

| Signal | ESP32-C3 | ESP8266 |
|---|---|---|
| Matrix data (via level shifter) | GPIO4 | GPIO4 (D2) |
| Button left | GPIO5 | GPIO5 (D1) |
| Button rotate | GPIO6 | GPIO12 (D6) |
| Button right | GPIO7 | GPIO13 (D7) |
| Button fast drop (optional) | GPIO10 | GPIO14 (D5) |

- Buttons connect the pin to GND. No resistors needed (internal pull-ups).
- Power the matrix directly from the 5 V supply. Connect the grounds of supply,
  matrix and controller.
- While the board is connected to USB, do not feed the 5 V supply into the board.

## Installation

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Add the board package:
   - ESP32: add `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
     to *Additional boards manager URLs*, then install **esp32 by Espressif Systems**.
   - ESP8266: add `https://arduino.esp8266.com/stable/package_esp8266com_index.json`,
     then install **esp8266 by ESP8266 Community**.
3. Install the library **FastLED** (Library Manager).
4. Open `ESP_Blockgame/ESP_Blockgame.ino`.
5. Select the board. ESP32-C3: **ESP32C3 Dev Module** with **USB CDC On Boot: Enabled**.
6. Adjust `config.h` (see below) and upload.

On ESP8266 change the button pins in `config.h` to the values from the wiring table.

## Matrix setup

Set `TEST_MODE` to `1` in `config.h` and upload.

1. A running light starts at LED 0:

   | You see | Setting |
   |---|---|
   | corner with the white LED | `LED0_CORNER` |
   | blue LEDs start sideways | `LED_DIRECTION DIR_HORIZONTAL` |
   | blue LEDs start up or down | `LED_DIRECTION DIR_VERTICAL` |

2. Then a test picture appears. It is correct if red is top left, green top right,
   blue bottom left and the white **F** reads normally.
3. Each button lights a yellow square and is reported on the serial monitor (115200 baud).

Set `TEST_MODE` back to `0` and upload.

## Settings (`config.h`)

| Setting | Meaning | Default |
|---|---|---|
| `LED0_CORNER` | corner of LED 0 | `CORNER_TOP_LEFT` |
| `LED_DIRECTION` | strip direction from LED 0 | `DIR_HORIZONTAL` |
| `COLOR_ORDER` | `GRB` or `RGB` | `GRB` |
| `BRIGHTNESS` | 0 to 255 | 40 |
| `MAX_MILLIAMPS` | current limit | 2000 |
| `PIN_...` | GPIO numbers; `PIN_DROP -1` disables the 4th button | see wiring |
| `DEMO_AFTER_SECONDS` | idle time before the demo | 120 |
| `TEST_MODE` | 1 = matrix and button test | 0 |

Speed, button repeat and piece colors are constants in the `.ino` file.

## How to play

| Button | Action |
|---|---|
| left / right | move, hold to repeat |
| rotate (short) | rotate clockwise |
| rotate (hold) | fast drop |
| fast drop (optional) | fast drop while held |

After game over, press any button to start again.

**Demo mode:** a blue dot in the bottom right corner shows that the demo is running.
Any button ends it and starts a new game.

## Code overview

| File | Content |
|---|---|
| `ESP_Blockgame/ESP_Blockgame.ino` | buttons, drawing, timing, test mode |
| `ESP_Blockgame/config.h` | all settings |
| `ESP_Blockgame/matrix.h` | pixel position to LED number |
| `ESP_Blockgame/game.h` | game rules |
| `ESP_Blockgame/demo.h` | computer player |
| `tests/test.cpp` | tests for `matrix.h`, `game.h`, `demo.h` |

The demo player tries every rotation and column for the current piece and rates the
result: full lines count in favor, stack height, holes and an uneven surface count
against it.

Run the tests on a PC:

```bash
c++ -std=c++17 -I ESP_Blockgame tests/test.cpp -o /tmp/blockgame_test && /tmp/blockgame_test
```

## Troubleshooting

| Problem | What to try |
|---|---|
| Compile errors inside FastLED | Reinstall FastLED. Keep the sketchbook folder out of cloud sync folders, which can mix file versions. |
| Nothing lights up | check data pin, common ground and level shifter |
| Red and green swapped | `COLOR_ORDER RGB` |
| Picture mirrored or scrambled | run the matrix setup again |
| Flicker | use a fast level shifter (74AHCT125 / 74HCT245) |
| ESP32-C3 has no serial port | hold BOOT while plugging in, enable USB CDC On Boot |

## Status

- Developed with ESP32 board package 3.3.12 and FastLED 3.10.10 on an ESP32-C3.
- ESP8266 support has **not been tested on hardware**.

## License

[GNU General Public License v3.0](LICENSE). Copyright (C) 2026 suriport.
This program comes without any warranty.
