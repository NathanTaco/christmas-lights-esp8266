// The browser's way into the firmware's effects, see web/index.html.
#include "effects.h"
#include "recipes.h"
#include "store.h"

#define API extern "C" __attribute__((visibility("default")))

static uint32_t clockMs = 0;
static uint32_t seed = 1;
static CRGB out[MAX_LEDS];
static char text[256];
static Recipe staged;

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

API void begin(int mode, int leds, int turns, unsigned newSeed) {
  seed = newSeed;
  recipes::begin();
  effects::begin(mode, leds, turns);
}
API void start(int mode, int ms, int wipe) { effects::start(mode, ms, static_cast<Wipe>(wipe)); }
API void speed(int percent) { effects::setSpeed(percent); }
API void shape(int leds, int turns) { effects::setShape(leds, turns); }
API CRGB *frame(int ms, int sparkles) {
  clockMs += ms;
  effects::render(out, sparkles);
  return out;
}
API int next(int mode, int step) { return effects::neighbour(mode, step); }

API int count() { return effects::COUNT; }
API int id(int i) { return effects::LIST[i].id; }
API const char *name(int i) { return effects::LIST[i].name; }
API const char *group(int i) { return effects::LIST[i].group; }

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
