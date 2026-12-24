#include "presets.h"

#include <string.h>

namespace {

// Up to six colours. A flag reads them from the top down, and a repeated colour
// makes a wider stripe: Latvia's 2:1:2 is five equal parts.
struct Country {
  char flag[36];     // for the stripes of the flag
  char colors[24];   // for everything else
};
const Country COUNTRIES[presets::COUNTRIES] PROGMEM = {
    {"0040ff,ffaa00", "0040ff,ffaa00"},                                // Ukraine
    {"880009,880009,b4a48e,880009,880009", "92000a,92000a,c8b8a0"},  // Latvia
};

// See LayerSpec::parse. F stands for the flag, C for the colours of the country.
struct Template {
  char layers[2][32];
};
const Template TEMPLATES[presets::PER_COUNTRY] PROGMEM = {
    {{"11,0,15,50,2,100,45,F"}},                                 // in the wind
    {{"11,0,15,90,3,100,22,F"}},                                 // in a storm
    {{"11,0,35,22,1,100,110,F"}},                                // in a light breeze
    {{"11,0,15,35,2,65,60,F", "3,0,50,45,7,100,18,ffffff"}},     // sparkling
    {{"11,0,15,30,2,45,80,F", "2,0,50,60,6,100,22,C"}},          // fireworks above it
    {{"11,0,15,30,1,55,90,F", "0,0,50,35,20,100,70,ffffff"}},    // snow above it
    {{"4,0,20,100,2,100,70,F"}},                                 // stripes running down
    {{"6,0,12,100,2,100,90,C"}},                                 // ribbons
    {{"5,0,25,100,2,100,80,C"}},                                 // carousel
    {{"10,0,25,100,1,100,70,C"}},                                // curtain
    {{"9,1,30,30,6,100,10,C"}},                                  // lights taking turns
    {{"7,0,25,100,6,100,90,C"}},                                 // along the wire
    {{"1,0,50,45,12,100,30,C"}},                                 // icicles
    {{"8,0,100,100,1,100,80,C"}},                                // breathing
};

// Most of them keep to three flashes a second or flash on a part of the tree only: faster
// ones all over it are hard to bear, and dangerous for some.
struct Flashing {
  char layers[2][72];
};
const Flashing STROBES[presets::STROBES] PROGMEM = {
    {{"13,0,0,8,1,100,10,ffffff;2"}},                                                   // white flashes
    {{"13,0,15,20,1,100,9,ffffff;8,2"}},                                                // double flash
    {{"13,0,45,12,1,100,10,ff1a10,ffb000,18d048,1f6bff,c020ff;2"}},                       // color flashes
    {{"13,0,20,45,2,100,4,0030ff,ff0010;6,2,3,1,1,1"}},                                  // police
    {{"8,0,100,100,1,14,150,1a2a7a,3a1a5a", "13,0,20,5,6,100,10,ffffff,dfeaff;1,0,5,4,0,3,0,80"}},  // photographers
    {{"8,0,100,100,1,16,120,0a1a5a,1a0a4a", "13,0,60,25,1,100,45,cfe0ff;9,5,0,0,0,0,0,90,0,0"}},   // lightning
    {{"13,0,60,40,8,100,10,ff2a1f,ffb01f,1fc46b,1f7bff;8,0,2,1,0,0"}},                     // levels
    {{"13,0,50,45,8,100,10,ffffff,3f8cff;10,0,3,1,0,0"}},                                  // whirl
    {{"4,0,60,100,1,100,80,ff2a1f,ffb01f,1fc46b,1f7bff", "13,0,0,30,1,100,10,ffffff;1,0,0,0,0,0,2,30"}},  // blackouts
    {{"0,0,50,45,34,100,60,ffffff,9fd8ff", "13,0,0,10,1,100,10,ffffff;3,0,0,0,0,0,1,0,0,8"}},           // frozen snow
    {{"13,0,0,15,1,100,20,ffffff,ff1a10;12,20,0,0,0,1,0,0,100"}},                          // build-up
    {{"13,0,0,15,1,100,10,ffffff;12"}},                                                  // fast
};

struct Unpacked {
  uint8_t id = 0;
  Recipe recipe;
};
Unpacked cache[3];
uint8_t oldest = 0;

void unpackStrobe(uint8_t number, Recipe &recipe) {
  Flashing stored;
  memcpy_P(&stored, &STROBES[number], sizeof(stored));
  recipe = Recipe();
  for (const char *layer : stored.layers) {
    if (*layer && recipe.layers[recipe.layerCount].parse(layer)) recipe.layerCount++;
  }
}

void unpack(uint8_t id, Recipe &recipe) {
  if (presets::isStrobe(id)) return unpackStrobe(id - presets::STROBE_FIRST_ID, recipe);
  const uint8_t number = id - presets::FIRST_ID;
  Country country;
  Template pattern;
  memcpy_P(&country, &COUNTRIES[number / presets::PER_COUNTRY], sizeof(country));
  memcpy_P(&pattern, &TEMPLATES[number % presets::PER_COUNTRY], sizeof(pattern));
  recipe = Recipe();
  for (const char *layer : pattern.layers) {
    if (*layer == 0) break;
    char text[32 + sizeof(country.flag)];
    strcpy(text, layer);
    char &last = text[strlen(text) - 1];
    if (last == 'F') strcpy(&last, country.flag);
    else if (last == 'C') strcpy(&last, country.colors);
    if (recipe.layers[recipe.layerCount].parse(text)) recipe.layerCount++;
  }
}

}  // namespace

namespace presets {

const Recipe &get(uint8_t id) {
  for (const Unpacked &entry : cache) {
    if (entry.id == id) return entry.recipe;
  }
  Unpacked &entry = cache[oldest];
  oldest = (oldest + 1) % 3;
  entry.id = id;
  unpack(id, entry.recipe);
  return entry.recipe;
}

}  // namespace presets
