#include "geometry.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

namespace {

constexpr float RADIUS = 0.39f;  // of the foot, for a tree of height 1
constexpr float SLANT = 1.073f;  // sqrt(1 + RADIUS^2)
constexpr float TOP = 0.035f;    // the first turn is not quite at the tip
constexpr float FOOT = 0.975f;
constexpr uint16_t STEPS = 1500;
constexpr uint8_t SOFT_EDGE = 12;  // of the visible part, in 1/256 of a turn

float wireAt(float t, float turnRate) {
  const float around = RADIUS * t * turnRate;
  return sqrtf(around * around + SLANT * SLANT);
}

// Turns walked from the tip of the cone to a light, worked out from the marks. A
// turn is as long as the tree is wide there, so the lights passed grow as the
// square of the turns, and two distant marks tell how far away the tip is.
class MarkedWire {
 public:
  explicit MarkedWire(const Shape &shape) : shape(shape), last(shape.marks[shape.markCount - 1]) {
    const Mark &first = shape.marks[0];
    const float ratio = sqrtf(static_cast<float>(last.led) / max<uint16_t>(first.led, 1));
    lastTurn = max((last.turn - first.turn) * ratio / (ratio - 1), last.turn - first.turn + 0.05f);
  }

  float turnsAt(uint16_t led) const {
    uint8_t next = 1;
    while (next < shape.markCount - 1 && led > shape.marks[next].led) next++;
    const Mark &a = shape.marks[next - 1];
    const Mark &b = shape.marks[next];
    if (led > b.led) return lastTurn * sqrtf(static_cast<float>(led) / last.led);
    if (led < a.led) return turnOf(a) * sqrtf(static_cast<float>(led) / a.led);
    const float from = turnOf(a) * turnOf(a);
    const float to = turnOf(b) * turnOf(b);
    return sqrtf(from + (to - from) * (led - a.led) / (b.led - a.led));
  }

  float turnOf(const Mark &mark) const { return lastTurn - (last.turn - mark.turn); }

 private:
  const Shape &shape;
  const Mark &last;
  float lastTurn;
};

uint8_t toAngle(float turns, bool mirrored) {
  const uint8_t angle = static_cast<int32_t>(floorf((mirrored ? -turns : turns) * 256)) & 255;
  return angle;
}

}  // namespace

bool Shape::isValid() const {
  if (leds < MIN_LEDS || leds > MAX_LEDS || turns < MIN_TURNS || turns > MAX_TURNS) return false;
  if (markCount > MAX_MARKS || left > ALL_ROUND || right > ALL_ROUND || left + right < 32) return false;
  for (uint8_t i = 0; i < markCount; i++) {
    if (marks[i].led >= leds || marks[i].turn > MAX_TURNS) return false;
    if (i && (marks[i].led <= marks[i - 1].led || marks[i].turn <= marks[i - 1].turn)) return false;
  }
  return true;
}

bool Shape::parseMarks(const char *text) {
  Mark parsed[MAX_MARKS];
  uint8_t count = 0;
  while (*text) {
    if (count == MAX_MARKS || *text < '0' || *text > '9') return false;
    char *end;
    const long led = strtol(text, &end, 10);
    if (*end != ':' || end[1] < '0' || end[1] > '9' || led >= MAX_LEDS) return false;
    const long turn = strtol(end + 1, &end, 10);
    if (turn > MAX_TURNS || (*end != ',' && *end != 0)) return false;
    parsed[count++] = {static_cast<uint16_t>(led), static_cast<uint8_t>(turn)};
    text = *end ? end + 1 : end;
  }
  markCount = count;
  for (uint8_t i = 0; i < count; i++) marks[i] = parsed[i];
  return true;
}

void Shape::printMarks(char *out, size_t size) const {
  size_t used = 0;
  out[0] = 0;
  for (uint8_t i = 0; i < markCount && used < size; i++) {
    used += snprintf(out + used, size - used, "%s%u:%u", i ? "," : "", marks[i].led, marks[i].turn);
  }
}

void Geometry::wind(const Shape &shape) {
  const uint16_t leds = shape.leds;
  frontKnown = shape.markCount > 0;

  if (shape.markCount >= 2) {
    const MarkedWire wire(shape);
    const float first = wire.turnsAt(0);
    const float total = wire.turnsAt(leds - 1) - first;
    const float front = wire.turnOf(shape.marks[0]);
    turns = constrain(static_cast<int>(lroundf(total)), 1, MAX_TURNS);
    for (uint16_t led = 0; led < leds; led++) {
      const float at = wire.turnsAt(led);
      height[led] = (at - first) * 255 / total;
      angle[led] = toAngle(at - front, shape.mirrored);
    }
  } else {
    // Only the number of turns is known: equal lengths of wire, evenly wound.
    turns = shape.turns;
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
      angle[led] = toAngle(part * turns, shape.mirrored);
    }
    if (shape.markCount == 1) {
      const uint8_t front = angle[shape.marks[0].led];
      for (uint16_t led = 0; led < leds; led++) angle[led] -= front;
    }
  }

  left = frontKnown ? shape.left : Shape::ALL_ROUND;
  const uint8_t right = frontKnown ? shape.right : Shape::ALL_ROUND;
  sector = left + right;
  for (uint16_t led = 0; led < leds; led++) {
    const int16_t side = static_cast<int8_t>(angle[led]);
    const int16_t edge = side >= 0 ? right : left;
    const int16_t beyond = abs(side) - edge;
    front[led] = edge >= Shape::ALL_ROUND || beyond <= 0 ? 255 : beyond >= SOFT_EDGE ? 0 : 255 - beyond * 255 / SOFT_EDGE;
  }
}
