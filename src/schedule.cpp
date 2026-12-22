#include "schedule.h"

#include <Arduino.h>

#include "clock.h"
#include "garland.h"

namespace {

constexpr uint16_t DAY = 24 * 60;
constexpr uint16_t EVENING = 20 * 60;
constexpr uint16_t PARTY_END = 60;  // on New Year's night nobody wants the dark at 23:30

int16_t lastMinute = -1;
uint32_t sleepSince = 0;
uint16_t sleepFor = 0;

int16_t todaysOffMinute(const Settings &s, const daytime::Moment &now) {
  if (s.newYear) {
    const bool wouldSpoilIt = s.offMinute >= EVENING || s.offMinute < PARTY_END;
    if (now.month == 12 && now.day == 31 && s.offMinute >= EVENING) return -1;
    if (now.month == 1 && now.day == 1 && wouldSpoilIt && now.minute <= PARTY_END) return PARTY_END;
  }
  return s.offMinute;
}

bool shouldBeOn(uint16_t minute, uint16_t on, uint16_t off) {
  return on < off ? minute >= on && minute < off : minute >= on || minute < off;
}

void runTimetable() {
  const Settings &s = garland::state();
  if (!s.schedule || !daytime::isKnown()) {
    lastMinute = -1;
    return;
  }
  const daytime::Moment now = daytime::now();
  if (now.minute == lastMinute) return;
  const int16_t on = schedule::onMinute();
  const int16_t off = todaysOffMinute(s, now);

  if (lastMinute < 0) {
    // Just started, or just switched on in the settings: catch up.
    garland::setPower(off < 0 ? now.minute >= on : shouldBeOn(now.minute, on, off));
  } else {
    // Only the moments themselves count, so the button works in between. A busy
    // chip may skip a minute, hence the walk.
    for (uint16_t minute = lastMinute; minute != now.minute;) {
      minute = (minute + 1) % DAY;
      if (minute == on) garland::setPower(true);
      if (minute == off) garland::setPower(false);
    }
  }
  lastMinute = now.minute;
}

}  // namespace

namespace schedule {

void tick() {
  if (sleepFor && millis() - sleepSince >= sleepFor * 60000UL) {
    sleepFor = 0;
    garland::setPower(false);
  }
  runTimetable();
}

int16_t onMinute() {
  const Settings &s = garland::state();
  if (!daytime::isKnown()) return -1;
  if (!s.atSunset || (s.latitude == 0 && s.longitude == 0)) return s.onMinute;
  const int16_t sunset = daytime::sunset(s.latitude, s.longitude);
  return sunset < 0 ? s.onMinute : sunset;
}

void setSleep(uint16_t minutes) {
  sleepFor = minutes;
  sleepSince = millis();
}

uint16_t sleepMinutes() { return sleepFor ? max<uint32_t>(1, sleepFor - (millis() - sleepSince) / 60000) : 0; }

}  // namespace schedule
