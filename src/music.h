#pragma once

#include "geometry.h"

// Effects that dance to music. The board has no ears: a computer listens and sends
// the loudness of 16 bands of sound about 50 times a second, see tools/music.
// Without it, and in the pictures on the page, they dance to a beat of their own.
namespace music {

constexpr uint8_t FIRST_ID = 90;
constexpr uint8_t COUNT = 5;
constexpr uint8_t BANDS = 16;  // from the lowest notes to the highest
constexpr uint16_t PORT = 2812;  // UDP

inline bool isMusic(uint8_t id) { return id >= FIRST_ID && id < FIRST_ID + COUNT; }

// One packet: "GM", the version (1), the number of beats so far, the loudness of the
// whole, then one byte for every band. Anything else is ignored.
constexpr uint8_t PACKET_BYTES = 5 + BANDS;
void hear(const uint8_t *packet, size_t size);
bool isHearing();  // somebody is sending right now

void render(uint8_t id, CRGB *out, uint16_t leds, const Geometry &tree);

}  // namespace music
