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

struct Unpacked {
  uint8_t id = 0;
  Recipe recipe;
};
Unpacked cache[3];
uint8_t oldest = 0;

void unpack(uint8_t id, Recipe &recipe) {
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
