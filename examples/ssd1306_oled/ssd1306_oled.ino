// SSD1306 128x64 OLED (I2C) — tiny monochrome builds.
// Wiring: SDA=21 SCL=22 (ESP32 classic) or your board's I2C pins.
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "GrokFace.h"
#include "GrokFace_GFX.h"
#include "../demo_states.h"

Adafruit_SSD1306 oled(128, 64, &Wire, -1);
GfxAdapter adapter{&oled, SSD1306_WHITE, SSD1306_BLACK, 0.27f, 64, 32};
grokface::Face face(makeCanvas(&adapter));

void setup() { oled.begin(SSD1306_SWITCHCAPVCC, 0x3C); }
void loop() {
  face.setState(demoState(millis()));
  face.update(millis());
  oled.display();
  delay(50);
}
