#include "settings.h"

#include <math.h>

#include "effects.h"
#include "store.h"

namespace {

constexpr char PATH[] = "/settings2.bin";  // change the number if anything but the end of Settings changes
constexpr size_t SIZE_BEFORE_SPARKLES = 180;
static_assert(offsetof(Settings, sparkleLook) == SIZE_BEFORE_SPARKLES, "older records no longer fit");
constexpr uint32_t SAVE_DELAY_MS = 4000;

// What the first firmware stored, see importOld().
struct OldSettings {
  bool on, autoplay, sparkles;
  uint8_t mode, brightness, turns;
  Wipe wipe;
  WireStart start;
  uint16_t speed, ledCount, maxMilliamps, autoplaySeconds, wipeTenths;
};

Settings pending;
bool dirty = false;
uint32_t changedAt = 0;

bool isTimezone(const char *text) {
  size_t length = 0;
  for (; text[length]; length++) {
    const char c = text[length];
    if (length == Settings::TIMEZONE_BYTES - 1) return false;
    if (!isalnum(static_cast<unsigned char>(c)) && !strchr("<>+-,./:", c)) return false;
  }
  return true;
}

Settings importOld() {
  Settings s;
  OldSettings old;
  if (!store::read("/settings1.bin", &old, sizeof(old))) return s;
  s.on = old.on;
  s.autoplay = old.autoplay;
  s.sparkles = old.sparkles;
  s.mode = old.mode;
  s.brightness = constrain(lroundf(sqrtf(old.brightness / 100.0f) * 100), 1, 100);  // it was linear then
  s.speed = old.speed;
  s.ledCount = old.ledCount;
  s.start = old.start < WireStart::Count ? old.start : WireStart::Top;
  s.shape.turns = old.turns;
  s.wipe = old.wipe;
  s.wipeTenths = old.wipeTenths;
  s.autoplaySeconds = old.autoplaySeconds;
  s.maxMilliamps = old.maxMilliamps;
  return s.fitShape() && s.isValid() ? s : Settings();
}

}  // namespace

void Settings::setFavorite(uint8_t id, bool on) {
  if (id / 8 >= FAVORITE_BYTES) return;
  const uint8_t bit = 1 << id % 8;
  favorites[id / 8] = on ? favorites[id / 8] | bit : favorites[id / 8] & ~bit;
}

bool Settings::fitShape() {
  if (skipStart + skipEnd + MIN_LEDS > ledCount) return false;
  shape.leds = ledCount - skipStart - skipEnd;
  return true;
}

bool Settings::isValid() const {
  return effects::exists(mode) && brightness >= 1 && brightness <= 100 && speed >= MIN_SPEED && speed <= MAX_SPEED &&
         ledCount >= MIN_LEDS && ledCount <= MAX_LEDS && skipStart + skipEnd + shape.leds == ledCount &&
         start < WireStart::Count && shape.isValid() && backLevel <= 100 && motion < Motion::Count &&
         wipe < Wipe::Count && wipeTenths <= MAX_WIPE_TENTHS && autoplaySeconds >= MIN_AUTOPLAY_SECONDS &&
         autoplaySeconds <= MAX_AUTOPLAY_SECONDS && maxMilliamps >= MIN_MILLIAMPS && maxMilliamps <= MAX_MILLIAMPS &&
         warmth <= 100 && powerUp < PowerUp::Count && onMinute < 24 * 60 && offMinute < 24 * 60 &&
         abs(latitude) <= 900 && abs(longitude) <= 1800 && isTimezone(timezone) && sparkleLook.isValid();
}

namespace settings {

Settings load() {
  Settings stored;
  if (!store::read(PATH, &stored, sizeof(stored))) {
    stored = Settings();
    if (!store::read(PATH, &stored, SIZE_BEFORE_SPARKLES)) return importOld();
  }
  // Took a byte that was unused before: older records may hold anything there.
  if (stored.playGroup > effects::OWN_GROUP) stored.playGroup = 0;
  return stored.isValid() ? stored : Settings();
}

void saveSoon(const Settings &value) {
  pending = value;
  dirty = true;
  changedAt = millis();
}

void tick() {
  if (dirty && millis() - changedAt >= SAVE_DELAY_MS) flush();
}

void flush() {
  if (!dirty) return;
  dirty = false;
  store::write(PATH, &pending, sizeof(pending));
}

}  // namespace settings
