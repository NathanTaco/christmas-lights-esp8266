#include "settings.h"

#include "effects.h"
#include "store.h"

namespace {

constexpr char PATH[] = "/settings1.bin";  // change the number when Settings changes shape
constexpr uint32_t SAVE_DELAY_MS = 4000;

Settings pending;
bool dirty = false;
uint32_t changedAt = 0;

bool isValid(const Settings &s) {
  return effects::exists(s.mode) && s.brightness >= 1 && s.brightness <= 100 &&
         s.speed >= MIN_SPEED && s.speed <= MAX_SPEED &&
         s.ledCount >= MIN_LEDS && s.ledCount <= MAX_LEDS &&
         s.maxMilliamps >= MIN_MILLIAMPS && s.maxMilliamps <= MAX_MILLIAMPS &&
         s.turns >= MIN_TURNS && s.turns <= MAX_TURNS && s.wipe < Wipe::Count &&
         s.autoplaySeconds >= MIN_AUTOPLAY_SECONDS && s.autoplaySeconds <= MAX_AUTOPLAY_SECONDS &&
         s.wipeTenths <= MAX_WIPE_TENTHS;
}

}  // namespace

namespace settings {

Settings load() {
  Settings stored;
  return store::read(PATH, &stored, sizeof(stored)) && isValid(stored) ? stored : Settings();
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
