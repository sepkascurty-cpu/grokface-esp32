// ILI9341 TFT (320x240) — also the display to use in Wokwi simulation,
// since Wokwi has no GC9A01. Wiring: MOSI=11 SCK=12 CS=10 DC=9, VCC=3V3.
// In Wokwi the RST and LED pins cannot be connected; leave them out.
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>
#include "GrokFace.h"
#include "GrokFace_GFX.h"
#include "../demo_states.h"

Adafruit_ILI9341 tft(10, 9);  // CS, DC (no RST: Wokwi-friendly)
GfxAdapter adapter{&tft, 0xFCAA, 0x0000, 1.0f, 160, 120};
grokface::Face face(makeCanvas(&adapter));

void setup() { tft.begin(); tft.setRotation(1); }
void loop() {
  face.setState(demoState(millis()));
  face.update(millis());
  delay(33);
}
