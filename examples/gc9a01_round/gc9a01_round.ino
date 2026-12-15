// GC9A01 1.28" round TFT (240x240) on ESP32-S3 — the portable assistant build.
// Wiring: MOSI=11 SCLK=12 CS=10 DC=9 RST=8 BL=3V3, VCC=3V3 GND=GND
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include "GrokFace.h"
#include "GrokFace_GFX.h"
#include "../demo_states.h"

Adafruit_GC9A01A tft(10, 9, 8);  // CS, DC, RST
GfxAdapter adapter{&tft, 0xFFFF /*white*/, 0x0000, 1.0f, 120, 120};
grokface::Face face(makeCanvas(&adapter));

void setup() { tft.begin(); }
void loop() {
  face.setState(demoState(millis()));
  face.update(millis());
  delay(33);  // ~30 fps
}
