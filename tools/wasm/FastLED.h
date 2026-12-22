#pragma once
#define FASTLED_VERSION 3006000
#define FASTLED_NAMESPACE_BEGIN
#define FASTLED_NAMESPACE_END
#define FASTLED_USING_NAMESPACE
#define FASTLED_USE_PROGMEM 0
#define FASTLED_REGISTER
#define __INC_LED_SYSDEFS_H
#include <Arduino.h>
#include "cpp_compat.h"
#include "fastled_config.h"
#include "fastled_progmem.h"
#include "lib8tion.h"
#include "pixeltypes.h"
#include "hsv2rgb.h"
#include "colorutils.h"
#include "pixelset.h"
#include "colorpalettes.h"
#include "noise.h"
template <uint8_t P, EOrder O> class WS2812B {};
struct FakeController { CRGB* px = nullptr; int n = 0; void setLeds(CRGB* p, int c) { px = p; n = c; } };
struct CFastLED {
  FakeController c; uint8_t brightness = 255; uint32_t mA = 0; unsigned shows = 0;
  template <template <uint8_t, EOrder> class CH, uint8_t PIN, EOrder O> void addLeds(CRGB* p, int n) { c.setLeds(p, n); }
  FakeController& operator[](int) { return c; }
  void setMaxPowerInVoltsAndMilliamps(uint8_t, uint32_t m) { mA = m; }
  void setBrightness(uint8_t b) { brightness = b; }
  void show() { shows++; }
  uint16_t getFPS() { return 0; }
};
extern CFastLED FastLED;
