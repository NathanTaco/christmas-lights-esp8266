#include "clock.h"

#include <Arduino.h>
#include <math.h>
#include <sys/time.h>
#include <time.h>

namespace {

constexpr time_t SURELY_SET = 1760000000;  // the chip starts counting from 1970
constexpr int32_t NEVER = INT32_MAX;

tm local(time_t at) {
  tm parts;
  localtime_r(&at, &parts);
  return parts;
}

int32_t utcOffsetMinutes(time_t at) {
  tm here = local(at);
  tm there;
  gmtime_r(&at, &there);
  int32_t minutes = (here.tm_hour - there.tm_hour) * 60 + here.tm_min - there.tm_min;
  if (here.tm_yday != there.tm_yday) {
    const bool ahead = here.tm_year == there.tm_year ? here.tm_yday > there.tm_yday : here.tm_year > there.tm_year;
    minutes += ahead ? 24 * 60 : -24 * 60;
  }
  return minutes;
}

}  // namespace

namespace daytime {

void begin(const char *timezone) {
  const char *zone = *timezone ? timezone : "UTC0";
#if defined(ESP32)
  configTzTime(zone, "pool.ntp.org", "time.google.com");
#else
  configTime(zone, "pool.ntp.org", "time.google.com");
#endif
}

bool isKnown() { return time(nullptr) > SURELY_SET; }

Moment now() {
  const tm parts = local(time(nullptr));
  return {static_cast<uint16_t>(parts.tm_hour * 60 + parts.tm_min), static_cast<uint8_t>(parts.tm_mon + 1),
          static_cast<uint8_t>(parts.tm_mday)};
}

int32_t msToNewYear() {
  if (!isKnown()) return NEVER;
  timeval exact;
  gettimeofday(&exact, nullptr);
  const tm parts = local(exact.tv_sec);
  const int32_t secondOfDay = parts.tm_hour * 3600 + parts.tm_min * 60 + parts.tm_sec;
  const int32_t ms = exact.tv_usec / 1000;
  if (parts.tm_mon == 11 && parts.tm_mday == 31) return (24 * 3600 - secondOfDay) * 1000 - ms;
  if (parts.tm_mon == 0 && parts.tm_mday == 1) return -secondOfDay * 1000 - ms;
  return NEVER;
}

// The usual NOAA approximation, good to a minute or two.
int16_t sunset(int16_t latitudeTenths, int16_t longitudeTenths) {
  const time_t at = time(nullptr);
  const float g = 2 * static_cast<float>(M_PI) / 365 * (local(at).tm_yday + 0.5f);
  const float equation = 229.18f * (0.000075f + 0.001868f * cosf(g) - 0.032077f * sinf(g) - 0.014615f * cosf(2 * g) -
                                    0.040849f * sinf(2 * g));
  const float tilt = 0.006918f - 0.399912f * cosf(g) + 0.070257f * sinf(g) - 0.006758f * cosf(2 * g) +
                     0.000907f * sinf(2 * g) - 0.002697f * cosf(3 * g) + 0.00148f * sinf(3 * g);
  const float radians = static_cast<float>(M_PI) / 180;
  const float latitude = latitudeTenths / 10.0f * radians;
  const float x = cosf(90.833f * radians) / (cosf(latitude) * cosf(tilt)) - tanf(latitude) * tanf(tilt);
  if (!(x >= -1 && x <= 1)) return -1;
  const float utc = 720 - 4 * (longitudeTenths / 10.0f - acosf(x) / radians) - equation;
  return (static_cast<int32_t>(lroundf(utc)) + utcOffsetMinutes(at) + 48 * 60) % (24 * 60);
}

}  // namespace daytime
