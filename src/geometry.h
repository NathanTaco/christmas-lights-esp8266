#pragma once

#include "config.h"

// Where every light sits on the tree. The garland is a spiral on a cone: LED 0
// is at the top, the last one at the foot, equal lengths of wire in between.
struct Geometry {
  uint8_t angle[MAX_LEDS];   // around the trunk, 256 = one full turn
  uint8_t height[MAX_LEDS];  // 0 = top, 255 = foot
  uint8_t turns;

  void wind(uint16_t leds, uint8_t turns);

  // Distance in height units between a light and a point on the surface, squared.
  uint32_t distance2(uint16_t led, uint8_t toAngle, int16_t toHeight) const {
    const int32_t across = static_cast<int8_t>(angle[led] - toAngle) * height[led] / 104;
    const int32_t down = height[led] - toHeight;
    return across * across + down * down;
  }

  uint8_t turnHeight() const { return max(6, 255 / turns); }  // between two neighbouring turns
};
