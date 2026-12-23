#pragma once

#include "geometry.h"

// Still pictures and a film for checking how the garland was wound. Most of them count
// the lights along the wire and ignore the settings of the tree; Levels and Sides are
// drawn from those settings, so a crooked picture means that a setting is wrong.
namespace calibration {

enum class Picture : uint8_t { Solid, Strings, OneString, Film, Levels, Sides };

struct Test {
  Picture picture = Picture::Solid;
  CRGB color = CRGB::White;  // Solid
  uint16_t size = 50;        // lights in one string
  uint16_t number = 0;       // OneString: which one, 0 is next to the board
  uint16_t stepMs = 200;     // Film: how long every light stays on
};

constexpr uint16_t MIN_SIZE = 5;
constexpr uint16_t MIN_STEP_MS = 100;  // three pictures of a phone camera
constexpr uint16_t MAX_STEP_MS = 1000;

// The film: a dim garland while the camera is being pointed, a white flash, every light
// alone from the board on, a white flash. Whatever happens in between is measured from
// the flashes, so the speed of the camera does not matter.
constexpr uint32_t FILM_WAIT_MS = 10000;
constexpr uint32_t FILM_GAP_MS = 1000;  // dark before and after a flash, and the flash itself
constexpr uint32_t FILM_FIRST_MS = FILM_WAIT_MS + 3 * FILM_GAP_MS;

inline uint32_t filmMs(const Test &test, uint16_t count) {
  return FILM_FIRST_MS + static_cast<uint32_t>(count) * test.stepMs + 3 * FILM_GAP_MS;
}

inline bool isOnWire(Picture picture) { return picture < Picture::Levels; }

// Light number led of count, counted along the wire from the board.
CRGB onWire(const Test &test, uint16_t led, uint16_t count, uint32_t elapsed);

// The lights on the tree, from the top down.
void onTree(const Test &test, CRGB *out, uint16_t leds, const Geometry &tree);

}  // namespace calibration
