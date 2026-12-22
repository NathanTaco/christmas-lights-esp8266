#include "recipes.h"

#include "store.h"

namespace {

constexpr char PATH[] = "/recipes1.bin";  // change the number when Recipe changes shape

Recipe slots[recipes::SLOTS];
Recipe draft;

struct Sample {
  const char *name;
  const char *layers[Recipe::MAX_LAYERS];
};

// What a new garland starts with: ready to use, and examples to build upon.
const Sample SAMPLES[] = {
    {"Снегопад", {"8,0,100,100,1,45,200,0a2a6b,123f8c", "0,0,50,35,26,100,70,ffffff,cfe4ff"}},
    {"Сосульки", {"8,0,100,100,1,32,200,08306b", "1,0,50,45,12,100,30,9fd8ff,ffffff,5fb4ff"}},
    {"Новогодний салют", {"2,0,50,55,5,100,22,ff3b2f,ffd23f,37d67a,4aa8ff,ff6bd6"}},
    {"Карамельная трость", {"6,0,8,100,2,100,90,ff1020,fff4e8"}},
    {"Карусель", {"5,0,60,100,1,100,80,ff2a1f,ffb01f,1fc46b,1f7bff"}},
    {"Кольца", {"4,0,40,55,2,100,40,1fc46b,ff2a1f,ffcf5a"}},
    {"Золотое мерцание", {"8,0,100,100,1,36,60,ff8a1f", "3,0,50,60,22,100,25,ffd27a,fff1c9"}},
    {"Огоньки по очереди", {"9,0,20,20,4,100,10,ff2a1f,ffb01f,1fc46b,1f7bff"}},
    {"Тёплое дыхание", {"9,1,30,30,6,100,10,ff8a1f,ffd27a,ff5a1f"}},
    {"Морозные искры", {"9,1,25,8,4,100,4,ffffff,9fd8ff,3f8cff"}},
};

void fillWithSamples() {
  uint8_t slot = 0;
  for (const Sample &sample : SAMPLES) {
    Recipe &recipe = slots[slot++];
    strncpy(recipe.name, sample.name, Recipe::NAME_BYTES - 1);
    for (const char *layer : sample.layers) {
      if (layer && recipe.layers[recipe.layerCount].parse(layer)) recipe.layerCount++;
    }
  }
}

}  // namespace

namespace recipes {

void begin() {
  if (store::read(PATH, slots, sizeof(slots))) return;
  for (Recipe &slot : slots) slot = Recipe();
  fillWithSamples();
}

const Recipe *find(uint8_t id) {
  if (id == DRAFT_ID) return draft.layerCount ? &draft : nullptr;
  if (id < FIRST_ID || id >= FIRST_ID + SLOTS) return nullptr;
  const Recipe &slot = slots[id - FIRST_ID];
  return slot.layerCount ? &slot : nullptr;
}

uint8_t save(uint8_t id, const Recipe &recipe) {
  if (!find(id) || id == DRAFT_ID) {
    id = FIRST_ID;
    while (id < FIRST_ID + SLOTS && find(id)) id++;
    if (id == FIRST_ID + SLOTS) return 0;
  }
  slots[id - FIRST_ID] = recipe;
  store::write(PATH, slots, sizeof(slots));
  return id;
}

void remove(uint8_t id) {
  if (!find(id) || id == DRAFT_ID) return;
  slots[id - FIRST_ID] = Recipe();
  store::write(PATH, slots, sizeof(slots));
}

void setDraft(const Recipe &recipe) { draft = recipe; }

}  // namespace recipes
