#pragma once

#include <stdint.h>

// The time of day, from the internet. Without a connection it stays unknown and
// everything that needs it simply does not happen.
namespace daytime {

void begin(const char *timezone);  // POSIX form; may be called again when it changes
bool isKnown();

struct Moment {
  uint16_t minute;  // of the day
  uint8_t month;    // 1..12
  uint8_t day;      // 1..31
};
Moment now();

int32_t msToNewYear();  // negative for a while after midnight on January 1st

// Minute of the day when the sun sets today, or -1 when it does not.
int16_t sunset(int16_t latitudeTenths, int16_t longitudeTenths);

}  // namespace daytime
