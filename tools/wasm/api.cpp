// The browser's way into the firmware's effects, see web/index.html.
#include "calibration.h"
#include "effects.h"
#include "newyear.h"
#include "recipes.h"
#include "store.h"

#define API extern "C" __attribute__((visibility("default")))

static uint32_t clockMs = 0;
static uint32_t seed = 1;
static CRGB out[MAX_LEDS];
static char text[256];
static Recipe staged;
static Shape shape;

EspClass ESP;
CFastLED FastLED;
uint32_t millis() { return clockMs; }
uint32_t micros() { return clockMs * 1000; }
void delay(uint32_t) {}
uint32_t EspClass::random() { return seed; }
uint16_t XY(uint8_t, uint8_t) { return 0; }

// The browser keeps nothing in here, so the recipes always start as the samples.
bool store::read(const char *, void *, size_t) { return false; }
bool store::write(const char *, const void *, size_t) { return true; }

// The marks of the front come through the text buffer.
static void readShape(int leds, int turns, int mirrored, int left, int right) {
  shape = Shape();
  shape.parseMarks(text);
  shape.leds = leds;
  shape.turns = turns;
  shape.mirrored = mirrored;
  shape.left = left;
  shape.right = right;
  if (!shape.isValid()) shape.markCount = 0;
}

API void begin(int mode, int leds, int turns, int mirrored, int left, int right, unsigned newSeed) {
  seed = newSeed;
  recipes::begin();
  readShape(leds, turns, mirrored, left, right);
  effects::begin(mode, shape);
}
API void start(int mode, int ms, int wipe) { effects::start(mode, ms, static_cast<Wipe>(wipe)); }
API void speed(int percent) { effects::setSpeed(percent); }
API void wind(int leds, int turns, int mirrored, int left, int right) {
  readShape(leds, turns, mirrored, left, right);
  effects::setShape(shape);
}
API const uint8_t *angles() { return effects::geometry().angle; }
API const uint8_t *heights() { return effects::geometry().height; }
API const uint8_t *fronts() { return effects::geometry().front; }
API int turns() { return effects::geometry().turns; }
API void motion(int which) { effects::setMotion(static_cast<Motion>(which)); }
API void back(int percent, int wall, int r, int g, int b) {
  effects::setBack(percent);
  effects::setWallLight(wall, CRGB(r, g, b));
}
API CRGB *frame(int ms, int sparkles) {
  clockMs += ms;
  effects::render(out, sparkles);
  return out;
}
// The colours come through the text buffer.
API void sparkle(int lastsMs, int amount, int level) {
  Sparkles look;
  look.parseColors(text);
  look.lastsMs = lastsMs;
  look.amount = amount;
  look.level = level;
  if (look.isValid()) effects::setSparkles(look);
}
API CRGB *countdown(int msLeft) {
  newyear::render(out, shape.leds, effects::geometry(), msLeft);
  return out;
}
// The same picture as on the garland. Lights hidden at the ends are on the wire, but not on the drawn tree.
API CRGB *calibrate(int picture, unsigned rgb, int size, int number, int stepMs, int elapsed, int count, int skipStart, int fromFoot) {
  calibration::Test test;
  test.picture = static_cast<calibration::Picture>(picture);
  test.color = CRGB(rgb);
  test.size = size;
  test.number = number;
  test.stepMs = stepMs;
  if (calibration::isOnWire(test.picture)) {
    for (int i = 0; i < shape.leds; i++) {
      out[i] = calibration::onWire(test, skipStart + (fromFoot ? shape.leds - 1 - i : i), count, elapsed);
    }
  } else {
    calibration::onTree(test, out, shape.leds, effects::geometry());
  }
  return out;
}
API int next(int mode, int step) { return effects::neighbour(mode, step); }

API int count() { return effects::COUNT; }
static effects::Info line;
API int id(int i) { return effects::info(i).id; }
API const char *name(int i) { line = effects::info(i); return line.name; }
API const char *group(int i) { line = effects::info(i); return line.group; }

// A recipe comes in layer by layer through the text buffer.
API char *buffer() { return text; }
API void stage() { staged = Recipe(); }
API int layer() { return staged.layerCount < Recipe::MAX_LAYERS && staged.layers[staged.layerCount].parse(text) && ++staged.layerCount; }
API void draft() { recipes::setDraft(staged); }
API int save(int id) { return recipes::save(id, staged); }
API void removeRecipe(int id) { recipes::remove(id); }
API int recipeLayers(int id) { const Recipe *r = recipes::find(id); return r ? r->layerCount : 0; }
API const char *recipeName(int id) { return recipes::find(id)->name; }
API const char *recipeLayer(int id, int i) { recipes::find(id)->layers[i].print(text, sizeof(text)); return text; }
