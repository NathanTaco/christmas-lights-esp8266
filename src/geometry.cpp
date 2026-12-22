#include "geometry.h"

#include <math.h>

namespace {
constexpr float RADIUS = 0.39f;  // of the foot, for a tree of height 1
constexpr float SLANT = 1.073f;  // sqrt(1 + RADIUS^2)
constexpr float TOP = 0.035f;    // the first turn is not quite at the tip
constexpr float FOOT = 0.975f;
constexpr uint16_t STEPS = 1500;

float wireAt(float t, float turnRate) {
  const float around = RADIUS * t * turnRate;
  return sqrtf(around * around + SLANT * SLANT);
}
}  // namespace

void Geometry::wind(uint16_t leds, uint8_t newTurns) {
  turns = newTurns;
  const float turnRate = 2 * static_cast<float>(M_PI) * turns / (FOOT - TOP);
  const float step = (FOOT - TOP) / STEPS;

  float total = 0;
  for (uint16_t i = 0; i < STEPS; i++) total += wireAt(TOP + (i + 0.5f) * step, turnRate);

  float walked = 0;
  uint16_t i = 0;
  for (uint16_t led = 0; led < leds; led++) {
    const float target = total * led / (leds - 1);
    while (i < STEPS && walked < target) walked += wireAt(TOP + (i++ + 0.5f) * step, turnRate);
    const float part = static_cast<float>(i) / STEPS;
    height[led] = part * 255;
    angle[led] = static_cast<uint32_t>(part * turns * 256) & 255;
  }
}
