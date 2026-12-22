#pragma once

#include "config.h"

// The sparkles that can be scattered over any effect.
struct Sparkles {
  static constexpr uint8_t MAX_COLORS = 6;

  uint16_t lastsMs = 40;
  uint8_t amount = 3;  // 1..100, lights that sparkle at once in steps of 0.2 % of the tree
  uint8_t level = 100;  // percent, how much they cover the effect
  uint8_t colorCount = 1;
  uint8_t colors[MAX_COLORS][3] = {{255, 255, 255}};

  bool isValid() const;

  // Text form of the colours: "RRGGBB,RRGGBB,...".
  bool parseColors(const char *text);
  void printColors(char *out) const;
  static constexpr uint8_t TEXT_BYTES = MAX_COLORS * 7;
};
