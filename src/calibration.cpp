#include "calibration.h"

namespace calibration {

namespace {

// Seven colours that nobody mixes up on a tree. The page names them in the same order.
constexpr uint8_t STRING_COLORS = 7;
CRGB stringColor(uint16_t number) {
  static const uint8_t COLORS[STRING_COLORS][3] PROGMEM = {{255, 0, 0},   {0, 255, 0},     {0, 0, 255}, {255, 150, 0},
                                                           {255, 0, 160}, {0, 200, 200}, {255, 255, 255}};
  const uint8_t *c = COLORS[number % STRING_COLORS];
  return CRGB(pgm_read_byte(c), pgm_read_byte(c + 1), pgm_read_byte(c + 2));
}

// The first light of a string blinks: it shows where the string begins and which way it runs.
CRGB inString(const Test &test, uint16_t led, uint32_t elapsed) {
  const bool dark = led % test.size == 0 && elapsed / 400 % 2;
  return dark ? CRGB(CRGB::Black) : stringColor(led / test.size);
}

CRGB inFilm(const Test &test, uint16_t led, uint16_t count, uint32_t elapsed) {
  if (elapsed < FILM_WAIT_MS) return CRGB(120, 72, 28);
  elapsed -= FILM_WAIT_MS;
  const uint32_t lightsMs = static_cast<uint32_t>(count) * test.stepMs;
  if (elapsed < 3 * FILM_GAP_MS) return elapsed / FILM_GAP_MS == 1 ? CRGB::White : CRGB::Black;
  elapsed -= 3 * FILM_GAP_MS;
  if (elapsed >= lightsMs) return (elapsed - lightsMs) / FILM_GAP_MS == 1 ? CRGB::White : CRGB::Black;
  if (led != elapsed / test.stepMs) return CRGB::Black;
  return led % 10 == 9 ? CRGB(CRGB::White) : stringColor(led / test.size % (STRING_COLORS - 1));
}

}  // namespace

CRGB onWire(const Test &test, uint16_t led, uint16_t count, uint32_t elapsed) {
  switch (test.picture) {
    case Picture::Solid: return test.color;
    case Picture::Strings: return inString(test, led, elapsed);
    case Picture::OneString: return led / test.size == test.number ? inString(test, led, elapsed) : CRGB(CRGB::Black);
    case Picture::Film: return inFilm(test, led, count, elapsed);
    default: return CRGB::Black;
  }
}

void onTree(const Test &test, CRGB *out, uint16_t leds, const Geometry &tree) {
  for (uint16_t i = 0; i < leds; i++) {
    if (test.picture == Picture::Levels) {
      // Red at the top, then yellow, green, cyan and blue at the foot.
      static const uint8_t LEVELS[5][3] PROGMEM = {{255, 0, 0}, {255, 150, 0}, {0, 255, 0}, {0, 200, 200}, {0, 0, 255}};
      const uint8_t *c = LEVELS[tree.height[i] * 5 / 256];
      out[i] = CRGB(pgm_read_byte(c), pgm_read_byte(c + 1), pgm_read_byte(c + 2));
    } else {
      // Green faces the viewers, blue is on their right, red behind the tree, yellow on their left.
      static const uint8_t SIDES[4][3] PROGMEM = {{0, 255, 0}, {0, 0, 255}, {255, 0, 0}, {255, 150, 0}};
      const uint8_t *c = SIDES[static_cast<uint8_t>(tree.angle[i] + 32) / 64];
      out[i] = CRGB(pgm_read_byte(c), pgm_read_byte(c + 1), pgm_read_byte(c + 2));
    }
  }
}

}  // namespace calibration
