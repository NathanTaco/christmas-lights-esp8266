#pragma once

#include "shape.h"

// Where every light sits on the tree. The garland is a spiral on a cone: LED 0
// is at the top, the last one at the foot.
struct Geometry {
  uint8_t angle[MAX_LEDS];   // around the trunk, 256 = one full turn; 0 faces the viewers, 64 is on their right
  uint8_t height[MAX_LEDS];  // 0 = top, 255 = foot
  uint8_t front[MAX_LEDS];   // 255 = visible, 0 = behind the tree, soft in between
  uint8_t turns;
  bool frontKnown;

  void wind(const Shape &shape);

  // Distance in height units between a light and a point on the surface, squared.
  uint32_t distance2(uint16_t led, uint8_t toAngle, int16_t toHeight) const {
    const int32_t across = static_cast<int8_t>(angle[led] - toAngle) * height[led] / 104;
    const int32_t down = height[led] - toHeight;
    return across * across + down * down;
  }

  uint8_t turnHeight() const { return max(6, 255 / turns); }  // between two neighbouring turns

  // Spreads random numbers over the visible part, so that nothing is wasted on the wall.
  uint8_t visibleAngle(uint8_t random) const { return random * sector / 256 - left; }

 private:
  uint16_t sector;  // width of the visible part, 256 = all round
  uint8_t left;
};
