// The maths of FastLED without its drivers; frames end up in FastLED[0].
#pragma once
#include "../wasm/FastLED.h"
inline uint8_t calculate_max_brightness_for_power_mW(const CRGB *leds, uint16_t count, uint8_t target, uint32_t limit) {
  uint32_t mW = count * 5;
  for (uint16_t i = 0; i < count; i++) mW += (leds[i].r * 80 + leds[i].g * 55 + leds[i].b * 75) >> 8;
  return mW <= limit ? target : target * limit / mW;
}
