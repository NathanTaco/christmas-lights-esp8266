#pragma once

#include "geometry.h"

// The last minute of the year, and the fireworks after it.
namespace newyear {

constexpr int32_t STARTS_MS = 60000;    // before midnight
constexpr int32_t LASTS_MS = 5 * 60000;  // after it

inline bool isOn(int32_t msLeft) { return msLeft <= STARTS_MS && msLeft > -LASTS_MS; }

void render(CRGB *out, uint16_t leds, const Geometry &tree, int32_t msLeft);

}  // namespace newyear
