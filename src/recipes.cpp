#include "recipes.h"

#include <memory>
#include <new>

#include "presets.h"
#include "store.h"

namespace {

constexpr char PATH[] = "/recipes2.bin";  // change the number when Recipe changes shape

Recipe slots[recipes::SLOTS];
Recipe draft;

struct Sample {
  char name[20];
  char layers[2][56];
};

// What a new garland starts with: ready to use, and examples to build upon.
const Sample SAMPLES[] PROGMEM = {
    {"Snowfall", {"8,0,100,100,1,45,200,0a2a6b,123f8c", "0,0,50,35,26,100,70,ffffff,cfe4ff"}},
    {"Icicles", {"8,0,100,100,1,32,200,08306b", "1,0,50,45,12,100,30,9fd8ff,ffffff,5fb4ff"}},
    {"New Year fireworks", {"2,0,50,55,5,100,22,ff3b2f,ffd23f,37d67a,4aa8ff,ff6bd6"}},
    {"Candy cane stripes", {"6,0,8,100,2,100,90,ff1020,fff4e8"}},
    {"Carousel", {"5,0,60,100,1,100,80,ff2a1f,ffb01f,1fc46b,1f7bff"}},
    {"Rings", {"4,0,40,55,2,100,40,1fc46b,ff2a1f,ffcf5a"}},
    {"Golden twinkle", {"8,0,100,100,1,36,60,ff8a1f", "3,0,50,60,22,100,25,ffd27a,fff1c9"}},
    {"Lights in turns", {"9,0,20,20,4,100,10,ff2a1f,ffb01f,1fc46b,1f7bff"}},
    {"Warm breathing", {"9,1,30,30,6,100,10,ff8a1f,ffd27a,ff5a1f"}},
    {"Frost sparks", {"9,1,25,8,4,100,4,ffffff,9fd8ff,3f8cff"}},
};

void fillWithSamples() {
  uint8_t slot = 0;
  for (const Sample &stored : SAMPLES) {
    Sample sample;
    memcpy_P(&sample, &stored, sizeof(sample));
    Recipe &recipe = slots[slot++];
    strcpy(recipe.name, sample.name);
    for (const char *layer : sample.layers) {
      if (*layer && recipe.layers[recipe.layerCount].parse(layer)) recipe.layerCount++;
    }
  }
}

// What version 2.8 and older ones stored: layers without the numbers of a strobe.
struct OldRecipe {
  struct Layer {
    uint8_t pattern, reverse, smooth, size, amount, level;
    uint16_t period;
    uint8_t colorCount;
    CRGB colors[6];
  };
  char name[49];
  uint8_t layerCount;
  Layer layers[3];
};
constexpr uint8_t OLD_SLOTS = 16;
static_assert(sizeof(OldRecipe) == 134, "older effects no longer fit");
static_assert(OLD_SLOTS <= recipes::SLOTS, "older effects no longer fit");

// The old file stays where it is, for the way back to an older version.
bool importOld() {
  const std::unique_ptr<OldRecipe[]> old(new (std::nothrow) OldRecipe[OLD_SLOTS]);  // too large for the stack
  if (!old || !store::read("/recipes1.bin", old.get(), sizeof(OldRecipe) * OLD_SLOTS)) return false;
  for (uint8_t i = 0; i < OLD_SLOTS; i++) {
    Recipe &recipe = slots[i];
    memcpy(recipe.name, old[i].name, sizeof(old[i].name));
    recipe.layerCount = old[i].layerCount;
    for (uint8_t k = 0; k < Recipe::MAX_LAYERS; k++) {
      const OldRecipe::Layer &from = old[i].layers[k];
      LayerSpec &to = recipe.layers[k];
      to.pattern = static_cast<Pattern>(from.pattern);
      to.reverse = from.reverse;
      to.smooth = from.smooth;
      to.size = from.size;
      to.amount = from.amount;
      to.level = from.level;
      to.period = from.period;
      to.colorCount = from.colorCount;
      memcpy(to.colors, from.colors, sizeof(from.colors));
    }
  }
  return true;
}

}  // namespace

namespace recipes {

void begin() {
  if (store::read(PATH, slots, sizeof(slots))) return;
  for (Recipe &slot : slots) slot = Recipe();
  if (importOld()) return;
  fillWithSamples();
}

const Recipe *find(uint8_t id) {
  if (presets::isPreset(id)) return &presets::get(id);
  if (id == DRAFT_ID) return draft.layerCount ? &draft : nullptr;
  if (!isOwn(id)) return nullptr;
  const Recipe &slot = slots[id - FIRST_ID];
  return slot.layerCount ? &slot : nullptr;
}

uint8_t save(uint8_t id, const Recipe &recipe) {
  if (!isOwn(id) || !find(id)) {
    id = FIRST_ID;
    while (isOwn(id) && find(id)) id++;
    if (!isOwn(id)) return 0;
  }
  slots[id - FIRST_ID] = recipe;
  store::write(PATH, slots, sizeof(slots));
  return id;
}

void remove(uint8_t id) {
  if (!isOwn(id) || !find(id)) return;
  slots[id - FIRST_ID] = Recipe();
  store::write(PATH, slots, sizeof(slots));
}

void setDraft(const Recipe &recipe) { draft = recipe; }

}  // namespace recipes
