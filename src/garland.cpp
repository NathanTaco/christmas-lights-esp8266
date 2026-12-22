#include "garland.h"

#include "effects.h"
#include "store.h"

namespace {

CRGB leds[MAX_LEDS];
Settings now;
uint32_t shownAt = 0;
uint32_t effectStartedAt = 0;

// 30 us per LED go out with interrupts off. Leave at least two thirds of the
// time to Wi-Fi, and never exceed about 60 frames a second.
uint32_t frameMs() { return max<uint32_t>(16, now.ledCount * 90UL / 1000); }

// At 13 % brightness a channel has only 33 levels left, and lights that fade
// together would all step at the same moment. Here every light rounds at a
// threshold of its own, so the steps spread out and the whole looks smooth.
// FastLED could do this over time, but 30 frames a second would flicker.
void applyBrightness() {
  const uint16_t scale = now.brightness * 255 / 100 + 1;
  const bool nightBlue = NIGHT_BLUE_BACKGROUND && now.mode < recipes::DRAFT_ID;
  for (uint16_t i = 0; i < now.ledCount; i++) {
    CRGB &light = leds[i];
    // The faint background is the same everywhere: spread, it would turn into specks.
    const bool background = nightBlue && light.r <= 5 && light.g <= 5 && light.b <= 5;
    const uint8_t threshold = background ? 0 : i * 159;  // golden ratio: neighbours differ most
    for (uint8_t &channel : light.raw) channel = (channel * scale + threshold) >> 8;
  }
}

// The LEDs hold the last colour they were given, and FastLED gives up on a frame
// whose timing was disturbed. Right after a web request that is the rule: measured,
// the first black frame was lost 15 times out of 15. So while the garland is off,
// tick() keeps sending black as often as it would send a picture.
void showBlack(uint16_t count) {
  fill_solid(leds, MAX_LEDS, CRGB::Black);
  FastLED[0].setLeds(leds, count);
  FastLED.show();
  shownAt = millis();
}

void changeEffect(uint8_t id, uint16_t wipeMs) {
  now.mode = id;
  effectStartedAt = millis();
  effects::start(id, wipeMs, now.wipe);
}

void save() {
  // A draft disappears with the power, so it must not become the stored effect.
  if (now.mode != recipes::DRAFT_ID) settings::saveSoon(now);
}

}  // namespace

namespace garland {

void begin() {
  store::begin();
  recipes::begin();
  now = settings::load();
  FastLED.addLeds<LED_CHIPSET, LED_PIN, LED_COLOR_ORDER>(leds, MAX_LEDS);
  FastLED.setMaxPowerInVoltsAndMilliamps(SUPPLY_VOLTS, now.maxMilliamps);
  showBlack(MAX_LEDS);  // also switches off LEDs beyond the configured length
  FastLED[0].setLeds(leds, now.ledCount);
  effects::begin(now.mode, now.ledCount, now.turns);
  effects::setSpeed(now.speed);
  effectStartedAt = millis();
}

void tick() {
  settings::tick();
  if (!now.on) {
    if (millis() - shownAt >= frameMs()) showBlack(now.ledCount);
    return;
  }
  if (now.autoplay && millis() - effectStartedAt >= now.autoplaySeconds * 1000UL) {
    // Not saved: otherwise autoplay would wear the flash out.
    effects::shufflePalette();
    changeEffect(effects::neighbour(now.mode, 1), now.wipeTenths * 100);
  }
  if (millis() - shownAt < frameMs()) return;
  shownAt = millis();
  effects::render(leds, now.sparkles);
  applyBrightness();
  FastLED.show();
}

const Settings &state() { return now; }

void setPower(bool on) {
  if (now.on == on) return;
  now.on = on;
  effectStartedAt = millis();
  if (!on) showBlack(now.ledCount);
  save();
}

void setMode(uint8_t id) {
  if (!effects::exists(id)) return;
  now.autoplay = false;
  if (id != now.mode) changeEffect(id, MANUAL_WIPE_MS);
  save();
}

void stepMode(int8_t direction) { setMode(effects::neighbour(now.mode, direction)); }

void setAutoplay(bool on) {
  now.autoplay = on;
  effectStartedAt = millis();
  save();
}

void setSparkles(bool on) {
  now.sparkles = on;
  save();
}

void setSpeed(uint16_t percent) {
  now.speed = constrain(percent, MIN_SPEED, MAX_SPEED);
  effects::setSpeed(now.speed);
  save();
}

void setBrightness(uint8_t percent) {
  now.brightness = constrain(percent, 1, 100);
  save();
}

void setShape(uint16_t ledCount, uint8_t turns) {
  now.turns = constrain(turns, MIN_TURNS, MAX_TURNS);
  if (ledCount != now.ledCount) {
    now.ledCount = constrain(ledCount, MIN_LEDS, MAX_LEDS);
    // The strip may have become shorter, and nothing draws beyond its end later on.
    for (uint8_t i = 0; i < 5; i++) showBlack(MAX_LEDS);
    FastLED[0].setLeds(leds, now.ledCount);
  }
  effects::setShape(now.ledCount, now.turns);
  save();
}

void setMaxMilliamps(uint16_t milliamps) {
  now.maxMilliamps = constrain(milliamps, MIN_MILLIAMPS, MAX_MILLIAMPS);
  FastLED.setMaxPowerInVoltsAndMilliamps(SUPPLY_VOLTS, now.maxMilliamps);
  save();
}

void setAutoplayTiming(uint16_t seconds, uint16_t wipeTenths, Wipe wipe) {
  now.autoplaySeconds = constrain(seconds, MIN_AUTOPLAY_SECONDS, MAX_AUTOPLAY_SECONDS);
  now.wipeTenths = min(wipeTenths, MAX_WIPE_TENTHS);
  now.wipe = wipe;
  save();
}

void showDraft(const Recipe &recipe) {
  recipes::setDraft(recipe);
  now.on = true;
  now.autoplay = false;
  if (now.mode != recipes::DRAFT_ID) changeEffect(recipes::DRAFT_ID, 300);
}

uint8_t saveRecipe(uint8_t id, const Recipe &recipe) {
  id = recipes::save(id, recipe);
  if (id) setMode(id);
  return id;
}

void removeRecipe(uint8_t id) {
  if (id == now.mode) stepMode(1);
  recipes::remove(id);
}

}  // namespace garland
