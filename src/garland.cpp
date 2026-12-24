#include "garland.h"

#include "clock.h"
#include "effects.h"
#include "groups.h"
#include "newyear.h"
#include "presets.h"
#include "schedule.h"
#include "store.h"

namespace {

enum class Show : uint8_t { None, Lamp, VisiblePart, Colors, White, Countdown, Calibration };

constexpr uint32_t SHOW_TIMEOUT_MS = 90000;
constexpr uint32_t CALIBRATION_MS = 10 * 60000;  // time to walk around the tree with a camera
constexpr int32_t REHEARSAL_MS = 13000;  // three seconds of gold, then the numbers
constexpr int32_t REHEARSAL_END_MS = -15000;

CRGB frame[MAX_LEDS];  // the picture, from the top of the tree down
CRGB leds[MAX_LEDS];   // the same lights in the order of the wire
Settings now;
uint32_t shownAt = 0;
uint32_t effectStartedAt = 0;

Show show = Show::None;
uint32_t showStartedAt = 0;
uint16_t lamp = 0;
uint16_t hints[garland::MAX_HINTS];
uint8_t hintCount = 0;
calibration::Test test;

// As often as the board can afford, but never more than about 60 frames a second.
uint32_t frameMs() { return max<uint32_t>(16, now.ledCount * FRAME_US_PER_LED / 1000); }

// The eye sees half the light as much more than half: square the percentage.
uint16_t brightnessScale() { return max<uint32_t>(3, now.brightness * now.brightness * 255UL / 10000) + 1; }

// At low brightness a channel has only a few levels left, and lights that fade
// together would all step at the same moment. Here every light rounds at a
// threshold of its own, so the steps spread out and the whole looks smooth.
// FastLED could do this over time, but 30 frames a second would flicker.
void applyBrightness() {
  const uint16_t scale = brightnessScale();
  const uint8_t tint[3] = {255, static_cast<uint8_t>(255 - now.warmth * 105 / 100),
                           static_cast<uint8_t>(255 - now.warmth * 185 / 100)};
  const bool nightBlue = NIGHT_BLUE_BACKGROUND && now.mode < presets::FIRST_ID;
  for (uint16_t i = 0; i < now.shape.leds; i++) {
    CRGB &light = frame[i];
    // The faint background is the same everywhere: spread, it would turn into specks.
    const bool background = nightBlue && light.r <= 5 && light.g <= 5 && light.b <= 5;
    const uint8_t threshold = background ? 0 : i * 159;  // golden ratio: neighbours differ most
    for (uint8_t c = 0; c < 3; c++) {
      light.raw[c] = (scale8(light.raw[c], tint[c]) * scale + threshold) >> 8;
    }
  }
}

uint16_t onWire(uint16_t fromTop) {
  return now.skipStart + (now.start == WireStart::Foot ? now.shape.leds - 1 - fromTop : fromTop);
}

void sendFrame() {
  fill_solid(leds, now.ledCount, CRGB::Black);
  for (uint16_t i = 0; i < now.shape.leds; i++) leds[onWire(i)] = frame[i];
  FastLED.show();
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

uint8_t nextInShow() {
  if (groups::isOwn(now.playGroup)) return groups::next(now.playGroup, now.mode);
  if (now.playGroup) return effects::nextInGroup(now.mode, now.playGroup);
  uint8_t id = now.mode;
  for (uint16_t tries = 0; tries < 256; tries++) {
    id++;
    if (id != recipes::DRAFT_ID && now.isFavorite(id) && effects::exists(id)) return id;
  }
  return effects::neighbour(id, 1);  // no favorites
}

void save() {
  // A draft disappears with the power, so it must not become the stored effect.
  if (now.mode != recipes::DRAFT_ID) settings::saveSoon(now);
}

void start(Show what) {
  show = what;
  showStartedAt = millis();
}

void applyLook() {
  effects::setMotion(now.motion);
  effects::setSpeed(now.speed);
  effects::setBack(now.backLevel);
  effects::setSparkles(now.sparkleLook);
  effects::setWallLight(now.wallLight, CRGB(now.wallColor[0], now.wallColor[1], now.wallColor[2]));
  FastLED.setMaxPowerInVoltsAndMilliamps(SUPPLY_VOLTS, now.maxMilliamps);
}

// Straight on the wire, so that a wrong setting of the tree cannot bend the picture.
void drawOnWire(uint32_t elapsed) {
  const uint16_t scale = brightnessScale();
  for (uint16_t i = 0; i < now.ledCount; i++) {
    leds[i] = calibration::onWire(test, i, now.ledCount, elapsed);
    for (uint8_t c = 0; c < 3; c++) leds[i].raw[c] = leds[i].raw[c] * scale >> 8;
  }
  FastLED.show();
}

void drawShow(uint32_t elapsed) {
  switch (show) {
    case Show::Lamp:
      // Straight on the wire and at full light: this is about finding one lamp.
      fill_solid(leds, now.ledCount, CRGB::Black);
      for (uint8_t i = 0; i < hintCount; i++) leds[hints[i]] = CRGB(0, 40, 0);
      leds[lamp] = CRGB(255, 220, 180);
      FastLED.show();
      return;
    case Show::VisiblePart: {
      const Geometry &tree = effects::geometry();
      for (uint16_t i = 0; i < now.shape.leds; i++) frame[i] = blend(CRGB(60, 0, 0), CRGB(255, 200, 120), tree.front[i]);
      break;
    }
    case Show::Colors: {
      const CRGB colors[4] = {CRGB(255, 0, 0), CRGB(0, 255, 0), CRGB(0, 0, 255), CRGB(255, 255, 255)};
      fill_solid(frame, now.shape.leds, colors[elapsed / 1500 % 4]);
      break;
    }
    case Show::White: fill_solid(frame, now.shape.leds, CRGB::White); break;
    case Show::Countdown:
      newyear::render(frame, now.shape.leds, effects::geometry(), REHEARSAL_MS - static_cast<int32_t>(elapsed));
      break;
    case Show::Calibration:
      if (calibration::isOnWire(test.picture)) return drawOnWire(elapsed);
      calibration::onTree(test, frame, now.shape.leds, effects::geometry());
      break;
    case Show::None: break;
  }
  applyBrightness();
  sendFrame();
}

bool isShowOver(uint32_t elapsed) {
  if (show == Show::Countdown) return elapsed > static_cast<uint32_t>(REHEARSAL_MS - REHEARSAL_END_MS);
  if (show != Show::Calibration) return elapsed > SHOW_TIMEOUT_MS;
  return elapsed > (test.picture == calibration::Picture::Film ? calibration::filmMs(test, now.ledCount) : CALIBRATION_MS);
}

}  // namespace

namespace garland {

void begin() {
  store::begin();
  recipes::begin();
  groups::begin();
  now = settings::load();
  if (now.powerUp != PowerUp::AsBefore) now.on = now.powerUp == PowerUp::On;
  FastLED.addLeds<LED_CHIPSET, LED_PIN, LED_COLOR_ORDER>(leds, MAX_LEDS);
  showBlack(MAX_LEDS);  // also switches off LEDs beyond the configured length
  FastLED[0].setLeds(leds, now.ledCount);
  effects::begin(now.mode, now.shape);
  applyLook();
  effectStartedAt = millis();
}

void tick() {
  settings::tick();
  schedule::tick();
  if (millis() - shownAt < frameMs()) return;
  shownAt = millis();  // before the work, so that drawing does not slow the show down

  if (show != Show::None) {
    const uint32_t elapsed = millis() - showStartedAt;
    if (!isShowOver(elapsed)) return drawShow(elapsed);
    show = Show::None;
  }
  if (!now.on) return showBlack(now.ledCount);

  if (now.newYear && newyear::isOn(daytime::msToNewYear())) {
    newyear::render(frame, now.shape.leds, effects::geometry(), daytime::msToNewYear());
    effectStartedAt = millis();
  } else {
    if (now.autoplay && millis() - effectStartedAt >= now.autoplaySeconds * 1000UL) {
      // Not saved: otherwise autoplay would wear the flash out.
      effects::shufflePalette();
      changeEffect(nextInShow(), now.wipeTenths * 100);
    }
    effects::render(frame, now.sparkles);
  }
  applyBrightness();
  sendFrame();
}

const Settings &state() { return now; }

void setPower(bool on) {
  if (!on) {
    schedule::setSleep(0);
    show = Show::None;
  }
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

void setBrightness(uint8_t percent) {
  now.brightness = constrain(percent, 1, 100);
  save();
}

bool configure(Settings next) {
  next.on = now.on;
  next.mode = now.mode;
  next.autoplay = now.autoplay;
  if (!next.fitShape()) return false;

  const bool rewired = next.ledCount != now.ledCount || next.skipStart != now.skipStart ||
                       next.skipEnd != now.skipEnd || next.start != now.start;
  const bool sameMarks = next.shape.markCount == now.shape.markCount &&
                         memcmp(next.shape.marks, now.shape.marks, sizeof(Mark) * next.shape.markCount) == 0;
  if (rewired && sameMarks) {
    next.shape.markCount = 0;
    next.shape.left = next.shape.right = Shape::ALL_ROUND;
  }
  if (!next.isValid()) return false;

  const bool reshaped = rewired || !sameMarks || next.shape.turns != now.shape.turns ||
                        next.shape.mirrored != now.shape.mirrored || next.shape.left != now.shape.left ||
                        next.shape.right != now.shape.right;
  const bool newTimezone = strcmp(next.timezone, now.timezone) != 0;
  if (rewired) {
    // The strip may have become shorter, and nothing draws beyond its end later on.
    for (uint8_t i = 0; i < 5; i++) showBlack(MAX_LEDS);
  }
  now = next;
  if (rewired) FastLED[0].setLeds(leds, now.ledCount);
  if (reshaped) effects::setShape(now.shape);
  if (newTimezone) daytime::begin(now.timezone);
  applyLook();
  save();
  return true;
}

void showDraft(const Recipe &recipe) {
  recipes::setDraft(recipe);
  show = Show::None;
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
  groups::forgetEffect(id);
  now.setFavorite(id, false);
  save();
}

void removeGroup(uint8_t number) {
  groups::remove(number);
  if (now.playGroup != number) return;
  now.playGroup = 0;
  now.autoplay = false;
  save();
}

void showLamp(uint16_t led, const uint16_t *others, uint8_t count) {
  lamp = min<uint16_t>(led, now.ledCount - 1);
  hintCount = 0;
  for (uint8_t i = 0; i < count && i < MAX_HINTS; i++) {
    if (others[i] < now.ledCount) hints[hintCount++] = others[i];
  }
  start(Show::Lamp);
}

void showVisiblePart() { start(Show::VisiblePart); }
void showColors() { start(Show::Colors); }
void showWhite() { start(Show::White); }
void showCountdown() { start(Show::Countdown); }
void showCalibration(const calibration::Test &wanted) {
  test = wanted;
  start(Show::Calibration);
}
void endShow() { show = Show::None; }

void goDark() {
  for (uint8_t i = 0; i < 5; i++) showBlack(now.ledCount);
}

uint8_t allowedPercent() {
  if (!now.on) return 100;
  const uint32_t limit = static_cast<uint32_t>(SUPPLY_VOLTS) * now.maxMilliamps;
  return calculate_max_brightness_for_power_mW(leds, now.ledCount, 255, limit) * 100 / 255;
}

}  // namespace garland
