#pragma once

#include "settings.h"

// The effects of "notamesh4_gyver" (Andrew Tuline, Dmitry Bikin, AlexGyver),
// ported to a 32-bit chip and to a run-time strip length, plus the ones made in
// the browser (recipes.h).
namespace effects {

struct Info {
  uint8_t id;  // mode number in the original sketch
  const char *group;
  const char *name;
};

extern const Info LIST[];
extern const uint8_t COUNT;

bool exists(uint8_t id);  // built-in or made in the browser
uint8_t neighbour(uint8_t id, int8_t step);  // next (+1) or previous (-1), wraps around

void begin(uint8_t id, uint16_t ledCount, uint8_t turns);
void start(uint8_t id, uint16_t durationMs, Wipe style);
void setSpeed(uint16_t percent);
void setShape(uint16_t ledCount, uint8_t turns);
void shufflePalette();

// Advances the animation by the real time passed since the last call and draws
// the first ledCount pixels of out.
void render(CRGB *out, bool sparkles);

}  // namespace effects
