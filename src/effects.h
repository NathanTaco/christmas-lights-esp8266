#pragma once

#include "geometry.h"
#include "settings.h"

// The effects of "notamesh4_gyver" (Andrew Tuline, Dmitry Bikin, AlexGyver),
// ported to a 32-bit chip and to a run-time strip length, plus the ones made in
// the browser (recipes.h).
namespace effects {

struct Info {
  uint8_t id;      // mode number in the original sketch
  char group[19];  // "Section/Group" or just the group
  char name[24];
};

extern const uint8_t COUNT;
Info info(uint8_t i);  // the table stays in flash, this is a copy of one line

bool exists(uint8_t id);  // built-in or made in the browser
uint8_t neighbour(uint8_t id, int8_t step);  // next (+1) or previous (-1), wraps around

// Groups are numbered from 1 in the order of the table.
constexpr uint8_t OWN_GROUP = 100;  // made in the browser
uint8_t groupOf(uint8_t id);
uint8_t nextInGroup(uint8_t id, uint8_t group);

void begin(uint8_t id, const Shape &shape);
void start(uint8_t id, uint16_t durationMs, Wipe style);
void setSpeed(uint16_t percent);
void setShape(const Shape &shape);
void setMotion(Motion motion);
void setBack(uint8_t percent);                // brightness behind the tree
void setWallLight(bool on, const CRGB &color);  // a steady colour there instead of the effect
void setSparkles(const Sparkles &look);
const Geometry &geometry();
void shufflePalette();

// Advances the animation by the real time passed since the last call and draws
// the first ledCount pixels of out.
void render(CRGB *out, bool sparkles);

}  // namespace effects
