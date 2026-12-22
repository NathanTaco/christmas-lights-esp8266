#pragma once

#include <stdint.h>

// "Random" numbers without any state: the same three numbers always give the same
// one. Snowflakes and sparkles are picked with the number of the flake and the
// number of its current flight.
inline uint16_t scatter(uint32_t a, uint32_t b, uint32_t salt) {
  uint32_t x = a * 73856093u ^ b * 19349663u ^ (salt + 1) * 83492791u;
  x ^= x >> 13;
  x *= 0x5bd1e995u;
  x ^= x >> 15;
  return x;
}
