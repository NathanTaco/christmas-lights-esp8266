#pragma once

#include "config.h"

// How one effect gives way to the next.
enum class Wipe : uint8_t { Down, Around, Dissolve, Count };

// Everything the user can change; survives a power cut.
struct Settings {
  bool on = true;
  bool autoplay = true;
  bool sparkles = true;
  uint8_t mode = 0;          // effect id, see effects::LIST and recipes.h
  uint8_t brightness = 100;  // percent
  uint8_t turns = 15;        // of the spiral around the tree
  Wipe wipe = Wipe::Down;
  uint16_t speed = 100;  // percent
  uint16_t ledCount = MAX_LEDS;
  uint16_t maxMilliamps = 2000;
  uint16_t autoplaySeconds = 30;
  uint16_t wipeTenths = 40;  // tenths of a second, in autoplay
};

namespace settings {

// Returns the stored settings, or the defaults when nothing valid is stored.
Settings load();

// Writes to flash a few seconds after the last call, so that dragging a slider
// costs one flash write instead of dozens.
void saveSoon(const Settings &value);
void tick();
void flush();

}  // namespace settings
