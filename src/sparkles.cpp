#include "sparkles.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool Sparkles::isValid() const {
  return lastsMs >= MIN_SPARKLE_MS && lastsMs <= MAX_SPARKLE_MS && amount >= 1 && amount <= 100 &&
         level >= MIN_SPARKLE_LEVEL && level <= 100 && colorCount >= 1 && colorCount <= MAX_COLORS;
}

bool Sparkles::parseColors(const char *text) {
  uint8_t parsed[MAX_COLORS][3];
  uint8_t count = 0;
  while (true) {
    if (count == MAX_COLORS) return false;
    for (uint8_t i = 0; i < 6; i++) {
      if (!isxdigit(static_cast<unsigned char>(text[i]))) return false;
    }
    char *end;
    const uint32_t rgb = strtoul(text, &end, 16);
    if (end != text + 6 || (*end && *end != ',')) return false;
    parsed[count][0] = rgb >> 16;
    parsed[count][1] = rgb >> 8;
    parsed[count++][2] = rgb;
    if (*end == 0) break;
    text = end + 1;
  }
  colorCount = count;
  memcpy(colors, parsed, count * 3);
  return true;
}

void Sparkles::printColors(char *out) const {
  *out = 0;
  for (uint8_t i = 0; i < colorCount; i++) {
    out += sprintf(out, "%s%02x%02x%02x", i ? "," : "", colors[i][0], colors[i][1], colors[i][2]);
  }
}
