# GrokFace for ESP32

![license](https://img.shields.io/badge/license-MIT-blue)
![platform](https://img.shields.io/badge/platform-ESP32%20%7C%20ESP8266-orange)
![displays](https://img.shields.io/badge/displays-GC9A01%20%7C%20ILI9341%20%7C%20ST7789%20%7C%20SSD1306-green)

![GrokFace hero](docs/media/hero.png)

A procedural avatar face engine for microcontrollers. Every frame is
computed from **state + time** — blinking, spring-driven squash, wandering
gaze, thinking dots — with **zero bitmaps and zero GIFs**.

Inspired by [ArvinYin1/grokbot-animation-anatomy](https://github.com/ArvinYin1/grokbot-animation-anatomy),
which reverse-engineers how the GrokBot avatar animates with procedural SVG
in the browser. This repo ports that *idea* to ESP32-class hardware as an
original, clean-room implementation (it does not contain the extracted
GrokBot animation data).

The character is original too: big **organic blob eyes** (not perfect
circles — slightly taller than wide, left and right subtly different, with
a soft hand-drawn bump), a **wavy cat-like mouth**, white on black. The
imperfection is deliberate; it is what makes the face feel alive instead
of geometric.

## Why procedural?

| Approach | Flash cost | Feels alive? | Custom character |
|---|---|---|---|
| Bitmap frames / GIF | tens–hundreds of KB per expression | loops visibly | redraw every frame |
| Lottie | needs a renderer + JSON | yes | re-export animation |
| **GrokFace (computed)** | **one header, ~7 KB** | **springs + blink + gaze** | **change a few numbers** |

## Supported hardware

Anything you can draw a filled circle on. Ready examples:

- **GC9A01 1.28" round TFT** 240×240 — pocket/Tamagotchi-style assistants
- **ILI9341 TFT** 320×240 — also the one to use in **Wokwi** simulation
- **SSD1306 OLED** 128×64 I2C — tiny monochrome builds
- ST7789 and other Adafruit_GFX panels work through the same adapter

Boards: ESP32, ESP32-S3, ESP32-C3, ESP8266 (any Arduino-core board).

## Quick start

```cpp
#include <Adafruit_GC9A01A.h>
#include "GrokFace.h"
#include "GrokFace_GFX.h"

Adafruit_GC9A01A tft(10, 9, 8);              // CS, DC, RST
GfxAdapter adapter{&tft, 0xFFFF, 0x0000, 1.0f, 120, 120};
grokface::Face face(makeCanvas(&adapter));

void setup() { tft.begin(); }
void loop() {
  face.setState(grokface::State::Idle);      // change state, face follows
  face.update(millis());
  delay(33);                                  // ~30 fps
}
```

## See it move

![Face animation: idle, thinking, speaking, happy](docs/media/face-demo.gif)

Every frame above is computed by the engine itself — rendered from the
same C++ code that runs on the ESP32, no mockups.

## States

![All eight states](docs/media/states.png)

| State | Look |
|---|---|
| `Idle` | blob eyes, wavy mouth, gaze wanders, blinks |
| `Listening` | eyes grow, focused on you |
| `Thinking` | eyes up, three thinking dots |
| `Speaking` | mouth opens with your audio level |
| `Happy` | chevron eyes ^ ^, little bounce |
| `Sleepy` | lids almost closed, slow breathing |
| `Surprised` | biggest eyes, small O mouth |
| `Sad` | lids down, mouth arcs downward |

Feed `face.setAudioLevel(0..1)` from your microphone while listening or
speaking and the mouth follows your voice.

## How it works

1. **State machine** picks targets (eye openness, gaze, smile, mouth).
2. **Springs** (semi-implicit Euler, like the original) move every value
   toward its target, so transitions overshoot and settle naturally.
3. **Blink** is a 0.26 s event, closed at 45% — the same timing the
   anatomy repo measured in GrokBot.
4. **Drawing** is five callbacks (clear, circle, rounded rect, line, arc)
   in a virtual 240×240 space. The GFX adapter scales it to your panel,
   which is why one codebase covers round TFTs and tiny OLEDs.

Custom character = change eye spacing/radius, the blob asymmetry, mouth
width, colour, or add a state. No assets to redraw. The default face is
white (`0xFFFF`) on black (`0x0000`); pass any RGB565 pair to the adapter.

## Wiring (GC9A01 + ESP32-S3)

| GC9A01 | ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| MOSI/SDA | GPIO11 |
| SCLK/SCL | GPIO12 |
| CS | GPIO10 |
| DC | GPIO9 |
| RST | GPIO8 |
| BL | 3V3 |

## Limitations

- Full-screen redraw each frame; on slow SPI panels keep 30 fps and a
  fast SPI clock. A framebuffer (PSRAM) removes flicker on ESP32-S3.
- This is a face engine, not a voice assistant: pair it with your own
  mic/speaker/cloud brain (INMP441 + MAX98357A works well).

## License

MIT. Grok and x.ai trademarks belong to their owners; this project is not
affiliated with xAI.
